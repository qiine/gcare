#ifndef GC_ENTITY_H
#define GC_ENTITY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "entdb.h"  /* gc_entdef_t */

/* CL_Entity — the core game object (units, buildings, projectiles).
 * Layout from FUN_004bb280 (ctor) / FUN_004bb4f0 (Create) in the decomp.
 * Vtable at PTR_FUN_00611fe4. Struct >= 0xd8 bytes. */
typedef struct gc_entity {
    void    *vtable;            /* +0x00 */
    void    *owner;             /* +0x04? set later to ent type (FUN_00420cd0 result at +4) */
    void    *weapon;            /* +0x08 weapon data (FUN_00427680 result) */
    void    *model;             /* +0x0c */
    float    rand_anim;         /* +0x18: rand()%10000 * scale */
    uint8_t  team;              /* +0x20: 0xff = none */
    uint8_t  flag_21;           /* +0x21 */
    float    field_2e;          /* +0x2e: from g_config+0x198 */
    /* ... many more fields up to 0xd4 ... */
    float    pos[3];            /* +0x44,0x48,0x4c: x,y,z */
    float    pos2[3];           /* +0x50,0x54,0x58 */
    float    pos_copy[3];       /* +0x78,0x7c,0x80 = copy of pos */
    float    pos_copy2[3];      /* +0x84,0x88,0x8c */
} gc_entity_t;

/* Create an entity of the given type name at position. Returns NULL on error.
 * Cleaned from FUN_004bb4f0 (CL_Entity::Create). */
gc_entity_t *entity_create(const char *ent_name, const char *weapon_name,
                           float x, float y, float z, int team);
/* attach the entity definition (movement/combat stats) to a spawned entity */
void entity_set_def(gc_entity_t *e, const gc_entdef_t *def);
const gc_entdef_t *entity_get_def(const gc_entity_t *e);
void entity_destroy(gc_entity_t *e);

/* Movement (from ENT MoverType/Acceleration/MaxSpeed/TurnSpeed fields).
 * Order the entity to move to (tx,tz); step with dt seconds. */
void entity_order_move(gc_entity_t *e, float tx, float tz);
void entity_step(gc_entity_t *e, const gc_entdef_t *def, float dt);
/* current speed/heading accessors for tests */
float entity_speed(const gc_entity_t *e);
void entity_pos(const gc_entity_t *e, float *x, float *y, float *z);

#ifdef __cplusplus
}
#endif

#endif
