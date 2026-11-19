#ifndef GC_SCT_H
#define GC_SCT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Mission script (.SCT) parser: indented token tree.
 *
 * Format: `SCRIPT <name>` ... `ENDSCRIPT` blocks containing commands
 * (AddDropzone, CreateTrigger, RunScript, AddEntity, TutorialThing, ...)
 * with nested sub-fields. Indentation defines nesting; `//` comments.
 * Values may be multi-word lines ("DROPSCRIPT 1" is two tokens at same level,
 * but "MAIN SEIGE UNITS" as a target-script name spans words on one line).
 */

#define GC_SCT_MAX_NODES 65536
#define GC_SCT_MAX_DEPTH 16
#define GC_SCT_MAX_TOKEN 256

typedef struct gc_sct_node {
    char token[GC_SCT_MAX_TOKEN];   /* the token text */
    int  line;                       /* source line */
    int  child;                      /* index of first child, -1 if none */
    int  next;                       /* index of next sibling, -1 if none */
} gc_sct_node_t;

typedef struct {
    gc_sct_node_t nodes[GC_SCT_MAX_NODES];
    int count;
    int root;   /* index of first top-level node */
} gc_sct_t;

/* Parse a .SCT buffer into a node tree. Returns node count, -1 if full. */
int sct_parse(const char *data, size_t size, gc_sct_t *out);

/* Find first child of node `idx` whose token matches `name` (case-insens). */
int sct_child(const gc_sct_t *t, int idx, const char *name);
/* Find next sibling of `idx` matching `name`. */
int sct_next(const gc_sct_t *t, int idx, const char *name);

#ifdef __cplusplus
}
#endif

#endif
