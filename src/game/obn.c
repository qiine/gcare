/* .OBN/.OBD mission text parser: //BEGIN TEXT <id> ... //END TEXT <id> blocks. */
#include "obn.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

int obn_parse(const char *data, size_t size, gc_loc_t *out) {
    out->count = 0;
    const char *p = data, *end = data + size;
    char line[2048];
    gc_loc_entry_t *cur = NULL;
    while (p < end) {
        int n = 0;
        while (p < end && *p != '\n' && n < (int)sizeof(line) - 1) line[n++] = *p++;
        line[n] = 0;
        if (p < end && *p == '\n') p++;
        if (n > 0 && line[n - 1] == '\r') line[--n] = 0;
        char *s = line;
        while (*s && isspace((unsigned char)*s)) s++;
        if (strncmp(s, "//BEGIN TEXT", 12) == 0) {
            int id = atoi(s + 12);
            if (out->count >= GC_LOC_MAX_ENTRIES) return -1;
            cur = &out->entries[out->count++];
            cur->id = id;
            cur->text[0] = 0;
        } else if (strncmp(s, "//END TEXT", 10) == 0) {
            cur = NULL;
        } else if (cur && s[0] && !(s[0] == '/' && s[1] == '/')) {
            size_t len = strlen(cur->text);
            if (len > 0 && len + 1 < GC_LOC_MAX_TEXT - 1) {
                cur->text[len] = '\n'; cur->text[len + 1] = 0;
            }
            strncat(cur->text, s, GC_LOC_MAX_TEXT - 1 - strlen(cur->text));
        }
    }
    return out->count;
}
