/* CL_Entity: constructor + create, cleaned from FUN_004bb280 (ctor) and
 * FUN_004bb4f0 (Create) in the decomp. */
#include "entity.h"
#include "entdb.h"
#include "gc.h"
#include <stdlib.h>
#include <string.h>

/* The real entity struct is >= 0xd8 bytes with vtable at 0. We allocate a
 * padded struct and use the known offsets. */
typedef struct {
    void    *vtable;            /* +0x00 */
    void    *ent_def;           /* +0x04 entity type (FUN_00420cd0 result) */
    void    *weapon;            /* +0x08 */
    void    *model;             /* +0x0c */
    float    rand_anim;         /* +0x18 */
    uint8_t  team;              /* +0x20 */
    uint8_t  flag_21;           /* +0x21 */
    float    field_2e;          /* +0x2e */
    uint8_t  pad[0x44 - 0x2f];
    float    pos[3];            /* +0x44 */
    float    dir[3];            /* +0x50 */
    uint8_t  pad2[0x78 - 0x5c];
    float    pos_copy[3];       /* +0x78 */
    float    pos_copy2[3];      /* +0x84 */
    uint8_t  pad3[0xd8 - 0x90];
} entity_full_t;

/* default config value at g_config+0x198 used for field_2e (FUN_004bb280) */
extern gc_config_t *g_config;

gc_entity_t *entity_create(const char *ent_name, const char *weapon_name,
                           float x, float y, float z, int team) {
    (void)weapon_name;
    entity_full_t *e = (entity_full_t *)calloc(1, sizeof(entity_full_t));
    if (!e) return NULL;
    /* vtable set by the real renderer later; leave NULL headless */
    e->rand_anim = (float)(rand() % 10000) * 0.0001f;   /* _DAT_0061168c ~ 1e-4 */
    if (g_config) {
        float v;
        memcpy(&v, (const uint8_t *)g_config + 0x198, sizeof v);
        e->field_2e = v;
    }
    e->team = (uint8_t)(team < 0 ? 0xff : team);
    e->pos[0] = x; e->pos[1] = y; e->pos[2] = z;
    e->pos_copy[0] = x; e->pos_copy[1] = y; e->pos_copy[2] = z;
    /* ent_def resolved by caller via entdb_find; stored here for convenience */
    (void)ent_name;
    return (gc_entity_t *)e;
}

void entity_destroy(gc_entity_t *e) {
    free(e);
}
