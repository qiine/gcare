/* .MOD binary model parser - top-level header decode.
 * Full recursive body schema is in FUN_004305a0 (7 flags, 4 u32, 3 cstr,
 * 4 vec3, then counted sub-structures). */
#include "mod.h"
#include <string.h>

static int rd(mod_reader_t *r, void *dst, size_t n) {
    if (r->pos + n > r->size) { r->error = 1; return 0; }
    memcpy(dst, r->data + r->pos, n);
    r->pos += n;
    return 1;
}

static int rd_cstr(mod_reader_t *r, char *dst, int max) {
    int i = 0;
    while (i < max - 1) {
        uint8_t c;
        if (!rd(r, &c, 1)) return 0;
        dst[i++] = (char)c;
        if (c == 0) return 1;
    }
    dst[max - 1] = 0;
    return 1;
}

int mod_parse_header(const uint8_t *data, size_t size, char *name1, char *name2,
                     uint16_t *f12, uint16_t *f14, uint32_t *f16) {
    mod_reader_t r = { data, size, 0, 0, 0, 0 };
    uint8_t hdr[12];
    if (!rd(&r, hdr, 12)) return -1;
    uint16_t a, b; uint32_t c;
    if (!rd(&r, &a, 2) || !rd(&r, &b, 2) || !rd(&r, &c, 4)) return -1;
    uint8_t pad3[3];
    if (!rd(&r, pad3, 3)) return -1;   /* name starts at offset 23 in all files */
    if (!rd_cstr(&r, name1, 256)) return -1;
    if (!rd_cstr(&r, name2, 256)) return -1;
    *f12 = a; *f14 = b; *f16 = c;
    return (int)r.pos;
}

int mod_parse(const uint8_t *data, size_t size, mod_reader_t *r) {
    char n1[256], n2[256];
    uint16_t a, b; uint32_t c;
    int pos = mod_parse_header(data, size, n1, n2, &a, &b, &c);
    if (pos < 0) return -1;
    r->data = data; r->size = size; r->pos = (size_t)pos;
    r->models = 1; r->error = 0;
    return pos;
}

ptrdiff_t mod_parse_model(mod_reader_t *r, int depth) {
    (void)r; (void)depth;
    return 0;  /* full recursive body needs sub-schemas; header-only for now */
}
