/* Finishes the installation of FL Studio's own ASIO driver. Image-Line's installer copies the 64-bit driver and then
 * starts regsvr32 to register it; a PS5 title cannot start a second program, so that never happened, and FL Studio had
 * neither ASIO nor inputs. This does what regsvr32 does, in one program: it asks the driver to register itself.
 * C:\Setup\asio-off there: it asks it to unregister. The result is in C:\FruityStation\asio.log. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
HRESULT WINAPI CoInitialize(void *reserved);
#define FOLDER L"C:\\Program Files\\Image-Line\\FL Studio ASIO"
static HANDLE out;
static void say(const char *format, ...)
{
    char line[1024]; DWORD n; va_list a; va_start(a, format); n = (DWORD)wvsprintfA(line, format, a); va_end(a); line[n++] = '\r'; line[n++] = '\n'; WriteFile(out, line, n, &n, NULL);
}
void entry(void)
{
    typedef HRESULT (WINAPI *Register)(void); const int off = GetFileAttributesW(L"C:\\Setup\\asio-off") != INVALID_FILE_ATTRIBUTES;
    HMODULE driver; Register call; HKEY key; HRESULT r = 1; int found = 0; char name[256]; DWORD i, n;
    out = CreateFileW(L"C:\\FruityStation\\asio.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    SetCurrentDirectoryW(FOLDER); driver = LoadLibraryExW(FOLDER L"\\ILWASAPI2ASIO_x64.dll", NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    say("driver loaded=%d error=%d", driver != NULL, driver ? 0 : GetLastError());
    if (driver) { CoInitialize(NULL); call = (Register)(void *)GetProcAddress(driver, off ? "DllUnregisterServer" : "DllRegisterServer"); if (call) r = call(); say("%s result=%x", off ? "unregister" : "register", r); }
    if (!RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ASIO", 0, KEY_READ, &key)) {
        for (i = 0; n = sizeof(name), !RegEnumKeyExA(key, i, name, &n, NULL, NULL, NULL, NULL); i++) { say("ASIO driver: %s", name); found++; }
        RegCloseKey(key); }
    say("RESULT: %s", off ? (found ? "still there" : "removed") : found ? "registered" : "not registered");
    FlushFileBuffers(out); CloseHandle(out); ExitProcess(0);
}
