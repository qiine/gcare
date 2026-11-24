/* Campaign (.CAM) parser: [CAMPAIGN]/[MISSIONLIST]/[PLANETSTATES] sections. */
#include "campaign.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <ctype.h>

static const char *skip_ws(const char *p, const char *end) {
    for (;;) {
        while (p < end && isspace((unsigned char)*p)) p++;
        if (p + 1 < end && p[0] == '/' && p[1] == '/') {
            while (p < end && *p != '\n') p++;
            continue;
        }
        return p;
    }
}

static int line(const char **pp, const char *end, char *buf, int n) {
    const char *p = skip_ws(*pp, end);
    if (p >= end) return 0;
    int i = 0;
    while (p < end && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = 0;
    for (char *c = buf; *c; c++) if (c[0] == '/' && c[1] == '/') { *c = 0; break; }
    while (i > 0 && isspace((unsigned char)buf[i - 1])) buf[--i] = 0;
    if (p < end && *p == '\n') p++;
    *pp = p;
    return 1;
}

int campaign_parse(const char *data, size_t size, gc_campaign_t *out) {
    memset(out, 0, sizeof *out);
    const char *p = data, *end = data + size;
    char l[512];
    enum { NONE, CAMPAIGN, MISSIONLIST, PLANETSTATES } sec = NONE;
    int field = 0;
    while (line(&p, end, l, sizeof l)) {
        if (l[0] == '\0') continue;
        if (strcasecmp(l, "[CAMPAIGN]") == 0) { sec = CAMPAIGN; field = 0; continue; }
        if (strcasecmp(l, "[MISSIONLIST]") == 0) { sec = MISSIONLIST; continue; }
        if (strcasecmp(l, "[PLANETSTATES]") == 0) { sec = PLANETSTATES; continue; }
        switch (sec) {
        case CAMPAIGN:
            switch (field) {
            case 0: out->name_id = atoi(l); break;
            case 1: strncpy(out->force, l, sizeof out->force - 1); break;
            case 2: strncpy(out->model, l, sizeof out->model - 1); break;
            case 3: out->description_id = atoi(l); break;
            case 4: strncpy(out->required_mission, l, sizeof out->required_mission - 1); break;
            }
            field++;
            break;
        case MISSIONLIST:
            if (out->mission_count < GC_CAM_MAX_MISSIONS) {
                strncpy(out->missions[out->mission_count], l, 63);
                out->missions[out->mission_count][63] = 0;
                out->mission_count++;
            }
            break;
        case PLANETSTATES: {
            if (out->planet_count >= GC_CAM_MAX_PLANETS) break;
            int *row = out->planet_states[out->planet_count++];
            const char *q = l;
            for (int i = 0; i < 16; i++) {
                while (*q == ' ') q++;
                row[i] = (int)strtol(q, (char **)&q, 10);
            }
            break;
        }
        default: break;
        }
    }
    return out->mission_count > 0 ? 1 : 0;
}
