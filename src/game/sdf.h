#ifndef GC_SDF_H
#define GC_SDF_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Rolling XOR obfuscation used by Ground Control .sdf archives.
 * Cleaned from FUN_00410b80 in the decompiled gc.exe. */
void sdf_deobfuscate(uint32_t *buf, uint32_t size, uint32_t version);

/* Parsed top-level SDF header. */
typedef struct {
    uint32_t magic;      /* "RYS" + version byte */
    uint32_t file_size;  /* plain, at +4 */
    uint32_t entry_count;    /* deobfuscated, at +8 */
    uint32_t dir_size;       /* deobfuscated, at +12 */
    uint32_t version;
} sdf_header_t;

/* Parse the 16-byte file header; returns 0 on bad magic. */
int sdf_parse_header(const uint8_t *raw, sdf_header_t *out);

#ifdef __cplusplus
}
#endif

#endif
