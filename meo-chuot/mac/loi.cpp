// Bé trên macOS: dùng lại nguyên phần vẽ và cử động của bản Windows.
#include <chrono>
#include "../meo.h"
#include "loi.h"

static HINSTANCE inst;
static const HWND catWnd = 1, ballWnd = 2;
struct Surface : NenVe {
    std::vector<DWORD> o;
    void size(int W, int H) { if (W == w && H == h) return; w = W; h = H; n = w <= 100 ? 3 : 2; o.assign(size_t(w) * h, 0); px = o.data(); hi.resize(size_t(w) * h * n * n); }
    void show(HWND cua, int x, int y, BYTE alpha = 255) { macHinh(cua, px, w, h, x, y, alpha); }
};
static double clockNow() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static float tiLeMan(POINT) { return 2; }
static bool GetCursorPos(POINT *p) { return macChuot(p->x, p->y); }
enum { VK_LBUTTON = 1, VK_RBUTTON = 2 };
static int GetAsyncKeyState(int nut) { return macNut() & nut ? 0x8000 : 0; }
static double GetDoubleClickTime() { return macKipNhay() * 1000; }
enum { HWND_TOPMOST, SWP_NOMOVE = 0, SWP_NOSIZE = 0, SWP_NOACTIVATE = 0 };
static void SetWindowPos(HWND, int, int, int, int, int, int) {}      // cửa sổ trên macOS đã có tầng riêng, luôn nổi
#include "../dong.h"

void beBatDau(const char *thuMuc, int ma, int co) {
    thuMucKhung() = thuMuc; for (int i = 0; i < beSo(); i++) if (BES[i].id == ma) be = i;
    if (co >= 0 && co < 3) sizeIdx = co;
    tPrev = clockNow();
}
void beNhip() { tick(); }
bool beYen() { return (cat.w[SLEEP] > .995f || cat.w[SIT] > .995f) && now_ - tActive > .1; }
void beCuon(bool len) { onCuon(len); }
void beNut(bool a, bool b, bool c) { onNut(a, b, c); }
int beSo() { return (int)BES.size(); }
const wchar_t *beTen(int i) { return BES[i].name; }
int beMa(int i) { return BES[i].id; }
int beChon() { return be; }
void beDoi(int i) { be = i; }
int beCo() { return (int)sizeIdx; }
void beDoiCo(int i) { sizeIdx = i; ready = false; }
bool beAn() { return hidden; }
void beDoiAn() { hidden = !hidden; }
bool beNghi() { return paused; }
void beDoiNghi() { paused = !paused; ready = false; tHit = tWheel = tImpact = -10; }
