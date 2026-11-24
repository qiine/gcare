cmake_minimum_required(VERSION 3.20)
project(gcare C CXX)

# Recompilation target: the decompiled gc.exe, cleaned TU by TU under src/game/.
# Reference binary for comparison: the original gc.exe (not included).
# Windows 10/11 cross builds use a mingw toolchain file (toolchain-mingw.cmake).

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ZLIB is only needed by the gcsdf extractor tool, not by the game itself.
find_package(ZLIB QUIET)

# Recompiled game binary
add_executable(gc
    src/game/main.cpp
    src/game/winmain.c
    src/game/gameloop.c
    src/game/render.c
    src/game/gamedata.c
    src/game/dxinit.c
    src/game/vfs.c
    src/game/sdf.c
    src/game/sdf_dir.c
    src/game/textcfg.c
    src/game/weapon.c
    src/game/tec.c
    src/game/loc.c
    src/game/prp.c
    src/game/sct.c
    src/game/sqd.c
    src/game/env.c
    src/game/script.c
    src/game/entdb.c
    src/game/mot.c
    src/game/pg.c
    src/game/funstubs.c
    src/game/alloc.c
    src/game/util.c
    src/game/globals.c
    src/game/entity.c
    src/game/textman.c
    src/game/scriptrt.c
    src/game/mission.c
    src/game/combat.c
    src/game/trigger.c
    src/game/session.c
    src/game/mod.c
    src/game/obn.c
    src/game/settings.c
    src/game/campaign.c
    src/game/dialog.c
    src/game/squad.c
    src/game/entcfg.c
)
# Windows target links user32/gdi32 for WinMain; Linux headless needs nothing extra
if(WIN32)
    target_link_libraries(gc PRIVATE user32 gdi32)
endif()

# SDF archive extractor tool (needs zlib)
if(ZLIB_FOUND)
    add_executable(gcsdf src/tools/sdf_extract.cpp src/game/sdf.c src/game/sdf_dir.c)
    target_link_libraries(gcsdf PRIVATE ZLIB::ZLIB)
else()
    message(STATUS "ZLIB not found - skipping gcsdf target")
endif()

# ENT file dumper (textcfg parser E2E tool)
add_executable(ent_dump src/tools/ent_dump.cpp src/game/textcfg.c)

# WEAPONS.TXT parser E2E tool
add_executable(weapon_dump src/tools/weapon_dump.cpp src/game/weapon.c)

# MANAGEMENTDATA flat-record dumper (EQUIPMENT.TXT, .ATM)
add_executable(mgmt_dump src/tools/mgmt_dump.cpp)

# Tech tree (.TEC) dumper
add_executable(tec_dump src/tools/tec_dump.cpp src/game/tec.c)

# Localization (.LOC) dumper
add_executable(loc_dump src/tools/loc_dump.cpp src/game/loc.c)

# Map props (.PRP) dumper
add_executable(prp_dump src/tools/prp_dump.cpp src/game/prp.c)

# Mission script (.SCT) tree dumper
add_executable(sct_dump src/tools/sct_dump.cpp src/game/sct.c)

# Squad file (.SQD) dumper
add_executable(sqd_dump src/tools/sqd_dump.cpp src/game/sqd.c)

# Mission environment (.ENV) dumper
add_executable(env_dump src/tools/env_dump.cpp src/game/env.c)

# Script engine (.SCT) dumper
add_executable(script_dump src/tools/script_dump.cpp src/game/script.c src/game/sct.c)

# Entity definition DB (.ENT) dumper
add_executable(entdb_dump src/tools/entdb_dump.cpp src/game/entdb.c)

# LightWave motion (.MOT) dumper
add_executable(mot_dump src/tools/mot_dump.cpp src/game/mot.c)

# Particle generator (.PG) dumper
add_executable(pg_dump src/tools/pg_dump.cpp src/game/pg.c)

# Movie script (.CUT) dumper (reuses sct tree parser)
add_executable(cut_dump src/tools/cut_dump.cpp src/game/sct.c)

# MPD music inspector (4-byte header + MP3)
add_executable(mpd_dump src/tools/mpd_dump.cpp)

# MOD model header dumper
add_executable(mod_dump src/tools/mod_dump.cpp src/game/mod.c)

# Mission text (.OBN/.OBD) dumper
add_executable(obn_dump src/tools/obn_dump.cpp src/game/obn.c src/game/loc.c)

# Settings (gcvideo.dat) round-trip test
add_executable(settings_test src/tools/settings_test.cpp src/game/settings.c src/game/globals.c)

# Campaign (.CAM) dumper
add_executable(campaign_dump src/tools/campaign_dump.cpp src/game/campaign.c)

# UI dialog (DIALOGS/*.TXT) dumper
add_executable(dialog_dump src/tools/dialog_dump.cpp src/game/dialog.c)

# Squad runtime test
add_executable(squad_test src/tools/squad_test.cpp
    src/game/squad.c src/game/sqd.c src/game/entdb.c src/game/entcfg.c
    src/game/entity.c src/game/vfs.c src/game/alloc.c src/game/util.c
    src/game/globals.c src/game/sdf.c src/game/sdf_dir.c src/game/funstubs.c)
target_link_libraries(squad_test PRIVATE m)

# Script runtime dumper (executes START script, spawns real entities)
add_executable(scriptrt_dump src/tools/scriptrt_dump.cpp
    src/game/scriptrt.c src/game/script.c src/game/sct.c src/game/entdb.c
    src/game/entity.c src/game/globals.c src/game/vfs.c src/game/alloc.c
    src/game/util.c src/game/sdf.c src/game/sdf_dir.c src/game/funstubs.c)

# Combat test: fire all weapons, step projectiles
add_executable(combat_test src/tools/combat_test.cpp src/game/combat.c src/game/weapon.c)
target_link_libraries(combat_test PRIVATE m)

# Trigger runtime test
add_executable(trigger_test src/tools/trigger_test.cpp
    src/game/trigger.c src/game/scriptrt.c src/game/script.c src/game/sct.c
    src/game/entdb.c src/game/entity.c src/game/globals.c)
target_link_libraries(trigger_test PRIVATE m)

# Entity movement test
add_executable(move_test src/tools/move_test.cpp src/game/entity.c src/game/entdb.c src/game/globals.c)
target_link_libraries(move_test PRIVATE m)

# Full headless session test (load mission, run scripts, step frames)
add_executable(session_test src/tools/session_test.cpp
    src/game/session.c src/game/mission.c src/game/scriptrt.c src/game/script.c
    src/game/sct.c src/game/trigger.c src/game/entdb.c src/game/entity.c
    src/game/env.c src/game/prp.c src/game/sqd.c src/game/vfs.c
    src/game/alloc.c src/game/util.c src/game/globals.c
    src/game/sdf.c src/game/sdf_dir.c src/game/funstubs.c)
target_link_libraries(session_test PRIVATE m)

# Full mission loader test (all mission file types via VFS)
add_executable(mission_dump src/tools/mission_dump.cpp
    src/game/mission.c src/game/env.c src/game/prp.c src/game/sqd.c
    src/game/script.c src/game/sct.c src/game/vfs.c src/game/alloc.c
    src/game/util.c src/game/globals.c src/game/sdf.c src/game/sdf_dir.c
    src/game/funstubs.c)

# VFS -> entdb integration test (loads ENTFILES through the real VFS API)
add_executable(vfs_entdb_test src/tools/vfs_entdb_test.cpp
    src/game/entdb.c src/game/vfs.c src/game/alloc.c src/game/util.c
    src/game/globals.c src/game/sdf.c src/game/sdf_dir.c src/game/funstubs.c)
# gc.h is C-safe: wrap declarations in extern "C" for C++ TUs

# Decompile script now force-creates functions at callback label addresses
# (WndProc 0x403280, dialog 0x402970, ...) so they appear in ghidra-out.
