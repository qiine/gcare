// script_dump: parse a .SCT into script/action lists, print summary + run with a logging handler.
// E2E against shipped MISSIONS/*/*.SCT.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../game/script.h"

static int log_action(const gc_action_t *act, void *game) {
    int *count = (int *)game;
    if (*count < 8)
        std::printf("    %s (%d args): %s\n", act->command, act->arg_count,
                    act->arg_count > 0 ? act->args[0] : "");
    (*count)++;
    return 1;
}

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
    std::printf("%s: %d scripts, %d actions\n", path, n, db.action_count);
    for (int i = 0; i < n && i < 5; i++)
        std::printf("  script[%d] '%s': %d actions\n", i, db.scripts[i].name, db.scripts[i].action_count);
    /* run the START script with the logging handler */
    int count = 0;
    int r = script_run(&db, "START", log_action, &count);
    std::printf("ran START: %d actions executed (ret=%d)\n", count, r);
    std::free(buf);
    return n > 0 ? 0 : 1;  /* 0 actions = empty script block, still parsed */
}
