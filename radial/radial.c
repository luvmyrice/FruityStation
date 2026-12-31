/* FruityStation radial menu test for the Mac: runs in Wine beside FL Studio,
 * draws the wheel over it and sends the real shortcuts. It acts only while an
 * FL Studio window is in front. No CRT and no SDK headers: see build.sh. */
#include "core.h"
typedef unsigned short WCHAR, WORD; typedef unsigned char BYTE; typedef unsigned int DWORD, UINT; typedef int BOOL, LONG; typedef short SHORT;
typedef unsigned long long U64; typedef long long I64; typedef void *HANDLE; typedef U64 WPARAM; typedef I64 LPARAM, LRESULT;
#define W(s) ((const WCHAR *)L##s)
#ifdef HOSTTEST
#define API
#define IMP extern
#else
#define API __stdcall
#define IMP __declspec(dllimport)
int _fltused = 1;
void *memset(void *d, int c, U64 n) { volatile BYTE *p = d; while (n--) *p++ = (BYTE)c; return d; }
#endif
typedef struct { LONG x, y; } POINT; typedef struct { LONG l, t, r, b; } RECT;
typedef struct { HANDLE hwnd; UINT msg; WPARAM w; LPARAM l; DWORD time; POINT pt; } MSG;
typedef LRESULT (API *PROC)(HANDLE, UINT, WPARAM, LPARAM); typedef LRESULT (API *HOOK)(int, WPARAM, LPARAM); typedef BOOL (API *EACH)(HANDLE, LPARAM);
typedef struct { UINT style; PROC proc; int cls, wnd; HANDLE inst, icon, cur, bg; const WCHAR *menu, *name; } WNDCLASSW;
typedef struct { DWORD size; LONG w, h; WORD planes, bits; DWORD comp, bytes; LONG xp, yp; DWORD used, imp, colour; } BITMAPINFO;
typedef struct { DWORD vk, scan, flags, time; U64 extra; } KEYHOOK;
typedef struct { DWORD type, pad; union { struct { LONG dx, dy; DWORD data, flags, time; U64 extra; } mi; struct { WORD vk, scan; DWORD flags, time; U64 extra; } ki; } u; } INPUT;
typedef struct { DWORD packet; WORD b; BYTE lt, rt; SHORT lx, ly, rx, ry; } PAD;
typedef struct { DWORD size, flags, x, y, z, r, u, v, b, n, pov, r1, r2; } JOY;
typedef DWORD (API *XGET)(DWORD, PAD *);

IMP void API ExitProcess(UINT); IMP BOOL API QueryPerformanceCounter(I64 *); IMP BOOL API QueryPerformanceFrequency(I64 *);
IMP DWORD API GetModuleFileNameW(HANDLE, WCHAR *, DWORD); IMP HANDLE API GetModuleHandleW(const WCHAR *);
IMP HANDLE API LoadLibraryW(const WCHAR *); IMP void *API GetProcAddress(HANDLE, const char *);
IMP HANDLE API CreateFileW(const WCHAR *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE); IMP BOOL API ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
IMP BOOL API WriteFile(HANDLE, const void *, DWORD, DWORD *, void *); IMP BOOL API CloseHandle(HANDLE);
IMP HANDLE API OpenProcess(DWORD, BOOL, DWORD); IMP BOOL API QueryFullProcessImageNameW(HANDLE, DWORD, WCHAR *, DWORD *);
IMP WORD API RegisterClassW(const WNDCLASSW *); IMP LRESULT API DefWindowProcW(HANDLE, UINT, WPARAM, LPARAM);
IMP HANDLE API CreateWindowExW(DWORD, const WCHAR *, const WCHAR *, DWORD, int, int, int, int, HANDLE, HANDLE, HANDLE, void *);
IMP BOOL API ShowWindow(HANDLE, int); IMP BOOL API SetWindowPos(HANDLE, HANDLE, int, int, int, int, UINT);
IMP BOOL API UpdateLayeredWindow(HANDLE, HANDLE, const POINT *, const POINT *, HANDLE, const POINT *, DWORD, const DWORD *, DWORD);
IMP U64 API SetTimer(HANDLE, U64, UINT, void *); IMP BOOL API GetMessageW(MSG *, HANDLE, UINT, UINT); IMP LRESULT API DispatchMessageW(const MSG *);
IMP HANDLE API GetForegroundWindow(void); IMP DWORD API GetWindowThreadProcessId(HANDLE, DWORD *); IMP BOOL API GetWindowRect(HANDLE, RECT *);
IMP BOOL API EnumWindows(EACH, LPARAM); IMP BOOL API EnumChildWindows(HANDLE, EACH, LPARAM); IMP BOOL API IsWindowVisible(HANDLE);
IMP int API GetClassNameA(HANDLE, char *, int); IMP BOOL API GetCursorPos(POINT *); IMP int API GetSystemMetrics(int);
IMP UINT API SendInput(UINT, INPUT *, int); IMP UINT API MapVirtualKeyW(UINT, UINT); IMP SHORT API GetAsyncKeyState(int);
IMP HANDLE API SetWindowsHookExW(int, HOOK, HANDLE, DWORD); IMP LRESULT API CallNextHookEx(HANDLE, int, WPARAM, LPARAM);
IMP HANDLE API CreateCompatibleDC(HANDLE); IMP HANDLE API SelectObject(HANDLE, HANDLE);
IMP HANDLE API CreateDIBSection(HANDLE, const BITMAPINFO *, UINT, void **, HANDLE, DWORD);
IMP UINT API joyGetNumDevs(void); IMP UINT API joyGetPosEx(UINT, JOY *);

/* ---- log ---- */
static HANDLE logfile;
static void put(const char *s) { DWORD n = 0; while (s[n]) n++; WriteFile(logfile, s, n, &n, 0); }
static void beside(WCHAR *path, const WCHAR *name)
{
    int n = (int)GetModuleFileNameW(0, path, 460), i = 0;
    while (n && path[n - 1] != '\\') n--;
    while ((path[n + i] = name[i])) i++;
}

/* ---- the layout, as the prototype's "Copy my layout" writes it ---- */
enum { WHEELS = 3 };
static BYTE layout[WHEELS][8]; static const char *const wheel_name[WHEELS] = { "Windows", "Actions", "Tools" };
static const char *const where[8] = { "Up", "Up right", "Right", "Down right", "Down", "Down left", "Left", "Up left" };
static int same(const char *a, int n, const char *b) { int i = 0; for (; i < n && b[i]; i++) if ((a[i] | 32) != (b[i] | 32)) return 0; return i == n && !b[i]; }
static int read_layout(const char *s, int n)      /* whole wheels only; a wheel that is not named keeps its slots */
{
    BYTE got[WHEELS][8]; int seen = 0, w = -1, i = 0;
    while (i < n) {
        int a, e, q; while (i < n && (s[i] == ' ' || s[i] == ',' || s[i] == '\r' || s[i] == '\n')) i++;
        if (i + 2 < n && ((s[i] | 32) == 'l' || (s[i] | 32) == 'r') && (s[i + 1] == '1' || s[i + 1] == '2') && s[i + 2] == ':') {
            w = s[i + 1] == '2' ? 2 : (s[i] | 32) == 'r'; if (w == 2 && (s[i] | 32) == 'l') return 0;
            i += 3; continue;
        }
        a = i; while (i < n && s[i] != ',' && s[i] != '\r' && s[i] != '\n') i++;
        e = i; while (e > a && s[e - 1] == ' ') e--;
        if (e == a) continue;
        for (q = a; q < e && s[q] != '='; q++) { }
        if (w < 0 || q == e) return 0;
        int p = -1, k = -1, l = q, r = q + 1; while (l > a && s[l - 1] == ' ') l--; while (r < e && s[r] == ' ') r++;
        for (int j = 0; j < 8; j++) if (same(s + a, l - a, where[j])) p = j;
        for (int j = 0; j < ACTIONS; j++) if (same(s + r, e - r, action[j].name)) k = j;
        if (p < 0 || k < 0 || seen >> (w * 8 + p) & 1) return 0;
        got[w][p] = (BYTE)k; seen |= 1 << (w * 8 + p);
    }
    if (!seen) return 0;
    for (w = 0; w < WHEELS; w++) if ((seen >> (w * 8) & 0xFF) != 0xFF && seen >> (w * 8) & 0xFF) return 0;
    for (i = 0; i < WHEELS * 8; i++) if (seen >> i & 1) layout[i / 8][i % 8] = got[i / 8][i % 8];
    return 1;
}

/* ---- sending keys and mouse ---- */
static int extended(int vk) { return vk >= 0x21 && vk <= 0x28; }
static void key(int vk, int down)
{
    INPUT in = { 0 }; in.type = 1; in.u.ki.vk = (WORD)vk; in.u.ki.scan = (WORD)MapVirtualKeyW((UINT)vk, 0);
    in.u.ki.flags = (extended(vk) ? 1u : 0) | (down ? 0 : 2u); SendInput(1, &in, sizeof(in));
}
static void mouse(DWORD flags, int x, int y, int data)
{
    INPUT in = { 0 }; in.u.mi.dx = x; in.u.mi.dy = y; in.u.mi.data = (DWORD)data; in.u.mi.flags = flags; SendInput(1, &in, sizeof(in));
}
/* A shortcut goes down at once and comes up a few ticks later, so that FL Studio sees it held. */
static int chord_mods, chord_vk, chord_ticks;
static void chord_up(void)
{
    if (!chord_vk) return;
    key(chord_vk, 0); if (chord_mods & 4) key(0x12, 0); if (chord_mods & 2) key(0x10, 0); if (chord_mods & 1) key(0x11, 0);
    chord_vk = 0;
}
/* A Shift, Ctrl or Alt left down by anything else would turn a shortcut into another one. */
static void chord(int mods, int vk)
{
    static const BYTE mod[3] = { 0x11, 0x10, 0x12 }; static const char *const name[3] = { "Ctrl", "Shift", "Alt" };
    chord_up();
    for (int i = 0; i < 3; i++) if (GetAsyncKeyState(mod[i]) < 0) { key(mod[i], 0); put("      "); put(name[i]); put(" was still down\r\n"); }
    if (mods & 1) key(0x11, 1); if (mods & 2) key(0x10, 1); if (mods & 4) key(0x12, 1);
    key(vk, 1); chord_mods = mods; chord_vk = vk; chord_ticks = 5;
}

/* ---- FL Studio's windows ---- */
static DWORD fl_pid; static int fl_windows;
static int is_fl(HANDLE w)
{
    static DWORD last_pid; static int last; WCHAR name[400]; DWORD pid = 0, n = 399; HANDLE p; int i, ok = 0;
    if (!w) return 0;
    GetWindowThreadProcessId(w, &pid);
    if (!pid) return 0;
    if (pid == last_pid) return last;
    if ((p = OpenProcess(0x1000, 0, pid))) {
        if (QueryFullProcessImageNameW(p, 0, name, &n)) {
            for (i = (int)n; i && name[i - 1] != '\\' && name[i - 1] != '/'; i--) { }
            ok = (name[i] | 32) == 'f' && (name[i + 1] | 32) == 'l' && ((name[i + 2] == '6' && name[i + 3] == '4' && name[i + 4] == '.') || name[i + 2] == '.');
        }
        CloseHandle(p);
    }
    last_pid = pid; last = ok; if (ok) fl_pid = pid;
    return ok;
}
static BOOL API count_fl(HANDLE w, LPARAM l) { (void)l; if (is_fl(w)) fl_windows++; return 1; }
/* What a shortcut changed: FL Studio's visible windows before and after. Only
 * window types are logged, never titles, which can hold project names. */
enum { SEEN = 600 };
static HANDLE before[SEEN], after[SEEN]; static int nbefore, nafter, check_ticks;
static BOOL API collect(HANDLE w, LPARAM l) { if (IsWindowVisible(w)) { if (l) { if (nafter < SEEN) after[nafter++] = w; } else if (nbefore < SEEN) before[nbefore++] = w; } return 1; }
static BOOL API collect_top(HANDLE w, LPARAM l) { DWORD pid = 0; GetWindowThreadProcessId(w, &pid); if (pid == fl_pid && IsWindowVisible(w)) { collect(w, l); EnumChildWindows(w, collect, l); } return 1; }
static int difference(const char *word, HANDLE *a, int na, HANDLE *b, int nb)
{
    int shown = 0; char c[80];
    for (int i = 0; i < na && shown < 6; i++) {
        int j = 0; while (j < nb && b[j] != a[i]) j++;
        if (j < nb) continue;
        c[0] = 0; GetClassNameA(a[i], c, 80); put(shown++ ? ", " : word); put(c[0] ? c : "(closed)");
    }
    return shown;
}
/* The two tools used last: a quick tap of R2 goes back to the one before. */
static int tool_now = -1, tool_last = -1;
static int is_tool(int k) { return k >= FIRST_TOOL; }
static void run(int k)
{
    if (is_tool(k) && k != tool_now) { tool_last = tool_now; tool_now = k; }
    put("SEND  "); put(action[k].name); put(" = "); put(action[k].keys); put("\r\n");
    nbefore = 0; EnumWindows(collect_top, 0); check_ticks = 60; chord(action[k].mods, action[k].vk);
}

/* ---- the wheel's window ---- */
static HANDLE wheel_window, wheel_dc; static unsigned *pixels;
static int open = -1, pick = -1, from_pad, sticks_wait, open_ticks; static POINT start;
static void show(void)
{
    const POINT size = { WHEEL, WHEEL }, zero = { 0, 0 }; const DWORD blend = 0x01FF0000u;
    radial_draw(pixels, layout[open], pick, wheel_name[open]);
    if (!UpdateLayeredWindow(wheel_window, 0, 0, &size, wheel_dc, &zero, 0, &blend, 2)) { static int once; if (!once++) put("WHEEL drawing failed\r\n"); }
}
static int limit(int v, int lo, int hi) { return v > hi ? (hi < lo ? lo : hi) : v < lo ? lo : v; }
static void open_wheel(int w, int pad, HANDLE fl)
{
    RECT r = { 0, 0, 0, 0 }; int x, y;
    chord_up(); open = w; pick = -1; from_pad = pad; open_ticks = 0; GetCursorPos(&start); GetWindowRect(fl, &r);
    x = limit((r.l + r.r - WHEEL) / 2, 0, GetSystemMetrics(0) - WHEEL); y = limit((r.t + r.b - WHEEL) / 2, 0, GetSystemMetrics(1) - WHEEL);
    SetWindowPos(wheel_window, (HANDLE)(I64)-1, x, y, WHEEL, WHEEL, 0x10); show(); ShowWindow(wheel_window, 4);
}
static void close_wheel(int send)
{
    int k = open >= 0 && pick >= 0 && send ? layout[open][pick] : -1;
    if (open < 0) return;
    if (open == 2 && pick < 0 && send && open_ticks < 22) k = tool_last;
    open = pick = -1; sticks_wait = from_pad; ShowWindow(wheel_window, 0); if (k >= 0) run(k);
}
static void point(float x, float y, float min) { int n = radial_aim(pick, x, y, min); if (n != pick) { pick = n; show(); } }

/* ---- keyboard: ` holds the windows wheel, \ the actions wheel, ] the tools wheel. All are kept from FL Studio. ---- */
static int keys_held, escape; static HANDLE hook;
static LRESULT API on_key(int code, WPARAM w, LPARAM l)
{
    const KEYHOOK *k = (const KEYHOOK *)l;
    if (code == 0 && !(k->flags & 0x10)) {
        int bit = k->vk == 0xC0 ? 1 : k->vk == 0xDC ? 2 : k->vk == 0xDD ? 4 : 0, up = w == 0x101 || w == 0x105;
        if (bit && up && keys_held & bit) { keys_held &= ~bit; return 1; }
        if (bit && !up && is_fl(GetForegroundWindow())) { keys_held |= bit; return 1; }
        if (k->vk == 0x1B && !up && open >= 0) { escape = 1; return 1; }
    }
    return CallNextHookEx(hook, code, w, l);
}

/* ---- controller ---- */
enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, START = 0x10, BACK = 0x20, L3 = 0x40, R3 = 0x80, L1 = 0x100, R1 = 0x200, L2 = 0x400, R2 = 0x800, A = 0x1000, B = 0x2000, X = 0x4000, Y = 0x8000 };
static const int wheel_button[WHEELS] = { L1, R1, R2 };
enum { ANY_WHEEL = L1 | R1 | R2 };
static XGET xget; static int pad_kind, pad_index, pad_wait;
static float axis(int v) { float f = (float)v / 32767.f; return f < -1 ? -1 : f; }
/* Fills buttons and four stick axes (down is positive). XInput first; then the plain
 * joystick interface, read with the DualSense's own button order. */
static int read_pad(int *b, float s[4])
{
    static const WORD ds[12] = { X, A, B, Y, L1, R1, L2, R2, BACK, START, L3, R3 };
    int found = 0;
    *b = 0; s[0] = s[1] = s[2] = s[3] = 0;
    if (!pad_kind && pad_wait-- > 0) return 0;
    for (int i = 0; i < 4 && xget && pad_kind != 2 && !found; i++) {
        PAD p = { 0 };
        if (pad_kind && i != pad_index) continue;
        if (xget((DWORD)i, &p)) continue;
        *b = p.b & ~(L2 | R2); if (p.lt > 90) *b |= L2; if (p.rt > 90) *b |= R2;
        s[0] = axis(p.lx); s[1] = -axis(p.ly); s[2] = axis(p.rx); s[3] = -axis(p.ry); found = 1;
        if (!pad_kind) { pad_index = i; put("PAD   controller found (XInput)\r\n"); }
    }
    for (UINT i = 0, n = pad_kind == 1 || found ? 0 : joyGetNumDevs(); i < n && i < 16 && !found; i++) {
        JOY j = { 0 }; j.size = sizeof(j); j.flags = 0xFF;
        if (pad_kind && (int)i != pad_index) continue;
        if (joyGetPosEx(i, &j)) continue;
        for (int k = 0; k < 12; k++) if (j.b >> k & 1) *b |= ds[k];
        if (j.pov < 36000) { int d = (int)(j.pov + 2250) / 4500 % 8; *b |= (d == 7 || d < 2 ? UP : 0) | (d > 0 && d < 4 ? RIGHT : 0) | (d > 2 && d < 6 ? DOWN : 0) | (d > 4 ? LEFT : 0); }
        s[0] = axis((int)j.x - 32767); s[1] = axis((int)j.y - 32767); s[2] = axis((int)j.z - 32767); s[3] = axis((int)j.r - 32767); found = 2;
        if (!pad_kind) { pad_index = (int)i; put("PAD   controller found (joystick, DualSense button order)\r\n"); }
    }
    if (!found) { if (pad_kind) put("PAD   controller disconnected\r\n"); pad_kind = 0; pad_wait = 200; return 0; }
    pad_kind = found; return 1;
}
static const struct { int b, kind, down, up; } held_map[] = {   /* 0: mouse button, 1: key */
    { A, 0, 2, 4 }, { B, 0, 8, 16 }, { L2, 1, 0x11, 0 }, { L3, 1, 0x10, 0 }, { R3, 1, 0x12, 0 },
    { X, 1, 0x20, 0 }, { Y, 1, 0x77, 0 }, { UP, 1, 0x26, 0 }, { DOWN, 1, 0x28, 0 }, { LEFT, 1, 0x25, 0 }, { RIGHT, 1, 0x27, 0 } };
static int sent, blocked, last_b;
static void hold(int want)                          /* makes what FL Studio sees held match want */
{
    for (int i = 0; i < 11; i++) {
        int b = held_map[i].b, on = !!(want & b);
        if (on == !!(sent & b)) continue;
        if (held_map[i].kind) key(held_map[i].down, on); else mouse((DWORD)(on ? held_map[i].down : held_map[i].up), 0, 0, 0);
        sent ^= b;
    }
}
static float curve(float v) { float a = v < 0 ? -v : v; a = a < .14f ? 0 : (a - .14f) / .86f; return v < 0 ? -a * a : a * a; }
static void move(const float s[4], float dt)
{
    static float x, y, wheel; float px = curve(s[0]), py = curve(s[1]), pw = curve(s[3]); int sw = GetSystemMetrics(0), sh = GetSystemMetrics(1); POINT p;
    if (px != 0 || py != 0) {
        float v = (float)sh * 1.02f * dt; GetCursorPos(&p); x += px * v; y += py * v;
        int ix = (int)x, iy = (int)y; x -= (float)ix; y -= (float)iy;
        if ((ix || iy) && sw > 1 && sh > 1) mouse(0x8001, (int)(((I64)limit(p.x + ix, 0, sw - 1) * 65536 + 32768) / sw), (int)(((I64)limit(p.y + iy, 0, sh - 1) * 65536 + 32768) / sh), 0);
    } else x = y = 0;
    wheel -= pw * 1200 * dt;
    if (wheel >= 120 || wheel <= -120) { int n = (int)(wheel / 120) * 120; mouse(0x800, 0, 0, n); wheel -= (float)n; }
}
static void tick(float dt)
{
    static int ticks, seen, gone, front_was; HANDLE front = GetForegroundWindow(); int fl = is_fl(front), b, pad, pressed; float s[4];
    if (chord_vk && --chord_ticks <= 0) chord_up();
    if (check_ticks && !--check_ticks) {
        nafter = 0; EnumWindows(collect_top, 1); put("      ");
        if (!(difference("opened: ", after, nafter, before, nbefore) + difference("  closed: ", before, nbefore, after, nafter))) put("no window opened or closed"); put("\r\n");
    }
    if (ticks++ % 100 == 0) {                       /* leaves when FL Studio has closed */
        fl_windows = 0; EnumWindows(count_fl, 0);
        if (fl_windows) { if (!seen++) put("FL    FL Studio found\r\n"); gone = 0; }
        else if (++gone >= (seen ? 5 : 300)) { put(seen ? "DONE  FL Studio closed\r\n" : "DONE  FL Studio never appeared\r\n"); hold(0); chord_up(); ExitProcess(0); }
    }
    open_ticks++;
    pad = read_pad(&b, s); pressed = b & ~last_b; last_b = b; blocked &= b;
    if (!fl) { hold(0); chord_up(); close_wheel(0); blocked = b; front_was = 0; return; }
    if (!front_was) { front_was = 1; blocked |= b; pressed = 0; }
    if (open < 0) {
        int two = keys_held == 1 ? 0 : keys_held == 2 ? 1 : keys_held == 4 ? 2 : -1, w = b & L1 ? 0 : b & R1 ? 1 : 2; static int key_used;
        if (!keys_held) key_used = 0;
        if (pressed & ANY_WHEEL && !(b & ANY_WHEEL & ~wheel_button[w])) { hold(0); blocked |= b; open_wheel(w, 1, front); }
        else if (two >= 0 && !key_used) { key_used = 1; hold(0); blocked |= b; open_wheel(two, 0, front); }
        escape = 0;
    } else if (escape || (from_pad && pressed & B)) { escape = 0; blocked |= b; close_wheel(0); }
    else if (from_pad) {
        blocked |= b;
        if (!pad) close_wheel(0);
        else if (!(b & wheel_button[open])) close_wheel(1);
        else { int r = s[2] * s[2] + s[3] * s[3] > s[0] * s[0] + s[1] * s[1] ? 2 : 0; point(s[r], s[r + 1], .45f); }
    } else if (!(keys_held & 1 << open)) close_wheel(1);
    else { POINT p = start; GetCursorPos(&p); point((float)(p.x - start.x), (float)(p.y - start.y), 45); }
    if (open < 0 && pad) {
        /* The stick that aimed must come back to the middle before it moves the pointer again. */
        if (sticks_wait && s[0] * s[0] + s[1] * s[1] < .06f && s[2] * s[2] + s[3] * s[3] < .06f) sticks_wait = 0;
        hold(b & ~blocked); if (!sticks_wait) move(s, dt);
        if (pressed & ~blocked & START) chord(1, 'S');
        if (pressed & ~blocked & BACK) chord(1, 'Z');
    }
}
static LRESULT API window(HANDLE w, UINT m, WPARAM a, LPARAM l)
{
    static I64 last, rate; I64 now; float dt;
    if (m == 0x113) {
        if (!rate) QueryPerformanceFrequency(&rate);
        QueryPerformanceCounter(&now); dt = last ? (float)(now - last) / (float)rate : 0; last = now; tick(dt > .05f ? .05f : dt); return 0;
    }
    if (m == 0x84) return -1;                       /* clicks pass through */
    return DefWindowProcW(w, m, a, l);
}
void entry(void)
{
    static WCHAR path[500]; static char text[4096]; WNDCLASSW c = { 0 }; BITMAPINFO bi = { 0 }; MSG m; HANDLE f, dll; DWORD n = 0; void *bits = 0;
    beside(path, W("fruitystation-radial.log")); logfile = CreateFileW(path, 0x40000000, 1, 0, 2, 0x80, 0); put("FruityStation radial menu 0.4.1\r\n");
    for (int i = 0; i < WHEELS * 8; i++) layout[i / 8][i % 8] = default_layout[i / 8][i % 8];
    beside(path, W("layout.txt")); f = CreateFileW(path, 0x80000000u, 1, 0, 3, 0, 0);
    if (f != (HANDLE)(I64)-1) { ReadFile(f, text, 4095, &n, 0); CloseHandle(f); put(read_layout(text, (int)n) ? "SETUP your layout.txt is in use\r\n" : "SETUP layout.txt was not understood, using the standard layout\r\n"); }
    if ((dll = LoadLibraryW(W("xinput1_4.dll"))) || (dll = LoadLibraryW(W("xinput1_3.dll")))) xget = (XGET)GetProcAddress(dll, "XInputGetState");
    if (!xget) put("PAD   XInput is not available\r\n");
    c.proc = window; c.inst = GetModuleHandleW(0); c.name = W("FruityStationRadial"); RegisterClassW(&c);
    wheel_window = CreateWindowExW(0x080800A8, c.name, W("FruityStation"), 0x80000000u, 0, 0, WHEEL, WHEEL, 0, 0, c.inst, 0);
    bi.size = 40; bi.w = WHEEL; bi.h = -WHEEL; bi.planes = 1; bi.bits = 32; wheel_dc = CreateCompatibleDC(0);
    SelectObject(wheel_dc, CreateDIBSection(wheel_dc, &bi, 0, &bits, 0, 0)); pixels = bits;
    if (!wheel_window || !pixels) { put("STOP  the wheel window could not be made\r\n"); ExitProcess(1); }
    hook = SetWindowsHookExW(13, on_key, c.inst, 0); if (!hook) put("KEYS  the `, \\ and ] keys are not available\r\n");
    SetTimer(wheel_window, 1, 10, 0); put("READY\r\n");
    while (GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m);
    ExitProcess(0);
}
