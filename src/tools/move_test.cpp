// move_test: create an entity from a real .ENT def, order it to move, step it,
// verify it approaches the target. E2E against shipped ENTFILES.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "../game/entdb.h"
#include "../game/entity.h"

int main(int argc, char **argv) {
    const char *ent = argc > 1 ? argv[1] : "extracted/DARKCONS0.sdf/ENTFILES/WC_AAVEHICLE.ENT";
    FILE *f = std::fopen(ent, "rb");
    if (!f) { std::perror(ent); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    gc_entdef_t def;
    entdb_parse_file(buf, size, ent, &def);
    std::printf("def: %s max_speed=%.1f accel=%.1f turn=%.1f radius=%.1f\n",
                def.name, def.max_speed, def.acceleration, def.turn_speed, def.radius);

    gc_entity_t *e = entity_create(def.name, NULL, 0, 0, 0, 0);
    entity_order_move(e, 100, 0);   /* move +x by 100 */
    float x0, y0, z0;
    entity_pos(e, &x0, &y0, &z0);
    for (int i = 0; i < 600; i++) entity_step(e, &def, 1.f / 30.f);  /* 20s */
    float x1, y1, z1;
    entity_pos(e, &x1, &y1, &z1);
    std::printf("  moved (%.1f,%.1f,%.1f) -> (%.1f,%.1f,%.1f) in 20s, speed=%.1f\n",
                x0, y0, z0, x1, y1, z1, entity_speed(e));
    std::free(buf);
    entity_destroy(e);
    /* success: moved significantly toward target */
    return (x1 - x0) > 10.f ? 0 : 1;
}
