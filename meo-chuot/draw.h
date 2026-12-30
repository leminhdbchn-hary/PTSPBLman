// Quả bóng, chữ Z và trạng thái của bé. Đơn vị: mèo quay mặt sang phải, gốc toạ độ ở mặt đất giữa thân, y âm là lên trên.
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
const int BALL_W = 44, BALL_H = 52;
const float BALL_OX = 22, BALL_OY = 32;         // tâm bóng trong khung

enum Pose { STAND, SIT, SLEEP, ROLL };

inline Color C(unsigned rgb) { return Color(255, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); }
struct CatState {
    Pose pose = SIT;
    float gait = 0;      // pha bước chân (radian)
    float run = 0;       // 0 = đứng yên, 1 = chạy hết tốc lực
    float hit = -1;      // 0..1 đang đập bóng, <0 là không
    float roll = 0;      // góc lăn (độ)
    float t = 0;         // giây, cho đuôi, thở, chớp mắt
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

inline float smooth(float t) { t = (std::max)(0.f, (std::min)(1.f, t)); return t * t * (3 - 2 * t); }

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

// Hình của một cửa sổ trong suốt
struct NenVe {
    DWORD *px = 0; int w = 0, h = 0, n = 2;
    std::vector<DWORD> hi;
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
};
