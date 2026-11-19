/* Trigger runtime: parses CreateTrigger actions into gc_trigger_t and
 * evaluates them per frame. Original: the CreateTrigger case in
 * FUN_00519100 + trigger checks in the session update. */
#include "trigger.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <math.h>

/* CreateTrigger arg layout (from .SCT files):
 *   arg0 = type (TeamEnterArea, Timer, ...), arg1 = name, arg2 = target script,
 *   then type-specific: team, point x, point z, range | timer | probability */
int trigger_db_build(const gc_script_db_t *scripts, gc_trigger_db_t *out) {
    out->count = 0;
    for (int i = 0; i < scripts->action_count && out->count < GC_TRIGGER_MAX; i++) {
        const gc_action_t *a = &scripts->actions[i];
        if (strcasecmp(a->command, "CreateTrigger") != 0) continue;
        gc_trigger_t *t = &out->items[out->count];
        memset(t, 0, sizeof *t);
        if (a->arg_count > 0) strncpy(t->type, a->args[0], sizeof t->type - 1);
        if (a->arg_count > 1) strncpy(t->name, a->args[1], sizeof t->name - 1);
        if (a->arg_count > 2) strncpy(t->target_script, a->args[2], sizeof t->target_script - 1);
        /* scan remaining args for numeric fields by position after target */
        for (int j = 3; j < a->arg_count; j++) {
            float v = strtof(a->args[j], NULL);
            if (strcasecmp(t->type, "Timer") == 0) t->timer = v;
            else if (strcasecmp(t->type, "Random") == 0) t->probability = (int)v;
            else if (strcasecmp(t->type, "TeamEnterArea") == 0 ||
                     strcasecmp(t->type, "EntityEnterArea") == 0 ||
                     strcasecmp(t->type, "AnyEntityEnterArea") == 0) {
                /* layout: team, point_x, point_z, range */
                if (j == 3) t->team = (int)v;
                else if (j == 4) t->point[0] = v;
                else if (j == 5) t->point[1] = v;
                else if (j == 6) t->range = v;
            }
        }
        out->count++;
    }
    return out->count;
}

int trigger_eval(gc_trigger_db_t *trigs, gc_script_db_t *scripts,
                 gc_gamectx_t *ctx, float dt,
                 int team, float team_x, float team_z) {
    int fired = 0;
    for (int i = 0; i < trigs->count; i++) {
        gc_trigger_t *t = &trigs->items[i];
        if (t->triggered) continue;
        int fire = 0;
        if (strcasecmp(t->type, "Timer") == 0) {
            t->timer -= dt;
            if (t->timer <= 0) fire = 1;
        } else if (strcasecmp(t->type, "TeamEnterArea") == 0 ||
                   strcasecmp(t->type, "AnyEntityEnterArea") == 0) {
            if (t->team == team || t->team == -1) {
                float dx = team_x - t->point[0], dz = team_z - t->point[1];
                if (sqrtf(dx * dx + dz * dz) <= t->range) fire = 1;
            }
        } else if (strcasecmp(t->type, "Random") == 0) {
            if ((rand() % 100) < t->probability) fire = 1;
        }
        /* WhenKilled/IsTriggered/UnderAttack/etc: set externally via t->triggered */
        if (fire) {
            t->triggered = 1;
            fired++;
            if (t->target_script[0]) scriptrt_run(scripts, t->target_script, ctx);
        }
    }
    return fired;
}
