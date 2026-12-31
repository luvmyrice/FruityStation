#!/bin/sh
# Builds setup.exe. Needs clang, lld-link, llvm-dlltool and Wine's headers.
# usage: WINE_INCLUDE=<wine source>/include sh setup/build.sh [output] [extra compiler options]
set -eu
cd "$(dirname "$0")"; out=${1:-setup.exe}; [ $# -gt 0 ] && shift
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; libs=
def() { lib=$1; shift; { echo "LIBRARY $lib.dll"; echo EXPORTS; printf '%s\n' "$@"; } > "$T/$lib.def"
        llvm-dlltool -m i386:x86-64 -d "$T/$lib.def" -l "$T/$lib.lib"; libs="$libs $T/$lib.lib"; }
def kernel32 CreateFileW ReadFile WriteFile FlushFileBuffers CloseHandle DeleteFileW MoveFileExW CreateDirectoryW GetFileAttributesW GetFileSizeEx \
  SetFilePointer SetEndOfFile FindFirstFileW FindNextFileW FindClose GetDiskFreeSpaceExW GetLastError GetTickCount64 Sleep CreateThread \
  GetModuleHandleW ExitProcess lstrcpynW lstrcmpW lstrlenW
def user32 RegisterClassW CreateWindowExW DefWindowProcW GetMessageW TranslateMessage DispatchMessageW PostMessageW PostQuitMessage SetTimer \
  GetDC ReleaseDC GetClientRect ValidateRect LoadCursorW GetSystemMetrics SetForegroundWindow SetFocus wsprintfW wsprintfA wvsprintfA
def gdi32 CreateCompatibleDC CreateDIBSection SelectObject GetCurrentObject DeleteDC DeleteObject BitBlt StretchBlt SetStretchBltMode GdiFlush
def gdiplus GdiplusStartup GdipCreateBitmapFromFile GdipCreateHBITMAPFromBitmap GdipDisposeImage
def winhttp WinHttpOpen WinHttpConnect WinHttpOpenRequest WinHttpSendRequest WinHttpReceiveResponse WinHttpReadData WinHttpCloseHandle \
  WinHttpQueryHeaders WinHttpQueryOption WinHttpSetOption WinHttpSetTimeouts WinHttpAddRequestHeaders WinHttpCrackUrl
def wintrust WinVerifyTrust WTHelperProvDataFromStateData WTHelperGetProvSignerFromChain
def crypt32 CertGetNameStringW CertCompareCertificate
def version GetFileVersionInfoSizeW GetFileVersionInfoW VerQueryValueW
clang --target=x86_64-pc-windows-msvc -O1 -Wall -Wextra -Wno-pragma-pack -ffreestanding -fno-builtin -fno-stack-protector -D_WIN32_WINNT=0x0a00 -D_CRTIMP= "$@" \
  -isystem "$WINE_INCLUDE" -isystem "$WINE_INCLUDE/msvcrt" -c setup.c -o "$T/setup.obj"
lld-link /nologo /subsystem:windows,6.0 /entry:entry /nodefaultlib /Brepro "/out:$out" "$T/setup.obj" $libs
echo "built $out"
