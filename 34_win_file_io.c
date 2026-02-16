/*
 * 34_win_file_io.c - Windows File I/O
 *
 * Topics covered:
 *   - CreateFile / ReadFile / WriteFile / CloseHandle
 *   - File attributes and metadata
 *   - Directory operations (FindFirstFile / FindNextFile)
 *   - Memory-mapped files on Windows (CreateFileMapping / MapViewOfFile)
 *   - Overlapped (asynchronous) I/O basics
 *   - Differences from POSIX file I/O
 *
 * Compile (MSVC):  cl /W4 34_win_file_io.c
 * Compile (MinGW): gcc -Wall -o 34_win_file_io 34_win_file_io.c
 * Platform: Windows only
 */

#ifdef _WIN32

#include <windows.h>
#include <stdio.h>

/*
 * ─── Windows File I/O vs POSIX ───────────────────────────────────────────
 *
 * POSIX:   open() returns int fd,  read()/write() with fd,  close(fd)
 * Windows: CreateFile() returns HANDLE, ReadFile()/WriteFile(), CloseHandle()
 *
 * Windows file handles are kernel objects (HANDLE), not simple integers.
 * CreateFile is far more powerful than open():
 *   - Sharing modes (concurrent access control)
 *   - Security descriptors
 *   - Overlapped (async) I/O
 *   - Template files
 */

void demo_file_io(void)
{
    printf("--- CreateFile / ReadFile / WriteFile ---\n");

    const char *path = "demo_winfile.txt";

    /*
     * CreateFileA(
     *   lpFileName,          // File path
     *   dwDesiredAccess,     // GENERIC_READ, GENERIC_WRITE, or both
     *   dwShareMode,         // FILE_SHARE_READ, FILE_SHARE_WRITE, 0 = exclusive
     *   lpSecurityAttributes,// NULL for default
     *   dwCreationDisposition,// CREATE_NEW, CREATE_ALWAYS, OPEN_EXISTING,
     *                        // OPEN_ALWAYS, TRUNCATE_EXISTING
     *   dwFlagsAndAttributes,// FILE_ATTRIBUTE_NORMAL, FILE_FLAG_OVERLAPPED, etc.
     *   hTemplateFile        // NULL
     * )
     */
    HANDLE hFile = CreateFileA(
        path,
        GENERIC_WRITE,
        0,                    /* Exclusive access */
        NULL,
        CREATE_ALWAYS,        /* Create new or overwrite existing */
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        printf("  CreateFile failed: %lu\n", GetLastError());
        return;
    }

    /* WriteFile writes raw bytes */
    const char *data = "Hello from Windows File I/O!\r\nLine 2\r\nLine 3\r\n";
    DWORD bytes_written;
    BOOL ok = WriteFile(hFile, data, (DWORD)strlen(data), &bytes_written, NULL);
    printf("  WriteFile: %s (%lu bytes written)\n", ok ? "OK" : "FAILED", bytes_written);

    CloseHandle(hFile);

    /* Read it back */
    hFile = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        printf("  Open for read failed: %lu\n", GetLastError());
        return;
    }

    /* Get file size */
    LARGE_INTEGER file_size;
    GetFileSizeEx(hFile, &file_size);
    printf("  File size: %lld bytes\n", file_size.QuadPart);

    char buf[256];
    DWORD bytes_read;
    ReadFile(hFile, buf, sizeof(buf) - 1, &bytes_read, NULL);
    buf[bytes_read] = '\0';
    printf("  ReadFile (%lu bytes): %s", bytes_read, buf);

    CloseHandle(hFile);

    /* Get file attributes */
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (GetFileAttributesExA(path, GetFileExInfoStandard, &fad)) {
        printf("  Attributes: 0x%lX", fad.dwFileAttributes);
        if (fad.dwFileAttributes & FILE_ATTRIBUTE_READONLY) printf(" READONLY");
        if (fad.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)   printf(" HIDDEN");
        if (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) printf(" DIRECTORY");
        printf("\n");

        /* Convert FILETIME to readable format */
        SYSTEMTIME st;
        FileTimeToSystemTime(&fad.ftLastWriteTime, &st);
        printf("  Modified: %04d-%02d-%02d %02d:%02d:%02d\n",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    }

    DeleteFileA(path);  /* Clean up */
    printf("\n");
}

void demo_directory(void)
{
    printf("--- Directory Listing (FindFirstFile/FindNextFile) ---\n");

    /*
     * FindFirstFile/FindNextFile is the Windows equivalent of opendir/readdir.
     * The search pattern supports wildcards: * and ?
     */
    WIN32_FIND_DATAA ffd;
    HANDLE hFind = FindFirstFileA("C:\\Windows\\*.exe", &ffd);

    if (hFind == INVALID_HANDLE_VALUE) {
        printf("  FindFirstFile failed: %lu\n", GetLastError());
        return;
    }

    printf("  First 10 .exe files in C:\\Windows:\n");
    int count = 0;
    do {
        const char *type = (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                           ? "DIR " : "FILE";
        LARGE_INTEGER size;
        size.HighPart = ffd.nFileSizeHigh;
        size.LowPart = ffd.nFileSizeLow;
        printf("    [%s] %-30s (%lld bytes)\n", type, ffd.cFileName, size.QuadPart);
        count++;
    } while (FindNextFileA(hFind, &ffd) && count < 10);

    FindClose(hFind);
    printf("\n");
}

void demo_mmap_windows(void)
{
    printf("--- Memory-Mapped Files (Windows) ---\n");

    /*
     * Windows memory-mapped files use two steps:
     *   1. CreateFileMapping() - creates a mapping object
     *   2. MapViewOfFile()     - maps it into the process address space
     *
     * Equivalent to POSIX mmap().
     */
    const char *path = "demo_mmap_win.txt";

    /* Create and write a file */
    HANDLE hFile = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return;

    const char *content = "Memory-mapped file content on Windows!";
    DWORD written;
    WriteFile(hFile, content, (DWORD)strlen(content), &written, NULL);

    /* Create file mapping */
    HANDLE hMapping = CreateFileMappingA(
        hFile,
        NULL,              /* Default security */
        PAGE_READWRITE,    /* Protection */
        0, 0,              /* Maximum size (0 = file size) */
        NULL               /* Name (NULL = anonymous) */
    );

    if (!hMapping) {
        printf("  CreateFileMapping failed: %lu\n", GetLastError());
        CloseHandle(hFile);
        DeleteFileA(path);
        return;
    }

    /* Map view into memory */
    char *mapped = (char *)MapViewOfFile(
        hMapping,
        FILE_MAP_ALL_ACCESS,  /* Read + write */
        0, 0,                 /* Offset */
        0                     /* Size (0 = entire file) */
    );

    if (mapped) {
        printf("  Mapped content: %s\n", mapped);

        /* Modify through the mapping */
        memcpy(mapped, "MODIFIED", 8);
        FlushViewOfFile(mapped, 0);  /* Equivalent to msync() */
        printf("  After modification: %s\n", mapped);

        UnmapViewOfFile(mapped);
    }

    CloseHandle(hMapping);
    CloseHandle(hFile);
    DeleteFileA(path);
    printf("\n");
}

int main(void)
{
    printf("=== 34: Windows File I/O ===\n\n");

    demo_file_io();
    demo_directory();
    demo_mmap_windows();

    printf("--- Windows vs POSIX File I/O ---\n");
    printf("  ┌──────────────────┬────────────────────┬──────────────────┐\n");
    printf("  │ Operation        │ Windows            │ POSIX            │\n");
    printf("  ├──────────────────┼────────────────────┼──────────────────┤\n");
    printf("  │ Open             │ CreateFile()       │ open()           │\n");
    printf("  │ Read             │ ReadFile()         │ read()           │\n");
    printf("  │ Write            │ WriteFile()        │ write()          │\n");
    printf("  │ Close            │ CloseHandle()      │ close()          │\n");
    printf("  │ Seek             │ SetFilePointerEx() │ lseek()          │\n");
    printf("  │ File size        │ GetFileSizeEx()    │ fstat()          │\n");
    printf("  │ Delete           │ DeleteFile()       │ unlink()         │\n");
    printf("  │ List dir         │ FindFirstFile()    │ opendir/readdir  │\n");
    printf("  │ mmap             │ CreateFileMapping  │ mmap()           │\n");
    printf("  │ Async I/O        │ Overlapped/IOCP    │ aio_read/epoll   │\n");
    printf("  └──────────────────┴────────────────────┴──────────────────┘\n");

    printf("\n");
    return 0;
}

#else

#include <stdio.h>
int main(void)
{
    printf("=== 34: Windows File I/O ===\n\n");
    printf("This file is a Windows File I/O reference. Compile on Windows.\n\n");
    printf("Key Windows file APIs:\n");
    printf("  CreateFile():        Open/create files (returns HANDLE)\n");
    printf("  ReadFile/WriteFile:  Read/write data\n");
    printf("  CloseHandle():       Close the file handle\n");
    printf("  GetFileSizeEx():     Get file size as 64-bit integer\n");
    printf("  FindFirstFile():     Start directory enumeration\n");
    printf("  CreateFileMapping(): Create memory-mapped file\n");
    printf("  MapViewOfFile():     Map file into address space\n");
    printf("\n");
    return 0;
}

#endif
