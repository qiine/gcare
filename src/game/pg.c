/* Particle generator (.PG) parser: key/value lines + BEGIN_PHASE blocks. */
#include "pg.h"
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

/* value = rest of line after the key token */
static int rest_of_line(const char **pp, const char *end, char *buf, int n) {
    const char *p = *pp;
    while (p < end && (*p == ' ' || *p == '\t')) p++;
    int i = 0;
    while (p < end && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = 0;
    while (i > 0 && isspace((unsigned char)buf[i - 1])) buf[--i] = 0;
    if (p < end && *p == '\n') p++;
    *pp = p;
    return 1;
}

static float f1(const char **pp, const char *end) {
    char b[128]; return rest_of_line(pp, end, b, sizeof b) ? strtof(b, NULL) : 0.f;
}
static void s1(const char **pp, const char *end, char *dst, int n) {
    if (!rest_of_line(pp, end, dst, n)) dst[0] = 0;
}

int pg_parse(const char *data, size_t size, gc_pg_t *out) {
    memset(out, 0, sizeof *out);
    const char *p = data, *end = data + size;
    char k[128], v[256];
    gc_pg_phase_t *phase = NULL;

    while (tok(&p, end, k, sizeof k)) {
        if (strcasecmp(k, "BEGIN_PHASE") == 0) {
            if (out->phase_count < GC_PG_MAX_PHASES)
                phase = &out->phases[out->phase_count++];
            continue;
        }
        if (strcasecmp(k, "END_PHASE") == 0) { phase = NULL; continue; }

        if (phase) {
            if (strcasecmp(k, "FINAL_SIZE") == 0) phase->final_size = f1(&p, end);
            else if (strcasecmp(k, "FINAL_OPACITY") == 0) phase->final_opacity = f1(&p, end);
            else if (strcasecmp(k, "TIME") == 0) phase->time = f1(&p, end);
            else rest_of_line(&p, end, v, sizeof v);  /* skip unknown phase key */
            continue;
        }
        if (strcasecmp(k, "TEXTURE") == 0) s1(&p, end, out->texture, sizeof out->texture);
        else if (strcasecmp(k, "ANIM_TIME") == 0) out->anim_time = f1(&p, end);
        else if (strcasecmp(k, "V0") == 0 || strcasecmp(k, "VMAX") == 0) {
            float *dst = strcasecmp(k, "V0") == 0 ? out->v0 : out->vmax;
            rest_of_line(&p, end, v, sizeof v);
            const char *q = v;
            for (int i = 0; i < 3; i++) {
                while (*q == ' ') q++;
                dst[i] = strtof(q, (char **)&q);
            }
        }
        else if (strcasecmp(k, "DELTA_V") == 0) out->delta_v = f1(&p, end);
        else if (strcasecmp(k, "START_SIZE") == 0) out->start_size = f1(&p, end);
        else if (strcasecmp(k, "START_OPACITY") == 0) out->start_opacity = f1(&p, end);
        else if (strcasecmp(k, "SPAWN_TIME") == 0) out->spawn_time = f1(&p, end);
        else if (strcasecmp(k, "BLEND_TYPE") == 0) s1(&p, end, out->blend_type, sizeof out->blend_type);
        else rest_of_line(&p, end, v, sizeof v);  /* skip unknown key */
    }
    return 1;
}
