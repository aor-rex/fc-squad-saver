#ifndef PATCH_H
#define PATCH_H

#include <stddef.h>
#include <stdint.h>

/*
 * Rebuild a squads DATA file with a new T3DB database body.
 *
 * - database must start with the T3DB marker
 * - the save's header is preserved and its checksum field is zeroed
 *   (the input hash is unknown; the game accepts a zeroed checksum)
 * - a fresh BNRY trailer is appended
 *
 * On success returns 0 and sets *out (malloc'd, caller frees) / *out_len.
 * Returns negative on error.
 */
int patch_data(const uint8_t *save, size_t save_len,
               const uint8_t *database, size_t db_len,
               uint8_t **out, size_t *out_len);

#endif
