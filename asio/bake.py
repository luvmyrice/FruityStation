"""Developer step: puts asio.exe into the title. usage: python3 asio/bake.py <prospero-win>/native/fruity_asio.h"""
import pathlib, sys
b = (pathlib.Path(__file__).resolve().parent / "asio.exe").read_bytes(); rows = "\n".join("    " + ",".join(map(str, b[i:i + 32])) + "," for i in range(0, len(b), 32))
pathlib.Path(sys.argv[1]).write_text('''#ifndef FRUITY_ASIO_H
#define FRUITY_ASIO_H

/* FL Studio's own ASIO driver, once per Windows folder: Image-Line's installer cannot register the 64-bit one on a PS5
 * (see asio/asio.c, whose program this is, made by asio/bake.py). Without it FL Studio has no inputs, and the older
 * Windows output crackles in big projects. No PS5 calls: tested on a PC. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define FRUITY_ASIO_PROGRAM "C:\\\\Setup\\\\asio.exe"
static const uint8_t fruity_asio_exe[] = {
''' + rows + '''
};
/* 1 when the program should run before FL Studio: the driver is there and it never ran. Its log says that it did,
 * whatever came of it, so a driver that refuses is not asked at every start. */
static inline int fruity_asio_due(const char *prefix, const char *program)
{
    char path[1024]; struct stat info; FILE *f; int ok;
    const char *name = strrchr(program, '\\\\');
    if (!name || strcmp(name, "\\\\FL64.exe")) return 0;
    if ((size_t)snprintf(path, sizeof(path), "%s/drive_c/Program Files/Image-Line/FL Studio ASIO/ILWASAPI2ASIO_x64.dll", prefix) >= sizeof(path) || stat(path, &info)) return 0;
    snprintf(path, sizeof(path), "%s/drive_c/FruityStation/asio.log", prefix); if (!stat(path, &info)) return 0;
    snprintf(path, sizeof(path), "%s/drive_c/FruityStation", prefix); (void)mkdir(path, 0777); (void)chmod(path, 0777);
    snprintf(path, sizeof(path), "%s/drive_c/Setup", prefix); (void)mkdir(path, 0777); (void)chmod(path, 0777);
    snprintf(path, sizeof(path), "%s/drive_c/Setup/asio-off", prefix); if (!stat(path, &info)) return 0;
    snprintf(path, sizeof(path), "%s/drive_c/Setup/asio.exe", prefix); (void)remove(path);
    if (!(f = fopen(path, "wb"))) return 0;
    ok = fwrite(fruity_asio_exe, 1, sizeof(fruity_asio_exe), f) == sizeof(fruity_asio_exe); if (fclose(f)) ok = 0;
    (void)chmod(path, 0777); if (!ok) return 0;
    /* A program that never gets as far as its log must not stand before FL Studio for ever. */
    snprintf(path, sizeof(path), "%s/drive_c/FruityStation/asio.log", prefix);
    if (!(f = fopen(path, "wb"))) return 0;
    fputs("started\\n", f); fclose(f); (void)chmod(path, 0666); return 1;
}
#endif
''')
