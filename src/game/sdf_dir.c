#include "sdf_dir.h"
#include <string.h>

/* Directory blob layout (from the decompiled gc.exe):
 *   count * u32 offsets (relative to blob start), then entries:
 *   u32 field0, u32 offset, u8 flags, char name[] (NUL-terminated)
 * The whole blob is deobfuscated as one read, so dir_size seeds the key. */
int sdf_parse_dir(uint8_t *blob, uint32_t dir_size, uint32_t count,
                  uint32_t version, sdf_entry_t *entries, int max_entries) {
    int n = 0;
    uint32_t i;

    sdf_deobfuscate((uint32_t *)blob, dir_size, version);

    for (i = 0; i < count && n < max_entries; i++) {
        uint32_t off;
        memcpy(&off, blob + 4 * i, 4);
        if (off + 9 > dir_size) {
            break;
        }
        memcpy(&entries[n].field0, blob + off, 4);
        memcpy(&entries[n].offset, blob + off + 4, 4);
        entries[n].flags = blob[off + 8];
        {
            uint32_t p = off + 9;
            uint32_t len = 0;
            while (p + len < dir_size && blob[p + len] != 0 && len < 255) {
                len++;
            }
            memcpy(entries[n].name, blob + p, len);
            entries[n].name[len] = 0;
        }
        n++;
    }
    return n;
}
