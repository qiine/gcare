/* UI dialog parser: one widget per line, whitespace-split fields. */
#include "dialog.h"
#include <string.h>
#include <ctype.h>

int dialog_parse(const char *data, size_t size, gc_dialog_t *out) {
    out->count = 0;
    const char *p = data, *end = data + size;
    int line_no = 1;
    char line[4096];
    while (p < end) {
        int n = 0;
        while (p < end && *p != '\n' && n < (int)sizeof(line) - 1) line[n++] = *p++;
        line[n] = 0;
        if (p < end && *p == '\n') p++;
        if (n > 0 && line[n - 1] == '\r') line[--n] = 0;
        line_no++;
        /* strip // comment */
        for (char *c = line; *c; c++)
            if (c[0] == '/' && c[1] == '/') { *c = 0; break; }
        /* tokenize */
        gc_widget_t *w = NULL;
        char *s = line;
        while (*s) {
            while (*s && isspace((unsigned char)*s)) s++;
            if (!*s) break;
            char *start = s;
            while (*s && !isspace((unsigned char)*s)) s++;
            if (*s) *s++ = 0;
            if (!w) {
                if (out->count >= GC_DIALOG_MAX_WIDGETS) return -1;
                w = &out->widgets[out->count++];
                memset(w, 0, sizeof *w);
                strncpy(w->type, start, sizeof w->type - 1);
                w->line = line_no;
            } else if (w->field_count < GC_DIALOG_MAX_FIELDS) {
                strncpy(w->fields[w->field_count], start, GC_DIALOG_MAX_FIELD_LEN - 1);
                w->field_count++;
            }
        }
    }
    return out->count;
}
