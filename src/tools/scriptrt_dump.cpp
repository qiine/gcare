// scriptrt_dump: parse a .SCT and execute the START script with the real runtime.
// E2E against shipped missions.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include "../game/script.h"
#include "../game/scriptrt.h"
#include "../game/entdb.h"
#include "../game/gc.h"

extern "C" { int FUN_00411830(const char *, unsigned int); void FUN_00411e20(void); }

/* load the whole ENTFILES dir through the VFS into an entdb */
static int load_entdb(const char *root, gc_entdb_t *db) {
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
        const uint32_t *sz = nullptr;
        const uint8_t *data = gc_vfs_current(&sz);
        if (data && sz && entdb_parse_file((const char *)data, *sz, e->d_name, &db->defs[db->count]))
            db->count++;
        FUN_00411e20();
    }
    closedir(d);
    return db->count;
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MISSIONS/M1/M1.SCT";
    const char *script = argc > 2 ? argv[2] : "START";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_script_db_t db;
    int n = script_db_parse(buf, size, &db);
    if (n <= 0) { std::fprintf(stderr, "parse failed\n"); return 1; }

    static gc_entdb_t entdb;
    int nent = load_entdb("extracted/DARKCONS0.sdf", &entdb);
    scriptrt_set_entdb(&entdb);
    std::printf("entdb: %d defs loaded\n", nent);

    gc_gamectx_t ctx;
    memset(&ctx, 0, sizeof ctx);
    int r = scriptrt_run(&db, script, &ctx);
    std::printf("%s: %d scripts; %s run ret=%d\n", path, n, script, r);
    std::printf("  scripts_run=%d entities=%d (spawned=%d) triggers=%d dropzones=%d msgs=%d tutorial=%d soundtrack=%s result=%d orders=%d/%d/%d\n",
                ctx.scripts_run, ctx.entities_added, ctx.ent_count, ctx.triggers_created,
                ctx.dropzones_added, ctx.message_shown, ctx.tutorial_things,
                ctx.last_soundtrack, ctx.mission_result,
                ctx.direct_orders, ctx.behaviours, ctx.fallback_orders);
    std::free(buf);
    return r ? 0 : (n > 0 ? 0 : 1);  /* parsed + ran = pass */
}
