/* Localization (.LOC) parser: "<id>\t<text>" entries, multi-line text. */
#include "loc.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

int loc_parse(const char *data, size_t size, gc_loc_t *out) {
    out->count = 0;
    const char *p = data, *end = data + size;
    gc_loc_entry_t *cur = NULL;

    char line[GC_LOC_MAX_TEXT];
    while (p < end) {
        int n = 0;
        while (p < end && *p != '\n' && n < (int)sizeof(line) - 1) line[n++] = *p++;
        line[n] = '\0';
        if (p < end && *p == '\n') p++;
        /* strip trailing \r */
        if (n > 0 && line[n - 1] == '\r') line[--n] = '\0';

        /* does this line start a new entry? "<digits>\t" */
        const char *q = line;
        int id = 0, digits = 0;
        while (isdigit((unsigned char)*q)) { id = id * 10 + (*q - '0'); q++; digits++; }
        if (digits > 0 && *q == '\t') {
            if (out->count >= GC_LOC_MAX_ENTRIES) return -1;
            cur = &out->entries[out->count++];
            cur->id = id;
            cur->text[0] = '\0';
            q++;  /* skip tab */
            strncpy(cur->text, q, GC_LOC_MAX_TEXT - 1);
            cur->text[GC_LOC_MAX_TEXT - 1] = '\0';
        } else if (cur) {
            /* continuation line: append with \n */
            size_t len = strlen(cur->text);
            if (len + 1 < GC_LOC_MAX_TEXT - 1) {
                cur->text[len] = '\n';
                cur->text[len + 1] = '\0';
                strncat(cur->text, line, GC_LOC_MAX_TEXT - 1 - strlen(cur->text));
            }
        }
    }
    return out->count;
}

const char *loc_get(const gc_loc_t *loc, int id) {
    for (int i = 0; i < loc->count; i++)
        if (loc->entries[i].id == id) return loc->entries[i].text;
    return NULL;
}
