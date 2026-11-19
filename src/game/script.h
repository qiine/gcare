#ifndef GC_SCRIPT_H
#define GC_SCRIPT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Mission script engine.
 *
 * Original: FUN_00515430 parses `SCRIPT <name> ... ENDSCRIPT` blocks into
 * action lists (FUN_00519100 per command, dispatched by numeric ID from the
 * table at 0x685984 via FUN_0051aeb0), FUN_005153d0 executes them.
 *
 * Recompiled: we dispatch by command NAME (behaviorally equivalent, no need
 * to preserve the original numeric IDs). sct.c builds the token tree; this
 * layer walks SCRIPT blocks and emits actions.
 */

#define GC_SCRIPT_MAX_SCRIPTS 256
#define GC_SCRIPT_MAX_ACTIONS 8192
#define GC_SCRIPT_MAX_ARGS 16
#define GC_SCRIPT_MAX_ARG_LEN 256

typedef struct {
    char command[GC_SCRIPT_MAX_ARG_LEN];          /* AddEntity, CreateTrigger, ... */
    char args[GC_SCRIPT_MAX_ARGS][GC_SCRIPT_MAX_ARG_LEN];  /* raw arg tokens */
    int  arg_count;
    int  line;
} gc_action_t;

typedef struct {
    char name[128];
    int  first_action;   /* index into actions[] */
    int  action_count;
} gc_script_t;

typedef struct {
    gc_script_t scripts[GC_SCRIPT_MAX_SCRIPTS];
    int script_count;
    gc_action_t actions[GC_SCRIPT_MAX_ACTIONS];
    int action_count;
} gc_script_db_t;

/* Handler for one action. Returns nonzero on success. */
typedef int (*gc_action_handler)(const gc_action_t *act, void *game);

/* Parse a .SCT buffer (token tree from sct.c) into script/action lists. */
int script_db_parse(const char *data, size_t size, gc_script_db_t *db);

/* Execute a named script with the given handler. Returns handler result. */
int script_run(gc_script_db_t *db, const char *name, gc_action_handler fn, void *game);

/* Look up a script by name. Returns index or -1. */
int script_find(const gc_script_db_t *db, const char *name);

#ifdef __cplusplus
}
#endif

#endif
