// obn_dump: parse a .OBN/.OBD mission text file. E2E against all shipped files.
#include <cstdio>
#include <cstdlib>
#include "../game/obn.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MISSIONS/M1/M1.OBN";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);
    static gc_loc_t loc;
    int n = obn_parse(buf, size, &loc);
    std::printf("%s: %d text entries\n", path, n);
    if (n > 0) std::printf("  [%d] %s\n", loc.entries[0].id, loc.entries[0].text);
    std::free(buf);
    return n >= 0 ? 0 : 1;  /* 0 entries = legitimately empty file */
}
