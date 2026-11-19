// prp_dump: parse a .PRP map prop file. E2E against shipped MISSIONS/*/*.PRP.
#include <cstdio>
#include <cstdlib>
#include "../game/prp.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MISSIONS/M1/M1.PRP";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_prp_t prp;
    int n = prp_parse(buf, size, &prp);
    std::printf("%s: %d props\n", path, n);
    if (n > 0) {
        gc_prop_t *p = &prp.props[0];
        std::printf("  [0] %s col=%s pos=(%.1f,%.1f,%.1f) rot=%.2f\n",
                    p->model, p->collision, p->x, p->y, p->z, p->rotation);
    }
    std::free(buf);
    return n >= 0 ? 0 : 1;  /* 0 props = legitimately empty file */
}
