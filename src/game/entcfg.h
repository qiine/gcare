#ifndef GC_ENTCFG_H
#define GC_ENTCFG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ENTCONFIGS.TXT parser: [ENTCFG] blocks mapping a short id (e.g. MARINE_B)
 * to the real entity (.ENT filename, e.g. cc_marine) + loc ids + weapon +
 * armor name + 4 rating values. */

#define GC_ENTCFG_MAX 512

typedef struct {
    char id[64];            /* MARINE_B */
    char entity[128];       /* cc_marine */
    int  name_id, desc_id;
    char weapon[128];
    char armor[128];
    int  firepower, armor_val, speed, range;
} gc_entcfg_t;

typedef struct {
    gc_entcfg_t items[GC_ENTCFG_MAX];
    int count;
} gc_entcfg_db_t;

int entcfg_parse(const char *data, size_t size, gc_entcfg_db_t *out);
const gc_entcfg_t *entcfg_find(const gc_entcfg_db_t *db, const char *id);

#ifdef __cplusplus
}
#endif

#endif
