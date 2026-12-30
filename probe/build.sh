#!/bin/sh
# Needs clang, lld-link and llvm-dlltool. On a Mac: brew install llvm lld
# then: PATH="$(brew --prefix llvm)/bin:$(brew --prefix lld)/bin:$PATH" sh probe/build.sh
set -eu
cd "$(dirname "$0")"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
def() { lib=$1; shift; { echo "LIBRARY $lib.dll"; echo EXPORTS; printf '%s\n' "$@"; } > "$T/$lib.def"
        llvm-dlltool -m i386:x86-64 -d "$T/$lib.def" -l "$T/$lib.lib"; }
def kernel32 QueryPerformanceCounter QueryPerformanceFrequency ExitProcess Sleep GetLastError GetModuleHandleW GetModuleFileNameW \
  GetCommandLineW LoadLibraryW CreateFileW WriteFile ReadFile FlushFileBuffers CloseHandle DeleteFileW GetFileAttributesW GetSystemInfo \
  GlobalMemoryStatusEx CreateThread SetThreadPriority GetCurrentThread CreateEventW WaitForSingleObject GetExitCodeProcess CreateProcessW
def user32 RegisterClassW DefWindowProcW CreateWindowExW SetLayeredWindowAttributes PostMessageW DestroyWindow InvalidateRect PostQuitMessage \
  GetMessageW TranslateMessage DispatchMessageW BeginPaint EndPaint FillRect GetClientRect LoadCursorW wsprintfW
def gdi32 GetStockObject TextOutW SetTextColor SetBkMode CreateSolidBrush
def advapi32 RegCreateKeyExW RegSetValueExW RegQueryValueExW RegCloseKey
def winmm waveOutGetNumDevs waveInGetNumDevs midiInGetNumDevs midiOutGetNumDevs timeBeginPeriod timeEndPeriod waveOutOpen waveOutClose \
  waveOutReset waveOutPrepareHeader waveOutUnprepareHeader waveOutWrite
clang --target=x86_64-pc-windows-msvc -O1 -Wall -Wextra -ffreestanding -fno-builtin -fno-stack-protector -c probe.c -o "$T/probe.obj"
lld-link /nologo /subsystem:windows,6.0 /entry:entry /nodefaultlib /Brepro /out:fruitystation-probe.exe "$T/probe.obj" \
  "$T/kernel32.lib" "$T/user32.lib" "$T/gdi32.lib" "$T/advapi32.lib" "$T/winmm.lib"
echo built fruitystation-probe.exe
