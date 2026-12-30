// Mèo đen: một khối bóng liền, có bộ xương 3D tính và vẽ trực tiếp từng khung hình (không dùng hình quay sẵn),
// nên mọi góc xoay, mọi nhịp chân và mọi lần đổi dáng đều liền mạch.
// Trục của mèo: x ngang, y lên, z về phía trước mặt. 1 đơn vị xương = DV đơn vị vẽ.
#pragma once
#include "rong.h"

struct V3 { float x, y, z; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dai(V3 a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
struct M3 { V3 a, b, c; V3 operator*(V3 v) const { return a * v.x + b * v.y + c * v.z; } };      // ba cột
inline M3 operator*(const M3 &p, const M3 &q) { return {p * q.a, p * q.b, p * q.c}; }
inline M3 xoayX(float t) { float c = cosf(t), s = sinf(t); return {{1, 0, 0}, {0, c, s}, {0, -s, c}}; }
inline M3 xoayY(float t) { float c = cosf(t), s = sinf(t); return {{c, 0, -s}, {0, 1, 0}, {s, 0, c}}; }
inline M3 xoayZ(float t) { float c = cosf(t), s = sinf(t); return {{c, s, 0}, {-s, c, 0}, {0, 0, 1}}; }

// Một dáng: toàn số thực nên trộn được với nhau
struct Dang {
    V3 hong, nguc, dau, quay;      // hông, ngực, tâm đầu, góc đầu (ngang, cúi, nghiêng)
    V3 chan[4];                    // trước phải, trước trái, sau phải, sau trái
    float cong;                    // lưng cong lên (+) hay võng xuống (-)
    float dNgua, dCong, dNgang, dCuon;   // đuôi: góc ngẩng, độ cong, góc ngang, độ cuộn ngang
    float tai, mo;                 // tai cụp, mắt mở
};
const int DANG_N = sizeof(Dang) / sizeof(float);
inline Dang tron(const Dang &a, const Dang &b, float t) { Dang r; const float *p = (const float *)&a, *q = (const float *)&b; float *o = (float *)&r; for (int i = 0; i < DANG_N; i++) o[i] = mix(p[i], q[i], t); return r; }

class MeoBong {
    static constexpr float DV = 23.5f, NGHIENG = .27f, Y0 = .14f, DAI_CHAN = .56f, THUA = 1.45f;             // Y0: tâm bàn chân cách đất
    enum { NGOI_, NGU_, DAP_, CHOANG_, NGA_, CUON_, SO };
    float w[SO] = {}, di = 0, phi = 0, pha = 0, t = 0, chop = 2, yawR = 0, vR = 0, dapT = 0, ngang = 0, vNgang = 0, mat[2] = {}, nen_ = 0, vNen = 0, tocCu = 0, vNhip = 0;
    float lanGoc = 0, ngaGoc = 0, trai = 1; bool yen = false;

    static Dang dung() { return {{0, 1.08f, -.70f}, {0, 1.12f, .42f}, {0, 1.74f, .98f}, {0, .02f, 0}, {{.23f, Y0, .50f}, {-.23f, Y0, .50f}, {.26f, Y0, -.76f}, {-.26f, Y0, -.76f}}, .02f, .95f, .14f, 0, 0, 0, 1}; }
    static Dang ngoi() { return {{0, .58f, -.46f}, {0, 1.16f, .06f}, {0, 1.92f, .34f}, {0, .02f, 0}, {{.18f, Y0, .42f}, {-.18f, Y0, .42f}, {.44f, Y0, .10f}, {-.44f, Y0, .10f}}, .10f, -.35f, .08f, .5f, .36f, 0, 1}; }
    static Dang ngu() { return {{0, .52f, -.52f}, {0, .48f, .26f}, {.10f, .66f, .84f}, {.25f, .16f, .12f}, {{.34f, .13f, .88f}, {-.30f, .13f, .92f}, {.48f, .13f, -.06f}, {-.48f, .13f, -.06f}}, .16f, -.45f, .08f, .7f, .50f, .12f, 0}; }
    static Dang cuon() { return {{0, .74f, -.36f}, {0, .84f, .30f}, {0, .66f, .52f}, {0, 1.0f, 0}, {{.24f, .28f, .36f}, {-.24f, .28f, .36f}, {.30f, .20f, .10f}, {-.30f, .20f, .10f}}, .42f, -1.3f, -.42f, 0, 0, .5f, 0}; }
    // Đi: bốn chân lần lượt, bàn chân bám đất rồi mới nhấc
    static Dang buocDi(float u) {
        Dang d = dung(); const float b = 2 * PI * u;
        for (int i = 0; i < 4; i++) {
            static const float LECH[4] = {.25f, .75f, 0, .5f}; float t = u + LECH[i]; t -= floorf(t);
            const float A = i < 2 ? .40f : .42f; float z, y = 0; if (t < .6f) z = A - 2 * A * t / .6f; else { float k = (t - .6f) / .4f; z = -A + 2 * A * smooth(k); y = .22f * sinf(PI * k); }
            d.chan[i].z += z; d.chan[i].y += y; d.chan[i].x *= .85f;
        }
        d.hong.y += .035f * sinf(2 * b); d.nguc.y += .035f * sinf(2 * b + 1.6f); d.hong.x = .05f * sinf(b); d.nguc.x = -.05f * sinf(b + .5f);
        d.dau.y += .03f * sinf(2 * b + 2.4f); d.dau.z += .05f; d.quay.y = .06f + .03f * sinf(2 * b + .8f); d.quay.z = .04f * sinf(b); d.dNgua = .75f + .08f * sinf(2 * b); return d;
    }
    // Phi: chân sau đạp, duỗi dài trên không, chân trước chạm đất, co tròn người, rồi lại đạp
    static Dang buocPhi(float u) {
        Dang d = dung(); auto song = [&](float dinh) { return cosf(2 * PI * (u - dinh)); };
        const float duoi = song(.36f), nay = .10f + .16f * song(.40f) + .05f * cosf(4 * PI * (u - .40f)), chuc = .20f * song(.12f);   // duoi: 1 duỗi, -1 co
        d.hong = {0, .98f + nay - chuc, -.68f - .20f * duoi}; d.nguc = {0, 1.0f + nay + chuc, .36f + .26f * duoi}; d.cong = .14f - .20f * duoi;
        d.dau = {0, d.nguc.y * .55f + .98f - .10f * duoi, d.nguc.z + .56f + .05f * duoi}; d.quay.y = .02f - .22f * chuc;
        for (int i = 0; i < 4; i++) {
            const bool truoc = i < 2; const float bam = truoc ? .30f : .34f, dau_ = truoc ? 1.46f : -.02f, cuoi = truoc ? .02f : -1.66f;
            float t = u - (truoc ? .50f : .0f) - (i & 1 ? (truoc ? .05f : .03f) : 0); t -= floorf(t); float z, y = 0;
            if (t < bam) z = mix(dau_, cuoi, t / bam); else { float k = (t - bam) / (1 - bam); z = mix(cuoi, dau_, smooth(k)); y = truoc ? .62f * sinf(PI * powf(k, .8f)) : .40f * sinf(PI * powf(k, .7f)); }
            d.chan[i] = {d.chan[i].x * (truoc ? .92f : .80f), Y0 + y, z};
        }
        d.dNgua = .22f + .34f * song(.70f); d.dCong = .10f * song(.95f); d.tai = .16f + .10f * duoi; return d;
    }
    static Dang dap(float k) {   // giơ chân, vung ra, bóng bị đập ở k = .48
        auto E = [](float a, float b, float x) { return mix(a, b, smooth(x)); }; Dang d = dung();
        const float L = k < .30f ? E(0, -.16f, k / .30f) : k < .48f ? E(-.16f, .46f, (k - .30f) / .18f) : k < .60f ? .46f : E(.46f, 0, (k - .60f) / .40f), g = k < .40f ? sinf(PI * k / .40f) : 0, x = k < .40f ? 0 : k < .62f ? smooth((k - .40f) / .1f) : 1 - smooth((k - .62f) / .3f);
        d.hong.z += L * .6f; d.hong.y -= .12f * g; d.nguc.z += L; d.nguc.y += .22f * g - .26f * x; d.dau.z += L; d.dau.y += .24f * g - .34f * x; d.quay = {.10f * x, .22f * x - .12f * g, -.10f * x};
        d.chan[0] = {.26f, k < .28f ? E(Y0, 1.62f, k / .28f) : k < .48f ? mix(1.62f, Y0 + .20f, powf((k - .28f) / .20f, 2)) : E(Y0 + .20f, Y0, (k - .62f) / .3f), k < .28f ? E(.5f, 1.10f, k / .28f) : k < .48f ? E(1.10f, 1.72f, (k - .28f) / .18f) : E(1.72f, .5f, (k - .62f) / .34f)};
        d.chan[1].z += L * .3f; d.cong = .10f * g; d.dNgua = 1.05f; d.dNgang = .35f * sinf(k * 12); return d;
    }

    // ---- Vẽ bằng khoảng cách tới khối: các khối tròn hoà liền vào nhau như giọt mực ----
    struct Khoi { float x, y, dx, dy, d2, r, s; };
    struct H2 { float x, y; };
    static Khoi khoi(H2 a, H2 b, float r, float s) { return {a.x, a.y, b.x - a.x, b.y - a.y, std::max(1e-4f, (b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)), r, s - r}; }
    static float cach(const Khoi &k, float x, float y) { x -= k.x; y -= k.y; float h = std::max(0.f, std::min(1.f, (x * k.dx + y * k.dy) / k.d2)); x -= k.dx * h; y -= k.dy * h; return sqrtf(x * x + y * y) - k.r - k.s * h; }
    static float hoa(float a, float b, float k) { float h = std::max(k - fabsf(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
    Khoi than[8], chanK[4][5], duoiK[9], dauK[2], taiK[2]; float P = 1;
    float tronVo = 0, RB = 1; H2 tamB = {}; Khoi vet[40]; int nVet = 0; float mucVet = 0;             // cuộn tròn: quả cầu và các nếp tai, đuôi trên mặt cầu
    struct Mat { H2 c, u, v; float hien; } matK[2]; H2 mui; float hienMui = 0, moMat = 1;
    float hinh(float x, float y, float &dd) const {
        const float cau = tronVo > 0 ? hypotf(x - tamB.x, y - tamB.y) - RB : 0; if (tronVo >= 1) return dd = cau;
        float d = 1e6f; for (const Khoi &k : than) d = std::min(d, cach(k, x, y));
        float c = 1e6f; for (const auto &q : chanK) { float l = 1e6f; for (const Khoi &k : q) l = std::min(l, cach(k, x, y)); c = hoa(c, l, .10f * P); } d = hoa(d, c, .30f * P);
        float e = 1e6f; for (const Khoi &k : duoiK) e = std::min(e, cach(k, x, y)); d = hoa(d, e, .16f * P);
        dd = hoa(cach(dauK[0], x, y), cach(dauK[1], x, y), .22f * P); for (const Khoi &k : taiK) dd = hoa(dd, cach(k, x, y), .13f * P);
        d = hoa(d, dd, .16f * P); if (tronVo > 0) { d = mix(d, cau, tronVo); dd = mix(dd, cau, tronVo); } return d;
    }
    static float phu(float d) { return std::max(0.f, std::min(1.f, .5f - d)); }       // độ phủ của điểm ảnh, khử răng cưa
public:
    bool ngu_() const { return w[NGU_] > .93f; }
    bool dangDoi() const { return !yen; }
    // yaw: hướng mặt (độ); toc: tốc độ; dien/dienF: cảnh riêng như bên rồng (LAN: dienF là góc lăn theo độ)
    void buoc(const CatState &m, float dt, float yaw, float yawV, float toc, int dien, float dienF, bool xoayTit) {
        t += dt; auto theo = [&](float &x, float den, float nhanh) { x += (den - x) * (1 - expf(-nhanh * dt)); };
        yawR = yaw * PI / 180; trai = yaw < 0 ? -1.f : 1.f;
        const float v = xoayTit ? 330 : dien >= 0 ? 0 : toc;
        theo(di, smooth((v - 6) / 60), 16); theo(phi, smooth((v - 130) / 190), 5);
        // nhịp chân khớp với quãng đường đi được, nên bàn chân không trượt trên mặt đất
        theo(vNhip, v, 6);                                         // nhịp đổi từ từ, không lúc nhanh lúc chậm theo từng cú rê chuột
        const float nhipDi = std::max(.8f, std::min(2.1f, vNhip / 40)), nhipPhi = std::max(1.6f, std::min(2.4f, 1.4f + vNhip / 800));
        pha += dt * mix(nhipDi, nhipPhi, phi); pha -= floorf(pha);
        const bool d = dien < 0; float den[SO] = {float(d && m.pose == SIT), float(d && m.pose == SLEEP), float(d && m.hit >= 0), float(dien == CHOANG), float(dien == NGAT || dien == NAM), float(dien == LAN)};
        static const float NHANH[SO] = {8, 3.2f, 26, 9, 12, 15}; yen = di < .004f; for (int i = 0; i < SO; i++) { theo(w[i], den[i], den[i] > 0 ? NHANH[i] : m.pose == STAND || i > 1 ? 14 : 4); yen = yen && fabsf(w[i] - den[i]) < .01f && (den[i] == 0 || i < 2); }
        if (m.hit >= 0) dapT = m.hit; else dapT = std::min(1.f, dapT + dt * 2);
        if (dien == LAN) lanGoc = dienF * PI / 180; else if (w[CUON_] < .02f) lanGoc = 0; else theo(lanGoc, roundf(lanGoc / (2 * PI)) * 2 * PI, 12);
        // ngã: đổ nhanh dần rồi nảy nhẹ
        float l = 0; if (dien == NAM) l = 1.42f; else if (dien == NGAT) { float k = std::min(1.f, (dienF + 1) / 26), u = std::min(1.f, k / .55f); l = k < .55f ? 1.42f * u * u * u : 1.42f * (1 - .10f * fabsf(sinf((k - .55f) / .45f * 2 * PI)) * (1 - (k - .55f) / .45f)); }
        if (dien == NGAT || dien == NAM) ngaGoc = l; else theo(ngaGoc, 0, 12);
        spring_(ngang, vNgang, std::max(-1.f, std::min(1.f, -yawV / 420)), 9, dt);                    // đuôi văng ra khi xoay người
        const float tang = std::max(-1.f, std::min(1.f, (v - tocCu) / std::max(dt, .001f) / 5000)); tocCu = v; spring_(nen_, vNen, tang, 14, dt);
        if (dien == CHOANG) { mat[0] = 1.5f * cosf(t * 11); mat[1] = 1.5f * sinf(t * 11); } else { theo(mat[0], m.lookX, 12); theo(mat[1], m.lookY, 12); } theo(vR, yawV, 14);
        if ((chop -= dt) < -.16f) chop = 1.8f + fmodf(t * 7.3f, 3.2f);
    }
    static void spring_(float &x, float &v, float den, float w, float dt) { float d = x - den, q = (v + w * d) * dt, e = expf(-w * dt); x = den + (d + q) * e; v = (v - w * q) * e; }

    void ve(DWORD *px, int W, int H, float ox, float oy, float s) {
        // ---- dáng hiện tại ----
        const float tho = sinf(t * 2.1f); Dang d = dung(); d.nguc.y += .015f * tho; d.dau.y += .02f * tho; d.dNgang = .22f * sinf(t * 1.7f); d.dCuon = .06f * sinf(t * 1.7f - 1);
        Dang n = ngoi(); n.nguc.y += .02f * tho; n.dau.y += .03f * tho; n.quay.z = .07f * sinf(t * .8f); n.dCuon += .10f * sinf(t * 1.9f); n.dNgua += .06f * sinf(t * 1.9f + 1);
        Dang z = ngu(); z.hong.y += .035f * sinf(t * 1.7f); z.nguc.y += .035f * sinf(t * 1.7f + .4f); z.dau.y += .015f * sinf(t * 1.7f + .8f);
        d = tron(d, n, w[NGOI_]); d = tron(d, z, w[NGU_]);
        if (di > .002f) { d = tron(d, tron(buocDi(pha), buocPhi(pha), phi), di); d.dau.z += .06f * nen_; d.quay.y += .10f * nen_; }
        if (w[DAP_] > .002f) d = tron(d, dap(dapT), w[DAP_]);
        if (w[CHOANG_] > .002f) { float b = t * 5.7f; Dang c = dung(); c.hong.y = .92f; c.nguc.y = .94f; c.dau = {.14f * cosf(b), 1.56f, .98f + .08f * sinf(b)}; c.quay = {.22f * cosf(b), .12f + .12f * sinf(b), .26f * cosf(b)}; for (int i = 0; i < 4; i++) c.chan[i].x *= 1.6f; c.dNgua = .3f; c.dCong = .2f * sinf(b); c.dNgang = .4f * cosf(b); c.tai = .38f; d = tron(d, c, w[CHOANG_]); }
        if (w[NGA_] > .002f) { Dang c = dung(); c.chan[0] = {.34f, .40f, 1.0f}; c.chan[1] = {-.30f, .48f, .86f}; c.chan[2] = {.34f, .38f, -1.14f}; c.chan[3] = {-.30f, .44f, -1.02f}; c.dau.z = .86f; c.quay = {0, -.05f, .1f}; c.dNgua = .1f; c.tai = .35f; c.mo = 0; d = tron(d, c, w[NGA_] * std::min(1.f, .35f + ngaGoc)); }
        if (w[CUON_] > .002f) d = tron(d, cuon(), w[CUON_]);
        d.quay.x += std::max(-.55f, std::min(.55f, vR * .0011f)); d.nguc.x += std::max(-.12f, std::min(.12f, vR * .00022f));   // đầu quay trước, thân theo sau
        if (chop < 0) d.mo *= fabsf(chop + .08f) / .08f;

        // ---- xương -> màn hình ----
        P = DV * s; const float yaw = yawR + trai * -.55f * std::min(1.f, ngaGoc / 1.42f), cn = cosf(NGHIENG), sn = sinf(NGHIENG);
        const M3 M = xoayY(yaw) * xoayZ(-trai * ngaGoc) * xoayX(lanGoc), D = xoayY(d.quay.x) * xoayX(d.quay.y) * xoayZ(d.quay.z);
        const V3 tam = {0, .74f, .06f}, tl = tam - xoayX(lanGoc) * tam; const V3 T = xoayY(yaw) * tl + V3{-trai * .8f * sinf(ngaGoc), 0, 0}; float doi = 0;
        auto ch = [&](V3 p) { V3 q = M * p + T; return H2{ox + q.x * P, oy - (q.y * cn - q.z * sn) * P - doi}; };
        V3 vai[4], goi[4], ban[4], du[10];
        for (int i = 0; i < 4; i++) {
            const float b = i & 1 ? -1.f : 1.f; vai[i] = i < 2 ? d.nguc + V3{b * .19f, -.08f, .04f} : d.hong + V3{b * .20f, -.04f, -.02f};
            V3 k = d.chan[i] - vai[i]; float l = dai(k); const float X = 2 * DAI_CHAN * .995f; if (l > X) { k = k * (X / l); l = X; } ban[i] = vai[i] + k;
            float h = sqrtf(std::max(0.f, DAI_CHAN * DAI_CHAN - l * l / 4)); V3 g = {0, -k.z, k.y}; float e = std::max(1e-3f, hypotf(g.y, g.z)); g = g * (h / e); if ((g.z < 0) == (i >= 2)) g = g * -1.f;   // gối sau gập ra trước, khuỷu trước gập ra sau
            goi[i] = vai[i] + k * .5f + g;
        }
        du[0] = d.hong + V3{0, .16f, -.30f}; { float e = d.dNgua, b = d.dNgang + ngang * .9f; for (int i = 0; i < 9; i++) { const float lan = .16f * sinf(2 * PI * pha - i * .55f) * di + .05f * sinf(t * 1.9f - i * .5f); du[i + 1] = du[i] + V3{sinf(b) * cosf(e + lan), sinf(e + lan), -cosf(b) * cosf(e + lan)} * .205f; if (ngaGoc < .1f && w[CUON_] < .1f) du[i + 1].y = std::max(.12f, du[i + 1].y); e += d.dCong * .66f; b += d.dCuon * .66f + ngang * .10f; } }
        auto dung_ = [&] {
            for (int i = 0; i < 8; i++) {                          // sống lưng cong, thân thon ở eo
                auto diem = [&](float u) { V3 p = d.hong * (1 - u) + d.nguc * u; p.y += d.cong * 4 * u * (1 - u); return ch(p); };
                auto bk = [](float u) { return (.455f - .075f * sinf(PI * u) - .02f * u); }; float a = i / 8.f, b = a + .125f; than[i] = khoi(diem(a), diem(b), bk(a) * P, bk(b) * P);
            }
            than[7] = khoi(ch(d.nguc), ch(d.dau + D * V3{0, -.22f, -.16f}), .40f * P, .40f * P);      // cổ
            for (int i = 0; i < 4; i++) {                          // mỗi chân là một khối cong liền, thon dần từ đùi xuống bàn chân
                const bool sau = i >= 2; const V3 g = goi[i] * .62f + (vai[i] + ban[i]) * .19f; auto cong_ = [&](float u) { return vai[i] * ((1 - u) * (1 - u)) + g * (2 * u * (1 - u)) + ban[i] * (u * u); };
                auto bk = [&](float u) { return sau ? mix(.37f, .150f, powf(u, .80f)) : mix(.27f, .145f, powf(u, .85f)); };
                for (int k = 0; k < 4; k++) chanK[i][k] = khoi(ch(cong_(k / 4.f)), ch(cong_((k + 1) / 4.f)), bk(k / 4.f) * P, bk((k + 1) / 4.f) * P);
                V3 x = ban[i] - g; x = x * (1 / std::max(.01f, dai(x))); const float duoi = smooth((-x.z - .15f) / .5f), nhac = smooth((ban[i].y - Y0) / .3f);   // chân đang duỗi ra sau hoặc nhấc lên
                const V3 mui_ = V3{0, -.02f, .13f} * (1 - std::max(duoi, nhac)) + x * (.10f * std::max(duoi, nhac)); chanK[i][4] = khoi(ch(ban[i]), ch(ban[i] + mui_), .148f * P, .132f * P);
            }
            for (int i = 0; i < 9; i++) duoiK[i] = khoi(ch(du[i]), ch(du[i + 1]), (.125f - .005f * i) * P, (.12f - .005f * i) * P);
            auto dd = [&](V3 p) { return ch(d.dau + D * p); };
            dauK[0] = khoi(dd({-.17f, 0, 0}), dd({.17f, 0, 0}), .70f * P, .70f * P); dauK[1] = khoi(dd({-.10f, -.24f, .36f}), dd({.10f, -.24f, .36f}), .36f * P, .36f * P);
            for (int i = 0; i < 2; i++) { float b = i ? -1.f : 1.f, g = .24f + d.tai; taiK[i] = khoi(dd({b * .46f, .40f, -.04f}), dd({b * (.46f + .86f * sinf(g)), .40f + .86f * cosf(g), -.06f - d.tai * .4f}), .33f * P, .035f * P); }
        };
        dung_();
        const float cham = std::max(w[CUON_], std::max(w[NGA_], w[CHOANG_])); if (cham > .01f) {     // lăn, ngã: luôn nằm sát mặt đất
            float y = -1e6f; auto xet = [&](const Khoi &k) { y = std::max(y, std::max(k.y + k.r, k.y + k.dy + k.r + k.s)); }; for (auto &k : than) xet(k); for (auto &q : chanK) for (auto &k : q) xet(k); for (auto &k : dauK) xet(k); for (auto &k : taiK) xet(k);
            doi = (y - (oy + 2 * s)) * cham; dung_();
        }
        // cuộn: co người lại rồi thành quả cầu tròn vo, lăn trên mặt đất
        tronVo = smooth((w[CUON_] - .20f) / .65f); if (tronVo > .995f) tronVo = 1;
        RB = .98f * P; tamB = {ox, oy + 2 * s - RB}; nVet = 0; mucVet = std::max(0.f, 2 * tronVo - 1);
        // mắt, mũi
        const M3 MD = M * D; const auto nhin = [&](V3 n_) { V3 q = MD * n_; return q.z * cn + q.y * sn; };
        for (int i = 0; i < 2; i++) { const float b = i ? -1.f : 1.f; V3 n_ = {b * .47f, .04f, .88f}, c = {b * .37f, .03f, .62f}; H2 o = ch(d.dau + D * c), u = ch(d.dau + D * (c + V3{.88f, 0, -b * .47f})), v = ch(d.dau + D * (c + V3{0, 1, -.04f})); matK[i] = {o, {u.x - o.x, u.y - o.y}, {v.x - o.x, v.y - o.y}, std::max(0.f, std::min(1.f, (nhin(n_) - .10f) / .16f))}; }
        moMat = d.mo; mui = ch(d.dau + D * V3{0, -.17f, .74f}); hienMui = std::max(0.f, std::min(1.f, (nhin({0, 0, 1}) - .15f) / .2f));
        if (tronVo > .5f) {                                        // mặt, tai, đuôi nằm trên mặt cầu và xoay theo cú lăn
            auto len = [&](V3 n) { V3 q = M * (n * (.98f / dai(n))); return H2{tamB.x + q.x * P, tamB.y - (q.y * cn - q.z * sn) * P}; };
            auto thay = [&](V3 n) { V3 q = M * (n * (1 / dai(n))); return q.z * cn + q.y * sn; };
            auto ro = [&](V3 n) { return std::max(0.f, std::min(1.f, (thay(n) - .10f) / .16f)) * mucVet; };
            for (int i = 0; i < 2; i++) { const float b = i ? -1.f : 1.f; const V3 n = {b * .40f, .12f, .90f}, e = {.90f, 0, -b * .40f}; H2 o = len(n); V3 u = M * e, v = M * V3{0, 1, -.12f}; matK[i] = {o, {u.x * P * 1.25f, -(u.y * cn - u.z * sn) * P * 1.25f}, {v.x * P * 1.25f, -(v.y * cn - v.z * sn) * P * 1.25f}, ro(n)}; }
            mui = len({0, -.06f, 1}); hienMui = ro({0, -.06f, 1});
            auto net = [&](V3 a, V3 b) { if (nVet < 40 && std::min(thay(a), thay(b)) > .04f) vet[nVet++] = khoi(len(a), len(b), .024f * P, .024f * P); };
            for (int i = 0; i < 2; i++) { const float b = i ? -1.f : 1.f; const V3 q[4] = {{b * .22f, .62f, .74f}, {b * .50f, 1.0f, .34f}, {b * .66f, .74f, .30f}, {b * .74f, .42f, .52f}}; for (int k = 0; k < 3; k++) for (int h = 0; h < 3; h++) net(q[k] * (1 - h / 3.f) + q[k + 1] * (h / 3.f), q[k] * (1 - (h + 1) / 3.f) + q[k + 1] * ((h + 1) / 3.f)); }
            for (int k = 0; k < 18; k++) { auto du_ = [](float u) { float a = -2.75f + u * 2.2f; return V3{.34f * sinf(u * 2.6f) + .12f, sinf(a), cosf(a)}; }; net(du_(k / 18.f), du_((k + 1) / 18.f)); }
        } else { const float an = 1 - std::min(1.f, tronVo * 2); for (Mat &m : matK) m.hien *= an; hienMui *= an; }

        // ---- bóng đổ trên mặt đất, dài theo thân ----
        { float cao = 0; for (int i = 0; i < 4; i++) cao += std::max(0.f, ban[i].y - Y0); cao = std::min(1.f, cao * .5f) * phi * di; const float rx = mix(30 + 12 * fabsf(sinf(yawR)) - 6 * cao, 27, tronVo) * s, ry = 7.5f * s, dam = .32f - .09f * cao;
          for (int y = std::max(0, int(oy - ry)); y < std::min(H, int(oy + ry + 1)); y++) for (int x = std::max(0, int(ox - rx)); x < std::min(W, int(ox + rx + 1)); x++) { float a = (x + .5f - ox) / rx, b = (y + .5f - oy) / ry, k = a * a + b * b; if (k >= 1) continue; DWORD sh = DWORD(255 * dam * (1 - k) * (1 - k * .4f)); px[y * W + x] = sh << 24 | (sh * 24 / 255) << 16 | (sh * 18 / 255) << 8 | sh * 40 / 255; } }

        // ---- tô: xét theo ô 8x8, chỉ tính kỹ chỗ có mép ----
        const float vien = 2.5f * s; const int O = 8; const bool thua = s >= THUA;
        auto de = [](DWORD &o, float r, float g_, float b, float a) { DWORD A = DWORD(a * 256 + .5f), con = 256 - A; auto k = [&](int sh, float c) { return ((o >> sh & 255) * con + DWORD(c) * A) >> 8; }; o = std::min<DWORD>(255, ((o >> 24) * con + 255 * A) >> 8) << 24 | k(16, r) << 16 | k(8, g_) << 8 | k(0, b); };
        for (int by = 0; by < H; by += O) for (int bx = 0; bx < W; bx += O) {
            float dd; const float dg = hinh(bx + O / 2.f, by + O / 2.f, dd); if (dg > vien + O * .75f) continue;
            const bool dac = dg < -O * .75f;
            float lk[5][5], ld[5][5]; if (thua) for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) lk[j][i] = hinh(bx + i * 2 + .5f, by + j * 2 + .5f, ld[j][i]);
            auto xem = [&](int x, int y, float &d_) {              // hình to: tính cách một điểm rồi nội suy, nhanh gấp đôi mà mắt không phân biệt được
                if (!thua) return hinh(x + .5f, y + .5f, d_);
                const int i = (x - bx) >> 1, j = (y - by) >> 1; const float u = ((x - bx) & 1) * .5f, v = ((y - by) & 1) * .5f; auto nn = [&](const float (*q)[5]) { return mix(mix(q[j][i], q[j][i + (u > 0)], u), mix(q[j + (v > 0)][i], q[j + (v > 0)][i + (u > 0)], u), v); };
                d_ = nn(ld); return nn(lk);
            };
            for (int y = by; y < std::min(H, by + O); y++) for (int x = bx; x < std::min(W, bx + O); x++) {
                const float X = x + .5f, Y = y + .5f; float dau_ = 0; const float k = dac ? -9 : xem(x, y, dau_); if (k > vien + .5f) continue;
                DWORD &o = px[y * W + x]; if (k > -.5f) de(o, 255, 252, 246, phu(k - vien)); const float a = phu(k); if (a <= 0) continue;
                de(o, 14, 13, 18, a); if (dac) xem(x, y, dau_);
                if (nVet) { float v = 1e6f; for (int i = 0; i < nVet; i++) v = std::min(v, cach(vet[i], X, Y)); v = phu(v) * a * mucVet; if (v > 0) de(o, 92, 88, 108, v); }
                if (dau_ < .5f) mat_(o, X, Y, a, de);
            }
        }
    }
private:
    template <class F> void mat_(DWORD &o, float X, float Y, float a, F de) const {
        for (const Mat &m : matK) if (m.hien > 0) {
            const float dx = X - m.c.x, dy = Y - m.c.y, D = m.u.x * m.v.y - m.u.y * m.v.x; if (fabsf(D) < 1 || dx * dx + dy * dy > P * P * .16f) continue;
            const float x = (dx * m.v.y - dy * m.v.x) / D, y = (m.u.x * dy - m.u.y * dx) / D, R = .225f, pt = std::max(.25f * P, hypotf(m.u.x, m.u.y));   // toạ độ riêng của mắt
            if (moMat > .16f) {
                const float r = hypotf(x, y * .90f); float q = phu((r - R) * pt) * phu((y - R * 1.15f * (2 * moMat - 1) - .02f) * P) * m.hien * a; if (q <= 0) continue;
                de(o, 250, 190, 48, q); const float gx = x - mat[0] * trai * .045f, gy = y + mat[1] * .04f; de(o, 14, 13, 18, q * phu((hypotf(gx, gy * .82f) - R * .60f) * pt)); de(o, 255, 255, 255, q * phu((hypotf(gx + .05f, gy - .075f) - .048f) * pt));
            } else { const float c = fabsf(y + .03f + x * x * 1.7f - .05f) - .030f; float q = phu(c * P) * phu((fabsf(x) - .19f) * pt) * m.hien * a; if (q > 0) de(o, 250, 190, 48, q); }
        }
        if (hienMui > 0) { float q = phu((hypotf((X - mui.x) * .8f, Y - mui.y) - .052f * P)) * hienMui * a; if (q > 0) de(o, 240, 128, 140, q); }
    }
};
