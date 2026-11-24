#ifndef GC_SQD_H
#define GC_SQD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Squad file (.SQD) parser. Format:
 *   [FORCE]                    (CRAYVEN / WRATH / PHOENIX)
 *   SQUAD <entity> <weapon> <equip1> <equip2> <count>   (repeated)
 * Lines are plain tokens, one value per line, blank lines between records. */

#define GC_SQD_MAX_SQUADS 128
#define GC_SQD_MAX_FORCES 4

typedef struct {
    char entity[128];
    char weapon[128];
    char equip1[128];
    char equip2[128];
    int  count;
} gc_sqd_rec_t;

typedef struct {
    char force[32];                 /* from [FORCE] header */
    gc_sqd_rec_t squads[GC_SQD_MAX_SQUADS];
    int count;
} gc_sqd_t;

int sqd_parse(const char *data, size_t size, gc_sqd_t *out);

#ifdef __cplusplus
}
#endif

#endif
