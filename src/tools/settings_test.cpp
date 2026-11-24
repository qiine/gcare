// settings_test: round-trip gcvideo.dat save/load and verify fields match.
#include <cstdio>
#include <cstring>
#include "../game/settings.h"

int main() {
    gc_config_t a, b;
    std::memset(&a, 0, sizeof a);
    std::memset(&b, 0, sizeof b);
    a.mode_count = 3;
    a.modes[0] = {2, 0, 640, -1};
    a.modes[1] = {2, 0, 800, -1};
    a.modes[2] = {0, 0, 1024, 32};
    a.sel_mode_idx = 2;
    a.sel_width = 1024;
    a.sel_flag_d0d = 1;

    const char *path = "/tmp/gcvideo_test.dat";
    if (!settings_save(path, &a)) { std::fprintf(stderr, "save failed\n"); return 1; }
    if (!settings_load(path, &b)) { std::fprintf(stderr, "load failed\n"); return 1; }

    bool ok = b.mode_count == 3 && b.modes[2].width == 1024 && b.modes[2].depth == 32 &&
              b.modes[0].width == 640 && b.sel_mode_idx == 2 && b.sel_width == 1024 &&
              b.sel_flag_d0d == 1;
    std::printf("round-trip: mode_count=%u sel_idx=%u sel_width=%u flag=%u -> %s\n",
                b.mode_count, b.sel_mode_idx, b.sel_width, b.sel_flag_d0d, ok ? "OK" : "FAIL");
    return ok ? 0 : 1;
}
