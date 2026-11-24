/* Squad runtime: builds squads from .SQD records and spawns their members. */
#include "squad.h"
#include "entcfg.h"
#include <string.h>

/* resolve a .SQD entity id (MARINE_B) to the real .ENT def via ENTCONFIGS
 * (MARINE_B -> cc_marine), falling back to a direct entdb lookup. */
int squad_db_build(const gc_sqd_t *sqd, const gc_entdb_t *entdb,
                   const gc_entcfg_db_t *cfg, gc_squad_db_rt_t *out) {
    out->count = 0;
    for (int i = 0; i < sqd->count && out->count < GC_SQUAD_MAX; i++) {
        const gc_sqd_rec_t *src = &sqd->squads[i];
        gc_squad_rt_t *s = &out->squads[out->count];
        memset(s, 0, sizeof *s);
        strncpy(s->name, src->entity, sizeof s->name - 1);
        const gc_entdef_t *def = NULL;
        if (cfg) {
            const gc_entcfg_t *c = entcfg_find(cfg, src->entity);
            if (c && entdb) def = entdb_find(entdb, c->entity);
        }
        if (!def && entdb) def = entdb_find(entdb, src->entity);
        s->def = def;
        s->team = 0;
        s->member_count = 0;
        /* .SQD count 0/-1 means "use the ENT MaxUnits default" */
        s->desired_count = src->count > 0 ? src->count : (def ? def->max_units : 1);
        out->count++;
    }
    return out->count;
}

int squad_spawn(gc_squad_rt_t *s, float x, float y, float z) {
    if (!s) return 0;
    int want = s->desired_count;
    if (want < 1) want = 1;
    if (!s->def && want > 0) { /* no def: still count the slots */ return 0; }
    if (want > GC_SQUAD_MAX_MEMBERS) want = GC_SQUAD_MAX_MEMBERS;
    for (int i = 0; i < want && s->member_count < GC_SQUAD_MAX_MEMBERS; i++) {
        gc_entity_t *e = entity_create(s->name, NULL, x, y, z + i * 2.f, s->team);
        if (!e) break;
        entity_set_def(e, s->def);
        s->members[s->member_count++] = e;
    }
    return s->member_count;
}
