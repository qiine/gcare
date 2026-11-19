#ifndef GC_TEXTMAN_H
#define GC_TEXTMAN_H

#include "loc.h"

#ifdef __cplusplus
extern "C" {
#endif

/* TextMan: the game's localization table (FUN_00420110 = textman->strings[id]).
 * Loaded from LOCALIZATION .LOC files (id TAB text). */
typedef struct {
    gc_loc_t loc;
} gc_textman_t;

/* Load a .LOC buffer into the textman. Returns entry count. */
int textman_load(const char *data, size_t size, gc_textman_t *tm);

/* FUN_00420110: get localized string by id. Returns "" if missing. */
const char *FUN_00420110(gc_textman_t *tm, int id);

#ifdef __cplusplus
}
#endif

#endif
