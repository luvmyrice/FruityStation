/* Host test of native/fruity_prepare.h (part of app/fixed-profile.patch). usage: prepare_test <app> <data root> [stop after bytes] */
#define _GNU_SOURCE
#include "fruity_prepare.h"
static uint64_t stop; static unsigned ticks;
static void tick(FruityPrepare *p) { ticks++; if (stop && p->done >= stop) _exit(9); }   /* the console is switched off */
int main(int argc, char **argv)
{
    static char buffer[1 << 20]; static FruityPrepare p; int r;
    p.tick = tick; p.buffer = buffer; p.buffer_size = sizeof(buffer); if (argc > 3) stop = strtoull(argv[3], NULL, 10);
    r = fruity_prepare(&p, argv[1], argv[2]);
    printf("result=%d files=%u bytes=%llu/%llu ticks=%d error=%s %s\n", r, p.files, (unsigned long long)p.done, (unsigned long long)p.all, ticks > 0, p.error ? strerror(p.error) : "-", p.path);
    return 0;
}
