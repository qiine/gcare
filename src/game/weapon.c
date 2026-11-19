/* Weapon database parser for MANAGEMENTDATA/WEAPONS.TXT.
 *
 * Format (from 245 blocks in the shipped file + WeaponData::Load decomp):
 *   BEGIN WEAPON
 *     <fixed key/line-value sequence, see gc_weapon_t>
 *     GroundHitEffect / MetalHitEffect / FleshHitEffect each introduce a
 *       nested EntModel/ModelName/EffectSound/TimeToLive mini-block
 *   BEGIN MOVER   ... optional fields ...
 *   BEGIN REPTYPE ... optional fields ...
 *
 * Reading model (matches original FUN_005e8980 / FUN_004121e0 split):
 *   - KEYS are read as whitespace-delimited tokens
 *   - VALUES are read as whole lines (may contain spaces, e.g. "TACTICAL BOMBS")
 *   - "//" comments to end of line are skipped by both
 */
#include "weapon.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <ctype.h>

typedef struct {
    const char *p, *end;
} tok_t;

/* Skip whitespace and // comments; land on next content. */
static const char *skip_ws(tok_t *t) {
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

/* Read one token (for keys). Returns 1 if read. */
static int tok_next(tok_t *t, char *buf, int n) {
    const char *p = skip_ws(t);
    if (p >= t->end) return 0;
    int i = 0;
    while (p < t->end && !isspace((unsigned char)*p) && i < n - 1) buf[i++] = *p++;
    buf[i] = '\0';
    t->p = p;
    return 1;
}

/* Read one value LINE (for values; may contain spaces). Strips // comment
 * and trailing whitespace. Returns 1 if a line was read. */
static int line_next(tok_t *t, char *buf, int n) {
    const char *p = skip_ws(t);
    if (p >= t->end) return 0;
    int i = 0;
    while (p < t->end && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = '\0';
    /* strip trailing // comment */
    for (char *c = buf; *c; c++)
        if (c[0] == '/' && c[1] == '/') { *c = '\0'; break; }
    /* trim trailing ws */
    while (i > 0 && isspace((unsigned char)buf[i - 1])) buf[--i] = '\0';
    if (p < t->end && *p == '\n') p++;
    t->p = p;
    return 1;
}

/* Peek: read a token, compare to word, restore position if no match. */
static int tok_is(tok_t *t, const char *word) {
    const char *save = t->p;
    char b[128];
    if (!tok_next(t, b, sizeof b) || strcasecmp(b, word) != 0) { t->p = save; return 0; }
    return 1;
}

static void read_str(tok_t *t, char *dst, int n) { line_next(t, dst, n); }
static float read_float(tok_t *t) { char b[128]; if (!line_next(t, b, sizeof b)) return 0.f; return strtof(b, NULL); }
static int read_int(tok_t *t) { char b[128]; if (!line_next(t, b, sizeof b)) return 0; return (int)strtol(b, NULL, 10); }

/* Nested hit-effect block:
 *   EntModel / ModelName <line> / EffectSound <line> / TimeToLive <float> */
static void parse_hit_effect(tok_t *t, gc_hit_effect_t *he) {
    memset(he, 0, sizeof *he);
    if (tok_is(t, "EntModel")) {
        if (tok_is(t, "ModelName")) read_str(t, he->model_name, sizeof he->model_name);
        if (tok_is(t, "EffectSound")) read_str(t, he->effect_sound, sizeof he->effect_sound);
        if (tok_is(t, "TimeToLive")) he->time_to_live = read_float(t);
    }
}

static void parse_weapon_fields(tok_t *t, gc_weapon_t *w) {
    char b[128];
    while (tok_next(t, b, sizeof b)) {
        if (strcasecmp(b, "BEGIN") == 0) { t->p -= strlen(b); return; }  /* next block */
        if (strcasecmp(b, "ShortName") == 0) read_str(t, w->short_name, sizeof w->short_name);
        else if (strcasecmp(b, "LongName") == 0) w->long_name = read_int(t);
        else if (strcasecmp(b, "Accuracy") == 0) w->accuracy = read_float(t);
        else if (strcasecmp(b, "Range") == 0) w->range = read_float(t);
        else if (strcasecmp(b, "Damage") == 0) w->damage = read_float(t);
        else if (strcasecmp(b, "DamageMultiplier") == 0) w->damage_multiplier = read_float(t);
        else if (strcasecmp(b, "ReloadTime") == 0) w->reload_time = read_float(t);
        else if (strcasecmp(b, "BurstCount") == 0) w->burst_count = read_int(t);
        else if (strcasecmp(b, "BurstDelay") == 0) w->burst_delay = read_float(t);
        else if (strcasecmp(b, "BlastRadius") == 0) w->blast_radius = read_float(t);
        else if (strcasecmp(b, "GroundAttackFlag") == 0) w->ground_attack_flag = read_int(t);
        else if (strcasecmp(b, "AirAttackFlag") == 0) w->air_attack_flag = read_int(t);
        else if (strcasecmp(b, "SpecWeaponFlag") == 0) w->spec_weapon_flag = read_int(t);
        else if (strcasecmp(b, "SpecWeaponIcon") == 0) w->spec_weapon_icon = read_int(t);
        else if (strcasecmp(b, "Charges") == 0) w->charges = read_int(t);
        else if (strcasecmp(b, "SpawnSound") == 0) read_str(t, w->spawn_sound, sizeof w->spawn_sound);
        else if (strcasecmp(b, "SpecialBehaviorID") == 0) w->special_behavior_id = read_int(t);
        else if (strcasecmp(b, "MinFireRange") == 0) w->min_fire_range = read_float(t);
        else if (strcasecmp(b, "Type") == 0) read_str(t, w->type, sizeof w->type);
        else if (strcasecmp(b, "Unit") == 0) read_str(t, w->unit, sizeof w->unit);
        else if (strcasecmp(b, "GroundHitEffect") == 0) parse_hit_effect(t, &w->ground_hit);
        else if (strcasecmp(b, "ExpireEffect") == 0) read_str(t, w->expire_effect, sizeof w->expire_effect);
        else if (strcasecmp(b, "MetalHitEffect") == 0) parse_hit_effect(t, &w->metal_hit);
        else if (strcasecmp(b, "FleshHitEffect") == 0) parse_hit_effect(t, &w->flesh_hit);
        /* unknown token: skip */
    }
}

static void parse_mover(tok_t *t, gc_weapon_t *w) {
    char b[128];
    while (tok_next(t, b, sizeof b)) {
        if (strcasecmp(b, "BEGIN") == 0) { t->p -= strlen(b); return; }
        if (strcasecmp(b, "MoverType") == 0) read_str(t, w->mover_type, sizeof w->mover_type);
        else if (strcasecmp(b, "BlastRadius") == 0) w->mover_blast_radius = read_float(t);
        else if (strcasecmp(b, "Speed") == 0) w->mover_speed = read_float(t);
        else if (strcasecmp(b, "StartSpeed") == 0) w->mover_start_speed = read_float(t);
        else if (strcasecmp(b, "Acceleration") == 0) w->mover_accel = read_float(t);
        else if (strcasecmp(b, "MaxSpeed") == 0) w->mover_max_speed = read_float(t);
        else if (strcasecmp(b, "BrakeFactor") == 0) w->mover_brake_factor = read_float(t);
        else if (strcasecmp(b, "TrackDelay") == 0) w->mover_track_delay = read_float(t);
        else if (strcasecmp(b, "SpinOffset") == 0) w->mover_spin_offset = read_float(t);
        else if (strcasecmp(b, "SpinSpeed") == 0) w->mover_spin_speed = read_float(t);
        else if (strcasecmp(b, "HighOrLowFlag") == 0) w->mover_high_or_low = read_int(t);
        else if (strcasecmp(b, "Homing") == 0) w->mover_homing = read_int(t);
    }
}

static void parse_reptype(tok_t *t, gc_weapon_t *w) {
    char b[128];
    while (tok_next(t, b, sizeof b)) {
        if (strcasecmp(b, "BEGIN") == 0) { t->p -= strlen(b); return; }
        if (strcasecmp(b, "RepType") == 0) read_str(t, w->rep_type, sizeof w->rep_type);
        else if (strcasecmp(b, "3DObject") == 0) read_str(t, w->rep_3d_object, sizeof w->rep_3d_object);
        else if (strcasecmp(b, "TextureFile") == 0) read_str(t, w->rep_texture, sizeof w->rep_texture);
        else if (strcasecmp(b, "SpawnInterval") == 0) w->rep_spawn_interval = read_float(t);
        else if (strcasecmp(b, "ParticleLifetime") == 0) w->rep_particle_lifetime = read_float(t);
        else if (strcasecmp(b, "ParticleSize") == 0) w->rep_particle_size = read_float(t);
        else if (strcasecmp(b, "ParticleDistortion") == 0) w->rep_particle_distortion = read_float(t);
        else if (strcasecmp(b, "TrailLifetime") == 0) w->rep_trail_lifetime = read_float(t);
        else if (strcasecmp(b, "TrailSize") == 0) w->rep_trail_size = read_float(t);
    }
}

int weapon_db_parse(const char *data, size_t size, gc_weapon_db_t *db) {
    tok_t t = { data, data + size };
    char b[128], b2[128];
    db->count = 0;
    while (tok_next(&t, b, sizeof b)) {
        if (strcasecmp(b, "BEGIN") != 0) continue;
        if (!tok_next(&t, b2, sizeof b2)) break;
        if (strcasecmp(b2, "WEAPON") != 0) continue;
        if (db->count >= GC_MAX_WEAPONS) return -1;
        gc_weapon_t *w = &db->weapons[db->count++];
        parse_weapon_fields(&t, w);
        /* optional MOVER / REPTYPE blocks */
        for (;;) {
            const char *save = t.p;
            if (!tok_is(&t, "BEGIN")) break;
            if (!tok_next(&t, b2, sizeof b2)) break;
            if (strcasecmp(b2, "MOVER") == 0) parse_mover(&t, w);
            else if (strcasecmp(b2, "REPTYPE") == 0) parse_reptype(&t, w);
            else { t.p = save; break; }  /* next BEGIN WEAPON: rewind */
        }
    }
    return db->count;
}
