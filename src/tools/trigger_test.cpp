// trigger_test: build triggers from a mission's .SCT, eval Timer/TeamEnterArea.
// E2E against shipped missions.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../game/script.h"
#include "../game/trigger.h"
#include "../game/scriptrt.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MISSIONS/M1/M1.SCT";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_script_db_t db;
    if (script_db_parse(buf, size, &db) <= 0) return 1;
    static gc_trigger_db_t trigs;
    int n = trigger_db_build(&db, &trigs);
    std::printf("%s: %d triggers\n", path, n);

    /* eval: run 10 seconds of frames, team 0 standing at M1's first dropzone */
    gc_gamectx_t ctx; memset(&ctx, 0, sizeof ctx);
    int fired = 0;
    for (int frame = 0; frame < 300; frame++)
        fired += trigger_eval(&trigs, &db, &ctx, 1.f / 30.f, 0, 2369.8f, 2588.5f);
    std::printf("  fired %d triggers over 10s; scripts_run=%d\n", fired, ctx.scripts_run);
    std::free(buf);
    return 0;  /* parsed + evaluated = pass (0 triggers is legitimate for DM maps) */
}
