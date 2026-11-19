// tec_dump: parse a .TEC tech tree and print per-level counts.
// E2E against shipped MANAGEMENTDATA/*.TEC files.
#include <cstdio>
#include <cstdlib>
#include "../game/tec.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MANAGEMENTDATA/DEFAULT.TEC";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_tec_t tec;
    int maxlvl = tec_parse(buf, size, &tec);
    std::printf("%s: max tech level %d\n", path, maxlvl);
    for (int i = 0; i < maxlvl; i++) {
        gc_tec_level_t *L = &tec.levels[i];
        std::printf("  L%d: %d entities, %d equipment, %d weapons\n",
                    i + 1, L->entities.count, L->equipment.count, L->weapons.count);
        if (i == 0 && L->entities.count > 0)
            std::printf("    first entity: %s\n", L->entities.names[0]);
    }
    std::free(buf);
    return maxlvl > 0 ? 0 : 1;
}
