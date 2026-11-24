#ifndef GC_MOD_H
#define GC_MOD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* .MOD binary model format (GenEd). Recursive structure from FUN_004305a0:
 *   7 flag bytes, 4 u32, 3 C-strings(<=256), 4 vec3 (12B each),
 *   u32 anim_count + anims, u32 child_count + children (recursive),
 *   u32 item_count + items, u32 count + entries, 1 byte + optional.
 * Top level adds a header (12B + fields + 2 name strings) before this. */

typedef struct {
    const uint8_t *data;
    size_t size, pos;
    int depth;
    int models;       /* count of model nodes parsed */
    int error;
} mod_reader_t;

int mod_parse(const uint8_t *data, size_t size, mod_reader_t *r);
ptrdiff_t mod_parse_model(mod_reader_t *r, int depth);
/* decode just the top-level header: 12B + u16 + u16 + u32 + 2 C-strings.
 * Returns bytes consumed (offset of model body) or -1. */
int mod_parse_header(const uint8_t *data, size_t size, char *name1, char *name2,
                     uint16_t *f12, uint16_t *f14, uint32_t *f16);

#ifdef __cplusplus
}
#endif

#endif
