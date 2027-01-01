/* Host test of native/fruity_qr.h and native/fruity_report.h. qr <text>: the code as 0 and 1. find <folder> <out>: a report. */
#include "fruity_qr.h"
#include "fruity_report.h"
#include <assert.h>
int main(int c, char **v)
{
    static FruityQr q; static FruityReport r; char name[80], out[64];
    if (c == 3 && !strcmp(v[1], "qr")) { if (!fruity_qr(&q, v[2])) { puts("long"); return 0; } for (int y = 0; y < q.n; y++) { for (int x = 0; x < q.n; x++) putchar('0' + q.dark[y][x]); putchar('\n'); } return 0; }
    if (c == 3 && !strcmp(v[1], "exe")) { fruity_exe_version(v[2], out, sizeof(out)); puts(out); return 0; }
    if (c == 3 && !strcmp(v[1], "clean")) { static char o[4096]; printf("%d ", report_clean(v[2], o, sizeof(o))); puts(o); return 0; }
    assert(c == 4); if (!fruity_report_find(&r, v[2], "fl-studio")) { puts("fine"); return 0; }
    snprintf(out, sizeof(out), "%.50s/about", v[3]); fruity_report_about(&r, out, "0.7.1", "14.23", "26.2.3"); fruity_report_url(&r);
    printf("%s | %s | %s | %s | %s\n%s\n", report_what(r.kind), r.ran, r.memory, r.detail, r.version, r.url); printf("usb=%d\n", fruity_report_usb(&r, v[3], 1, name, sizeof(name))); return 0;
}
