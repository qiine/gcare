#ifndef GC_TEC_H
#define GC_TEC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Tech tree (.TEC) parser. Format: [TECHLEVEL N CATEGORY] sections followed
 * by one name per line. Categories: ENTITIES, SPECIAL EQUIPMENT, WEAPONS. */

#define GC_TEC_MAX_LEVELS 12
#define GC_TEC_MAX_NAMES 256

typedef struct {
    char names[GC_TEC_MAX_NAMES][128];
    int count;
} gc_tec_list_t;

typedef struct {
    gc_tec_list_t entities;   /* [TECHLEVEL N ENTITIES] */
    gc_tec_list_t equipment;  /* [TECHLEVEL N SPECIAL EQUIPMENT] */
    gc_tec_list_t weapons;    /* [TECHLEVEL N WEAPONS] */
} gc_tec_level_t;

typedef struct {
    gc_tec_level_t levels[GC_TEC_MAX_LEVELS];  /* index 0 = techlevel 1 */
    int max_level;
} gc_tec_t;

/* Parse a .TEC buffer. Returns max tech level found, -1 on error. */
int tec_parse(const char *data, size_t size, gc_tec_t *out);

#ifdef __cplusplus
}
#endif

#endif
