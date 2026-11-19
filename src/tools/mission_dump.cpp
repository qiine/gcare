// mission_dump: load a full mission (all file types) through the VFS and print.
// E2E against shipped MISSIONS.
#include <cstdio>
#include <cstdlib>
#include "../game/gc.h"
#include "../game/mission.h"

int main(int argc, char **argv) {
    const char *root = argc > 1 ? argv[1] : "extracted/DARKCONS0.sdf";
    const char *name = argc > 2 ? argv[2] : "M1";
    gc_vfs_set_root(root);

    static gc_mission_t m;
    int flags = mission_load(name, &m);
    std::printf("%s: loaded flags=%#x\n", name, flags);
    if (flags & GC_MISSION_LOADED_ENV)
        std::printf("  ENV: sky=%s fog_far=%.0f tex=%s\n", m.env.sky_model, m.env.fog_far, m.env.texture_style);
    if (flags & GC_MISSION_LOADED_PRP)
        std::printf("  PRP: %d props (first: %s)\n", m.props.count, m.props.count ? m.props.props[0].model : "");
    if (flags & GC_MISSION_LOADED_SCT)
        std::printf("  SCT: %d scripts, %d actions\n", m.scripts.script_count, m.scripts.action_count);
    if (flags & GC_MISSION_LOADED_SQD)
        std::printf("  SQD: force=%s squads=%d\n", m.squad.force, m.squad.count);
    if (flags & GC_MISSION_LOADED_SLP)
        std::printf("  SLP: %u bytes (512x512 slope grid)\n", m.slp_size);
    if (flags & GC_MISSION_LOADED_MAP)
        std::printf("  MAP: grid 128x128, %d names (first: %s)\n", m.map_name_count, m.map_name_count ? m.map_names[0] : "");
    if (flags & GC_MISSION_LOADED_MIS)
        std::printf("  MIS: %u bytes\n", m.mis_size);
    return flags != 0 ? 0 : 1;
}
