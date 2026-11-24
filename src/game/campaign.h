#ifndef GC_CAMPAIGN_H
#define GC_CAMPAIGN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Campaign (.CAM) parser. Sections: [CAMPAIGN] (name loc-id, force,
 * model, description loc-id, required mission), [MISSIONLIST] (mission names),
 * [PLANETSTATES] (rows of 16 ints). */

#define GC_CAM_MAX_MISSIONS 64
#define GC_CAM_MAX_PLANETS 32

typedef struct {
    int  name_id;
    char force[32];
    char model[256];
    int  description_id;
    char required_mission[128];
    char missions[GC_CAM_MAX_MISSIONS][64];
    int  mission_count;
    int  planet_states[GC_CAM_MAX_PLANETS][16];
    int  planet_count;
} gc_campaign_t;

int campaign_parse(const char *data, size_t size, gc_campaign_t *out);

#ifdef __cplusplus
}
#endif

#endif
