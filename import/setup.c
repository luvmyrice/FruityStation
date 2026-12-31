/* fruitystation-setup.exe: run once per Windows setup. Writes FL Studio's folder paths, for the
 * folders beside this program. The list is in fruitystation-paths.txt, made by
 * prepare_import.sh; each line is root|name|path below this folder, where root is M (machine),
 * W (machine, 32-bit view) or U (user). Only Image-Line\\Shared\\Paths is ever written, so no
 * license entries. It also puts the free fonts in fruitystation-fonts into C:\\windows\\Fonts where
 * they are missing: FLEX and Fruity Delay 3 crash without them. Results go to fruitystation-setup.log beside it. */
typedef unsigned short WCHAR; typedef unsigned int DWORD; typedef int BOOL, LONG; typedef void *HANDLE; typedef unsigned long long U64;
#ifdef HOSTTEST
#define API
#define IMP extern
#else
#define API __stdcall
#define IMP __declspec(dllimport)
#endif
#define W(s) ((const WCHAR *)L##s)
IMP void API ExitProcess(DWORD); IMP DWORD API GetModuleFileNameW(HANDLE, WCHAR *, DWORD); IMP const WCHAR *API GetCommandLineW(void);
IMP DWORD API GetFileAttributesW(const WCHAR *); IMP HANDLE API CreateFileW(const WCHAR *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
IMP BOOL API CopyFileW(const WCHAR *, const WCHAR *, BOOL); IMP BOOL API CreateDirectoryW(const WCHAR *, void *);
IMP BOOL API ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
IMP BOOL API WriteFile(HANDLE, const void *, DWORD, DWORD *, void *); IMP BOOL API CloseHandle(HANDLE);
IMP LONG API RegCreateKeyExW(HANDLE, const WCHAR *, DWORD, WCHAR *, DWORD, DWORD, void *, HANDLE *, DWORD *);
IMP LONG API RegSetValueExW(HANDLE, const WCHAR *, DWORD, DWORD, const void *, DWORD); IMP LONG API RegCloseKey(HANDLE); IMP LONG API RegFlushKey(HANDLE);
IMP int API MessageBoxW(HANDLE, const WCHAR *, const WCHAR *, DWORD);
#ifndef HOSTTEST
void *memset(void *d, int c, U64 n) { volatile char *p = d; while (n--) *p++ = (char)c; return d; }
#endif
static WCHAR dir[600], path[800]; static HANDLE logfile;
static void put(const WCHAR *s) { char b[800]; DWORD n = 0, w; while (s[n] && n < 799) { b[n] = s[n] < 128 ? (char)s[n] : '?'; n++; }
    if (logfile != (HANDLE)-1) WriteFile(logfile, b, n, &w, 0); }
static void join(const WCHAR *rel) { int n = 0; const WCHAR *a = dir; while (*a) path[n++] = *a++; while (*rel && n < 798) path[n++] = *rel++; path[n] = 0; }
static int has(const WCHAR *s, const WCHAR *f) { for (; *s; s++) { int i = 0; while (f[i] && s[i] == f[i]) i++; if (!f[i]) return 1; } return 0; }
static WCHAR target[80];
static void fonts(void)
{   /* A missing font does not stop FL Studio, so this never fails the setup. */
    static const WCHAR *const f[] = { L"arial.ttf", L"arialbd.ttf", L"verdana.ttf", L"verdanab.ttf" };
    static const WCHAR to[] = L"C:\\windows\\Fonts\\", from[] = L"fruitystation-fonts\\"; WCHAR src[60]; int i, n, k;
    CreateDirectoryW(W("C:\\windows\\Fonts"), 0);
    for (i = 0; i < 4; i++) {
        for (n = 0; to[n]; n++) target[n] = to[n];
        for (k = 0; f[i][k]; k++) target[n++] = f[i][k];
        target[n] = 0;
        for (n = 0; from[n]; n++) src[n] = from[n];
        for (k = 0; f[i][k]; k++) src[n++] = f[i][k];
        src[n] = 0; join(src);
        put(W("font ")); put(f[i]);
        if (GetFileAttributesW(target) != 0xFFFFFFFFu) put(W(" : already there\r\n"));
        else put(CopyFileW(path, target, 1) ? W(" : ok\r\n") : W(" : NOT COPIED\r\n"));
    }
}
static char text[16384]; static WCHAR name[128], rel[400];
void entry(void)
{
    static const struct { char id; DWORD root; const WCHAR *key; } where[] = {
        { 'M', 0x80000002u, L"Software\\Image-Line\\Shared\\Paths" },
        { 'W', 0x80000002u, L"Software\\Wow6432Node\\Image-Line\\Shared\\Paths" },
        { 'U', 0x80000001u, L"Software\\Image-Line\\Shared\\Paths" } };
    int i, k, n, cut = 0, bad = 0, wrote = 0, quiet = has(GetCommandLineW(), W("--quiet")); DWORD got = 0; HANDLE f; char *p;
    GetModuleFileNameW(0, dir, 598);
    for (i = 0; dir[i]; i++) if (dir[i] == '\\') cut = i + 1;
    dir[cut] = 0;
    join(W("fruitystation-setup.log")); logfile = CreateFileW(path, 0x40000000, 1, 0, 2, 0x80, 0);
    put(W("FruityStation setup 0.1.1\r\nFolder: ")); put(dir); put(W("\r\n"));
    join(W("fruitystation-paths.txt")); f = CreateFileW(path, 0x80000000, 1, 0, 3, 0x80, 0);
    if (f != (HANDLE)-1) { if (!ReadFile(f, text, sizeof text - 1, &got, 0)) got = 0; CloseHandle(f); }
    if (!got) { bad = 1; put(W("MISSING fruitystation-paths.txt\r\n")); }
    for (p = text; *p && !bad; ) {
        char id = *p; HANDLE key = 0; LONG rc = 87; DWORD len = 0;
        if (id == '\n' || id == '\r') { p++; continue; }
        if (p[1] != '|') { bad = 1; put(W("BAD LINE\r\n")); break; }
        for (p += 2, n = 0; *p && *p != '|' && *p != '\n'; p++) if (n < 127) name[n++] = (unsigned char)*p;
        name[n] = 0; if (*p != '|') { bad = 1; put(W("BAD LINE\r\n")); break; }
        for (p++, n = 0; *p && *p != '\n' && *p != '\r'; p++) if (n < 199) rel[n++] = (unsigned char)*p;
        rel[n] = 0; join(rel);
        put(name); put(W(" = ")); put(path);
        if (rel[0] && GetFileAttributesW(path) == 0xFFFFFFFFu) { put(W(" : not here, skipped\r\n")); continue; }
        for (k = 0; k < 3; k++) if (where[k].id == id) {
            rc = RegCreateKeyExW((HANDLE)(long long)(int)where[k].root, where[k].key, 0, 0, 0, 0x20006, 0, &key, 0);
            while (path[len]) len++;
            if (!rc) rc = RegSetValueExW(key, name, 0, 1, path, (len + 1) * 2);
            if (key) { if (!rc) RegFlushKey(key); RegCloseKey(key); }
        }
        if (rc) bad = 1; else wrote++;
        put(rc ? W(" : FAILED\r\n") : W(" : ok\r\n"));
    }
    if (!wrote) bad = 1;
    fonts();
    put(bad ? W("RESULT: FAILED\r\n") : W("RESULT: ok\r\n"));
    if (logfile != (HANDLE)-1) CloseHandle(logfile);
    if (!quiet) MessageBoxW(0, bad ? W("Setup failed. See fruitystation-setup.log.") : W("Folder paths written. You can start FL64.exe now."), W("FruityStation setup"), 0);
    ExitProcess(bad);
}
