// weapon_dump: parse WEAPONS.TXT with the C weapon parser, print summary.
// E2E: parse the real shipped WEAPONS.TXT and report count + first weapon.
#include <cstdio>
#include <cstdlib>
#include "../game/weapon.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MANAGEMENTDATA/WEAPONS.TXT";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END);
    long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) { std::fclose(f); return 1; }
    buf[size] = '\0';
    std::fclose(f);

    static gc_weapon_db_t db;
    int n = weapon_db_parse(buf, size, &db);
    std::printf("parsed %d weapons\n", n);
    if (n > 0) {
        gc_weapon_t *w = &db.weapons[0];
        std::printf("[0] %s | dmg=%.0f range=%.0f acc=%.0f type=%s unit=%s\n",
                    w->short_name, w->damage, w->range, w->accuracy, w->type, w->unit);
        std::printf("    mover=%s rep=%s hit=%s ttl=%.1f\n",
                    w->mover_type, w->rep_type, w->ground_hit.model_name, w->ground_hit.time_to_live);
    }
    if (n > 1) {
        gc_weapon_t *w = &db.weapons[n - 1];
        std::printf("[%d] %s | dmg=%.0f type=%s unit=%s\n", n - 1, w->short_name, w->damage, w->type, w->unit);
    }
    /* sanity: every weapon must have a short_name (Unit is optional in data) */
    int bad = 0;
    for (int i = 0; i < n; i++)
        if (db.weapons[i].short_name[0] == '\0') bad++;
    std::printf("weapons with empty name: %d\n", bad);
    std::free(buf);
    return (n == 245 && bad == 0) ? 0 : 1;
}
