#ifndef GC_ENV_H
#define GC_ENV_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Mission environment (.ENV) parser. Fixed schema (values only, the key names
 * are in the // comments): ambient RGB, fog RGB, fog near/far, sun RGB,
 * sun dir/elev, shadowfade, sky model, sky height, lensflare, cloud speed,
 * playfield origin xz, aspect, texture style. */

typedef struct {
    int ambient[3];
    int fog_color[3];
    float fog_near, fog_far;
    int sun_color[3];
    float sun_direction, sun_elevation;
    float shadow_fade;
    char sky_model[128];
    float sky_height;
    int lens_flare;
    float cloud_speed;
    float playfield_x, playfield_z;
    float playfield_aspect;
    char texture_style[64];
} gc_env_t;

int env_parse(const char *data, size_t size, gc_env_t *out);

#ifdef __cplusplus
}
#endif

#endif
