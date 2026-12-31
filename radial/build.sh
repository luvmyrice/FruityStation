#!/bin/sh
# Same tools as probe/build.sh. art.h is made by bake_art.py and kept in the project.
set -eu
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
def() { lib=$1; shift; { echo "LIBRARY $lib.dll"; echo EXPORTS; printf '%s\n' "$@"; } > "$T/$lib.def"; llvm-dlltool -m i386:x86-64 -d "$T/$lib.def" -l "$T/$lib.lib"; }
def kernel32 ExitProcess QueryPerformanceCounter QueryPerformanceFrequency GetModuleFileNameW GetModuleHandleW LoadLibraryW GetProcAddress CreateFileW ReadFile WriteFile \
  CloseHandle OpenProcess QueryFullProcessImageNameW
def user32 RegisterClassW DefWindowProcW CreateWindowExW ShowWindow SetWindowPos UpdateLayeredWindow SetTimer GetMessageW DispatchMessageW GetForegroundWindow \
  GetWindowThreadProcessId GetWindowRect EnumWindows EnumChildWindows IsWindowVisible GetClassNameA GetCursorPos GetSystemMetrics SendInput MapVirtualKeyW GetAsyncKeyState SetWindowsHookExW CallNextHookEx
def gdi32 CreateCompatibleDC SelectObject CreateDIBSection
def winmm joyGetNumDevs joyGetPosEx
clang --target=x86_64-pc-windows-msvc -O2 -Wall -Wextra -ffreestanding -fno-builtin -fno-math-errno -fno-stack-protector -mno-stack-arg-probe -c radial.c -o "$T/r.obj"
lld-link /nologo /subsystem:windows,6.0 /entry:entry /nodefaultlib /Brepro /out:fruitystation-radial.exe "$T/r.obj" "$T/kernel32.lib" "$T/user32.lib" "$T/gdi32.lib" "$T/winmm.lib"
echo built fruitystation-radial.exe
