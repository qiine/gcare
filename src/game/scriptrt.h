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
    /* orders applied via SetDirectOrder/SetBehaviour/SetFallbackOrder */
    int  direct_orders;    /* ATTACK=1, GUARD=2 per FUN_00515xxx parse */
    int  behaviours;       /* AGGRESSIVE/NORMAL/CHICKEN */
    int  fallback_orders;  /* STAND_GROUND=0, PATROL=1, SCOUT=3, FOLLOW=4 */
} gc_gamectx_t;

/* Order enums from the decompiled parsers (0x6863xx strings). */
enum { ORDER_DEFEND = 0, ORDER_ATTACK = 1, ORDER_GUARD = 2 };
enum { FB_STAND_GROUND = 0, FB_PATROL = 1, FB_HOLD = 2, FB_SCOUT = 3, FB_FOLLOW = 4 };
enum { BEHAV_AGGRESSIVE, BEHAV_NORMAL, BEHAV_CHICKEN };

/* Default dispatch table: maps command name -> handler. */
int scriptrt_exec(const gc_action_t *act, gc_script_db_t *db, gc_gamectx_t *ctx);

/* Set the entity DB used by the AddEntity handler (NULL = count only). */
void scriptrt_set_entdb(const void *entdb);

/* Classify order/behaviour words (from the 0x6863xx/0x685exx string tables). */
int scriptrt_order_kind(const char *word);       /* returns ORDER_* or -1 */
int scriptrt_fallback_kind(const char *word);    /* returns FB_* or -1 */
int scriptrt_behaviour_kind(const char *word);   /* returns BEHAV_* or -1 */

/* Run a named script. */
int scriptrt_run(gc_script_db_t *db, const char *name, gc_gamectx_t *ctx);

#ifdef __cplusplus
}
#endif

#endif
