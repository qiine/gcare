/* Mission environment (.ENV) parser: fixed-order value list, // comments name
 * each field. Token/line based like the other GC text configs. */
#include "env.h"
#include <string.h>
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

static int line_val(const char **pp, const char *end, char *buf, int n) {
    const char *p = skip_ws(*pp, end);
    if (p >= end) return 0;
    int i = 0;
    while (p < end && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = 0;
    while (i > 0 && isspace((unsigned char)buf[i - 1])) buf[--i] = 0;
    if (p < end && *p == '\n') p++;
    *pp = p;
    return 1;
}

static float fval(const char **pp, const char *end) {
    char b[128]; if (!line_val(pp, end, b, sizeof b)) return 0.f;
    return strtof(b, NULL);
}
static int ival(const char **pp, const char *end) {
    char b[128]; if (!line_val(pp, end, b, sizeof b)) return 0;
    return (int)strtol(b, NULL, 10);
}
static void sval(const char **pp, const char *end, char *dst, int n) {
    line_val(pp, end, dst, n);
}

int env_parse(const char *data, size_t size, gc_env_t *out) {
    memset(out, 0, sizeof *out);
    const char *p = data, *end = data + size;
    out->ambient[0] = ival(&p, end); out->ambient[1] = ival(&p, end); out->ambient[2] = ival(&p, end);
    out->fog_color[0] = ival(&p, end); out->fog_color[1] = ival(&p, end); out->fog_color[2] = ival(&p, end);
    out->fog_near = fval(&p, end);
    out->fog_far = fval(&p, end);
    out->sun_color[0] = ival(&p, end); out->sun_color[1] = ival(&p, end); out->sun_color[2] = ival(&p, end);
    out->sun_direction = fval(&p, end);
    out->sun_elevation = fval(&p, end);
    out->shadow_fade = fval(&p, end);
    sval(&p, end, out->sky_model, sizeof out->sky_model);
    out->sky_height = fval(&p, end);
    out->lens_flare = ival(&p, end);
    out->cloud_speed = fval(&p, end);
    out->playfield_x = fval(&p, end);
    out->playfield_z = fval(&p, end);
    out->playfield_aspect = fval(&p, end);
    sval(&p, end, out->texture_style, sizeof out->texture_style);
    return 1;
}
