#ifndef GC_MOT_H
#define GC_MOT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* LightWave motion (.MOT) parser. Format (text):
 *   LWMO
 *   <version>          (1)
 *   <channels>         (9)
 *   <frames>           (N)
 *   then N frame records, each two lines:
 *     <5 ints: frame, ...>
 *     <9 floats: pos xyz, rot xyz, scale xyz>
 * Original parser: FUN_00449df0 (anim struct 0xd8 bytes, key arrays). */

#define GC_MOT_MAX_FRAMES 4096

typedef struct {
    int   header[5];            /* frame, + 4 ints */
    float channels[9];          /* 9 float channels */
} gc_mot_frame_t;

typedef struct {
    int version, channels, frames;
    gc_mot_frame_t frame[GC_MOT_MAX_FRAMES];
} gc_mot_t;

int mot_parse(const char *data, size_t size, gc_mot_t *out);

#ifdef __cplusplus
}
#endif

#endif
