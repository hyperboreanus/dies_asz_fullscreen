#!/bin/sh
# Builds build/malie_patcher.exe. Needs clang, lld-link, llvm-dlltool, llvm-rc.
set -eu
cd "$(dirname "$0")"
mkdir -p build

implib() {
    name=$1; shift
    { echo "LIBRARY $name.dll"; echo EXPORTS; printf '%s\n' "$@"; } > build/$name.def
    llvm-dlltool -m i386 -k -d build/$name.def -l build/$name.lib
}
implib kernel32 CreateFileW@28 ReadFile@20 WriteFile@20 GetFileSize@8 CloseHandle@4 \
    VirtualAlloc@16 CopyFileW@12 MoveFileExW@12 DeleteFileW@4 GetFileAttributesW@4 \
    GetModuleFileNameW@12 GetLastError@0 GetCommandLineW@0 ExitProcess@4
implib user32 MessageBoxW@16
implib shell32 CommandLineToArgvW@8
implib comdlg32 GetOpenFileNameW@4

(cd src && llvm-rc /FO ../build/app.res app.rc)
clang --target=i686-pc-windows-msvc -O1 -Wall -ffreestanding -fno-builtin \
    -fshort-wchar -mno-stack-arg-probe -fno-stack-protector \
    -c src/main.c -o build/main.obj
lld-link /subsystem:windows,6.0 /entry:start /nodefaultlib /safeseh:no \
    /dynamicbase /nxcompat /out:build/malie_patcher.exe \
    build/main.obj build/app.res build/kernel32.lib build/user32.lib \
    build/shell32.lib build/comdlg32.lib
echo "Built build/malie_patcher.exe"
