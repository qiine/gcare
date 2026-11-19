// cut_dump: parse a .CUT movie script with the sct tree parser.
// E2E against all shipped MOVIE/*.CUT files.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>
#include "../game/sct.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/Data0.sdf/MOVIE/MNGM_LOGIN.CUT";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_sct_t t;
    int n = sct_parse(buf, size, &t);
    if (n <= 0) { std::fprintf(stderr, "parse failed\n"); return 1; }
    int frames = 0;
    for (int i = t.root; i >= 0; i = t.nodes[i].next)
        if (strncmp(t.nodes[i].token, "[FRAME", 6) == 0) frames++;
    std::printf("%s: %d nodes, %d FRAME blocks\n", path, n, frames);
    std::free(buf);
    return frames > 0 ? 0 : 1;
}
