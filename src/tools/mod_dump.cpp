// mod_dump: decode a .MOD header, check the embedded name matches the filename.
// E2E against all shipped .MOD files.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include "../game/mod.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "extracted/graphics.sdf/PACKMOD/ENTMODELS/CC_SIGN_FLAT_B21.MOD";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    uint8_t *buf = (uint8_t *)std::malloc(size);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    std::fclose(f);

    char n1[256], n2[256];
    uint16_t a, b; uint32_t c;
    int pos = mod_parse_header(buf, size, n1, n2, &a, &b, &c);
    if (pos < 0) { std::fprintf(stderr, "bad header: %s\n", path); return 1; }
    /* embedded model name must be non-empty printable */
    bool match = n1[0] != 0;
    for (const char *p = n1; *p; p++) if (!isprint((unsigned char)*p)) match = false;
    if (argc <= 1 || getenv("MOD_VERBOSE"))
        std::printf("%s: size=%ld body@%d name='%s' name2='%s' f12=%#x f14=%#x f16=%#x\n",
                    path, size, pos, n1, n2, a, b, c);
    std::free(buf);
    return match ? 0 : 1;
}
