/* ENTCONFIGS.TXT parser: repeated [ENTCFG] blocks with 8 line-values. */
#include "entcfg.h"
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

int entcfg_parse(const char *data, size_t size, gc_entcfg_db_t *out) {
    out->count = 0;
    const char *p = data, *end = data + size;
    char l[512];
    gc_entcfg_t *cur = NULL;
    int field = 0;
    while (line(&p, end, l, sizeof l)) {
        if (l[0] == '\0') continue;
        if (strcasecmp(l, "[ENTCFG]") == 0) {
            if (out->count >= GC_ENTCFG_MAX) return -1;
            cur = &out->items[out->count++];
            memset(cur, 0, sizeof *cur);
            field = 0;
            continue;
        }
        if (!cur) continue;
        switch (field) {
        case 0: strncpy(cur->id, l, 63); break;
        case 1: strncpy(cur->entity, l, 127); break;
        case 2: cur->name_id = atoi(l); break;
        case 3: cur->desc_id = atoi(l); break;
        case 4: strncpy(cur->weapon, l, 127); break;
        case 5: strncpy(cur->armor, l, 127); break;
        case 6: cur->firepower = atoi(l); break;
        case 7: cur->armor_val = atoi(l); break;
        case 8: cur->speed = atoi(l); break;
        case 9: cur->range = atoi(l); break;
        }
        field++;
    }
    return out->count;
}

const gc_entcfg_t *entcfg_find(const gc_entcfg_db_t *db, const char *id) {
    for (int i = 0; i < db->count; i++)
        if (strcasecmp(db->items[i].id, id) == 0) return &db->items[i];
    return NULL;
}
