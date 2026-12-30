// Công cụ lúc phát triển: vẽ mọi tư thế ra PNG để xem, và ảnh nguồn cho biểu tượng.
#include "draw.h"
static void save(Bitmap &b, const wchar_t *f) {
    CLSID id; CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &id); b.Save(f, &id, NULL);
}
int main() {
    GdiplusStartupInput in; ULONG_PTR tok; GdiplusStartup(&tok, &in, 0);
    const float S = 3.4f; const int cw = int(CAT_W * S), ch = int(CAT_H * S);
    {
        Bitmap b(cw * 6, ch * 7, PixelFormat32bppPARGB); Graphics g(&b);
        for (int r = 0; r < 7; r++) for (int k = 0; k < 6; k++) {
            CatState s; s.coat = r; s.t = 1.2f;
            float sq = 0, hop = 0;
            if (k == 0) s.snap(SIT);
            if (k == 1) { s.snap(STAND); s.run = 1; s.gait = 0.9f; }
            if (k == 2) { s.snap(STAND); s.hit = .3f; }
            if (k == 3) { s.snap(STAND); s.hit = .55f; sq = 1; }
            if (k == 4) { s.snap(ROLL); s.roll = 25.f + r * 50; }
            if (k == 5) s.snap(SLEEP);
            bool left = r == 6; s.face = left ? -1 : 1;
            Bitmap c(cw, ch, PixelFormat32bppPARGB); { Graphics q(&c); q.Clear(r == 5 ? C(0x202228) : k % 2 ? C(0xF3F3F3) : C(0xDCE8F0)); drawCat(q, s, S);
                q.TranslateTransform((left ? CAT_W - CAT_OX - BALL_X - BALL_OX : CAT_OX + BALL_X - BALL_OX) * S, (CAT_OY - BALL_R - BALL_OY) * S); drawBall(q, S, k * 40.f, sq, hop); }
            g.DrawImage(&c, k * cw, r * ch, cw, ch);
        }
        save(b, L"sheet.png");
    }
    {
        Bitmap b(1024, 1024, PixelFormat32bppPARGB); { Graphics g(&b); quality(g);
        g.TranslateTransform(505, 665); g.ScaleTransform(15, 15);
        CatState s; Sleek(g, s, true).head(0, 0, 0, 1, 1, 0); Sleek(g, s, false).head(0, 0, 0, 1, 1, 0); }
        save(b, L"icon.png");
    }
    GdiplusShutdown(tok);
}
