// combat_test: fire every weapon in WEAPONS.TXT, step the projectile, sanity-check.
// E2E against the shipped weapon DB.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "../game/weapon.h"
#include "../game/combat.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MANAGEMENTDATA/WEAPONS.TXT";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_weapon_db_t db;
    int n = weapon_db_parse(buf, size, &db);
    std::printf("weapons: %d\n", n);
    int fired = 0, sane = 0;
    for (int i = 0; i < n; i++) {
        gc_weapon_t *w = &db.weapons[i];
        gc_projectile_t p;
        if (!combat_fire(w, 100, 50, 200, 1, 0, 0, &p)) continue;
        fired++;
        /* step 60 frames at 30fps = 2 seconds */
        for (int s = 0; s < 60 && p.alive; s++) combat_step(&p, 1.f / 30.f);
        /* sane: finite position, damage >= 0 */
        if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && p.damage >= 0)
            sane++;
        if (i == 0)
            std::printf("  [0] %s: kind=%d dmg=%.0f speed=%.1f blast=%.1f -> after 2s pos=(%.1f,%.1f,%.1f) alive=%d\n",
                        w->short_name, p.mover_kind, p.damage, p.speed, p.blast_radius, p.x, p.y, p.z, p.alive);
    }
    std::printf("fired=%d sane=%d\n", fired, sane);
    std::free(buf);
    return (fired == n && sane == n) ? 0 : 1;
}
