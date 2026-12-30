// Mèo Chuột: chú mèo hoặc bé rồng đuổi theo quả bóng nằm ngay chỗ con trỏ, trên toàn màn hình Windows.
// Không cài hook bàn phím/chuột, không dùng mạng.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <algorithm>
#include <string>
#include "meo.h"
#include <shellapi.h>
#include <shellscalingapi.h>
#include <dwmapi.h>

static const wchar_t *APP = L"Mèo Chuột", *KEY = L"Software\\MeoChuot",
                     *RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
enum { WM_TRAY = WM_APP + 1, ID_RONG = 150, ID_SIZE = 200, ID_PAUSE = 300, ID_ARROW, ID_AUTO, ID_HIDE, ID_EXIT };
static const wchar_t *SIZE_NAMES[3] = {L"Nhỏ", L"Vừa", L"To"};

static HINSTANCE inst;
static HWND catWnd, ballWnd;
static UINT taskbarCreated;
static HICON trayIcon;
static DWORD keepArrow = 0;

// ---- Cửa sổ trong suốt ----
struct Surface : NenVe {
    HDC dc = 0; HBITMAP bmp = 0; HGDIOBJ old = 0;
    void size(int W, int H) {
        if (W == w && H == h) return;
        release();
        w = W; h = H;
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        dc = CreateCompatibleDC(0);
        bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&px, 0, 0);
        old = SelectObject(dc, bmp);
        n = w <= 100 ? 3 : 2;
        hi.resize(size_t(w) * h * n * n);
    }
    void release() { if (dc) { SelectObject(dc, old); DeleteObject(bmp); DeleteDC(dc); dc = 0; } }
    void show(HWND wnd, int x, int y, BYTE alpha = 255) {
        POINT p = {x, y}, z = {0, 0}; SIZE s = {w, h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
        UpdateLayeredWindow(wnd, 0, &p, &s, dc, &z, 0, &bf, ULW_ALPHA);
    }
};

static double clockNow() {
    static LARGE_INTEGER f; LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c); return double(c.QuadPart) / f.QuadPart;
}
static float tiLeMan(POINT p) {
    UINT dx = 96, dy = 96; GetDpiForMonitor(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &dx, &dy);
    return dx / 96.f;
}
#include "dong.h"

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

static void onRaw(HRAWINPUT hr) {
    RAWINPUT r; UINT n = sizeof r;
    if (GetRawInputData(hr, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) == (UINT)-1 || r.header.dwType != RIM_TYPEMOUSE) return;
    USHORT f = r.data.mouse.usButtonFlags;
    if (f & RI_MOUSE_WHEEL) onCuon((SHORT)r.data.mouse.usButtonData > 0);
    onNut(f & RI_MOUSE_LEFT_BUTTON_DOWN, f & RI_MOUSE_RIGHT_BUTTON_DOWN, f & RI_MOUSE_RIGHT_BUTTON_UP);
}

// ---- Khay hệ thống ----
static void tray(DWORD msg) {
    NOTIFYICONDATAW n = {sizeof n}; n.hWnd = catWnd; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    n.uCallbackMessage = WM_TRAY; n.hIcon = trayIcon;
    lstrcpynW(n.szTip, paused ? L"Mèo Chuột (đang nghỉ)" : L"Mèo Chuột", 128);
    if (msg == NIM_ADD) {
        n.uFlags |= NIF_INFO; n.dwInfoFlags = NIIF_USER; lstrcpynW(n.szInfoTitle, APP, 64);
        lstrcpynW(n.szInfo, BES.size() > 1 ? L"Bé đã ra chơi! Bấm chuột phải vào biểu tượng này để đổi bé, đổi cỡ. Tắt hẳn: Ctrl+Alt+Q." : L"Mèo đã ra chơi! Bấm chuột phải vào biểu tượng này để đổi cỡ. Tắt hẳn: Ctrl+Alt+Q.", 256);
    }
    Shell_NotifyIconW(msg, &n);
}
static void setPaused(bool p) {
    paused = p; ready = false; tHit = tWheel = tImpact = -10;
    for (HWND w : {catWnd, ballWnd}) ShowWindow(w, p ? SW_HIDE : SW_SHOWNOACTIVATE);
    applyCursors(); tray(NIM_MODIFY);
}
static void menu() {
    HMENU m = CreatePopupMenu(), a = CreatePopupMenu(), b = CreatePopupMenu();
    for (size_t i = 0; i < BES.size(); i++) AppendMenuW(a, (int)i == be ? MF_CHECKED : 0, ID_RONG + i, BES[i].name);
    for (int i = 0; i < 3; i++) AppendMenuW(b, i == (int)sizeIdx ? MF_CHECKED : 0, ID_SIZE + i, SIZE_NAMES[i]);
    if (BES.size() > 1) AppendMenuW(m, MF_POPUP, (UINT_PTR)a, L"Chọn bé"); else DestroyMenu(a); AppendMenuW(m, MF_POPUP, (UINT_PTR)b, L"Kích cỡ");
    AppendMenuW(m, MF_SEPARATOR, 0, 0);
    AppendMenuW(m, keepArrow ? MF_CHECKED : 0, ID_ARROW, L"Giữ mũi tên chuột gốc");
    AppendMenuW(m, autoStart() ? MF_CHECKED : 0, ID_AUTO, L"Tự chạy khi mở máy");
    AppendMenuW(m, hidden ? MF_CHECKED : 0, ID_HIDE, L"Ẩn bé, chỉ để bóng\tNháy chuột phải 3 lần");
    AppendMenuW(m, paused ? MF_CHECKED : 0, ID_PAUSE, L"Tạm nghỉ\tCtrl+Alt+M");
    AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, ID_EXIT, L"Thoát\tCtrl+Alt+Q");
    POINT p; GetCursorPos(&p); SetForegroundWindow(catWnd);
    SetTimer(catWnd, 1, 10, 0);                        // menu có vòng lặp riêng, timer giữ cho mèo vẫn cử động
    TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, catWnd, 0); PostMessageW(catWnd, WM_NULL, 0, 0); KillTimer(catWnd, 1);
    DestroyMenu(m);
}
static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (w == catWnd && msg == taskbarCreated) { tray(NIM_ADD); return 0; }
    switch (msg) {
    case WM_TIMER: tick(); return 0;
    case WM_INPUT: onRaw((HRAWINPUT)lp); break;
    case WM_HOTKEY: if (wp == 2) DestroyWindow(catWnd); else setPaused(!paused); return 0;
    case WM_SETTINGCHANGE: case WM_DISPLAYCHANGE:      // Windows vừa nạp lại con trỏ
        if (w == catWnd && !paused && !keepArrow) applyCursors();
        break;
    case WM_TRAY:
        if (LOWORD(lp) == WM_RBUTTONUP) menu();
        else if (LOWORD(lp) == WM_LBUTTONDBLCLK) setPaused(!paused);
        return 0;
    case WM_COMMAND: {
        UINT id = LOWORD(wp);
        if (id >= ID_RONG && id < ID_RONG + BES.size()) { be = id - ID_RONG; setReg(L"Be", 1000 + BES[be].id); }
        else if (id >= ID_SIZE && id < ID_SIZE + 3) { setReg(L"Size", sizeIdx = id - ID_SIZE); ready = false; }
        else if (id == ID_ARROW) { setReg(L"KeepArrow", keepArrow = !keepArrow); applyCursors(); }
        else if (id == ID_HIDE) hidden = !hidden;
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
    if (GetLastError() == ERROR_ALREADY_EXISTS) {      // bản cũ đang chạy: bảo nó thoát êm rồi chạy thay
        bool xong = false;
        for (int i = 0; i < 50 && !xong; i++) {
            if (HWND cu = FindWindowW(L"MeoChuot", APP)) PostMessageW(cu, WM_CLOSE, 0, 0);
            CloseHandle(mtx); Sleep(100);
            mtx = CreateMutexW(0, TRUE, L"MeoChuot.Running"); xong = GetLastError() != ERROR_ALREADY_EXISTS;
        }
        if (!xong) { MessageBoxW(0, L"Bản cũ chưa tắt được. Mở Task Manager (Ctrl+Shift+Esc), tắt MeoChuot rồi mở lại.", APP, MB_ICONINFORMATION); return 0; }
        Sleep(400);                                    // chờ tiến trình canh của bản cũ trả con trỏ xong
    }
    GdiplusStartupInput gi; ULONG_PTR tok; if (GdiplusStartup(&tok, &gi, 0) != Ok) return 1;
    DWORD chon = getReg(L"Be", 1009, 9999); if (chon < 7) chon = 1100;   // bản cũ lưu màu mèo từ 0 đến 6
    for (size_t i = 0; i < BES.size(); i++) if (chon == 1000u + BES[i].id) be = (int)i;
    sizeIdx = getReg(L"Size", 1, 2); keepArrow = getReg(L"KeepArrow", 0, 1);
    trayIcon = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);

    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = L"MeoChuot"; RegisterClassW(&wc);
    DWORD ex = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    catWnd = CreateWindowExW(ex, L"MeoChuot", APP, WS_POPUP, 0, 0, 1, 1, 0, 0, inst, 0);
    ballWnd = CreateWindowExW(ex, L"MeoChuot", L"Bóng", WS_POPUP, 0, 0, 1, 1, 0, 0, inst, 0);
    if (!catWnd || !ballWnd) return 1;
    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    RAWINPUTDEVICE rd = {1, 2, RIDEV_INPUTSINK, catWnd}; RegisterRawInputDevices(&rd, 1, sizeof rd);
    RegisterHotKey(catWnd, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'M');
    RegisterHotKey(catWnd, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'Q');
    startGuard(); applyCursors(); tray(NIM_ADD);
    tPrev = clockNow(); tick();
    ShowWindow(catWnd, SW_SHOWNOACTIVATE); ShowWindow(ballWnd, SW_SHOWNOACTIVATE);
    for (MSG q;;) {
        while (PeekMessageW(&q, 0, 0, 0, PM_REMOVE)) {
            if (q.message == WM_QUIT) goto done;
            TranslateMessage(&q); DispatchMessageW(&q);
        }
        if (paused) { WaitMessage(); continue; }
        tick();
        if (cat.w[SLEEP] > .995f || cat.w[SIT] > .995f) { MsgWaitForMultipleObjects(0, 0, FALSE, 30, QS_ALLINPUT); if (now_ - tActive > .1) continue; }
        double t = clockNow();                         // chờ đúng nhịp làm tươi của màn hình
        if (FAILED(DwmFlush()) || clockNow() - t < .001) Sleep(6);
    }
done:
    catS.release(); ballS.release(); for (auto &x : bao.bong) for (auto &y : x) for (auto &z : y) z.reset();
    GdiplusShutdown(tok); CloseHandle(mtx);
    return 0;
}
