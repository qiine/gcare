#ifndef GC_COMBAT_H
#define GC_COMBAT_H

#include <stdint.h>
#include "weapon.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Combat: projectile spawning from weapon defs.
 * Original: Entity::Fire = FUN_004fabd0 (builds matrices, computes fire
 * solution via FUN_004fe470, spawns CL_Projectile). */

typedef struct {
    const gc_weapon_t *weapon;
    float x, y, z;          /* spawn position */
    float dx, dy, dz;       /* direction (normalized) */
    float speed;            /* from mover StartSpeed/MaxSpeed */
    float damage;
    float blast_radius;
    int   mover_kind;       /* 0=ballistic, 1=rocket/homing, 2=dropbomb, 3=bullet */
    int   alive;
} gc_projectile_t;

/* Classify a weapon's mover type string into a kind. */
int combat_mover_kind(const char *mover_type);

/* Fire a weapon: spawn a projectile at (x,y,z) toward (dx,dy,dz).
 * Returns 1 and fills p, or 0 if the weapon can't fire. */
int combat_fire(const gc_weapon_t *w, float x, float y, float z,
                float dx, float dy, float dz, gc_projectile_t *p);

/* Advance a projectile by dt seconds (ballistic/rocket/dropbomb). */
void combat_step(gc_projectile_t *p, float dt);

#ifdef __cplusplus
}
#endif

#endif
