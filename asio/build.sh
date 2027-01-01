#!/bin/sh
# Builds asio.exe. Needs clang, lld-link, llvm-dlltool and Wine's headers. usage: WINE_INCLUDE=<wine source>/include sh asio/build.sh
set -eu
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; libs=
def() { lib=$1; shift; { echo "LIBRARY $lib.dll"; echo EXPORTS; printf '%s\n' "$@"; } > "$T/$lib.def"; llvm-dlltool -m i386:x86-64 -d "$T/$lib.def" -l "$T/$lib.lib"; libs="$libs $T/$lib.lib"; }
def kernel32 CreateFileW WriteFile FlushFileBuffers CloseHandle GetFileAttributesW SetCurrentDirectoryW LoadLibraryExW GetProcAddress GetLastError ExitProcess
def user32 wvsprintfA
def advapi32 RegOpenKeyExW RegEnumKeyExA RegCloseKey
def ole32 CoInitialize
clang --target=x86_64-pc-windows-msvc -O1 -Wall -Wextra -Wno-pragma-pack -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -D_WIN32_WINNT=0x0a00 -D_CRTIMP= \
  -isystem "$WINE_INCLUDE" -isystem "$WINE_INCLUDE/msvcrt" -c asio.c -o "$T/asio.obj"
lld-link /nologo /subsystem:windows,6.0 /entry:entry /nodefaultlib /Brepro "/out:asio.exe" "$T/asio.obj" $libs
echo "built asio.exe"
