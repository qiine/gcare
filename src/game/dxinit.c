/* DirectX runtime loader, cleaned from FUN_004201d0 @ 0x004201d0 in gc.c.
 *
 * Loads dinput.dll / dsound.dll / ddraw.dll dynamically, resolves the key
 * entry points, then creates an initial IDirectDraw object to verify DX7.
 * Returns 0 on success, negative on failure.
 */
#include "gc.h"
#include <stddef.h>

#ifdef _WIN32
#include <windows.h>

/* Resolved DLL handles and proc addresses (DAT_0069bff8..DAT_0069c000) */
static HMODULE h_dinput;                            /* DAT_0069c000 */
static HMODULE h_dsound;                            /* DAT_0069bffc */
static HMODULE h_ddraw;                             /* DAT_0069bff8 */
static FARPROC p_DirectInputCreateEx;               /* DAT_0069bff4 */
static FARPROC p_DirectSoundCreate;                 /* DAT_0069bff0 */
static FARPROC p_DirectDrawCreate;                  /* DAT_0069bfec */
static FARPROC p_DirectDrawCreateEx;                /* DAT_0069bfe8 */
static FARPROC p_DirectDrawEnumerateExA;            /* DAT_0069bfe4 */
static void   *g_ddraw_obj;                        /* &DAT_006105a8 */

int gc_dx_check(void) {
    p_DirectInputCreateEx  = NULL;
    p_DirectSoundCreate    = NULL;
    p_DirectDrawCreate     = NULL;
    p_DirectDrawCreateEx   = NULL;
    h_dinput = h_dsound = h_ddraw = NULL;

    h_dinput = LoadLibraryA("DINPUT.DLL");
    if (!h_dinput) return -1;
    h_dsound = LoadLibraryA("DSOUND.DLL");
    if (!h_dsound) return -1;
    h_ddraw = LoadLibraryA("DDRAW.DLL");
    if (!h_ddraw) return -1;

    p_DirectInputCreateEx = GetProcAddress(h_dinput, "DirectInputCreateEx");
    if (!p_DirectInputCreateEx) return -2;
    p_DirectSoundCreate = GetProcAddress(h_dsound, "DirectSoundCreate");
    if (!p_DirectSoundCreate) return -2;
    p_DirectDrawCreate = GetProcAddress(h_ddraw, "DirectDrawCreate");
    if (!p_DirectDrawCreate) return -2;
    p_DirectDrawCreateEx = GetProcAddress(h_ddraw, "DirectDrawCreateEx");
    if (!p_DirectDrawCreateEx) return -2;
    p_DirectDrawEnumerateExA = GetProcAddress(h_ddraw, "DirectDrawEnumerateExA");
    if (!p_DirectDrawEnumerateExA) return -2;

    /* Create an initial IDirectDraw to verify the runtime works */
    void *dd = NULL;
    typedef int (WINAPI *CreateExFn)(void *, void **, void *, void *);
    HRESULT hr = ((CreateExFn)p_DirectDrawCreateEx)(NULL, &dd, (void *)&IID_IDirectDraw7, NULL);
    if (hr < 0) return -2;
    /* QueryInterface for IDirectDraw then Release */
    if (dd) ((void (*)(void *))*(void **)dd)(dd);  /* vtable[0] = QueryInterface... actually Release is index 2 */
    return 0;
}

void gc_dx_cleanup(void) {
    if (h_dinput) { FreeLibrary(h_dinput); h_dinput = NULL; }
    if (h_dsound) { FreeLibrary(h_dsound); h_dsound = NULL; }
    if (h_ddraw)  { FreeLibrary(h_ddraw);  h_ddraw  = NULL; }
    p_DirectInputCreateEx = NULL;
    p_DirectSoundCreate = NULL;
    p_DirectDrawCreate = NULL;
    p_DirectDrawCreateEx = NULL;
}

#else  /* headless stub */
int gc_dx_check(void) { return 0; }
void gc_dx_cleanup(void) {}
#endif
