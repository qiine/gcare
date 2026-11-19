/* Render / device management, cleaned from FUN_00403f20 @ 0x00403f20 in gc.c.
 *
 * Handles resolution switching and Direct3D device reset/recreate when the
 * window mode changes (fullscreen <-> windowed, resolution change).
 */
#include "gc.h"
#include <stddef.h>

extern void *FUN_004300e0(void);
extern void  FUN_004294b0(void);
extern void  FUN_00419330(int x, int y, int w, int h);
extern void *FUN_005e89be(int size);
extern void *FUN_00431cd0(void *hwnd, int fullscreen, int depth);
extern void *FUN_0051bfe0(void *hwnd, int fullscreen);

bool gc_render(void) {
    int w, h;
    int mode_w = g_config->modes[g_config->cur_mode_idx].width;

    /* Determine target resolution from enum */
    switch (g_config->res_enum) {
        case 0:  w = 640;  h = 480;  break;
        case 1:  w = 800;  h = 600;  break;
        case 2:  w = 1024; h = 768;  break;
        case 3:  w = 1600; h = 1200; break;
        default: w = 640;  h = 480;  break;
    }

    /* Clamp to selected mode width */
    if (mode_w < w) {
        w = mode_w;
        if (mode_w == 1024)      { g_config->res_enum = 2; h = 768; }
        else if (mode_w == 640)  { g_config->res_enum = 0; h = 480; }
        else if (mode_w == 800)  { g_config->res_enum = 1; h = 600; }
        else if (mode_w == 1600) { g_config->res_enum = 3; h = 1200; }
    }

    int fs = g_config->windowed;
    void *hwnd = FUN_004300e0();

    if ((bool)fs == !g_config->sel_fullscreen &&
        g_config->cur_mode_idx == g_config->sel_mode_idx) {
        /* Same mode - check if resolution actually changed */
        if ((uint32_t)w == g_config->sel_width && g_config->flag_818 == g_config->sel_flag_d0d) {
            FUN_00419330(0, 0, w, h);
            return true;
        }
        g_config->sel_flag_d0d = g_config->flag_818;
        if (g_renderer) ((void (*)(void))g_renderer[1])();  /* reset */
        ((void (*)(int, int, int))g_renderer[2])(w, h, 1);   /* set mode */
        FUN_004294b0();
        g_config->sel_width = w;
        g_config->flag_818 = g_config->sel_flag_d0d;
    } else {
        /* Mode changed - release and recreate device */
        if (g_renderer) ((void (*)(int))g_renderer[0])(1);   /* Release */

        int type = g_config->modes[g_config->cur_mode_idx].type;
        if (type == 0) {
            g_renderer = (void **)FUN_00431cd0(hwnd, fs == 0,
                        g_config->modes[g_config->cur_mode_idx].depth);
        } else if (type == 1) {
            g_renderer = (void **)FUN_0051bfe0(hwnd, fs == 0);
        } else {
            g_renderer = NULL;
        }
        if (g_renderer) {
            g_config->sel_flag_d0d = g_config->flag_818;
            ((void (*)(int, int, int))g_renderer[2])(w, h, 0);
            ((void (*)(void))g_renderer[7])();  /* restore */
            g_config->sel_mode_idx = g_config->cur_mode_idx;
            FUN_004294b0();
            g_config->sel_width = w;
            g_config->flag_818 = g_config->sel_flag_d0d;
        }
    }

    FUN_00419330(0, 0, w, h);
    return true;
}
