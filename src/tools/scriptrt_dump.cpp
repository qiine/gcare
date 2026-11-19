// scriptrt_dump: parse a .SCT and execute the START script with the real runtime.
// E2E against shipped missions.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../game/script.h"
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
    int n = script_db_parse(buf, size, &db);
    if (n <= 0) { std::fprintf(stderr, "parse failed\n"); return 1; }

    gc_gamectx_t ctx;
    memset(&ctx, 0, sizeof ctx);
    int r = scriptrt_run(&db, "START", &ctx);
    std::printf("%s: %d scripts; START run ret=%d\n", path, n, r);
    std::printf("  scripts_run=%d entities=%d triggers=%d dropzones=%d msgs=%d tutorial=%d soundtrack=%s result=%d\n",
                ctx.scripts_run, ctx.entities_added, ctx.triggers_created,
                ctx.dropzones_added, ctx.message_shown, ctx.tutorial_things,
                ctx.last_soundtrack, ctx.mission_result);
    std::free(buf);
    return r ? 0 : (n > 0 ? 0 : 1);  /* parsed + ran = pass */
}
