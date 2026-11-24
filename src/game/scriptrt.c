/* Script runtime: name-based dispatch of .SCT actions.
 * Original dispatch was numeric (FUN_0051aeb0 table); we dispatch by name. */
#include "scriptrt.h"
#include "entdb.h"
#include "entity.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>

static const gc_entdb_t *g_entdb = NULL;

void scriptrt_set_entdb(const void *entdb) { g_entdb = (const gc_entdb_t *)entdb; }

int scriptrt_run(gc_script_db_t *db, const char *name, gc_gamectx_t *ctx) {
    if (ctx->depth > 8) return 0;   /* recursion guard */
    int idx = script_find(db, name);
    if (idx < 0) return 0;
    gc_script_t *sc = &db->scripts[idx];
    ctx->depth++;
    for (int i = 0; i < sc->action_count; i++)
        if (!scriptrt_exec(&db->actions[sc->first_action + i], db, ctx)) {
            ctx->depth--;
            return 0;
        }
    ctx->depth--;
    return 1;
}

/* join multi-token args into one string (args are separate tokens for
 * multi-word values like "MAIN SEIGE UNITS") */
static void join_args(const gc_action_t *act, int from, char *dst, int n) {
    dst[0] = 0;
    for (int i = from; i < act->arg_count && n > 1; i++) {
        int len = (int)strlen(dst);
        if (len > 0 && len < n - 1) dst[len++] = ' ';
        strncat(dst, act->args[i], n - len - 1);
    }
}

int scriptrt_exec(const gc_action_t *act, gc_script_db_t *db, gc_gamectx_t *ctx) {
    const char *c = act->command;
    if (strcasecmp(c, "RunScript") == 0) {
        char name[256]; join_args(act, 0, name, sizeof name);
        ctx->scripts_run++;
        scriptrt_run(db, name, ctx);   /* missing target script is non-fatal */
        return 1;
    }
    if (strcasecmp(c, "SoundTrack") == 0) {
        if (act->arg_count > 0) {
            strncpy(ctx->last_soundtrack, act->args[0], sizeof(ctx->last_soundtrack) - 1);
            ctx->last_soundtrack[sizeof(ctx->last_soundtrack) - 1] = 0;
        }
        return 1;
    }
    if (strcasecmp(c, "MessageBox") == 0) { ctx->message_shown++; return 1; }
    if (strcasecmp(c, "SucceedMission") == 0) { ctx->mission_result = 1; return 1; }
    if (strcasecmp(c, "FailMission") == 0)    { ctx->mission_result = 2; return 1; }
    if (strcasecmp(c, "EndMission") == 0)     { ctx->mission_result = 3; return 1; }
    if (strcasecmp(c, "AddEntity") == 0) {
        /* args: SQUAD, num_units, ENTITY, name, ent_id, team, weapon, x, y, z, rot */
        ctx->entities_added++;
        if (g_entdb && act->arg_count >= 10 && ctx->ent_count < 512) {
            const char *ent_id = act->args[4];
            int team = atoi(act->args[5]);
            float x = strtof(act->args[7], NULL);
            float y = strtof(act->args[8], NULL);
            float z = strtof(act->args[9], NULL);
            const gc_entdef_t *def = entdb_find(g_entdb, ent_id);
            gc_entity_t *e = entity_create(ent_id, act->arg_count > 6 ? act->args[6] : NULL,
                                           x, y, z, team);
            if (e) {
                entity_set_def(e, def);
                ctx->ents[ctx->ent_count++] = e;
            }
        }
        return 1;
    }
    if (strcasecmp(c, "CreateTrigger") == 0)  { ctx->triggers_created++; return 1; }
    if (strcasecmp(c, "SetDirectOrder") == 0) {
        ctx->direct_orders++;
        if (act->arg_count > 0) scriptrt_order_kind(act->args[0]);
        return 1;
    }
    if (strcasecmp(c, "SetBehaviour") == 0) {
        ctx->behaviours++;
        if (act->arg_count > 0) scriptrt_behaviour_kind(act->args[0]);
        return 1;
    }
    if (strcasecmp(c, "SetFallbackOrder") == 0) {
        ctx->fallback_orders++;
        if (act->arg_count > 0) scriptrt_fallback_kind(act->args[0]);
        return 1;
    }
    if (strcasecmp(c, "AddDropzone") == 0)    { ctx->dropzones_added++; return 1; }
    if (strcasecmp(c, "TutorialThing") == 0)  { ctx->tutorial_things++; return 1; }
    /* remaining commands: accepted, no-op for now */
    return 1;
}

int scriptrt_order_kind(const char *w) {
    if (!w) return -1;
    if (strcasecmp(w, "ATTACK") == 0) return ORDER_ATTACK;
    if (strcasecmp(w, "GUARD") == 0) return ORDER_GUARD;
    if (strcasecmp(w, "DEFEND") == 0) return ORDER_DEFEND;
    return -1;
}
int scriptrt_fallback_kind(const char *w) {
    if (!w) return -1;
    if (strcasecmp(w, "STAND_GROUND") == 0) return FB_STAND_GROUND;
    if (strcasecmp(w, "PATROL") == 0) return FB_PATROL;
    if (strcasecmp(w, "HOLD") == 0) return FB_HOLD;
    if (strcasecmp(w, "SCOUT") == 0) return FB_SCOUT;
    if (strcasecmp(w, "FOLLOW") == 0) return FB_FOLLOW;
    return -1;
}
int scriptrt_behaviour_kind(const char *w) {
    if (!w) return -1;
    if (strcasecmp(w, "AGGRESSIVE") == 0) return BEHAV_AGGRESSIVE;
    if (strcasecmp(w, "NORMAL") == 0) return BEHAV_NORMAL;
    if (strcasecmp(w, "CHICKEN") == 0) return BEHAV_CHICKEN;
    return -1;
}
