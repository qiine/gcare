// campaign_dump: parse a .CAM campaign file. E2E against all shipped .CAM files.
#include <cstdio>
#include <cstdlib>
#include "../game/campaign.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/CAMPAIGNS/CRAYVEN/CRAYVEN.CAM";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    gc_campaign_t c;
    int ok = campaign_parse(buf, size, &c);
    std::printf("%s: force=%s model=%s missions=%d planets=%d req=%s (ok=%d)\n",
                path, c.force, c.model, c.mission_count, c.planet_count,
                c.required_mission, ok);
    if (c.mission_count > 0) std::printf("  first mission: %s, last: %s\n",
                                         c.missions[0], c.missions[c.mission_count - 1]);
    std::free(buf);
    return ok > 0 ? 0 : 1;
}
