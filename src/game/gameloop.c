/* Game state machine, cleaned from FUN_004018a0 @ 0x004018a0 in gc.c.
 *
 * The game runs as a state machine (app->state, param_1[1] in the decomp):
 *   0-2: play intro videos (publisher logos + intro .bik files)
 *   3:   load (FUN_0045a3c0)
 *   4:   main menu (FUN_00401f30)
 *   5:   FUN_00402020
 *   6:   FUN_004020c0
 *   7:   play in-engine cutscene
 *   8:   gameplay (FUN_00401c20)
 */
#include "gc.h"
#include <stddef.h>

/* App object layout (partial, from FUN_004018a0 usage):
 *   +0x00: video player ptr
 *   +0x04: state
 *   +0x08: saved state (return target)
 *   +0x0c: quit flag
 */
typedef struct {
    void   *video;
    int     state;
    int     saved_state;
    uint8_t quit;
} gc_app_t;

extern void FUN_0041f670(void);
extern char FUN_00412920(void);
extern void *FUN_005e89be(int size);
extern void  FUN_005e89e7(void *ptr);
extern void *FUN_004183f0(const char *path);
extern void  FUN_00418460(void);
extern char  FUN_00412460(const char *path);
extern char  FUN_00418730(void);
extern void  FUN_004189a0(void);
extern char  FUN_004189c0(void);
extern void  FUN_0045a3c0(int);
extern void  FUN_00401f30(void);
extern void  FUN_00402020(void);
extern void  FUN_004020c0(void);
extern void  FUN_00401c20(void);
extern void  FUN_004e20c0(void *);
extern char  FUN_004294c0(void);
extern char  FUN_004294d0(void);

static const char *const intro_videos[] = {
    "cutscenes\\sierra.bik",   /* s_cutscenes_sierra_bik_00665018 */
    "cutscenes\\massive.bik",  /* s_cutscenes_massive_bik_00665000 */
    "cutscenes\\intro.bik",    /* s_cutscenes_intro_bik_00664fec */
};

bool gc_update(void *app_ptr) {
    gc_app_t *app = (gc_app_t *)app_ptr;
    if (!app || app->quit)
        return false;

    FUN_0041f670();

    if (g_state_350 == 3 && FUN_00412920())
        g_state_350 = 0;

    switch (app->state) {
    case 0: case 1: case 2: {
        /* Play intro video, then transition */
        int idx = app->state;
        app->state = idx + 1;
        if (!app->video) {
            app->saved_state = idx + 1;
            g_flag_997b0 = 0;
            app->video = FUN_005e89be(0x54);
            if (app->video)
                app->video = FUN_004183f0(intro_videos[idx]);
            else
                app->video = NULL;
            if (!FUN_00412920()) {
                app->state = 8;
                break;
            }
            if (!FUN_00412460(intro_videos[idx])) {
                if (app->video) { FUN_00418460(); FUN_005e89e7(app->video); }
                app->video = NULL;
            } else {
                app->state = 7;
            }
        }
        break;
    }
    case 3:
        FUN_0045a3c0(0);
        app->state = 4;
        break;
    case 4:
        FUN_00401f30();
        break;
    case 5:
        FUN_00402020();
        break;
    case 6:
        FUN_004020c0();
        break;
    case 7:
        /* In-engine cutscene playback */
        if (g_state_350 != 0) {
            if (app->video) { FUN_00418460(); FUN_005e89e7(app->video); app->video = NULL; }
            app->state = app->saved_state;
            break;
        }
        if (g_flag_997b0 == 0) {
            if (!FUN_00418730()) {
                if (app->video) { FUN_00418460(); FUN_005e89e7(app->video); }
                app->video = NULL;
                app->state = app->saved_state;
            }
            g_flag_997b0 = 1;
        }
        if (app->video) {
            if (g_flag_348 == 0) {
                FUN_004189a0();
            } else {
                FUN_004189c0();  /* check if cutscene finished */
            }
        }
        break;
    case 8:
        /* Gameplay */
        if (g_renderer && FUN_004294c0() && FUN_004294d0())
            FUN_00401c20();
        break;
    }

    return !app->quit;
}
