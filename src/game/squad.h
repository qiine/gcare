#ifndef GC_SQUAD_H
#define GC_SQUAD_H

#include "sqd.h"
#include "entdb.h"
#include "entcfg.h"
#include "entity.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Squad runtime: a squad is a group of entities of one type (from .SQD records
 * + script AddEntity). Original: Squad class (0x4a0000 area). */

#define GC_SQUAD_MAX_MEMBERS 32
#define GC_SQUAD_MAX 128

typedef struct {
    char name[128];                 /* squad display name */
    const gc_entdef_t *def;         /* entity type */
    gc_entity_t *members[GC_SQUAD_MAX_MEMBERS];
    int  member_count;
    int  desired_count;             /* from .SQD record */
    int  team;
    int  order;                     /* ORDER_* */
    int  behaviour;                 /* BEHAV_* */
} gc_squad_rt_t;

typedef struct {
    gc_squad_rt_t squads[GC_SQUAD_MAX];
    int count;
} gc_squad_db_rt_t;

/* Build squads from a parsed .SQD file + entity DB + ENTCONFIGS map (SQD ids
 * like MARINE_B resolve to real .ENT defs via ENTCONFIGS). */
int squad_db_build(const gc_sqd_t *sqd, const gc_entdb_t *entdb,
                   const gc_entcfg_db_t *cfg, gc_squad_db_rt_t *out);

/* Spawn all members of a squad at a position. */
int squad_spawn(gc_squad_rt_t *s, float x, float y, float z);

#ifdef __cplusplus
}
#endif

#endif
