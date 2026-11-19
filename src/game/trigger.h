#ifndef GC_TRIGGER_H
#define GC_TRIGGER_H

#include <stdint.h>
#include "script.h"
#include "scriptrt.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Trigger runtime for .SCT CreateTrigger blocks.
 * Types found in shipped data: WhenKilled, Timer, TeamEnterArea, IsTriggered,
 * EntityEnterArea, UnderAttack, CommandApcEnterArea, Random, NextButton,
 * AnyEntityEnterArea, CheckCampaignFlagSet, PlayerSquadInApc, Multi_TimeLimit. */

#define GC_TRIGGER_MAX 1024

typedef struct {
    char type[64];
    char name[128];
    char target_script[128];
    int  team;
    float point[2];      /* x,z for area triggers */
    float range;
    float timer;         /* Timer triggers */
    int  triggered;
    int  probability;    /* Random triggers */
} gc_trigger_t;

typedef struct {
    gc_trigger_t items[GC_TRIGGER_MAX];
    int count;
} gc_trigger_db_t;

/* Build triggers from a parsed script DB (all CreateTrigger actions). */
int trigger_db_build(const gc_script_db_t *scripts, gc_trigger_db_t *out);

/* Evaluate triggers against a game state; fires target scripts via scriptrt.
 * dt = frame seconds. team_x/team_z = team position for area checks. */
int trigger_eval(gc_trigger_db_t *trigs, gc_script_db_t *scripts,
                 gc_gamectx_t *ctx, float dt,
                 int team, float team_x, float team_z);

#ifdef __cplusplus
}
#endif

#endif
