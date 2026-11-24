/* Squad file (.SQD) parser: [FORCE] header, then SQUAD records of 5 lines. */
#include "sqd.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <ctype.h>

int sqd_parse(const char *data, size_t size, gc_sqd_t *out) {
    memset(out, 0, sizeof *out);
    const char *p = data, *end = data + size;
    char line[256];
    gc_sqd_rec_t *cur = NULL;
    int field = 0;

    while (p < end) {
        int n = 0;
        while (p < end && *p != '\n' && n < (int)sizeof(line) - 1) line[n++] = *p++;
        line[n] = '\0';
        if (p < end && *p == '\n') p++;
        if (n > 0 && line[n - 1] == '\r') line[--n] = '\0';
        /* trim */
        char *s = line;
        while (*s && isspace((unsigned char)*s)) s++;
        char *e = s + strlen(s);
        while (e > s && isspace((unsigned char)e[-1])) *--e = '\0';
        if (*s == '\0') continue;
        if (s[0] == '/' && s[1] == '/') continue;

        if (s[0] == '[') {
            /* [FORCE] */
            char *close = strchr(s, ']');
            if (close) {
                *close = '\0';
                strncpy(out->force, s + 1, sizeof(out->force) - 1);
            }
            cur = NULL;
            continue;
        }
        if (strcasecmp(s, "SQUAD") == 0) {
            if (out->count >= GC_SQD_MAX_SQUADS) return -1;
            cur = &out->squads[out->count++];
            memset(cur, 0, sizeof *cur);
            field = 0;
            continue;
        }
        if (!cur) continue;
        switch (field) {
        case 0: strncpy(cur->entity, s, sizeof(cur->entity) - 1); break;
        case 1: strncpy(cur->weapon, s, sizeof(cur->weapon) - 1); break;
        case 2: strncpy(cur->equip1, s, sizeof(cur->equip1) - 1); break;
        case 3: strncpy(cur->equip2, s, sizeof(cur->equip2) - 1); break;
        case 4: cur->count = (int)strtol(s, NULL, 10); cur = NULL; break;
        }
        field++;
    }
    return out->count;
}
