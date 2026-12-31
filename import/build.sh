#!/bin/sh
# Same tools as probe/build.sh
set -eu
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
def() { lib=$1; shift; { echo "LIBRARY $lib.dll"; echo EXPORTS; printf '%s\n' "$@"; } > "$T/$lib.def"; llvm-dlltool -m i386:x86-64 -d "$T/$lib.def" -l "$T/$lib.lib"; }
def kernel32 ExitProcess GetModuleFileNameW GetCommandLineW GetFileAttributesW CreateFileW CopyFileW CreateDirectoryW ReadFile WriteFile CloseHandle
def advapi32 RegCreateKeyExW RegSetValueExW RegCloseKey RegFlushKey
def user32 MessageBoxW
clang --target=x86_64-pc-windows-msvc -O1 -Wall -Wextra -ffreestanding -fno-builtin -fno-stack-protector -c setup.c -o "$T/s.obj"
lld-link /nologo /subsystem:windows,6.0 /entry:entry /nodefaultlib /Brepro /out:fruitystation-setup.exe "$T/s.obj" "$T/kernel32.lib" "$T/advapi32.lib" "$T/user32.lib"
echo built fruitystation-setup.exe
