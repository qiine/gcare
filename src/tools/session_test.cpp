// session_test: full headless game session - load mission M1, run START, step 300 frames.
// The closest thing to "the game running" without a renderer.
#include <cstdio>
#include <cstdlib>
#include "../game/session.h"

int main(int argc, char **argv) {
    const char *root = argc > 1 ? argv[1] : "extracted/DARKCONS0.sdf";
    const char *name = argc > 2 ? argv[2] : "M1";
    int frames = argc > 3 ? atoi(argv[3]) : 300;

    static gc_session_t s;
    int flags = session_load(&s, root, name);
    std::printf("session_load(%s): flags=%#x entdb=%d triggers=%d scripts=%d\n",
                name, flags, s.entdb.count, s.triggers.count, s.mission.scripts.script_count);
    if (!flags) return 1;

    int r = session_start(&s);
    std::printf("START ret=%d: entities_added=%d spawned=%d scripts_run=%d\n",
                r, s.ctx.entities_added, s.ctx.ent_count, s.ctx.scripts_run);

    int fired = 0;
    for (int i = 0; i < frames; i++) fired += session_step(&s, 1.f / 30.f);
    std::printf("after %d frames: %d triggers fired, total scripts_run=%d, result=%d\n",
                frames, fired, s.ctx.scripts_run, s.ctx.mission_result);
    return 0;
}
