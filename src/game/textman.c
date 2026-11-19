/* TextMan: localization table wrapper. FUN_00420110(tm, id) = tm->strings[id]. */
#include "textman.h"
#include <string.h>

int textman_load(const char *data, size_t size, gc_textman_t *tm) {
    return loc_parse(data, size, &tm->loc);
}

const char *FUN_00420110(gc_textman_t *tm, int id) {
    if (!tm) return "";
    const char *s = loc_get(&tm->loc, id);
    return s ? s : "";
}
