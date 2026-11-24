#ifndef GC_SETTINGS_H
#define GC_SETTINGS_H

#include <stdint.h>
#include "gc.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Video settings file (gcvideo.dat), from FUN_00402f50 (load) /
 * FUN_00412350 (save). Binary layout:
 *   u32 mode_count
 *   per mode: u32 type, char name[256], u32 width, u32 depth   (0x10 + 256 = 272 bytes... actually 4+256+4+4)
 *   u32 sel_mode_idx, u32 sel_width, u8 sel_flag_d0d
 */
int settings_save(const char *path, const gc_config_t *cfg);
int settings_load(const char *path, gc_config_t *cfg);

#ifdef __cplusplus
}
#endif

#endif
