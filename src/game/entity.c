/* CL_Entity: constructor + create, cleaned from FUN_004bb280 (ctor) and
 * FUN_004bb4f0 (Create) in the decomp. */
#include "entity.h"
#include "entdb.h"
#include "gc.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* The real entity struct is >= 0xd8 bytes with vtable at 0. We allocate a
 * padded struct and use the known offsets. */
typedef struct {
    void    *vtable;            /* +0x00 */
    void    *ent_def;           /* +0x04 */
    void    *weapon;            /* +0x08 */
    void    *model;             /* +0x0c */
    float    rand_anim;         /* +0x18 */
    uint8_t  team;              /* +0x20 */
    uint8_t  flag_21;           /* +0x21 */
    float    field_2e;          /* +0x2e */
    uint8_t  pad[0x38 - 0x2f];
    float    cur_pos[3];        /* +0x38,0x3c,0x40 */
    float    pos[3];            /* +0x44,0x48,0x4c (prev) */
    float    pos2[3];           /* +0x50,0x54,0x58 */
    float    dir[3];            /* +0x5c,0x60,0x64 */
    float    vel[3];            /* +0x68,0x6c,0x70 */
    float    vel2;              /* +0x74 */
    float    net_pos[3];        /* +0x78,0x7c,0x80 */
    float    net_dir[3];        /* +0x84,0x88,0x8c */
    uint8_t  pad3[0xd8 - 0x90];
    /* movement state (our extension beyond the original 0xd8 struct) */
    float    tgt[2];            /* move target x,z */
    int      has_target;
    float    speed;             /* current speed */
    float    heading;           /* current heading (radians) */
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
        e->cur_pos[0] = x; e->cur_pos[1] = y; e->cur_pos[2] = z;
    e->pos[0] = x; e->pos[1] = y; e->pos[2] = z;
    e->net_pos[0] = x; e->net_pos[1] = y; e->net_pos[2] = z;
    (void)ent_name;
    return (gc_entity_t *)e;
}

void entity_apply_update(gc_entity_t *e, const float pos[3], const float dir[3]) {
    entity_full_t *f = (entity_full_t *)e;
    /* prev = cur */
    f->pos[0] = f->cur_pos[0]; f->pos[1] = f->cur_pos[1]; f->pos[2] = f->cur_pos[2];
    /* cur = net */
    f->cur_pos[0] = pos[0]; f->cur_pos[1] = pos[1]; f->cur_pos[2] = pos[2];
    f->net_pos[0] = pos[0]; f->net_pos[1] = pos[1]; f->net_pos[2] = pos[2];
    f->net_dir[0] = dir[0]; f->net_dir[1] = dir[1]; f->net_dir[2] = dir[2];
    /* normalize dir to [0, 2pi) per FUN_004bb920 (fmod 2pi) */
    for (int i = 0; i < 3; i++) {
        float v = f->net_dir[i];
        while (v < 0) v += 2 * 3.14159265f;
        while (v >= 2 * 3.14159265f) v -= 2 * 3.14159265f;
        f->net_dir[i] = v;
    }
}

void entity_set_def(gc_entity_t *e, const gc_entdef_t *def) {
    ((entity_full_t *)e)->ent_def = (void *)def;
}
const gc_entdef_t *entity_get_def(const gc_entity_t *e) {
    return (const gc_entdef_t *)((const entity_full_t *)e)->ent_def;
}

void entity_destroy(gc_entity_t *e) {
    free(e);
}

float entity_speed(const gc_entity_t *e) {
    return ((const entity_full_t *)e)->speed;
}
void entity_pos(const gc_entity_t *e, float *x, float *y, float *z) {
    const entity_full_t *f = (const entity_full_t *)e;
    *x = f->cur_pos[0]; *y = f->cur_pos[1]; *z = f->cur_pos[2];
}

void entity_order_move(gc_entity_t *e, float tx, float tz) {
    entity_full_t *f = (entity_full_t *)e;
    f->tgt[0] = tx; f->tgt[1] = tz;
    f->has_target = 1;
}

/* step: accelerate toward max_speed, turn toward target at turn_speed,
 * move along heading. Model from ENT movement fields + FUN_004e8xxx grid. */
void entity_step(gc_entity_t *e, const gc_entdef_t *def, float dt) {
    entity_full_t *f = (entity_full_t *)e;
    if (!f->has_target || !def) return;
    float dx = f->tgt[0] - f->cur_pos[0];
    float dz = f->tgt[1] - f->cur_pos[2];
    float dist = sqrtf(dx * dx + dz * dz);
    if (dist < 0.5f) { f->has_target = 0; f->speed = 0; return; }
    float want = atan2f(dz, dx);
    /* turn toward want at turn_speed */
    float diff = want - f->heading;
    while (diff > 3.14159265f) diff -= 2 * 3.14159265f;
    while (diff < -3.14159265f) diff += 2 * 3.14159265f;
    float max_turn = def->turn_speed * dt;
    if (diff > max_turn) diff = max_turn;
    if (diff < -max_turn) diff = -max_turn;
    f->heading += diff;
    /* accelerate */
    f->speed += def->acceleration * dt;
    if (f->speed > def->max_speed) f->speed = def->max_speed;
    /* move: prev = cur, cur += step */
    f->pos[0] = f->cur_pos[0]; f->pos[1] = f->cur_pos[1]; f->pos[2] = f->cur_pos[2];
    f->cur_pos[0] += cosf(f->heading) * f->speed * dt;
    f->cur_pos[2] += sinf(f->heading) * f->speed * dt;
    f->net_pos[0] = f->cur_pos[0]; f->net_pos[1] = f->cur_pos[1]; f->net_pos[2] = f->cur_pos[2];
}
