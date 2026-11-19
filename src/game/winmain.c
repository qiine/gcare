/* WinMain + entry point, cleaned from FUN_00404210 / entry @ 0x0053f50f
 * in the decompiled gc.exe.
 *
 * Game flow: init CRT -> check DirectX 7 -> parse cmdline -> create window
 * -> init 3D renderer -> main loop (PeekMessage + update + render) -> cleanup.
 */
#include "gc.h"
#include <string.h>
#include <stdio.h>

/* ---- Globals (defined here, declared in gc.h) ---- */
static gc_config_t g_config_storage;
gc_config_t *g_config = &g_config_storage;   /* was &DAT_006998e0 */
void **g_renderer = NULL;                     /* DAT_006a8090 */
HINSTANCE g_hinstance = NULL;                 /* DAT_0069b35c */
int g_patch_mode = 0;                         /* DAT_0069b360 */
char *g_error_str = NULL;                     /* DAT_006997e0 */
uint8_t g_state_350 = 0;                      /* DAT_0069b350 */
uint8_t g_flag_348 = 0;                       /* DAT_0069b348 */
uint8_t g_flag_b6ac = 0;                      /* DAT_0069b6ac */
uint8_t g_flag_bfe0 = 0;                      /* DAT_0069bfe0 */
uint8_t g_flag_997b0 = 0;                     /* DAT_006997b0 */
void *g_app = NULL;                           /* DAT_006997cc */
void *g_patch_ptr = NULL;                     /* DAT_0069b358 */

/* ---- Externs: functions from other TUs (still FUN_ in decomp for now) ---- */
/* These are called from WinMain; declared here until their TUs are cleaned. */
extern int  FUN_004201d0(void);                          /* check DirectX 7 */
extern void FUN_00420320(void);                          /* cleanup dx check */
extern char FUN_00403620(const char *cmdline);           /* parse cmdline */
extern int  FUN_00404980(void);                          /* init display modes */
extern void FUN_00402f50(void *hwnd, const char *cmdline);/* init game data */
extern void FUN_00404a59(void);                          /* cleanup game data */
extern char FUN_004016b0(void);                          /* create App object */
extern void FUN_00401730(void);                          /* destroy App object */
extern char FUN_00411810(void);                          /* CRT init */
extern void FUN_00411820(void);                          /* CRT cleanup */
extern const char *FUN_00420110(int idx);                /* get window title */
extern void FUN_0047f700(void *hwnd);                    /* set window handle */
extern void *FUN_00431cd0(void *hwnd, int fullscreen, int depth); /* create D3D device */
extern void *FUN_0051bfe0(void *hwnd, int fullscreen);   /* create SW device */
extern void FUN_004294b0(void);
extern void FUN_00419330(int x, int y, int w, int h);
extern void FUN_00419300(int x, int y);
extern void FUN_0041f6a0(void);
extern void FUN_004294c0(void);
extern void FUN_004294d0(void);
extern void FUN_0042b8e0(const char *msg);               /* fatal error */
extern void FUN_00401c20(void);
extern char FUN_00411830(const char *name, int flags);
extern void FUN_00412350(void *ptr, int size);
extern void FUN_00412430(void *ptr);
extern void FUN_004128e0(void);
extern char FUN_00412460(const char *path);
extern void FUN_0053f29e(char *dst, const char *fmt, ...);

/* Window class name (from data section, DAT_00665590) */
#ifdef _WIN32
static const char *const wc_class = "Ground Control";
#else
#define wc_class "Ground Control"
#endif

#ifdef _WIN32

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    /* LAB_00403280 in the decomp - message handler.
     * TODO: clean up when the WndProc TU is done. */
    return DefWindowProcA(hwnd, msg, wp, lp);
}

#endif

int gc_winmain(HINSTANCE hInstance, int cmdline_unused, const char *cmdline, int show_cmd) {
    (void)cmdline_unused;
#ifndef _WIN32
    (void)show_cmd;
#endif

    FUN_00411810();

    /* Copy "UNKNOWN" error string into g_error_str buffer (DAT_006997e0) */
    static char error_buf[256];
    strcpy(error_buf, "UNKNOWN");       /* s_UNKNOWN____006655f4 */
    g_error_str = error_buf;

    g_config = &g_config_storage;

    /* Check DirectX 7 */
    if (FUN_004201d0() != 0) {
        FUN_00420320();
#ifdef _WIN32
        MessageBoxA(NULL, "This game requires DirectX 7.0a or higher", "ERROR", MB_ICONERROR | MB_OK);
#endif
        FUN_00411820();
        return 1;
    }

    /* Parse command line */
    if (!FUN_00403620(cmdline)) {
#ifdef _WIN32
        MessageBoxA(NULL, g_error_str, "ERROR", MB_ICONERROR | MB_OK);
#endif
        FUN_00411820();
        return 2;
    }

#ifdef _WIN32
    /* Register window class */
    WNDCLASSA wc = {0};
    wc.lpszClassName = wc_class;
    wc.lpfnWndProc = wnd_proc;
    wc.style = CS_HREDRAW | CS_VREDRAW;  /* 3 */
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconA(hInstance, MAKEINTRESOURCEA(0x67));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(4);  /* HOLLOW_BRUSH */
    RegisterClassA(&wc);
#endif

    g_hinstance = hInstance;

    /* Create window 640x480 */
#ifdef _WIN32
    RECT rc = {0, 0, 640, 480};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, TRUE);
    HWND hwnd = CreateWindowExA(0, wc_class, FUN_00420110(0),
                                WS_OVERLAPPEDWINDOW, 0, 0,
                                rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, hInstance, NULL);
    if (!hwnd) {
        FUN_00411820();
        return 3;
    }
    FUN_0047f700(hwnd);
#else
    void *hwnd = (void *)0x1;  /* headless stub */
#endif

    /* Init display mode list: 32 entries, type=2, width=640, depth=-1 */
    for (int i = 0; i < 32; i++) {
        g_config->modes[i].type = 2;
        g_config->modes[i].width = 640;
        g_config->modes[i].depth = -1;
    }
    g_config->mode_count = 0;
    g_config->sel_flag_d0d = 0;

    /* Enumerate display modes */
    if (FUN_00404980() < 0) {
        FUN_00411820();
        return 4;
    }

    /* Init game data */
    FUN_00402f50(hwnd, cmdline);
    if (g_patch_ptr != NULL) {
        FUN_00404a59();
        FUN_00411820();
        return 5;
    }

    g_config->sel_type = g_config->modes[g_config->sel_mode_idx].type;
    g_config->sel_fullscreen = 0;

#ifdef _WIN32
    ShowWindow(hwnd, show_cmd);
    UpdateWindow(hwnd);
    ShowCursor(FALSE);
    SetCursor(NULL);
#endif

    /* Create 3D renderer */
    if (g_config->sel_type == 0) {
        /* Direct3D */
        g_renderer = (void **)FUN_00431cd0(hwnd, g_config->sel_fullscreen,
                                            g_config->modes[g_config->sel_mode_idx].depth);
    } else if (g_config->sel_type == 1) {
        /* Software */
        g_renderer = (void **)FUN_0051bfe0(hwnd, g_config->sel_fullscreen);
    } else {
        g_renderer = NULL;
    }

    g_config->cur_mode_idx = g_config->sel_mode_idx;
    switch (g_config->sel_width) {
        case 640:  g_config->res_enum = 0; g_config->sel_width = 640;  break;
        case 800:  g_config->res_enum = 1; break;
        case 1024: g_config->res_enum = 2; break;
        case 1600: g_config->res_enum = 3; break;
        default: break;
    }
    g_config->windowed = !g_config->sel_fullscreen;

    if (!g_renderer) {
        FUN_0042b8e0("WinMain: Failed to create 3d renderer");
        return 6;
    }

    /* Create App object */
    if (!FUN_004016b0()) {
        FUN_0042b8e0("WinMain: Failed to create App");
        return 7;
    }

    /* Set up viewport */
    FUN_004294b0();
    FUN_00419330(0, 0, g_config->sel_width, 0);  /* height resolved inside */
    FUN_00419300(0, 0);
    FUN_0041f6a0();

    /* ---- Main loop ---- */
#ifdef _WIN32
    MSG msg;
    PeekMessageA(&msg, NULL, 0, 0, PM_NOREMOVE);
    while (msg.message != WM_QUIT) {
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        } else {
            if (!gc_update(g_app)) {
                if (g_renderer) ((void (*)(void))g_renderer[4])();  /* release */
                PostQuitMessage(0);
            }
            if (g_renderer && FUN_004294c0() && FUN_004294d0()) {
                if (!gc_render()) {
                    PostQuitMessage(4);
                }
            } else {
                /* device lost - sleep */
            }
        }
    }
#else
    /* Headless: run a few frames then exit */
    for (int frame = 0; frame < 3; frame++) {
        if (!gc_update(g_app)) break;
        if (!gc_render()) break;
    }
#endif

    /* ---- Cleanup ---- */
    FUN_00401730();  /* destroy App */
    if (g_renderer) ((void (*)(int))g_renderer[0])(1);  /* Release */
    FUN_00404a59();
    FUN_004128e0();
    FUN_00420320();
    FUN_00411820();

#ifdef _WIN32
    return (int)msg.wParam;
#else
    return 0;
#endif
}
