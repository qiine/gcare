/* Game data directory locator + archive validation.
 * Cleaned from FUN_00403620 @ 0x00403620 in gc.c.
 *
 * Flow: take the exe path from GetCommandLineA, strip the exe name to get the
 * install dir, then verify each of the 8 SDF archives exists there (with a
 * CD-ROM fallback that scans drives A-Z). Also scans maps\*.sdf for custom
 * maps, loads mods\<name>0/1.sdf, then validates data1/data2.
 */
#include "gc.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* The 8 base SDF archives, in load order (local_258[] in the decomp). */
static const char *const base_sdfs[8] = {
    "data1.sdf",        /* s_data1_sdf_006653f4 */
    "data2.sdf",        /* s_data2_sdf_006653e8 */
    "data0.sdf",        /* s_data0_sdf_00665448 */
    "graphics.sdf",     /* s_graphics_sdf_00665438 */
    "missions.sdf",     /* s_missions_sdf_00665428 */
    "sounds.sdf",       /* s_sounds_sdf_0066541c */
    "cutscenes.sdf",    /* s_cutscenes_sdf_0066540c */
    "music.sdf",        /* s_music_sdf_00665400 */
};

/* Streaming archives checked after the base ones (local_258+2 in the decomp). */
static const char *const stream_sdfs[6] = {
    "missions.sdf",
    "sounds.sdf",
    "cutscenes.sdf",
    "music.sdf",
    "graphics.sdf",
    "data0.sdf",
};

extern char FUN_00412460(const char *path);           /* file exists? */
extern char FUN_00412870(const char *path, int flag); /* archive readable? */
extern void FUN_00411810(void);
extern void FUN_00411820(void);
extern void FUN_005e852b(void);
extern int  FUN_0053f2f0(const char *path);            /* stat-ish, -1 if missing */
extern void FUN_0053f29e(char *dst, const char *fmt, ...);
extern void *FUN_005e89be(int size);
extern void  FUN_005e89e7(void *ptr);
extern void *FUN_0041fd60(const char *name, char *ok);
extern void  FUN_0041fd90(void);
extern void *FUN_00412630(const char *pattern);       /* find files matching */
extern void  FUN_004117e0(void);
extern int   FUN_00548c10(const char *path, const char *suffix); /* ends with? */
extern char  FUN_00403c50(const char *cmdline);       /* mod loader */
extern const char *FUN_00420110(int idx);             /* localized string */

/* Build the install directory from the command line (strip exe path).
 * Returns true if a valid directory was found. */
static bool resolve_install_dir(char *out, size_t out_size) {
    const char *cmdline =
#ifdef _WIN32
        GetCommandLineA();
#else
        "gc.exe";
#endif
    char buf[512];
    strncpy(buf, cmdline, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    /* Skip past the exe name: find last of '\\' or '/' while respecting quotes */
    bool in_quote = false;
    int end = 0;
    for (int i = 0; buf[i]; i++) {
        if (buf[i] == '"') in_quote = !in_quote;
        if ((buf[i] == ' ' && !in_quote)) break;
        end = i;
    }
    /* Walk back to last path separator */
    int sep = end;
    while (sep > 0 && buf[sep] != '\\' && buf[sep] != '/') sep--;

    if (sep <= 0) {
        /* No path in cmdline - use cwd */
        strncpy(out, ".", out_size - 1);
        out[out_size - 1] = '\0';
    } else if (buf[0] == '"') {
        /* Quoted exe path: append "\\" */
        snprintf(out, out_size, "%.*s\\", sep + 1, buf);
    } else {
        snprintf(out, out_size, "%.*s\\", sep, buf);
    }

    /* Check if that dir exists; if not, try "." */
    if (FUN_0053f2f0(out) == -1 && FUN_0053f2f0(".") != -1) {
        strncpy(out, ".", out_size - 1);
        out[out_size - 1] = '\0';
        return false;  /* fell back to cwd, no CD search needed */
    }
    return true;
}

bool gc_locate_gamedata(const char *cmdline) {
    (void)cmdline;
    char dir[512];
    char path[512];

    FUN_00411810();

    bool have_dir = resolve_install_dir(dir, sizeof(dir));

    if (!have_dir) {
        /* Couldn't determine install dir from cmdline */
        snprintf(g_error_str ? g_error_str : (char[256]){0}, 256,
                 "Unable to find gamedata. GC has not been properly installed.");
        FUN_005e852b();
        FUN_00411820();
        return false;
    }

    /* Verify each streaming archive in the install dir */
    for (int i = 0; i < 6; i++) {
        const char *sdf = stream_sdfs[i];
        snprintf(path, sizeof(path), "%s%s", dir, sdf);
        if (!FUN_00412460(path)) {
            /* Try CD-ROM */
            bool found = false;
            char drive[4] = "A:\\";
            for (int d = 'A'; d <= 'Z' && !found; d++) {
                drive[0] = (char)d;
#ifdef _WIN32
                if (GetDriveTypeA(drive) == DRIVE_CDROM)
#endif
                {
                    char cdpath[512];
                    snprintf(cdpath, sizeof(cdpath), "%s\\Ground Control\\%s", drive, sdf);
                    if (FUN_00412460(cdpath)) {
                        snprintf(path, sizeof(path), "%s\\Ground Control\\%s", drive, sdf);
                        found = true;
                    }
                }
            }
            if (!found) {
#ifdef _WIN32
                int ret = MessageBoxA(NULL, "Please insert your Ground Control CD-ROM",
                                      "Insert CD", MB_RETRYCANCEL | MB_ICONEXCLAMATION);
                if (ret != IDRETRY) {
                    strcpy(g_error_str, "You need a Ground Control CD to play this game.");
                    FUN_005e852b();
                    FUN_00411820();
                    return false;
                }
                i--;  /* retry same archive */
                continue;
#else
                FUN_0053f29e(g_error_str, "Unable to read data from '%s'. Try reinstalling.", path);
                FUN_005e852b();
                FUN_00411820();
                return false;
#endif
            }
        }
        /* Archive exists - verify readable */
        int suffix_ok = FUN_00548c10(path, "CUTSCENES.SDF");
        if (!FUN_00412870(path, suffix_ok == 0)) {
            /* Load localization for error message */
            char loc_ok = 0;
            void *loc = FUN_005e89be(8);
            if (loc) loc = FUN_0041fd60("localization\\dialogs.loc", &loc_ok);
            if (!loc_ok) {
                FUN_0053f29e(g_error_str, "Unable to read data from '%s'. Try reinstalling.", path);
            } else {
                const char *msg = FUN_00420110(11);  /* localized "cannot read" */
                FUN_0053f29e(g_error_str, msg, path);
                if (loc) { FUN_0041fd90(); FUN_005e89e7(loc); }
            }
            FUN_005e852b();
            FUN_00411820();
            return false;
        }
    }

    /* Scan maps\*.sdf for custom map archives */
    void *list = FUN_00412630("maps\\");
    if (list) {
        for (void **node = (void **)*(void **)list; node; node = (void **)node[2]) {
            const char *name = (const char *)node[0];
            size_t len = strlen(name);
            if (*(char *)(node + 1) == 0 && len > 4 &&
                FUN_00548c10((char *)name + len - 5, ".sdf") == 0) {
                snprintf(path, sizeof(path), "maps\\%s", name);
                if (!FUN_00412870(path, 0)) {
                    FUN_0053f29e(g_error_str, "Unable to read data from '%s'", path);
                    FUN_004117e0();
                    FUN_005e89e7(list);
                    FUN_005e852b();
                    FUN_00411820();
                    return false;
                }
            }
        }
        FUN_004117e0();
        FUN_005e89e7(list);
    }

    /* Load mods */
    if (!FUN_00403c50(cmdline)) {
        FUN_005e852b();
        FUN_00411820();
        return false;
    }

    /* Validate data1.sdf and data2.sdf */
    for (int i = 0; i < 2; i++) {
        if (FUN_00412460(base_sdfs[i]) && !FUN_00412870(base_sdfs[i], 0)) {
            FUN_0053f29e(g_error_str, "Unable to read data from '%s'. You may need to reinstall.",
                         base_sdfs[i]);
            FUN_005e852b();
            FUN_00411820();
            return false;
        }
    }

    FUN_005e852b();
    FUN_00411820();
    return true;
}
