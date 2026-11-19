/* Tech tree (.TEC) parser. Sections: [TECHLEVEL N ENTITIES|SPECIAL EQUIPMENT|WEAPONS],
 * each followed by one name per line until the next [ or EOF. */
#include "tec.h"
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>

int tec_parse(const char *data, size_t size, gc_tec_t *out) {
    memset(out, 0, sizeof *out);
    const char *p = data, *end = data + size;
    gc_tec_list_t *cur = NULL;

    char line[256];
    while (p < end) {
        /* read a line */
        int n = 0;
        while (p < end && *p != '\n' && n < (int)sizeof(line) - 1) line[n++] = *p++;
        line[n] = '\0';
        if (p < end && *p == '\n') p++;
        /* trim */
        while (n > 0 && isspace((unsigned char)line[n - 1])) line[--n] = '\0';
        char *s = line;
        while (*s && isspace((unsigned char)*s)) s++;
        if (*s == '\0' || (s[0] == '/' && s[1] == '/')) continue;

        if (s[0] == '[') {
            /* [TECHLEVEL N CATEGORY] */
            int lvl = 0;
            char cat[64] = {0};
            if (sscanf(s, "[TECHLEVEL %d %63[^]]", &lvl, cat) == 2) {
                if (lvl < 1 || lvl > GC_TEC_MAX_LEVELS) { cur = NULL; continue; }
                out->max_level = lvl > out->max_level ? lvl : out->max_level;
                gc_tec_level_t *L = &out->levels[lvl - 1];
                if (strcasecmp(cat, "ENTITIES") == 0) cur = &L->entities;
                else if (strcasecmp(cat, "SPECIAL EQUIPMENT") == 0) cur = &L->equipment;
                else if (strcasecmp(cat, "WEAPONS") == 0) cur = &L->weapons;
                else cur = NULL;
            } else {
                cur = NULL;
            }
            continue;
        }
        if (cur && cur->count < GC_TEC_MAX_NAMES) {
            strncpy(cur->names[cur->count], s, 127);
            cur->names[cur->count][127] = '\0';
            cur->count++;
        }
    }
    return out->max_level;
}
