/* FruityStation's setup screen: gets Image-Line's own FL Studio installer (download or USB stick), checks that
 * Image-Line signed it, and hands it to the title. It never unpacks, changes or replaces that installer.
 *
 * The title runs one program at a time. C:\FruityStation\next.profile is the program it starts when this one
 * ends, and then.profile the one after that (native/fruity_session.h). */
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#include <windows.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <wintrust.h>
#include <softpub.h>
#include <stdarg.h>
#include "pages.h"
#include "digicert_key.h"

#define HOME L"C:\\FruityStation\\"
#define FILE_INSTALLER L"C:\\Setup\\installer.exe"
#define FILE_PART L"C:\\Setup\\installer.part"
#define FILE_FROM L"C:\\Setup\\installer.from"       /* the address the part came from */
#define FILE_STARTED HOME L"installing"              /* the installer was started: look at what it left */
#define FILE_ENDED HOME L"ended"                     /* the title: it ended by itself */
#define IMAGE_LINE L"https://support.image-line.com/redirect/flstudio_win_installer"
#define TESTED L"26.2.3"
enum { W = 1920, H = 1080, TICK = 1, BAR_Y = 474 };
enum { JOB_NONE, JOB_DOWNLOAD, JOB_USB };

typedef struct GdiplusStartupInput { UINT32 version; void *callback; BOOL no_thread, no_codecs; } GdiplusStartupInput;
int WINAPI GdiplusStartup(ULONG_PTR *, const GdiplusStartupInput *, void *);
int WINAPI GdipCreateBitmapFromFile(const WCHAR *, void **);
int WINAPI GdipCreateHBITMAPFromBitmap(void *, HBITMAP *, DWORD);
int WINAPI GdipDisposeImage(void *);

static WCHAR address[1024] = IMAGE_LINE;
static HWND window;
static HDC back, normal, chosen;                     /* the picture shown, and the page with and without its choice */
static DWORD *pixels, *glyphs;
static int page = -1, pick;
static volatile LONG job, cancel, finished = -1;     /* finished: the page a job ended on */
static volatile LONGLONG done_bytes, all_bytes;
static ULONGLONG job_began; static LONGLONG job_from;
static WCHAR source_name[MAX_PATH];
static HANDLE log_file;

void *memset(void *d, int c, size_t n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
int _fltused = 1;

static void note(const char *format, ...)
{
    char line[1100]; DWORD n; va_list a;   /* wsprintf writes 1024 at most */
    va_start(a, format); n = (DWORD)wvsprintfA(line, format, a); va_end(a);
    line[n++] = '\r'; line[n++] = '\n';
    if (log_file != INVALID_HANDLE_VALUE) { WriteFile(log_file, line, n, &n, NULL); FlushFileBuffers(log_file); }
}

/* ---- the screen ---------------------------------------------------------- */

static HDC picture(const WCHAR *name)
{
    WCHAR path[MAX_PATH]; void *image = NULL; HBITMAP bitmap = NULL; HDC dc = CreateCompatibleDC(NULL);
    wsprintfW(path, HOME L"pages\\%s.jpg", name);
    if (GdipCreateBitmapFromFile(path, &image) || GdipCreateHBITMAPFromBitmap(image, &bitmap, 0xff000000)) { note("picture missing: %S", name); return dc; }
    GdipDisposeImage(image); SelectObject(dc, bitmap); return dc;
}
static DWORD *canvas(HDC dc, int w, int h)
{
    BITMAPINFO info = { { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0, 0, 0, 0 } } }; void *bits = NULL;
    SelectObject(dc, CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, NULL, 0)); return bits;
}
static void drop(HDC dc) { HGDIOBJ b; if (!dc) return; b = GetCurrentObject(dc, OBJ_BITMAP); DeleteDC(dc); DeleteObject(b); }
static void text(int x, int y, const char *s, DWORD color)
{
    for (; *s; s++) {
        int c = *s - 32, i, j, k; if (c < 0 || c > 94) c = 0;
        for (j = 0; j < 48; j++) for (i = 0; i < 40; i++) {
            DWORD a = glyphs[j * 95 * 40 + c * 40 + i] & 255, *p = &pixels[(y + j) * W + x + i - 4], out = 0;
            if (a < 12) continue;
            for (k = 0; k < 24; k += 8) out |= (((color >> k & 255) * a + (*p >> k & 255) * (255 - a)) / 255) << k;
            *p = out;
        }
        x += glyph_width[c];
    }
}
static void box(int x, int y, int w, int h, DWORD color) { int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) pixels[j * W + i] = color; }
static void draw(void)
{
    HDC dc;
    BitBlt(back, 0, 0, W, H, normal, 0, 0, SRCCOPY);
    if (pages[page].buttons) { int y = BUTTON_Y + pick * BUTTON_STEP; BitBlt(back, BUTTON_X - 4, y - 4, BUTTON_W + 8, BUTTON_H + 8, chosen, BUTTON_X - 4, y - 4, SRCCOPY); }
    GdiFlush();
    if (page == PAGE_DOWNLOAD || page == PAGE_CHECK) {
        LONGLONG done = done_bytes, all = all_bytes; char line[128]; ULONGLONG ms = GetTickCount64() - job_began;
        box(BUTTON_X, BAR_Y, BUTTON_W, 12, 0x22163e);
        if (all > 0) {
            LONGLONG got = done - job_from; int left = got > 0 ? (int)((all - done) * (LONGLONG)ms / got / 60000) : 0;
            box(BUTTON_X, BAR_Y, (int)(BUTTON_W * done / all), 12, 0xffaa32);
            if (page == PAGE_CHECK || got <= 0 || ms < 4000) wsprintfA(line, "%d%%", (int)(done * 100 / all));
            else if (left < 1) wsprintfA(line, "%d%%  -  less than a minute left", (int)(done * 100 / all));
            else wsprintfA(line, "%d%%  -  about %d min left", (int)(done * 100 / all), left + 1);
            text(BUTTON_X, BAR_Y + 24, line, 0xf6f4ff);
        } else text(BUTTON_X, BAR_Y + 24, "Connecting...", 0xf6f4ff);
    }
    dc = GetDC(window);
    { RECT r; GetClientRect(window, &r);
      if (r.right == W && r.bottom == H) BitBlt(dc, 0, 0, W, H, back, 0, 0, SRCCOPY);
      else { SetStretchBltMode(dc, HALFTONE); StretchBlt(dc, 0, 0, r.right, r.bottom, back, 0, 0, W, H, SRCCOPY); } }
    ReleaseDC(window, dc);
}
static void show(int next)
{
    WCHAR on[32];
    page = next; pick = 0; drop(normal); drop(chosen); chosen = NULL;
    normal = picture(pages[page].name);
    if (pages[page].buttons) { wsprintfW(on, L"%s-on", pages[page].name); chosen = picture(on); }
    note("page %S", pages[page].name); draw();
}

/* ---- the installer file -------------------------------------------------- */

static int has(const WCHAR *path) { DWORD a = GetFileAttributesW(path); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static LONGLONG size_of(HANDLE f) { LARGE_INTEGER n; return GetFileSizeEx(f, &n) ? n.QuadPart : 0; }
static int full(DWORD e) { return e == ERROR_DISK_FULL || e == ERROR_HANDLE_DISK_FULL; }

/* The signer's organisation in small letters only: "Image-Line NV" and "Image Line" are the same company. */
static int image_line(const WCHAR *name)
{
    static const char *const known[] = { "imageline", "imagelinenv", "imagelinebv", "imagelinebvba", "imagelinesoftware" };
    char small[32]; int n = 0, i, j;
    for (; *name; name++) {
        WCHAR c = *name; if (c >= 'A' && c <= 'Z') c += 32;
        if (c == ' ' || c == '-' || c == '.' || c == ',') continue;
        if (c < 'a' || c > 'z' || n == 31) return 0;
        small[n++] = (char)c;
    }
    small[n] = 0;
    for (i = 0; i < (int)(sizeof(known) / sizeof(*known)); i++) { for (j = 0; small[j] && small[j] == known[i][j]; j++) { } if (!small[j] && !known[i][j]) return 1; }
    return 0;
}
/* Anyone can make a certificate that says "Image Line": it only counts when a real certificate company stands behind it.
 * Wine's own check notices an unknown one but answers yes all the same, so the chain is looked at here. Either its root is
 * one the console trusts, or DigiCert's own key signed a certificate in it. */
static int real_chain(PCCERT_CHAIN_CONTEXT chain)
{
    DWORD error, i, k; int digicert = 0; const DWORD unknown = CERT_TRUST_IS_UNTRUSTED_ROOT | CERT_TRUST_IS_PARTIAL_CHAIN;
    /* A signature outlives its certificate, which is only valid for a year or so. */
    const DWORD harmless = CERT_TRUST_REVOCATION_STATUS_UNKNOWN | CERT_TRUST_IS_OFFLINE_REVOCATION | CERT_TRUST_IS_NOT_TIME_VALID;
    if (!chain || !chain->cChain || !chain->rgpChain[0]->cElement) { note("no certificate chain"); return 0; }
    error = chain->TrustStatus.dwErrorStatus;
    for (i = 0; i < chain->rgpChain[0]->cElement; i++) {
        PCCERT_CONTEXT c = chain->rgpChain[0]->rgpElement[i]->pCertContext; const CRYPT_BIT_BLOB *key = &c->pCertInfo->SubjectPublicKeyInfo.PublicKey; WCHAR name[256] = { 0 }; int same = key->cbData == sizeof(digicert_g4_key);
        CertGetNameStringW(c, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, NULL, name, 256);
        for (k = 0; same && k < key->cbData; k++) same = key->pbData[k] == digicert_g4_key[k];
        if (i && same) digicert = 1;
        note("  certificate %d: %S error=%08x", i, name, chain->rgpChain[0]->rgpElement[i]->TrustStatus.dwErrorStatus);
    }
    note("chain error=%08x digicert=%d", error, digicert);
    return !(error & ~(harmless | unknown)) && (digicert || !(error & unknown));
}
/* Windows' own signature check, the chain behind it, then the name. The file stays open so it can't be swapped meanwhile. */
static int signed_by_image_line(HANDLE file)
{
    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2; WINTRUST_FILE_INFO info; WINTRUST_DATA data; LONG status; int ok = 0;
    WCHAR org[256] = { 0 }, name[256] = { 0 };
    memset(&info, 0, sizeof(info)); memset(&data, 0, sizeof(data));
    info.cbStruct = sizeof(info); info.pcwszFilePath = FILE_INSTALLER; info.hFile = file;
    data.cbStruct = sizeof(data); data.dwUIChoice = WTD_UI_NONE; data.fdwRevocationChecks = WTD_REVOKE_NONE;
    data.dwUnionChoice = WTD_CHOICE_FILE; data.pFile = &info; data.dwStateAction = WTD_STATEACTION_VERIFY;
    status = WinVerifyTrust(INVALID_HANDLE_VALUE, &action, &data);
    if (data.hWVTStateData) {
        CRYPT_PROVIDER_DATA *p = WTHelperProvDataFromStateData(data.hWVTStateData);
        CRYPT_PROVIDER_SGNR *s = p ? WTHelperGetProvSignerFromChain(p, 0, FALSE, 0) : NULL;
        if (s && s->csCertChain && s->pasCertChain && s->pasCertChain[0].pCert) {
            PCCERT_CONTEXT c = s->pasCertChain[0].pCert;
            CertGetNameStringW(c, CERT_NAME_ATTR_TYPE, 0, (void *)szOID_ORGANIZATION_NAME, org, 256);
            CertGetNameStringW(c, CERT_NAME_ATTR_TYPE, 0, (void *)szOID_COMMON_NAME, name, 256);
            /* the chain has to be this signer's */
            ok = real_chain(s->pChainContext) && CertCompareCertificate(X509_ASN_ENCODING, c->pCertInfo, s->pChainContext->rgpChain[0]->rgpElement[0]->pCertContext->pCertInfo);
        }
    }
    note("signature status=%08x real=%d organisation=%S name=%S", status, ok, org, name);
    ok = ok && status == 0 && image_line(org[0] ? org : name);
    data.dwStateAction = WTD_STATEACTION_CLOSE; WinVerifyTrust(INVALID_HANDLE_VALUE, &action, &data);
    note("Image-Line's file=%d", ok);
    return ok;
}
static int holds(const WCHAR *text, const WCHAR *want)
{
    for (; *text; text++) { int i = 0; while (want[i] && text[i] == want[i]) i++; if (!want[i] && (text[i] < '0' || text[i] > '9')) return 1; }
    return 0;
}
/* The version from the file itself, or else from the name Image-Line gave it. */
static int tested(void)
{
    static BYTE data[65536]; VS_FIXEDFILEINFO *v = NULL; UINT n = 0; DWORD size = GetFileVersionInfoSizeW(FILE_INSTALLER, NULL); WCHAR s[64] = { 0 };
    if (size && size <= sizeof(data) && GetFileVersionInfoW(FILE_INSTALLER, 0, size, data) && VerQueryValueW(data, L"\\", (void **)&v, &n) && v)
        wsprintfW(s, L"%d.%d.%d.%d", HIWORD(v->dwFileVersionMS), LOWORD(v->dwFileVersionMS), HIWORD(v->dwFileVersionLS), LOWORD(v->dwFileVersionLS));
    note("installer version=%S name=%S", s, source_name);
    return !cancel && (holds(s, TESTED) || holds(source_name, TESTED));
}
static int check(void)
{
    HANDLE f = CreateFileW(FILE_INSTALLER, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); int ok;
    if (f == INVALID_HANDLE_VALUE) return PAGE_REFUSED;
    ok = signed_by_image_line(f); CloseHandle(f);
    if (!ok) { DeleteFileW(FILE_INSTALLER); return PAGE_REFUSED; }
    return tested() ? PAGE_READY : PAGE_UNTESTED;
}
static void write_small(const WCHAR *path, const void *data, DWORD size)
{
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); DWORD n;
    if (f == INVALID_HANDLE_VALUE) return;
    WriteFile(f, data, size, &n, NULL); FlushFileBuffers(f); CloseHandle(f);
}
static DWORD read_small(const WCHAR *path, void *data, DWORD size)
{
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); DWORD n = 0;
    if (f == INVALID_HANDLE_VALUE) return 0;
    if (!ReadFile(f, data, size, &n, NULL)) n = 0;
    CloseHandle(f); return n;
}

static BYTE block[1 << 18];
enum { GET_OK, GET_AGAIN, GET_FULL, GET_BAD };
/* One request, carrying on from what is there when it is still the same file. */
static int get(void)
{
    HINTERNET session = NULL, server = NULL, request = NULL; HANDLE f = INVALID_HANDLE_VALUE; int result = GET_AGAIN;
    static WCHAR host[256], path[768], from[1024], before[1024]; WCHAR range[64]; URL_COMPONENTS u; DWORD status = 0, size, n, policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS; LONGLONG have; int i, last = 0;
    memset(&u, 0, sizeof(u)); u.dwStructSize = sizeof(u); u.lpszHostName = host; u.dwHostNameLength = 256; u.lpszUrlPath = path; u.dwUrlPathLength = 768;
    if (!WinHttpCrackUrl(address, 0, 0, &u)) return GET_BAD;
    f = CreateFileW(FILE_PART, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) { note("part file error=%d", GetLastError()); return GET_BAD; }
    have = size_of(f);
    session = WinHttpOpen(L"FruityStation/0.7", WINHTTP_ACCESS_TYPE_NO_PROXY, NULL, NULL, 0);
    if (session) { WinHttpSetTimeouts(session, 20000, 20000, 20000, 30000); server = WinHttpConnect(session, host, u.nPort, 0); }
    if (server) request = WinHttpOpenRequest(server, L"GET", path, NULL, NULL, NULL, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    if (!request) goto out;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy));   /* the file's signature is what counts */
    if (have) { wsprintfW(range, L"Range: bytes=%I64d-\r\n", have); WinHttpAddRequestHeaders(request, range, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD); }
    if (!WinHttpSendRequest(request, NULL, 0, NULL, 0, 0, 0) || !WinHttpReceiveResponse(request, NULL)) goto out;
    size = sizeof(status); WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &status, &size, NULL);
    memset(from, 0, sizeof(from)); memset(before, 0, sizeof(before));
    size = sizeof(from) - 2; WinHttpQueryOption(request, WINHTTP_OPTION_URL, from, &size);
    for (i = 0; from[i]; i++) { if (from[i] == '?' || from[i] == '#') from[i] = 0; else if (from[i] == '/') last = i + 1; }
    lstrcpynW(source_name, from + last, MAX_PATH);
    read_small(FILE_FROM, before, sizeof(before) - 2);
    note("answer %d from %S, have %d MB", status, from, (int)(have >> 20));
    if (have && (status == 416 || (status == 206 && lstrcmpW(from, before)))) {   /* another file now: start over */
        SetFilePointer(f, 0, NULL, FILE_BEGIN); SetEndOfFile(f); goto out;
    }
    if (status == 200) { have = 0; SetFilePointer(f, 0, NULL, FILE_BEGIN); SetEndOfFile(f); write_small(FILE_FROM, from, (DWORD)lstrlenW(from) * 2); }
    else if (status != 206) { if (status == 404 || status == 410) result = GET_BAD; goto out; }
    { WCHAR length[32]; LONGLONG rest = 0; size = sizeof(length);
      if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CONTENT_LENGTH, NULL, length, &size, NULL)) for (i = 0; length[i] >= '0' && length[i] <= '9'; i++) rest = rest * 10 + length[i] - '0';
      SetFilePointer(f, 0, NULL, FILE_END); job_from = have; job_began = GetTickCount64(); done_bytes = have; all_bytes = rest ? have + rest : 0; }
    for (;;) {
        if (cancel) goto out;
        if (!WinHttpReadData(request, block, sizeof(block), &n)) goto out;
        if (!n) break;
        if (!WriteFile(f, block, n, &size, NULL) || size != n) { DWORD e = GetLastError(); note("write error=%d", e); result = full(e) || size != n ? GET_FULL : GET_BAD; goto out; }
        done_bytes += n;
    }
    if (all_bytes && done_bytes == all_bytes) result = GET_OK;
out:
    if (result != GET_OK) note("download stopped result=%d error=%d at %d MB cancel=%d", result, GetLastError(), (int)(done_bytes >> 20), cancel);
    if (request) WinHttpCloseHandle(request);
    if (server) WinHttpCloseHandle(server);
    if (session) WinHttpCloseHandle(session);
    if (result == GET_OK) FlushFileBuffers(f);
    CloseHandle(f); return result;
}
static int download(void)
{
    int tries, result = GET_AGAIN;
    for (tries = 0; tries < 6 && result == GET_AGAIN && !cancel; tries++) {
        LONGLONG before = done_bytes;
        if (tries) Sleep(3000);
        result = get(); if (result == GET_AGAIN && done_bytes > before + (8 << 20)) tries = 0;   /* it moved on: keep trying */
    }
    if (cancel) return PAGE_HOME;
    if (result == GET_FULL) return PAGE_FULL;
    if (result != GET_OK) return PAGE_NETERROR;
    PostMessageW(window, WM_APP, 0, 0);
    if (!MoveFileExW(FILE_PART, FILE_INSTALLER, MOVEFILE_REPLACE_EXISTING)) { note("move error=%d", GetLastError()); return PAGE_NETERROR; }
    DeleteFileW(FILE_FROM); return check();
}

/* A USB stick: /mnt/usb0 to usb7, the top folder or one called FruityStation. */
static int find_usb(WCHAR *found)
{
    static const WCHAR *const places[] = { L"", L"FruityStation\\", L"fruitystation\\" }; int drive, i, hit = 0;
    for (drive = 0; drive < 8; drive++) for (i = 0; i < 3; i++) {
        WCHAR look[MAX_PATH]; WIN32_FIND_DATAW d; HANDLE h; WCHAR best[MAX_PATH] = { 0 };
        wsprintfW(look, L"Z:\\mnt\\usb%d\\%sflstudio_win*.exe", drive, places[i]);
        h = FindFirstFileW(look, &d); if (h == INVALID_HANDLE_VALUE) continue;
        do if (d.cFileName[0] != '.' && lstrcmpW(d.cFileName, best) > 0) lstrcpynW(best, d.cFileName, MAX_PATH); while (FindNextFileW(h, &d));   /* ._ files are a Mac's */
        FindClose(h); if (!best[0]) continue;
        wsprintfW(found, L"Z:\\mnt\\usb%d\\%s%s", drive, places[i], best); lstrcpynW(source_name, best, MAX_PATH); hit = 1; drive = 8; break;
    }
    note("usb found=%d %S", hit, hit ? found : L""); return hit;
}
static int copy_usb(void)
{
    WCHAR path[MAX_PATH * 2]; HANDLE in, out; DWORD n, w; int result = PAGE_NOUSB;
    if (!find_usb(path)) return PAGE_NOUSB;
    in = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (in == INVALID_HANDLE_VALUE) { note("usb open error=%d", GetLastError()); return PAGE_NOUSB; }
    out = CreateFileW(FILE_INSTALLER, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (out == INVALID_HANDLE_VALUE) { note("copy open error=%d", GetLastError()); CloseHandle(in); return PAGE_FULL; }
    job_began = GetTickCount64(); all_bytes = size_of(in);
    while (ReadFile(in, block, sizeof(block), &n, NULL)) {
        if (!n) { result = done_bytes == all_bytes ? PAGE_CHECK : PAGE_NOUSB; break; }
        if (!WriteFile(out, block, n, &w, NULL) || w != n) { note("copy error=%d", GetLastError()); result = PAGE_FULL; break; }
        done_bytes += n;
    }
    FlushFileBuffers(out); CloseHandle(out); CloseHandle(in);
    if (result != PAGE_CHECK) { DeleteFileW(FILE_INSTALLER); return result; }
    return check();
}
static DWORD WINAPI worker(void *kind) { finished = (LONG)(LONG_PTR)kind == JOB_USB ? copy_usb() : download(); PostMessageW(window, WM_APP + 1, 0, 0); return 0; }
static void start(LONG kind)
{
    HANDLE t; if (InterlockedCompareExchange(&job, kind, JOB_NONE)) return;
    cancel = 0; done_bytes = all_bytes = job_from = 0; finished = -1; show(kind == JOB_USB ? PAGE_CHECK : PAGE_DOWNLOAD);
    t = CreateThread(NULL, 0, worker, (void *)(LONG_PTR)kind, 0, NULL); if (t) CloseHandle(t); else { job = JOB_NONE; show(PAGE_HOME); }
}

/* ---- what the title starts next ------------------------------------------ */

static char *put(char *to, const char *s) { while (*s) *to++ = *s++; return to; }
static int starts(const char *line, const char *key) { while (*key) if (*line++ != *key++) return 0; return 1; }
/* FL Studio's profile with another program in it. "; now" on top: nothing of this program needs saving first. */
static int profile(const WCHAR *to, const char *exe, const char *folder, const char *kind, int plain_buttons)
{
    static char in[8192], out[12288]; DWORD n = read_small(HOME L"fl-studio.profile", in, sizeof(in) - 1); char *p = in, *o = put(out, "; now\r\n");
    if (!n) { note("fl-studio.profile is missing"); return 0; }
    in[n] = 0;
    while (*p) {
        char *end = p, *line = o; while (*end && *end != '\n') end++;
        if (starts(p, "executable = ")) o = put(put(o, "executable = "), exe);
        else if (starts(p, "working_directory = ")) o = put(put(o, "working_directory = "), folder);
        else if (starts(p, "architecture = ")) o = put(put(o, "architecture = "), kind);
        else if (plain_buttons && starts(p, "cross = ")) o = put(o, "cross = key:enter");
        else if (plain_buttons && starts(p, "circle = ")) o = put(o, "circle = key:escape");
        if (o == line) while (p < end && *p != '\r') *o++ = *p++;
        *o++ = '\n'; p = *end ? end + 1 : end;
    }
    write_small(to, out, (DWORD)(o - out)); return has(to);
}
static int setup_profile(const WCHAR *to) { return profile(to, "C:\\FruityStation\\setup.exe", "C:\\FruityStation", "pe64", 1); }
static void leave(void) { note("closing"); ExitProcess(0); }
static void run_installer(void)
{
    static BYTE head[4096]; DWORD at, n = read_small(FILE_INSTALLER, head, sizeof(head)); const char *kind = NULL;
    if (n == sizeof(head) && head[0] == 'M' && (at = *(DWORD *)(head + 60)) < 4000) { WORD m = *(WORD *)(head + at + 4); kind = m == 0x14c ? "pe32" : m == 0x8664 ? "pe64" : NULL; }
    note("start installer kind=%s", kind ? kind : "?");
    if (!kind) { show(PAGE_REFUSED); return; }
    DeleteFileW(FILE_ENDED); write_small(FILE_STARTED, "1", 1);
    if (setup_profile(HOME L"then.profile") && profile(HOME L"next.profile", "C:\\Setup\\installer.exe", "C:\\Setup", kind, 0)) leave();
    note("next program not written error=%d", GetLastError()); show(PAGE_FULL);
}
static int find_fl(char *folder)
{
    WIN32_FIND_DATAW d; HANDLE h = FindFirstFileW(L"C:\\Program Files\\Image-Line\\FL Studio *", &d); WCHAR best[MAX_PATH] = { 0 }, exe[MAX_PATH * 2];
    if (h != INVALID_HANDLE_VALUE) {
        do { wsprintfW(exe, L"C:\\Program Files\\Image-Line\\%s\\FL64.exe", d.cFileName); if (has(exe) && lstrcmpW(d.cFileName, best) > 0) lstrcpynW(best, d.cFileName, MAX_PATH); } while (FindNextFileW(h, &d));
        FindClose(h);
    }
    wsprintfA(folder, "C:\\Program Files\\Image-Line\\%S", best); note("FL Studio found=%d %S", best[0] != 0, best); return best[0] != 0;
}
static void run_fl(void)
{
    char folder[MAX_PATH * 2], exe[MAX_PATH * 2 + 16];
    if (!find_fl(folder)) { show(PAGE_UNFINISHED); return; }
    wsprintfA(exe, "%s\\FL64.exe", folder);
    if (profile(HOME L"next.profile", exe, folder, "pe64", 0)) { DeleteFileW(FILE_STARTED); leave(); }
}

/* ---- buttons ------------------------------------------------------------- */

static void press(int back_button)
{
    int b = back_button ? pages[page].buttons - 1 : pick;
    switch (page) {
    case PAGE_HOME: if (back_button) return; if (b == 0) start(JOB_DOWNLOAD); else if (b == 1) start(JOB_USB); else leave(); return;
    case PAGE_DOWNLOAD: cancel = 1; return;
    case PAGE_CHECK: return;
    case PAGE_NOUSB: if (b == 0) start(JOB_USB); else show(PAGE_HOME); return;
    case PAGE_READY: case PAGE_UNTESTED: if (b == 0) run_installer(); else show(PAGE_HOME); return;
    case PAGE_NETERROR: if (b == 0) start(JOB_DOWNLOAD); else show(PAGE_HOME); return;
    case PAGE_DONE: if (!back_button) run_fl(); return;
    case PAGE_UNFINISHED: if (back_button) return; if (b == 0 && has(FILE_INSTALLER)) show(PAGE_READY); else { DeleteFileW(FILE_STARTED); show(PAGE_HOME); } return;
    default: show(PAGE_HOME); return;   /* refused, full */
    }
}
static int button_at(LPARAM l)
{
    RECT r; int x, y, i; GetClientRect(window, &r); if (!r.right || !r.bottom) return -1;
    x = (short)LOWORD(l) * W / r.right; y = (short)HIWORD(l) * H / r.bottom;
    for (i = 0; i < pages[page].buttons; i++) if (x >= BUTTON_X && x < BUTTON_X + BUTTON_W && y >= BUTTON_Y + i * BUTTON_STEP && y < BUTTON_Y + i * BUTTON_STEP + BUTTON_H) return i;
    return -1;
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    int b;
    if (page >= 0) switch (m) {
    case WM_PAINT: ValidateRect(w, NULL); draw(); return 0;
    case WM_TIMER: if (page == PAGE_DOWNLOAD || page == PAGE_CHECK) draw(); return 0;
    case WM_APP: done_bytes = all_bytes; show(PAGE_CHECK); return 0;
    case WM_APP + 1: job = JOB_NONE; show(finished); return 0;
    case WM_MOUSEMOVE: b = button_at(lp); if (b >= 0 && b != pick) { pick = b; draw(); } return 0;
    case WM_LBUTTONUP: b = button_at(lp); if (b >= 0) { pick = b; press(0); } return 0;
    case WM_KEYDOWN:
        if (lp & 0x40000000) return 0;
        if (wp == VK_UP && pick > 0) { pick--; draw(); }
        if (wp == VK_DOWN && pick < pages[page].buttons - 1) { pick++; draw(); }
        if (wp == VK_RETURN) press(0);
        if (wp == VK_ESCAPE) press(1);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(w, m, wp, lp);
}
void entry(void)
{
    GdiplusStartupInput g = { 1, NULL, FALSE, FALSE }; ULONG_PTR token; WNDCLASSW c; MSG m; HDC atlas; char folder[MAX_PATH * 2]; ULARGE_INTEGER room; int first;
    memset(&c, 0, sizeof(c)); CreateDirectoryW(L"C:\\Setup", NULL);
    log_file = CreateFileW(HOME L"setup.log", FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (!GetDiskFreeSpaceExW(L"C:\\", &room, NULL, NULL)) room.QuadPart = 0;
    note("setup 0.7, free %d MB", (int)(room.QuadPart >> 20));
#ifdef SETUP_TEST_ADDRESS                            /* the rehearsal on a PC only */
    { DWORD n = read_small(HOME L"address.txt", address, sizeof(address) - 2); address[n / 2] = 0; }
#endif
    GdiplusStartup(&token, &g, NULL);
    back = CreateCompatibleDC(NULL); pixels = canvas(back, W, H);
    atlas = CreateCompatibleDC(NULL); glyphs = canvas(atlas, 95 * 40, 48); { HDC p = picture(L"glyphs"); BitBlt(atlas, 0, 0, 95 * 40, 48, p, 0, 0, SRCCOPY); GdiFlush(); drop(p); }
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(NULL); c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW); c.lpszClassName = L"FruityStationSetup"; RegisterClassW(&c);
    window = CreateWindowExW(0, c.lpszClassName, L"FruityStation setup", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), NULL, NULL, c.hInstance, NULL);
    SetForegroundWindow(window); SetFocus(window);
    first = !has(FILE_STARTED) ? PAGE_HOME : has(FILE_ENDED) && find_fl(folder) ? PAGE_DONE : PAGE_UNFINISHED;
    show(first); SetTimer(window, TICK, 200, NULL);
    while (GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    ExitProcess(0);
}
