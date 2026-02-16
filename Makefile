CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -g
LDFLAGS_PTHREAD = -pthread
LDFLAGS_DL = -ldl
LDFLAGS_MATH = -lm

# Basic C files (no special libraries needed)
BASICS = 01_basics 02_operators 03_control_flow 04_functions 05_arrays_strings \
         06_pointers 07_structs 08_enums_unions 09_dynamic_memory 10_file_io \
         11_preprocessor 12_bitwise_ops 13_variadic_functions 14_error_handling \
         15_storage_qualifiers 16_function_pointers 17_linked_list 18_hash_table \
         19_sorting_searching 20_generic_void_ptr

# Linux-specific files
LINUX_PROCS = 21_linux_processes 22_linux_signals
LINUX_THREADS = 23_pthreads
LINUX_IPC = 24_linux_ipc
LINUX_FS = 25_linux_filesystem
LINUX_NET = 26_linux_tcp_server 27_linux_tcp_client 28_linux_udp 29_linux_epoll
LINUX_ADV = 30_linux_mmap_dlopen

# Windows reference files (compile on Linux with stub main)
WINDOWS = 31_win_api_basics 32_win_threads 33_win_sockets 34_win_file_io 35_win_registry_services

# Cross-platform / advanced
ADVANCED = 36_cross_platform 37_serialization 38_inline_assembly 39_security

# Capstone
CAPSTONE = 40_capstone_project

.PHONY: all basics linux windows advanced capstone clean

all: basics linux windows advanced capstone

basics: $(BASICS)

linux: $(LINUX_PROCS) $(LINUX_THREADS) $(LINUX_IPC) $(LINUX_FS) $(LINUX_NET) $(LINUX_ADV)

windows: $(WINDOWS)

advanced: $(ADVANCED)

capstone: $(CAPSTONE)

# Basic files - no special flags
$(BASICS): %: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Linux process/signal files
$(LINUX_PROCS): %: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Pthreads
$(LINUX_THREADS): %: %.c
	$(CC) $(CFLAGS) $(LDFLAGS_PTHREAD) -o $@ $<

# IPC
$(LINUX_IPC): %: %.c
	$(CC) $(CFLAGS) $(LDFLAGS_PTHREAD) -o $@ $<

# Filesystem
$(LINUX_FS): %: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Networking
$(LINUX_NET): %: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Advanced Linux (needs -ldl)
$(LINUX_ADV): %: %.c
	$(CC) $(CFLAGS) $(LDFLAGS_DL) -o $@ $<

# Windows reference files (compile Linux stubs)
$(WINDOWS): %: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Cross-platform (needs pthreads and dl)
36_cross_platform: 36_cross_platform.c
	$(CC) $(CFLAGS) $(LDFLAGS_PTHREAD) $(LDFLAGS_DL) -o $@ $<

# Serialization
37_serialization: 37_serialization.c
	$(CC) $(CFLAGS) -o $@ $<

# Inline assembly
38_inline_assembly: 38_inline_assembly.c
	$(CC) $(CFLAGS) -o $@ $<

# Security
39_security: 39_security.c
	$(CC) $(CFLAGS) -o $@ $<

# Capstone
$(CAPSTONE): %: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(BASICS) $(LINUX_PROCS) $(LINUX_THREADS) $(LINUX_IPC) $(LINUX_FS) \
	      $(LINUX_NET) $(LINUX_ADV) $(WINDOWS) $(ADVANCED) $(CAPSTONE)
	rm -f *.o
