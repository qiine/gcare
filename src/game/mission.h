#ifndef GC_MISSION_H
#define GC_MISSION_H

#include <stddef.h>
#include <stdint.h>
#include "prp.h"
#include "sct.h"
#include "script.h"
#include "sqd.h"
#include "env.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Mission: aggregates all per-mission data files (the CL_Session::SetupWorld
 * equivalent, FUN_004a1640 + FUN_004e5950). */
typedef struct {
    char name[64];             /* e.g. "M1" */
    char dir[256];             /* VFS dir, e.g. "Missions/M1" */
    gc_env_t   env;
    gc_prp_t   props;
    gc_sqd_t   squad;
    gc_script_db_t scripts;
    /* binary: */
    uint8_t   *slp;            /* 512x512 slope grid */
    uint32_t   slp_size;
    uint8_t   *map_grid;       /* 128x128 */
    char       map_names[64][128];
    int        map_name_count;
    uint8_t    mis[64];        /* mission info header */
    uint32_t   mis_size;
    int        loaded_flags;   /* bitmask of what loaded */
} gc_mission_t;

#define GC_MISSION_LOADED_ENV  0x01
#define GC_MISSION_LOADED_PRP  0x02
#define GC_MISSION_LOADED_SCT  0x04
#define GC_MISSION_LOADED_SQD  0x08
#define GC_MISSION_LOADED_SLP  0x10
#define GC_MISSION_LOADED_MAP  0x20
#define GC_MISSION_LOADED_MIS  0x40

/* Load a mission by name from the VFS (root set via gc_vfs_set_root, mission
 * under <root>/Missions/<name>/). Returns bitmask of loaded parts, 0 on total
 * failure. All text parsers run on buffers read via FUN_00411830. */
int mission_load(const char *name, gc_mission_t *m);

#ifdef __cplusplus
}
#endif

#endif
