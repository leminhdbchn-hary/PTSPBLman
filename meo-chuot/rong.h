// Phát các khung hình đã quay sẵn từ mô hình 3D (khung/<mã>-<động tác>.khung: nhiều hàng 25 khung, mỗi hàng là [độ dài][ảnh WebP]).
// Lúc di chuyển, bé được quay ở nhiều góc nên xoay người theo đúng hướng chuột đi.
#pragma once
#include <algorithm>
#include "draw.h"
#include "webp/src/webp/decode.h"

enum Chieu { LA, TUYET, SAO };                                    // thứ bay quanh lúc bé tung chiêu
struct Be { const wchar_t *name; int id; bool meo; Chieu chieu; };  // tài nguyên trong app.rc: id * 100 + động tác
static const std::vector<Be> BES = {
#ifndef CHI_MEO                                                   // bản chỉ có mèo: ./build.sh <file> meo
    {L"Rồng Lá Non", 9, false, LA}, {L"Rồng trắng Tuyết", 6, false, TUYET},
#endif
    {L"Mèo đen", 100, true, SAO}};    // mèo vẽ trực tiếp (meo.h), không có tài nguyên

enum Clip { DUNG, NGOI, NGU, NGOI_XUONG, NGU_XUONG, DAP, CHOANG, NGAT, NAM, LAN, DI, BAY, CLIPS };      // thứ tự như trong quay/goi.py
const int GOC = 37, COT = 25;                                     // đi và bay: mỗi nhịp có 37 góc, 0 (chính diện) tới 180 độ (quay lưng)
const int CLIP_N[CLIPS] = {12, 22, 12, 16, 20, 26, 24, 26, 10, 32, 16 * GOC, 16 * GOC};   // LAN: chỉ mèo có, vẽ trong meo.h
const int KW = 270, KH = 192; const float KOX = 135, KOY = 172;   // khung gốc và điểm giữa bàn chân
const float KS = .625f;                                           // đơn vị vẽ trên mỗi điểm ảnh gốc
const float CAO = 24;                                             // bay cao chừng này
const float RONG_W = 176, RONG_OX = 88, RONG_OY = 142, RONG_H = 158;
const float FX_W = 350, FX_H = 285, FX_OX = 175, FX_OY = 225;      // khung rộng hơn khi có lá bay quanh
const float ZZ_X = 8, ZZ_Y = -30;                                 // dời chữ Z của mèo lên đầu rồng

inline float gocLech(float a) { return remainderf(a, 360); }

// Mọi khung hình đã thu về đúng cỡ trên màn hình
struct Kho {
    struct Khung { int x, y, w, h; size_t at; };                  // x, y tính từ điểm giữa bàn chân
    struct Hang { int c, so; const BYTE *d; DWORD n; std::vector<DWORD> px; std::vector<Khung> kh; bool ok; };
    std::vector<Hang> hang; int dau[CLIPS];                        // dau: hàng đầu tiên của mỗi động tác, -1: bé này không có
    float s = 0; int id = 0, cx = 0, cy = 0, h = 0; bool ok = false; HINSTANCE inst = 0; volatile LONG ke = 0;

    static DWORD WINAPI tho(void *p) { Kho *k = (Kho *)p; for (;;) { size_t i = InterlockedIncrement(&k->ke) - 1; if (i >= k->hang.size()) return 0; k->mot(k->hang[i]); } }
    void dung() {
        const float u = KS * s; cx = int(ceilf(KOX * u)); cy = int(ceilf(KOY * u)); h = cy + int(ceilf((KH - KOY) * u));
        for (int c = 0; c < CLIPS; c++) {
            dau[c] = -1; HRSRC r = FindResourceW(inst, MAKEINTRESOURCEW(id * 100 + c), (LPCWSTR)RT_RCDATA); if (!r) continue;
            const BYTE *d = (const BYTE *)LockResource(LoadResource(inst, r)), *het = d + SizeofResource(inst, r); dau[c] = (int)hang.size();
            for (int so = 0; so * COT < CLIP_N[c]; so++) {
                DWORD n; if (d + 4 > het) return; memcpy(&n, d, 4); if (n > DWORD(het - d - 4)) return;
                hang.push_back({c, so, d + 4, n, {}, {}, false}); d += 4 + n;
            }
        }
        if (hang.empty()) return;
        SYSTEM_INFO si; GetSystemInfo(&si); const int L = std::max(1, std::min(3, int(si.dwNumberOfProcessors) - 1));   // chừa một nhân cho máy
        HANDLE t[2]; int nt = 0; for (; nt < L - 1; nt++) if (!(t[nt] = CreateThread(0, 0, tho, this, 0, 0))) break;
        tho(this); if (nt) WaitForMultipleObjects(nt, t, TRUE, INFINITE); for (int i = 0; i < nt; i++) CloseHandle(t[i]);
        ok = true; for (auto &b : hang) ok = ok && b.ok;
    }
    void mot(Hang &o) {
        const float u = KS * s; const int w = 2 * cx, N = std::min(COT, CLIP_N[o.c] - o.so * COT);
        WebPDecoderConfig cf; if (!WebPInitDecoderConfig(&cf) || WebPGetFeatures(o.d, o.n, &cf.input) || cf.input.width < N * KW || cf.input.height != KH) return;
        const int W = cf.input.width; std::vector<DWORD> goc(size_t(W) * KH), nho(w * h);
        cf.output.colorspace = MODE_bgrA; cf.output.is_external_memory = 1; cf.output.u.RGBA.rgba = (BYTE *)goc.data(); cf.output.u.RGBA.stride = W * 4; cf.output.u.RGBA.size = goc.size() * 4;
        if (WebPDecode(o.d, o.n, &cf) != VP8_STATUS_OK) return;
        for (int i = 0; i < N; i++) {
            std::fill(nho.begin(), nho.end(), 0);
            { Bitmap src(KW, KH, W * 4, PixelFormat32bppPARGB, (BYTE *)(goc.data() + i * KW)), dst(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)nho.data()); Graphics g(&dst);
              g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
              g.DrawImage(&src, RectF(cx - KOX * u, cy - KOY * u, KW * u, KH * u), 0, 0, KW, KH, UnitPixel); g.Flush(FlushIntentionSync); }
            int x0 = w, x1 = 0, y0 = h, y1 = 0;                    // chỉ giữ phần có hình
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (nho[y * w + x] >> 24 > 2) { x0 = std::min(x0, x); x1 = std::max(x1, x + 1); y0 = std::min(y0, y); y1 = std::max(y1, y + 1); }
            if (x1 <= x0) x0 = x1 = y0 = y1 = 0;
            o.kh.push_back({x0 - cx, y0 - cy, x1 - x0, y1 - y0, o.px.size()});
            for (int y = y0; y < y1; y++) o.px.insert(o.px.end(), nho.begin() + y * w + x0, nho.begin() + y * w + x1);
        }
        o.px.shrink_to_fit(); o.ok = true;
    }
};

class Rong3D {
    struct Lop { int k; bool lat; float w; };                     // khung, lật gương, tỉ lệ góp vào hình
    std::unique_ptr<Kho> kho; Kho *moi = 0; HANDLE luong = 0;
    std::vector<WORD> t, truoc; bool coTruoc = false;
    Clip c = DUNG; float f = 0, luc = 0, nhip = 0, vo = 0, mo = 0, vNhip = 0; bool doiClip = false; Lop lop[2]; int nl = 0;
    static DWORD WINAPI chay(void *p) { ((Rong3D *)p)->moi->dung(); return 0; }

    void them(Clip q, int i, bool lat, float w) { if (w > .015f && nl < 2) lop[nl++] = {(q << 16) | i, lat, w}; }
    void themNhip(Clip q, float f, bool lat, float w) {   // đứng yên cử động chậm: hoà hai khung kề nhau
        int N = CLIP_N[q]; f = std::max(0.f, std::min(N - 1.f, f));
        int i = std::min(int(f), N - 1); float t = f - i; them(q, i, lat, w * (1 - t)); them(q, std::min(i + 1, N - 1), lat, w * t);
    }
    void themGoc(Clip q, float pha, float yaw) {                   // lúc di chuyển
        bool lat = yaw < 0; const int P = CLIP_N[q] / GOC; if (lat && q == DI) pha += .5f;           // soi gương thì chân trái thành chân phải
        // hai khung kề nhau trong nhịp được nối mềm trong chốc lát, phần lớn thời gian vẫn là đúng một khung cho nét
        const float f = (pha - floorf(pha)) * P, u = smooth((f - floorf(f) - .25f) / .5f); const int i = int(f) % P, g = int(std::min(180.f, fabsf(yaw)) / 180 * (GOC - 1) + .5f);
        them(q, i * GOC + g, lat, 1 - u); them(q, (i + 1) % P * GOC + g, lat, u);
    }
public:
    float cao = 0, caoV = 0; bool bay = false; int dien = -1; float dienF = 0;   // dien: động tác diễn riêng (choáng, ngất)
    ~Rong3D() { if (luong) { WaitForSingleObject(luong, INFINITE); CloseHandle(luong); delete moi; } }
    // Nạp hình ở luồng riêng để chuột không bị khựng; chưa xong thì tạm dùng cỡ cũ
    bool chuanBi(HINSTANCE h, int ma, float s) {                   // ma: bé cần nạp
        if (luong && WaitForSingleObject(luong, 0) == WAIT_OBJECT_0) { CloseHandle(luong); luong = 0; kho.reset(moi); moi = 0; coTruoc = false; }
        if (!luong && (!kho || kho->id != ma || kho->s != s)) {
            moi = new Kho; moi->id = ma; moi->s = s; moi->inst = h; luong = CreateThread(0, 0, chay, this, 0, 0);
            if (!luong) { delete moi; moi = 0; }
        }
        return kho && kho->ok;
    }
    float s() const { return kho->s; }
    // yaw: hướng mặt (độ), 0 nhìn thẳng, 90 sang phải, 180 quay lưng; toc: tốc độ của bé
    void buoc(const CatState &m, float dt, float yaw, float toc) {
        luc += dt; mo = std::max(0.f, mo - dt / (c == DI || c == BAY ? .06f : .16f));   // đang xoay thì hoà thật nhanh, kẻo thành bóng đôi
        vNhip += (toc - vNhip) * (1 - expf(-6 * dt));           // nhịp chân, nhịp cánh đổi từ từ
        nhip += dt * std::min(1.7f, .9f + vNhip / 480); nhip -= floorf(nhip);
        vo += dt * std::min(2.0f, 1.45f + vNhip / 1800); vo -= floorf(vo);
        const Clip cu = c; auto doi = [&](Clip k) { c = k; luc = 0; };
        auto lac = [](float t, int n) { float m = fmodf(t, 2.f * (n - 1)); return m < n - 1 ? m : 2 * (n - 1) - m; };   // xuôi rồi ngược
        const bool lat = yaw < 0; nl = 0;
        const bool xoay = fabsf(fabsf(yaw) - 45) > 1.5f;
        if (dien >= 0) { c = Clip(dien); f = dienF; }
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
        if (c == DI || c == BAY) themGoc(c, c == DI ? nhip : vo, yaw); else themNhip(c, f, lat, 1);
    }
    bool dangDoi() const { return luong || dien >= 0 || mo > 0 || cao > .01f || c == DI || c == BAY || c == NGOI_XUONG || c == NGU_XUONG; }
    bool ngu() const { return c == NGU; }
    // Bóng đổ: bay càng cao bóng càng nhỏ và nhạt
    void veBong(DWORD *px, int W, int H, int ox, int oy) const {
        const float s = kho->s, rx = (44 - 14 * cao) * s, ry = (8 - 2.5f * cao) * s, dam = .34f - .16f * cao;
        for (int y = std::max(0, int(oy - ry)); y < std::min(H, int(oy + ry + 1)); y++) for (int x = std::max(0, int(ox - rx)); x < std::min(W, int(ox + rx + 1)); x++) {
            const float dx = (x + .5f - ox) / rx, dy = (y + .5f - oy) / ry, d = dx * dx + dy * dy; if (d >= 1) continue;
            const DWORD sh = DWORD(255 * dam * (1 - d) * (1 - d * .4f)); px[y * W + x] = sh << 24 | (sh * 24 / 255) << 16 | (sh * 18 / 255) << 8 | sh * 40 / 255;
        }
    }
    // Vẽ đè lên hình đã có. ox, oy: chỗ đặt chân trên mặt đất, tròn điểm ảnh để hình luôn nét
    void ve(DWORD *px, int W, int H, int ox, int oy) {
        const int cx = kho->cx, cy = kho->cy, w = 2 * cx, h = kho->h; const size_t N = size_t(w) * h * 4;
        if (t.size() != N) { t.assign(N, 0); coTruoc = false; }
        if (doiClip) { truoc = t; coTruoc = mo > 0 && coTruoc; doiClip = false; }                    // giữ hình vừa hiện để hoà sang động tác mới
        std::fill(t.begin(), t.end(), 0);
        const int moi = coTruoc ? int(256 * (1 - smooth(mo)) + .5f) : 256; int con = moi;
        float tong = 0; for (int q = 0; q < nl; q++) tong += lop[q].w;
        for (int q = 0; q < nl; q++) {
            const int k = q == nl - 1 ? con : std::min(con, int(moi * lop[q].w / tong + .5f)); con -= k; if (!k) continue;
            const int so = lop[q].k & 0xFFFF; const Kho::Hang &o_ = kho->hang[kho->dau[lop[q].k >> 16] + so / COT]; const Kho::Khung &a = o_.kh[so % COT];
            for (int y = 0; y < a.h; y++) {
                const DWORD *p = &o_.px[a.at + size_t(y) * a.w]; const int buoc = lop[q].lat ? -4 : 4;
                WORD *o = &t[(size_t(a.y + y + cy) * w + (lop[q].lat ? cx - a.x - 1 : cx + a.x)) * 4];
                for (int x = 0; x < a.w; x++, o += buoc) if (DWORD v = p[x]) { o[0] += (v & 255) * k; o[1] += (v >> 8 & 255) * k; o[2] += (v >> 16 & 255) * k; o[3] += (v >> 24) * k; }
            }
        }
        if (moi < 256) for (size_t i = 0; i < N; i++) t[i] += WORD(truoc[i] * DWORD(256 - moi) >> 8);
        coTruoc = true;
        const int x0 = ox - cx, y0 = oy - int(cao * CAO * kho->s + .5f) - cy;
        for (int y = std::max(0, -y0); y < h && y + y0 < H; y++) for (int x = std::max(0, -x0); x < w && x + x0 < W; x++) {
            const WORD *p = &t[(size_t(y) * w + x) * 4]; if (!p[3]) continue;
            DWORD &o = px[(y + y0) * W + x + x0]; const DWORD con = 255 - std::min(255, (p[3] + 128) >> 8); DWORD v = 0;
            for (int e = 0; e < 4; e++) v |= std::min<DWORD>(255, ((p[e] + 128) >> 8) + (o >> (8 * e) & 255) * con / 255) << (8 * e);
            o = v;
        }
    }
};

// ---- Chiêu của bé (bão lá, bão tuyết, sao) và vòng choáng ----
struct BaoLa {
    struct La { bool quay; float a, r, vr, y, vy, x, vx, goc, vg, co, t, song; int mau; };
    std::vector<La> la; Chieu kieu = LA; float no = -1, sao = 0, saoX = 0, saoY = 0, gio = 0, du = 0;                 // no: vòng sáng lúc bung lá; sao: độ hiện của sao quanh đầu
    static float rnd(float a, float b) { static DWORD s = 2463534242u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return a + (b - a) * (s % 10000) / 10000.f; }
    // moi: số lá mỗi giây cuốn quanh bé
    void cuon(float moi, float dt, float rong_, float cao0) {
        for (du += moi * dt; du >= 1; du--) la.push_back({true, rnd(0, 6.28f), rnd(20, 34), rong_, -rnd(4, 30) - cao0, -rnd(30, 75), 0, 0, rnd(0, 360), rnd(-300, 300), rnd(6, 10.5f), 0, rnd(.8f, 1.3f), int(rnd(0, 3.99f))});
    }
    void bung(int n) {
        no = 0;
        for (int i = 0; i < n; i++) { float a = rnd(0, 6.28f), v = rnd(200, 520); la.push_back({false, 0, 0, 0, -58, sinf(a) * v * .75f - 70, 0, cosf(a) * v, rnd(0, 360), rnd(-500, 500), rnd(7, 13), 0, rnd(1.2f, 2.1f), int(rnd(0, 3.99f))}); }
    }
    void roi() { la.push_back({false, 0, 0, 0, -rnd(120, 150), 20, rnd(-60, 60), rnd(-25, 25), rnd(0, 360), rnd(-120, 120), rnd(6, 9), 0, 2.4f, int(rnd(0, 3.99f))}); }
    void buoc(float dt, float chieu) {
        gio += dt; if (no >= 0 && (no += dt) > .5f) no = -1;
        for (auto &l : la) {
            l.t += dt; l.goc += l.vg * dt;
            if (l.quay) { l.a += chieu * 8 * dt; l.r += l.vr * dt; l.y += l.vy * dt; l.x = l.r * cosf(l.a); }
            else { float c = expf(-3.2f * dt); l.vx *= c; l.vy = l.vy * c + 150 * dt; l.y = std::min(2.f, l.y + l.vy * dt); if (l.y < 1) l.x += (l.vx + 26 * sinf(gio * 5 + l.co * 7)) * dt; else l.vg = 0; }
        }
        la.erase(std::remove_if(la.begin(), la.end(), [](const La &l) { return l.t >= l.song; }), la.end());
    }
    bool co() const { return !la.empty() || no >= 0 || sao > .01f; }
    static void motSao(Graphics &g, float x, float y, float r, float goc, float a) {
        PointF v[10]; for (int k = 0; k < 10; k++) { float q = k * PI / 5 - PI / 2 + goc, rr = k & 1 ? r * .48f : r; v[k] = PointF(x + rr * cosf(q), y + rr * sinf(q)); }
        SolidBrush b(Color(BYTE(255 * a), 255, 212, 60)); Pen e(Color(BYTE(255 * a), 214, 140, 20), 1.1f); e.SetLineJoin(LineJoinRound); g.FillPolygon(&b, v, 10); g.DrawPolygon(&e, v, 10);
    }
    // Bông tuyết sáu cánh, viền xanh cho rõ trên nền trắng: vẽ sẵn 4 màu x 6 góc x 4 mức mờ, lúc bay chỉ việc dán
    std::unique_ptr<Bitmap> bong[4][6][4]; float coBong = 0;
    void veSanTuyet(float s) {
        if (coBong == s) return;
        coBong = s; const int n = int(26 * s) + 2; static const DWORD M[4] = {0xFFFFFF, 0xDDF1FF, 0xC4E4FF, 0xF2F6FF};
        for (int mau = 0; mau < 4; mau++) for (int go = 0; go < 6; go++) for (int mo = 0; mo < 4; mo++) {
            bong[mau][go][mo].reset(new Bitmap(n, n, PixelFormat32bppPARGB)); Graphics g(bong[mau][go][mo].get()); quality(g); g.TranslateTransform(n / 2.f, n / 2.f); g.ScaleTransform(s, s);
            const float a = (mo + 1) / 4.f, r = 5.5f + mau * .9f; const DWORD m = M[mau];
            for (int lop = 0; lop < 2; lop++) {
                Pen p(lop ? Color(BYTE(255 * a), BYTE(m >> 16), BYTE(m >> 8), BYTE(m)) : Color(BYTE(255 * a), 92, 142, 214), lop ? 1.5f : 3.1f); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
                GraphicsPath d;
                for (int k = 0; k < 6; k++) {
                    float q = go * PI / 18 + k * PI / 3, c = cosf(q), s_ = sinf(q); d.StartFigure(); d.AddLine(0.f, 0.f, r * c, r * s_);
                    for (int e : {-1, 1}) { d.StartFigure(); d.AddLine(r * .55f * c, r * .55f * s_, r * (.55f * c + .34f * cosf(q + e * .9f)), r * (.55f * s_ + .34f * sinf(q + e * .9f))); }
                }
                g.DrawPath(&p, &d);
            }
        }
    }
    void motTuyet(Graphics &g, float x, float y, float goc, int mau, float a) const {
        const int mo = int(a * 4 + .5f) - 1; if (mo < 0 || !coBong) return;
        Bitmap *b = bong[mau & 3][int(goc - floorf(goc / 60) * 60) / 10 % 6][std::min(mo, 3)].get(); const float w = b->GetWidth() / coBong; g.DrawImage(b, x - w / 2, y - w / 2, w, w);
    }
    void mot(Graphics &g, float x, float y, float goc, float co, int mau, float a) const {
        if (kieu == LA) motLa(g, x, y, goc, co, mau, a); else if (kieu == TUYET) motTuyet(g, x, y, goc * .5f, mau, a); else motSao(g, x, y, co * .62f, goc * .012f, a);
    }
    static void motLa(Graphics &g, float x, float y, float goc, float co, int mau, float a) {
        static const DWORD M[4] = {0x7CC62E, 0xA6DE4A, 0x4FA436, 0xC9EC6E};
        GraphicsState st = g.Save(); g.TranslateTransform(x, y); g.RotateTransform(goc); const float k = co;
        GraphicsPath p; p.AddBezier(-k, 0.f, -.4f * k, -.75f * k, .45f * k, -.6f * k, k, 0.f); p.AddBezier(k, 0.f, .45f * k, .6f * k, -.4f * k, .75f * k, -k, 0.f);
        DWORD m = M[mau & 3]; SolidBrush b(Color(BYTE(255 * a), BYTE(m >> 16), BYTE(m >> 8), BYTE(m))); g.FillPath(&b, &p);
        Pen v(Color(BYTE(170 * a), 47, 122, 40), .9f), gan(Color(BYTE(190 * a), 240, 255, 200), .9f); g.DrawPath(&v, &p); g.DrawLine(&gan, -1.25f * k, 0.f, .7f * k, 0.f);
        g.Restore(st);
    }
    void ve(Graphics &g, bool truoc) const {                       // truoc: phần nằm trước mặt bé
        for (const auto &l : la) {
            float sa = l.quay ? sinf(l.a) : 1; if ((sa >= 0) != truoc) continue;
            float a = std::min(1.f, l.t / .12f) * std::min(1.f, (l.song - l.t) / .35f);
            mot(g, l.x, l.quay ? l.y + l.r * .30f * sa : l.y, l.goc, l.co * (l.quay ? .85f + .25f * sa : 1), l.mau, a);
        }
        if (no >= 0 && !truoc) { float u = no / .5f, r = 30 + 130 * (1 - (1 - u) * (1 - u)); Pen p(kieu == LA ? Color(BYTE(200 * (1 - u)), 214, 246, 130) : kieu == TUYET ? Color(BYTE(220 * (1 - u)), 150, 200, 255) : Color(BYTE(200 * (1 - u)), 255, 222, 110), 9 * (1 - u) + 1); g.DrawEllipse(&p, -r, -50 - r * .42f, 2 * r, r * .84f); }
        if (sao > .01f && truoc) {                                 // vòng xoáy choáng quay tít trên đầu
            PointF v[40]; for (int k = 0; k < 40; k++) { float q = k * .36f - gio * 9, r = .8f + k * .34f; v[k] = PointF(saoX + r * cosf(q), saoY - 13 + r * .72f * sinf(q)); }
            Pen vien(Color(BYTE(235 * sao), 255, 255, 255), 5.2f), net(Color(BYTE(255 * sao), 122, 98, 205), 2.4f);
            for (Pen *p : {&vien, &net}) { p->SetLineJoin(LineJoinRound); p->SetStartCap(LineCapRound); p->SetEndCap(LineCapRound); g.DrawCurve(p, v, 40); }
        }
        if (sao > .01f) for (int i = 0; i < 4; i++) {
            float w = gio * 4.2f + i * PI / 2, sa = sinf(w); if ((sa >= 0) != truoc) continue;
            float x = saoX + 30 * cosf(w), y = saoY + 8 * sa, r = 5.6f + 1.2f * sa;
            if (i == 3 && kieu != SAO) { mot(g, x, y, w * 60, r * 1.2f, 1, sao); continue; }
            motSao(g, x, y, r, gio * 2, sao);
        }
    }
};
