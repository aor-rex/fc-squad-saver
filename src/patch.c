#include "patch.h"
#include "squadfile.h"

#include <stdlib.h>
#include <string.h>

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

int patch_data(const uint8_t *save, size_t save_len,
               const uint8_t *database, size_t db_len,
               uint8_t **out, size_t *out_len)
{
    if (!save || !database || !out || !out_len) return -1;
    if (db_len < SQ_T3DB_MARKER_LEN ||
        memcmp(database, SQ_T3DB_MARKER, SQ_T3DB_MARKER_LEN) != 0)
        return -2;

    SqInfo info;
    int rc = sq_validate_data(save, save_len, &info);
    if (rc != 0) return -10 + rc;

    size_t header_len = info.t3db_offset;
    size_t sig = find_bytes(save, header_len,
                            (const uint8_t *)SQ_TYPE_SQUADS, SQ_TYPE_SQUADS_LEN);
    if (sig == (size_t)-1) return -3;
    size_t checksum = sig + SQ_TYPE_SQUADS_LEN;
    if (checksum + 4 > header_len) return -4;

    size_t total = header_len + db_len + SQ_BNRY_BLOCK_SIZE;
    uint8_t *buf = malloc(total);
    if (!buf) return -5;

    memcpy(buf, save, header_len);
    memset(buf + checksum, 0, 4);
    memcpy(buf + header_len, database, db_len);
    memcpy(buf + header_len + db_len, SQ_BNRY_MAGIC, SQ_BNRY_BLOCK_SIZE);

    SqInfo check;
    if (sq_validate_data(buf, total, &check) != 0 || check.t3db_offset != header_len) {
        free(buf);
        return -6;
    }

    *out = buf;
    *out_len = total;
    return 0;
}
