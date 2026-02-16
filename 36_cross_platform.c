/*
 * 36_cross_platform.c - Cross-Platform C Programming
 *
 * Topics covered:
 *   - Platform detection with preprocessor macros
 *   - Abstracting OS-specific APIs behind a common interface
 *   - Cross-platform threading (pthreads vs Windows threads)
 *   - Cross-platform sockets
 *   - Cross-platform file paths and directory operations
 *   - Portable integer types (stdint.h)
 *   - Endianness handling
 *
 * Compile (Linux): gcc -Wall -Wextra -pthread -o 36_cross_platform 36_cross_platform.c
 * Compile (Win):   cl /W4 36_cross_platform.c ws2_32.lib
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/* ═══════════════════════════════════════════════════════════════════════════
 * PLATFORM DETECTION
 * ═══════════════════════════════════════════════════════════════════════════ */

/*
 * Standard platform detection macros:
 *   _WIN32       - Windows (32-bit and 64-bit)
 *   _WIN64       - Windows 64-bit
 *   __linux__    - Linux
 *   __APPLE__    - macOS / iOS
 *   __FreeBSD__  - FreeBSD
 *   __unix__     - Any Unix-like system
 *   __ANDROID__  - Android
 *
 * Compiler detection:
 *   __GNUC__     - GCC (also defined by Clang)
 *   __clang__    - Clang
 *   _MSC_VER     - Microsoft Visual C++
 *   __MINGW32__  - MinGW
 */

#if defined(_WIN32)
    #define PLATFORM_NAME "Windows"
    #define PLATFORM_WINDOWS 1
    #include <windows.h>
    #include <winsock2.h>
    #include <ws2tcpip.h>
#elif defined(__linux__)
    #define PLATFORM_NAME "Linux"
    #define PLATFORM_LINUX 1
    #include <unistd.h>
    #include <pthread.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <sys/stat.h>
    #include <dirent.h>
    #include <dlfcn.h>
    #include <time.h>
#elif defined(__APPLE__)
    #define PLATFORM_NAME "macOS"
    #define PLATFORM_MACOS 1
    #include <unistd.h>
    #include <pthread.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
#else
    #define PLATFORM_NAME "Unknown"
#endif

/* ═══════════════════════════════════════════════════════════════════════════
 * CROSS-PLATFORM THREADING ABSTRACTION
 * ═══════════════════════════════════════════════════════════════════════════ */

typedef void *(*ThreadFunc)(void *arg);

typedef struct {
#ifdef PLATFORM_WINDOWS
    HANDLE handle;
    DWORD id;
#else
    pthread_t handle;
#endif
} Thread;

typedef struct {
#ifdef PLATFORM_WINDOWS
    CRITICAL_SECTION cs;
#else
    pthread_mutex_t mutex;
#endif
} Mutex;

/* Thread creation */
#ifdef PLATFORM_WINDOWS
typedef struct {
    ThreadFunc func;
    void *arg;
} WinThreadWrapper;

static DWORD WINAPI win_thread_entry(LPVOID param)
{
    WinThreadWrapper *w = (WinThreadWrapper *)param;
    w->func(w->arg);
    free(w);
    return 0;
}
#endif

bool thread_create(Thread *t, ThreadFunc func, void *arg)
{
#ifdef PLATFORM_WINDOWS
    WinThreadWrapper *w = malloc(sizeof(WinThreadWrapper));
    if (!w) return false;
    w->func = func;
    w->arg = arg;
    t->handle = CreateThread(NULL, 0, win_thread_entry, w, 0, &t->id);
    return t->handle != NULL;
#else
    return pthread_create(&t->handle, NULL, func, arg) == 0;
#endif
}

void thread_join(Thread *t)
{
#ifdef PLATFORM_WINDOWS
    WaitForSingleObject(t->handle, INFINITE);
    CloseHandle(t->handle);
#else
    pthread_join(t->handle, NULL);
#endif
}

void mutex_init(Mutex *m)
{
#ifdef PLATFORM_WINDOWS
    InitializeCriticalSection(&m->cs);
#else
    pthread_mutex_init(&m->mutex, NULL);
#endif
}

void mutex_lock(Mutex *m)
{
#ifdef PLATFORM_WINDOWS
    EnterCriticalSection(&m->cs);
#else
    pthread_mutex_lock(&m->mutex);
#endif
}

void mutex_unlock(Mutex *m)
{
#ifdef PLATFORM_WINDOWS
    LeaveCriticalSection(&m->cs);
#else
    pthread_mutex_unlock(&m->mutex);
#endif
}

void mutex_destroy(Mutex *m)
{
#ifdef PLATFORM_WINDOWS
    DeleteCriticalSection(&m->cs);
#else
    pthread_mutex_destroy(&m->mutex);
#endif
}

/* ═══════════════════════════════════════════════════════════════════════════
 * CROSS-PLATFORM SLEEP
 * ═══════════════════════════════════════════════════════════════════════════ */

void cross_sleep_ms(int milliseconds)
{
#ifdef PLATFORM_WINDOWS
    Sleep(milliseconds);
#else
    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000L;
    nanosleep(&ts, NULL);
#endif
}

/* ═══════════════════════════════════════════════════════════════════════════
 * CROSS-PLATFORM FILE PATHS
 * ═══════════════════════════════════════════════════════════════════════════ */

#ifdef PLATFORM_WINDOWS
    #define PATH_SEPARATOR '\\'
    #define PATH_SEPARATOR_STR "\\"
#else
    #define PATH_SEPARATOR '/'
    #define PATH_SEPARATOR_STR "/"
#endif

/* Join two path components */
void path_join(char *dest, size_t dest_size, const char *dir, const char *file)
{
    snprintf(dest, dest_size, "%s%c%s", dir, PATH_SEPARATOR, file);
}

/* Check if a file exists */
bool file_exists(const char *path)
{
#ifdef PLATFORM_WINDOWS
    DWORD attrs = GetFileAttributesA(path);
    return attrs != INVALID_FILE_ATTRIBUTES;
#else
    struct stat st;
    return stat(path, &st) == 0;
#endif
}

/* ═══════════════════════════════════════════════════════════════════════════
 * CROSS-PLATFORM DYNAMIC LIBRARY LOADING
 * ═══════════════════════════════════════════════════════════════════════════ */

typedef struct {
    void *handle;
} DynLib;

bool dynlib_open(DynLib *lib, const char *path)
{
#ifdef PLATFORM_WINDOWS
    lib->handle = (void *)LoadLibraryA(path);
#else
    lib->handle = dlopen(path, RTLD_LAZY);
#endif
    return lib->handle != NULL;
}

void *dynlib_symbol(DynLib *lib, const char *name)
{
#ifdef PLATFORM_WINDOWS
    return (void *)GetProcAddress((HMODULE)lib->handle, name);
#else
    return dlsym(lib->handle, name);
#endif
}

void dynlib_close(DynLib *lib)
{
    if (lib->handle) {
#ifdef PLATFORM_WINDOWS
        FreeLibrary((HMODULE)lib->handle);
#else
        dlclose(lib->handle);
#endif
        lib->handle = NULL;
    }
}

/* ═══════════════════════════════════════════════════════════════════════════
 * DEMONSTRATIONS
 * ═══════════════════════════════════════════════════════════════════════════ */

static int shared_counter = 0;
static Mutex counter_mutex;

void *worker_func(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < 100000; i++) {
        mutex_lock(&counter_mutex);
        shared_counter++;
        mutex_unlock(&counter_mutex);
    }
    printf("  [Thread %d] done\n", id);
    return NULL;
}

void demo_threads(void)
{
    printf("--- Cross-Platform Threading ---\n");

    mutex_init(&counter_mutex);
    shared_counter = 0;

    const int NUM = 4;
    Thread threads[4];
    int ids[] = {0, 1, 2, 3};

    for (int i = 0; i < NUM; i++) {
        thread_create(&threads[i], worker_func, &ids[i]);
    }
    for (int i = 0; i < NUM; i++) {
        thread_join(&threads[i]);
    }

    printf("  Counter: %d (expected %d)\n", shared_counter, NUM * 100000);
    mutex_destroy(&counter_mutex);
    printf("\n");
}

void demo_platform_info(void)
{
    printf("--- Platform Information ---\n");
    printf("  Platform: %s\n", PLATFORM_NAME);

#ifdef __GNUC__
    printf("  Compiler: GCC %d.%d.%d\n", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#endif
#ifdef __clang__
    printf("  Compiler: Clang %d.%d.%d\n", __clang_major__, __clang_minor__, __clang_patchlevel__);
#endif
#ifdef _MSC_VER
    printf("  Compiler: MSVC %d\n", _MSC_VER);
#endif

    printf("  sizeof(void*) = %zu (%d-bit)\n", sizeof(void *), (int)(sizeof(void *) * 8));
    printf("  sizeof(long)  = %zu\n", sizeof(long));
    printf("  sizeof(size_t)= %zu\n", sizeof(size_t));

    /* Endianness */
    uint32_t test = 0x01020304;
    uint8_t *bytes = (uint8_t *)&test;
    printf("  Byte order: %s-endian\n",
           bytes[0] == 0x01 ? "big" : "little");

    /* Path separator */
    printf("  Path separator: '%c'\n", PATH_SEPARATOR);

    /* File existence check */
#ifdef PLATFORM_LINUX
    printf("  /etc/hostname exists: %s\n",
           file_exists("/etc/hostname") ? "yes" : "no");
#endif

    printf("\n");
}

void demo_portable_types(void)
{
    printf("--- Portable Integer Types (stdint.h) ---\n");

    /*
     * Always use fixed-width types for portable code:
     *   int8_t, int16_t, int32_t, int64_t     (signed)
     *   uint8_t, uint16_t, uint32_t, uint64_t (unsigned)
     *   intptr_t, uintptr_t                    (pointer-sized integer)
     *   size_t                                 (unsigned, for sizes)
     *   ptrdiff_t                              (signed, for pointer differences)
     *
     * Avoid 'int' and 'long' when exact sizes matter:
     *   int  = at least 16 bits (usually 32)
     *   long = at least 32 bits (32 on Windows, 64 on Linux x86_64!)
     */
    printf("  int8_t:    %zu bytes\n", sizeof(int8_t));
    printf("  int16_t:   %zu bytes\n", sizeof(int16_t));
    printf("  int32_t:   %zu bytes\n", sizeof(int32_t));
    printf("  int64_t:   %zu bytes\n", sizeof(int64_t));
    printf("  intptr_t:  %zu bytes (pointer-sized)\n", sizeof(intptr_t));
    printf("  size_t:    %zu bytes\n", sizeof(size_t));

    /* Format specifiers for portable types (inttypes.h) */
    printf("\n  Portable format specifiers:\n");
    printf("    int32_t:  use PRId32  -> \"%%\" PRId32\n");
    printf("    uint64_t: use PRIu64  -> \"%%\" PRIu64\n");
    printf("    size_t:   use %%zu\n");
    printf("    ptrdiff_t: use %%td\n");

    printf("\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 36: Cross-Platform C Programming ===\n\n");

#ifdef PLATFORM_WINDOWS
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    demo_platform_info();
    demo_portable_types();
    demo_threads();

    printf("--- Cross-Platform Best Practices ---\n");
    printf("  1. Use stdint.h types for fixed-width integers\n");
    printf("  2. Abstract OS-specific APIs behind a common interface\n");
    printf("  3. Use #ifdef for platform-specific code paths\n");
    printf("  4. Test on all target platforms regularly\n");
    printf("  5. Use CMake or Meson for cross-platform build systems\n");
    printf("  6. Avoid platform-specific extensions unless abstracted\n");
    printf("  7. Be aware of long size difference (32 on Win, 64 on Linux)\n");
    printf("  8. Handle path separators (\\\\ vs /) and line endings (\\r\\n vs \\n)\n");

#ifdef PLATFORM_WINDOWS
    WSACleanup();
#endif

    printf("\n");
    return EXIT_SUCCESS;
}
