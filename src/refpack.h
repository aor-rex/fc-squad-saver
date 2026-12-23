#ifndef REFPACK_H
#define REFPACK_H

#include <stddef.h>
#include <stdint.h>

#define RP_MAX_OUTPUT (64u * 1024u * 1024u)

/*
 * EA RefPack decoder.
 * On success returns the decoded length and sets *out to a malloc'd buffer
 * (caller frees). Output starts with the T3DB marker, as EA squad streams do.
 * Returns 0 on error.
 */
size_t rp_decode(const uint8_t *in, size_t in_len, uint8_t **out);

#endif
