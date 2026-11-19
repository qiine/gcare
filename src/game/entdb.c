/* Entity definition (.ENT) database parser.
 * Keys are tokens, values are lines (multi-word OK). See docs/ent-format.md. */
#include "entdb.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <ctype.h>

typedef struct { const char *p, *end; } lex_t;

static const char *skip_ws(lex_t *t) {
    const char *p = t->p;
    for (;;) {
        while (p < t->end && isspace((unsigned char)*p)) p++;
        if (p + 1 < t->end && p[0] == '/' && p[1] == '/') {
            while (p < t->end && *p != '\n') p++;
            continue;
        }
        break;
    }
    t->p = p;
    return p;
}

static int tok(lex_t *t, char *buf, int n) {
    const char *p = skip_ws(t);
    if (p >= t->end) return 0;
    int i = 0;
    while (p < t->end && !isspace((unsigned char)*p) && i < n - 1) buf[i++] = *p++;
    buf[i] = 0; t->p = p;
    return 1;
}

/* value = one line (may contain spaces), comment stripped */
static int line(lex_t *t, char *buf, int n) {
    const char *p = skip_ws(t);
    if (p >= t->end) return 0;
    int i = 0;
    while (p < t->end && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = 0;
    for (char *c = buf; *c; c++) if (c[0] == '/' && c[1] == '/') { *c = 0; break; }
    while (i > 0 && isspace((unsigned char)buf[i - 1])) buf[--i] = 0;
    if (p < t->end && *p == '\n') p++;
    t->p = p;
    return 1;
}

static float fval(lex_t *t) { char b[128]; return line(t, b, sizeof b) ? strtof(b, NULL) : 0.f; }
static int ival(lex_t *t) { char b[128]; return line(t, b, sizeof b) ? (int)strtol(b, NULL, 10) : 0; }
static void sval(lex_t *t, char *dst, int n) { if (!line(t, dst, n)) dst[0] = 0; }

static void vec3(lex_t *t, float *v) { v[0] = fval(t); v[1] = fval(t); v[2] = fval(t); }

int entdb_parse_file(const char *data, size_t size, const char *filename, gc_entdef_t *def) {
    memset(def, 0, sizeof *def);
    /* name = filename base uppercased */
    const char *base = strrchr(filename, '/');
    base = base ? base + 1 : filename;
    const char *dot = strrchr(base, '.');
    size_t nl = dot ? (size_t)(dot - base) : strlen(base);
    if (nl >= sizeof(def->name)) nl = sizeof(def->name) - 1;
    for (size_t i = 0; i < nl; i++) def->name[i] = (char)toupper((unsigned char)base[i]);
    def->name[nl] = 0;

    lex_t t = { data, data + size };
    char k[128];
    while (tok(&t, k, sizeof k)) {
        if (strcasecmp(k, "ModName") == 0) sval(&t, def->mod_name, sizeof def->mod_name);
        else if (strcasecmp(k, "Class") == 0) sval(&t, def->class_, sizeof def->class_);
        else if (strcasecmp(k, "Force") == 0) sval(&t, def->force, sizeof def->force);
        else if (strcasecmp(k, "Branch") == 0) sval(&t, def->branch, sizeof def->branch);
        else if (strcasecmp(k, "MoverType") == 0) sval(&t, def->mover_type, sizeof def->mover_type);
        else if (strcasecmp(k, "Model") == 0) sval(&t, def->model, sizeof def->model);
        else if (strcasecmp(k, "WreckModel") == 0 && def->wreck_count < 2) {
            sval(&t, def->wreck_model[def->wreck_count], 128);
            def->wreck_count++;
        }
        else if (strcasecmp(k, "AmbientSound") == 0) sval(&t, def->ambient_sound, sizeof def->ambient_sound);
        else if (strcasecmp(k, "SoundBank") == 0) sval(&t, def->sound_bank, sizeof def->sound_bank);
        else if (strcasecmp(k, "MaxUnits") == 0) def->max_units = ival(&t);
        else if (strcasecmp(k, "DefaultTeam") == 0) def->default_team = ival(&t);
        else if (strcasecmp(k, "Name") == 0) def->name_loc_id = ival(&t);
        else if (strcasecmp(k, "Description") == 0) def->description_loc_id = ival(&t);
        else if (strcasecmp(k, "Radius") == 0) def->radius = fval(&t);
        else if (strcasecmp(k, "Height") == 0) def->height = fval(&t);
        else if (strcasecmp(k, "PivotHeight") == 0) def->pivot_height = fval(&t);
        else if (strcasecmp(k, "SlopeModifier") == 0) {
            def->slope_mod[0] = fval(&t); def->slope_mod[1] = fval(&t);
            def->slope_mod[2] = fval(&t); def->slope_mod[3] = fval(&t);
        }
        else if (strcasecmp(k, "SlopeBorder") == 0) def->slope_border = fval(&t);
        else if (strcasecmp(k, "ChildOffset") == 0) vec3(&t, def->child_offset);
        else if (strcasecmp(k, "BarrelOffset") == 0) vec3(&t, def->barrel_offset);
        else if (strcasecmp(k, "FireOffset") == 0) vec3(&t, def->fire_offset);
        else if (strcasecmp(k, "FireOffsetCount") == 0) def->fire_offset_count = ival(&t);
        else if (strcasecmp(k, "TurnOffset") == 0) def->turn_offset = fval(&t);
        else if (strcasecmp(k, "StaticFireDir") == 0) vec3(&t, def->static_fire_dir);
        else if (strcasecmp(k, "AimerXDegLimits") == 0) {
            def->aimer_x_limits[0] = fval(&t); def->aimer_x_limits[1] = fval(&t);
        }
        else if (strcasecmp(k, "AimerYDegLimits") == 0) {
            def->aimer_y_limits[0] = fval(&t); def->aimer_y_limits[1] = fval(&t);
        }
        else if (strcasecmp(k, "Acceleration") == 0) def->acceleration = fval(&t);
        else if (strcasecmp(k, "Friction") == 0) def->friction = fval(&t);
        else if (strcasecmp(k, "MaxSpeed") == 0) def->max_speed = fval(&t);
        else if (strcasecmp(k, "TurnSpeed") == 0) def->turn_speed = fval(&t);
        else if (strcasecmp(k, "HeadTurnSpeed") == 0) def->head_turn_speed = fval(&t);
        else if (strcasecmp(k, "ViewRange") == 0) def->view_range = fval(&t);
        else if (strcasecmp(k, "Perception") == 0) def->perception = fval(&t);
        else if (strcasecmp(k, "Stealth") == 0) def->stealth = fval(&t);
        else if (strcasecmp(k, "FlyingHeight") == 0) def->flying_height = fval(&t);
        else if (strcasecmp(k, "ProjectileProtection") == 0) def->projectile_protection = ival(&t);
        else if (strcasecmp(k, "EnergyProtection") == 0) def->energy_protection = ival(&t);
        else if (strcasecmp(k, "Power") == 0) def->power = ival(&t);
        else if (strcasecmp(k, "StayVisibleWhenSeen") == 0) def->flags |= GC_ENT_FLAG_STAY_VISIBLE;
        else if (strcasecmp(k, "UseAimer") == 0) def->flags |= GC_ENT_FLAG_USE_AIMER;
        else if (strcasecmp(k, "NoTeamMarker") == 0) def->flags |= GC_ENT_FLAG_NO_TEAM_MARK;
        else if (strcasecmp(k, "RadarSight") == 0) def->flags |= GC_ENT_FLAG_RADAR_SIGHT;
        else if (strcasecmp(k, "Healer") == 0) def->flags |= GC_ENT_FLAG_HEALER;
        else if (strcasecmp(k, "APCLoadable") == 0) def->flags |= GC_ENT_FLAG_APC_LOADABLE;
        else if (strcasecmp(k, "FleshFlag") == 0) def->flags |= GC_ENT_FLAG_FLESH;
        else if (strcasecmp(k, "NoDefaultDeathEffect") == 0) def->flags |= GC_ENT_FLAG_NO_DEATH_FX;
        /* unknown keys: skip their value line if any (best effort) */
    }
    return 1;
}

const gc_entdef_t *entdb_find(const gc_entdb_t *db, const char *name) {
    for (int i = 0; i < db->count; i++)
        if (strcasecmp(db->defs[i].name, name) == 0) return &db->defs[i];
    return NULL;
}
