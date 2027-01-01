/* Host test of native/fruity_usb.h with a pretend Scarlett: its clock, its packets, unplugging it, and the two layouts. */
#define _GNU_SOURCE
#include "fruity_usb.h"
#include <assert.h>
#define E(...) __VA_ARGS__
/* A Solo's kind of descriptors: control 0, clock 41, output 1 and input 2 with 2 channels of 24 bits in 4 bytes, and 16-bit ones too. */
static const uint8_t solo[] = { 9,2,0,0,4,1,0,0x80,250, 9,4,0,0,0,1,1,0x20,0, 9,0x24,1,0,2,8,60,0,0, 8,0x24,0x0a,41,3,7,0,0,
  9,4,1,0,0,1,2,0x20,0,
  9,4,1,1,1,1,2,0x20,0, 16,0x24,1,1,0,1,1,0,0,0,2,3,0,0,0,0, 6,0x24,2,1,2,16, 7,5,1,0x0d,0x40,0,1,
  9,4,1,2,1,1,2,0x20,0, 16,0x24,1,1,0,1,1,0,0,0,2,3,0,0,0,0, 6,0x24,2,1,4,24, 7,5,1,0x0d,0xc8,0,1,
  9,4,2,0,0,1,2,0x20,0,
  9,4,2,1,1,1,2,0x20,0, 16,0x24,1,2,0,1,1,0,0,0,2,3,0,0,0,0, 6,0x24,2,1,4,24, 7,5,0x81,0x25,0xc8,0,1 };
static int pad, plugged = 1, alts[3], claims, rate_now, bad_rate; static uint64_t t0; static long played; static int16_t heard[48000 * 4][2]; static int nheard;
static struct { FuTransfer *t; } q[2][8]; static int qn[2]; static uint64_t due[2]; static long wrong, freed, alloced;
static uint64_t us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000; }
static int f_init(void) { return 0; }
static void *items[3] = { (void *)1, (void *)2, NULL };
static int f_list(void ***l) { *l = items; return plugged ? 2 : 1; }
static void f_unlist(void **l, int n) { (void)l; (void)n; }
static int f_describe(void *d, void *o) { uint8_t *e = o; memset(e, 0, 18); e[0] = 18; e[1] = 1; if (d == (void *)1) { e[8] = 0x4c; e[9] = 5; } else { e[4] = 0xef; e[8] = 0x35; e[9] = 0x12; e[10] = 0x11; e[11] = 0x82; } return 0; }
static int f_open(void *d, void **h) { assert(d == (void *)2); *h = (void *)7; return 0; }
static int f_close(void *h) { (void)h; return 0; }
static int f_control(void *h, uint8_t t, uint8_t r, uint16_t v, uint16_t i, uint8_t *b, uint16_t n, unsigned ms)
{
    uint8_t c[sizeof(solo)]; (void)h; (void)ms; memcpy(c, solo, sizeof(solo)); c[2] = sizeof(solo) & 255; c[3] = sizeof(solo) >> 8;
    if (t == 0x80 && r == 6) { memcpy(b, c, n); return n; }
    assert(r == 1 && v == 0x100 && i == (41 << 8)); if (t == 0x21) { rate_now = b[0] | b[1] << 8 | b[2] << 16; return 4; }
    b[0] = (bad_rate ? 44100 : rate_now) & 255; b[1] = (bad_rate ? 44100 : rate_now) >> 8; b[2] = 0; b[3] = 0; return 4;
}
static int f_claim(void *h, int i) { (void)h; (void)i; claims++; return 0; }
static int f_release(void *h, int i) { (void)h; (void)i; claims--; return 0; }
static int f_alt(void *h, int i, int a) { (void)h; alts[i] = a; return 0; }
static FuTransfer *f_alloc(int n) { FuTransfer *t = calloc(1, sizeof(*t) + 16 + n * 12); t->rest[pad] = n; alloced++; return t; }
static void f_free(FuTransfer *t) { freed++; free(t); }
static int f_submit(FuTransfer *t) { const int in = t->endpoint >> 7; if (!plugged) return -4; if (!qn[in] ) { if (due[in] && us() > due[in] + 2500 && t0) wrong++; if (!due[in] || us() > due[in]) due[in] = us(); } q[in][qn[in]++].t = t; return 0; }
static int f_cancel(FuTransfer *t) { t->flags = 99; return 0; }
static int f_events(struct timeval *tv)
{
    int in; usleep(tv->tv_usec < 300 ? tv->tv_usec : 300);
    for (in = 0; in < 2; in++) while (qn[in]) {
        FuTransfer *t = q[in][0].t; FuPacket *p = (FuPacket *)(t->rest + pad + 1); int i, k, n = t->rest[pad];
        if (t->flags != 99 && plugged && us() < due[in] + 2000) break;
        due[in] += 2000; memmove(q[in], q[in] + 1, sizeof(q[in][0]) * --qn[in]);
        if (t->flags == 99) { t->status = FU_CANCELLED; t->callback(t); continue; }
        if (!plugged) { t->status = FU_NO_DEVICE; t->callback(t); continue; }
        t->status = 0; assert(n == 16);
        for (i = 0; i < n; i++) { p[i].status = 0;
            if (in) { static int s; int32_t *b = (int32_t *)(t->buffer + i * 200); assert(p[i].length == 200); { static int z; const int f = ++z % 400 ? 6 : 7; p[i].actual = 8 * f; for (k = 0; k < f; k++, s++) { b[2 * k] = (s % 1000) * 65536; b[2 * k + 1] = 5 * 65536; } } }
            else { static int off; int32_t *b; if (!i) off = 0; b = (int32_t *)(t->buffer + off); off += p[i].length; if (i == n - 1) assert(off == t->length); assert(p[i].length == 48 || (p[i].length == 56 && !i)); for (k = 0; k < (int)p[i].length / 8; k++) { played++; if (nheard < 48000 * 4) { assert(!(b[2 * k] & 0xffff)); heard[nheard][0] = b[2 * k] >> 16; heard[nheard++][1] = b[2 * k + 1] >> 16; } } } }
        t->callback(t);
    }
    return 0;
}
static void say(const char *l) { printf("   %s\n", l); }
int main(void)
{
    FuPlan plan; assert(fu_parse(solo, sizeof(solo), &plan) && plan.control == 0 && plan.clock == 41 && plan.out.alt == 2 && plan.out.subslot == 4 && plan.out.ep == 1 && plan.in.iface == 2 && plan.in.ep == 0x81 && plan.in.sync == 1);
    for (int cut = 0; cut < (int)sizeof(solo); cut++) fu_parse(solo, cut, &plan);
    { uint8_t r[300]; srand(1); for (int k = 0; k < 200000; k++) { memcpy(r, solo, sizeof(solo)); for (int j = 0; j < 4; j++) r[rand() % sizeof(solo)] = (uint8_t)rand(); fu_parse(r, sizeof(solo), &plan); } }
    { const int16_t s[4] = { 0x1234, -2, 30000, -30000 }; uint8_t b[24]; int16_t m[2]; FuStream f = { .channels = 2, .subslot = 3 }; fu_pack(s, 2, &f, b); assert(b[0] == 0 && b[1] == 0x34 && b[2] == 0x12); fu_unpack(b, 2, &f, m); assert(m[0] == 0x1232 && m[1] == 0); }
    for (pad = 0; pad <= 2; pad += 2) {
        static FruityUsb u; int16_t g[512], m[256]; int i, k, n = 0, c = 0, last = -1, jumps = 0; uint64_t a; double took;
        memset(&u, 0, sizeof(u)); memset(due, 0, sizeof(due)); nheard = 0; played = 0; wrong = 0;
        u.api = (FuApi){ f_init, f_list, f_unlist, f_describe, f_open, f_close, f_control, f_claim, f_release, f_alt, f_alloc, f_free, f_submit, f_cancel, f_events }; u.log = say;
        memset(g, 0, sizeof(g)); assert(!fruity_usb_play(&u, g)); assert(fruity_usb_start(&u));
        for (i = 0; i < 200 && !u.playing; i++) usleep(10000);
        assert(u.playing && u.recording && u.layout == pad && alts[1] == 2 && alts[2] == 1 && claims == 2 && rate_now == 48000);
        for (i = 0; i < 4; i++) fruity_usb_play(&u, g);                     /* in step first */
        a = us(); assert(fruity_usb_listen(&u, 1));
        for (i = 0; i < 375; i++) { for (k = 0; k < 256; k++, c++) g[2 * k] = (int16_t)(c % 30000 + 1), g[2 * k + 1] = -7; assert(fruity_usb_play(&u, g));
            if (fruity_usb_hear(&u, m)) for (k = 0; k < 256; k++) { if (last >= 0 && m[k] != (last - 5 + 1) % 1000 + 5) jumps++; last = m[k]; n++; } }
        took = (us() - a) / 1e6; printf("   2 s of sound took %.3f s, recorded %d, jumps %d, empty %u\n", took, n, jumps, u.stats.out_empty);
        assert(took > 1.95 && took < 2.06 && n > 90000 && jumps == 0 && u.stats.out_empty == 0 && u.drift > 30 && u.drift - u.followed <= 1);
        for (i = 0; i < nheard && !heard[i][0]; i++) { }
        for (k = 1; k < 90000 && i + k < nheard; k++) assert(heard[i + k][0] == (heard[i + k - 1][0] % 30000) + 1 && heard[i + k][1] == -7);
        plugged = 0; a = us(); for (i = 0; i < 100 && fruity_usb_play(&u, g); i++) { } assert(us() - a < 300000 && !fruity_usb_hear(&u, m));   /* pulled out: the TV takes over at once */
        for (i = 0; i < 100 && u.handle; i++) usleep(10000);
        assert(!u.handle && claims == 0 && alloced == freed + 0); plugged = 1;
        for (i = 0; i < 500 && !u.playing; i++) usleep(10000);
        assert(u.playing && fruity_usb_play(&u, g));                        /* and back */
        fruity_usb_stop(&u); assert(u.stopped && !u.handle && claims == 0 && alts[1] == 0 && alts[2] == 0 && !fruity_usb_play(&u, g)); pthread_join(u.thread, NULL); assert(alloced == freed);
    }
    { static FruityUsb u; bad_rate = 1; pad = 0; u.api = (FuApi){ f_init, f_list, f_unlist, f_describe, f_open, f_close, f_control, f_claim, f_release, f_alt, f_alloc, f_free, f_submit, f_cancel, f_events }; u.log = say; fruity_usb_start(&u); usleep(300000); assert(!u.playing && claims == 0); fruity_usb_stop(&u); pthread_join(u.thread, NULL); }
    { FruityHoles h = { 0 }; int16_t s[2 * 1024]; for (int i = 0; i < 1024; i++) s[2 * i] = s[2 * i + 1] = i >= 300 && i < 556 ? 0 : 3000; fruity_holes(&h, s, 1024); assert(h.holes == 1); for (int i = 0; i < 1024; i++) s[2 * i] = s[2 * i + 1] = i < 10 ? 3000 : 0; for (int k = 0; k < 20; k++) fruity_holes(&h, s + (k ? 200 : 0), 800); s[0] = 3000; fruity_holes(&h, s, 1); assert(h.holes == 1); }
    puts("ok"); return 0;
}
