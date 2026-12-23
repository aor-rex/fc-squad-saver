#include "refpack.h"
#include "squadfile.h"

#include <stdlib.h>
#include <string.h>

static const uint8_t T3DB[SQ_T3DB_MARKER_LEN] = {0x44, 0x42, 0x00, 0x08};

size_t rp_decode(const uint8_t *in, size_t in_len, uint8_t **out)
{
    if (!in || in_len < 10 || !out) return 0;
    *out = NULL;

    /* 2 flags, 3-byte big-endian size, 5 padding, then the command stream. */
    size_t declared = ((size_t)in[2] << 16) | ((size_t)in[3] << 8) | in[4];
    if (declared < SQ_T3DB_MARKER_LEN || declared > RP_MAX_OUTPUT) return 0;

    uint8_t *dst = malloc(declared);
    if (!dst) return 0;
    memcpy(dst, T3DB, SQ_T3DB_MARKER_LEN);

    size_t ip = 10;
    size_t op = SQ_T3DB_MARKER_LEN;
    uint8_t last_control = 0;

    while (ip < in_len && op < declared) {
        uint8_t c = in[ip++];
        last_control = c;
        size_t literals, length, offset;

        if ((c & 0x80) == 0) { /* 0xxxxxxx: short pointer */
            if (ip + 1 > in_len) goto fail;
            uint8_t b1 = in[ip++];
            literals = c & 0x03;
            length = ((c >> 2) & 0x07) + 3;
            offset = (size_t)b1 + ((size_t)(c & 0x60) << 3) + 1;
        } else if ((c & 0x40) == 0) { /* 10xxxxxx: medium pointer */
            if (ip + 2 > in_len) goto fail;
            uint8_t b2 = in[ip++], b3 = in[ip++];
            literals = b2 >> 6;
            length = (c & 0x3F) + 4;
            offset = (((size_t)(b2 & 0x3F) << 8) | b3) + 1;
        } else if ((c & 0x20) == 0) { /* 110xxxxx: long pointer */
            if (ip + 3 > in_len) goto fail;
            uint8_t b2 = in[ip++], b3 = in[ip++], b4 = in[ip++];
            literals = c & 0x03;
            length = (size_t)b4 + ((size_t)(c & 0x0C) << 6) + 5;
            offset = (((size_t)(c & 0x10) << 12) | ((size_t)b2 << 8) | b3) + 1;
        } else { /* 111xxxxx: literal run or stop code */
            size_t run = ((size_t)(c & 0x1F) * 4) + 4;
            if (run > 0x70) break;
            if (ip + run > in_len || op + run > declared) goto fail;
            memcpy(dst + op, in + ip, run);
            ip += run;
            op += run;
            continue;
        }

        if (ip + literals > in_len || op + literals > declared) goto fail;
        memcpy(dst + op, in + ip, literals);
        ip += literals;
        op += literals;

        if (offset == 0 || offset > op) goto fail;
        if (op + length > declared) goto fail;
        for (size_t i = 0; i < length; i++, op++)
            dst[op] = dst[op - offset];
    }

    size_t trailing = last_control & 0x03;
    if (trailing > 0 && op < declared) {
        if (ip + trailing > in_len || op + trailing > declared) goto fail;
        memcpy(dst + op, in + ip, trailing);
        ip += trailing;
        op += trailing;
    }

    if (op != declared) goto fail;
    *out = dst;
    return op;

fail:
    free(dst);
    return 0;
}
