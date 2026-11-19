#ifndef GC_PRP_H
#define GC_PRP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Map prop (.PRP) parser. Repeated PROP blocks:
 *   PROP / type(line) / collision(line) / pos x,y,z (3 lines) / rotation(line) */

#define GC_PRP_MAX_PROPS 65536

typedef struct {
    char model[128];
    char collision[64];
    float x, y, z;
    float rotation;
} gc_prop_t;

typedef struct {
    gc_prop_t props[GC_PRP_MAX_PROPS];
    int count;
} gc_prp_t;

int prp_parse(const char *data, size_t size, gc_prp_t *out);

#ifdef __cplusplus
}
#endif

#endif
