/* Host test of native/fruity_session.h (part of app/fixed-profile.patch). */
#include "fruity_session.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
static void put(const char *p, const char *t) { FILE *f = fopen(p, "wb"); assert(f); fputs(t, f); fclose(f); }
static int is(const char *p, const char *t) { char b[64] = ""; FILE *f = fopen(p, "rb"); if (!f) return 0; b[fread(b, 1, 63, f)] = 0; fclose(f); return !strcmp(b, t); }
int main(void)
{
    assert(fruity_restart_line("0024:trace:process:CreateProcessInternalW app (null) cmdline L\"\\\"C:\\\\x\\\\fldiagnostic.exe\\\"  /restartfl \\\"C:\\\\FL64.exe\\\"\""));
    assert(!fruity_restart_line("0024:trace:process:CreateProcessInternalW app (null) cmdline L\"PluginManager.exe\""));
    assert(!fruity_restart_line("ExpandEnvironmentStringsW fldiagnostic.exe"));
    FruityTyping t = {0}; uint64_t ms = 1000; int n;
#define CLICK(before, after, hold, usb) (n = fruity_typing(&t, 1, 0, before, usb, 0, ms), ms += hold, n += fruity_typing(&t, 0, 1, before, 0, 0, ms), \
        n += fruity_typing(&t, 0, 0, after, 0, 0, ms + 60), ms += 200, n += fruity_typing(&t, 0, 0, after, 0, 0, ms), ms += 16, n += fruity_typing(&t, 0, 0, after, 0, 0, ms))
    CLICK(1, 1, 80, 0); assert(n == 1);       /* a text box: once */
    CLICK(0, 0, 80, 0); assert(n == 0);       /* a button */
    CLICK(1, 1, 900, 0); assert(n == 0);      /* selecting text by dragging */
    CLICK(1, 0, 80, 0); assert(n == 0);       /* the box went away */
    CLICK(1, 1, 80, 1); assert(n == 0);       /* someone types on a USB keyboard */
    ms += FRUITY_TYPED_MS; CLICK(1, 1, 80, 0); assert(n == 1);
    fruity_typing(&t, 1, 0, 1, 0, 0, ms); fruity_typing(&t, 0, 0, 1, 0, 1, ms + 16); assert(!fruity_typing(&t, 0, 1, 1, 0, 0, ms + 32) && !fruity_typing(&t, 0, 0, 1, 0, 0, ms + 400));
    /* the setup screen's next program */
    char d[] = "/tmp/fruityXXXXXX", at[64]; assert(mkdtemp(d) && !chdir(d));
    snprintf(at, sizeof(at), "%s/drive_c", d); mkdir(at, 0755); mkdir("drive_c/FruityStation", 0755); put("p", "setup");
    assert(!fruity_next(d, "p") && is("p", "setup"));
    put("drive_c/FruityStation/next.profile", ""); assert(!fruity_next(d, "p") && is("p", "setup"));             /* an empty file never replaces it */
    put("drive_c/FruityStation/next.profile", "; now\nA"); put("drive_c/FruityStation/then.profile", "B");
    assert(fruity_next(d, "p") == 2 && is("p", "; now\nA") && fruity_next(d, "p") == 1 && is("p", "B") && !fruity_next(d, "p"));
    fruity_ended(d); assert(!access("drive_c/FruityStation/ended", 0));
    char exe[64] = "old"; put("p", "; now\r\n[application]\r\nid = x\r\nexecutable = C:\\Setup\\installer.exe\r\nprefix = y\n");
    assert(fruity_program("p", exe, sizeof(exe)) && !strcmp(exe, "C:\\Setup\\installer.exe") && !fruity_program("p", exe, 8) && !fruity_program("none", exe, sizeof(exe)));
    assert(!fruity_welcomes(exe) && !fruity_welcomes("C:\\FruityStation\\setup.exe") && fruity_welcomes("C:\\Program Files\\Image-Line\\FL Studio 2026\\FL64.exe"));
    puts("ok"); return 0;
}
