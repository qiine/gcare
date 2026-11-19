#ifndef GC_ENTDB_H
#define GC_ENTDB_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Entity definition database: parses .ENT files (token text, see
 * docs/ent-format.md) into typed structs. Original: FUN_004212c0 parser +
 * FUN_00420cd0 lookup over the DAT_0069c028 list. */

#define GC_ENTDB_MAX 512

typedef struct {
    char  name[128];        /* filename base, uppercased */
    char  mod_name[64];
    char  class_[16];       /* SQUAD / BUILDING */
    char  force[16];        /* CRAYVEN / WRATH / PHOENIX */
    char  branch[16];       /* INFANTRY / TANK / AERODYNE / FIXEDGUN / BUILDING */
    char  mover_type[16];   /* vehicle / hover */
    char  model[128];
    char  wreck_model[2][128];
    int   wreck_count;
    char  ambient_sound[64];
    char  sound_bank[64];
    int   max_units;
    int   default_team;
    int   name_loc_id;      /* localization id for Name */
    int   description_loc_id;
    float radius, height, pivot_height;
    float slope_mod[4];     /* count, x, height, z */
    float child_offset[3];
    float barrel_offset[3];
    float fire_offset[3];
    int   fire_offset_count;
    float turn_offset;
    float static_fire_dir[3];
    float aimer_x_limits[2];
    float aimer_y_limits[2];
    float acceleration, friction, max_speed, turn_speed, head_turn_speed;
    float slope_border;
    float view_range, perception, stealth, flying_height;
    int   projectile_protection, energy_protection, power;
    int   flags;            /* bit0 StayVisibleWhenSeen, bit1 UseAimer, ... */
} gc_entdef_t;

typedef struct {
    gc_entdef_t defs[GC_ENTDB_MAX];
    int count;
} gc_entdb_t;

#define GC_ENT_FLAG_STAY_VISIBLE  0x01
#define GC_ENT_FLAG_USE_AIMER     0x02
#define GC_ENT_FLAG_NO_TEAM_MARK  0x04
#define GC_ENT_FLAG_RADAR_SIGHT   0x08
#define GC_ENT_FLAG_HEALER        0x10
#define GC_ENT_FLAG_APC_LOADABLE  0x20
#define GC_ENT_FLAG_FLESH         0x40
#define GC_ENT_FLAG_NO_DEATH_FX   0x80

/* Parse one .ENT file into def. Returns 1 on success. */
int entdb_parse_file(const char *data, size_t size, const char *filename, gc_entdef_t *def);

/* Look up by name (case-insensitive). */
const gc_entdef_t *entdb_find(const gc_entdb_t *db, const char *name);

#ifdef __cplusplus
}
#endif

#endif
