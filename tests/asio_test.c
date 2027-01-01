/* Host test of native/fruity_asio.h. usage: asio_test <folder> */
#include "fruity_asio.h"
#include <assert.h>
#include <stdlib.h>
#define FL "C:\\Program Files\\Image-Line\\FL Studio 2026\\FL64.exe"
int main(int c, char **v)
{
    char cmd[2000], path[1024]; struct stat s; assert(c == 2);
    assert(!fruity_asio_due(v[1], FL));                                            /* no driver: nothing is made */
    snprintf(path, sizeof(path), "%s/drive_c/Setup", v[1]); assert(stat(path, &s));
    snprintf(cmd, sizeof(cmd), "mkdir -p '%s/drive_c/Program Files/Image-Line/FL Studio ASIO' && touch '%s/drive_c/Program Files/Image-Line/FL Studio ASIO/ILWASAPI2ASIO_x64.dll'", v[1], v[1]); assert(!system(cmd));
    assert(!fruity_asio_due(v[1], "C:\\FruityStation\\setup.exe") && !fruity_asio_due(v[1], "C:\\Setup\\installer.exe") && !fruity_asio_due(v[1], FRUITY_ASIO_PROGRAM));
    assert(fruity_asio_due(v[1], FL)); snprintf(path, sizeof(path), "%s/drive_c/Setup/asio.exe", v[1]); assert(!stat(path, &s) && s.st_size == sizeof(fruity_asio_exe));
    assert(!fruity_asio_due(v[1], FL)); puts("ok"); return 0;                       /* once */
}
