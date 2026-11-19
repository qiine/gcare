#ifndef GC_WEAPON_H
#define GC_WEAPON_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Weapon definition parsed from MANAGEMENTDATA/WEAPONS.TXT.
 * Schema reverse engineered from the data file (245 BEGIN WEAPON blocks)
 * and the decompiled WeaponData::Load (FUN_00425b50 @ 0x425b50). */

typedef struct {
    char model_name[128];   /* EntModel -> ModelName */
    char effect_sound[64];  /* EffectSound value */
    float time_to_live;
} gc_hit_effect_t;

typedef struct {
    char short_name[128];
    int  long_name;         /* localization id */
    float accuracy;
    float range;
    float damage;
    float damage_multiplier;
    float reload_time;
    int  burst_count;
    float burst_delay;
    float blast_radius;
    int  ground_attack_flag;
    int  air_attack_flag;
    int  spec_weapon_flag;
    int  spec_weapon_icon;
    int  charges;
    char spawn_sound[64];   /* enum: DropBomb, Energy2, Rocket, ... */
    int  special_behavior_id;
    float min_fire_range;
    char type[64];          /* e.g. "TACTICAL BOMBS" */
    char unit[128];         /* entity that carries it */
    gc_hit_effect_t ground_hit;
    char expire_effect[64];
    gc_hit_effect_t metal_hit;
    gc_hit_effect_t flesh_hit;
    /* MOVER block */
    char mover_type[64];
    float mover_blast_radius;
    float mover_speed, mover_start_speed, mover_accel, mover_max_speed;
    float mover_brake_factor, mover_track_delay;
    float mover_spin_offset, mover_spin_speed;
    int  mover_high_or_low;
    int  mover_homing;
    /* REPTYPE block */
    char rep_type[64];
    char rep_3d_object[128];
    char rep_texture[64];
    float rep_spawn_interval, rep_particle_lifetime, rep_particle_size;
    float rep_particle_distortion, rep_trail_lifetime, rep_trail_size;
} gc_weapon_t;

#define GC_MAX_WEAPONS 256

typedef struct {
    gc_weapon_t weapons[GC_MAX_WEAPONS];
    int count;
} gc_weapon_db_t;

/* Parse a WEAPONS.TXT buffer into db. Returns number of weapons, -1 on error. */
int weapon_db_parse(const char *data, size_t size, gc_weapon_db_t *db);

#ifdef __cplusplus
}
#endif

#endif
