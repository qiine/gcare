// sct_dump: parse a .SCT mission script into a token tree and print it.
// E2E against shipped MISSIONS/*/*.SCT.
#include <cstdio>
#include <cstdlib>
#include <strings.h>
#include "../game/sct.h"

static void print_tree(const gc_sct_t *t, int idx, int depth) {
    while (idx >= 0) {
        for (int i = 0; i < depth; i++) std::printf("  ");
        std::printf("%s\n", t->nodes[idx].token);
        if (t->nodes[idx].child >= 0) print_tree(t, t->nodes[idx].child, depth + 1);
        idx = t->nodes[idx].next;
    }
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MISSIONS/M1/M1.SCT";
    int show_tree = argc > 2;
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_sct_t sct;
    int n = sct_parse(buf, size, &sct);
    std::printf("%s: %d nodes, root=%d\n", path, n, sct.root);
    /* count SCRIPT blocks */
    int scripts = 0;
    for (int i = sct.root; i >= 0; i = sct.nodes[i].next)
        if (strcasecmp(sct.nodes[i].token, "SCRIPT") == 0) scripts++;
    std::printf("SCRIPT blocks: %d\n", scripts);
    if (show_tree && sct.root >= 0) print_tree(&sct, sct.root, 0);
    std::free(buf);
    return n > 0 ? 0 : 1;
}
