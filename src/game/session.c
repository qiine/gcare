/* Headless game session: mission load + script start + per-frame step. */
#include "session.h"
#include "gc.h"
#include "entity.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>

extern int FUN_00411830(const char *path, unsigned int flags);
extern void FUN_00411e20(void);

static int load_entdb_dir(const char *root, gc_entdb_t *db) {
    gc_vfs_set_root(root);
    char dirpath[1024];
    snprintf(dirpath, sizeof dirpath, "%s/ENTFILES", root);
    DIR *d = opendir(dirpath);
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d)) && db->count < GC_ENTDB_MAX) {
        const char *dot = strrchr(e->d_name, '.');
        if (!dot || strcasecmp(dot, ".ENT") != 0) continue;
        char p[512];
        snprintf(p, sizeof p, "ENTFILES/%s", e->d_name);
        if (!FUN_00411830(p, 2)) continue;
        const uint32_t *sz = NULL;
        const uint8_t *data = gc_vfs_current(&sz);
        if (data && sz && entdb_parse_file((const char *)data, *sz, e->d_name, &db->defs[db->count]))
            db->count++;
        FUN_00411e20();
    }
    closedir(d);
    return db->count;
}

int session_load(gc_session_t *s, const char *root, const char *mission_name) {
    memset(s, 0, sizeof *s);
    gc_vfs_set_root(root);
    int flags = mission_load(mission_name, &s->mission);
    load_entdb_dir(root, &s->entdb);
    scriptrt_set_entdb(&s->entdb);
    trigger_db_build(&s->mission.scripts, &s->triggers);
    return flags;
}

int session_start(gc_session_t *s) {
    memset(&s->ctx, 0, sizeof s->ctx);
    return scriptrt_run(&s->mission.scripts, "START", &s->ctx);
}

int session_step(gc_session_t *s, float dt) {
    s->frame++;
    int fired = trigger_eval(&s->triggers, &s->mission.scripts, &s->ctx, dt, 0, 0, 0);
    /* step movement of all spawned entities that have an order */
    for (int i = 0; i < s->ctx.ent_count; i++) {
        gc_entity_t *e = (gc_entity_t *)s->ctx.ents[i];
        const gc_entdef_t *def = entity_get_def(e);
        if (def) entity_step(e, def, dt);
    }
    return fired;
}
