/* gcvideo.dat settings persistence. Layout from FUN_00402f50/FUN_00412350. */
#include "settings.h"
#include <stdio.h>
#include <string.h>

#define MODE_REC_SIZE (4 + 256 + 4 + 4)   /* type, name[256], width, depth */

int settings_save(const char *path, const gc_config_t *cfg) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    uint32_t cnt = cfg->mode_count;
    fwrite(&cnt, 4, 1, f);
    for (uint32_t i = 0; i < cnt && i < 32; i++) {
        uint32_t type = cfg->modes[i].type;
        char name[256] = {0};
        uint32_t w = cfg->modes[i].width;
        int32_t d = cfg->modes[i].depth;
        fwrite(&type, 4, 1, f);
        fwrite(name, 256, 1, f);
        fwrite(&w, 4, 1, f);
        fwrite(&d, 4, 1, f);
    }
    uint32_t idx = cfg->sel_mode_idx, w = cfg->sel_width;
    uint8_t flag = cfg->sel_flag_d0d;
    fwrite(&idx, 4, 1, f);
    fwrite(&w, 4, 1, f);
    fwrite(&flag, 1, 1, f);
    fclose(f);
    return 1;
}

int settings_load(const char *path, gc_config_t *cfg) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    uint32_t cnt = 0;
    if (fread(&cnt, 4, 1, f) != 1 || cnt > 32) { fclose(f); return 0; }
    cfg->mode_count = cnt;
    for (uint32_t i = 0; i < cnt; i++) {
        uint32_t type, w; int32_t d; char name[256];
        if (fread(&type, 4, 1, f) != 1) break;
        if (fread(name, 256, 1, f) != 1) break;
        if (fread(&w, 4, 1, f) != 1) break;
        if (fread(&d, 4, 1, f) != 1) break;
        cfg->modes[i].type = type;
        cfg->modes[i].width = w;
        cfg->modes[i].depth = d;
    }
    uint32_t idx, w; uint8_t flag;
    if (fread(&idx, 4, 1, f) == 1) cfg->sel_mode_idx = idx;
    if (fread(&w, 4, 1, f) == 1) cfg->sel_width = w;
    if (fread(&flag, 1, 1, f) == 1) cfg->sel_flag_d0d = flag;
    fclose(f);
    return 1;
}
