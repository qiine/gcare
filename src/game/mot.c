/* .MOT (LightWave motion) text parser. */
#include "mot.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static const char *skip_ws(const char *p, const char *end) {
    while (p < end && isspace((unsigned char)*p)) p++;
    return p;
}

/* read one whitespace-delimited token */
static int tok(const char **pp, const char *end, char *buf, int n) {
    const char *p = skip_ws(*pp, end);
    if (p >= end) return 0;
    int i = 0;
    while (p < end && !isspace((unsigned char)*p) && i < n - 1) buf[i++] = *p++;
    buf[i] = 0; *pp = p;
    return 1;
}

int mot_parse(const char *data, size_t size, gc_mot_t *out) {
    memset(out, 0, sizeof *out);
    const char *p = data, *end = data + size;
    char b[64];
    if (!tok(&p, end, b, sizeof b)) return 0;
    if (strcmp(b, "LWMO") == 0) {
        if (!tok(&p, end, b, sizeof b)) return 0;  /* magic consumed, next is version */
    }
    /* if no magic, b already holds the version line */
    out->version = atoi(b);
    if (!tok(&p, end, b, sizeof b)) return 0;
    out->channels = atoi(b);
    if (!tok(&p, end, b, sizeof b)) return 0;
    out->frames = atoi(b);
    if (out->frames < 0 || out->frames > GC_MOT_MAX_FRAMES) return 0;

    for (int f = 0; f < out->frames; f++) {
        gc_mot_frame_t *fr = &out->frame[f];
        for (int i = 0; i < 5; i++) {
            if (!tok(&p, end, b, sizeof b)) return 0;
            fr->header[i] = atoi(b);
        }
        int nc = out->channels < 9 ? out->channels : 9;
        for (int i = 0; i < 9; i++) {
            if (i < nc) {
                if (!tok(&p, end, b, sizeof b)) return 0;
                fr->channels[i] = strtof(b, NULL);
            } else {
                fr->channels[i] = 0.f;
            }
        }
    }
    return 1;
}
