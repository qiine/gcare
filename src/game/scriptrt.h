#ifndef GC_SCRIPTRT_H
#define GC_SCRIPTRT_H

#include "script.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Script runtime: executes actions with a game-context struct.
 * Handlers for the simple commands are real; complex ones (AddEntity,
 * CreateTrigger) call into the entity/trigger systems (stubs for now). */

typedef struct {
    int  message_shown;       /* MessageBox count */
    int  scripts_run;         /* RunScript count */
    char last_soundtrack[256];
    int  mission_result;      /* 0=none, 1=success, 2=fail, 3=end */
    int  entities_added;
    int  triggers_created;
    int  dropzones_added;
    int  tutorial_things;
    int  depth;               /* recursion guard for RunScript */
    /* real spawned entities (headless): */
    void *ents[512];
    int   ent_count;
} gc_gamectx_t;

/* Default dispatch table: maps command name -> handler. */
int scriptrt_exec(const gc_action_t *act, gc_script_db_t *db, gc_gamectx_t *ctx);

/* Set the entity DB used by the AddEntity handler (NULL = count only). */
void scriptrt_set_entdb(const void *entdb);

/* Run a named script. */
int scriptrt_run(gc_script_db_t *db, const char *name, gc_gamectx_t *ctx);

#ifdef __cplusplus
}
#endif

#endif
