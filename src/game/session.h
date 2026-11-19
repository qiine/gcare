#ifndef GC_SESSION_H
#define GC_SESSION_H

#include "mission.h"
#include "entdb.h"
#include "trigger.h"
#include "scriptrt.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Headless game session: loads a mission, builds entdb/trigger/script DBs,
 * runs the START script, then steps N frames of movement+triggers.
 * This is the CL_Session per-frame update in headless form. */
typedef struct {
    gc_mission_t   mission;
    gc_entdb_t     entdb;
    gc_trigger_db_t triggers;
    gc_gamectx_t   ctx;
    int            frame;
} gc_session_t;

/* Load mission + entdb (root = extracted archive dir). Returns loaded flags. */
int session_load(gc_session_t *s, const char *root, const char *mission_name);

/* Run the mission's START script. */
int session_start(gc_session_t *s);

/* Step one frame (dt seconds): triggers + entity movement. Returns triggers fired. */
int session_step(gc_session_t *s, float dt);

#ifdef __cplusplus
}
#endif

#endif
