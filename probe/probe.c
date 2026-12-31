/* FruityStation probe 0.1.1: tests the Windows features FL Studio leans on and
 * writes each result to fruitystation-probe.log beside the program at once, so
 * a crash still leaves a trail. No CRT and no SDK headers: see build.sh. */
typedef unsigned short WCHAR; typedef unsigned int DWORD, UINT; typedef int BOOL, LONG;
typedef unsigned long long U64; typedef long long I64; typedef unsigned short WORD;
typedef void *HANDLE; typedef U64 WPARAM; typedef I64 LPARAM, LRESULT;
#ifdef HOSTTEST
#define API
#define IMP extern
#define W(s) ((const WCHAR *)L##s)           /* built with -fshort-wchar */
#else
#define API __stdcall
#define IMP __declspec(dllimport)
#define W(s) ((const WCHAR *)L##s)
#endif
typedef LRESULT (API *WNDPROC)(HANDLE, UINT, WPARAM, LPARAM);
typedef DWORD (API *THREADPROC)(void *);
typedef struct { LONG l, t, r, b; } RECT;
typedef struct { LONG x, y; } POINT;
typedef struct { HANDLE hwnd; UINT msg; WPARAM w; LPARAM l; DWORD time; POINT pt; } MSG;
typedef struct { HANDLE hdc; BOOL erase; RECT rc; BOOL a, b; unsigned char r[32]; } PAINTSTRUCT;
typedef struct { UINT style; WNDPROC proc; int cls, wnd; HANDLE inst, icon, cur, bg; const WCHAR *menu, *name; } WNDCLASSW;
typedef struct { DWORD cb; WCHAR *r0, *desk, *title; DWORD x, y, xs, ys, xc, yc, fill, flags; WORD show, r1; void *r2; HANDLE in, out, err; } STARTUPINFOW;
typedef struct { HANDLE proc, thread; DWORD pid, tid; } PROCINFO;
typedef struct { WORD arch, r; DWORD page; void *lo, *hi; U64 mask; DWORD ncpu, type, gran; WORD level, rev; } SYSINFO;
typedef struct { DWORD len, load; U64 phys, aphys, page, apage, virt, avirt, ext; } MEMSTAT;
typedef struct { WORD tag, ch; DWORD rate, bps; WORD align, bits, extra; } WAVEFMT;
typedef struct { char *data; DWORD len, rec; U64 user; DWORD flags, loops; void *next; U64 res; } WAVEHDR;

IMP BOOL API QueryPerformanceCounter(I64 *); IMP BOOL API QueryPerformanceFrequency(I64 *);
IMP void API ExitProcess(UINT); IMP void API Sleep(DWORD); IMP DWORD API GetLastError(void);
IMP HANDLE API GetModuleHandleW(const WCHAR *); IMP DWORD API GetModuleFileNameW(HANDLE, WCHAR *, DWORD);
IMP const WCHAR *API GetCommandLineW(void); IMP HANDLE API LoadLibraryW(const WCHAR *);
IMP HANDLE API CreateFileW(const WCHAR *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
IMP BOOL API WriteFile(HANDLE, const void *, DWORD, DWORD *, void *); IMP BOOL API ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
IMP BOOL API FlushFileBuffers(HANDLE); IMP BOOL API CloseHandle(HANDLE); IMP BOOL API DeleteFileW(const WCHAR *);
IMP DWORD API GetFileAttributesW(const WCHAR *); IMP void API GetSystemInfo(SYSINFO *); IMP BOOL API GlobalMemoryStatusEx(MEMSTAT *);
IMP HANDLE API CreateThread(void *, U64, THREADPROC, void *, DWORD, DWORD *); IMP BOOL API SetThreadPriority(HANDLE, int);
IMP HANDLE API GetCurrentThread(void); IMP HANDLE API CreateEventW(void *, BOOL, BOOL, const WCHAR *);
IMP DWORD API WaitForSingleObject(HANDLE, DWORD); IMP BOOL API GetExitCodeProcess(HANDLE, DWORD *);
IMP BOOL API CreateProcessW(const WCHAR *, WCHAR *, void *, void *, BOOL, DWORD, void *, const WCHAR *, STARTUPINFOW *, PROCINFO *);
IMP WORD API RegisterClassW(const WNDCLASSW *); IMP LRESULT API DefWindowProcW(HANDLE, UINT, WPARAM, LPARAM);
IMP HANDLE API CreateWindowExW(DWORD, const WCHAR *, const WCHAR *, DWORD, int, int, int, int, HANDLE, HANDLE, HANDLE, void *);
IMP BOOL API SetLayeredWindowAttributes(HANDLE, DWORD, unsigned char, DWORD); IMP BOOL API PostMessageW(HANDLE, UINT, WPARAM, LPARAM);
IMP BOOL API DestroyWindow(HANDLE); IMP BOOL API InvalidateRect(HANDLE, const RECT *, BOOL); IMP void API PostQuitMessage(int);
IMP BOOL API GetMessageW(MSG *, HANDLE, UINT, UINT); IMP BOOL API TranslateMessage(const MSG *); IMP LRESULT API DispatchMessageW(const MSG *);
IMP HANDLE API BeginPaint(HANDLE, PAINTSTRUCT *); IMP BOOL API EndPaint(HANDLE, const PAINTSTRUCT *);
IMP int API FillRect(HANDLE, const RECT *, HANDLE); IMP BOOL API GetClientRect(HANDLE, RECT *); IMP HANDLE API LoadCursorW(HANDLE, const WCHAR *);
IMP int wsprintfW(WCHAR *, const WCHAR *, ...);
IMP HANDLE API GetStockObject(int); IMP BOOL API TextOutW(HANDLE, int, int, const WCHAR *, int);
IMP DWORD API SetTextColor(HANDLE, DWORD); IMP int API SetBkMode(HANDLE, int);
IMP LONG API RegCreateKeyExW(HANDLE, const WCHAR *, DWORD, WCHAR *, DWORD, DWORD, void *, HANDLE *, DWORD *);
IMP LONG API RegSetValueExW(HANDLE, const WCHAR *, DWORD, DWORD, const void *, DWORD);
IMP LONG API RegQueryValueExW(HANDLE, const WCHAR *, DWORD *, DWORD *, void *, DWORD *); IMP LONG API RegCloseKey(HANDLE);
IMP UINT API waveOutGetNumDevs(void); IMP UINT API waveInGetNumDevs(void); IMP UINT API midiInGetNumDevs(void); IMP UINT API midiOutGetNumDevs(void);
IMP UINT API timeBeginPeriod(UINT); IMP UINT API timeEndPeriod(UINT);
IMP UINT API waveOutOpen(HANDLE *, UINT, const WAVEFMT *, U64, U64, DWORD); IMP UINT API waveOutClose(HANDLE); IMP UINT API waveOutReset(HANDLE);
IMP UINT API waveOutPrepareHeader(HANDLE, WAVEHDR *, UINT); IMP UINT API waveOutUnprepareHeader(HANDLE, WAVEHDR *, UINT); IMP UINT API waveOutWrite(HANDLE, WAVEHDR *, UINT);

#ifndef HOSTTEST
int _fltused = 0;
void *memset(void *d, int c, U64 n) { volatile char *p = d; while (n--) *p++ = (char)c; return d; }
void *memcpy(void *d, const void *s, U64 n) { volatile char *p = d; const char *q = s; while (n--) *p++ = *q++; return d; }
#endif

enum { LINES = 44, WIDTH = 200, WM_APP_LAYERED = 0x8001, WM_APP_LAYERED_END = 0x8002 };
static WCHAR lines[LINES][WIDTH]; static volatile LONG nlines;
static WCHAR dir[600], exe[600]; static HANDLE logfile, mainwnd, popup; static I64 qpf;
static HANDLE BAD = (HANDLE)-1;

static int len16(const WCHAR *s) { int n = 0; while (s[n]) n++; return n; }
static void join(WCHAR *out, const WCHAR *a, const WCHAR *b)
{ int n = 0; while (*a && n < 590) out[n++] = *a++; while (*b && n < 598) out[n++] = *b++; out[n] = 0; }
static int has(const WCHAR *s, const WCHAR *find)
{ for (; *s; s++) { int i = 0; while (find[i] && s[i] == find[i]) i++; if (!find[i]) return 1; } return 0; }
static I64 us(void) { I64 t; QueryPerformanceCounter(&t); return qpf ? t / qpf * 1000000 + t % qpf * 1000000 / qpf : 0; }

/* All log text is ASCII; the window shows the last lines. */
static LONG busy;
static void say(const WCHAR *text)
{
    char out[WIDTH + 2]; DWORD done; int i, n = len16(text), slot;
    while (__atomic_exchange_n(&busy, 1, __ATOMIC_ACQUIRE)) Sleep(0);   /* two threads log */
    if (n > WIDTH - 1) n = WIDTH - 1;
    for (i = 0; i < n; i++) out[i] = (char)text[i];
    out[n] = '\r'; out[n + 1] = '\n';
    if (logfile != BAD) { WriteFile(logfile, out, (DWORD)n + 2, &done, 0); FlushFileBuffers(logfile); }
    slot = nlines % LINES; for (i = 0; i < n; i++) lines[slot][i] = text[i];
    lines[slot][n] = 0; nlines = nlines + 1;
    __atomic_store_n(&busy, 0, __ATOMIC_RELEASE);
    if (mainwnd) InvalidateRect(mainwnd, 0, 1);
}
#define SAY(...) do { WCHAR b_[1025]; wsprintfW(b_, __VA_ARGS__); say(b_); } while (0)

static void test_system(void)
{
    SYSINFO si = {0}; MEMSTAT ms = {0}; ms.len = sizeof ms;
    GetSystemInfo(&si); GlobalMemoryStatusEx(&ms);
    SAY(W("SYS   cpus=%u page=%u alloc=%u"), si.ncpu, si.page, si.gran);
    SAY(W("SYS   memory total=%u MiB available=%u MiB"), (UINT)(ms.phys >> 20), (UINT)(ms.aphys >> 20));
}
static void test_storage(void)
{
    WCHAR path[600]; char back[8] = {0}; DWORD n = 0, type = 0, val = 20804, got = 0, size = 4; HANDLE f, key = 0; LONG rc;
    join(path, dir, W("fs-probe-test.tmp"));
    f = CreateFileW(path, 0xC0000000, 0, 0, 2, 0x80, 0);
    if (f != BAD) { WriteFile(f, "fruity", 6, &n, 0); CloseHandle(f); f = CreateFileW(path, 0x80000000, 1, 0, 3, 0x80, 0); }
    if (f != BAD) { n = 0; ReadFile(f, back, 6, &n, 0); CloseHandle(f); }
    SAY(W("FILE  write and reopen: %s"), n == 6 && back[0] == 'f' && back[5] == 'y' ? W("ok") : W("FAILED"));
    DeleteFileW(path);
    rc = RegCreateKeyExW((HANDLE)(I64)(int)0x80000001, W("Software\\FruityStation"), 0, 0, 0, 0xF003F, 0, &key, 0);
    if (!rc) rc = RegSetValueExW(key, W("Probe"), 0, 4, &val, 4);
    if (!rc) rc = RegQueryValueExW(key, W("Probe"), 0, &type, &got, &size);
    if (key) RegCloseKey(key);
    SAY(W("REG   HKCU round trip: %s (code %d)"), !rc && got == val ? W("ok") : W("FAILED"), rc);
}
static void test_fonts(void)
{   /* FLEX is reported to open Arialbd.ttf and Verdana.ttf by name and crash without them. */
    static const WCHAR *const f[] = { L"arial.ttf", L"arialbd.ttf", L"verdana.ttf", L"tahoma.ttf", L"msgothic.ttc" };
    WCHAR path[600]; int i;
    for (i = 0; i < 5; i++) { join(path, W("C:\\windows\\Fonts\\"), f[i]);
        SAY(W("FONT  %s: %s"), f[i], GetFileAttributesW(path) == 0xFFFFFFFF ? W("missing") : W("present")); }
}
static void test_dlls(void)
{   /* A load test only. inspect_fl.py gives FL Studio's real list. */
    static const WCHAR *const d[] = { L"ole32.dll", L"oleaut32.dll", L"comctl32.dll", L"comdlg32.dll", L"gdiplus.dll", L"opengl32.dll",
        L"d3d9.dll", L"d3d11.dll", L"dsound.dll", L"mmdevapi.dll", L"avrt.dll", L"msacm32.dll", L"wininet.dll", L"winhttp.dll",
        L"crypt32.dll", L"wintrust.dll", L"msvcp140.dll", L"vcruntime140.dll", L"vcruntime140_1.dll", L"usp10.dll", L"dwmapi.dll", L"uxtheme.dll" };
    UINT i, bad = 0;
    for (i = 0; i < sizeof d / sizeof *d; i++) if (!LoadLibraryW(d[i])) { DWORD e = GetLastError(); bad++; SAY(W("DLL   %s: FAILED (error %u)"), d[i], e); }
    SAY(W("DLL   %u of %u loaded"), (UINT)(sizeof d / sizeof *d) - bad, (UINT)(sizeof d / sizeof *d));
}
static void test_timer(void)
{
    I64 t, d, sum = 0, worst = 0; int i, late = 0;
    timeBeginPeriod(1);
    for (i = 0; i < 500; i++) { t = us(); Sleep(1); d = us() - t; sum += d; if (d > worst) worst = d; if (d > 3000) late++; }
    timeEndPeriod(1);
    SAY(W("TIME  Sleep(1) x500: average %u us, worst %u us, over 3 ms: %u"), (UINT)(sum / 500), (UINT)worst, (UINT)late);
}
static void test_devices(void)
{
    SAY(W("DEV   wave out=%u in=%u   MIDI in=%u out=%u"), waveOutGetNumDevs(), waveInGetNumDevs(), midiInGetNumDevs(), midiOutGetNumDevs());
}
/* 440 Hz for about two seconds in four queued blocks. A "gap" is a wake with every
 * block already played. Clean here does not prove clean sound: listen too. */
static void test_tone(UINT frames)
{
    static short pcm[4][1024 * 2]; static WAVEHDR h[4];
    WAVEFMT wf = { 1, 2, 48000, 192000, 4, 16, 0 }; HANDLE dev = 0, ev = CreateEventW(0, 0, 0, 0);
    const double c = 1.9966836332280566; double y1 = 0, y2 = -345.3841617574037; /* 2cos(w), -6000 sin(w), w = 2 pi 440/48000 */
    UINT rc, i, k, n, blocks = 96000 / frames, wrote = 0, gaps = 0; I64 t0, limit;
    rc = waveOutOpen(&dev, 0xFFFFFFFF, &wf, (U64)ev, 0, 0x50000);
    if (rc) { SAY(W("TONE  %u frames: open FAILED (code %u)"), frames, rc); if (ev) CloseHandle(ev); return; }
    for (i = 0; i < 4; i++) { WAVEHDR z = {0}; h[i] = z; h[i].data = (char *)pcm[i]; h[i].len = frames * 4;
        rc = waveOutPrepareHeader(dev, &h[i], sizeof h[i]); if (rc) break; h[i].flags |= 1; }
    t0 = us(); limit = t0 + 8000000;
    while (!rc && wrote < blocks && us() < limit) {
        UINT ready = 0;
        for (i = 0; i < 4; i++) ready += h[i].flags & 1;
        if (ready == 4 && wrote >= 4) gaps++;
        for (k = 0; k < 4 && wrote < blocks; k++) {
            i = wrote % 4; if (!(h[i].flags & 1)) break;
            for (n = 0; n < frames; n++) { double y = c * y1 - y2; y2 = y1; y1 = y; pcm[i][2 * n] = pcm[i][2 * n + 1] = (short)y; }
            h[i].flags &= ~1u; rc = waveOutWrite(dev, &h[i], sizeof h[i]); if (rc) break; wrote++;
        }
        WaitForSingleObject(ev, 200);
    }
    for (k = 0; k < 100 && !rc; k++) { UINT ready = 0; for (i = 0; i < 4; i++) ready += h[i].flags & 1; if (ready == 4) break; Sleep(5); }
    {   /* Time is the real test: late blocks stretch the tone even when no gap is seen. */
        UINT took = (UINT)((us() - t0) / 1000), want = blocks * frames / 48;
        const WCHAR *verdict = rc || wrote < blocks ? W("FAILED") : took > want + want / 10 ? W("TOO SLOW") : gaps ? W("GAPS") : W("ok");
        SAY(W("TONE  %u frames x4: %s (%u ms for %u ms of sound, %u of %u blocks, %u gaps, code %u)"), frames, verdict, took, want, wrote, blocks, gaps, rc);
    }
    waveOutReset(dev); for (i = 0; i < 4; i++) waveOutUnprepareHeader(dev, &h[i], sizeof h[i]);
    waveOutClose(dev); if (ev) CloseHandle(ev);
}
static void test_child(void)
{   /* ilbridge.exe and helper tools need this. Expected to fail on the PS5 today. */
    STARTUPINFOW si = {0}; PROCINFO pi = {0}; WCHAR cmd[640]; DWORD code = 0, w; si.cb = sizeof si;
    wsprintfW(cmd, W("\"%s\" --child"), exe);
    if (!CreateProcessW(exe, cmd, 0, 0, 0, 0, 0, 0, &si, &pi)) { DWORD e = GetLastError(); SAY(W("PROC  child process: refused (error %u)"), e); return; }
    w = WaitForSingleObject(pi.proc, 5000); GetExitCodeProcess(pi.proc, &code);
    SAY(W("PROC  child process: %s (exit %u)"), !w && code == 42 ? W("ok") : W("accepted, but it did not run and return"), code);
    if (pi.proc) CloseHandle(pi.proc);
    if (pi.thread) CloseHandle(pi.thread);
}
static DWORD API run_tests(void *unused)
{
    (void)unused; Sleep(300);
    test_system(); test_storage(); test_fonts(); test_dlls(); test_timer(); test_devices();
    say(W("VIEW  a half-transparent orange window should be on top for 4 seconds"));
    PostMessageW(mainwnd, WM_APP_LAYERED, 0, 0); Sleep(4000); PostMessageW(mainwnd, WM_APP_LAYERED_END, 0, 0);
    say(W("TONE  listen for four clean two-second tones"));
    SetThreadPriority(GetCurrentThread(), 15);
    test_tone(1024); test_tone(512); test_tone(256); test_tone(128);
    SetThreadPriority(GetCurrentThread(), 0);
    test_child();
    say(W("INPUT press F5 to F9, Ctrl+S, click and scroll; each is logged. Esc closes."));
    say(W("DONE"));
    return 0;
}
static LRESULT API popproc(HANDLE h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }
static LRESULT API proc(HANDLE h, UINT m, WPARAM w, LPARAM l)
{
    if (m == 0x0F) {
        PAINTSTRUCT ps; RECT rc; HANDLE dc = BeginPaint(h, &ps); int i, n = nlines, from = n > LINES ? n - LINES : 0;
        GetClientRect(h, &rc); FillRect(dc, &rc, GetStockObject(4)); SetBkMode(dc, 1); SetTextColor(dc, 0x00D0D0D0);
        for (i = from; i < n; i++) TextOutW(dc, 24, 20 + (i - from) * 22, lines[i % LINES], len16(lines[i % LINES]));
        EndPaint(h, &ps); return 0;
    }
    if (m == WM_APP_LAYERED) {
        popup = CreateWindowExW(0x80088, W("FSPopup"), W("FruityStation layered window"), 0x90000000, 900, 300, 500, 300, h, 0, GetModuleHandleW(0), 0);
        if (!popup || !SetLayeredWindowAttributes(popup, 0, 128, 2)) { DWORD e = GetLastError(); SAY(W("VIEW  layered window FAILED (error %u)"), e); }
        return 0;
    }
    if (m == WM_APP_LAYERED_END) { if (popup) DestroyWindow(popup); popup = 0; return 0; }
    if (m == 0x100) { if (w == 0x1B) DestroyWindow(h); else SAY(W("INPUT key %u"), (UINT)w); return 0; }
    if (m == 0x104) SAY(W("INPUT system key %u"), (UINT)w);       /* F10 and Alt; fall through to Windows */
    if (m == 0x201 || m == 0x204) { SAY(W("INPUT %s click at %d,%d"), m == 0x201 ? W("left") : W("right"), (int)(short)l, (int)(short)(l >> 16)); return 0; }
    if (m == 0x20A) { SAY(W("INPUT wheel %d"), (int)(short)(w >> 16)); return 0; }
    if (m == 0x02) { mainwnd = 0; PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, w, l);
}
void entry(void)
{
    WNDCLASSW wc = {0}; MSG msg; WCHAR path[600]; int i, cut = 0;
    if (has(GetCommandLineW(), W("--child"))) ExitProcess(42);
    QueryPerformanceFrequency(&qpf);
    GetModuleFileNameW(0, exe, 598);
    for (i = 0; exe[i]; i++) { dir[i] = exe[i]; if (exe[i] == '\\') cut = i + 1; }
    dir[cut] = 0; join(path, dir, W("fruitystation-probe.log"));
    logfile = CreateFileW(path, 0x40000000, 1, 0, 2, 0x80, 0);
    say(W("FruityStation probe 0.1.1"));
    wc.proc = proc; wc.inst = GetModuleHandleW(0); wc.cur = LoadCursorW(0, (const WCHAR *)32512); wc.bg = GetStockObject(4); wc.name = W("FSMain");
    RegisterClassW(&wc); wc.proc = popproc; wc.name = W("FSPopup"); wc.bg = (HANDLE)0;
#ifndef HOSTTEST
    { __declspec(dllimport) HANDLE API CreateSolidBrush(DWORD); wc.bg = CreateSolidBrush(0x00208CFF); }
#endif
    RegisterClassW(&wc);
    mainwnd = CreateWindowExW(0, W("FSMain"), W("FruityStation probe"), 0x10CF0000, 0, 0, 1600, 1000, 0, 0, wc.inst, 0);
    if (!mainwnd) { DWORD e = GetLastError(); SAY(W("VIEW  main window FAILED (error %u)"), e); ExitProcess(1); }
    say(W("VIEW  main window created"));
    { HANDLE t = CreateThread(0, 0, run_tests, 0, 0, 0); if (t) CloseHandle(t); else say(W("SYS   thread FAILED")); }
    while (GetMessageW(&msg, 0, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    ExitProcess(0);
}
