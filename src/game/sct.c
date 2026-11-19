/* Mission script (.SCT) parser: builds an indented token tree.
 * Each line contributes its tokens at the line's indent depth. */
#include "sct.h"
#include <string.h>
#include <strings.h>
#include <ctype.h>

typedef struct {
    const char *p, *end;
    int line;
} lex_t;

/* Read one line: returns indent (tab count, tabs=1 level... we count chars
 * of leading whitespace where tab = 4 spaces), and fills tokens.
 * We process line-by-line because indent defines tree structure. */

static int sct_new_node(gc_sct_t *t, const char *tok, int line) {
    if (t->count >= GC_SCT_MAX_NODES) return -1;
    gc_sct_node_t *n = &t->nodes[t->count];
    strncpy(n->token, tok, GC_SCT_MAX_TOKEN - 1);
    n->token[GC_SCT_MAX_TOKEN - 1] = '\0';
    n->line = line;
    n->child = -1;
    n->next = -1;
    return t->count++;
}

int sct_parse(const char *data, size_t size, gc_sct_t *out) {
    out->count = 0;
    out->root = -1;
    const char *p = data, *end = data + size;
    int line_no = 1;
    /* stack of (node index, indent) */
    int stack[GC_SCT_MAX_DEPTH];
    int indents[GC_SCT_MAX_DEPTH];
    int depth = 0;
    int last_top = -1;   /* last node at depth 0 */

    char line_buf[4096];
    while (p < end) {
        /* read one line */
        int n = 0;
        while (p < end && *p != '\n' && n < (int)sizeof(line_buf) - 1) line_buf[n++] = *p++;
        line_buf[n] = '\0';
        if (p < end && *p == '\n') p++;

        /* strip // comment */
        for (char *c = line_buf; *c; c++)
            if (c[0] == '/' && c[1] == '/') { *c = '\0'; break; }

        /* measure indent: tab = 1 level, else count leading spaces/4 */
        int indent = 0;
        char *s = line_buf;
        while (*s == '\t') { indent++; s++; }
        if (indent == 0) {
            int sp = 0;
            while (*s == ' ') { sp++; s++; }
            indent = sp / 4;
        }

        /* tokenize the rest */
        char *tok = s;
        while (*tok) {
            while (*tok && isspace((unsigned char)*tok)) tok++;
            if (!*tok) break;
            char *start = tok;
            while (*tok && !isspace((unsigned char)*tok)) tok++;
            if (*tok) *tok++ = '\0';

            int idx = sct_new_node(out, start, line_no);
            if (idx < 0) return -1;

            /* attach to tree: pop stack while top indent >= this indent */
            while (depth > 0 && indents[depth - 1] >= indent) depth--;
            if (depth == 0) {
                /* top level */
                if (out->root < 0) out->root = idx;
                else out->nodes[last_top].next = idx;
                last_top = idx;
            } else {
                int parent = stack[depth - 1];
                if (out->nodes[parent].child < 0) out->nodes[parent].child = idx;
                else {
                    int c = out->nodes[parent].child;
                    while (out->nodes[c].next >= 0) c = out->nodes[c].next;
                    out->nodes[c].next = idx;
                }
            }
            if (depth < GC_SCT_MAX_DEPTH) {
                stack[depth] = idx;
                indents[depth] = indent;
                depth++;
            }
        }
        line_no++;
    }
    return out->count;
}

int sct_child(const gc_sct_t *t, int idx, const char *name) {
    if (idx < 0) return -1;
    for (int c = t->nodes[idx].child; c >= 0; c = t->nodes[c].next)
        if (strcasecmp(t->nodes[c].token, name) == 0) return c;
    return -1;
}

int sct_next(const gc_sct_t *t, int idx, const char *name) {
    if (idx < 0) return -1;
    for (int c = t->nodes[idx].next; c >= 0; c = t->nodes[c].next)
        if (strcasecmp(t->nodes[c].token, name) == 0) return c;
    return -1;
}
