// Vẽ mèo và bóng bằng GDI+. Đơn vị: mèo quay mặt sang phải, gốc toạ độ ở mặt đất giữa thân, y âm là lên trên.
#pragma once
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <memory>
#include <vector>
using namespace Gdiplus;

const float PI = 3.14159265f;
const float BALL_X = 40, BALL_R = 8;            // bóng nằm trước chân mèo
const int CAT_W = 150, CAT_H = 116;             // khung vẽ mèo
const float CAT_OX = 75, CAT_OY = 98;           // vị trí gốc trong khung
const int BALL_W = 44, BALL_H = 52;
const float BALL_OX = 22, BALL_OY = 32;         // tâm bóng trong khung

enum Pose { STAND, SIT, SLEEP, ROLL };

struct Coat {
    const wchar_t *name;
    Color base, dark, light, points, line, iris;
    bool stripes, patches;
};
inline Color C(unsigned rgb) { return Color(255, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); }
inline const std::vector<Coat> &coats() {
    static const std::vector<Coat> v = {
        {L"Đen tối giản", C(0x0E0D12), C(0x4B4955), C(0xFBF8F1), C(0x0E0D12), C(0x0E0D12), C(0xF4B93A), false, false},  // vẽ bằng Sleek
        {L"Mướp cam",  C(0xFFB765), C(0xEE8F3C), C(0xFFF6E8), C(0xFFB765), C(0x6B3F2A), C(0x3A2420), true, false},
        {L"Tam thể",   C(0xFFF8EE), C(0x5A4A48), C(0xFFFFFF), C(0xF5A552), C(0x5E4038), C(0x3A2420), false, true},
        {L"Trắng",     C(0xFFFDF9), C(0xEFE3DA), C(0xFFFFFF), C(0xFFFDF9), C(0x7A6560), C(0x3B6EA8), false, false},
        {L"Xám",       C(0xB4BDCB), C(0x8791A5), C(0xF6F8FB), C(0xB4BDCB), C(0x454B5C), C(0x2C3040), true, false},
        {L"Đen mắt to", C(0x4A4652), C(0x35323C), C(0x6A6574), C(0x4A4652), C(0x211F27), C(0xF2C14E), false, false},
        {L"Xiêm",      C(0xF8E9D6), C(0x8A6A5B), C(0xFFF8EE), C(0x8A6A5B), C(0x573F38), C(0x3E86C4), false, false},
    };
    return v;
}

struct CatState {
    Pose pose = SIT;
    float gait = 0;      // pha bước chân (radian)
    float run = 0;       // 0 = đứng yên, 1 = chạy hết tốc lực
    float hit = -1;      // 0..1 đang đập bóng, <0 là không
    float roll = 0;      // góc lăn (độ)
    float t = 0;         // giây, cho đuôi, thở, chớp mắt
    int coat = 0;
    float w[4] = {0, 1, 0, 0};   // tỉ lệ pha trộn giữa 4 tư thế, để chuyển dáng liền mạch
    float face = 1;              // 1 quay phải, -1 quay trái, ở giữa là đang xoay người
    float sway = 0, lean = 0;    // đuôi và đầu trễ theo đà chạy
    float lookX = 0, lookY = 0;  // hướng con ngươi
    float pop = 0;               // nhún nhẹ khi đổi dáng (các kiểu lông khác)
    void snap(Pose p) { pose = p; for (int i = 0; i < 4; i++) w[i] = i == p; }
};

typedef std::shared_ptr<GraphicsPath> Path;
inline Path ell(float cx, float cy, float rx, float ry, float rot = 0) {
    Path p(new GraphicsPath);
    p->AddEllipse(-rx, -ry, 2 * rx, 2 * ry);
    Matrix m; m.Translate(cx, cy); m.Rotate(rot); p->Transform(&m);
    return p;
}
inline Path blob(const std::vector<PointF> &v, float tension = 0.5f) {
    Path p(new GraphicsPath);
    p->AddClosedCurve(v.data(), (INT)v.size(), tension);
    return p;
}
// Thanh bo tròn hai đầu (chân)
inline Path capsule(float x1, float y1, float x2, float y2, float r) {
    float len = hypotf(x2 - x1, y2 - y1), a = atan2f(y2 - y1, x2 - x1) * 180 / PI;
    Path p(new GraphicsPath);
    p->AddArc(-r, -r, 2 * r, 2 * r, 90.f, 180.f);
    p->AddArc(len - r, -r, 2 * r, 2 * r, 270.f, 180.f);
    p->CloseFigure();
    Matrix m; m.Translate(x1, y1); m.Rotate(a); p->Transform(&m);
    return p;
}
// Đuôi: đường cong Bézier có bề dày
inline PointF bez(const PointF *b, float t) {
    float u = 1 - t, a = u * u * u, c = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t;
    return PointF(a * b[0].X + c * b[1].X + d * b[2].X + e * b[3].X, a * b[0].Y + c * b[1].Y + d * b[2].Y + e * b[3].Y);
}
inline Path tailPath(const PointF *b, float r0, float r1, float from = 0) {
    std::vector<PointF> L, R;
    const int N = 14;
    float ang = 0; PointF tip;
    for (int i = 0; i <= N; i++) {
        float t = from + (1 - from) * i / N, r = r0 + (r1 - r0) * t;
        PointF p = bez(b, t), q = bez(b, t + 0.01f), o = bez(b, t - 0.01f);
        ang = atan2f(q.Y - o.Y, q.X - o.X);
        L.push_back(PointF(p.X + sinf(ang) * r, p.Y - cosf(ang) * r));
        R.push_back(PointF(p.X - sinf(ang) * r, p.Y + cosf(ang) * r));
        tip = p;
    }
    for (int i = 1; i < 6; i++) {
        float a = ang - PI / 2 + PI * i / 6;
        L.push_back(PointF(tip.X + cosf(a) * r1, tip.Y + sinf(a) * r1));
    }
    L.insert(L.end(), R.rbegin(), R.rend());
    Path p(new GraphicsPath(FillModeWinding));
    p->AddPolygon(L.data(), (INT)L.size());
    return p;
}

inline void snore(Graphics &g, float t) {
    for (int i = 0; i < 3; i++) {
        float p = fmodf(t * .35f + i / 3.f, 1), z = 3 + 4 * p, x = 30 + 14 * p + 2 * sinf(p * 9), y = -44 - 34 * p;
        BYTE a = BYTE(255 * sinf(PI * p));
        PointF v[4] = {{x - z, y - z}, {x + z, y - z}, {x - z, y + z}, {x + z, y + z}};
        // giữ chữ Z không bị lật khi mèo quay sang trái
        Matrix m; g.GetTransform(&m); REAL e[6]; m.GetElements(e);
        if (e[0] < 0) for (auto &q : v) q.X = 2 * x - q.X;
        Pen o(Color(a, 255, 255, 255), 4.4f), q(Color(a, 92, 120, 190), 2.2f);
        o.SetLineJoin(LineJoinRound); q.SetLineJoin(LineJoinRound);
        g.DrawLines(&o, v, 4); g.DrawLines(&q, v, 4);
    }
}

struct Cat {
    Graphics &g; const CatState &s; const Coat &c;
    bool halo;           // lượt đầu: chỉ vẽ viền sáng để mèo nổi trên nền tối
    struct Part { Path p; Color col; };
    Cat(Graphics &g_, const CatState &s_, bool h) : g(g_), s(s_), c(coats()[s_.coat]), halo(h) {}

    void group(const std::vector<Part> &v) {
        Pen o(halo ? Color(255, 255, 252, 245) : c.line, halo ? 6.4f : 3.2f);
        o.SetLineJoin(LineJoinRound);
        for (auto &x : v) g.DrawPath(&o, x.p.get());
        if (halo) return;
        for (auto &x : v) { SolidBrush b(x.col); g.FillPath(&b, x.p.get()); }
    }
    void fill(const Path &p, Color col) { if (!halo) { SolidBrush b(col); g.FillPath(&b, p.get()); } }
    // Tô bên trong một hình khác (vằn, bụng trắng...) để không tràn ra viền
    void inside(const Path &clip, const Path &p, Color col) {
        if (halo) return;
        GraphicsState st = g.Save();
        g.SetClip(clip.get(), CombineModeIntersect);
        SolidBrush b(col); g.FillPath(&b, p.get());
        g.Restore(st);
    }
    void curve(std::vector<PointF> v, Color col, float w) {
        if (halo) return;
        Pen p(col, w); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); p.SetLineJoin(LineJoinRound);
        g.DrawCurve(&p, v.data(), (INT)v.size(), 0.6f);
    }
    Color shade(Color k, float f) { return Color(255, BYTE(k.GetR() * f), BYTE(k.GetG() * f), BYTE(k.GetB() * f)); }
    bool siamese() { return c.points.GetValue() == c.dark.GetValue(); }
    Color legCol() { return siamese() ? c.points : c.base; }

    void tail(PointF a, PointF b, PointF d, PointF e) {
        PointF p[4] = {a, b, d, e};
        Color col = c.patches ? c.dark : c.points;
        group({{tailPath(p, 5.2f, 4.2f), col}});
        if (c.stripes) fill(tailPath(p, 5.2f, 4.2f, 0.78f), c.dark);
    }
    void leg(float x1, float y1, float x2, float y2, bool far_) {
        Path p = capsule(x1, y1, x2, y2, 5.4f);
        group({{p, far_ ? shade(legCol(), 0.86f) : legCol()}});
        if (!siamese()) inside(p, ell(x2, y2 + 1, 6.5f, 5), far_ ? shade(c.light, 0.9f) : c.light);
    }
    void collar(float x, float y, float rot) {
        if (halo) return;
        GraphicsState st = g.Save();
        g.TranslateTransform(x, y); g.RotateTransform(rot);
        Pen o(c.line, 7.2f), r(C(0xF0566A), 4.4f);
        o.SetStartCap(LineCapRound); o.SetEndCap(LineCapRound); r.SetStartCap(LineCapRound); r.SetEndCap(LineCapRound);
        PointF v[3] = {{-13, -3}, {0, 1}, {13, -3}};
        g.DrawCurve(&o, v, 3); g.DrawCurve(&r, v, 3);
        Path b = ell(1, 5, 4.2f, 4.2f);
        Pen l(c.line, 1.5f); SolidBrush y1(C(0xFFD24A)), d(c.line), w(Color(230, 255, 255, 255));
        g.FillPath(&y1, b.get()); g.DrawPath(&l, b.get());
        g.FillEllipse(&d, 0.f, 5.4f, 2.f, 2.f); g.FillEllipse(&w, -1.6f, 2.4f, 2.f, 1.8f);
        g.Restore(st);
    }
    // eyes: 0 ngủ, 1 mở, 2 cười tít (^ ^)
    void head(float hx, float hy, float rot, int eyes) {
        GraphicsState st = g.Save();
        g.TranslateTransform(hx, hy); g.RotateTransform(rot);
        float tw = sinf(s.t * 1.7f) > 0.96f ? 2.f : 0;   // tai khẽ giật
        Path skull = blob({{-25, 1}, {-20, -13}, {-6, -20}, {8, -20}, {21, -13}, {26, 1}, {20, 14}, {1, 19}, {-19, 14}}, 0.55f);
        Path earL = blob({{-23, -7}, {-22, -27 - tw}, {-19, -30 - tw}, {-3, -18}, {-12, -8}}, 0.25f);
        Path earR = blob({{24, -7}, {23, -27}, {20, -30}, {4, -18}, {13, -8}}, 0.25f);
        Color eL = c.points, eR = c.patches ? c.dark : c.points;
        group({{earL, eL}, {earR, eR}, {skull, c.base}});
        fill(blob({{-20, -12}, {-19.5f, -23 - tw}, {-9, -17}}, 0.2f), C(0xFFB3B8));
        fill(blob({{21, -12}, {20.5f, -23}, {10, -17}}, 0.2f), C(0xFFB3B8));
        fill(skull, c.base);
        if (c.patches) {
            inside(skull, ell(-19, -13, 15, 13, -20), c.points);
            inside(skull, ell(22, -14, 13, 12, 20), c.dark);
        }
        if (siamese()) inside(skull, ell(4, 6, 17, 13), Color(150, 138, 106, 91));
        if (c.stripes) {
            curve({{1, -18}, {1, -11}}, c.dark, 3);
            curve({{-6, -17.5f}, {-5, -12.5f}}, c.dark, 2.6f);
            curve({{8, -17.5f}, {7, -12.5f}}, c.dark, 2.6f);
            curve({{-23.5f, 0}, {-18.5f, 1}}, c.dark, 2.4f);
            curve({{-22, 6}, {-18, 6}}, c.dark, 2.4f);
        }
        if (!siamese()) inside(skull, ell(4, 10, 10.5f, 8), c.light);
        // má hồng
        fill(ell(-12, 8.5f, 5, 3.1f), Color(165, 255, 128, 138));
        fill(ell(20, 8.5f, 4.2f, 3.1f), Color(165, 255, 128, 138));
        bool black = c.base.GetR() < 100;
        float ex[2] = {-7.5f, 14.5f};
        Color lid = black ? C(0xF2C14E) : c.line;
        for (int i = 0; i < 2; i++) {
            float x = ex[i];
            if (eyes == 0) curve({{x - 4.5f, 1}, {x, 4}, {x + 4.5f, 1}}, lid, 2);
            else if (eyes == 2) curve({{x - 4.5f, 3.5f}, {x, -1.5f}, {x + 4.5f, 3.5f}}, lid, 2.3f);
            else {
                fill(ell(x, 1, 5.7f, 6.9f), black ? c.iris : c.line);
                fill(ell(x + .5f, 1.4f, 4.4f, 5.6f), black ? C(0x17151B) : c.iris);
                fill(ell(x + .5f, 4.6f, 2.9f, 1.9f), Color(110, 255, 255, 255));
                fill(ell(x + 2, -1.8f, 2.1f, 2.5f), Color(255, 255, 255, 255));
                fill(ell(x - 1.9f, 3, 1, 1.1f), Color(230, 255, 255, 255));
            }
        }
        fill(blob({{1.6f, 6}, {6.4f, 6}, {4, 8.8f}}, 0.4f), C(0xF2788A));
        Color mouth = black ? C(0xD9D3E0) : c.line;
        if (eyes == 2) {
            Path m = blob({{0, 10.4f}, {8, 10.4f}, {4, 15.5f}}, 0.5f);
            fill(m, C(0xE4566A));
            curve({{-.8f, 9.8f}, {1.8f, 11}, {4, 9.3f}, {6.2f, 11}, {8.8f, 9.8f}}, mouth, 1.5f);
        } else curve({{0, 10.3f}, {2, 11.6f}, {4, 9.3f}, {6, 11.6f}, {8, 10.3f}}, mouth, 1.5f);
        Color wk = black ? C(0xD9D3E0) : Color(190, c.line.GetR(), c.line.GetG(), c.line.GetB());
        curve({{-17, 7}, {-28, 5}}, wk, 1.1f); curve({{-17, 11}, {-27, 12.5f}}, wk, 1.1f);
        curve({{23, 7}, {31, 5}}, wk, 1.1f); curve({{22, 11}, {30, 12.5f}}, wk, 1.1f);
        g.Restore(st);
    }
    void bodyMarks(const Path &b, float x, float y) {
        if (c.stripes) for (int i = 0; i < 3; i++) inside(b, ell(x - 9 + i * 9.f, y, 2, 7.5f, 8), c.dark);
        if (c.patches) { inside(b, ell(x - 10, y + 1, 11, 9), c.points); inside(b, ell(x + 11, y - 1, 8, 7), c.dark); }
    }

    void stand() {
        float w = s.run, k = s.gait, bob = -fabsf(sinf(k)) * 3.5f * w, sw = 9 * w;
        float wag = sinf(s.t * (3 + 7 * w)) * 5;
        tail({-27, -23 + bob}, {-42, -22 + bob}, {-38, -44 + bob}, {-49 + wag, -52 + bob});
        auto step = [&](float x, float ph, bool far_) {
            float a = sinf(k + ph), lift = w * 6 * (std::max)(0.f, cosf(k + ph));
            leg(x, -16 + bob, x + a * sw, -5.5f - lift, far_);
        };
        step(-17, PI, true); step(9, 0.4f, true);
        step(-24, 0, false);
        bool hitting = s.hit >= 0;
        if (!hitting) step(3, PI + 0.4f, false);
        Path b = blob({{-31, -20 + bob}, {-22, -33 + bob}, {-4, -34 + bob}, {12, -31 + bob}, {15, -18 + bob}, {4, -9 + bob}, {-20, -8 + bob}}, 0.55f);
        group({{b, c.base}});
        inside(b, ell(-6, -7 + bob, 17, 5), c.light);
        bodyMarks(b, -14, -32 + bob);
        float look = hitting ? 7 * sinf(PI * (std::min)(1.f, s.hit * 1.6f)) : -4 * w;
        collar(8, -26 + bob, -10);
        head(14, -43 + bob + (hitting ? look * .3f : 0), look, hitting ? 2 : 1);
        if (hitting) {
            float px, py;
            pawAt(s.hit, px, py);
            leg(9, -19, px, py, false);
        }
    }
    // Quỹ đạo chân: giơ lên, đập xuống nóc bóng, rồi rút về
    static void pawAt(float h, float &x, float &y) {
        auto mix = [](float a, float b, float t) { t = t * t * (3 - 2 * t); return a + (b - a) * t; };
        if (h < .32f) { float t = h / .32f; x = mix(12, 43, t); y = mix(-6, -31, t); }
        else if (h < .5f) { float t = (h - .32f) / .18f; x = mix(43, BALL_X, t); y = -31 + 18.5f * t * t; }
        else if (h < .62f) { x = BALL_X; y = -12.5f; }
        else { float t = (h - .62f) / .38f; x = mix(BALL_X, 12, t); y = mix(-12.5f, -6, t) - 12 * sinf(PI * t); }
    }
    void sit() {
        float br = sinf(s.t * 2.2f) * .6f, wag = sinf(s.t * 2) * 5;
        tail({-20, -8}, {-38, -2}, {-46, -10}, {-46, -24 + wag});
        leg(12, -16, 13, -5.5f, true);
        Path b = blob({{-24, -10}, {-20, -24 - br}, {-6, -36 - br}, {10, -34 - br}, {16, -20}, {14, -5}, {-4, -2}, {-19, -2}}, 0.55f);
        group({{b, c.base}});
        inside(b, ell(12, -18, 8, 13), c.light);
        bodyMarks(b, -17, -24);
        group({{ell(-9, -5.5f, 9.5f, 5.2f), legCol()}});
        if (!siamese()) inside(ell(-9, -5.5f, 9.5f, 5.2f), ell(0, -5, 5, 5), c.light);
        leg(4, -18, 5, -5.5f, false);
        collar(6, -30 - br, -4);
        bool blink = fmodf(s.t, 3.7f) < .14f;
        head(9, -48 - br, sinf(s.t * .9f) * 3, blink ? 0 : 1);
    }
    void sleep() {
        float br = sinf(s.t * 1.8f) * 1.3f;
        Path b = blob({{-33, -10}, {-26, -24 - br}, {-8, -30 - br}, {12, -24 - br}, {20, -10}, {12, -1}, {-22, -1}}, 0.55f);
        group({{b, c.base}});
        bodyMarks(b, -14, -27 - br);
        head(1, -22 - br * .5f, 5, 0);
        tail({-29, -9}, {-34, -1}, {-16, -2}, {0, -5});
        if (!halo) snore(g, s.t);
    }
    void roll() {
        GraphicsState st = g.Save();
        g.TranslateTransform(-9, -29); g.RotateTransform(s.roll);
        Path b = ell(0, 0, 28, 27);
        group({{b, c.base}});
        bodyMarks(b, -8, -24);
        inside(b, ell(2, 18, 17, 9), c.light);
        tail({-24, 10}, {-24, 27}, {-6, 27}, {4, 20});
        leg(-20, 8, -11, 17, false);
        leg(24, 8, 15, 18, false);
        g.ScaleTransform(.86f, .86f);
        head(0, -7, 0, 2);
        g.Restore(st);
    }
    void draw() {
        switch (s.pose) { case STAND: stand(); break; case SIT: sit(); break; case SLEEP: sleep(); break; case ROLL: roll(); }
    }
};

// Mèo đen tối giản: bóng đen liền khối, viền trắng dày kiểu nhãn dán, mắt vàng.
// Mỗi tư thế là một bộ khung cùng cấu trúc, nên pha trộn được với nhau để chuyển dáng mượt.
struct Rig {
    PointF tail[4], body[8];
    float leg[4][4];             // sau-xa, trước-xa, sau-gần, trước-gần: gốc chân rồi bàn chân
    float hx, hy, hr, hs;        // đầu: vị trí, góc, cỡ
    float cx, cy, cr;            // vòng cổ
    float open, smile, shadow;
};
inline float smooth(float t) { t = (std::max)(0.f, (std::min)(1.f, t)); return t * t * (3 - 2 * t); }

struct Sleek {
    Graphics &g; const CatState &s; bool halo;
    Color soft, gold;
    Sleek(Graphics &g_, const CatState &s_, bool h) : g(g_), s(s_), halo(h), soft(C(0x56526A)), gold(coats()[0].iris) {}

    Rig pose(int p) const {
        const float t = s.t;
        if (p == STAND) {
            float w = s.run, k = s.gait, bob = -(1 - cosf(2 * k)) * 1.7f * w + sinf(t * 2.4f) * .4f * (1 - w), wag = sinf(t * 2.6f) * 3.5f, sw = s.sway;
            float pitch = sinf(2 * k + .6f) * 1.3f * w;
            Rig r = {{{-25, -24 + bob}, {-37, -34 + bob - pitch}, {-31 - 9 * w - sw * .4f, -53 + bob}, {-35 - 12 * w + wag - sw, -72 + 13 * w + bob + fabsf(sw) * .5f}},
                {{-30 - 2 * w, -20 + bob + pitch}, {-24, -31 + bob + pitch}, {-6, -32 + bob}, {12, -36 + bob - pitch}, {18 + w, -24 + bob - pitch}, {10, -13 + bob}, {-8, -13.5f + bob}, {-23, -11 + bob + pitch}},
                {}, 15 + 2 * w, -46 + bob - pitch, -4 * w + s.lean, 1, 14 + 2 * w, -30 + bob - pitch, -6, 1, 0, 30};
            const float x[4] = {-15, 13, -24, 4}, ph[4] = {PI + .4f, .4f, 0, PI};
            for (int i = 0; i < 4; i++) {
                float lift = (std::max)(0.f, cosf(k + ph[i]));
                r.leg[i][0] = x[i]; r.leg[i][1] = -18 + bob;
                r.leg[i][2] = x[i] + sinf(k + ph[i]) * 12 * w; r.leg[i][3] = -4.2f - w * 8 * lift * lift * (3 - 2 * lift);
            }
            return r;
        }
        if (p == SIT) {
            float br = sinf(t * 2.2f) * .7f, wag = sinf(t * 1.6f) * 5, tip = sinf(t * 1.6f - 1) * 3;
            return {{{-17, -6}, {-33, -1}, {-42, -3}, {-50 + tip * .5f, -14 + wag}},
                {{-23, -9}, {-19, -24}, {-7, -38 - br}, {10, -40 - br}, {17, -22}, {15, -3}, {-2, -1}, {-19, -1}},
                {{-12, -10, -8, -4.2f}, {12, -18, 12, -4.2f}, {-14, -9, -10, -4.2f}, {4, -18, 3.5f, -4.2f}},
                8, -50 - br, sinf(t * .9f) * 3.5f + s.lean, 1, 7, -34 - br, -2, 1, 0, 33};
        }
        if (p == SLEEP) {
            float br = sinf(t * 1.6f) * 1.4f;
            return {{{-29, -9}, {-34, 0}, {-16, -1}, {4, -4}},
                {{-34, -9}, {-26, -23 - br}, {-8, -28 - br}, {12, -22 - br}, {20, -9}, {12, -1}, {-4, -1}, {-22, -1}},
                {{-14, -9, -10, -5}, {8, -9, 10, -5}, {-16, -9, -12, -5}, {4, -9, 8, -5}},
                2, -18.5f - br * .5f, 6, 1, 0, -10, 6, 0, 0, 36};
        }
        Rig r = {{{-32, -24}, {-36, -4}, {-14, 2}, {-1, -8}}, {}, {{-27, -22, -20, -13}, {10, -24, 4, -13}, {-28, -20, -21, -12}, {13, -24, 5, -11}},
            -10, -34, 0, .86f, -10, -22, 0, 0, 1, 27};
        for (int i = 0; i < 8; i++) { float a = PI + i * PI / 4; r.body[i] = PointF(-9 + 25.5f * cosf(a), -29 + 25.5f * sinf(a)); }
        return r;
    }
    Rig rig() const {
        Rig o = {}; const int n = sizeof(Rig) / sizeof(float);
        for (int p = 0; p < 4; p++) if (s.w[p] > .001f) {
            Rig q = pose(p); float *a = (float *)&o; const float *b = (const float *)&q;
            for (int i = 0; i < n; i++) a[i] += b[i] * s.w[p];
        }
        return o;
    }

    void part(const Path &p) {
        if (halo) { Pen o(coats()[0].light, 9); o.SetLineJoin(LineJoinRound); g.DrawPath(&o, p.get()); return; }
        // Ánh tím than nhẹ phía trên; mọi phần dùng chung một dải màu nên không lộ mối nối
        LinearGradientBrush b(PointF(0, -100), PointF(0, 14), C(0x343044), C(0x09080C)); b.SetWrapMode(WrapModeTileFlipXY);
        g.FillPath(&b, p.get());
    }
    void line(std::vector<PointF> v, Color c, float w) {
        if (halo) return;
        Pen p(c, w); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
        g.DrawCurve(&p, v.data(), (INT)v.size(), 0.6f);
    }
    void dot(float x, float y, float rx, float ry, Color c) { if (!halo) { SolidBrush b(c); g.FillEllipse(&b, x - rx, y - ry, 2 * rx, 2 * ry); } }
    void leg(float x1, float y1, float x2, float y2) {
        part(capsule(x1, y1, x2, y2, 4.6f)); part(ell(x2 + 1.5f, y2 + .5f, 5.8f, 4.3f));
    }
    static float fade(float k) { return (std::max)(0.f, (std::min)(1.f, k)); }
    static Color alpha(Color c, float a) { return Color(BYTE(255 * fade(a)), c.GetR(), c.GetG(), c.GetB()); }

    void head(float x, float y, float rot, float size, float open, float smile) {
        float e = fmodf(s.t, 5.3f), tw = e < .5f ? 2.6f * sinf(e * 4 * PI) * sinf(e * 2 * PI) : 0;   // tai khẽ giật
        const PointF v[] = {{-20, 0},
            {-20.5f, -12}, {-21.5f - tw, -24}, {-20 - tw, -32.5f}, {-19 - tw, -37.5f}, {-14.8f - tw, -38}, {-12.6f - tw, -34},
            {-10, -28}, {-7, -20.5f}, {-2, -19.6f}, {.5f, -19.2f}, {3.5f, -19.2f}, {6, -19.6f},
            {10.5f, -20.5f}, {13.5f, -28}, {15.8f, -32}, {17.8f, -35.4f}, {21.2f, -34.6f}, {21.6f, -30.5f},
            {22.6f, -22}, {23, -10}, {23, 0},
            {23, 11.5f}, {13.5f, 16.5f}, {1.5f, 16.5f}, {-11, 16.5f}, {-20, 11.5f}, {-20, 0}};
        Path p(new GraphicsPath); p->AddBeziers(v, sizeof v / sizeof *v); p->CloseFigure();
        Matrix m; m.Translate(x, y); m.Rotate(rot); m.Scale(size, size); p->Transform(&m);
        part(p);
        if (halo) return;
        GraphicsState st = g.Save(); g.MultiplyTransform(&m);
        SolidBrush in(C(0x5E4354));
        PointF e1[] = {{-17.6f - tw, -20}, {-17.3f - tw, -31}, {-11, -21}}, e2[] = {{19.6f, -19}, {19, -28.5f}, {12.4f, -20}};
        g.FillClosedCurve(&in, e1, 3, FillModeAlternate, .15f); g.FillClosedCurve(&in, e2, 3, FillModeAlternate, .15f);
        dot(-9.5f, 8.6f, 3.6f, 1.9f, Color(80, 255, 130, 140)); dot(17.8f, 8.6f, 2.8f, 1.9f, Color(80, 255, 130, 140));   // má hồng
        const float ex[2] = {-2.5f, 13.5f}, rx[2] = {6, 5};
        for (int i = 0; i < 2; i++) {
            float w = rx[i], h = 6.8f * open, X = ex[i];
            if (h > 1.4f) {
                RectF box(X - w, -h, 2 * w, 2 * h);
                LinearGradientBrush b(RectF(box.X, box.Y - 1, box.Width, box.Height + 2), C(0xF09A24), C(0xFFD966), LinearGradientModeVertical);
                g.FillEllipse(&b, box);
                GraphicsPath clip; clip.AddEllipse(box);
                GraphicsState q = g.Save(); g.SetClip(&clip, CombineModeIntersect);
                float px = X + .6f + s.lookX * 1.3f, py = .2f + s.lookY * 1.3f;
                dot(px, py, w * .66f, 5.1f, C(0x0C0A10));
                dot(px + 1.6f, py - 2.2f, 1.6f, 1.8f, Color(255, 255, 255, 255)); dot(px - 1.4f, py + 2.2f, .8f, .9f, Color(210, 255, 255, 255));
                g.Restore(q);
            } else {
                float d = 2.6f - 5.4f * smile, y0 = 1.2f * smile;
                line({{X - w * .85f, y0}, {X, y0 + d}, {X + w * .85f, y0}}, gold, 2);
            }
        }
        dot(7, 7, 1.8f, 1.2f, C(0xF08C98));
        line({{4.4f, 9.6f}, {5.8f, 10.5f}, {7, 9.2f}, {8.2f, 10.5f}, {9.6f, 9.6f}}, C(0x8C86A0), .9f);
        line({{-13, 6}, {-24, 4}}, C(0x8C86A0), .7f); line({{-13, 9.5f}, {-23, 11}}, C(0x8C86A0), .7f);
        line({{20, 6}, {29, 4}}, C(0x8C86A0), .7f); line({{20, 9.5f}, {28, 11}}, C(0x8C86A0), .7f);
        g.Restore(st);
    }
    void collar(float x, float y, float rot, float a) {
        if (halo || a < .02f) return;
        GraphicsState st = g.Save(); g.TranslateTransform(x, y); g.RotateTransform(rot);
        line({{-11, -2.6f}, {0, 1.4f}, {11, -2.6f}}, alpha(C(0xE5484D), a), 3.2f);
        line({{-8, -2.4f}, {0, .5f}, {8, -2.4f}}, alpha(C(0xFF8A85), a * .6f), .8f);
        g.TranslateTransform(2, 1.4f); g.RotateTransform(s.sway * 2.5f + sinf(s.gait * 2) * 14 * s.run);   // chuông đung đưa
        dot(0, 2.6f, 3.1f, 3.1f, alpha(C(0xE09A20), a)); dot(-.3f, 2.2f, 2.5f, 2.5f, alpha(C(0xFFCE4A), a));
        dot(0, 3.8f, .8f, .9f, alpha(C(0x3A2408), a)); dot(-1, 1.2f, .8f, .6f, alpha(C(0xFFF6D8), a));
        g.Restore(st);
    }
    void draw() {
        Rig r = rig();
        float hw = 0;
        if (s.hit >= 0) {
            float x, y; Cat::pawAt(s.hit, x, y);
            hw = smooth(s.hit / .16f) * smooth((1 - s.hit) / .22f);
            float *l = r.leg[3];
            l[0] += (9 - l[0]) * hw; l[1] += (-22 - l[1]) * hw; l[2] += (x - 1 - l[2]) * hw; l[3] += (y - l[3]) * hw;
            float dip = sinf(PI * smooth((s.hit - .2f) / .6f));                // cả người chồm theo cú đập
            r.hr += 7 * dip; r.hx += 2.5f * dip; r.hy += 2 * dip; r.cx += 2 * dip; r.cy += dip;
            r.body[3].X += 2 * dip; r.body[4].X += 2 * dip; r.body[1].Y -= 1.5f * dip;
        }
        float blink = fmodf(s.t, 3.9f), open = r.open;
        if (blink < .22f) open *= fabsf(blink - .11f) / .11f;
        GraphicsState st = g.Save();
        g.TranslateTransform(-9, -29); g.RotateTransform(s.roll); g.TranslateTransform(9, 29);
        bool over = s.w[SLEEP] + s.w[ROLL] > .5f;                              // ngủ và lăn: đuôi vắt phía trước
        Path tail = tailPath(r.tail, 5, 2.7f);
        if (!over) part(tail);
        for (int i = 0; i < 4; i++) if (i < 3 || hw < .01f) leg(r.leg[i][0], r.leg[i][1], r.leg[i][2], r.leg[i][3]);
        part(blob(std::vector<PointF>(r.body, r.body + 8), .55f));
        head(r.hx, r.hy, r.hr, r.hs, open, r.smile);
        collar(r.cx, r.cy, r.cr, (s.w[STAND] + s.w[SIT]) * 2 - 1);
        if (over) part(tail);
        if (hw >= .01f) leg(r.leg[3][0], r.leg[3][1], r.leg[3][2], r.leg[3][3]);
        // vài nét xám gợi khối
        const float *l = r.leg[3];
        line({{-17, -25}, {-13, -18}, {-18, -12}}, alpha(soft, s.w[STAND] * 2 - 1), 1.2f);
        line({{8.5f, -15}, {8.3f, -4}}, alpha(soft, s.w[SIT] * 2 - 1 - hw), 1.1f);
        line({{-15, -4}, {-13, -13}, {-4, -14}}, alpha(soft, s.w[SIT] * 2 - 1), 1.2f);
        line({{-27, -6}, {-15, -6.2f}, {1, -7.6f}}, alpha(soft, s.w[SLEEP] * 2 - 1), 1.1f);
        line({{-28, -16}, {-21, -7}, {-6, -7}}, alpha(soft, s.w[ROLL] * 2 - 1), 1.2f);
        if (hw > .1f) line({{l[0] - 1, l[1] - 4.4f}, {(l[0] + l[2]) / 2, (l[1] + l[3]) / 2 - 4.6f}}, alpha(soft, hw), 1.1f);
        g.Restore(st);
        if (!halo && s.w[SLEEP] > .9f) snore(g, s.t);
    }
};

// Bóng đổ mờ dần ra mép
inline void softShadow(Graphics &g, float cx, float cy, float rx, float ry, float a) {
    GraphicsPath p; p.AddEllipse(cx - rx, cy - ry, 2 * rx, 2 * ry);
    PathGradientBrush b(&p); b.SetCenterPoint(PointF(cx, cy)); b.SetCenterColor(Color(BYTE(255 * a), 24, 18, 40));
    Color edge(0, 24, 18, 40); int n = 1; b.SetSurroundColors(&edge, &n); b.SetFocusScales(.45f, .3f);
    g.FillPath(&b, &p);
}
inline void quality(Graphics &g) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
}
inline void drawCat(Graphics &g, const CatState &s, float scale) {
    quality(g);
    GraphicsState st = g.Save();
    g.ScaleTransform(scale, scale); g.TranslateTransform(CAT_OX, CAT_OY);
    float f = fabsf(s.face) < .1f ? (s.face < 0 ? -.1f : .1f) : s.face;
    g.ScaleTransform(f, 1);
    float sw = s.coat ? 33 : 36, up = s.pop;
    softShadow(g, -5, 1.2f, sw, 5.5f, .34f);
    if (s.coat) { g.TranslateTransform(0, 1); g.ScaleTransform(1 + .1f * up, 1 - .12f * up); g.TranslateTransform(0, -1); }
    for (bool halo : {true, false}) {
        if (s.coat == 0) Sleek(g, s, halo).draw(); else Cat(g, s, halo).draw();
    }
    g.Restore(st);
}
// squash: >0 bẹp, <0 vươn cao; hop: độ nảy lên
inline void drawBall(Graphics &g, float scale, float angle, float squash, float hop) {
    quality(g);
    GraphicsState st = g.Save();
    g.ScaleTransform(scale, scale); g.TranslateTransform(BALL_OX, BALL_OY);
    softShadow(g, 0, BALL_R + .5f, 12 - hop * .3f, 3.6f, .4f - hop * .012f);
    g.TranslateTransform(0, BALL_R - hop);
    g.ScaleTransform(1 + squash * .42f, 1 - squash * .5f);
    g.TranslateTransform(0, -BALL_R);
    float r = BALL_R;
    SolidBrush halo(Color(255, 255, 252, 245)); g.FillEllipse(&halo, -r - 2.2f, -r - 2.2f, 2 * r + 4.4f, 2 * r + 4.4f);
    Path clip = ell(0, 0, r, r);
    SolidBrush b(C(0xFF6F8A)); g.FillPath(&b, clip.get());
    GraphicsState s2 = g.Save();
    g.SetClip(clip.get(), CombineModeIntersect); g.RotateTransform(angle);
    Pen y(C(0xFFE08A), 2.8f), w(Color(255, 255, 240, 242), 1.4f);
    g.DrawArc(&y, -r - 7, -r - 1, 14.f, 2 * r + 2, -90.f, 180.f);
    g.DrawArc(&w, r - 7, -r - 1, 14.f, 2 * r + 2, 90.f, 180.f);
    g.Restore(s2);
    // khối tròn: tối dần ở mép dưới, đốm sáng phía trên
    PathGradientBrush v(clip.get()); v.SetCenterPoint(PointF(-2, -3)); v.SetCenterColor(Color(0, 120, 20, 60));
    Color edge(120, 120, 20, 60); int n = 1; v.SetSurroundColors(&edge, &n); v.SetFocusScales(.45f, .45f);
    g.FillPath(&v, clip.get());
    SolidBrush hi(Color(215, 255, 255, 255)); g.FillEllipse(&hi, -4.8f, -5.9f, 4.4f, 2.9f);
    g.Restore(st);
}
