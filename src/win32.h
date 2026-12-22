/* The few Win32 declarations needed, so no Windows SDK is required. */
#ifndef WIN32_MIN_H
#define WIN32_MIN_H

#define API(ret) __declspec(dllimport) ret __stdcall

typedef void *HANDLE;
typedef unsigned short wc;
typedef unsigned long DWORD;

API(HANDLE) CreateFileW(const wc *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
API(int)    ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
API(int)    WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
API(DWORD)  GetFileSize(HANDLE, DWORD *);
API(int)    CloseHandle(HANDLE);
API(void *) VirtualAlloc(void *, DWORD, DWORD, DWORD);
API(int)    CopyFileW(const wc *, const wc *, int);
API(int)    MoveFileExW(const wc *, const wc *, DWORD);
API(int)    DeleteFileW(const wc *);
API(DWORD)  GetFileAttributesW(const wc *);
API(DWORD)  GetModuleFileNameW(HANDLE, wc *, DWORD);
API(DWORD)  GetLastError(void);
API(wc *)   GetCommandLineW(void);
API(void)   ExitProcess(unsigned);
API(int)    MessageBoxW(HANDLE, const wc *, const wc *, unsigned);
API(wc **)  CommandLineToArgvW(const wc *, int *);

typedef struct {
    DWORD size;
    HANDLE owner, instance;
    const wc *filter;
    wc *custom_filter;
    DWORD max_custom, filter_index;
    wc *file;
    DWORD max_file;
    wc *file_title;
    DWORD max_title;
    const wc *initial_dir, *title;
    DWORD flags;
    wc file_offset, ext_offset;
    const wc *def_ext;
    long cust_data;
    void *hook;
    const wc *template_name;
    void *reserved_ptr;
    DWORD reserved, flags_ex;
} OPENFILENAMEW;

API(int) GetOpenFileNameW(OPENFILENAMEW *);

#endif
