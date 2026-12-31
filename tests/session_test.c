/* Host test of native/fruity_session.h (part of app/fixed-profile.patch). */
#include "fruity_session.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    assert(fruity_restart_line("0024:trace:process:CreateProcessInternalW app (null) cmdline L\"\\\"C:\\\\x\\\\fldiagnostic.exe\\\"  /restartfl \\\"C:\\\\FL64.exe\\\"\""));
    assert(!fruity_restart_line("0024:trace:process:CreateProcessInternalW app (null) cmdline L\"PluginManager.exe\""));
    assert(!fruity_restart_line("ExpandEnvironmentStringsW fldiagnostic.exe"));
    puts("ok"); return 0;
}
