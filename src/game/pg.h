#ifndef GC_PG_H
#define GC_PG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Particle generator (.PG) parser. Text format:
 *   TEXTURE <path>
 *   ANIM_TIME / V0 / VMAX / DELTA_V / START_SIZE / START_OPACITY /
 *   SPAWN_TIME / BLEND_TYPE <ADDITIVE|...>
 *   BEGIN_PHASE ... FINAL_SIZE / FINAL_OPACITY / TIME ... END_PHASE (repeated)
 * Original: FUN_0042fc70 (BEGIN_PARTICLE block in the EntModel parser). */

#define GC_PG_MAX_PHASES 32

typedef struct {
    float final_size, final_opacity, time;
} gc_pg_phase_t;

typedef struct {
    char  texture[256];
    float anim_time;
    float v0[3], vmax[3], delta_v;
    float start_size, start_opacity, spawn_time;
    char  blend_type[32];
    gc_pg_phase_t phases[GC_PG_MAX_PHASES];
    int   phase_count;
} gc_pg_t;

int pg_parse(const char *data, size_t size, gc_pg_t *out);

#ifdef __cplusplus
}
#endif

#endif
