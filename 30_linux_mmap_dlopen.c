/*
 * 30_linux_mmap_dlopen.c - Memory-Mapped Files and Dynamic Loading
 *
 * Topics covered:
 *   - mmap(): mapping files into memory
 *   - Anonymous mmap for shared memory between processes
 *   - msync, munmap
 *   - dlopen/dlsym/dlclose: loading shared libraries at runtime
 *   - Building and using shared libraries (.so files)
 *
 * Compile: gcc -Wall -Wextra -o 30_linux_mmap_dlopen 30_linux_mmap_dlopen.c -ldl
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>    /* mmap, munmap, msync */
#include <sys/stat.h>
#include <sys/wait.h>
#include <dlfcn.h>       /* dlopen, dlsym, dlclose, dlerror */
#include <errno.h>

/* ─── mmap: Memory-Mapped File I/O ───────────────────────────────────────── */

void demo_mmap_file(void)
{
    printf("--- mmap: File Mapping ---\n");

    /*
     * mmap() maps a file (or device) into the process's virtual address space.
     * After mapping, you can access the file's contents through a pointer,
     * as if it were an array in memory. The kernel handles the actual I/O.
     *
     * Advantages over read/write:
     *   - No copying between kernel and user space buffers
     *   - Multiple processes can share the same mapping
     *   - Random access is natural (just use pointer arithmetic)
     *   - Lazy loading: pages are loaded on demand
     */

    /* Create a test file */
    const char *path = "/tmp/mmap_demo.txt";
    const char *content = "Hello from mmap! This file is memory-mapped.\n"
                          "Line 2: mmap is efficient for large files.\n"
                          "Line 3: The kernel handles page faults transparently.\n";

    int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) { perror("open"); return; }
    write(fd, content, strlen(content));

    /* Get file size */
    struct stat st;
    fstat(fd, &st);
    size_t file_size = st.st_size;

    /*
     * mmap(addr, length, prot, flags, fd, offset)
     *   addr   = NULL (let kernel choose the address)
     *   length = size of the mapping
     *   prot   = PROT_READ | PROT_WRITE (memory protection)
     *   flags  = MAP_SHARED (changes are written back to the file)
     *            MAP_PRIVATE (copy-on-write, changes are private)
     *   fd     = file descriptor
     *   offset = offset in the file (must be page-aligned)
     */
    char *mapped = mmap(NULL, file_size, PROT_READ | PROT_WRITE,
                        MAP_SHARED, fd, 0);
    close(fd);  /* fd can be closed after mmap */

    if (mapped == MAP_FAILED) {
        perror("mmap");
        unlink(path);
        return;
    }

    /* Read the file through the mapping */
    printf("  File contents via mmap:\n");
    printf("    %.46s...\n", mapped);  /* Print first line */

    /* Modify the file through the mapping */
    memcpy(mapped, "MODIFIED", 8);  /* Overwrites "Hello fr" with "MODIFIED" */

    /* msync: flush changes to disk */
    msync(mapped, file_size, MS_SYNC);
    printf("  Modified first 8 bytes to \"MODIFIED\"\n");

    /* Verify by reading the file normally */
    fd = open(path, O_RDONLY);
    if (fd >= 0) {
        char buf[64];
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        buf[n] = '\0';
        printf("  Verified via read(): %.46s...\n", buf);
        close(fd);
    }

    /* Unmap when done */
    munmap(mapped, file_size);
    unlink(path);
    printf("\n");
}

/* ─── mmap: Anonymous Shared Memory ───────────────────────────────────────── */

void demo_mmap_anonymous(void)
{
    printf("--- mmap: Anonymous Shared Memory ---\n");

    /*
     * MAP_ANONYMOUS creates a mapping not backed by any file.
     * Combined with MAP_SHARED, it creates shared memory between
     * parent and child processes (after fork).
     */
    size_t size = sizeof(int) * 10;
    int *shared = mmap(NULL, size, PROT_READ | PROT_WRITE,
                       MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shared == MAP_FAILED) {
        perror("mmap");
        return;
    }

    /* Initialize */
    for (int i = 0; i < 10; i++) shared[i] = 0;

    pid_t pid = fork();
    if (pid == 0) {
        /* Child: write to shared memory */
        for (int i = 0; i < 10; i++) {
            shared[i] = i * i;
        }
        _exit(0);
    }

    waitpid(pid, NULL, 0);

    /* Parent: read what child wrote */
    printf("  Child wrote squares: ");
    for (int i = 0; i < 10; i++) {
        printf("%d ", shared[i]);
    }
    printf("\n");

    munmap(shared, size);
    printf("\n");
}

/* ─── mmap: Large File Processing ─────────────────────────────────────────── */

void demo_mmap_search(void)
{
    printf("--- mmap: Searching a File ---\n");

    /* Create a test file with searchable content */
    const char *path = "/tmp/mmap_search.txt";
    FILE *fp = fopen(path, "w");
    if (!fp) { perror("fopen"); return; }
    for (int i = 0; i < 1000; i++) {
        fprintf(fp, "Line %04d: The quick brown fox jumps over the lazy dog.\n", i);
    }
    /* Add a needle to find */
    fprintf(fp, "Line 1000: NEEDLE_FOUND_HERE - this is what we're looking for.\n");
    for (int i = 1001; i < 2000; i++) {
        fprintf(fp, "Line %04d: Lorem ipsum dolor sit amet.\n", i);
    }
    fclose(fp);

    /* Map the file and search it */
    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open"); unlink(path); return; }

    struct stat st;
    fstat(fd, &st);

    char *data = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (data == MAP_FAILED) { perror("mmap"); unlink(path); return; }

    /* Search using memmem (GNU extension) or manual search */
    const char *needle = "NEEDLE_FOUND_HERE";
    char *found = memmem(data, st.st_size, needle, strlen(needle));
    if (found) {
        long offset = found - data;
        printf("  Found \"%s\" at byte offset %ld\n", needle, offset);

        /* Print the line containing the match */
        char *line_start = found;
        while (line_start > data && *(line_start - 1) != '\n') line_start--;
        char *line_end = memchr(found, '\n', st.st_size - (found - data));
        if (line_end) {
            printf("  Line: %.*s\n", (int)(line_end - line_start), line_start);
        }
    }

    munmap(data, st.st_size);
    unlink(path);
    printf("\n");
}

/* ─── dlopen: Dynamic Library Loading ─────────────────────────────────────── */

void demo_dlopen(void)
{
    printf("--- dlopen: Dynamic Library Loading ---\n");

    /*
     * dlopen/dlsym/dlclose allow loading shared libraries (.so files) at runtime.
     * This enables plugin systems, optional features, and late binding.
     *
     * To create a shared library:
     *   gcc -shared -fPIC -o libmyplugin.so myplugin.c
     *
     * dlopen flags:
     *   RTLD_LAZY   - resolve symbols on first use
     *   RTLD_NOW    - resolve all symbols immediately
     *   RTLD_GLOBAL - make symbols available to subsequently loaded libraries
     */

    /* Load the math library as an example */
    void *handle = dlopen("libm.so.6", RTLD_LAZY);
    if (!handle) {
        /* Try alternative name */
        handle = dlopen("libm.so", RTLD_LAZY);
    }
    if (!handle) {
        printf("  dlopen failed: %s\n", dlerror());
        printf("  (This is expected on some systems where libm is built into libc)\n\n");

        /* Demonstrate with libc functions instead */
        handle = dlopen(NULL, RTLD_LAZY);  /* NULL = current process */
        if (!handle) {
            printf("  Cannot even open self: %s\n", dlerror());
            return;
        }
    }

    /* Clear any existing error */
    dlerror();

    /*
     * dlsym() looks up a symbol (function or variable) by name.
     * Returns a void* which must be cast to the appropriate function pointer type.
     */
    typedef double (*math_func_t)(double);

    /* Look up the cos function */
    math_func_t cos_func = (math_func_t)dlsym(handle, "cos");
    char *error = dlerror();
    if (error) {
        printf("  dlsym(cos) failed: %s\n", error);
    } else {
        printf("  cos(0.0) = %.6f (loaded dynamically)\n", cos_func(0.0));
        printf("  cos(3.14159) = %.6f\n", cos_func(3.14159));
    }

    /* Look up sin */
    math_func_t sin_func = (math_func_t)dlsym(handle, "sin");
    error = dlerror();
    if (!error) {
        printf("  sin(1.5708) = %.6f\n", sin_func(1.5708));
    }

    /* Look up a non-existent symbol */
    void *bad = dlsym(handle, "nonexistent_function_xyz");
    error = dlerror();
    if (error) {
        printf("  dlsym(nonexistent): %s\n", error);
    }
    (void)bad;

    dlclose(handle);

    /* ── How to build and use a plugin ── */
    printf("\n  Plugin system pattern:\n");
    printf("    1. Define a plugin interface (header with function typedefs)\n");
    printf("    2. Build plugin: gcc -shared -fPIC -o plugin.so plugin.c\n");
    printf("    3. Host loads: handle = dlopen(\"./plugin.so\", RTLD_LAZY)\n");
    printf("    4. Get function: func = dlsym(handle, \"plugin_init\")\n");
    printf("    5. Call: func()\n");
    printf("    6. Cleanup: dlclose(handle)\n");
    printf("\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 30: mmap & dlopen ===\n\n");

    demo_mmap_file();
    demo_mmap_anonymous();
    demo_mmap_search();
    demo_dlopen();

    printf("--- mmap Summary ---\n");
    printf("  MAP_SHARED:    Changes visible to other processes, written to file\n");
    printf("  MAP_PRIVATE:   Copy-on-write, changes are private\n");
    printf("  MAP_ANONYMOUS: No file backing, useful for shared memory\n");
    printf("  PROT_READ/WRITE/EXEC: Memory protection flags\n");
    printf("  Always munmap() when done to release resources\n");

    printf("\n");
    return EXIT_SUCCESS;
}
