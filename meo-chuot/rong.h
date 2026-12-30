// Rồng 3D: phát các khung hình đã quay sẵn từ mô hình 3D (rong/<mã>.jpg là màu, .png là độ trong suốt).
#pragma once
#include <algorithm>
#include "draw.h"

struct Be { const wchar_t *name; int id; };                       // id: mã tài nguyên trong app.rc
static const std::vector<Be> BES = {{L"Rồng Lá Non", 9}};

enum Clip { DUNG, NGOI, NGU, NGOI_XUONG, NGU_XUONG, CHAY, DAP, LAN, XOAY, CLIPS };   // thứ tự như trong quay/goi.py
const int CLIP_N[CLIPS] = {12, 22, 12, 12, 14, 20, 18, 40, 7}, KHUNG = 157, COT = 12;
const int KW = 300, KH = 240; const float KOX = 140, KOY = 218;   // khung gốc và điểm giữa bàn chân
const float KS = .5f;                                             // đơn vị vẽ trên mỗi điểm ảnh gốc
const int RONG_W = 164, RONG_H = 124; const float RONG_OX = 82, RONG_OY = 110;
const float ZZ_X = 8, ZZ_Y = -30;                                 // dời chữ Z của mèo lên đầu rồng

class Rong3D {
    struct Hinh { Clip c = DUNG; float f = 0; };
    std::vector<DWORD> kho, bongDo; int w = 0, h = 0, id = -1; float s = 0;
    Hinh nay, cu; float mo = 0, luc = 0; Clip truoc = CLIPS;
    struct Lop { const DWORD *p; int k; };                        // k: tỉ lệ góp vào hình, tổng 256

    static Bitmap *nap(HINSTANCE inst, int id) {
        HRSRC r = FindResourceW(inst, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA); if (!r) return 0;
        DWORD n = SizeofResource(inst, r); HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, n); if (!m) return 0;
        memcpy(GlobalLock(m), LockResource(LoadResource(inst, r)), n); GlobalUnlock(m);
        IStream *st = 0; if (CreateStreamOnHGlobal(m, TRUE, &st)) { GlobalFree(m); return 0; }
        Bitmap *b = Bitmap::FromStream(st); st->Release();
        if (b && b->GetLastStatus() != Ok) { delete b; b = 0; }
        return b;
    }
    void themLop(Lop *l, int &n, Hinh q, float a) const {
        int base = 0; for (int i = 0; i < q.c; i++) base += CLIP_N[i];
        int N = CLIP_N[q.c]; bool vong = q.c == CHAY || q.c == LAN;
        float f = vong ? fmodf(fmodf(q.f, N) + N, N) : std::max(0.f, std::min(N - 1.f, q.f));
        if (q.c == LAN) f = fmodf(floorf(f + .5f), N);            // lăn nhanh: hoà hai khung sẽ thành bóng đôi
        int i = std::min(int(f), N - 1), j = vong ? (i + 1) % N : std::min(i + 1, N - 1); int t = int((f - i) * a * 256 + .5f), k = int(a * 256 + .5f);
        l[n++] = {&kho[size_t(base + i) * w * h], k - t}; if (t) l[n++] = {&kho[size_t(base + j) * w * h], t};
    }
public:
    // Thu mọi khung về đúng cỡ trên màn hình một lần, sau đó phát lại rất nhẹ
    bool chuanBi(HINSTANCE inst, int ma, float scale) {
        if (ma == id && scale == s) return !kho.empty();
        id = ma; s = scale; w = int(ceilf(KW * KS * s)); h = int(ceilf(KH * KS * s));
        kho.clear(); bongDo.clear();
        std::unique_ptr<Bitmap> mau(nap(inst, ma)), trong(nap(inst, ma + 1000)); if (!mau || !trong) return false;
        const int W = KW * COT, H = KH * ((KHUNG + COT - 1) / COT);
        std::vector<DWORD> big(size_t(W) * H);
        { BitmapData a = {}, b = {}; Rect r(0, 0, W, H);
          if (mau->LockBits(&r, ImageLockModeRead, PixelFormat32bppRGB, &a) != Ok || trong->LockBits(&r, ImageLockModeRead, PixelFormat32bppRGB, &b) != Ok) return false;
          for (int y = 0; y < H; y++) {
              const DWORD *c = (DWORD *)((BYTE *)a.Scan0 + y * a.Stride), *d = (DWORD *)((BYTE *)b.Scan0 + y * b.Stride);
              for (int x = 0; x < W; x++) {
                  DWORD al = d[x] & 255, v = c[x]; if (!al) continue;
                  big[size_t(y) * W + x] = al << 24 | ((v >> 16 & 255) * al / 255) << 16 | ((v >> 8 & 255) * al / 255) << 8 | (v & 255) * al / 255;
              }
          }
          mau->UnlockBits(&a); trong->UnlockBits(&b); }
        kho.assign(size_t(w) * h * KHUNG, 0);
        for (int i = 0; i < KHUNG; i++) {
            Bitmap src(KW, KH, W * 4, PixelFormat32bppPARGB, (BYTE *)&big[size_t(i / COT) * KH * W + (i % COT) * KW]);
            Bitmap dst(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)&kho[size_t(i) * w * h]); Graphics g(&dst);
            g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
            g.DrawImage(&src, RectF(0, 0, KW * KS * s, KH * KS * s), 0, 0, KW, KH, UnitPixel); g.Flush(FlushIntentionSync);
        }
        bongDo.assign(size_t(w) * h, 0);
        { Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)bongDo.data()); Graphics g(&b); quality(g); g.ScaleTransform(s, s);
          softShadow(g, KOX * KS - 2, KOY * KS - 1, 40, 7, .36f); g.Flush(FlushIntentionSync); }
        return true;
    }
    // Chọn động tác theo trạng thái chung với mèo
    void buoc(const CatState &c, float dt) {
        const float xoay = 1 - fabsf(c.face); Hinh q = nay; luc += dt; mo = std::max(0.f, mo - dt / .14f);
        auto doi = [&](Clip k, float f) { q.c = k; q.f = f; luc = 0; };
        auto lac = [](float t, int n) { float m = fmodf(t, 2.f * (n - 1)); return m < n - 1 ? m : 2 * (n - 1) - m; };   // xuôi rồi ngược
        if (c.pose == ROLL || c.roll != 0) { if (q.c != LAN) doi(LAN, 0); q.f = c.roll / 360 * CLIP_N[LAN]; }
        else if (xoay > .06f) { if (q.c != XOAY) doi(XOAY, 0); q.f = xoay * CLIP_N[XOAY] - 1; }
        else if (c.hit >= 0) { if (q.c != DAP) doi(DAP, 0); q.f = c.hit * CLIP_N[DAP]; }
        else if (c.run > .08f) { if (q.c != CHAY) doi(CHAY, 0); q.f = c.gait / (2 * PI) * CLIP_N[CHAY]; }
        else if (c.pose == STAND) { if (q.c != DUNG) doi(DUNG, 0); q.f = lac(luc * 10, CLIP_N[DUNG]); }
        else {
            if (q.c != NGOI_XUONG && q.c != NGOI && q.c != NGU_XUONG && q.c != NGU) doi(NGOI_XUONG, 0);
            if (q.c == NGOI_XUONG && (q.f = luc * CLIP_N[NGOI_XUONG] / .7f) >= CLIP_N[NGOI_XUONG] - 1) doi(NGOI, 0);
            if (c.pose == SLEEP && q.c == NGOI) doi(NGU_XUONG, 0);
            if (q.c == NGOI) q.f = lac(luc * 9, CLIP_N[NGOI]);
            if (q.c == NGU_XUONG && (q.f = luc * CLIP_N[NGU_XUONG] / 1.4f) >= CLIP_N[NGU_XUONG] - 1) doi(NGU, 0);
            if (q.c == NGU) q.f = lac(luc * 5, CLIP_N[NGU]);
        }
        if (q.c != nay.c) { cu = nay; mo = 1; }                   // hoà từ động tác cũ sang động tác mới
        nay = q;
    }
    bool dangDoi() const { return mo > 0 || nay.c == NGOI_XUONG || nay.c == NGU_XUONG; }
    bool ngu() const { return nay.c == NGU; }
    // ox, oy: chỗ đặt chân rồng trong khung đích, tính bằng điểm ảnh lẻ
    void ve(DWORD *px, int W, int H, float ox, float oy, bool trai) const {
        Lop l[4]; int n = 0; float a = 1 - smooth(mo); themLop(l, n, nay, a); if (a < 1) themLop(l, n, cu, 1 - a);
        const float gx = KOX * KS * s, gy = KOY * KS * s;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            DWORD &out = px[y * W + x]; out = 0;
            float u = (trai ? ox - x - .5f : x + .5f - ox) + gx - .5f, v = y - oy + gy;
            int i = int(floorf(u)), j = int(floorf(v)); if (i < 0 || j < 0 || i >= w - 1 || j >= h - 1) continue;
            const DWORD fx = DWORD((u - i) * 64), fy = DWORD((v - j) * 64), k[4] = {(64 - fx) * (64 - fy), fx * (64 - fy), (64 - fx) * fy, fx * fy};
            const size_t at = size_t(j) * w + i, o[4] = {at, at + 1, at + w, at + w + 1};
            DWORD c[4] = {};
            for (int q = 0; q < n; q++) for (int z = 0; z < 4; z++) if (DWORD p = l[q].p[o[z]]) {
                DWORD m = k[z] * l[q].k >> 4;                     // tổng các m = 65536
                for (int b = 0; b < 4; b++) c[b] += (p >> (8 * b) & 255) * m;
            }
            DWORD sh[4] = {}; for (int z = 0; z < 4; z++) if (DWORD p = bongDo[o[z]]) for (int b = 0; b < 4; b++) sh[b] += (p >> (8 * b) & 255) * k[z];
            DWORD al = std::min<DWORD>(255, (c[3] + 32768) >> 16);
            for (int b = 0; b < 4; b++) out |= std::min<DWORD>(255, ((c[b] + 32768) >> 16) + (sh[b] >> 12) * (255 - al) / 255) << (8 * b);
        }
    }
};
