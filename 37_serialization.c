/*
 * 37_serialization.c - Data Serialization in C
 *
 * Topics covered:
 *   - Binary serialization (struct to bytes and back)
 *   - Endianness-safe serialization
 *   - Text-based serialization (simple key-value format)
 *   - Building a simple JSON writer
 *   - Versioned binary formats
 *   - Portability concerns (padding, alignment, byte order)
 *
 * Compile: gcc -Wall -Wextra -o 37_serialization 37_serialization.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <arpa/inet.h>  /* htonl, ntohl, htons, ntohs */

/* ═══════════════════════════════════════════════════════════════════════════
 * ENDIANNESS-SAFE SERIALIZATION
 * ═══════════════════════════════════════════════════════════════════════════ */

/*
 * NEVER just fwrite(&struct, sizeof(struct), 1, fp) for portable data!
 * Problems:
 *   1. Struct padding differs between compilers/platforms
 *   2. Byte order differs between architectures (x86=little, network=big)
 *   3. Type sizes may differ (long is 4 bytes on Win, 8 on Linux x86_64)
 *
 * Solution: serialize each field individually in a defined byte order.
 */

/* Write/read integers in big-endian (network byte order) */
void write_u8(uint8_t **buf, uint8_t val)
{
    **buf = val;
    (*buf)++;
}

void write_u16(uint8_t **buf, uint16_t val)
{
    uint16_t be = htons(val);
    memcpy(*buf, &be, 2);
    *buf += 2;
}

void write_u32(uint8_t **buf, uint32_t val)
{
    uint32_t be = htonl(val);
    memcpy(*buf, &be, 4);
    *buf += 4;
}

void write_i32(uint8_t **buf, int32_t val)
{
    write_u32(buf, (uint32_t)val);
}

void write_f32(uint8_t **buf, float val)
{
    uint32_t bits;
    memcpy(&bits, &val, sizeof(bits));
    write_u32(buf, bits);
}

void write_str(uint8_t **buf, const char *str, uint16_t max_len)
{
    uint16_t len = (uint16_t)strlen(str);
    if (len > max_len) len = max_len;
    write_u16(buf, len);
    memcpy(*buf, str, len);
    *buf += len;
}

uint8_t read_u8(const uint8_t **buf)
{
    uint8_t val = **buf;
    (*buf)++;
    return val;
}

uint16_t read_u16(const uint8_t **buf)
{
    uint16_t be;
    memcpy(&be, *buf, 2);
    *buf += 2;
    return ntohs(be);
}

uint32_t read_u32(const uint8_t **buf)
{
    uint32_t be;
    memcpy(&be, *buf, 4);
    *buf += 4;
    return ntohl(be);
}

int32_t read_i32(const uint8_t **buf)
{
    return (int32_t)read_u32(buf);
}

float read_f32(const uint8_t **buf)
{
    uint32_t bits = read_u32(buf);
    float val;
    memcpy(&val, &bits, sizeof(val));
    return val;
}

void read_str(const uint8_t **buf, char *out, size_t out_size)
{
    uint16_t len = read_u16(buf);
    size_t copy_len = (len < out_size - 1) ? len : out_size - 1;
    memcpy(out, *buf, copy_len);
    out[copy_len] = '\0';
    *buf += len;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * VERSIONED BINARY FORMAT
 * ═══════════════════════════════════════════════════════════════════════════ */

/*
 * A versioned format allows forward/backward compatibility.
 * Header: magic number + version + data length
 */

#define MAGIC_NUMBER 0x434C524E  /* "CLRN" */
#define FORMAT_VERSION 2

typedef struct {
    char name[64];
    int32_t age;
    float score;
    char email[128];  /* Added in version 2 */
} PersonRecord;

size_t person_serialize(const PersonRecord *p, uint8_t *buf, size_t buf_size)
{
    uint8_t *start = buf;
    uint8_t *ptr = buf;

    /* Header */
    write_u32(&ptr, MAGIC_NUMBER);
    write_u8(&ptr, FORMAT_VERSION);

    /* Skip 4 bytes for data length (fill in later) */
    uint8_t *len_pos = ptr;
    ptr += 4;

    /* Data fields */
    write_str(&ptr, p->name, 63);
    write_i32(&ptr, p->age);
    write_f32(&ptr, p->score);
    write_str(&ptr, p->email, 127);  /* Version 2 field */

    /* Fill in data length */
    uint32_t data_len = (uint32_t)(ptr - len_pos - 4);
    uint8_t *tmp = len_pos;
    write_u32(&tmp, data_len);

    (void)buf_size;
    return (size_t)(ptr - start);
}

bool person_deserialize(PersonRecord *p, const uint8_t *buf, size_t buf_size)
{
    const uint8_t *ptr = buf;
    (void)buf_size;

    /* Check magic number */
    uint32_t magic = read_u32(&ptr);
    if (magic != MAGIC_NUMBER) {
        fprintf(stderr, "  Invalid magic number: 0x%08X\n", magic);
        return false;
    }

    /* Check version */
    uint8_t version = read_u8(&ptr);
    uint32_t data_len = read_u32(&ptr);
    (void)data_len;

    /* Read common fields (all versions) */
    read_str(&ptr, p->name, sizeof(p->name));
    p->age = read_i32(&ptr);
    p->score = read_f32(&ptr);

    /* Version 2+ fields */
    if (version >= 2) {
        read_str(&ptr, p->email, sizeof(p->email));
    } else {
        strcpy(p->email, "(not available)");
    }

    printf("  Deserialized version %d record\n", version);
    return true;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * SIMPLE JSON WRITER
 * ═══════════════════════════════════════════════════════════════════════════ */

typedef struct {
    char *buf;
    size_t capacity;
    size_t len;
    int depth;
    bool needs_comma;
} JsonWriter;

void json_init(JsonWriter *w, char *buf, size_t capacity)
{
    w->buf = buf;
    w->capacity = capacity;
    w->len = 0;
    w->depth = 0;
    w->needs_comma = false;
    buf[0] = '\0';
}

static void json_append(JsonWriter *w, const char *str)
{
    size_t slen = strlen(str);
    if (w->len + slen < w->capacity) {
        memcpy(w->buf + w->len, str, slen + 1);
        w->len += slen;
    }
}

static void json_comma(JsonWriter *w)
{
    if (w->needs_comma) json_append(w, ",");
    w->needs_comma = false;
}

static void json_indent(JsonWriter *w)
{
    json_append(w, "\n");
    for (int i = 0; i < w->depth; i++) json_append(w, "  ");
}

void json_object_start(JsonWriter *w, const char *key)
{
    json_comma(w);
    json_indent(w);
    if (key) {
        char tmp[256];
        snprintf(tmp, sizeof(tmp), "\"%s\": {", key);
        json_append(w, tmp);
    } else {
        json_append(w, "{");
    }
    w->depth++;
    w->needs_comma = false;
}

void json_object_end(JsonWriter *w)
{
    w->depth--;
    json_indent(w);
    json_append(w, "}");
    w->needs_comma = true;
}

void json_array_start(JsonWriter *w, const char *key)
{
    json_comma(w);
    json_indent(w);
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "\"%s\": [", key);
    json_append(w, tmp);
    w->depth++;
    w->needs_comma = false;
}

void json_array_end(JsonWriter *w)
{
    w->depth--;
    json_indent(w);
    json_append(w, "]");
    w->needs_comma = true;
}

void json_string(JsonWriter *w, const char *key, const char *val)
{
    json_comma(w);
    json_indent(w);
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "\"%s\": \"%s\"", key, val);
    json_append(w, tmp);
    w->needs_comma = true;
}

void json_int(JsonWriter *w, const char *key, int val)
{
    json_comma(w);
    json_indent(w);
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "\"%s\": %d", key, val);
    json_append(w, tmp);
    w->needs_comma = true;
}

void json_double(JsonWriter *w, const char *key, double val)
{
    json_comma(w);
    json_indent(w);
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "\"%s\": %.2f", key, val);
    json_append(w, tmp);
    w->needs_comma = true;
}

void json_bool(JsonWriter *w, const char *key, bool val)
{
    json_comma(w);
    json_indent(w);
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "\"%s\": %s", key, val ? "true" : "false");
    json_append(w, tmp);
    w->needs_comma = true;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * TEXT KEY-VALUE FORMAT
 * ═══════════════════════════════════════════════════════════════════════════ */

void demo_text_serialization(void)
{
    printf("--- Text Key-Value Serialization ---\n");

    /* Write */
    const char *path = "/tmp/demo_config.txt";
    FILE *fp = fopen(path, "w");
    if (!fp) return;

    fprintf(fp, "name=Alice\n");
    fprintf(fp, "age=30\n");
    fprintf(fp, "score=95.5\n");
    fprintf(fp, "email=alice@example.com\n");
    fclose(fp);

    /* Read */
    fp = fopen(path, "r");
    if (!fp) return;

    printf("  Parsed key-value pairs:\n");
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = '\0';
        char *eq = strchr(line, '=');
        if (eq) {
            *eq = '\0';
            printf("    key=\"%s\", value=\"%s\"\n", line, eq + 1);
        }
    }
    fclose(fp);
    remove(path);
    printf("\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 37: Serialization ===\n\n");

    /* ── Endianness-safe binary serialization ─────────────────────────── */
    printf("--- Binary Serialization ---\n");

    PersonRecord original = {
        .name = "Alice Johnson",
        .age = 30,
        .score = 95.5f,
        .email = "alice@example.com"
    };

    uint8_t buffer[1024];
    size_t serialized_size = person_serialize(&original, buffer, sizeof(buffer));
    printf("  Serialized %zu bytes\n", serialized_size);

    /* Print hex dump of first 32 bytes */
    printf("  Hex: ");
    for (size_t i = 0; i < serialized_size && i < 32; i++) {
        printf("%02X ", buffer[i]);
    }
    if (serialized_size > 32) printf("...");
    printf("\n");

    /* Deserialize */
    PersonRecord loaded = {0};
    if (person_deserialize(&loaded, buffer, serialized_size)) {
        printf("  Name:  %s\n", loaded.name);
        printf("  Age:   %d\n", loaded.age);
        printf("  Score: %.1f\n", loaded.score);
        printf("  Email: %s\n", loaded.email);
    }
    printf("\n");

    /* ── Text serialization ───────────────────────────────────────────── */
    demo_text_serialization();

    /* ── JSON writer ──────────────────────────────────────────────────── */
    printf("--- JSON Writer ---\n");

    char json_buf[2048];
    JsonWriter jw;
    json_init(&jw, json_buf, sizeof(json_buf));

    json_object_start(&jw, NULL);
    json_string(&jw, "name", "Alice Johnson");
    json_int(&jw, "age", 30);
    json_double(&jw, "score", 95.5);
    json_bool(&jw, "active", true);

    json_array_start(&jw, "courses");
    json_object_start(&jw, NULL);
    json_string(&jw, "name", "C Programming");
    json_int(&jw, "credits", 4);
    json_object_end(&jw);
    json_object_start(&jw, NULL);
    json_string(&jw, "name", "Linux Systems");
    json_int(&jw, "credits", 3);
    json_object_end(&jw);
    json_array_end(&jw);

    json_object_end(&jw);

    printf("%s\n", json_buf);

    printf("\n--- Serialization Best Practices ---\n");
    printf("  1. Never serialize raw structs (padding/endianness issues)\n");
    printf("  2. Use network byte order (big-endian) for binary formats\n");
    printf("  3. Include a magic number and version in binary headers\n");
    printf("  4. Handle forward compatibility (skip unknown fields)\n");
    printf("  5. For complex data, consider Protocol Buffers or MessagePack\n");
    printf("  6. For human-readable data, use JSON, TOML, or INI format\n");

    printf("\n");
    return EXIT_SUCCESS;
}
