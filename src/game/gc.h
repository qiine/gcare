#ifndef GC_H
#define GC_H

/* Master header for the Ground Control recompilation.
 * Cleaned from the decompiled gc.exe (ghidra-out/gc.c).
 *
 * The original is a Win32 / DirectX 7 game (Massive Entertainment, 2000).
 * Globals that were DAT_xxxxxxxx in the decomp are named here; the addresses
 * are kept in comments so they can be matched back to the binary. */

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
#include <windows.h>
#else
/* Minimal Win32 shim for non-Windows builds (headless / tests). */
typedef void *HINSTANCE;
typedef void *HWND;
typedef void *HMENU;
typedef void *HCURSOR;
typedef void *HICON;
typedef void *HBRUSH;
typedef unsigned long DWORD;
typedef int BOOL;
typedef const char *LPCSTR;
typedef char *LPSTR;
typedef void *LPVOID;
typedef unsigned int UINT;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef struct { long left, top, right, bottom; } RECT;
typedef struct { UINT cbSize; UINT style; void *lpfnWndProc; int cbClsExtra;
                 int cbWndExtra; HINSTANCE hInstance; HICON hIcon; HCURSOR hCursor;
                 HBRUSH hbrBackground; LPCSTR lpszMenuName; LPCSTR lpszClassName; } WNDCLASSA;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time;
                 int pt_x, pt_y; } MSG;
#endif

/* ---- Global state (was DAT_ globals in the decomp) ---- */

/* Main config/display struct, originally at 0x006998e0, pointed to by
 * g_config (DAT_006a8094). Layout inferred from WinMain usage. */
typedef struct {
    uint8_t  _pad_000[0x7c4];
    uint32_t cur_mode_idx;      /* +0x7c4 */
    uint32_t res_enum;          /* +0x7c8: 0=640x480 1=800x600 2=1024x768 3=1600x1200 */
    uint8_t  windowed;          /* +0x7cc */
    uint8_t  _pad_7cd[0x4b];
    uint8_t  flag_818;          /* +0x818 */
    uint8_t  _pad_819[0x173];
    struct {                    /* +0x98c: display mode entries, 0x10 bytes each, 32 max */
        uint32_t type;          /*   +0: 2 */
        uint32_t _pad;
        uint32_t width;         /*   +8 */
        int32_t  depth;         /*   +0xc: -1 */
    } modes[32];
    uint32_t mode_count;        /* +0xcfc */
    uint32_t sel_mode_idx;      /* +0xd00 */
    uint32_t sel_type;          /* +0xd04: 0=D3D, 1=software */
    uint32_t sel_width;         /* +0xd08 */
    uint8_t  sel_fullscreen;    /* +0xd0c */
    uint8_t  sel_flag_d0d;      /* +0xd0d */
} gc_config_t;                  /* size >= 0xd10 */

extern gc_config_t *g_config;           /* DAT_006a8094 -> &DAT_006998e0 */
extern void       **g_renderer;        /* DAT_006a8090: 3D renderer vtable */
extern HINSTANCE   g_hinstance;         /* DAT_0069b35c */
extern int         g_patch_mode;        /* DAT_0069b360 */
extern char       *g_error_str;         /* DAT_006997e0 / DAT_006997dc */
extern uint8_t     g_state_350;         /* DAT_0069b350 */
extern uint8_t     g_flag_348;          /* DAT_0069b348 */
extern uint8_t     g_flag_b6ac;         /* DAT_0069b6ac */
extern uint8_t     g_flag_bfe0;         /* DAT_0069bfe0 */
extern uint8_t     g_flag_997b0;        /* DAT_006997b0 */
extern void       *g_app;               /* DAT_006997cc: App object */
extern void       *g_patch_ptr;         /* DAT_0069b358 */

/* ---- Core functions (cleaned from decomp) ---- */

/* WinMain (FUN_00404210) */
int gc_winmain(HINSTANCE hInstance, int cmdline_unused, const char *cmdline, int show_cmd);

/* Game state update (FUN_004018a0) - returns true if running */
bool gc_update(void *app);

/* Render / device reset (FUN_00403f20) */
bool gc_render(void);

/* Game data locator (FUN_00403620) - find install dir, validate SDFs */
bool gc_locate_gamedata(const char *cmdline);

/* DirectX runtime loader (FUN_004201d0) */
int  gc_dx_check(void);
void gc_dx_cleanup(void);

/* Virtual file system (FUN_00410dc0/FUN_00412460/FUN_004128e0) */
int  gc_vfs_mount(const char *path, int streaming);
void gc_vfs_unmount_all(void);
int  gc_vfs_exists(const char *path);
void gc_vfs_set_root(const char *root);
const uint8_t *gc_vfs_current(const uint32_t **size_out);
extern int g_vfs_error;

/* SDF archive (already done) */
#include "sdf.h"
#include "sdf_dir.h"

#ifdef __cplusplus
}
#endif

#endif /* GC_H */
