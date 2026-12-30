// Phần GDI+ mà app dùng, vẽ lại bằng CoreGraphics. Toạ độ y hướng xuống như GDI+.
#pragma once
#include "windows.h"
#include <cmath>
namespace Gdiplus {
struct PointF { REAL X = 0, Y = 0; PointF() {} PointF(REAL x, REAL y) : X(x), Y(y) {} };
struct RectF { REAL X, Y, Width, Height; RectF(REAL x, REAL y, REAL w, REAL h) : X(x), Y(y), Width(w), Height(h) {} };
struct Color { BYTE a, r, g, b; Color(int A, int R, int G, int B) : a(BYTE(A)), r(BYTE(R)), g(BYTE(G)), b(BYTE(B)) {} };
enum { PixelFormat32bppPARGB, PixelFormat32bppARGB };
enum FillMode { FillModeAlternate, FillModeWinding };
enum LineJoin { LineJoinMiter, LineJoinRound };
enum LineCap { LineCapFlat, LineCapRound };
enum { SmoothingModeAntiAlias, PixelOffsetModeHighQuality, InterpolationModeHighQualityBicubic, FlushIntentionSync, CombineModeIntersect, UnitPixel };
typedef int GraphicsState;
inline CGColorSpaceRef heMau() { static CGColorSpaceRef c = CGColorSpaceCreateWithName(kCGColorSpaceSRGB); return c; }
const CGBitmapInfo KIEU_ANH = (CGBitmapInfo)kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little;    // BGRA đã nhân alpha

class Matrix {
public:
    CGAffineTransform m = CGAffineTransformIdentity;
    void Translate(REAL x, REAL y) { m = CGAffineTransformTranslate(m, x, y); }
    void Rotate(REAL do_) { m = CGAffineTransformRotate(m, do_ * M_PI / 180); }
    void GetElements(REAL *e) const { e[0] = REAL(m.a); e[1] = REAL(m.b); e[2] = REAL(m.c); e[3] = REAL(m.d); e[4] = REAL(m.tx); e[5] = REAL(m.ty); }
};

class GraphicsPath {
    GraphicsPath(const GraphicsPath &) = delete; GraphicsPath &operator=(const GraphicsPath &) = delete;
    bool mo = false;                                               // đang có nét dở, nét sau nối tiếp vào
    void toi(REAL x, REAL y) { if (mo) CGPathAddLineToPoint(p, nullptr, x, y); else CGPathMoveToPoint(p, nullptr, x, y); mo = true; }
public:
    CGMutablePathRef p = CGPathCreateMutable(); bool chan;
    GraphicsPath(FillMode f = FillModeAlternate) : chan(f == FillModeAlternate) {}
    ~GraphicsPath() { CGPathRelease(p); }
    void StartFigure() { mo = false; }
    void CloseFigure() { CGPathCloseSubpath(p); mo = false; }
    void AddEllipse(REAL x, REAL y, REAL w, REAL h) { CGPathAddEllipseInRect(p, nullptr, CGRectMake(x, y, w, h)); mo = false; }
    void AddLine(REAL x, REAL y, REAL u, REAL v) { toi(x, y); CGPathAddLineToPoint(p, nullptr, u, v); }
    void AddBezier(REAL x, REAL y, REAL a, REAL b, REAL c, REAL d, REAL u, REAL v) { toi(x, y); CGPathAddCurveToPoint(p, nullptr, a, b, c, d, u, v); }
    void AddArc(REAL x, REAL y, REAL w, REAL h, REAL tu, REAL quet) {
        const CGAffineTransform t = CGAffineTransformMake(w / 2, 0, 0, h / 2, x + w / 2, y + h / 2); const double a = tu * M_PI / 180, b = a + quet * M_PI / 180;
        toi(REAL(x + w / 2 + w / 2 * cos(a)), REAL(y + h / 2 + h / 2 * sin(a))); CGPathAddRelativeArc(p, &t, 0, 0, 1, a, b - a);
    }
    void AddPolygon(const PointF *v, INT n) { mo = false; for (int i = 0; i < n; i++) toi(v[i].X, v[i].Y); CloseFigure(); }
    void AddCurve(const PointF *v, INT n, REAL k = .5f, bool kin = false) {      // đường cong đi qua mọi điểm
        auto at = [&](int i) { return kin ? v[(i + n) % n] : v[std::max(0, std::min(n - 1, i))]; }; mo = false; toi(v[0].X, v[0].Y);
        for (int i = 0; i < (kin ? n : n - 1); i++) { PointF a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2); CGPathAddCurveToPoint(p, nullptr, b.X + (c.X - a.X) * k / 3, b.Y + (c.Y - a.Y) * k / 3, c.X - (d.X - b.X) * k / 3, c.Y - (d.Y - b.Y) * k / 3, c.X, c.Y); }
        if (kin) CloseFigure();
    }
    void AddClosedCurve(const PointF *v, INT n, REAL k) { AddCurve(v, n, k, true); }
    void Transform(const Matrix *m) { CGMutablePathRef q = CGPathCreateMutableCopyByTransformingPath(p, &m->m); CGPathRelease(p); p = q; }
};

class Bitmap {
    Bitmap(const Bitmap &) = delete; Bitmap &operator=(const Bitmap &) = delete;
    std::vector<DWORD> rieng;
public:
    int w, h, buoc; BYTE *d;
    Bitmap(int W, int H, int B, int, BYTE *D) : w(W), h(H), buoc(B), d(D) {}
    Bitmap(int W, int H, int) : rieng(size_t(W) * H), w(W), h(H), buoc(W * 4), d((BYTE *)rieng.data()) {}
    UINT GetWidth() const { return w; }
    CGImageRef anh() const {                                       // không chép dữ liệu: dùng xong ngay
        CGDataProviderRef p = CGDataProviderCreateWithData(nullptr, d, size_t(buoc) * (h - 1) + size_t(w) * 4, nullptr);
        CGImageRef i = CGImageCreate(w, h, 8, 32, buoc, heMau(), KIEU_ANH, p, nullptr, true, kCGRenderingIntentDefault); CGDataProviderRelease(p); return i;
    }
};

inline void toMau(CGContextRef c, Color m, bool net) { (net ? CGContextSetRGBStrokeColor : CGContextSetRGBFillColor)(c, m.r / 255., m.g / 255., m.b / 255., m.a / 255.); }
inline void themHinh(CGContextRef c, const GraphicsPath &p) { CGContextBeginPath(c); CGContextAddPath(c, p.p); }

class Brush { public: virtual ~Brush() {} virtual void to(CGContextRef c, const GraphicsPath &p) const = 0; };
class SolidBrush : public Brush {
    Color m;
public:
    SolidBrush(Color c) : m(c) {}
    void to(CGContextRef c, const GraphicsPath &p) const override { toMau(c, m, false); themHinh(c, p); if (p.chan) CGContextEOFillPath(c); else CGContextFillPath(c); }
};
// Loang từ tâm ra mép; mọi hình app dùng kiểu này đều là hình bầu dục
class PathGradientBrush : public Brush {
    CGRect r; PointF tam; Color giua{0, 0, 0, 0}, mep{0, 0, 0, 0}; REAL loi = 0;
public:
    PathGradientBrush(const GraphicsPath *p) : r(CGPathGetPathBoundingBox(p->p)), tam(REAL(CGRectGetMidX(r)), REAL(CGRectGetMidY(r))) {}
    void SetCenterPoint(PointF p) { tam = p; }
    void SetCenterColor(Color c) { giua = c; }
    void SetSurroundColors(const Color *c, int *) { mep = *c; }
    void SetFocusScales(REAL x, REAL y) { loi = (x + y) / 2; }
    void to(CGContextRef c, const GraphicsPath &p) const override {
        const CGFloat m[8] = {giua.r / 255., giua.g / 255., giua.b / 255., giua.a / 255., mep.r / 255., mep.g / 255., mep.b / 255., mep.a / 255.}, vt[2] = {0, 1};
        CGGradientRef g = CGGradientCreateWithColorComponents(heMau(), m, vt, 2); const CGFloat a = r.size.width / 2, b = r.size.height / 2, x = CGRectGetMidX(r), y = CGRectGetMidY(r);
        CGContextSaveGState(c); themHinh(c, p); CGContextClip(c); CGContextTranslateCTM(c, x, y); CGContextScaleCTM(c, a, b);
        CGContextDrawRadialGradient(c, g, CGPointMake((tam.X - x) / a * (1 - loi), (tam.Y - y) / b * (1 - loi)), loi, CGPointZero, 1, kCGGradientDrawsBeforeStartLocation | kCGGradientDrawsAfterEndLocation);
        CGContextRestoreGState(c); CGGradientRelease(g);
    }
};
class Pen {
    Color m; REAL w; CGLineJoin noi = kCGLineJoinMiter; CGLineCap dau = kCGLineCapButt;
public:
    Pen(Color c, REAL W) : m(c), w(W) {}
    void SetLineJoin(LineJoin j) { noi = j == LineJoinRound ? kCGLineJoinRound : kCGLineJoinMiter; }
    void SetStartCap(LineCap c) { dau = c == LineCapRound ? kCGLineCapRound : kCGLineCapButt; }
    void SetEndCap(LineCap c) { SetStartCap(c); }
    void ke(CGContextRef c, const GraphicsPath &p) const { toMau(c, m, true); CGContextSetLineWidth(c, w); CGContextSetLineJoin(c, noi); CGContextSetLineCap(c, dau); themHinh(c, p); CGContextStrokePath(c); }
};

class Graphics {
    Graphics(const Graphics &) = delete; Graphics &operator=(const Graphics &) = delete;
    CGContextRef c; CGAffineTransform goc;
    void anh_(const Bitmap *b, CGFloat x, CGFloat y, CGFloat w, CGFloat h) {
        CGImageRef i = b->anh(); CGContextSaveGState(c); CGContextTranslateCTM(c, x, y + h); CGContextScaleCTM(c, 1, -1); CGContextDrawImage(c, CGRectMake(0, 0, w, h), i); CGContextRestoreGState(c); CGImageRelease(i);
    }
public:
    Graphics(Bitmap *b) {
        c = CGBitmapContextCreate(b->d, b->w, b->h, 8, b->buoc, heMau(), KIEU_ANH); CGContextSetInterpolationQuality(c, kCGInterpolationHigh);
        CGContextTranslateCTM(c, 0, b->h); CGContextScaleCTM(c, 1, -1); goc = CGContextGetCTM(c);
    }
    ~Graphics() { CGContextRelease(c); }
    void Flush(int) { CGContextFlush(c); }
    void SetSmoothingMode(int) {} void SetPixelOffsetMode(int) {} void SetInterpolationMode(int) {}
    GraphicsState Save() { CGContextSaveGState(c); return 0; }
    void Restore(GraphicsState) { CGContextRestoreGState(c); }
    void TranslateTransform(REAL x, REAL y) { CGContextTranslateCTM(c, x, y); }
    void ScaleTransform(REAL x, REAL y) { CGContextScaleCTM(c, x, y); }
    void RotateTransform(REAL do_) { CGContextRotateCTM(c, do_ * M_PI / 180); }
    void GetTransform(Matrix *m) const { m->m = CGAffineTransformConcat(CGContextGetCTM(c), CGAffineTransformInvert(goc)); }
    void SetClip(const GraphicsPath *p, int) { themHinh(c, *p); CGContextClip(c); }
    void FillPath(const Brush *b, const GraphicsPath *p) { b->to(c, *p); }
    void DrawPath(const Pen *b, const GraphicsPath *p) { b->ke(c, *p); }
    void FillEllipse(const Brush *b, REAL x, REAL y, REAL w, REAL h) { GraphicsPath p; p.AddEllipse(x, y, w, h); b->to(c, p); }
    void DrawEllipse(const Pen *b, REAL x, REAL y, REAL w, REAL h) { GraphicsPath p; p.AddEllipse(x, y, w, h); b->ke(c, p); }
    void DrawArc(const Pen *b, REAL x, REAL y, REAL w, REAL h, REAL a, REAL q) { GraphicsPath p; p.AddArc(x, y, w, h, a, q); b->ke(c, p); }
    void DrawLine(const Pen *b, REAL x, REAL y, REAL u, REAL v) { GraphicsPath p; p.AddLine(x, y, u, v); b->ke(c, p); }
    void DrawLines(const Pen *b, const PointF *v, INT n) { GraphicsPath p; for (int i = 1; i < n; i++) p.AddLine(v[i - 1].X, v[i - 1].Y, v[i].X, v[i].Y); b->ke(c, p); }
    void DrawCurve(const Pen *b, const PointF *v, INT n) { GraphicsPath p; p.AddCurve(v, n); b->ke(c, p); }
    void DrawPolygon(const Pen *b, const PointF *v, INT n) { GraphicsPath p; p.AddPolygon(v, n); b->ke(c, p); }
    void FillPolygon(const Brush *b, const PointF *v, INT n) { GraphicsPath p; p.AddPolygon(v, n); b->to(c, p); }
    void DrawImage(const Bitmap *b, REAL x, REAL y, REAL w, REAL h) { anh_(b, x, y, w, h); }
    void DrawImage(const Bitmap *b, RectF r, REAL, REAL, REAL, REAL, int) { anh_(b, r.X, r.Y, r.Width, r.Height); }   // app luôn vẽ trọn ảnh
};
}
