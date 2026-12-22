/* Malie display patcher: Win32 front end. Built without a C runtime. */
#include "core.h"
#include "win32.h"

#define TITLE L"Malie display patcher"

static wc path[1024], tmp[1040], bak[1040];

static unsigned len(const wc *s)
{
    unsigned n = 0;
    while (s[n]) n++;
    return n;
}

/* dst = a + b */
static void cat(wc *dst, const wc *a, const wc *b)
{
    while (*a) *dst++ = *a++;
    while (*b) *dst++ = *b++;
    *dst = 0;
}

static int msg(const wc *text, unsigned flags)
{
    return MessageBoxW(0, text, TITLE, flags);
}

static void die(const wc *text)
{
    msg(text, 0x10); /* MB_ICONERROR */
    ExitProcess(1);
}

static void write_failed(void)
{
    if (GetLastError() == 5) /* ERROR_ACCESS_DENIED */
        die(L"Access denied. Nothing was changed.\n\nClose the game. If it is installed "
            L"under Program Files, copy the whole game folder somewhere you own "
            L"(e.g. Documents or D:\\Games) and patch that copy.");
    die(L"Could not write the file. Nothing was changed.\n\n"
        L"Close the game and check free disk space.");
}

/* Target: command line argument, else malie.exe beside us, else ask. */
static void find_target(void)
{
    int argc = 0, i, cut = 0;
    wc **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    OPENFILENAMEW dialog;
    unsigned char *raw = (unsigned char *)&dialog;
    unsigned k;

    if (argv && argc > 1) {
        if (len(argv[1]) >= 1024)
            die(L"Path is too long.");
        cat(path, argv[1], L"");
        return;
    }

    k = GetModuleFileNameW(0, path, 1000);
    if (!k || k >= 1000)
        path[0] = 0;
    for (i = 0; path[i]; i++)
        if (path[i] == '\\')
            cut = i + 1;
    cat(path + cut, L"malie.exe", L"");
    if (GetFileAttributesW(path) != 0xFFFFFFFFu)
        return;

    for (k = 0; k < sizeof dialog; k++)
        raw[k] = 0;
    path[0] = 0;
    dialog.size = sizeof dialog;
    dialog.filter = L"Programs (*.exe)\0*.exe\0All files\0*.*\0";
    dialog.file = path;
    dialog.max_file = 1024;
    dialog.title = L"Select malie.exe";
    dialog.flags = 0x1000 | 0x800 | 8; /* file and path must exist, keep cwd */
    if (!GetOpenFileNameW(&dialog))
        ExitProcess(0);
}

void start(void)
{
    HANDLE h;
    DWORD size, n;
    unsigned char *file;
    int st, apply;

    find_target();

    h = CreateFileW(path, 0x80000000u /* read */, 1, 0, 3 /* open existing */, 0x80, 0);
    if (h == (HANDLE)-1)
        die(L"Could not open the file.");
    size = GetFileSize(h, 0);
    if (size < 0x1000 || size > 0x4000000)
        die(L"This is not the expected malie.exe.");
    file = VirtualAlloc(0, size, 0x3000 /* commit | reserve */, 4 /* read-write */);
    if (!file || !ReadFile(h, file, size, &n, 0) || n != size)
        die(L"Could not read the file.");
    CloseHandle(h);

    st = state(file, size);
    if (st == ST_UNKNOWN)
        die(L"This malie.exe does not match the version the patch was made for. "
            L"Nothing was changed.");
    apply = st == ST_ORIGINAL;

    /* 0x24: Yes/No with a question icon; 6: IDYES */
    if (msg(apply ? L"Apply the display patch to this game?\n\nA backup (.bak) will be kept."
                  : L"This game is already patched.\n\nRemove the patch?", 0x24) != 6)
        ExitProcess(0);
    if (len(path) > 1000)
        die(L"Path is too long.");

    if (apply) {
        cat(bak, path, L".bak");
        /* Never overwrite an existing backup (80: ERROR_FILE_EXISTS). */
        if (!CopyFileW(path, bak, 1) && GetLastError() != 80)
            write_failed();
    }
    transform(file, size, apply);

    /* Write a temporary file first, then swap it into place. */
    cat(tmp, path, L".tmp");
    h = CreateFileW(tmp, 0x40000000u /* write */, 0, 0, 1 /* create new */, 0x80, 0);
    if (h == (HANDLE)-1)
        write_failed();
    if (!WriteFile(h, file, size, &n, 0) || n != size) {
        CloseHandle(h);
        DeleteFileW(tmp);
        write_failed();
    }
    CloseHandle(h);
    if (!MoveFileExW(tmp, path, 1 | 8 /* replace, write through */)) {
        DWORD error = GetLastError();
        DeleteFileW(tmp);
        if (error == 5 || error == 32)
            die(L"The file is in use or protected. Close the game and try again. "
                L"Nothing was changed.");
        die(L"Could not replace the file. Nothing was changed.");
    }

    msg(apply ? L"Patched. Start the game as usual." : L"Patch removed.", 0x40);
    ExitProcess(0);
}
