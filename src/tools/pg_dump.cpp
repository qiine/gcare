// pg_dump: parse a .PG particle file. E2E against all shipped .PG files.
#include <cstdio>
#include <cstdlib>
#include "../game/pg.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/graphics.sdf/ENTMODELS/BIGFIRE_1.PG";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    gc_pg_t pg;
    if (!pg_parse(buf, size, &pg)) return 1;
    std::printf("%s: tex=%s anim=%.1f v0=(%.0f,%.0f,%.0f) start_size=%.0f blend=%s phases=%d\n",
                path, pg.texture, pg.anim_time, pg.v0[0], pg.v0[1], pg.v0[2],
                pg.start_size, pg.blend_type, pg.phase_count);
    std::free(buf);
    return pg.texture[0] ? 0 : 1;
}
