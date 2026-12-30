// Công cụ lúc phát triển: vẽ mọi tư thế ra PNG để xem, và ảnh nguồn cho biểu tượng.
#include "draw.h"
static void save(Bitmap &b, const wchar_t *f) {
    CLSID id; CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &id); b.Save(f, &id, NULL);
}
int main() {
    GdiplusStartupInput in; ULONG_PTR tok; GdiplusStartup(&tok, &in, 0);
    const float S = 1.7f; const int cw = int(CAT_W * S), ch = int(CAT_H * S);
    {
        Bitmap b(cw * 6, ch * 6, PixelFormat32bppPARGB); Graphics g(&b);
        for (int r = 0; r < 6; r++) for (int k = 0; k < 6; k++) {
            CatState s; s.coat = r; s.t = 1.2f;
            float sq = 0, hop = 0;
            if (k == 0) s.pose = SIT;
            if (k == 1) { s.pose = STAND; s.run = 1; s.gait = 0.9f; }
            if (k == 2) { s.pose = STAND; s.hit = .3f; }
            if (k == 3) { s.pose = STAND; s.hit = .55f; sq = 1; }
            if (k == 4) { s.pose = ROLL; s.roll = 25.f + r * 50; }
            if (k == 5) s.pose = SLEEP;
            bool left = r == 5;
            Bitmap c(cw, ch, PixelFormat32bppPARGB); { Graphics q(&c); q.Clear(r == 4 ? C(0x202228) : k % 2 ? C(0xF3F3F3) : C(0xDCE8F0)); drawCat(q, s, S, left);
                q.TranslateTransform((left ? CAT_W - CAT_OX - BALL_X - BALL_OX : CAT_OX + BALL_X - BALL_OX) * S, (CAT_OY - BALL_R - BALL_OY) * S); drawBall(q, S, k * 40.f, sq, hop); }
            g.DrawImage(&c, k * cw, r * ch, cw, ch);
        }
        save(b, L"sheet.png");
    }
    {
        Bitmap b(1024, 1024, PixelFormat32bppPARGB); { Graphics g(&b); quality(g);
        g.TranslateTransform(500, 600); g.ScaleTransform(15.6f, 15.6f);
        CatState s; Cat(g, s, true).head(0, 0, 0, 1); Cat(g, s, false).head(0, 0, 0, 1); }
        save(b, L"icon.png");
    }
    GdiplusShutdown(tok);
}
