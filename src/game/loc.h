#ifndef GC_LOC_H
#define GC_LOC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Localization (.LOC) parser. Format: "<id>\t<text>" per entry; text may span
 * multiple lines until the next line starting with "<digits>\t". */

#define GC_LOC_MAX_ENTRIES 4096
#define GC_LOC_MAX_TEXT 2048

typedef struct {
    int id;
    char text[GC_LOC_MAX_TEXT];
} gc_loc_entry_t;

typedef struct {
    gc_loc_entry_t entries[GC_LOC_MAX_ENTRIES];
    int count;
} gc_loc_t;

/* Parse a .LOC buffer. Returns entry count, -1 if table full. */
int loc_parse(const char *data, size_t size, gc_loc_t *out);

/* Look up text by id; returns NULL if not found. */
const char *loc_get(const gc_loc_t *loc, int id);

#ifdef __cplusplus
}
#endif

#endif
