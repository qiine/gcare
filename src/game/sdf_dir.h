#ifndef GC_SDF_DIR_H
#define GC_SDF_DIR_H

#include <stdint.h>
#include "sdf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SDF_FLAG_DIR 0x01
#define SDF_FLAG_OBFUSCATED 0x08
#define SDF_FLAG_ZLIB 0x80

typedef struct {
    uint32_t field0;     /* files: compressed size; dirs: sub-entry count */
    uint32_t offset;     /* file offset of payload */
    uint8_t flags;
    char name[256];
} sdf_entry_t;

/* Parse a directory blob (mutable; deobfuscated in place).
 * blob/dir_size: raw directory table; count: entry count.
 * Fills entries (up to max_entries); returns number parsed. */
int sdf_parse_dir(uint8_t *blob, uint32_t dir_size, uint32_t count,
                  uint32_t version, sdf_entry_t *entries, int max_entries);

#ifdef __cplusplus
}
#endif

#endif
