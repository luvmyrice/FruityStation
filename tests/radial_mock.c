#define HOSTTEST
#include "../radial/radial.c"
extern int printf(const char *, ...); extern void exit(int); extern int strcmp(const char *, const char *);
static PAD pad; static int have = 1, front = 1, alive = 1, t, mixer, shown, mode; static POINT cur = { 800, 450 }; static HOOK hk; static PROC proc; static unsigned art[WHEEL * WHEEL];
void ExitProcess(UINT c) { printf("EXIT %u at %d\n", c, t); exit((int)c); }
BOOL QueryPerformanceCounter(I64 *v) { *v = t * 10; return 1; } BOOL QueryPerformanceFrequency(I64 *v) { *v = 1000; return 1; }
DWORD GetModuleFileNameW(HANDLE h, WCHAR *o, DWORD n) { const WCHAR *s = W("Z:\\a b\\r.exe"); DWORD i = 0; (void)h; (void)n; while ((o[i] = s[i])) i++; return i; }
HANDLE GetModuleHandleW(const WCHAR *n) { (void)n; return (HANDLE)9; } HANDLE LoadLibraryW(const WCHAR *n) { (void)n; return (HANDLE)9; }
static DWORD get(DWORD i, PAD *p) { if (i || !have) return 1167; *p = pad; return 0; }
void *GetProcAddress(HANDLE h, const char *n) { (void)h; (void)n; return mode == 2 ? 0 : (void *)get; }
HANDLE CreateFileW(const WCHAR *n, DWORD a, DWORD b, void *c, DWORD d, DWORD e, HANDLE f) { (void)n; (void)b; (void)c; (void)d; (void)e; (void)f; return a == 0x80000000u && mode != 1 && mode != 3 ? (HANDLE)-1 : (HANDLE)5; }
BOOL ReadFile(HANDLE h, void *o, DWORD n, DWORD *g, void *x) { const char *s = mode == 1 ?
    "L1: Up = Mixer, Up right = Piano roll, Right = Playlist, Down right = Settings, Down = Close all, Down left = Browser, Left = Plugin picker, Up left = Channel rack\r\nR1: Up = Save, Up right = Save version, Right = Export WAV, Down right = Metronome, Down = Record, Down left = Pattern / song, Left = Undo, Up left = Open\n"
    : "L1: Up = Mixer, Up = Mixer"; DWORD i = 0; (void)h; (void)n; (void)x; while (s[i]) { ((char *)o)[i] = s[i]; i++; } *g = i; return 1; }
BOOL WriteFile(HANDLE h, const void *b, DWORD n, DWORD *w, void *o) { (void)h; (void)w; (void)o; printf("%.*s", (int)n, (const char *)b); return 1; }
BOOL CloseHandle(HANDLE h) { (void)h; return 1; } HANDLE OpenProcess(DWORD a, BOOL b, DWORD p) { (void)a; (void)b; return (HANDLE)(U64)p; }
BOOL QueryFullProcessImageNameW(HANDLE h, DWORD f, WCHAR *o, DWORD *n) { const WCHAR *s = h == (HANDLE)50 ? W("C:\\Program Files\\Image-Line\\FL64.exe") : W("C:\\windows\\flash.exe"); DWORD i = 0; (void)f; while ((o[i] = s[i])) i++; *n = i; return 1; }
WORD RegisterClassW(const WNDCLASSW *c) { proc = c->proc; return 1; } LRESULT DefWindowProcW(HANDLE a, UINT b, WPARAM c, LPARAM d) { (void)a; (void)b; (void)c; (void)d; return 0; }
HANDLE CreateWindowExW(DWORD a, const WCHAR *b, const WCHAR *c, DWORD d, int x, int y, int w, int h, HANDLE i, HANDLE j, HANDLE k, void *l) { (void)a; (void)b; (void)c; (void)d; (void)x; (void)y; (void)w; (void)h; (void)i; (void)j; (void)k; (void)l; return (HANDLE)7; }
BOOL ShowWindow(HANDLE w, int c) { (void)w; shown = c == 4; printf("t%d %s\n", t, shown ? "SHOW" : "HIDE"); return 1; }
BOOL SetWindowPos(HANDLE a, HANDLE b, int x, int y, int w, int h, UINT f) { (void)a; (void)b; (void)w; (void)h; (void)f; printf("AT %d,%d\n", x, y); return 1; }
BOOL UpdateLayeredWindow(HANDLE a, HANDLE b, const POINT *c, const POINT *d, HANDLE e, const POINT *f, DWORD g, const DWORD *h, DWORD i) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i; return art[WHEEL * 350 + 350] >> 24 == 255; }
U64 SetTimer(HANDLE a, U64 b, UINT c, void *d) { (void)a; (void)b; (void)c; (void)d; return 1; }
HANDLE GetForegroundWindow(void) { return front ? (HANDLE)100 : (HANDLE)200; } DWORD GetWindowThreadProcessId(HANDLE w, DWORD *p) { *p = w == (HANDLE)200 ? 60 : 50; return 1; }
BOOL GetWindowRect(HANDLE w, RECT *r) { (void)w; r->l = 0; r->t = 0; r->r = 1728; r->b = 1000; return 1; }
BOOL EnumWindows(EACH f, LPARAM l) { if (alive) f((HANDLE)100, l); f((HANDLE)200, l); return 1; } BOOL EnumChildWindows(HANDLE w, EACH f, LPARAM l) { (void)w; if (mixer) f((HANDLE)101, l); return 1; }
BOOL IsWindowVisible(HANDLE w) { (void)w; return 1; } int GetClassNameA(HANDLE w, char *o, int n) { const char *s = w == (HANDLE)101 ? "TMixer" : "TMain"; int i = 0; (void)n; while ((o[i] = s[i])) i++; return i; }
static int down[256]; SHORT GetAsyncKeyState(int k) { return down[k] ? -32768 : 0; }
BOOL GetCursorPos(POINT *p) { *p = cur; return 1; } int GetSystemMetrics(int i) { return i ? 1117 : 1728; } UINT MapVirtualKeyW(UINT a, UINT b) { (void)b; return a; }
UINT SendInput(UINT n, INPUT *i, int s) { if (n != 1 || s != 40) printf("BAD INPUT\n");
    if (i->type) down[i->u.ki.vk & 255] = !(i->u.ki.flags & 2);
    if (i->type) { printf("t%d KEY %x %s\n", t, i->u.ki.vk, i->u.ki.flags & 2 ? "up" : "down"); if (i->u.ki.vk == 0x78 && !(i->u.ki.flags & 2)) mixer ^= 1; }
    else if (i->u.mi.flags == 0x8001) { cur.x = (LONG)((I64)i->u.mi.dx * 1728 / 65536); cur.y = (LONG)((I64)i->u.mi.dy * 1117 / 65536); } else printf("t%d MOUSE %x %d\n", t, i->u.mi.flags, (int)i->u.mi.data);
    return 1; }
HANDLE SetWindowsHookExW(int a, HOOK h, HANDLE b, DWORD c) { (void)a; (void)b; (void)c; hk = h; return (HANDLE)3; } LRESULT CallNextHookEx(HANDLE a, int b, WPARAM c, LPARAM d) { (void)a; (void)b; (void)c; (void)d; return 0; }
HANDLE CreateCompatibleDC(HANDLE h) { (void)h; return (HANDLE)4; } HANDLE SelectObject(HANDLE a, HANDLE b) { (void)a; (void)b; return 0; }
HANDLE CreateDIBSection(HANDLE a, const BITMAPINFO *b, UINT c, void **d, HANDLE e, DWORD f) { (void)a; (void)c; (void)e; (void)f; if (sizeof(*b) != 44) printf("BAD BITMAPINFO\n"); *d = art; return (HANDLE)6; }
UINT joyGetNumDevs(void) { return 16; } UINT joyGetPosEx(UINT i, JOY *j) { if (mode != 2 || i != 1 || j->size != 52) return 165; j->x = j->y = j->z = j->r = 32767; j->pov = 65535; j->b = t >= 50 && t < 60 ? 32 : 0; if (j->b) j->z = 0; return 0; }
static void kb(DWORD vk, int up) { KEYHOOK k = { vk, 0, 0, 0, 0 }; printf("t%d kept=%d\n", t, (int)hk(0, up ? 0x101 : 0x100, (LPARAM)&k)); }
LRESULT DispatchMessageW(const MSG *m) { return proc(m->hwnd, m->msg, m->w, m->l); }
BOOL GetMessageW(MSG *m, HANDLE a, UINT b, UINT c)
{
    (void)a; (void)b; (void)c; t++; m->hwnd = (HANDLE)7; m->msg = 0x113;
    if (mode != 0) { if (mode != 2) { if (t == 50) pad.b = L1; if (t == 55) pad.ly = 32767; if (t == 60) pad.b = 0; } if (t == 200) alive = 0; if (t > 2000) ExitProcess(9); return 1; }
    switch (t) {
    case 10: pad.b = L1; break; case 15: pad.rx = 32767; break; case 20: pad.b = 0; break; case 21: pad.rx = 0; break;       /* L1, right: Mixer */
    case 100: pad.b = R1; break; case 105: pad.b = 0; break;                                                                  /* no aim: nothing sent */
    case 110: pad.b = R1; pad.lx = -32767; break; case 115: pad.b = R1 | B; break; case 120: pad.b = 0; pad.lx = 0; break;      /* cancelled with Circle */
    case 130: pad.b = A; break; case 135: pad.b = A | L1; break; case 140: pad.b = 0; break;                                  /* a click ends when the wheel opens */
    case 150: pad.lx = 32767; break; case 170: pad.lx = 0; printf("moved %d,%d\n", cur.x, cur.y); break; case 172: pad.ry = 32767; break; case 200: pad.ry = 0; break;
    case 210: pad.lt = 255; break; case 215: front = 0; break; case 216: printf("left FL\n"); break; case 220: pad.b = A | L1; break; case 225: front = 1; break; case 230: pad.b = 0; pad.lt = 0; break;
    case 240: cur.x = 800; cur.y = 450; kb(0xDC, 0); break; case 242: kb(0xDC, 0); break; case 245: cur.y = 300; break; case 250: kb(0xDC, 1); break;   /* \ and mouse up: Save */
    case 260: front = 0; kb(0xC0, 0); kb(0xC0, 1); front = 1; break; case 270: kb(0xC0, 0); break; case 275: kb(0x1B, 0); break; case 280: kb(0xC0, 1); break;
    case 290: pad.b = START; break; case 295: pad.b = 0; break; case 300: pad.b = L1; break; case 305: have = 0; break; case 320: have = 1; pad.b = 0; break; case 590: down[0x12] = 1; break; case 600: case 640: pad.b = 0; pad.rt = 255; if (t == 600) pad.ly = 32767; else pad.rx = 32767; break;                    /* R2: Draw, then Select */
    case 610: case 650: pad.rt = 0; pad.ly = pad.rx = 0; break; case 700: pad.rt = 255; break; case 705: pad.rt = 0; break;    /* a tap goes back to Draw */
    case 750: pad.rt = 255; break; case 790: pad.rt = 0; break; case 800: kb(0xDD, 0); break; case 805: cur.y += 100; break; case 810: kb(0xDD, 1); break; /* a long hold cancels; ] down: Delete */
    case 1000: alive = 0; break; case 2000: ExitProcess(9); }
    return 1;
}
int main(int c, char **v) { mode = c > 1 ? v[1][0] - '0' : 0; entry(); return 0; }
