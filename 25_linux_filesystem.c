/*
 * 25_linux_filesystem.c - Linux Filesystem APIs
 *
 * Topics covered:
 *   - Low-level I/O: open, read, write, close (syscalls)
 *   - stat() and file metadata
 *   - Directory traversal: opendir, readdir, closedir
 *   - File permissions and chmod
 *   - Symbolic and hard links
 *   - inotify: filesystem event monitoring
 *
 * Compile: gcc -Wall -Wextra -o 25_linux_filesystem 25_linux_filesystem.c
 * Platform: Linux
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>        /* open, O_RDONLY, O_WRONLY, etc. */
#include <sys/types.h>
#include <sys/stat.h>     /* stat, chmod, mkdir */
#include <dirent.h>       /* opendir, readdir, closedir */
#include <errno.h>
#include <time.h>
#include <pwd.h>          /* getpwuid */
#include <grp.h>          /* getgrgid */
#include <sys/inotify.h>  /* inotify_init, inotify_add_watch */
#include <poll.h>         /* poll */

/* ─── Low-Level File I/O (System Calls) ───────────────────────────────────── */

void demo_lowlevel_io(void)
{
    printf("--- Low-Level I/O (open/read/write/close) ---\n");

    const char *path = "/tmp/demo_lowlevel.txt";

    /*
     * open() is the system call for opening files.
     * Unlike fopen(), it returns a file descriptor (int), not a FILE*.
     *
     * Flags:
     *   O_RDONLY  - read only
     *   O_WRONLY  - write only
     *   O_RDWR   - read and write
     *   O_CREAT  - create if doesn't exist (requires mode argument)
     *   O_TRUNC  - truncate to zero length
     *   O_APPEND - append mode
     *   O_EXCL   - fail if file exists (with O_CREAT)
     *
     * Mode (permissions): 0644 = rw-r--r--
     */
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("open");
        return;
    }

    /* write() writes raw bytes to the file descriptor */
    const char *data = "Hello from low-level I/O!\nLine 2\nLine 3\n";
    ssize_t written = write(fd, data, strlen(data));
    printf("  Wrote %zd bytes to %s\n", written, path);

    close(fd);

    /* Read it back */
    fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open"); return; }

    char buf[256];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        printf("  Read %zd bytes:\n", n);
        printf("    %s", buf);
    }

    close(fd);

    /* lseek: reposition the file offset */
    fd = open(path, O_RDONLY);
    if (fd >= 0) {
        off_t pos = lseek(fd, 0, SEEK_END);  /* Seek to end = file size */
        printf("  File size via lseek: %ld bytes\n", (long)pos);
        close(fd);
    }

    unlink(path);  /* Delete the file */
    printf("\n");
}

/* ─── stat() and File Metadata ────────────────────────────────────────────── */

void print_file_type(mode_t mode)
{
    if (S_ISREG(mode))       printf("regular file");
    else if (S_ISDIR(mode))  printf("directory");
    else if (S_ISLNK(mode))  printf("symbolic link");
    else if (S_ISCHR(mode))  printf("character device");
    else if (S_ISBLK(mode))  printf("block device");
    else if (S_ISFIFO(mode)) printf("FIFO/pipe");
    else if (S_ISSOCK(mode)) printf("socket");
    else                     printf("unknown");
}

void print_permissions(mode_t mode)
{
    char perms[10];
    perms[0] = (mode & S_IRUSR) ? 'r' : '-';
    perms[1] = (mode & S_IWUSR) ? 'w' : '-';
    perms[2] = (mode & S_IXUSR) ? 'x' : '-';
    perms[3] = (mode & S_IRGRP) ? 'r' : '-';
    perms[4] = (mode & S_IWGRP) ? 'w' : '-';
    perms[5] = (mode & S_IXGRP) ? 'x' : '-';
    perms[6] = (mode & S_IROTH) ? 'r' : '-';
    perms[7] = (mode & S_IWOTH) ? 'w' : '-';
    perms[8] = (mode & S_IXOTH) ? 'x' : '-';
    perms[9] = '\0';
    printf("%s", perms);
}

void demo_stat(void)
{
    printf("--- stat() ---\n");

    /*
     * stat() retrieves file metadata without opening the file.
     * lstat() is the same but doesn't follow symbolic links.
     * fstat() works on an already-open file descriptor.
     */
    const char *paths[] = {"/etc/hostname", "/tmp", "/dev/null"};
    int num_paths = sizeof(paths) / sizeof(paths[0]);

    for (int i = 0; i < num_paths; i++) {
        struct stat st;
        if (stat(paths[i], &st) < 0) {
            printf("  stat(%s): %s\n", paths[i], strerror(errno));
            continue;
        }

        printf("  %s:\n", paths[i]);
        printf("    Type:        ");
        print_file_type(st.st_mode);
        printf("\n");
        printf("    Permissions: ");
        print_permissions(st.st_mode);
        printf(" (octal: %04o)\n", st.st_mode & 07777);
        printf("    Size:        %ld bytes\n", (long)st.st_size);
        printf("    Links:       %ld\n", (long)st.st_nlink);
        printf("    Inode:       %lu\n", (unsigned long)st.st_ino);

        struct passwd *pw = getpwuid(st.st_uid);
        struct group *gr = getgrgid(st.st_gid);
        printf("    Owner:       %s (uid=%d)\n",
               pw ? pw->pw_name : "?", st.st_uid);
        printf("    Group:       %s (gid=%d)\n",
               gr ? gr->gr_name : "?", st.st_gid);

        char timebuf[64];
        strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S",
                 localtime(&st.st_mtime));
        printf("    Modified:    %s\n", timebuf);
    }
    printf("\n");
}

/* ─── Directory Traversal ─────────────────────────────────────────────────── */

void demo_readdir(void)
{
    printf("--- Directory Traversal ---\n");

    const char *dirpath = "/tmp";

    /*
     * opendir/readdir/closedir is the standard POSIX way to list directories.
     * readdir returns a struct dirent with:
     *   d_name  - filename
     *   d_type  - file type (DT_REG, DT_DIR, DT_LNK, etc.) [Linux extension]
     *   d_ino   - inode number
     */
    DIR *dir = opendir(dirpath);
    if (!dir) {
        perror("opendir");
        return;
    }

    printf("  Contents of %s (first 10 entries):\n", dirpath);
    struct dirent *entry;
    int count = 0;
    while ((entry = readdir(dir)) != NULL && count < 10) {
        /* Skip . and .. */
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        const char *type_str;
        switch (entry->d_type) {
        case DT_REG:  type_str = "file";    break;
        case DT_DIR:  type_str = "dir";     break;
        case DT_LNK:  type_str = "symlink"; break;
        case DT_FIFO: type_str = "fifo";    break;
        case DT_SOCK: type_str = "socket";  break;
        default:      type_str = "other";   break;
        }

        printf("    %-8s %s\n", type_str, entry->d_name);
        count++;
    }

    closedir(dir);
    printf("\n");
}

/* ─── Creating Directories and Links ──────────────────────────────────────── */

void demo_mkdir_links(void)
{
    printf("--- mkdir / links ---\n");

    const char *dir = "/tmp/demo_dir_test";
    const char *file = "/tmp/demo_dir_test/file.txt";
    const char *hardlink = "/tmp/demo_dir_test/hardlink.txt";
    const char *symlink_path = "/tmp/demo_dir_test/symlink.txt";

    /* Create directory (0755 = rwxr-xr-x) */
    if (mkdir(dir, 0755) < 0 && errno != EEXIST) {
        perror("mkdir");
        return;
    }
    printf("  Created directory: %s\n", dir);

    /* Create a file */
    int fd = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) {
        write(fd, "test content\n", 13);
        close(fd);
    }

    /* Hard link: another name for the same inode */
    if (link(file, hardlink) == 0) {
        printf("  Created hard link: %s -> same inode\n", hardlink);
    }

    /* Symbolic link: a special file pointing to a path */
    if (symlink(file, symlink_path) == 0) {
        printf("  Created symlink: %s -> %s\n", symlink_path, file);
    }

    /* Read symlink target */
    char target[256];
    ssize_t len = readlink(symlink_path, target, sizeof(target) - 1);
    if (len > 0) {
        target[len] = '\0';
        printf("  readlink(%s) = %s\n", symlink_path, target);
    }

    /* Check link count */
    struct stat st;
    if (stat(file, &st) == 0) {
        printf("  %s has %ld hard links\n", file, (long)st.st_nlink);
    }

    /* Cleanup */
    unlink(symlink_path);
    unlink(hardlink);
    unlink(file);
    rmdir(dir);
    printf("\n");
}

/* ─── inotify: Filesystem Event Monitoring ────────────────────────────────── */

void demo_inotify(void)
{
    printf("--- inotify (filesystem monitoring) ---\n");

    /*
     * inotify is a Linux-specific API for monitoring filesystem events.
     * It's used by tools like 'inotifywait' and file managers.
     *
     * Events: IN_CREATE, IN_DELETE, IN_MODIFY, IN_MOVED_FROM, IN_MOVED_TO,
     *         IN_ACCESS, IN_OPEN, IN_CLOSE, IN_ATTRIB, etc.
     */
    int ifd = inotify_init1(IN_NONBLOCK);
    if (ifd < 0) {
        perror("inotify_init1");
        return;
    }

    const char *watch_dir = "/tmp";
    int wd = inotify_add_watch(ifd, watch_dir,
                                IN_CREATE | IN_DELETE | IN_MODIFY);
    if (wd < 0) {
        perror("inotify_add_watch");
        close(ifd);
        return;
    }

    printf("  Watching %s for events...\n", watch_dir);

    /* Create a file to trigger an event */
    const char *test_file = "/tmp/inotify_test_file.txt";
    int fd = open(test_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) {
        write(fd, "test", 4);
        close(fd);
    }
    unlink(test_file);

    /* Read events (non-blocking) */
    usleep(50000);  /* Brief delay for events to be queued */

    char event_buf[4096]
        __attribute__((aligned(__alignof__(struct inotify_event))));

    ssize_t n = read(ifd, event_buf, sizeof(event_buf));
    if (n > 0) {
        char *ptr = event_buf;
        while (ptr < event_buf + n) {
            struct inotify_event *event = (struct inotify_event *)ptr;

            printf("    Event: ");
            if (event->mask & IN_CREATE) printf("CREATE ");
            if (event->mask & IN_DELETE) printf("DELETE ");
            if (event->mask & IN_MODIFY) printf("MODIFY ");
            if (event->mask & IN_ISDIR) printf("(dir) ");
            if (event->len > 0) printf("name=%s", event->name);
            printf("\n");

            ptr += sizeof(struct inotify_event) + event->len;
        }
    } else {
        printf("    No events captured (non-blocking read)\n");
    }

    inotify_rm_watch(ifd, wd);
    close(ifd);
    printf("\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 25: Linux Filesystem APIs ===\n\n");

    demo_lowlevel_io();
    demo_stat();
    demo_readdir();
    demo_mkdir_links();
    demo_inotify();

    printf("--- File Descriptor vs FILE* ---\n");
    printf("  fd (int):  Low-level, used by syscalls (open/read/write/close)\n");
    printf("  FILE*:     Buffered I/O, used by stdio (fopen/fread/fwrite/fclose)\n");
    printf("  fileno(fp): Get fd from FILE*\n");
    printf("  fdopen(fd): Get FILE* from fd\n");

    printf("\n");
    return EXIT_SUCCESS;
}
