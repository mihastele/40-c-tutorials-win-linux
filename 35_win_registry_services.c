/*
 * 35_win_registry_services.c - Windows Registry and Services
 *
 * Topics covered:
 *   - Registry structure (hives, keys, values)
 *   - Reading and writing registry values
 *   - Enumerating registry keys
 *   - Windows services overview
 *   - DLL basics (LoadLibrary / GetProcAddress)
 *
 * Compile (MSVC):  cl /W4 35_win_registry_services.c advapi32.lib
 * Compile (MinGW): gcc -Wall -o 35_win_registry_services 35_win_registry_services.c -ladvapi32
 * Platform: Windows only
 */

#ifdef _WIN32

#include <windows.h>
#include <stdio.h>

/*
 * ─── Windows Registry ────────────────────────────────────────────────────
 *
 * The registry is a hierarchical database that stores configuration data.
 *
 * Structure:
 *   Hive (root key) -> Key -> Subkey -> Value
 *
 * Root hives:
 *   HKEY_LOCAL_MACHINE (HKLM) - System-wide settings
 *   HKEY_CURRENT_USER  (HKCU) - Per-user settings
 *   HKEY_CLASSES_ROOT  (HKCR) - File associations, COM objects
 *   HKEY_USERS         (HKU)  - All user profiles
 *   HKEY_CURRENT_CONFIG(HKCC) - Current hardware profile
 *
 * Value types:
 *   REG_SZ        - String
 *   REG_DWORD     - 32-bit integer
 *   REG_QWORD     - 64-bit integer
 *   REG_BINARY    - Raw binary data
 *   REG_MULTI_SZ  - Array of strings
 *   REG_EXPAND_SZ - String with environment variable references
 */

void demo_registry_read(void)
{
    printf("--- Registry Read ---\n");

    HKEY hKey;
    LONG result;

    /* Open a registry key for reading */
    result = RegOpenKeyExA(
        HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        0,
        KEY_READ,
        &hKey
    );

    if (result != ERROR_SUCCESS) {
        printf("  RegOpenKeyEx failed: %ld\n", result);
        return;
    }

    /* Read a string value */
    char product_name[256];
    DWORD size = sizeof(product_name);
    DWORD type;

    result = RegQueryValueExA(hKey, "ProductName", NULL, &type,
                              (LPBYTE)product_name, &size);
    if (result == ERROR_SUCCESS && type == REG_SZ) {
        printf("  ProductName: %s\n", product_name);
    }

    /* Read the build number */
    char build[64];
    size = sizeof(build);
    result = RegQueryValueExA(hKey, "CurrentBuild", NULL, &type,
                              (LPBYTE)build, &size);
    if (result == ERROR_SUCCESS) {
        printf("  CurrentBuild: %s\n", build);
    }

    RegCloseKey(hKey);
    printf("\n");
}

void demo_registry_write(void)
{
    printf("--- Registry Write ---\n");

    HKEY hKey;
    DWORD disposition;

    /*
     * RegCreateKeyEx creates a key if it doesn't exist, or opens it if it does.
     * disposition tells you which happened: REG_CREATED_NEW_KEY or REG_OPENED_EXISTING_KEY
     */
    LONG result = RegCreateKeyExA(
        HKEY_CURRENT_USER,
        "SOFTWARE\\CLearnDemo",
        0, NULL,
        REG_OPTION_NON_VOLATILE,  /* Persists across reboots */
        KEY_ALL_ACCESS,
        NULL,
        &hKey,
        &disposition
    );

    if (result != ERROR_SUCCESS) {
        printf("  RegCreateKeyEx failed: %ld\n", result);
        return;
    }

    printf("  Key %s\n",
           disposition == REG_CREATED_NEW_KEY ? "created" : "already existed");

    /* Write a string value */
    const char *str_val = "Hello from C!";
    RegSetValueExA(hKey, "Greeting", 0, REG_SZ,
                   (const BYTE *)str_val, (DWORD)strlen(str_val) + 1);

    /* Write a DWORD value */
    DWORD dw_val = 42;
    RegSetValueExA(hKey, "MagicNumber", 0, REG_DWORD,
                   (const BYTE *)&dw_val, sizeof(dw_val));

    printf("  Wrote 'Greeting' = \"%s\"\n", str_val);
    printf("  Wrote 'MagicNumber' = %lu\n", dw_val);

    /* Read it back to verify */
    char read_buf[256];
    DWORD read_size = sizeof(read_buf);
    DWORD read_type;
    RegQueryValueExA(hKey, "Greeting", NULL, &read_type,
                     (LPBYTE)read_buf, &read_size);
    printf("  Read back: \"%s\"\n", read_buf);

    RegCloseKey(hKey);

    /* Clean up: delete the demo key */
    RegDeleteKeyA(HKEY_CURRENT_USER, "SOFTWARE\\CLearnDemo");
    printf("  Cleaned up demo key\n\n");
}

void demo_registry_enumerate(void)
{
    printf("--- Registry Enumeration ---\n");

    HKEY hKey;
    LONG result = RegOpenKeyExA(
        HKEY_CURRENT_USER, "SOFTWARE", 0, KEY_READ, &hKey
    );

    if (result != ERROR_SUCCESS) {
        printf("  RegOpenKeyEx failed: %ld\n", result);
        return;
    }

    printf("  First 10 subkeys of HKCU\\SOFTWARE:\n");
    char name[256];
    DWORD name_size;

    for (DWORD i = 0; i < 10; i++) {
        name_size = sizeof(name);
        result = RegEnumKeyExA(hKey, i, name, &name_size, NULL, NULL, NULL, NULL);
        if (result != ERROR_SUCCESS) break;
        printf("    [%lu] %s\n", i, name);
    }

    RegCloseKey(hKey);
    printf("\n");
}

void demo_dll_loading(void)
{
    printf("--- DLL Loading (LoadLibrary/GetProcAddress) ---\n");

    /*
     * Windows equivalent of dlopen/dlsym/dlclose:
     *   LoadLibrary()    -> dlopen()
     *   GetProcAddress() -> dlsym()
     *   FreeLibrary()    -> dlclose()
     */
    HMODULE hLib = LoadLibraryA("user32.dll");
    if (!hLib) {
        printf("  LoadLibrary failed: %lu\n", GetLastError());
        return;
    }

    printf("  Loaded user32.dll at %p\n", (void *)hLib);

    /* Look up MessageBoxA */
    typedef int (WINAPI *MessageBoxFunc)(HWND, LPCSTR, LPCSTR, UINT);
    MessageBoxFunc pMsgBox = (MessageBoxFunc)GetProcAddress(hLib, "MessageBoxA");

    if (pMsgBox) {
        printf("  Found MessageBoxA at %p\n", (void *)pMsgBox);
        /* Uncomment to actually show a message box: */
        /* pMsgBox(NULL, "Loaded dynamically!", "DLL Demo", MB_OK); */
    } else {
        printf("  GetProcAddress failed: %lu\n", GetLastError());
    }

    FreeLibrary(hLib);
    printf("\n");
}

int main(void)
{
    printf("=== 35: Windows Registry & Services ===\n\n");

    demo_registry_read();
    demo_registry_enumerate();
    demo_registry_write();
    demo_dll_loading();

    printf("--- Windows Services Overview ---\n");
    printf("  Services are long-running background processes managed by the SCM.\n");
    printf("  Key APIs:\n");
    printf("    OpenSCManager()    - Connect to Service Control Manager\n");
    printf("    CreateService()    - Register a new service\n");
    printf("    StartService()     - Start a service\n");
    printf("    ControlService()   - Send control codes (stop, pause, etc.)\n");
    printf("    DeleteService()    - Unregister a service\n");
    printf("  A service must implement ServiceMain() and a control handler.\n");

    printf("\n");
    return 0;
}

#else

#include <stdio.h>
int main(void)
{
    printf("=== 35: Windows Registry & Services ===\n\n");
    printf("This file is a Windows Registry/Services reference. Compile on Windows.\n\n");
    printf("Registry APIs: RegOpenKeyEx, RegQueryValueEx, RegSetValueEx,\n");
    printf("  RegCreateKeyEx, RegDeleteKey, RegEnumKeyEx, RegCloseKey\n\n");
    printf("DLL Loading: LoadLibrary (=dlopen), GetProcAddress (=dlsym),\n");
    printf("  FreeLibrary (=dlclose)\n\n");
    printf("Service APIs: OpenSCManager, CreateService, StartService,\n");
    printf("  ControlService, DeleteService\n");
    printf("\n");
    return 0;
}

#endif
