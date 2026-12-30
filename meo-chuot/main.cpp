// Mèo Chuột: chú mèo hoặc bé rồng đuổi theo quả bóng nằm ngay chỗ con trỏ, trên toàn màn hình Windows.
// Không cài hook bàn phím/chuột, không dùng mạng.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <algorithm>
#include <string>
#include "rong.h"
#include <shellapi.h>
#include <shellscalingapi.h>
#include <dwmapi.h>

static const wchar_t *APP = L"Mèo Chuột", *KEY = L"Software\\MeoChuot",
                     *RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
enum { WM_TRAY = WM_APP + 1, ID_COAT = 100, ID_RONG = 150, ID_SIZE = 200, ID_PAUSE = 300, ID_ARROW, ID_AUTO, ID_HIDE, ID_EXIT };
static const float SIZES[3] = {0.6f, 0.85f, 1.2f};
static const wchar_t *SIZE_NAMES[3] = {L"Nhỏ", L"Vừa", L"To"};

static HINSTANCE inst;
static HWND catWnd, ballWnd;
static UINT taskbarCreated;
static HICON trayIcon;
static DWORD coat = 0, sizeIdx = 1, keepArrow = 0;
static int be = 0;                                  // bé rồng đang chọn trong BES, -1: mèo
static bool paused = false, hidden = false;         // hidden: bé trốn, chỉ còn quả bóng

// ---- Cửa sổ trong suốt ----
struct Surface {
    HDC dc = 0; HBITMAP bmp = 0; HGDIOBJ old = 0; DWORD *px = 0; int w = 0, h = 0, n = 2;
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
        n = w <= 100 ? 3 : 2;
        hi.resize(size_t(w) * h * n * n);
    }
    void release() { if (dc) { SelectObject(dc, old); DeleteObject(bmp); DeleteDC(dc); dc = 0; } }
    // Vẽ to gấp 2-3 lần rồi thu nhỏ cho nét mượt
    template <class F> void paint(F f) {
        std::fill(hi.begin(), hi.end(), 0);
        { Bitmap b(w * n, h * n, w * n * 4, PixelFormat32bppPARGB, (BYTE *)hi.data()); Graphics g(&b); f(g, n); g.Flush(FlushIntentionSync); }
        const DWORD mul = 65536 / (n * n) + 1;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            DWORD rb = 0, ag = 0;
            for (int j = 0; j < n; j++) {
                const DWORD *a = &hi[(size_t(y) * n + j) * w * n + x * n];
                for (int i = 0; i < n; i++) { rb += a[i] & 0xFF00FF; ag += (a[i] >> 8) & 0xFF00FF; }
            }
            if (!ag) { px[y * w + x] = 0; continue; }
            auto avg = [&](DWORD v) { return (v * mul) >> 16; };
            px[y * w + x] = avg(rb & 0xFFFF) | avg(ag & 0xFFFF) << 8 | avg(rb >> 16) << 16 | avg(ag >> 16) << 24;
        }
    }
    void show(HWND wnd, int x, int y, BYTE alpha = 255) {
        POINT p = {x, y}, z = {0, 0}; SIZE s = {w, h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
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
static Rong3D rong;
static BaoLa bao;
static float hien = 1;                              // độ hiện của bé, 0: biến mất hẳn
static float catX, catY, velX, velY, swayV, scale_, ballAngle, turn, rollSpeed;
static bool faceLeft, wasDown, dragging, ready, pendingHit;
static POINT last, press;
static double now_, tPrev, tActive, tWheel = -10, tHit = -10, tImpact = -10, tTop, tDraw;
static const float HIT_LEN = .5f;

static double clockNow() {
    static LARGE_INTEGER f; LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c); return double(c.QuadPart) / f.QuadPart;
}
static float scaleAt(POINT p) {
    UINT dx = 96, dy = 96; GetDpiForMonitor(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &dx, &dy);
    return SIZES[sizeIdx] * dx / 96;
}
// Lò xo tắt dần: có đà, không giật dù nhịp khung hình thay đổi
static void spring(float &x, float &v, float target, float w, float dt) {
    float d = x - target, q = (v + w * d) * dt, e = expf(-w * dt);
    x = target + (d + q) * e; v = (v - w * q) * e;
}
static float ease(float rate, float dt) { return 1 - expf(-rate * dt); }
static float clampf(float v, float a) { return std::max(-a, std::min(a, v)); }

// Nháy chuột phải 3 lần liên tiếp: bé trốn đi, chỉ còn quả bóng. Nháy 3 lần nữa: bé hiện lại
static bool phaiGiu; static double phaiLuc = -10;   // cú nháy phải đang giữ đã được đếm chưa
static void nhayPhai() {
    static double t[2] = {-10, -10}; static POINT at[2];
    double n = phaiLuc = clockNow(); phaiGiu = true;
    double kip = GetDoubleClickTime() / 1000.; POINT p; GetCursorPos(&p);
    auto gan = [&](POINT a) { return std::max(abs(a.x - p.x), abs(a.y - p.y)) < 24; };
    if (n - t[1] < kip && t[1] - t[0] < kip && gan(at[0]) && gan(at[1])) { hidden = !hidden; t[0] = t[1] = -10; return; }
    t[0] = t[1]; at[0] = at[1]; t[1] = n; at[1] = p;
}

static void tick() {
    if (paused) return;
    POINT m; if (!GetCursorPos(&m)) return;            // màn hình khoá
    now_ = clockNow();
    float dt = float(std::min(0.05, now_ - tPrev)); tPrev = now_;
    if (dt <= 0) return;
    float sc = scaleAt(m); bool redraw = sc != scale_; scale_ = sc;
    if (!ready) { ready = true; last = m; catX = m.x - BALL_X * sc * (faceLeft ? -1 : 1); catY = m.y + BALL_R * sc; velX = velY = 0; tActive = now_; redraw = true; }

    // Di chuột: bóng lăn theo, mèo quay mặt về hướng bóng chạy
    int dx = m.x - last.x, dy = m.y - last.y; last = m;
    bool moved = dx || dy;
    static double tMove; static float yaw = 45;
    if (moved) {
        tActive = tMove = now_;
        ballAngle = fmodf(ballAngle + dx / (BALL_R * sc) * 180 / PI, 360);
        turn = clampf(turn + dx, 60);
        if (turn < -30) faceLeft = true; else if (turn > 30) faceLeft = false;
    }
    float dir = faceLeft ? -1 : 1;
    static float faceV; spring(cat.face, faceV, dir, 15, dt);

    // Bấm: đập bóng. Giữ và kéo: thôi đập, chạy theo bóng
    bool down = (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8000;
    static bool phaiCu; bool phai = GetAsyncKeyState(VK_RBUTTON) & 0x8000;
    if (phai && !phaiCu && !phaiGiu) nhayPhai();
    phaiCu = phai;
    if ((down && !wasDown) || pendingHit) {
        if (now_ - tHit > .12) { tHit = now_; tImpact = now_ + HIT_LEN * .48f; }
        press = m; dragging = false; tActive = now_; tWheel = -10;
    }
    pendingHit = false; wasDown = down;
    if (down) {
        tActive = now_;
        if (std::max(abs(m.x - press.x), abs(m.y - press.y)) > 6) dragging = true;
    } else dragging = false;
    if (dragging) { tHit = -10; if (tImpact > now_) tImpact = -10; }
    float h = float(now_ - tHit) / HIT_LEN;
    cat.hit = h < 1 ? h : -1;

    // Đuổi theo bóng
    float denX = -cat.face * BALL_X, denY = BALL_R;
    // Diễn riêng của rồng: cuộn chuột thì bay xoay tít; quay chuột vòng vòng thì chóng mặt, bung bão lá rồi ngất
    static double tSay = -1; static float mvX, mvY, yawTo = 45, yawV, dat = 45, vong, gocCu, chieu = 1;
    enum { TINH, BAO, CHAO, NGA, NAM_IM, DAY } say = TINH; float ts = float(now_ - tSay);
    static const float MOC[] = {1.7f, 3.1f, 4.1f, 7.2f, 7.9f};                                      // lúc kết thúc của từng cảnh
    static bool xoayTit;
    if (be < 0) tSay = -1;
    if (be >= 0) {
        mvX += (dx / dt / sc - mvX) * ease(16, dt); mvY += (dy / dt / sc - mvY) * ease(16, dt);
        const float mv = hypotf(mvX, mvY), gocMv = atan2f(mvX, mvY) * 180 / PI;
        float lg = gocLech(gocMv - gocCu); gocCu = gocMv; vong *= expf(-dt / 2);
        if (mv > 250 && fabsf(lg) < 100 && tSay < 0 && !hidden) vong += lg;                          // tổng góc đã quay, cùng chiều mới cộng dồn
        if (tSay < 0 && fabsf(vong) > 750) { tSay = now_; ts = 0; chieu = vong > 0 ? 1 : -1; vong = 0; }
        if (tSay >= 0) { int i = 0; while (i < 5 && ts >= MOC[i]) i++; if (i == 5) { tSay = -1; tActive = now_; } else say = decltype(say)(BAO + i); }
        if (say != TINH) { tHit = -10; cat.hit = -1; tWheel = -10; tActive = now_; }

        const bool cuon = now_ - tWheel < .3;
        if (cuon || say == BAO) {
            if (cuon) chieu = rollSpeed > 0 ? 1 : -1;
            yawV += (chieu * (say == BAO ? 900 : 640) - yawV) * ease(9, dt); yaw = gocLech(yaw + yawV * dt); xoayTit = true;
        } else {
            if (say != TINH) { yaw = yawTo = dat < 0 ? -45 : 45; yawV = 0; xoayTit = false; }
            else if (xoayTit) { float toi = gocLech(yaw + yawV * .11f); yawTo = fabsf(gocLech(toi - 45)) < fabsf(gocLech(toi + 45)) ? 45 : -45; xoayTit = false; tMove = now_ - 1; }
            // Rồng xoay người theo hướng chuột đi: xuống thì nhìn thẳng, lên thì quay lưng, ngang thì hơi nghiêng cho thấy mặt
            else if (cat.hit < 0 && mv > 90) {
                float a = gocMv, g = fabsf(a); g = g < 90 ? g * 65 / 90 : 65 + (g - 90) * 115 / 90; a = copysignf(g, a);
                if (fabsf(gocLech(a - yawTo)) > 4) yawTo = roundf(a / 5) * 5;
            } else if (cat.hit >= 0 || now_ - tMove > .25) yawTo = yaw < 0 ? -45 : 45;               // đứng yên: quay mặt ra cho dễ thương
            float lech = gocLech(yaw - yawTo); spring(lech, yawV, 0, cat.hit >= 0 ? 30 : 13, dt); yaw = gocLech(yawTo + lech); dat = yaw;
        }
        float si = sinf(dat * PI / 180), co = cosf(dat * PI / 180);                                 // lúc xoay tít thì giữ nguyên chỗ đứng
        denX = -BALL_X * clampf(si / .7071f, 1); denY += co > .7071f ? -14 * (co - .7071f) / .2929f : co < 0 ? 42 * co * co : 0;
        faceLeft = yaw < 0; cat.face = dir = faceLeft ? -1 : 1; faceV = turn = 0;
        if (say > BAO) { denX = (catX - m.x) / sc; denY = (catY - m.y) / sc; velX = velY = 0; }       // choáng rồi thì nằm tại chỗ, không đuổi nữa
    }
    spring(catX, velX, m.x + denX * sc, 18, dt);
    spring(catY, velY, m.y + denY * sc, 18, dt);
    float speed = hypotf(velX, velY) / sc, along = velX / sc * dir;
    float want = speed < 14 ? 0 : std::min(1.f, .3f + speed / 380);
    cat.run += (want - cat.run) * ease(want > cat.run ? 14 : 8, dt);
    if (cat.run < .004f) cat.run = 0;
    cat.gait = fmodf(cat.gait + dt * (cat.run > 0 ? 6 + 14 * cat.run : 0), 2 * PI);
    // đuôi có quán tính, lắc thêm một nhịp khi dừng
    for (int i = 0; i < 4; i++) { swayV += (150 * (clampf(along / 55, 11) - cat.sway) - 11 * swayV) * dt / 4; cat.sway += swayV * dt / 4; }
    cat.lean += (clampf(velY / sc / 45, 9) - cat.lean) * ease(10, dt);
    float bx = (m.x - catX) / sc * dir - 24, by = (m.y - catY) / sc + 46, bl = std::max(1.f, hypotf(bx, by));
    cat.lookX += (bx / bl - cat.lookX) * ease(12, dt); cat.lookY += (by / bl - cat.lookY) * ease(12, dt);

    // Lăn: thôi cuộn thì lăn nốt cho trọn vòng rồi mới đứng dậy
    static float spin;
    if (be >= 0) cat.roll = spin = 0;
    bool wheel = be < 0 && now_ - tWheel < .3;
    if (wheel) { spin += (rollSpeed - spin) * ease(14, dt); cat.roll += spin * dt; }
    else if (cat.roll) {
        float goal = (spin >= 0 ? ceilf(cat.roll / 360 - .12f) : floorf(cat.roll / 360 + .12f)) * 360;
        spring(cat.roll, spin, goal, 11, dt);
        if (fabsf(cat.roll - goal) < .5f) cat.roll = spin = 0;
    }
    bool rolling = wheel || fabsf(remainderf(cat.roll, 360)) > 25;

    cat.t = fmodf(cat.t + dt, 3600); cat.coat = coat;
    double idle = now_ - tActive;
    Pose p = rolling ? ROLL : (cat.hit >= 0 || cat.run > .08f || idle < .6) ? STAND : idle < 6 ? SIT : SLEEP;
    if (p != cat.pose) { cat.pose = p; cat.pop = 1; }
    cat.pop *= expf(-12 * dt);
    float k = ease(p == ROLL ? 20 : p == STAND ? 15 : p == SIT ? 9 : 4.5f, dt);
    for (int i = 0; i < 4; i++) cat.w[i] += ((i == p) - cat.w[i]) * k;

    // Chạy nhảy: tối đa ~70 hình/giây. Đã ngồi yên: 30, ngủ: 20, cho đỡ tốn máy
    static int beCu = -2; if (be != beCu) { beCu = be; redraw = true; }
    if (be >= 0) {
        // chậm thì đi, nhanh thì bay; chậm lại một lúc thì đáp xuống
        static double tNhanh; if (speed > 260) tNhanh = now_;
        bool datDat = dragging || cat.hit >= 0 || say > BAO, tit = say == BAO || now_ - tWheel < .3;
        if (tit) { rong.bay = true; tNhanh = now_; } else if (datDat || now_ - tNhanh > .22) rong.bay = false; else if (speed > 620) rong.bay = true;
        spring(rong.cao, rong.caoV, rong.bay ? 1 + .07f * sinf(cat.t * 6) : 0, datDat ? 20 : rong.bay ? 9 : 8, dt);
        rong.dien = say == CHAO ? CHOANG : say == NGA || say == DAY ? NGAT : say == NAM_IM ? NAM : -1;
        rong.dienF = say == CHAO ? fmodf(ts / 1.1f, 1) * CLIP_N[CHOANG] : say == NGA ? (ts - MOC[1]) * CLIP_N[NGAT] : say == DAY ? (1 - (ts - MOC[3]) / .7f) * CLIP_N[NGAT] * .62f
                   : CLIP_N[NAM] * (.5f - .5f * cosf((ts - MOC[2]) * 2.6f));
        // lá cuốn quanh bé, bung ra một phát trước khi rơi xuống
        static int bungRoi; if (say != BAO) bungRoi = 0;
        if (say == BAO) { if (ts < 1.35f) bao.cuon(60, dt, 55, rong.cao * CAO); else if (!bungRoi) { bungRoi = 1; bao.bung(64); } }
        else if (tit) bao.cuon(12, dt, 24, rong.cao * CAO);
        static double tRoi; if (say == NAM_IM && now_ - tRoi > .45) { tRoi = now_; bao.roi(); }
        bao.sao += ((say == CHAO || say == NGA || say == NAM_IM) - bao.sao) * ease(7, dt);
        const float nga = say == NGA ? smooth((ts - MOC[1]) / .55f) : say == NAM_IM ? 1 : say == DAY ? 1 - smooth((ts - MOC[3]) / .5f) : 0;
        bao.saoX = dir * (26 + 12 * nga); bao.saoY = -104 + 4 * nga;
        bao.buoc(dt, chieu);
        rong.buoc(cat, dt, yaw, speed);
    }
    float hienCu = hien; hien = hidden ? std::max(0.f, hien - dt / .22f) : std::min(1.f, hien + dt / .22f);
    bool calm = !(be >= 0 && (rong.dangDoi() || bao.co())) && hien == hienCu && (cat.w[SLEEP] > .995f || cat.w[SIT] > .995f) && !moved && fabsf(cat.face - dir) < .01f;
    if (redraw || now_ - tDraw >= (!calm ? be >= 0 ? .006 : .0125 : p == SLEEP ? .05 : .03)) {
        tDraw = now_;
        float fx, fy, ix, iy; BYTE alpha = BYTE(255 * smooth(hien));
        // phần lẻ của toạ độ được vẽ vào hình, nên chạy chậm cũng không khựng từng điểm ảnh
        static BYTE alphaCu = 255; bool xoa = !alpha && alphaCu; alphaCu = alpha;
        if (!alpha) { if (xoa) catS.show(catWnd, int(catX), int(catY), 0); }
        else if (be >= 0 && rong.chuanBi(inst, BES[be].id, sc)) {
            const float rs = rong.s(); const bool fx_ = bao.co(); const float ow = fx_ ? FX_OX : RONG_OX, oh = fx_ ? FX_OY : RONG_OY;
            catS.size(int((fx_ ? FX_W : RONG_W) * rs + 2), int((fx_ ? FX_H : RONG_H) * rs + 2));
            const int gx = int(ow * rs), gy = int(oh * rs); ix = roundf(catX) - gx; iy = roundf(catY) - gy;
            std::fill(catS.px, catS.px + size_t(catS.w) * catS.h, 0); rong.veBong(catS.px, catS.w, catS.h, gx + (fx_ && rong.dien >= NGAT ? int((bao.saoX - (cat.face < 0 ? -26 : 26)) * 1.2f * rs) : 0), gy);
            auto them = [&](auto f) {
                Bitmap b(catS.w, catS.h, catS.w * 4, PixelFormat32bppPARGB, (BYTE *)catS.px); Graphics g(&b); quality(g);
                g.TranslateTransform(gx, gy); g.ScaleTransform(rs, rs); f(g); g.Flush(FlushIntentionSync);
            };
            if (fx_) them([](Graphics &g) { bao.ve(g, false); });
            rong.ve(catS.px, catS.w, catS.h, gx, gy);
            if (fx_) them([](Graphics &g) { bao.ve(g, true); });
            if (rong.ngu()) them([](Graphics &g) { g.ScaleTransform(cat.face < 0 ? -1 : 1, 1); g.TranslateTransform(ZZ_X, ZZ_Y); snore(g, cat.t); });
            catS.show(catWnd, int(ix), int(iy), alpha);
        } else if (be < 0) {
            catS.size(int(CAT_W * sc + 2), int(CAT_H * sc + 2));
            fx = catX - CAT_OX * sc; fy = catY - CAT_OY * sc; ix = floorf(fx); iy = floorf(fy);
            catS.paint([&](Graphics &g, int n) { g.TranslateTransform((fx - ix) * n, (fy - iy) * n); drawCat(g, cat, sc * n); });
            catS.show(catWnd, int(ix), int(iy), alpha);
        }
        static float ballSeen = -1; static POINT ballAt;
        // bóng: bẹp, nảy hai nhịp rồi rung nhẹ
        float u = float(now_ - tImpact), sq = 0, hop = 0;
        if (u > 0 && u < 1) {
            sq = u < .05f ? smooth(u / .05f) : cosf((u - .05f) * 2 * PI / .2f) * expf(-(u - .05f) * 9);
            if (u > .1f && u < .4f) hop = 15 * sinf(PI * (u - .1f) / .3f); else if (u >= .4f && u < .58f) hop = 4.5f * sinf(PI * (u - .4f) / .18f);
        }
        if (redraw || u < 1.1f || ballAngle != ballSeen || ballAt.x != m.x || ballAt.y != m.y) {   // bóng nằm yên thì khỏi vẽ lại
        ballSeen = ballAngle; ballAt = m;
        ballS.size(int(BALL_W * sc + 2), int(BALL_H * sc + 2));
        fx = m.x - BALL_OX * sc; fy = m.y - BALL_OY * sc; ix = floorf(fx); iy = floorf(fy);
        ballS.paint([&](Graphics &g, int n) { g.TranslateTransform((fx - ix) * n, (fy - iy) * n); drawBall(g, sc * n, ballAngle, sq, hop); });
        ballS.show(ballWnd, int(ix), int(iy));
        }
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
        tWheel = tActive = clockNow(); tHit = tImpact = -10;
        rollSpeed = up ? -720 : 720;       // cuộn lên thì lăn ngược lại
    }
    if (f & RI_MOUSE_RIGHT_BUTTON_DOWN && !paused && (!phaiGiu || clockNow() - phaiLuc > .045)) nhayPhai();
    if (f & RI_MOUSE_RIGHT_BUTTON_UP) { if (!phaiGiu && !paused) nhayPhai(); phaiGiu = false; }   // có khi chỉ nhận được lúc nhả
    if (f & (RI_MOUSE_LEFT_BUTTON_DOWN | RI_MOUSE_RIGHT_BUTTON_DOWN)) pendingHit = !wasDown;  // cú bấm quá nhanh
}

// ---- Khay hệ thống ----
static void tray(DWORD msg) {
    NOTIFYICONDATAW n = {sizeof n}; n.hWnd = catWnd; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    n.uCallbackMessage = WM_TRAY; n.hIcon = trayIcon;
    lstrcpynW(n.szTip, paused ? L"Mèo Chuột (đang nghỉ)" : L"Mèo Chuột", 128);
    if (msg == NIM_ADD) {
        n.uFlags |= NIF_INFO; n.dwInfoFlags = NIIF_USER; lstrcpynW(n.szInfoTitle, APP, 64);
        lstrcpynW(n.szInfo, L"Bé đã ra chơi! Bấm chuột phải vào biểu tượng này để đổi bé, đổi cỡ. Tắt hẳn: Ctrl+Alt+Q.", 256);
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
    AppendMenuW(a, MF_SEPARATOR, 0, 0);
    for (size_t i = 0; i < coats().size(); i++) AppendMenuW(a, be < 0 && i == coat ? MF_CHECKED : 0, ID_COAT + i, (std::wstring(L"Mèo: ") + coats()[i].name).c_str());
    for (int i = 0; i < 3; i++) AppendMenuW(b, i == (int)sizeIdx ? MF_CHECKED : 0, ID_SIZE + i, SIZE_NAMES[i]);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)a, L"Chọn bé"); AppendMenuW(m, MF_POPUP, (UINT_PTR)b, L"Kích cỡ");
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
        if (id >= ID_COAT && id < ID_COAT + coats().size()) { be = -1; setReg(L"Be", coat = id - ID_COAT); }
        else if (id >= ID_RONG && id < ID_RONG + BES.size()) { be = id - ID_RONG; setReg(L"Be", 1000 + BES[be].id); }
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
    DWORD chon = getReg(L"Be", 1000, 9999);             // từ 1000 là rồng, dưới là màu mèo
    for (size_t i = 0; i < BES.size(); i++) if (chon == 1000u + BES[i].id) be = (int)i;
    if (chon < coats().size()) { be = -1; coat = chon; }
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
    catS.release(); ballS.release(); GdiplusShutdown(tok); CloseHandle(mtx);
    return 0;
}
