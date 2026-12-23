#include "patch.h"
#include "refpack.h"
#include "squadfile.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "error: cannot open %s: %s\n", path, strerror(errno));
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long size = ftell(f);
    rewind(f);
    if (size < 0) { fclose(f); return NULL; }
    uint8_t *buf = malloc((size_t)size);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)size, f) != (size_t)size) {
        fprintf(stderr, "error: short read on %s\n", path);
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *len = (size_t)size;
    return buf;
}

static int write_file(const char *path, const uint8_t *data, size_t len)
{
    char tmp[8192];
    snprintf(tmp, sizeof(tmp), "%s.part", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) {
        fprintf(stderr, "error: cannot write %s: %s\n", tmp, strerror(errno));
        return -1;
    }
    if (fwrite(data, 1, len, f) != len || fclose(f) != 0) {
        fprintf(stderr, "error: write failed for %s\n", path);
        remove(tmp);
        return -1;
    }
    if (rename(tmp, path) != 0) {
        perror("rename");
        remove(tmp);
        return -1;
    }
    return 0;
}

static void print_info(const char *label, const uint8_t *data, size_t len)
{
    SqInfo info;
    int rc = sq_validate_data(data, len, &info);
    if (rc != 0) {
        printf("%s: INVALID (code %d)\n", label, rc);
        return;
    }
    printf("%s: valid\n", label);
    printf("  save name:   %s\n", info.save_name[0] ? info.save_name : "(none)");
    printf("  T3DB offset: %zu\n", info.t3db_offset);
    printf("  T3DB size:   %zu\n", info.db_size);
    printf("  file size:   %zu\n", len);
}

static int cmd_verify(const char *path)
{
    size_t len = 0;
    uint8_t *data = read_file(path, &len);
    if (!data) return 1;
    SqInfo info;
    int rc = sq_validate_data(data, len, &info);
    free(data);
    if (rc != 0) {
        printf("%s: INVALID (code %d)\n", path, rc);
        return 2;
    }
    printf("%s: valid\n", path);
    return 0;
}

static int cmd_inspect(const char *path)
{
    size_t len = 0;
    uint8_t *data = read_file(path, &len);
    if (!data) return 1;
    print_info(path, data, len);
    free(data);
    return 0;
}

static int cmd_patch(const char *save_path, const char *db_path,
                     const char *from_data, const char *out_path)
{
    size_t save_len = 0, db_len = 0;
    uint8_t *save = read_file(save_path, &save_len);
    if (!save) return 1;

    uint8_t *database = NULL;
    size_t database_len = 0;

    if (db_path) {
        uint8_t *raw = read_file(db_path, &db_len);
        if (!raw) { free(save); return 1; }
        if (db_len >= SQ_T3DB_MARKER_LEN &&
            memcmp(raw, SQ_T3DB_MARKER, SQ_T3DB_MARKER_LEN) == 0) {
            database = raw; /* already a T3DB body */
            database_len = db_len;
        } else {
            uint8_t *decoded = NULL;
            database_len = rp_decode(raw, db_len, &decoded);
            database = decoded;
            free(raw);
            if (!database) {
                fprintf(stderr, "error: %s is neither a T3DB body nor a decodable RefPack stream\n", db_path);
                free(save);
                return 1;
            }
        }
    } else if (from_data) {
        size_t other_len = 0;
        uint8_t *other = read_file(from_data, &other_len);
        if (!other) { free(save); return 1; }
        SqInfo info;
        if (sq_validate_data(other, other_len, &info) != 0) {
            fprintf(stderr, "error: %s is not a valid squads DATA file\n", from_data);
            free(other); free(save);
            return 1;
        }
        database = malloc(info.db_size);
        if (!database) { free(other); free(save); return 1; }
        memcpy(database, other + info.t3db_offset, info.db_size);
        database_len = info.db_size;
        free(other);
    } else {
        fprintf(stderr, "error: give --db <roster.bin|t3db.bin> or --from-data <DATA>\n");
        free(save);
        return 1;
    }

    uint8_t *out = NULL;
    size_t out_len = 0;
    int rc = patch_data(save, save_len, database, database_len, &out, &out_len);
    free(database);
    free(save);
    if (rc != 0) {
        fprintf(stderr, "error: patch failed (code %d)\n", rc);
        return 1;
    }

    char default_out[4096];
    const char *dest = out_path;
    if (!dest) {
        snprintf(default_out, sizeof(default_out), "%s.patched", save_path);
        dest = default_out;
    }
    if (write_file(dest, out, out_len) != 0) { free(out); return 1; }
    printf("patched: %s (%zu bytes)\n", dest, out_len);
    free(out);
    return 0;
}

static void usage(void)
{
    fprintf(stderr,
            "usage:\n"
            "  squadpatch verify <DATA>\n"
            "  squadpatch inspect <DATA>\n"
            "  squadpatch patch --save <DATA> (--db <roster.bin|t3db.bin> | --from-data <DATA>) [--out <path>]\n");
}

int main(int argc, char **argv)
{
    if (argc < 3) { usage(); return 2; }

    if (strcmp(argv[1], "verify") == 0) return cmd_verify(argv[2]);
    if (strcmp(argv[1], "inspect") == 0) return cmd_inspect(argv[2]);

    if (strcmp(argv[1], "patch") == 0) {
        const char *save = NULL, *db = NULL, *from_data = NULL, *out = NULL;
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--save") == 0 && i + 1 < argc) save = argv[++i];
            else if (strcmp(argv[i], "--db") == 0 && i + 1 < argc) db = argv[++i];
            else if (strcmp(argv[i], "--from-data") == 0 && i + 1 < argc) from_data = argv[++i];
            else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out = argv[++i];
            else { usage(); return 2; }
        }
        if (!save) { usage(); return 2; }
        return cmd_patch(save, db, from_data, out);
    }

    usage();
    return 2;
}
