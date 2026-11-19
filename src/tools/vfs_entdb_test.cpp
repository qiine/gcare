// vfs_entdb_test: load all ENTFILES through the REAL VFS API (FUN_00411830 +
// gc_vfs_current) with the vfs root pointed at an extracted archive, building
// the entity DB. E2E: proves the game data path (VFS -> parsers) works.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include "../game/gc.h"
#include "../game/entdb.h"

extern "C" {
int FUN_00411830(const char *path, unsigned int flags);
void FUN_00411e20(void);
}

int main(int argc, char **argv) {
    const char *root = argc > 1 ? argv[1] : "extracted/DARKCONS0.sdf";
    const char *subdir = argc > 2 ? argv[2] : "ENTFILES";
    gc_vfs_set_root(root);

    char dirpath[1024];
    snprintf(dirpath, sizeof dirpath, "%s/%s", root, subdir);
    DIR *d = opendir(dirpath);
    if (!d) { std::perror(dirpath); return 1; }

    static gc_entdb_t db;
    struct dirent *e;
    int loaded = 0, opened = 0;
    char vfs_path[512];
    while ((e = readdir(d))) {
        const char *dot = strrchr(e->d_name, '.');
        if (!dot || strcasecmp(dot, ".ENT") != 0) continue;
        snprintf(vfs_path, sizeof vfs_path, "%s/%s", subdir, e->d_name);
        if (!FUN_00411830(vfs_path, 2)) continue;
        opened++;
        const uint32_t *sz = nullptr;
        const uint8_t *data = gc_vfs_current(&sz);
        if (data && sz && entdb_parse_file((const char *)data, *sz, e->d_name, &db.defs[db.count])) {
            db.count++; loaded++;
        }
        FUN_00411e20();
    }
    closedir(d);
    std::printf("VFS: opened %d files, parsed %d ENT defs (%s/%s)\n", opened, loaded, root, subdir);
    const gc_entdef_t *b = entdb_find(&db, "BUILDING_CC_BARRACK");
    if (b) std::printf("lookup BUILDING_CC_BARRACK: class=%s model=%s power=%d flags=%#x\n",
                        b->class_, b->model, b->power, b->flags);
    return loaded > 0 ? 0 : 1;
}
