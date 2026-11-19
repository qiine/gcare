/* Mission loader: reads all per-mission files through the VFS (FUN_00411830)
 * and parses them with the format parsers. Equivalent of CL_Session::SetupWorld
 * (FUN_004a1640) + Map::Load (FUN_004e5950) + .SLP (FUN_004e8200) + .MAP
 * (FUN_004e5b00) loaders. */
#include "mission.h"
#include "gc.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

extern int FUN_00411830(const char *path, unsigned int flags);
extern void FUN_00411e20(void);

/* read the whole current VFS file into a malloc'd buffer */
static uint8_t *vfs_read_whole(uint32_t *size_out) {
    const uint32_t *sz = NULL;
    const uint8_t *data = gc_vfs_current(&sz);
    if (!data || !sz) return NULL;
    uint8_t *buf = (uint8_t *)malloc(*sz ? *sz : 1);
    if (!buf) return NULL;
    memcpy(buf, data, *sz);
    *size_out = *sz;
    return buf;
}

static int load_text(gc_mission_t *m, const char *file, int (*parse)(const char *, size_t, void *), void *dst) {
    char path[512];
    snprintf(path, sizeof path, "%s/%s", m->dir, file);
    if (!FUN_00411830(path, 2)) return 0;
    uint32_t sz = 0;
    uint8_t *buf = vfs_read_whole(&sz);
    FUN_00411e20();
    if (!buf) return 0;
    int ok = parse((const char *)buf, sz, dst);
    free(buf);
    return ok;
}

static int load_bin(gc_mission_t *m, const char *file, uint8_t **dst, uint32_t *sz_out) {
    char path[512];
    snprintf(path, sizeof path, "%s/%s", m->dir, file);
    if (!FUN_00411830(path, 2)) return 0;
    uint8_t *buf = vfs_read_whole(sz_out);
    FUN_00411e20();
    if (!buf) return 0;
    *dst = buf;
    return 1;
}

/* .MAP binary: 255B hdr, u32 w, u32 h, w*h grid, u8 count, count*256B names */
static int parse_map_bin(const uint8_t *d, uint32_t size, gc_mission_t *m) {
    if (size < 255 + 8 + 1) return 0;
    const uint8_t *p = d + 255;
    uint32_t w = *(const uint32_t *)p; p += 4;
    uint32_t h = *(const uint32_t *)p; p += 4;
    if (w != 128 || h != 128) return 0;
    if (size < 255 + 8 + w * h + 1) return 0;
    if (m->map_grid) free(m->map_grid);
    m->map_grid = (uint8_t *)malloc(w * h);
    memcpy(m->map_grid, p, w * h);
    p += w * h;
    int count = *p++;
    if (count > 64) count = 64;
    m->map_name_count = count;
    for (int i = 0; i < count; i++) {
        if (p + 256 > d + size) break;
        memcpy(m->map_names[i], p, 256);
        m->map_names[i][127] = 0;
        /* trim at first NUL */
        for (int j = 0; j < 128; j++) if (m->map_names[i][j] == 0) { m->map_names[i][j] = 0; break; }
        p += 256;
    }
    return 1;
}

int mission_load(const char *name, gc_mission_t *m) {
    memset(m, 0, sizeof *m);
    strncpy(m->name, name, sizeof(m->name) - 1);
    /* VFS is case-insensitive on Windows; extracted tree uses MISSIONS */
    snprintf(m->dir, sizeof m->dir, "MISSIONS/%s", name);
    int flags = 0;
    /* verify dir exists via a probe file; fall back to mixed case */
    char probe[512];
    snprintf(probe, sizeof probe, "%s/%s.ENV", m->dir, name);
    if (!gc_vfs_exists(probe)) snprintf(m->dir, sizeof m->dir, "Missions/%s", name);
    char file[64];

    snprintf(file, sizeof file, "%s.ENV", name);
    if (load_text(m, file, (int(*)(const char*,size_t,void*))env_parse, &m->env)) flags |= GC_MISSION_LOADED_ENV;

    snprintf(file, sizeof file, "%s.PRP", name);
    if (load_text(m, file, (int(*)(const char*,size_t,void*))prp_parse, &m->props)) flags |= GC_MISSION_LOADED_PRP;

    snprintf(file, sizeof file, "%s.SQD", name);
    if (load_text(m, file, (int(*)(const char*,size_t,void*))sqd_parse, &m->squad)) flags |= GC_MISSION_LOADED_SQD;

    snprintf(file, sizeof file, "%s.SCT", name);
    if (load_text(m, file, (int(*)(const char*,size_t,void*))script_db_parse, &m->scripts)) flags |= GC_MISSION_LOADED_SCT;

    snprintf(file, sizeof file, "%s.SLP", name);
    uint8_t *slp = NULL; uint32_t slp_sz = 0;
    if (load_bin(m, file, &slp, &slp_sz) && slp_sz == 512 * 512) {
        m->slp = slp; m->slp_size = slp_sz; flags |= GC_MISSION_LOADED_SLP;
    } else free(slp);

    snprintf(file, sizeof file, "%s.MAP", name);
    uint8_t *map = NULL; uint32_t map_sz = 0;
    if (load_bin(m, file, &map, &map_sz) && parse_map_bin(map, map_sz, m)) {
        flags |= GC_MISSION_LOADED_MAP;
    }
    free(map);

    snprintf(file, sizeof file, "%s.MIS", name);
    uint8_t *mis = NULL; uint32_t mis_sz = 0;
    if (load_bin(m, file, &mis, &mis_sz) && mis_sz <= 64) {
        memcpy(m->mis, mis, mis_sz); m->mis_size = mis_sz; flags |= GC_MISSION_LOADED_MIS;
    }
    free(mis);

    m->loaded_flags = flags;
    return flags;
}
