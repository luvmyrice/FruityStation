/* Host test of native/fruity_session.h (part of app/fixed-profile.patch). */
#include "fruity_session.h"
#include <assert.h>
#include <stdio.h>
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
    puts("ok"); return 0;
}
