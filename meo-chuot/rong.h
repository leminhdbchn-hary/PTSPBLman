// Rồng 3D: phát các khung hình đã quay sẵn từ mô hình 3D (rong/<mã>-<động tác>.jpg là màu, .png là độ trong suốt).
// Lúc di chuyển, bé được quay ở nhiều góc nên xoay người theo đúng hướng chuột đi.
#pragma once
#include <algorithm>
#include "draw.h"

struct Be { const wchar_t *name; int id; };                       // tài nguyên trong app.rc: id * 100 + động tác, độ trong: + 5000
static const std::vector<Be> BES = {{L"Rồng Lá Non", 9}};

enum Clip { DUNG, NGOI, NGU, NGOI_XUONG, NGU_XUONG, DAP, LAN, DI, BAY, CLIPS };      // thứ tự như trong quay/goi.py
const int GOC = 25, COT = 25;                                     // đi và bay: mỗi nhịp có 25 góc, 0 (chính diện) tới 180 độ (quay lưng)
const int CLIP_N[CLIPS] = {12, 22, 12, 16, 20, 26, 40, 14 * GOC, 12 * GOC};
const int KW = 270, KH = 192; const float KOX = 135, KOY = 172;   // khung gốc và điểm giữa bàn chân
const float KS = .625f;                                           // đơn vị vẽ trên mỗi điểm ảnh gốc
const float CAO = 24;                                             // bay cao chừng này
const float RONG_W = 176, RONG_OX = 88, RONG_OY = 142, RONG_H = 158;
const float ZZ_X = 8, ZZ_Y = -30;                                 // dời chữ Z của mèo lên đầu rồng

inline float gocLech(float a) { return remainderf(a, 360); }

// Mọi khung hình đã thu về đúng cỡ trên màn hình
struct Kho {
    struct Khung { int x, y, w, h; size_t at; };                  // x, y tính từ điểm giữa bàn chân
    std::vector<DWORD> px; std::vector<Khung> kh; int dau[CLIPS]; float s = 0; int id = 0, cx = 0, cy = 0, h = 0; bool ok = false;

    static Bitmap *nap(HINSTANCE inst, int id) {
        HRSRC r = FindResourceW(inst, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA); if (!r) return 0;
        DWORD n = SizeofResource(inst, r); HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, n); if (!m) return 0;
        memcpy(GlobalLock(m), LockResource(LoadResource(inst, r)), n); GlobalUnlock(m);
        IStream *st = 0; if (CreateStreamOnHGlobal(m, TRUE, &st)) { GlobalFree(m); return 0; }
        Bitmap *b = Bitmap::FromStream(st); st->Release();
        if (b && b->GetLastStatus() != Ok) { delete b; b = 0; }
        return b;
    }
    void dung(HINSTANCE inst) {
        const float u = KS * s; cx = int(ceilf(KOX * u)); cy = int(ceilf(KOY * u)); h = cy + int(ceilf((KH - KOY) * u)); const int w = 2 * cx;
        std::vector<DWORD> goc(KW * KH), nho(w * h);
        for (int c = 0; c < CLIPS; c++) {
            dau[c] = (int)kh.size();
            std::unique_ptr<Bitmap> mau(nap(inst, id * 100 + c)), trong(nap(inst, id * 100 + c + 5000)); if (!mau || !trong) return;
            for (int hang = 0; hang * COT < CLIP_N[c]; hang++) {
                BitmapData a = {}, b = {}; Rect r(0, hang * KH, KW * COT, KH);
                r.Width = std::min<int>(r.Width, mau->GetWidth());
                if (mau->LockBits(&r, ImageLockModeRead, PixelFormat32bppRGB, &a) != Ok) return;
                if (trong->LockBits(&r, ImageLockModeRead, PixelFormat32bppRGB, &b) != Ok) { mau->UnlockBits(&a); return; }
                for (int i = 0; i < COT && hang * COT + i < CLIP_N[c]; i++) {
                    for (int y = 0; y < KH; y++) {
                        const DWORD *p = (DWORD *)((BYTE *)a.Scan0 + y * a.Stride) + i * KW, *q = (DWORD *)((BYTE *)b.Scan0 + y * b.Stride) + i * KW;
                        for (int x = 0; x < KW; x++) {
                            DWORD al = q[x] & 255, v = p[x];
                            goc[y * KW + x] = al << 24 | ((v >> 16 & 255) * al / 255) << 16 | ((v >> 8 & 255) * al / 255) << 8 | (v & 255) * al / 255;
                        }
                    }
                    std::fill(nho.begin(), nho.end(), 0);
                    { Bitmap src(KW, KH, KW * 4, PixelFormat32bppPARGB, (BYTE *)goc.data()), dst(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)nho.data()); Graphics g(&dst);
                      g.SetInterpolationMode(InterpolationModeHighQualityBilinear); g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
                      g.DrawImage(&src, RectF(cx - KOX * u, cy - KOY * u, KW * u, KH * u), 0, 0, KW, KH, UnitPixel); g.Flush(FlushIntentionSync); }
                    int x0 = w, x1 = 0, y0 = h, y1 = 0;            // chỉ giữ phần có hình
                    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (nho[y * w + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x + 1); y0 = std::min(y0, y); y1 = std::max(y1, y + 1); }
                    if (x1 <= x0) x0 = x1 = y0 = y1 = 0;
                    kh.push_back({x0 - cx, y0 - cy, x1 - x0, y1 - y0, px.size()});
                    for (int y = y0; y < y1; y++) px.insert(px.end(), nho.begin() + y * w + x0, nho.begin() + y * w + x1);
                }
                mau->UnlockBits(&a); trong->UnlockBits(&b);
            }
        }
        ok = true;
    }
};

class Rong3D {
    struct Lop { int k; bool lat; float w; };                     // khung, lật gương, tỉ lệ góp vào hình
    std::unique_ptr<Kho> kho; Kho *moi = 0; HANDLE luong = 0; HINSTANCE inst = 0;
    std::vector<WORD> t, truoc; bool coTruoc = false;
    Clip c = DUNG; float f = 0, luc = 0, nhip = 0, vo = 0, mo = 0; bool doiClip = false; Lop lop[8]; int nl = 0;
    static DWORD WINAPI chay(void *p) { Rong3D *r = (Rong3D *)p; r->moi->dung(r->inst); return 0; }

    void them(Clip q, int i, bool lat, float w) { if (w > .015f && nl < 8) lop[nl++] = {(q << 16) | i, lat, w}; }
    void themNhip(Clip q, float f, bool lat, float w, bool vong) {   // hoà hai khung kề nhau
        int N = CLIP_N[q]; f = vong ? fmodf(fmodf(floorf(f + .5f), N) + N, N) : std::max(0.f, std::min(N - 1.f, f));
        int i = std::min(int(f), N - 1); float t = f - i; them(q, i, lat, w * (1 - t)); them(q, std::min(i + 1, N - 1), lat, w * t);
    }
    void themGoc(Clip q, float pha, float yaw, float w) {          // hoà hai góc và hai nhịp kề nhau
        bool lat = yaw < 0; int P = CLIP_N[q] / GOC; if (lat && q == DI) pha += .5f;                 // soi gương thì chân trái thành chân phải
        pha = (pha - floorf(pha)) * P; int p = int(pha) % P; float tp = pha - floorf(pha), g = std::min(180.f, fabsf(yaw)) / 180 * (GOC - 1);
        int a = std::min(int(g), GOC - 2); float ta = g - a;
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) them(q, (p + i) % P * GOC + a + j, lat, w * (i ? tp : 1 - tp) * (j ? ta : 1 - ta));
    }
public:
    float cao = 0, caoV = 0; bool bay = false;
    ~Rong3D() { if (luong) { WaitForSingleObject(luong, INFINITE); CloseHandle(luong); delete moi; } }
    // Nạp hình ở luồng riêng để chuột không bị khựng; chưa xong thì tạm dùng cỡ cũ
    bool chuanBi(HINSTANCE h, int ma, float s) {
        if (luong && WaitForSingleObject(luong, 0) == WAIT_OBJECT_0) { CloseHandle(luong); luong = 0; kho.reset(moi); moi = 0; coTruoc = false; }
        if (!luong && (!kho || kho->id != ma || kho->s != s)) {
            moi = new Kho; moi->id = ma; moi->s = s; inst = h; luong = CreateThread(0, 0, chay, this, 0, 0);
            if (!luong) { delete moi; moi = 0; }
        }
        return kho && kho->ok;
    }
    float s() const { return kho->s; }
    // yaw: hướng mặt (độ), 0 nhìn thẳng, 90 sang phải, 180 quay lưng; toc: tốc độ của bé
    void buoc(const CatState &m, float dt, float yaw, float toc) {
        luc += dt; mo = std::max(0.f, mo - dt / (c == DI || c == BAY ? .06f : .16f));   // đang xoay thì hoà thật nhanh, kẻo thành bóng đôi
        nhip += dt * std::min(3.4f, 1.3f + toc / 260); nhip -= floorf(nhip);
        vo += dt * std::min(3.8f, 2.4f + toc / 1500); vo -= floorf(vo);
        const Clip cu = c; auto doi = [&](Clip k) { c = k; luc = 0; };
        auto lac = [](float t, int n) { float m = fmodf(t, 2.f * (n - 1)); return m < n - 1 ? m : 2 * (n - 1) - m; };   // xuôi rồi ngược
        const bool lat = yaw < 0; nl = 0;
        const bool xoay = fabsf(fabsf(yaw) - 45) > 1.5f;
        if (m.pose == ROLL || m.roll != 0) { c = LAN; f = m.roll / 360 * CLIP_N[LAN]; }
        else if (m.hit >= 0 && !xoay) { c = DAP; f = m.hit * CLIP_N[DAP]; }
        else if (bay || cao > .15f) c = BAY;
        else if (m.run > .08f || xoay) c = DI;
        else if (m.pose == STAND) { if (c != DUNG) doi(DUNG); f = lac(luc * 10, CLIP_N[DUNG]); }
        else {
            if (c != NGOI_XUONG && c != NGOI && c != NGU_XUONG && c != NGU) doi(NGOI_XUONG);
            if (c == NGOI_XUONG && (f = luc * CLIP_N[NGOI_XUONG] / .7f) >= CLIP_N[NGOI_XUONG] - 1) doi(NGOI);
            if (m.pose == SLEEP && c == NGOI) doi(NGU_XUONG);
            if (c == NGOI) f = lac(luc * 9, CLIP_N[NGOI]);
            if (c == NGU_XUONG && (f = luc * CLIP_N[NGU_XUONG] / 1.4f) >= CLIP_N[NGU_XUONG] - 1) doi(NGU);
            if (c == NGU) f = lac(luc * 5, CLIP_N[NGU]);
        }
        if (c != cu) { mo = 1; doiClip = true; }
        if (c == DI || c == BAY) {
            // đúng chính diện hoặc sau lưng: hoà hai nửa gương để lật không giật
            float a = fabsf(yaw), gan = std::min(a, 180 - a), k = gan < 4 ? .5f * (1 - gan / 4) : 0, p = c == DI ? nhip : vo;
            themGoc(c, p, yaw, 1 - k); if (k > 0) themGoc(c, p, lat ? a + 1e-3f : -a - 1e-3f, k);
        } else themNhip(c, f, lat, 1, c == LAN);                   // lăn nhanh: hoà hai khung sẽ thành bóng đôi nên chỉ lấy khung gần nhất
    }
    bool dangDoi() const { return luong || mo > 0 || cao > .01f || c == DI || c == BAY || c == NGOI_XUONG || c == NGU_XUONG; }
    bool ngu() const { return c == NGU; }
    // ox, oy: chỗ đặt chân trên mặt đất trong khung đích, tính bằng điểm ảnh lẻ
    void ve(DWORD *px, int W, int H, float ox, float oy) {
        const int cx = kho->cx, cy = kho->cy, w = 2 * cx, h = kho->h; const size_t N = size_t(w) * h * 4;
        if (t.size() != N) { t.assign(N, 0); coTruoc = false; }
        if (doiClip) { truoc = t; coTruoc = mo > 0 && coTruoc; doiClip = false; }                    // giữ hình vừa hiện để hoà sang động tác mới
        std::fill(t.begin(), t.end(), 0);
        const int moi = coTruoc ? int(256 * (1 - smooth(mo)) + .5f) : 256; int con = moi;
        float tong = 0; for (int q = 0; q < nl; q++) tong += lop[q].w;
        for (int q = 0; q < nl; q++) {
            const int k = q == nl - 1 ? con : std::min(con, int(moi * lop[q].w / tong + .5f)); con -= k; if (!k) continue;
            const Kho::Khung &a = kho->kh[kho->dau[lop[q].k >> 16] + (lop[q].k & 0xFFFF)];
            for (int y = 0; y < a.h; y++) {
                const DWORD *p = &kho->px[a.at + size_t(y) * a.w]; const int buoc = lop[q].lat ? -4 : 4;
                WORD *o = &t[(size_t(a.y + y + cy) * w + (lop[q].lat ? cx - a.x - 1 : cx + a.x)) * 4];
                for (int x = 0; x < a.w; x++, o += buoc) if (DWORD v = p[x]) { o[0] += (v & 255) * k; o[1] += (v >> 8 & 255) * k; o[2] += (v >> 16 & 255) * k; o[3] += (v >> 24) * k; }
            }
        }
        if (moi < 256) for (size_t i = 0; i < N; i++) t[i] += WORD(truoc[i] * DWORD(256 - moi) >> 8);
        coTruoc = true;
        // đặt vào khung với toạ độ lẻ, kèm bóng đổ: bay càng cao bóng càng nhỏ và nhạt
        const float s = kho->s, oyc = oy - cao * CAO * s, rx = (44 - 14 * cao) * s, ry = (8 - 2.5f * cao) * s, dam = .34f - .16f * cao;
        const int ix = int(floorf(ox)), iy = int(floorf(oyc)); const DWORD fx = DWORD((ox - ix) * 64), fy = DWORD((oyc - iy) * 64);
        const DWORD k[4] = {(64 - fx) * (64 - fy), fx * (64 - fy), (64 - fx) * fy, fx * fy};
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            const int i = x - ix + cx, j = y - iy + cy; DWORD v[4] = {};
            if (i >= 0 && j >= 0 && i <= w && j <= h) for (int z = 0; z < 4; z++) {
                const int a = i - (z & 1), b = j - (z >> 1); if (a < 0 || b < 0 || a >= w || b >= h || !k[z]) continue;
                const WORD *p = &t[(size_t(b) * w + a) * 4]; for (int e = 0; e < 4; e++) v[e] += p[e] * k[z];
            }
            for (int e = 0; e < 4; e++) v[e] = std::min<DWORD>(255, (v[e] + (1 << 19)) >> 20);
            const float dx = (x + .5f - ox) / rx, dy = (y + .5f - oy) / ry, d = dx * dx + dy * dy;
            const DWORD sh = d < 1 ? DWORD(255 * dam * (1 - d) * (1 - d * .4f) * (255 - v[3]) / 255) : 0;
            px[y * W + x] = (v[3] + sh) << 24 | (v[2] + sh * 24 / 255) << 16 | (v[1] + sh * 18 / 255) << 8 | (v[0] + sh * 40 / 255);
        }
    }
};
