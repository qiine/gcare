// loc_dump: parse a .LOC file, print entries. E2E against shipped LOCALIZATION/*.LOC.
#include <cstdio>
#include <cstdlib>
#include "../game/loc.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/LOCALIZATION/DIALOGS.LOC";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_loc_t loc;
    int n = loc_parse(buf, size, &loc);
    std::printf("%s: %d entries\n", path, n);
    for (int i = 0; i < n && i < 5; i++)
        std::printf("  [%d] %s\n", loc.entries[i].id, loc.entries[i].text);
    /* lookup test */
    const char *t = loc_get(&loc, 11);
    if (t) std::printf("  lookup id 11: %s\n", t);
    std::free(buf);
    return n > 0 ? 0 : 1;
}
