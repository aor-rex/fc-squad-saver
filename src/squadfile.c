#include "squadfile.h"

#include <string.h>

/* 32-byte fixed prefix of the BNRY trailer; the rest of the block is zeros. */
const uint8_t SQ_BNRY_MAGIC[SQ_BNRY_BLOCK_SIZE] =
    "BNRY\0\0\0\x02LTLE\x01\x01\x03\0\0\0"
    "cds\x01\0\0\0\0\x01\x03\0\0\0cds";

static const uint8_t T3DB[SQ_T3DB_MARKER_LEN] = {0x44, 0x42, 0x00, 0x08};

static size_t find_bytes(const uint8_t *hay, size_t hay_len,
                         const uint8_t *needle, size_t needle_len)
{
    if (needle_len == 0 || hay_len < needle_len) return (size_t)-1;
    for (size_t i = 0; i + needle_len <= hay_len; i++) {
        if (hay[i] == needle[0] && memcmp(hay + i, needle, needle_len) == 0)
            return i;
    }
    return (size_t)-1;
}

int sq_find_t3db(const uint8_t *data, size_t len, size_t *offset)
{
    if (!data || !offset || len < SQ_T3DB_SEARCH_START + SQ_T3DB_MARKER_LEN)
        return -1;
    size_t pos = find_bytes(data + SQ_T3DB_SEARCH_START,
                            len - SQ_T3DB_SEARCH_START,
                            T3DB, SQ_T3DB_MARKER_LEN);
    if (pos == (size_t)-1) return -2;
    *offset = pos + SQ_T3DB_SEARCH_START;
    return 0;
}

int sq_save_name(const uint8_t *data, size_t len, char *out, size_t out_len)
{
    if (!data || len < 16 || !out || out_len == 0) return -1;
    uint32_t n = (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
                 ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
    if (n < 1 || n > SQ_MAX_SAVE_NAME) return -2;
    if (16 + (size_t)n > len || (size_t)n >= out_len) return -3;
    memcpy(out, data + 16, n);
    out[n] = '\0';
    return 0;
}

int sq_validate_data(const uint8_t *data, size_t len, SqInfo *info)
{
    size_t t3db = 0;
    if (!data || len < SQ_BNRY_BLOCK_SIZE) return -1;
    if (sq_find_t3db(data, len, &t3db) != 0) return -2;

    size_t sig = find_bytes(data, t3db, (const uint8_t *)SQ_TYPE_SQUADS,
                            SQ_TYPE_SQUADS_LEN);
    if (sig == (size_t)-1) return -3;
    if (t3db < sig + SQ_TYPE_SQUADS_LEN + 4) return -4;

    size_t bnry = len - SQ_BNRY_BLOCK_SIZE;
    if (memcmp(data + bnry, SQ_BNRY_MAGIC, SQ_BNRY_MAGIC_LEN) != 0) return -5;
    if (t3db >= bnry) return -6;

    if (info) {
        info->t3db_offset = t3db;
        info->db_size = bnry - t3db;
        if (sq_save_name(data, len, info->save_name, sizeof(info->save_name)) != 0)
            info->save_name[0] = '\0';
    }
    return 0;
}
