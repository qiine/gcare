// sqd_dump: parse a .SQD squad file. E2E against shipped MISSIONS/*/*.SQD.
#include <cstdio>
#include <cstdlib>
#include "../game/sqd.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MISSIONS/M1/M1.SQD";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_sqd_t sqd;
    int n = sqd_parse(buf, size, &sqd);
    std::printf("%s: force=[%s] %d squads\n", path, sqd.force, n);
    if (n > 0)
        std::printf("  [0] %s / %s / %s / %s / %d\n",
                    sqd.squads[0].entity, sqd.squads[0].weapon,
                    sqd.squads[0].equip1, sqd.squads[0].equip2, sqd.squads[0].count);
    std::free(buf);
    return n >= 0 ? 0 : 1;  /* 0 squads = legitimately empty file */
}
