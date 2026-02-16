# Comprehensive C Programming Course

A 40-file progressive course covering C from basics to advanced systems programming on GNU/Linux and Windows.

## Structure

| # | File | Topic |
|---|------|-------|
| 01 | `01_basics.c` | Variables, types, printf/scanf, basic I/O |
| 02 | `02_operators.c` | Arithmetic, relational, logical, assignment operators |
| 03 | `03_control_flow.c` | if/else, switch, for, while, do-while, goto |
| 04 | `04_functions.c` | Function declaration, definition, scope, recursion |
| 05 | `05_arrays_strings.c` | Arrays, multidimensional arrays, C strings, string.h |
| 06 | `06_pointers.c` | Pointer basics, arithmetic, pointers to pointers, arrays |
| 07 | `07_structs.c` | Structures, nested structs, typedef, flexible array members |
| 08 | `08_enums_unions.c` | Enumerations, unions, bit fields |
| 09 | `09_dynamic_memory.c` | malloc, calloc, realloc, free, memory leaks |
| 10 | `10_file_io.c` | fopen, fread, fwrite, fseek, binary vs text files |
| 11 | `11_preprocessor.c` | Macros, conditional compilation, include guards, X-macros |
| 12 | `12_bitwise_ops.c` | AND, OR, XOR, shifts, bitmasks, bit manipulation tricks |
| 13 | `13_variadic_functions.c` | stdarg.h, va_list, writing printf-like functions |
| 14 | `14_error_handling.c` | errno, perror, strerror, setjmp/longjmp |
| 15 | `15_storage_qualifiers.c` | const, volatile, static, extern, register, restrict |
| 16 | `16_function_pointers.c` | Callbacks, dispatch tables, qsort/bsearch |
| 17 | `17_linked_list.c` | Singly/doubly linked list implementation |
| 18 | `18_hash_table.c` | Hash table with chaining, hash functions |
| 19 | `19_sorting_searching.c` | Quicksort, mergesort, binary search |
| 20 | `20_generic_void_ptr.c` | Generic programming with void*, type-safe wrappers |
| 21 | `21_linux_processes.c` | fork, exec, wait, process management |
| 22 | `22_linux_signals.c` | signal, sigaction, signal masks, real-time signals |
| 23 | `23_pthreads.c` | Thread creation, mutexes, condition variables, barriers |
| 24 | `24_linux_ipc.c` | Pipes, FIFOs, shared memory, message queues, semaphores |
| 25 | `25_linux_filesystem.c` | stat, opendir, readdir, inotify, file permissions |
| 26 | `26_linux_tcp_server.c` | TCP server with accept loop |
| 27 | `27_linux_tcp_client.c` | TCP client connecting to the server |
| 28 | `28_linux_udp.c` | UDP sender/receiver |
| 29 | `29_linux_epoll.c` | epoll-based event-driven I/O |
| 30 | `30_linux_mmap_dlopen.c` | Memory-mapped files, dynamic library loading |
| 31 | `31_win_api_basics.c` | Windows API: MessageBox, console, registry basics |
| 32 | `32_win_threads.c` | CreateThread, critical sections, events |
| 33 | `33_win_sockets.c` | Winsock2 TCP client/server |
| 34 | `34_win_file_io.c` | CreateFile, ReadFile, WriteFile, overlapped I/O |
| 35 | `35_win_registry_services.c` | Windows services and registry manipulation |
| 36 | `36_cross_platform.c` | Cross-platform abstractions (threads, files, sockets) |
| 37 | `37_serialization.c` | Binary serialization, endianness, protocol buffers concept |
| 38 | `38_inline_assembly.c` | GCC inline assembly, CPUID, RDTSC, atomic CAS |
| 39 | `39_security.c` | Buffer overflow prevention, input validation, secure coding |
| 40 | `40_capstone_project.c` | Multi-client chat server combining all concepts |

## Building

### Linux (all Linux-compatible files)
```bash
make all        # Build everything
make linux      # Build only Linux-specific files
make basics     # Build only basic C files (01-20)
make clean      # Remove all binaries
```

### Individual files
```bash
gcc -Wall -Wextra -o 01_basics 01_basics.c
gcc -Wall -Wextra -pthread -o 23_pthreads 23_pthreads.c
```

### Windows files (using MSVC or MinGW on Windows)
```cmd
cl /W4 31_win_api_basics.c user32.lib
cl /W4 33_win_sockets.c ws2_32.lib
```

## Prerequisites
- GCC (Linux) or MinGW/MSVC (Windows)
- POSIX-compliant system for files 21-30
- Windows SDK for files 31-35
- Basic terminal/shell knowledge
