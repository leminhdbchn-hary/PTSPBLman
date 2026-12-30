// Mèo Chuột: chú mèo đuổi theo quả bóng nằm ngay chỗ con trỏ, trên toàn màn hình Windows.
// Không cài hook bàn phím/chuột, không dùng mạng.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <algorithm>
#include "draw.h"
#include <shellapi.h>
#include <shellscalingapi.h>

static const wchar_t *APP = L"Mèo Chuột", *KEY = L"Software\\MeoChuot",
                     *RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
enum { WM_TRAY = WM_APP + 1, ID_COAT = 100, ID_SIZE = 200, ID_PAUSE = 300, ID_ARROW, ID_AUTO, ID_EXIT };
static const float SIZES[3] = {0.6f, 0.85f, 1.2f};
static const wchar_t *SIZE_NAMES[3] = {L"Nhỏ", L"Vừa", L"To"};

static HINSTANCE inst;
static HWND catWnd, ballWnd;
static UINT taskbarCreated;
static HICON trayIcon;
static DWORD coat = 0, sizeIdx = 1, keepArrow = 0;
static bool paused = false;

// ---- Cửa sổ trong suốt ----
struct Surface {
    HDC dc = 0; HBITMAP bmp = 0; HGDIOBJ old = 0; DWORD *px = 0; int w = 0, h = 0;
    std::vector<DWORD> hi;
    void size(int W, int H) {
        if (W == w && H == h) return;
        release();
        w = W; h = H;
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        dc = CreateCompatibleDC(0);
        bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&px, 0, 0);
        old = SelectObject(dc, bmp);
        hi.resize(size_t(w) * h * 4);
    }
    void release() { if (dc) { SelectObject(dc, old); DeleteObject(bmp); DeleteDC(dc); dc = 0; } }
    // Vẽ gấp đôi rồi thu nhỏ cho nét mượt
    template <class F> void paint(F f) {
        std::fill(hi.begin(), hi.end(), 0);
        { Bitmap b(w * 2, h * 2, w * 8, PixelFormat32bppPARGB, (BYTE *)hi.data()); Graphics g(&b); f(g); g.Flush(FlushIntentionSync); }
        for (int y = 0; y < h; y++) {
            const DWORD *a = &hi[size_t(y) * 4 * w], *b = a + 2 * w;
            for (int x = 0; x < w; x++, a += 2, b += 2) {
                DWORD lo = (a[0] & 0xFF00FF) + (a[1] & 0xFF00FF) + (b[0] & 0xFF00FF) + (b[1] & 0xFF00FF);
                DWORD hg = ((a[0] >> 8) & 0xFF00FF) + ((a[1] >> 8) & 0xFF00FF) + ((b[0] >> 8) & 0xFF00FF) + ((b[1] >> 8) & 0xFF00FF);
                px[y * w + x] = ((lo >> 2) & 0xFF00FF) | (((hg >> 2) & 0xFF00FF) << 8);
            }
        }
    }
    void show(HWND wnd, int x, int y) {
        POINT p = {x, y}, z = {0, 0}; SIZE s = {w, h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(wnd, 0, &p, &s, dc, &z, 0, &bf, ULW_ALPHA);
    }
};
static Surface catS, ballS;

// ---- Con trỏ: thay mũi tên bằng một chấm nhỏ ở đúng điểm bấm ----
static HCURSOR dotCursor(bool link) {
    int n = GetSystemMetrics(SM_CXCURSOR); float c = n / 2.f, r = n * (link ? .13f : .08f);
    HICON h = 0;
    {
        Bitmap b(n, n, PixelFormat32bppARGB);
        { Graphics g(&b); quality(g);
          SolidBrush d(C(0x4A2030)), w(link ? C(0xFFD24A) : C(0xFFFFFF));
          g.FillEllipse(&d, c - r, c - r, 2 * r, 2 * r); r *= .62f; g.FillEllipse(&w, c - r, c - r, 2 * r, 2 * r); }
        b.GetHICON(&h);
    }
    ICONINFO ii; if (!h || !GetIconInfo(h, &ii)) return 0;
    ii.fIcon = FALSE; ii.xHotspot = ii.yHotspot = n / 2;
    HCURSOR cur = (HCURSOR)CreateIconIndirect(&ii);
    DeleteObject(ii.hbmColor); DeleteObject(ii.hbmMask); DestroyIcon(h);
    return cur;
}
static void restoreCursors() { SystemParametersInfoW(SPI_SETCURSORS, 0, 0, 0); }
static void applyCursors() {
    if (paused || keepArrow) { restoreCursors(); return; }
    // SetSystemCursor tự huỷ con trỏ được truyền vào. Con trỏ soạn chữ, đổi cỡ... giữ nguyên cho dễ làm việc.
    if (HCURSOR c = dotCursor(false)) SetSystemCursor(c, 32512);  // mũi tên
    if (HCURSOR c = dotCursor(false)) SetSystemCursor(c, 32650);  // mũi tên kèm vòng chờ
    if (HCURSOR c = dotCursor(true)) SetSystemCursor(c, 32649);   // bàn tay trên liên kết
}
// Tiến trình canh chừng: nếu mèo bị tắt ngang thì trả lại con trỏ gốc
static void startGuard() {
    HANDLE me = 0;
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &me, SYNCHRONIZE, TRUE, 0)) return;
    wchar_t exe[MAX_PATH], cmd[MAX_PATH + 64];
    GetModuleFileNameW(0, exe, MAX_PATH);
    wsprintfW(cmd, L"\"%s\" --guard %u", exe, (unsigned)(ULONG_PTR)me);
    STARTUPINFOW si = {sizeof si}; PROCESS_INFORMATION pi;
    if (CreateProcessW(exe, cmd, 0, 0, TRUE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
    CloseHandle(me);
}

// ---- Cài đặt ----
static DWORD getReg(const wchar_t *n, DWORD def, DWORD max) {
    DWORD v = def, s = sizeof v;
    if (RegGetValueW(HKEY_CURRENT_USER, KEY, n, RRF_RT_REG_DWORD, 0, &v, &s) || v > max) v = def;
    return v;
}
static void setReg(const wchar_t *n, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER, KEY, n, REG_DWORD, &v, sizeof v); }
static bool autoStart() { return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, L"MeoChuot", RRF_RT_REG_SZ, 0, 0, 0) == 0; }
static void toggleAuto() {
    if (autoStart()) { RegDeleteKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"MeoChuot"); return; }
    wchar_t exe[MAX_PATH], v[MAX_PATH + 2]; GetModuleFileNameW(0, exe, MAX_PATH);
    int n = wsprintfW(v, L"\"%s\"", exe);
    RegSetKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"MeoChuot", REG_SZ, v, (n + 1) * sizeof(wchar_t));
}

// ---- Chuyển động ----
static CatState cat;
static float catX, catY, scale_, ballAngle, turn;
static bool faceLeft, wasDown, dragging, ready;
static POINT last, press;
static double now_, tPrev, tActive, tWheel = -10, tHit = -10, tTop, tDraw;
static bool pendingHit;
static float rollSpeed;

static double clockNow() {
    static LARGE_INTEGER f; LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c); return double(c.QuadPart) / f.QuadPart;
}
static float scaleAt(POINT p) {
    UINT dx = 96, dy = 96; GetDpiForMonitor(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &dx, &dy);
    return SIZES[sizeIdx] * dx / 96;
}
static void tick() {
    if (paused) return;
    POINT m; if (!GetCursorPos(&m)) return;            // màn hình khoá
    now_ = clockNow();
    float dt = float(std::min(0.05, now_ - tPrev)); tPrev = now_;
    float sc = scaleAt(m); bool redraw = sc != scale_; scale_ = sc;
    if (!ready) { ready = true; last = m; catX = m.x - BALL_X * sc; catY = m.y + BALL_R * sc; tActive = now_; redraw = true; }

    // Di chuột: bóng lăn theo, mèo quay mặt về hướng bóng chạy
    int dx = m.x - last.x, dy = m.y - last.y; last = m;
    bool moved = dx || dy;
    if (moved) {
        tActive = now_;
        ballAngle = fmodf(ballAngle + dx / (BALL_R * sc) * 180 / PI, 360);
        turn = std::max(-60.f, std::min(60.f, turn + dx));
        if (turn < -30) faceLeft = true; else if (turn > 30) faceLeft = false;
    }
    // Bấm: đập bóng. Giữ và kéo: thôi đập, chạy theo bóng
    bool down = (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8000;
    if ((down && !wasDown) || pendingHit) {
        if (now_ - tHit > .12) tHit = now_;
        press = m; dragging = false; tActive = now_; tWheel = -10;
    }
    pendingHit = false; wasDown = down;
    if (down) {
        tActive = now_;
        if (std::max(abs(m.x - press.x), abs(m.y - press.y)) > 6) dragging = true;
    } else dragging = false;
    if (dragging) tHit = -10;
    float h = float(now_ - tHit) / .46f;
    cat.hit = h < 1 ? h : -1;

    // Mèo đuổi theo bóng
    float tx = m.x + (faceLeft ? 1 : -1) * BALL_X * sc, ty = m.y + BALL_R * sc;
    float k = 1 - expf(-dt * 9), mx = (tx - catX) * k, my = (ty - catY) * k;
    catX += mx; catY += my;
    float speed = dt > 0 ? hypotf(mx, my) / dt / sc : 0;
    float want = speed < 12 ? 0 : std::min(1.f, .35f + speed / 350);
    cat.run += (want - cat.run) * std::min(1.f, dt * 14);
    if (cat.run < .02f) cat.run = 0;
    cat.gait = fmodf(cat.gait + dt * (cat.run > 0 ? 8 + 14 * cat.run : 0), 2 * PI);

    cat.t = fmodf(cat.t + dt, 3600); cat.coat = coat;
    double idle = now_ - tActive;
    if (now_ - tWheel < .45) { cat.pose = ROLL; cat.roll = fmodf(cat.roll + rollSpeed * dt, 360); }
    else if (cat.hit >= 0 || cat.run > .05f || idle < .5) { cat.pose = STAND; cat.roll = 0; }
    else cat.pose = idle < 6 ? SIT : SLEEP;

    // Đỡ tốn máy: ngồi vẽ 30 hình/giây, ngủ 12 hình/giây
    double every = cat.pose == SLEEP ? .08 : cat.pose == SIT ? .033 : 0;
    if (redraw || moved || now_ - tDraw >= every) {
        tDraw = now_;
        catS.size(int(CAT_W * sc + 1), int(CAT_H * sc + 1));
        catS.paint([&](Graphics &g) { drawCat(g, cat, sc * 2, faceLeft); });
        catS.show(catWnd, lroundf(catX - (faceLeft ? CAT_W - CAT_OX : CAT_OX) * sc), lroundf(catY - CAT_OY * sc));
        float sq = 0, hop = 0;
        if (h > .46f && h < .62f) sq = std::min(1.f, (h - .46f) / .04f);
        else if (h >= .62f && h < 1) { float u = (h - .62f) / .38f; hop = 15 * sinf(PI * u); sq = u < .15f ? 1 - u / .15f : 0; }
        ballS.size(int(BALL_W * sc + 1), int(BALL_H * sc + 1));
        ballS.paint([&](Graphics &g) { drawBall(g, sc * 2, ballAngle, sq, hop); });
        ballS.show(ballWnd, lroundf(m.x - BALL_OX * sc), lroundf(m.y - BALL_OY * sc));
    }
    if (now_ - tTop > .3) {   // luôn nổi trên các cửa sổ khác
        tTop = now_;
        for (HWND w : {catWnd, ballWnd}) SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}
static void onRaw(HRAWINPUT hr) {
    RAWINPUT r; UINT n = sizeof r;
    if (GetRawInputData(hr, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) == (UINT)-1 || r.header.dwType != RIM_TYPEMOUSE) return;
    USHORT f = r.data.mouse.usButtonFlags;
    if (f & RI_MOUSE_WHEEL) {
        bool up = (SHORT)r.data.mouse.usButtonData > 0;
        tWheel = tActive = clockNow(); tHit = -10;
        rollSpeed = up != faceLeft ? -620 : 620;       // cuộn lên thì lăn ngược lại
    }
    if (f & (RI_MOUSE_LEFT_BUTTON_DOWN | RI_MOUSE_RIGHT_BUTTON_DOWN)) pendingHit = !wasDown;  // cú bấm quá nhanh
}

// ---- Khay hệ thống ----
static void tray(DWORD msg) {
    NOTIFYICONDATAW n = {sizeof n}; n.hWnd = catWnd; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    n.uCallbackMessage = WM_TRAY; n.hIcon = trayIcon;
    lstrcpynW(n.szTip, paused ? L"Mèo Chuột (đang nghỉ)" : L"Mèo Chuột", 128);
    if (msg == NIM_ADD) {
        n.uFlags |= NIF_INFO; n.dwInfoFlags = NIIF_USER; lstrcpynW(n.szInfoTitle, APP, 64);
        lstrcpynW(n.szInfo, L"Mèo đã ra chơi! Bấm chuột phải vào biểu tượng này để đổi màu, đổi cỡ hoặc thoát.", 256);
    }
    Shell_NotifyIconW(msg, &n);
}
static void setPaused(bool p) {
    paused = p; ready = false; tHit = tWheel = -10;
    for (HWND w : {catWnd, ballWnd}) ShowWindow(w, p ? SW_HIDE : SW_SHOWNOACTIVATE);
    applyCursors(); tray(NIM_MODIFY);
}
static void menu() {
    HMENU m = CreatePopupMenu(), a = CreatePopupMenu(), b = CreatePopupMenu();
    for (size_t i = 0; i < coats().size(); i++) AppendMenuW(a, i == coat ? MF_CHECKED : 0, ID_COAT + i, coats()[i].name);
    for (int i = 0; i < 3; i++) AppendMenuW(b, i == (int)sizeIdx ? MF_CHECKED : 0, ID_SIZE + i, SIZE_NAMES[i]);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)a, L"Màu lông"); AppendMenuW(m, MF_POPUP, (UINT_PTR)b, L"Kích cỡ");
    AppendMenuW(m, MF_SEPARATOR, 0, 0);
    AppendMenuW(m, keepArrow ? MF_CHECKED : 0, ID_ARROW, L"Giữ mũi tên chuột gốc");
    AppendMenuW(m, autoStart() ? MF_CHECKED : 0, ID_AUTO, L"Tự chạy khi mở máy");
    AppendMenuW(m, paused ? MF_CHECKED : 0, ID_PAUSE, L"Cho mèo nghỉ\tCtrl+Alt+M");
    AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, ID_EXIT, L"Thoát");
    POINT p; GetCursorPos(&p); SetForegroundWindow(catWnd);
    TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, catWnd, 0); PostMessageW(catWnd, WM_NULL, 0, 0);
    DestroyMenu(m);
}
static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (w == catWnd && msg == taskbarCreated) { tray(NIM_ADD); return 0; }
    switch (msg) {
    case WM_TIMER: tick(); return 0;
    case WM_INPUT: onRaw((HRAWINPUT)lp); break;
    case WM_HOTKEY: setPaused(!paused); return 0;
    case WM_SETTINGCHANGE: case WM_DISPLAYCHANGE:      // Windows vừa nạp lại con trỏ
        if (w == catWnd && !paused && !keepArrow) applyCursors();
        break;
    case WM_TRAY:
        if (LOWORD(lp) == WM_RBUTTONUP) menu();
        else if (LOWORD(lp) == WM_LBUTTONDBLCLK) setPaused(!paused);
        return 0;
    case WM_COMMAND: {
        UINT id = LOWORD(wp);
        if (id >= ID_COAT && id < ID_COAT + coats().size()) setReg(L"Look", coat = id - ID_COAT);
        else if (id >= ID_SIZE && id < ID_SIZE + 3) { setReg(L"Size", sizeIdx = id - ID_SIZE); ready = false; }
        else if (id == ID_ARROW) { setReg(L"KeepArrow", keepArrow = !keepArrow); applyCursors(); }
        else if (id == ID_AUTO) toggleAuto();
        else if (id == ID_PAUSE) setPaused(!paused);
        else if (id == ID_EXIT) DestroyWindow(catWnd);
        return 0; }
    case WM_ENDSESSION: if (wp) restoreCursors(); return 0;
    case WM_DESTROY: if (w == catWnd) { tray(NIM_DELETE); restoreCursors(); PostQuitMessage(0); } return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE h, HINSTANCE, LPWSTR, int) {
    inst = h;
    int argc; LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc == 3 && !lstrcmpW(argv[1], L"--guard")) {
        WaitForSingleObject((HANDLE)(ULONG_PTR)wcstoul(argv[2], 0, 10), INFINITE);
        restoreCursors(); return 0;
    }
    HANDLE mtx = CreateMutexW(0, TRUE, L"MeoChuot.Running");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(0, L"Mèo đang chạy rồi. Tìm biểu tượng mèo ở góc phải thanh tác vụ (có thể nằm trong mũi tên ^).", APP, MB_ICONINFORMATION);
        return 0;
    }
    GdiplusStartupInput gi; ULONG_PTR tok; if (GdiplusStartup(&tok, &gi, 0) != Ok) return 1;
    coat = getReg(L"Look", 0, (DWORD)coats().size() - 1); sizeIdx = getReg(L"Size", 1, 2); keepArrow = getReg(L"KeepArrow", 0, 1);
    trayIcon = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);

    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = L"MeoChuot"; RegisterClassW(&wc);
    DWORD ex = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    catWnd = CreateWindowExW(ex, L"MeoChuot", APP, WS_POPUP, 0, 0, 1, 1, 0, 0, inst, 0);
    ballWnd = CreateWindowExW(ex, L"MeoChuot", L"Bóng", WS_POPUP, 0, 0, 1, 1, 0, 0, inst, 0);
    if (!catWnd || !ballWnd) return 1;
    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    RAWINPUTDEVICE rd = {1, 2, RIDEV_INPUTSINK, catWnd}; RegisterRawInputDevices(&rd, 1, sizeof rd);
    RegisterHotKey(catWnd, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'M');
    startGuard(); applyCursors(); tray(NIM_ADD);
    tPrev = clockNow(); tick();
    ShowWindow(catWnd, SW_SHOWNOACTIVATE); ShowWindow(ballWnd, SW_SHOWNOACTIVATE);
    SetTimer(catWnd, 1, 10, 0);
    MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    catS.release(); ballS.release(); GdiplusShutdown(tok); CloseHandle(mtx);
    return 0;
}
