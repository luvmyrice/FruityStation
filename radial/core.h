/* The radial menu itself: aiming and drawing, with no Windows or PS5 calls, so
 * the Mac test program and the PS5 app can share it. */
#include "art.h"
enum { WHEEL = 700 };                      /* the drawing is WHEEL x WHEEL pixels */
static const float dir_x[8] = { 0, .70710678f, 1, .70710678f, 0, -.70710678f, -1, -.70710678f };
static const float dir_y[8] = { -1, -.70710678f, 0, .70710678f, 1, .70710678f, 0, -.70710678f };

static float root(float v) { return v > 0 ? __builtin_sqrtf(v) : 0; }
/* The slot x,y points at (0 is up, then clockwise), or -1 inside min. A slot
 * keeps the aim until it is 27 degrees off, so edges do not flicker. */
static int radial_aim(int was, float x, float y, float min)
{
    float d = root(x * x + y * y), best = -2; int n = 0;
    if (d < min || d <= 0) return -1;
    if (was >= 0 && x * dir_x[was] + y * dir_y[was] > d * .8910065f) return was;
    for (int i = 0; i < 8; i++) { float s = x * dir_x[i] + y * dir_y[i]; if (s > best) { best = s; n = i; } }
    return n;
}
static float unit(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
/* Puts colour over a premultiplied ARGB pixel. */
static void over(unsigned *p, unsigned rgb, float a)
{
    unsigned c = *p, out = 0;
    if (a <= 0) return;
    for (int s = 0; s < 32; s += 8) {
        float src = s == 24 ? 255.f : (float)(rgb >> s & 255), v = src * a + (float)(c >> s & 255) * (1 - a) + .5f;
        out |= (unsigned)v << s;
    }
    *p = out;
}
static int text_width(const Font *f, const char *s, int n) { int w = 0; for (int i = 0; i < n; i++) w += f->adv[s[i] - 32]; return w; }
static void draw_text(unsigned *px, const Font *f, const char *s, int n, int cx, int top, unsigned rgb)
{
    int x = cx - text_width(f, s, n) / 2;
    for (int i = 0; i < n; i++) {
        int c = s[i] - 32, w = f->w[c]; const unsigned char *g = f->px + f->off[c];
        for (int j = 0; j < f->h; j++) for (int k = 0; k < w; k++) {
            int X = x + k - 1, Y = top + j;
            if (X >= 0 && Y >= 0 && X < WHEEL && Y < WHEEL) over(&px[Y * WHEEL + X], rgb, (float)g[j * w + k] / 255.f);
        }
        x += f->adv[c];
    }
}
static int length(const char *s) { int n = 0; while (s[n]) n++; return n; }

/* px: WHEEL * WHEEL premultiplied ARGB, top row first. title names the wheel. */
static void radial_draw(unsigned *px, const unsigned char slot[8], int pick, const char *title)
{
    const float mid = WHEEL / 2.f - .5f, s = .38268343f, c = .92387953f;
    for (int y = 0; y < WHEEL; y++) for (int x = 0; x < WHEEL; x++) {
        float dx = (float)x - mid, dy = (float)y - mid, r = root(dx * dx + dy * dy), u = -1e9f, v = 0, edge; int n = 0;
        unsigned *p = &px[y * WHEEL + x];
        *p = 0;
        if (r > 348) continue;
        over(p, 0x0b0e1f, unit(340.5f - r) * .94f);
        for (int i = 0; i < 8; i++) { float q = dx * dir_x[i] + dy * dir_y[i]; if (q > u) { u = q; n = i; v = dx * dir_y[i] - dy * dir_x[i]; } }
        edge = u * s - (v < 0 ? -v : v) * c - 4;                               /* distance to the gap between slots */
        over(p, n == pick ? 0xff8a0a : 0x20274f, unit(edge + .5f) * unit(r - 145.5f) * unit((n == pick ? 344.5f : 331.5f) - r));
        over(p, 0x141833, unit(133.5f - r));
    }
    for (int i = 0; i < 8; i++) {
        const Action *a = &action[slot[i]]; int on = i == pick, X = (int)(mid + 246 * dir_x[i]), Y = (int)(mid + 246 * dir_y[i]), n = length(a->name), cut = 0;
        unsigned ink = on ? 0x1b0f00 : 0xf2f4ff;
        for (int j = 0; j < ICON * ICON; j++)
            over(&px[(Y - 44 + j / ICON) * WHEEL + X - ICON / 2 + j % ICON], on ? ink : 0x6fe3ec, (float)icon[slot[i]][j] / 255.f);
        if (n > 9) for (int j = 1; j < n; j++) if (a->name[j] == ' ' && a->name[j + 1] != '/') { cut = j; break; }
        if (cut) { draw_text(px, &small, a->name, cut, X, Y + 2, ink); draw_text(px, &small, a->name + cut + 1, n - cut - 1, X, Y + 25, ink); }
        else draw_text(px, &small, a->name, n, X, Y + 2, ink);
    }
    if (pick < 0) { draw_text(px, &big, title, length(title), WHEEL / 2, 318, 0xf2f4ff); draw_text(px, &small, "Let go to cancel", 16, WHEEL / 2, 353, 0xaab2d8); }
    else {
        const Action *a = &action[slot[pick]];
        draw_text(px, &big, a->name, length(a->name), WHEEL / 2, 318, 0xf2f4ff); draw_text(px, &small, a->keys, length(a->keys), WHEEL / 2, 353, 0xffcc08);
    }
}
