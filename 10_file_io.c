/*
 * 10_file_io.c - File I/O in C
 *
 * Topics covered:
 *   - fopen, fclose, and file modes
 *   - Text I/O: fprintf, fscanf, fgets, fputs
 *   - Character I/O: fgetc, fputc
 *   - Binary I/O: fread, fwrite
 *   - File positioning: fseek, ftell, rewind
 *   - Error checking and EOF
 *   - tmpfile and temporary files
 *
 * Compile: gcc -Wall -Wextra -o 10_file_io 10_file_io.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* Sample struct for binary I/O */
typedef struct {
    char name[32];
    int age;
    double score;
} Record;

int main(void)
{
    printf("=== 10: File I/O ===\n\n");

    const char *text_file = "/tmp/demo_text.txt";
    const char *bin_file  = "/tmp/demo_binary.dat";

    /* ── Writing Text Files ───────────────────────────────────────────── */
    printf("--- Writing Text File ---\n");

    /*
     * fopen modes:
     *   "r"  - read (file must exist)
     *   "w"  - write (creates or truncates)
     *   "a"  - append (creates or appends)
     *   "r+" - read+write (file must exist)
     *   "w+" - read+write (creates or truncates)
     *   "a+" - read+append
     *   Add "b" for binary mode: "rb", "wb", etc.
     *   On Linux, text and binary modes are identical.
     *   On Windows, text mode translates \n <-> \r\n.
     */
    FILE *fp = fopen(text_file, "w");
    if (!fp) {
        fprintf(stderr, "Cannot open %s: %s\n", text_file, strerror(errno));
        return EXIT_FAILURE;
    }

    /* fprintf works like printf but writes to a file */
    fprintf(fp, "Line 1: Hello, file I/O!\n");
    fprintf(fp, "Line 2: Numbers: %d, %.2f\n", 42, 3.14);
    fprintf(fp, "Line 3: The end.\n");

    /* fputs writes a string without formatting (no automatic newline) */
    fputs("Line 4: Written with fputs\n", fp);

    /* fputc writes a single character */
    fputc('X', fp);
    fputc('\n', fp);

    fclose(fp);
    printf("  Wrote to %s\n", text_file);

    /* ── Reading Text Files ───────────────────────────────────────────── */
    printf("\n--- Reading Text File ---\n");

    fp = fopen(text_file, "r");
    if (!fp) {
        perror("fopen");  /* perror prints the error message for errno */
        return EXIT_FAILURE;
    }

    /* Method 1: fgets reads one line at a time (safe, includes newline) */
    printf("  Reading with fgets:\n");
    char line[256];
    while (fgets(line, sizeof(line), fp) != NULL) {
        /* fgets includes the trailing newline; remove it if desired */
        line[strcspn(line, "\n")] = '\0';
        printf("    > %s\n", line);
    }

    /* Method 2: fgetc reads one character at a time */
    rewind(fp);  /* Reset file position to the beginning */
    printf("  Character count: ");
    int ch;
    int char_count = 0;
    while ((ch = fgetc(fp)) != EOF) {
        char_count++;
    }
    printf("%d characters\n", char_count);

    /* Check if we stopped because of EOF or an error */
    if (ferror(fp)) {
        fprintf(stderr, "  Error reading file\n");
    } else if (feof(fp)) {
        printf("  Reached end of file\n");
    }

    fclose(fp);

    /* ── fscanf: Formatted Reading ────────────────────────────────────── */
    printf("\n--- fscanf ---\n");

    fp = fopen(text_file, "r");
    if (!fp) { perror("fopen"); return EXIT_FAILURE; }

    /* Skip to line 2 which has numbers */
    fgets(line, sizeof(line), fp);  /* Skip line 1 */

    /* Parse formatted data from line 2 */
    int num;
    double fnum;
    if (fscanf(fp, "Line 2: Numbers: %d, %lf", &num, &fnum) == 2) {
        printf("  Parsed: int=%d, double=%.2f\n", num, fnum);
    }

    fclose(fp);

    /* ── Binary I/O ───────────────────────────────────────────────────── */
    printf("\n--- Binary I/O ---\n");

    Record records[] = {
        {"Alice",   25, 95.5},
        {"Bob",     30, 87.3},
        {"Charlie", 22, 91.0}
    };
    int record_count = sizeof(records) / sizeof(records[0]);

    /* Write binary data */
    fp = fopen(bin_file, "wb");
    if (!fp) { perror("fopen"); return EXIT_FAILURE; }

    /* Write the count first so we know how many records to read back */
    fwrite(&record_count, sizeof(int), 1, fp);

    /* fwrite(ptr, element_size, element_count, file)
     * Writes raw bytes - no formatting, no text conversion */
    size_t written = fwrite(records, sizeof(Record), record_count, fp);
    printf("  Wrote %zu records to %s\n", written, bin_file);
    fclose(fp);

    /* Read binary data back */
    fp = fopen(bin_file, "rb");
    if (!fp) { perror("fopen"); return EXIT_FAILURE; }

    int count;
    fread(&count, sizeof(int), 1, fp);

    Record *loaded = malloc(count * sizeof(Record));
    if (!loaded) { fclose(fp); return EXIT_FAILURE; }

    size_t read_count = fread(loaded, sizeof(Record), count, fp);
    fclose(fp);

    printf("  Read %zu records:\n", read_count);
    for (int i = 0; i < count; i++) {
        printf("    %s, age %d, score %.1f\n",
               loaded[i].name, loaded[i].age, loaded[i].score);
    }
    free(loaded);

    /* ── File Positioning ─────────────────────────────────────────────── */
    printf("\n--- File Positioning ---\n");

    fp = fopen(bin_file, "rb");
    if (!fp) { perror("fopen"); return EXIT_FAILURE; }

    /* ftell returns the current position in bytes */
    printf("  Initial position: %ld\n", ftell(fp));

    /* Skip past the count integer */
    fseek(fp, sizeof(int), SEEK_SET);
    printf("  After seeking past count: %ld\n", ftell(fp));

    /* Read the second record directly by seeking to its offset */
    fseek(fp, sizeof(int) + 1 * sizeof(Record), SEEK_SET);
    Record r;
    fread(&r, sizeof(Record), 1, fp);
    printf("  Record at index 1: %s, age %d\n", r.name, r.age);

    /*
     * fseek origins:
     *   SEEK_SET - from the beginning of the file
     *   SEEK_CUR - from the current position
     *   SEEK_END - from the end of the file
     */

    /* Get file size by seeking to end */
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    printf("  File size: %ld bytes\n", file_size);

    fclose(fp);

    /* ── Temporary Files ──────────────────────────────────────────────── */
    printf("\n--- Temporary Files ---\n");

    /* tmpfile creates an anonymous temporary file that is automatically
     * deleted when closed or when the program exits */
    FILE *tmp = tmpfile();
    if (tmp) {
        fprintf(tmp, "Temporary data: %d\n", 12345);
        rewind(tmp);
        fgets(line, sizeof(line), tmp);
        printf("  tmpfile content: %s", line);
        fclose(tmp);  /* File is automatically deleted */
        printf("  (file automatically deleted on close)\n");
    }

    /* ── Buffering Modes ──────────────────────────────────────────────── */
    printf("\n--- Buffering ---\n");
    /*
     * C stdio uses three buffering modes:
     *   _IOFBF - Full buffering (default for files): flushes when buffer is full
     *   _IOLBF - Line buffering (default for stdout when connected to terminal)
     *   _IONBF - No buffering (default for stderr)
     *
     * setvbuf(fp, buffer, mode, size) changes the buffering mode.
     * fflush(fp) forces a write of buffered data.
     */
    printf("  stdout is %s buffered\n",
           "line");  /* When connected to a terminal */
    printf("  stderr is unbuffered (writes immediately)\n");
    printf("  fflush(fp) forces buffered data to be written\n");

    /* Cleanup temp files */
    remove(text_file);
    remove(bin_file);
    printf("\n  Cleaned up temporary files.\n");

    printf("\n");
    return EXIT_SUCCESS;
}
