#ifndef GC_OBN_H
#define GC_OBN_H

#include <stddef.h>
#include <stdint.h>
#include "loc.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Mission text files (.OBN/.OBD): "//BEGIN TEXT <id>" ... "//END TEXT <id>"
 * with multi-line text. Parses into the same gc_loc_t table as .LOC. */
int obn_parse(const char *data, size_t size, gc_loc_t *out);

#ifdef __cplusplus
}
#endif

#endif
