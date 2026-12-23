#ifndef SQUADFILE_H
#define SQUADFILE_H

#include <stddef.h>
#include <stdint.h>

#define SQ_T3DB_MARKER "\x44\x42\x00\x08"
#define SQ_T3DB_MARKER_LEN 4
#define SQ_TYPE_SQUADS "Type_Squads\0"
#define SQ_TYPE_SQUADS_LEN 12
#define SQ_BNRY_BLOCK_SIZE 45985
#define SQ_T3DB_SEARCH_START 1000
#define SQ_MAX_SAVE_NAME 128

extern const uint8_t SQ_BNRY_MAGIC[SQ_BNRY_BLOCK_SIZE];
#define SQ_BNRY_MAGIC_LEN 32

typedef struct {
    size_t t3db_offset;   /* offset of the T3DB marker in DATA */
    size_t db_size;       /* T3DB body size: len - t3db - BNRY */
    char save_name[SQ_MAX_SAVE_NAME + 1];
} SqInfo;

/* Returns 0 on success, negative on error. */
int sq_validate_data(const uint8_t *data, size_t len, SqInfo *info);
int sq_find_t3db(const uint8_t *data, size_t len, size_t *offset);
int sq_save_name(const uint8_t *data, size_t len, char *out, size_t out_len);

#endif
