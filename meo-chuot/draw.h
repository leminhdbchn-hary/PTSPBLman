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
struct Sleek {
    Graphics &g; const CatState &s; bool halo;
    Color ink, soft, gold;
    Sleek(Graphics &g_, const CatState &s_, bool h) : g(g_), s(s_), halo(h), ink(coats()[0].base), soft(coats()[0].dark), gold(coats()[0].iris) {}

    void part(const Path &p) {
        if (halo) { Pen o(coats()[0].light, 9); o.SetLineJoin(LineJoinRound); g.DrawPath(&o, p.get()); }
        else { SolidBrush b(ink); g.FillPath(&b, p.get()); }
    }
    void line(std::vector<PointF> v, Color c, float w) {
        if (halo) return;
        Pen p(c, w); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
        g.DrawCurve(&p, v.data(), (INT)v.size(), 0.6f);
    }
    void dot(float x, float y, float rx, float ry, Color c) { if (!halo) { SolidBrush b(c); g.FillEllipse(&b, x - rx, y - ry, 2 * rx, 2 * ry); } }
    void leg(float x1, float y1, float x2, float y2, float r = 4.6f) {
        part(capsule(x1, y1, x2, y2, r)); part(ell(x2 + 1.5f, y2 + .6f, r + 1.2f, r - .4f));
    }
    void tail(PointF a, PointF b, PointF d, PointF e) { PointF p[4] = {a, b, d, e}; part(tailPath(p, 5, 2.6f)); }
    void head(float x, float y, float rot, int eyes) {     // eyes: 0 ngủ, 1 mở, 2 cười tít
        GraphicsState st = g.Save();
        g.TranslateTransform(x, y); g.RotateTransform(rot);
        float tw = sinf(s.t * 1.7f) > 0.96f ? 2.f : 0;
        const PointF v[] = {{-19, 2},
            {-21, -12}, {-21, -24}, {-19, -34 - tw}, {-18, -38 - tw}, {-14, -38 - tw}, {-12, -35 - tw},   // tai sau
            {-9, -29}, {-7, -19}, {-2, -18}, {0, -17.5f}, {3, -17.5f}, {5, -18},
            {9, -19}, {11, -28}, {14, -33}, {16, -36}, {19, -35}, {19.5f, -31},                           // tai trước
            {21, -21}, {21, -10}, {21, 1},
            {21, 11}, {12, 16}, {2, 16}, {-10, 16}, {-18, 11}, {-19, 2}};
        Path p(new GraphicsPath); p->AddBeziers(v, sizeof v / sizeof *v); p->CloseFigure();
        part(p);
        const float ex[2] = {-2, 13}, rx[2] = {5.4f, 4.3f};
        for (int i = 0; i < 2; i++) {
            float w = rx[i];
            if (eyes == 0) line({{ex[i] - w, 0}, {ex[i], 3}, {ex[i] + w, 0}}, gold, 2);
            else if (eyes == 2) line({{ex[i] - w, 2.5f}, {ex[i], -2.5f}, {ex[i] + w, 2.5f}}, gold, 2.2f);
            else {
                dot(ex[i], 0, w, 6, gold);
                dot(ex[i] + .8f, .2f, w * .6f, 4.2f, ink);
                dot(ex[i] + 1.8f, -1.9f, 1.2f, 1.4f, Color(255, 255, 255, 255));
            }
        }
        dot(7, 7.2f, 1.7f, 1.1f, C(0xE98A93));
        g.Restore(st);
    }
    void collar(float x, float y, float rot) {
        if (halo) return;
        GraphicsState st = g.Save(); g.TranslateTransform(x, y); g.RotateTransform(rot);
        line({{-10, -2}, {0, 1.5f}, {10, -2}}, C(0xE5484D), 3);
        dot(2, 3.6f, 2.9f, 2.9f, gold); dot(2, 4.6f, .8f, .9f, ink);
        g.Restore(st);
    }
    void stand() {
        float w = s.run, k = s.gait, bob = -fabsf(sinf(k)) * 4 * w, wag = sinf(s.t * (3 + 7 * w)) * (3 + 3 * w);
        bool hitting = s.hit >= 0;
        tail({-25, -24 + bob}, {-37, -34 + bob}, {-30 - 10 * w, -52 + bob}, {-35 - 12 * w + wag, -72 + 12 * w + bob});
        auto step = [&](float x, float ph) {
            leg(x, -18 + bob, x + sinf(k + ph) * 12 * w, -4.2f - w * 8 * (std::max)(0.f, cosf(k + ph)));
        };
        step(-15, PI + .4f); step(13, .4f); step(-24, 0);
        if (!hitting) step(4, PI);
        part(blob({{-30, -20 + bob}, {-24, -31 + bob}, {-6, -32 + bob}, {12, -36 + bob}, {18, -24 + bob}, {10, -13 + bob}, {-8, -13 + bob}, {-23, -11 + bob}}, .55f));
        line({{-17, -25 + bob}, {-13, -18 + bob}, {-18, -12 + bob}}, soft, 1.3f);
        float look = hitting ? 7 * sinf(PI * (std::min)(1.f, s.hit * 1.6f)) : -4 * w;
        head(15, -46 + bob, look, 1);
        collar(14, -30 + bob, -6);
        if (hitting) {
            float x, y; Cat::pawAt(s.hit, x, y);
            leg(10, -22, x - 1, y, 4.8f);
            line({{8, -26.5f}, {(8 + x) / 2, (y - 28) / 2 - .5f}}, soft, 1.2f);
        }
    }
    void sit() {
        float br = sinf(s.t * 2.2f) * .6f, wag = sinf(s.t * 2) * 4;
        tail({-17, -6}, {-34, -1}, {-42, -4}, {-49, -13 + wag});
        part(blob({{-23, -9}, {-19, -24}, {-7, -38 - br}, {10, -40 - br}, {17, -22}, {15, -3}, {-2, -1}, {-19, -1}}, .5f));
        leg(12, -18, 12, -4.2f); leg(4, -18, 3.5f, -4.2f);
        line({{8.5f, -15}, {8.3f, -4}}, soft, 1.2f);
        line({{-15, -4}, {-13, -13}, {-4, -14}}, soft, 1.3f);
        head(8, -50 - br, sinf(s.t * .9f) * 3, fmodf(s.t, 3.7f) < .14f ? 0 : 1);
        collar(7, -34 - br, -2);
    }
    void sleep() {
        float br = sinf(s.t * 1.8f) * 1.3f;
        part(blob({{-34, -9}, {-26, -23 - br}, {-8, -28 - br}, {12, -22 - br}, {20, -9}, {12, -1}, {-22, -1}}, .55f));
        head(2, -18 - br * .5f, 6, 0);
        tail({-29, -9}, {-34, 0}, {-16, -1}, {4, -4});
        line({{-28, -6}, {-15, -6.5f}, {2, -7.5f}}, soft, 1.2f);
        if (!halo) snore(g, s.t);
    }
    void roll() {
        GraphicsState st = g.Save();
        g.TranslateTransform(-9, -29); g.RotateTransform(s.roll);
        part(ell(0, 0, 25, 25));
        g.ScaleTransform(.84f, .84f);
        head(-1, -6, 0, 2);
        tail({-27, 6}, {-30, 27}, {-8, 33}, {8, 26});
        leg(25, 6, 14, 20);
        line({{-22, 10}, {-14, 21}, {4, 21}}, soft, 1.3f); line({{20, 7}, {11, 15}}, soft, 1.3f);
        g.Restore(st);
    }
    void draw() {
        switch (s.pose) { case STAND: stand(); break; case SIT: sit(); break; case SLEEP: sleep(); break; case ROLL: roll(); }
    }
};

inline void quality(Graphics &g) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
}
inline void drawCat(Graphics &g, const CatState &s, float scale, bool left) {
    quality(g);
    GraphicsState st = g.Save();
    g.ScaleTransform(scale, scale); g.TranslateTransform(left ? CAT_W - CAT_OX : CAT_OX, CAT_OY);
    if (left) g.ScaleTransform(-1, 1);
    SolidBrush sh(Color(38, 40, 30, 50));
    float sw = s.pose == STAND ? 30 : 33;
    g.FillEllipse(&sh, -5 - sw, -3.f, 2 * sw, 7.f);
    for (bool halo : {true, false}) {
        if (s.coat == 0) Sleek(g, s, halo).draw(); else Cat(g, s, halo).draw();
    }
    g.Restore(st);
}
// squash: 0 bình thường .. 1 bẹp hết; hop: độ nảy lên
inline void drawBall(Graphics &g, float scale, float angle, float squash, float hop) {
    quality(g);
    GraphicsState st = g.Save();
    g.ScaleTransform(scale, scale); g.TranslateTransform(BALL_OX, BALL_OY);
    SolidBrush sh(Color(45, 40, 30, 50));
    g.FillEllipse(&sh, -8.f, BALL_R - 2, 16.f, 4.f);
    g.TranslateTransform(0, BALL_R - hop);
    g.ScaleTransform(1 + squash * .45f, 1 - squash * .5f);
    g.TranslateTransform(0, -BALL_R);
    float r = BALL_R;
    Pen halo(Color(255, 255, 252, 245), 4.2f), line(C(0x7A2F48), 1.8f);
    g.DrawEllipse(&halo, -r, -r, 2 * r, 2 * r);
    SolidBrush b(C(0xFF7C93)); g.FillEllipse(&b, -r, -r, 2 * r, 2 * r);
    GraphicsState s2 = g.Save();
    g.RotateTransform(angle);
    Path clip = ell(0, 0, r, r); g.SetClip(clip.get(), CombineModeIntersect);
    Pen y(C(0xFFE08A), 2.6f), w(Color(255, 255, 240, 242), 1.3f);
    g.DrawArc(&y, -r - 7, -r - 1, 14.f, 2 * r + 2, -90.f, 180.f);
    g.DrawArc(&w, r - 7, -r - 1, 14.f, 2 * r + 2, 90.f, 180.f);
    g.Restore(s2);
    SolidBrush hi(Color(190, 255, 255, 255)); g.FillEllipse(&hi, -4.6f, -5.8f, 4.2f, 2.8f);
    g.DrawEllipse(&line, -r, -r, 2 * r, 2 * r);
    g.Restore(st);
}
