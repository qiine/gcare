/* Global state definitions (declared in gc.h). Kept in their own TU so every
 * target can link them without pulling in winmain.c. */
#include "gc.h"
#include <stddef.h>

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
