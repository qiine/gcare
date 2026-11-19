// env_dump: parse a .ENV mission environment file. E2E against shipped files.
#include <cstdio>
#include <cstdlib>
#include "../game/env.h"

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1]
        : "extracted/DARKCONS0.sdf/MISSIONS/M1/M1.ENV";
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::perror(path); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    gc_env_t env;
    env_parse(buf, size, &env);
    std::printf("%s:\n", path);
    std::printf("  ambient=%d,%d,%d fog=%d,%d,%d near=%.1f far=%.1f\n",
                env.ambient[0], env.ambient[1], env.ambient[2],
                env.fog_color[0], env.fog_color[1], env.fog_color[2],
                env.fog_near, env.fog_far);
    std::printf("  sun=%d,%d,%d dir=%.1f elev=%.1f sky=%s tex=%s\n",
                env.sun_color[0], env.sun_color[1], env.sun_color[2],
                env.sun_direction, env.sun_elevation, env.sky_model, env.texture_style);
    std::free(buf);
    return 0;  /* env_parse always succeeds on well-formed input */
}
