#include "sdf.h"
#include <string.h>

static uint32_t ror32(uint32_t v, uint32_t shift) {
    shift &= 31;
    return (v >> shift) | (v << ((32 - shift) & 31));
}

void sdf_deobfuscate(uint32_t *buf, uint32_t size, uint32_t version) {
    uint32_t key;
    if (version == 5 || version == 6) {
        key = ~size ^ 0x7e183c5au;
    } else if (version == 7) {
        key = ~size ^ 0x6d3ae31bu;
    } else {
        key = version;
    }
    while (size > 3) {
        uint32_t shift;
        *buf ^= key;
        shift = key & 0x1f;
        key = ror32(key, shift) ^ size;
        buf++;
        size -= 4;
    }
}

static uint32_t deobf_read4(const uint8_t *raw, uint32_t version) {
    uint32_t word;
    memcpy(&word, raw, 4);
    sdf_deobfuscate(&word, 4, version);
    return word;
}

int sdf_parse_header(const uint8_t *raw, sdf_header_t *out) {
    uint32_t magic;
    memcpy(&magic, raw, 4);
    out->magic = magic;
    out->version = (magic >> 24) & 0x3f;
    if (memcmp(raw, "RYS", 3) != 0 || out->version < 5 || out->version > 7) {
        return 0;
    }
    memcpy(&out->file_size, raw + 4, 4);
    out->entry_count = deobf_read4(raw + 8, out->version);
    out->dir_size = deobf_read4(raw + 12, out->version);
    return 1;
}
