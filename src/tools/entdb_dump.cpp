// entdb_dump: load all .ENT files from a directory into a gc_entdb_t, print summary.
// E2E against extracted ENTFILES.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include "../game/entdb.h"

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "extracted/DARKCONS0.sdf/ENTFILES";
    static gc_entdb_t db;
    DIR *d = opendir(dir);
    if (!d) { std::perror(dir); return 1; }
    struct dirent *e;
    int loaded = 0;
    while ((e = readdir(d)) && db.count < GC_ENTDB_MAX) {
        const char *dot = strrchr(e->d_name, '.');
        if (!dot || strcasecmp(dot, ".ENT") != 0) continue;
        char path[1024];
        std::snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        FILE *f = std::fopen(path, "rb");
        if (!f) continue;
        std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
        char *buf = (char *)std::malloc(size + 1);
        if (std::fread(buf, 1, size, f) != (size_t)size) { std::fclose(f); std::free(buf); continue; }
        buf[size] = 0; std::fclose(f);
        if (entdb_parse_file(buf, size, e->d_name, &db.defs[db.count])) { db.count++; loaded++; }
        std::free(buf);
    }
    closedir(d);
    std::printf("loaded %d/%d ENT defs from %s\n", loaded, db.count, dir);
    /* lookup test */
    const gc_entdef_t *b = entdb_find(&db, "BUILDING_CC_BARRACK");
    if (b)
        std::printf("BUILDING_CC_BARRACK: class=%s force=%s model=%s r=%.1f h=%.1f power=%d flags=%#x\n",
                    b->class_, b->force, b->model, b->radius, b->height, b->power, b->flags);
    /* count by class */
    int squads = 0, buildings = 0;
    for (int i = 0; i < db.count; i++) {
        if (strcasecmp(db.defs[i].class_, "SQUAD") == 0) squads++;
        else if (strcasecmp(db.defs[i].class_, "BUILDING") == 0) buildings++;
    }
    std::printf("squads=%d buildings=%d\n", squads, buildings);
    return loaded > 0 ? 0 : 1;
}
