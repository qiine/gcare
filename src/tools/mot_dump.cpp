// mot_dump: parse a .MOT animation file. E2E against all shipped .MOT files.
#include <cstdio>
#include <cstdlib>
#include "../game/mot.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/graphics.sdf/MODELS/WC_DRONECARRIER/WC_DCARRIER_DROPLET_FIRE.MOT";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    gc_mot_t mot;
    if (!mot_parse(buf, size, &mot)) { std::fprintf(stderr, "parse failed: %s\n", path); return 1; }
    std::printf("%s: v%d ch%d frames=%d\n", path, mot.version, mot.channels, mot.frames);
    if (mot.frames > 0)
        std::printf("  frame[0]: hdr=%d,%d,%d,%d,%d ch0=%.2f ch1=%.2f\n",
                    mot.frame[0].header[0], mot.frame[0].header[1], mot.frame[0].header[2],
                    mot.frame[0].header[3], mot.frame[0].header[4],
                    mot.frame[0].channels[0], mot.frame[0].channels[1]);
    std::free(buf);
    return 0;
}
