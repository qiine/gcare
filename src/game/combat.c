/* Combat: projectile spawn + step. Cleaned from Entity::Fire (FUN_004fabd0)
 * and the MOVER block semantics in WEAPONS.TXT. */
#include "combat.h"
#include <string.h>
#include <strings.h>
#include <math.h>

int combat_mover_kind(const char *mover_type) {
    if (!mover_type || !*mover_type) return 3;
    if (strcasecmp(mover_type, "DropBomb") == 0) return 2;
    if (strcasecmp(mover_type, "Rocket") == 0 || strcasecmp(mover_type, "Homing") == 0) return 1;
    if (strcasecmp(mover_type, "Bullet") == 0) return 3;
    if (strcasecmp(mover_type, "Ballistic") == 0) return 0;
    return 3;  /* default: hitscan-ish bullet */
}

int combat_fire(const gc_weapon_t *w, float x, float y, float z,
                float dx, float dy, float dz, gc_projectile_t *p) {
    if (!w || !p) return 0;
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len < 1e-6f) { dx = 0; dy = 0; dz = 1; len = 1; }
    memset(p, 0, sizeof *p);
    p->weapon = w;
    p->x = x; p->y = y; p->z = z;
    p->dx = dx / len; p->dy = dy / len; p->dz = dz / len;
    p->damage = w->damage * w->damage_multiplier;
    p->blast_radius = w->mover_blast_radius > 0 ? w->mover_blast_radius : w->blast_radius;
    p->mover_kind = combat_mover_kind(w->mover_type);
    /* speed: StartSpeed if set, else MaxSpeed, else 0 (hitscan) */
    p->speed = w->mover_start_speed > 0 ? w->mover_start_speed
             : w->mover_max_speed > 0 ? w->mover_max_speed : 0;
    p->alive = 1;
    return 1;
}

void combat_step(gc_projectile_t *p, float dt) {
    if (!p || !p->alive) return;
    switch (p->mover_kind) {
    case 2:  /* dropbomb: falls straight down */
        p->y -= p->speed * dt;
        break;
    case 0:  /* ballistic: gravity on dy */
        p->dy -= 9.8f * dt;
        p->x += p->dx * p->speed * dt;
        p->y += p->dy * p->speed * dt;
        p->z += p->dz * p->speed * dt;
        break;
    default: /* rocket/bullet: straight line */
        p->x += p->dx * p->speed * dt;
        p->y += p->dy * p->speed * dt;
        p->z += p->dz * p->speed * dt;
        break;
    }
    /* out of range -> dead */
    if (p->weapon && p->weapon->range > 0) {
        float d = sqrtf(p->x * p->x + p->y * p->y + p->z * p->z);
        if (d > p->weapon->range) p->alive = 0;
    }
    if (p->y < 0) p->alive = 0;  /* hit ground */
}
