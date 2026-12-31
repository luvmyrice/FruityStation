/* Host test of native/fruity_radial.h (part of app/fixed-profile.patch). Give a file name to save a picture. */
#include "fruity_radial.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
enum { CROSS = 0x4000, L2 = FRUITY_L2 };
static FruityRadial r; static uint64_t ms = 1000; static char log_[400]; static uint32_t was; static FruityPad out;
static void step(uint32_t held, float x, float y, int idle)
{
    FruityKey k[FRUITY_KEYS]; FruityPad p = { held, held & ~was, was & ~held, { x, 0 }, { y, 0 }, held & FRUITY_R2 ? 255 : 0, 0 };
    was = held; int n = fruity_radial_step(&r, &p, idle, ms, k); assert(n <= FRUITY_KEYS);
    for (int i = 0; i < n; i++) sprintf(log_ + strlen(log_), "%c%d ", k[i].down ? '+' : '-', k[i].vk);
    out = p; ms += 16;
}
static void keys(const char *want) { for (int i = 0; i < 10; i++) step(0, 0, 0, 0); if (strcmp(log_, want)) { fprintf(stderr, "got '%s' want '%s'\n", log_, want); abort(); } log_[0] = 0; }
int main(int argc, char **argv)
{
    fruity_radial_init(&r);
    step(CROSS, 0, 0, 0); assert(out.held == CROSS && out.pressed == CROSS && !out.still); step(0, 0, 0, 0); assert(out.released == CROSS);
    step(FRUITY_L1, 0, 0, 0); assert(r.open == 0 && !out.held && out.still);
    step(FRUITY_L1, 1, 0, 0); assert(r.pick == 2); step(0, 1, 0, 0); assert(r.sent == 2 && out.still); step(0, 1, 0, 0); assert(out.still);
    step(0, 0, 0, 0); assert(!out.still); keys("+120 -120 ");                                         /* right: the mixer, F9 */
    step(FRUITY_R1, 0, 0, 0); step(FRUITY_R1, 0, -1, 0); step(0, 0, 0, 0); keys("+17 +83 -83 -17 ");  /* up: save, Ctrl+S */
    step(L2, 0, 0, 0); assert(out.held == L2);                                                        /* Ctrl is let go before a wheel opens */
    step(L2 | FRUITY_R1, 0, 0, 0); assert(!out.held && out.released == L2);
    step(L2, 0, 0, 0); assert(!out.held); step(L2, 0, 0, 0); assert(!out.held && !out.pressed); keys("");
    step(FRUITY_R1, 0, 0, 0); step(FRUITY_R1, 0, -1, 0); step(FRUITY_R1 | FRUITY_CANCEL, 0, -1, 0); assert(r.open < 0 && !out.held);
    step(FRUITY_R1, 0, 0, 0); assert(r.open < 0 && !out.held); keys("");                              /* Circle cancels, and does not click */
    step(FRUITY_R2, 0, 0, 0); keys("");                                                               /* no last tool yet */
    step(FRUITY_R2, 0, 0, 0); step(FRUITY_R2, 0, -1, 0); step(0, 0, 0, 0); keys("+80 -80 ");          /* draw */
    step(FRUITY_R2, 0, 0, 0); step(FRUITY_R2, 0, 1, 0); step(0, 0, 0, 0); assert(r.sent >= FIRST_TOOL); keys("+68 -68 ");         /* delete */
    step(FRUITY_R2, 0, 0, 0); step(0, 0, 0, 0); keys("+80 -80 ");                                     /* a quick tap: back to draw */
    step(FRUITY_R2, 0, 0, 0); ms += 400; step(0, 0, 0, 0); keys("");                                  /* a long hold without aiming: nothing */
    step(FRUITY_L1, 0, 0, 0); step(FRUITY_L1, 1, 0, 1); assert(r.open < 0); step(0, 0, 0, 1); keys(""); /* the PS5 keyboard came up */
    r.queued = 8; step(CROSS, 0, 0, 0); assert(r.sent == 8 && !out.held && r.queued < 0); keys("+17 +83 -83 -17 ");  /* the menu's Save */
    static uint32_t f[1920 * 1080]; for (int i = 0; i < 1920 * 1080; i++) f[i] = 0xff405060;
    step(FRUITY_R1, 0, 0, 0); step(FRUITY_R1, 1, 0, 0); assert(r.dirty);
    clock_t t = clock(); fruity_radial_over(&r, (uint8_t *)f, 1920, 1080, 7680); double a = clock() - t;
    t = clock(); fruity_radial_over(&r, (uint8_t *)f, 1920, 1080, 7680); fprintf(stderr, "new picture %.1f ms, same picture %.1f ms\n", a * 1e3 / CLOCKS_PER_SEC, (clock() - t) * 1e3 / CLOCKS_PER_SEC);
    assert(f[0] == 0xff405060 && f[190 * 1920 + 610] == 0xff405060 && f[540 * 1920 + 960 - 280] != 0xff405060);
    static uint32_t tiny[64 * 64]; fruity_radial_over(&r, (uint8_t *)tiny, 64, 64, 256);
    if (argc > 1) { FILE *o = fopen(argv[1], "wb"); fprintf(o, "P6 1920 1080 255\n"); for (int i = 0; i < 1920 * 1080; i++) { fputc(f[i] >> 16 & 255, o); fputc(f[i] >> 8 & 255, o); fputc(f[i] & 255, o); } fclose(o); }
    puts("ok"); return 0;
}
