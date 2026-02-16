/*
 * 31_win_api_basics.c - Windows API Basics
 *
 * Topics covered:
 *   - Windows data types (DWORD, HANDLE, LPSTR, etc.)
 *   - Console output with WriteConsole
 *   - MessageBox for GUI dialogs
 *   - Getting system information
 *   - Error handling with GetLastError/FormatMessage
 *   - Unicode vs ANSI (TCHAR, _T(), wide strings)
 *
 * Compile (MSVC):  cl /W4 31_win_api_basics.c user32.lib kernel32.lib
 * Compile (MinGW): gcc -Wall -o 31_win_api_basics 31_win_api_basics.c -luser32 -lkernel32
 * Platform: Windows only
 *
 * NOTE: This file will NOT compile on Linux. It is provided as a reference
 * for Windows C programming. Read the comments to learn the concepts.
 */

#ifdef _WIN32  /* Only compile on Windows */

#include <windows.h>
#include <stdio.h>

/*
 * ─── Windows Data Types ──────────────────────────────────────────────────
 *
 * Windows defines many typedefs for portability and clarity:
 *
 *   BYTE      = unsigned char (8 bits)
 *   WORD      = unsigned short (16 bits)
 *   DWORD     = unsigned long (32 bits)
 *   BOOL      = int (TRUE/FALSE)
 *   HANDLE    = void* (opaque handle to a kernel object)
 *   LPSTR     = char* (long pointer to string, ANSI)
 *   LPCSTR    = const char* (long pointer to const string, ANSI)
 *   LPWSTR    = wchar_t* (long pointer to wide string, Unicode)
 *   LPCWSTR   = const wchar_t*
 *   LPTSTR    = TCHAR* (maps to LPSTR or LPWSTR depending on UNICODE define)
 *   HINSTANCE = handle to a module/DLL
 *   HWND      = handle to a window
 *   HDC       = handle to a device context
 *
 * The "LP" prefix means "Long Pointer" - a relic from 16-bit Windows.
 * Today all pointers are the same size, but the naming convention persists.
 */

/* Print the last Windows error in human-readable form */
void print_last_error(const char *context)
{
    DWORD err = GetLastError();
    if (err == 0) return;

    /*
     * FormatMessage converts an error code to a human-readable string.
     * FORMAT_MESSAGE_ALLOCATE_BUFFER: the function allocates the buffer
     * FORMAT_MESSAGE_FROM_SYSTEM: look up the error in system message table
     */
    LPSTR msg = NULL;
    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
        NULL, err, 0, (LPSTR)&msg, 0, NULL
    );

    if (msg) {
        printf("  [Error] %s: %lu - %s", context, err, msg);
        LocalFree(msg);  /* Free the buffer allocated by FormatMessage */
    }
}

void demo_console(void)
{
    printf("--- Console API ---\n");

    /*
     * Windows provides its own console API beyond standard C stdio.
     * GetStdHandle() retrieves handles to stdin, stdout, stderr.
     */
    HANDLE hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hStdout == INVALID_HANDLE_VALUE) {
        print_last_error("GetStdHandle");
        return;
    }

    /* WriteConsole writes directly to the console (bypasses C stdio buffering) */
    const char *msg = "  Hello from WriteConsoleA!\n";
    DWORD written;
    WriteConsoleA(hStdout, msg, (DWORD)strlen(msg), &written, NULL);

    /* Get console screen buffer info */
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(hStdout, &csbi)) {
        printf("  Console size: %d x %d\n",
               csbi.dwSize.X, csbi.dwSize.Y);
        printf("  Cursor position: (%d, %d)\n",
               csbi.dwCursorPosition.X, csbi.dwCursorPosition.Y);
    }

    /* Set console text color */
    SetConsoleTextAttribute(hStdout, FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    printf("  This text is bright green!\n");
    SetConsoleTextAttribute(hStdout, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    printf("  Back to normal.\n\n");
}

void demo_system_info(void)
{
    printf("--- System Information ---\n");

    /* Computer name */
    char computer_name[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD size = sizeof(computer_name);
    if (GetComputerNameA(computer_name, &size)) {
        printf("  Computer: %s\n", computer_name);
    }

    /* User name */
    char user_name[256];
    size = sizeof(user_name);
    if (GetUserNameA(user_name, &size)) {
        printf("  User: %s\n", user_name);
    }

    /* Windows directory */
    char win_dir[MAX_PATH];
    GetWindowsDirectoryA(win_dir, sizeof(win_dir));
    printf("  Windows dir: %s\n", win_dir);

    /* System directory */
    char sys_dir[MAX_PATH];
    GetSystemDirectoryA(sys_dir, sizeof(sys_dir));
    printf("  System dir: %s\n", sys_dir);

    /* System info (CPU architecture, page size, etc.) */
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    printf("  Processor architecture: ");
    switch (si.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_AMD64: printf("x64 (AMD64)\n"); break;
    case PROCESSOR_ARCHITECTURE_INTEL: printf("x86\n"); break;
    case PROCESSOR_ARCHITECTURE_ARM:   printf("ARM\n"); break;
    default: printf("Unknown (%d)\n", si.wProcessorArchitecture); break;
    }
    printf("  Number of processors: %lu\n", si.dwNumberOfProcessors);
    printf("  Page size: %lu bytes\n", si.dwPageSize);

    /* Memory info */
    MEMORYSTATUSEX mem;
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        printf("  Total RAM: %llu MB\n", mem.ullTotalPhys / (1024 * 1024));
        printf("  Available: %llu MB\n", mem.ullAvailPhys / (1024 * 1024));
        printf("  Memory load: %lu%%\n", mem.dwMemoryLoad);
    }

    /* OS version (deprecated in Win8.1+, but still informative) */
    OSVERSIONINFOA osvi;
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    #pragma warning(suppress: 4996)  /* Suppress deprecation warning */
    if (GetVersionExA(&osvi)) {
        printf("  OS Version: %lu.%lu (Build %lu)\n",
               osvi.dwMajorVersion, osvi.dwMinorVersion, osvi.dwBuildNumber);
    }

    printf("\n");
}

void demo_messagebox(void)
{
    printf("--- MessageBox ---\n");

    /*
     * MessageBox creates a modal dialog box.
     * MessageBoxA = ANSI version, MessageBoxW = Unicode version.
     *
     * Parameters:
     *   hWnd    = parent window (NULL for no parent)
     *   lpText  = message text
     *   lpCaption = title bar text
     *   uType   = button/icon combination
     *
     * Common uType flags:
     *   MB_OK, MB_OKCANCEL, MB_YESNO, MB_YESNOCANCEL
     *   MB_ICONINFORMATION, MB_ICONWARNING, MB_ICONERROR, MB_ICONQUESTION
     *
     * Returns: IDOK, IDCANCEL, IDYES, IDNO, etc.
     */
    int result = MessageBoxA(NULL,
        "This is a Windows MessageBox!\nClick OK to continue.",
        "Win API Demo",
        MB_OKCANCEL | MB_ICONINFORMATION);

    printf("  MessageBox returned: %s\n",
           result == IDOK ? "OK" : "Cancel");

    /* Yes/No dialog */
    result = MessageBoxA(NULL,
        "Do you want to continue?",
        "Question",
        MB_YESNO | MB_ICONQUESTION);

    printf("  User chose: %s\n\n", result == IDYES ? "Yes" : "No");
}

void demo_environment(void)
{
    printf("--- Environment Variables ---\n");

    /* Get an environment variable */
    char buf[1024];
    DWORD len = GetEnvironmentVariableA("PATH", buf, sizeof(buf));
    if (len > 0 && len < sizeof(buf)) {
        printf("  PATH (first 80 chars): %.80s...\n", buf);
    }

    /* Set an environment variable (process-local) */
    SetEnvironmentVariableA("MY_WIN_VAR", "Hello from Windows!");
    len = GetEnvironmentVariableA("MY_WIN_VAR", buf, sizeof(buf));
    if (len > 0) {
        printf("  MY_WIN_VAR = %s\n", buf);
    }

    /* Remove it */
    SetEnvironmentVariableA("MY_WIN_VAR", NULL);
    printf("\n");
}

int main(void)
{
    printf("=== 31: Windows API Basics ===\n\n");

    demo_console();
    demo_system_info();
    demo_environment();
    /* Uncomment to see MessageBox dialogs: */
    /* demo_messagebox(); */

    printf("--- Unicode Notes ---\n");
    printf("  Windows APIs come in two versions:\n");
    printf("    FunctionA() - ANSI (char*)\n");
    printf("    FunctionW() - Wide/Unicode (wchar_t*)\n");
    printf("  TCHAR/_T() macros switch between them based on UNICODE define.\n");
    printf("  Modern Windows code should use the W (Unicode) versions.\n");

    printf("\n");
    return 0;
}

#else /* Not Windows */

#include <stdio.h>

int main(void)
{
    printf("=== 31: Windows API Basics ===\n\n");
    printf("This file is a Windows API reference.\n");
    printf("It must be compiled on Windows with MSVC or MinGW.\n");
    printf("Read the source code comments to learn the concepts.\n\n");

    printf("--- Key Windows Concepts ---\n");
    printf("  HANDLE:  Opaque pointer to kernel objects (files, threads, etc.)\n");
    printf("  DWORD:   32-bit unsigned integer (most common Win API integer type)\n");
    printf("  LPSTR:   char* (ANSI string pointer)\n");
    printf("  LPWSTR:  wchar_t* (Unicode string pointer)\n");
    printf("  HRESULT: 32-bit error code (COM/DirectX)\n");
    printf("  GetLastError(): Retrieve the last error code for the calling thread\n");
    printf("  FormatMessage(): Convert error code to human-readable string\n");
    printf("  MessageBox(): Display a modal dialog box\n");
    printf("  GetSystemInfo(): CPU architecture, page size, processor count\n");
    printf("\n");
    return 0;
}

#endif /* _WIN32 */
