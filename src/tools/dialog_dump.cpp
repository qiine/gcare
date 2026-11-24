// dialog_dump: parse a DIALOGS/*.TXT UI layout. E2E against all shipped files.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../game/dialog.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/DIALOGS/OPTIONS_VIDEO.TXT";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    static gc_dialog_t d;
    int n = dialog_parse(buf, size, &d);
    std::printf("%s: %d widgets\n", path, n);
    for (int i = 0; i < n && i < 4; i++)
        std::printf("  %s (%d fields) e.g. %s\n", d.widgets[i].type, d.widgets[i].field_count,
                    d.widgets[i].field_count > 0 ? d.widgets[i].fields[0] : "");
    std::free(buf);
    return n >= 0 ? 0 : 1;
}
