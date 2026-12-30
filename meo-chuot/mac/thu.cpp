// Giả lập chuột và phím để thử app trên máy dựng: di X,Y,giây | vong giây | bam | keo X,Y,giây | cuon N | phai3 | phim mã (kèm Control+Option) | go mã | cho giây
#include <ApplicationServices/ApplicationServices.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
static CGPoint p = {300, 300};
static void gui(CGEventType t, CGMouseButton b = kCGMouseButtonLeft) { CGEventRef e = CGEventCreateMouseEvent(0, t, p, b); CGEventPost(kCGHIDEventTap, e); CFRelease(e); }
static void di(double x, double y, double s, bool keo) { CGPoint a = p; int n = fmax(1, s * 100); for (int i = 1; i <= n; i++) { p = {a.x + (x - a.x) * i / n, a.y + (y - a.y) * i / n}; gui(keo ? kCGEventLeftMouseDragged : kCGEventMouseMoved); usleep(10000); } }
int main(int c, char **v) {
    for (int i = 1; i < c; i++) {
        const char *l = v[i]; double x = 0, y = 0, s = 0;
        if (!strcmp(l, "di") || !strcmp(l, "keo")) { sscanf(v[++i], "%lf,%lf,%lf", &x, &y, &s); bool k = *l == 'k'; if (k) gui(kCGEventLeftMouseDown); di(x, y, s, k); if (k) gui(kCGEventLeftMouseUp); }
        else if (!strcmp(l, "vong")) { s = atof(v[++i]); CGPoint o = p; for (int k = 0; k < s * 100; k++) { double a = k * .17; p = {o.x + 120 * sin(a), o.y + 120 - 120 * cos(a)}; gui(kCGEventMouseMoved); usleep(10000); } }
        else if (!strcmp(l, "bam")) { gui(kCGEventLeftMouseDown); usleep(50000); gui(kCGEventLeftMouseUp); }
        else if (!strcmp(l, "cuon")) { int n = atoi(v[++i]); for (int k = 0; k < abs(n); k++) { CGEventRef e = CGEventCreateScrollWheelEvent(0, kCGScrollEventUnitLine, 1, n > 0 ? 3 : -3); CGEventPost(kCGHIDEventTap, e); CFRelease(e); usleep(100000); } }
        else if (!strcmp(l, "phai3")) for (int k = 0; k < 3; k++) { gui(kCGEventRightMouseDown, kCGMouseButtonRight); usleep(40000); gui(kCGEventRightMouseUp, kCGMouseButtonRight); usleep(90000); }
        else if (!strcmp(l, "go")) { int m = atoi(v[++i]); for (int d = 1; d >= 0; d--) { CGEventRef e = CGEventCreateKeyboardEvent(0, m, d); CGEventSetFlags(e, (CGEventFlags)0); CGEventPost(kCGHIDEventTap, e); CFRelease(e); usleep(60000); } }
        else if (!strcmp(l, "phim")) { int m = atoi(v[++i]); for (int d = 1; d >= 0; d--) { CGEventRef e = CGEventCreateKeyboardEvent(0, m, d); CGEventSetFlags(e, kCGEventFlagMaskControl | kCGEventFlagMaskAlternate); CGEventPost(kCGHIDEventTap, e); CFRelease(e); usleep(50000); } }
        else if (!strcmp(l, "cho")) usleep(atof(v[++i]) * 1e6);
    }
}
