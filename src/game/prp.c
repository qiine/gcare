/* Map prop (.PRP) parser. Token "PROP" starts a block; fields are line values:
 * model, collision, x, y, z, rotation. */
#include "prp.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <ctype.h>

static const char *skip_ws(const char *p, const char *end) {
    for (;;) {
        while (p < end && isspace((unsigned char)*p)) p++;
        if (p + 1 < end && p[0] == '/' && p[1] == '/') {
            while (p < end && *p != '\n') p++;
            continue;
        }
        return p;
    }
}

static int tok(const char **pp, const char *end, char *buf, int n) {
    const char *p = skip_ws(*pp, end);
    if (p >= end) return 0;
    int i = 0;
    while (p < end && !isspace((unsigned char)*p) && i < n - 1) buf[i++] = *p++;
    buf[i] = 0; *pp = p;
    return 1;
}

static int line(const char **pp, const char *end, char *buf, int n) {
    const char *p = skip_ws(*pp, end);
    if (p >= end) return 0;
    int i = 0;
    while (p < end && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = 0;
    for (char *c = buf; *c; c++) if (c[0] == '/' && c[1] == '/') { *c = 0; break; }
    while (i > 0 && isspace((unsigned char)buf[i - 1])) buf[--i] = 0;
    if (p < end && *p == '\n') p++;
    *pp = p;
    return 1;
}

int prp_parse(const char *data, size_t size, gc_prp_t *out) {
    out->count = 0;
    const char *p = data, *end = data + size;
    char t[128];
    while (tok(&p, end, t, sizeof t)) {
        if (strcasecmp(t, "PROP") != 0) continue;
        if (out->count >= GC_PRP_MAX_PROPS) return -1;
        gc_prop_t *pr = &out->props[out->count++];
        memset(pr, 0, sizeof *pr);
        if (!line(&p, end, pr->model, sizeof pr->model)) continue;
        if (!line(&p, end, pr->collision, sizeof pr->collision)) continue;
        char b[64];
        if (line(&p, end, b, sizeof b)) pr->x = strtof(b, NULL);
        if (line(&p, end, b, sizeof b)) pr->y = strtof(b, NULL);
        if (line(&p, end, b, sizeof b)) pr->z = strtof(b, NULL);
        if (line(&p, end, b, sizeof b)) pr->rotation = strtof(b, NULL);
    }
    return out->count;
}
