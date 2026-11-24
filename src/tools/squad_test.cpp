// squad_test: build squads from M1.SQD + ENTFILES, spawn them, verify members.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include "../game/gc.h"
#include "../game/entdb.h"
#include "../game/entcfg.h"
#include "../game/sqd.h"
#include "../game/squad.h"

extern "C" { int FUN_00411830(const char *, unsigned int); void FUN_00411e20(void); }

int main(int argc, char **argv) {
    const char *root = argc > 1 ? argv[1] : "extracted/DARKCONS0.sdf";
    gc_vfs_set_root(root);

    /* load entdb */
    static gc_entdb_t entdb;
    DIR *d = opendir("extracted/DARKCONS0.sdf/ENTFILES");
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *dot = strrchr(e->d_name, '.');
        if (!dot || strcasecmp(dot, ".ENT")) continue;
        char p[512];
        snprintf(p, sizeof p, "ENTFILES/%s", e->d_name);
        if (!FUN_00411830(p, 2)) continue;
        const uint32_t *sz = nullptr;
        const uint8_t *data = gc_vfs_current(&sz);
        if (data && sz) entdb_parse_file((const char *)data, *sz, e->d_name, &entdb.defs[entdb.count++]);
        FUN_00411e20();
    }
    closedir(d);

    /* load M1.SQD via VFS */
    if (!FUN_00411830("MISSIONS/M1/M1.SQD", 2)) { std::fprintf(stderr, "no SQD\n"); return 1; }
    const uint32_t *sz = nullptr;
    const uint8_t *data = gc_vfs_current(&sz);
    static gc_sqd_t sqd;
    sqd_parse((const char *)data, *sz, &sqd);
    FUN_00411e20();

    /* load ENTCONFIGS.TXT via VFS */
    static gc_entcfg_db_t cfg;
    if (FUN_00411830("MANAGEMENTDATA/ENTCONFIGS.TXT", 2)) {
        const uint32_t *csz = nullptr;
        const uint8_t *cdata = gc_vfs_current(&csz);
        if (cdata && csz) entcfg_parse((const char *)cdata, *csz, &cfg);
        FUN_00411e20();
    }
    std::printf("entcfg: %d entries\n", cfg.count);

    static gc_squad_db_rt_t db;
    int n = squad_db_build(&sqd, &entdb, &cfg, &db);
    std::printf("squads built: %d (force=%s)\n", n, sqd.force);
    int spawned = 0;
    for (int i = 0; i < n; i++) {
        int m = squad_spawn(&db.squads[i], 100.f + i * 10, 50, 200);
        spawned += m;
        if (i < 3)
            std::printf("  squad '%s': def=%s desired=%d spawned=%d\n",
                        db.squads[i].name, db.squads[i].def ? db.squads[i].def->name : "?",
                        db.squads[i].desired_count, m);
    }
    std::printf("total members spawned: %d\n", spawned);
    return n > 0 && spawned > 0 ? 0 : 1;
}
