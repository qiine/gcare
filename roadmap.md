# gcare roadmap: what's done, what's left

(Project renamed to **gcare**; prose avoids the game's trademarks. Functional
string literals from the original binary are kept verbatim — see README.)

Source of truth: `ghidra-out/gc.c` (8754 functions, 394,630 lines, raw Ghidra).
Cleaned TUs live in `src/game/`. Data formats documented in `docs/`.

Last updated: 2026-11-19 (session: **e2e.sh ALL PASS — 24 checks + bulk sweeps over ALL shipped files** (.MOT 1737, .PG 1429, .CUT 91, .PRP 108, .SCT 84, .SQD 477, .ENV 107, .MPD 1741, .MOD 2305, .OBN/.OBD 158, .CAM 12, 15/15 missions, headless session_test, settings round-trip); every shipped asset format now has a parser; headless game loop runs end-to-end incl. movement+orders+triggers; gc links (8595 stubs)). Known data quirks: LASERPULSE.MOT/.PG, M8/M14.SQD empty.

## Status legend
- ✅ done & tested
- 🟡 cleaned skeleton, deps still FUN_ stubs
- ⬜ raw decomp only

## 1. Infrastructure (src/game/)

| TU | Origin | Status |
|---|---|---|
| `sdf.c` / `sdf_dir.c` | SDF archive format | ✅ tested vs real Data0.sdf vectors |
| `textcfg.c` | token parser (FUN_005e8980 pattern) | ✅ 316/316 ENT files parse |
| `weapon.c` | WEAPONS.TXT parser (WeaponData::Load FUN_00425b50) | ✅ 245/245 weapons, E2E exit 0 |
| `tec.c` | tech tree .TEC parser | ✅ DEFAULT/MULTIPLAYER/DEFAULTX parse (12/6/12 levels) |
| `loc.c` | localization .LOC parser (id TAB text, multi-line) | ✅ 18/18 shipped .LOC files |
| `prp.c` | map props .PRP parser (PROP blocks) | ✅ 24/24 shipped .PRP files |
| `sct.c` | mission script .SCT indented token-tree parser | ✅ 24/24 shipped .SCT files |
| `sqd.c` | squad .SQD parser ([FORCE] + SQUAD records) | ✅ 76/76 non-empty (M8/M14 are empty zlib streams) |
| `env.c` | mission environment .ENV (fixed value schema) | ✅ 24/24 shipped .ENV files |

| `script.c` | script engine: SCRIPT blocks -> action lists, name-based dispatch | ✅ 84/84 .SCT execute |
| `scriptrt.c` | script runtime: real handlers incl. AddEntity spawning real entities via entdb+entity_create; 84/84 START scripts run | ✅ e2e (M1: 6 subscripts, 41 entities spawned) |
| `globals.c` | all gc.h globals in one TU (so every target links) | ✅ |
| `mission.c` | full mission loader: ENV/PRP/SCT/SQD/SLP/MAP/MIS via VFS (SetupWorld equivalent) | ✅ 15/15 campaign missions load all 7 types (M1 flags=0x7f) |
| `combat.c` | projectile spawn/step from weapon defs (Entity::Fire FUN_004fabd0 model) | ✅ all 245 weapons fire sane projectiles |
| `entcfg.c` | ENTCONFIGS.TXT ([ENTCFG] id->entity map, 182 entries) | ✅ resolves SQD ids (MARINE_B -> CC_MARINE) |
| `squad.c` | squad runtime: .SQD + ENTCONFIGS -> spawn members | ✅ squad_test: 13 squads, 46 entities spawned (M1) |
| `trigger.c` | CreateTrigger runtime: 12 trigger types, Timer/TeamEnterArea/Random eval + script firing | ✅ 84/84 .SCT trigger sets build+eval (M1: 8 triggers, 4 fire) |
| `entity.c` | entity ctor + movement (accel/turn/maxspeed from ENT def) | ✅ move_test: WC_AAVEHICLE reaches target (0,0,0)->(99.9,0,0) |
| `session.c` | **headless game session**: mission load + START + per-frame triggers = the game loop without a renderer | ✅ session_test: M1 loads 0x7f, 41 entities spawned, 12 triggers fire over 300 frames, mission ends |
| `entdb.c` | entity def DB (.ENT -> typed gc_entdef_t) | ✅ 316/316 DARKCONS0 ENTFILES (104 squads, 212 buildings) |
| `mot.c` | LightWave motion .MOT (LWMO text) | ✅ 1737/1738 (LASERPULSE.MOT is a headerless variant) |
| `pg.c` | particle generator .PG (TEXTURE + BEGIN_PHASE blocks) | ✅ 1429/1430 (LASERPULSE.PG is a mislabeled .MOT) |
| `sct.c` reuse | movie scripts .CUT | ✅ 91/91 via cut_dump |

Script engine (0x500000) original: FUN_00515430 = script-block parser (to
ENDSCRIPT, FUN_00519100 per command via numeric ID table at 0x685984,
FUN_0051aeb0 maps names), FUN_005153d0 = executor (FUN_0051a110 per cmd).
Recompiled dispatches by command name - 29 commands documented in map-format.md.
| `winmain.c` | FUN_00404210 + entry | 🟡 structure clean, calls FUN_ stubs |
| `gameloop.c` | FUN_004018a0 state machine | 🟡 |
| `render.c` | FUN_00403f20 device/resolution | 🟡 |
| `gamedata.c` | FUN_00403620 data locator | 🟡 |
| `dxinit.c` | FUN_004201d0 ddraw/dsound/dinput load | 🟡 Win32-only |
| `vfs.c` | FUN_00410dc0/00412460/004128e0 archive mount | 🟡 |
| `main.cpp` | entry: WinMain (Win) / SDF tests (Linux) | ✅ |
| `funstubs.c` | auto-generated stubs for all 8609 decompiled FUN_ (from ghidra-out/gc.c) | ✅ gc binary links; replace TU by TU |

**Tools** (E2E against shipped data): `ent_dump` (316 ENT), `weapon_dump` (245 weapons), `mgmt_dump` (EQUIPMENT.TXT/*.ATM), `tec_dump` (3 .TEC), `loc_dump` (18 .LOC), `prp_dump` (24 .PRP), `sct_dump` (24 .SCT).

**Key parsing insight**: keys are read as whitespace *tokens* (FUN_005e8980), values as whole *lines* (FUN_004121e0) — multi-word values like "TACTICAL BOMBS" are single lines. `//` comments to EOL. BEGIN <TYPE> starts a section; within WEAPON blocks the key order is fixed.

## 2. Engine subsystems by address block (8754 funcs total)

| Range | ~funcs | Lines | Subsystem | Status |
|---|---|---|---|---|
| 0x400000-0x41ffff | 398 | 28k | bootstrap, file I/O, SDF, ENT parser, DX check | 🟡 partial |
| 0x420000-0x43ffff | 443 | 23k | data parsers: weapons/equipment/ENT/ATM/TEC configs | 🟡 weapon+ENT+ATM+TEC+equipment all parse E2E; remaining: sound/texture table parsers |
| 0x440000-0x45ffff | 333 | 25k | UI dialogs, LWO model parser (BEGIN_LOD/PARTICLE), briefing | ⬜ |
| 0x460000-0x47ffff | 351 | 19k | MP lobby UI, dropship loadout, GameSpy (GCCL/GCSV) | ⬜ |
| 0x480000-0x49ffff | 375 | 19k | patch system, WON backend, CD-key, setup | ⬜ |
| 0x4a0000-0x4bffff | 397 | 23k | game session: CL_Entity, CL_Projectile, orders (DEPLOY/SCOUT/PATROL) | ⬜ |
| 0x4c0000-0x4dffff | 556 | 22k | combat, effects, hit models, IGMessageQueue | ⬜ |
| 0x4e0000-0x4fffff | 603 | 25k | map load (.MAP/.SLP/.PRP/.MIS), attribute modifiers, scripts, netcode | ⬜ (format doc done) |
| 0x500000-0x51ffff | 346 | 22k | mission script engine (ATTACK/DEFEND/Guard...) | ⬜ |
| 0x520000-0x53ffff | 259 | 22k | DirectDraw renderer: surfaces, textures, display modes | ⬜ |
| 0x540000-0x55ffff | 707 | 31k | **third-party: WON ad API** + kernel32 wrappers | ⬜ skip/replace |
| 0x560000-0x57ffff | 409 | 24k | **third-party: ImageMagick** (GIF/BMP/JPG decode) | ⬜ use system lib |
| 0x580000-0x59ffff | 1028 | 31k | **third-party: HTTP client + Titan net lib + PK crypto** | ⬜ replace |
| 0x5a0000-0x5bffff | 1326 | 36k | **third-party: WON/Titan multiplayer protocol** | ⬜ replace |
| 0x5c0000-0x5dffff | 735 | 28k | event log, XAudio, win32 wrappers | ⬜ |
| 0x5e0000-0x5fffff | 488 | 16k | **MSVC/MFC runtime** (Afx*, CRT, exceptions) | ❌ never recompile |

~3600 funcs are third-party/runtime (0x54-0x5f) — replace with system libs or drop.
~5100 funcs are actual game code to clean.

## 3. Asset formats (28,280 files in extracted/)

| Format | Count | Magic / notes | Parser status |
|---|---|---|---|
| .TGA | 6858 | standard TGA (heightmap/lightmap/minimap) | ⬜ trivial |
| .SWD | 3682 | custom compressed palette texture: read into 4B/px buffer, neighbor-average delta pass + quant (FUN_0051df70) + palette map (FUN_0051dd80) + mipmaps, palette from .PAL (256x4 BGRA), dims from sibling .TGA. Exact decode needs binary verify | 🟡 pipeline mapped (FUN_00521420), pixel decode pending |
| .PAL | 3666 | 256x4 BGRA palette (0x400 bytes) | ✅ trivial |
| .WAV | 3406 | RIFF WAVE | ✅ standard |
| .MOD | 2305 | binary model: 23B header (12B + u16 + u16 + u32 + 3B) + model name cstr + file-base cstr, then recursive body (FUN_004305a0: 7 flags, 4 u32, 3 cstr, 4 vec3, counted anims/children/items) | ✅ mod_dump header 2305/2305 |
| .MPD | 1741 | 4-byte header (u32) + raw MP3 stream (sync 0xFFF3 at offset 4) | ✅ mpd_dump 1741/1741 |
| .MOT | 1738 | LightWave motion "LWMO" text: magic, version, channels, frames, then per-frame (5 ints + 9 floats) | ✅ mot.c 1737/1738 |
| .PG | 1430 | particle gen text: TEXTURE/ANIM_TIME/V0/VMAX/BEGIN_PHASE... | ✅ pg.c 1429/1430 |
| .ENT | 856 | entity defs, token text | ✅ textcfg done (316/316) |
| WEAPONS.TXT | 1 | 245 weapon defs, BEGIN WEAPON/MOVER/REPTYPE | ✅ weapon.c (245/245) |
| .ATM / EQUIPMENT.TXT | ~120 | attribute modifiers / equipment records | ✅ mgmt_dump (flat key-line records) |
| .TEC | 4 | tech tree ([TECHLEVEL N CATEGORY] lists) | ✅ tec.c (all shipped .TEC files) |
| .LOC | 117 | localization (id TAB text, multi-line) | ✅ loc.c (18/18 in DARKCONS0) |
| .OBN/.OBD | 158 | mission text: //BEGIN TEXT <id> ... //END TEXT <id> | ✅ obn.c (all shipped; some legitimately empty) |
| .PRP | 108 | map props (PROP blocks: model/collision/pos/rot) | ✅ prp.c (24/24 sampled) |
| .TXT/.SQD/.LOC/.PRP/.ENV/.OBD/.OBN/.ATM/.DSC/.SES/.MS2 | ~2500 | token text configs | ✅ all parsed (see tools) |
| .CUT | 91 | movie script [FRAME N] blocks | ✅ cut_dump 91/91 (sct tree parser) |
| .MAP | 79 | GenEd binary, 1024x1024x16B grid | ⬜ format noted |
| .SLP/.MIS | ~180 | .SLP=raw 512x512 slope grid; .MIS=24B mission header | ✅ decoded |
| .SE2 | 80 | special-equipment/sky model binary (u32 + floats + name) | 🟡 header mapped |
| .TEM | 79 | mission meta text (FLAGZONE MISSION, Terrain, Teams, ...) | ✅ plain text |
| .SES | 28 | session config text (mission, timelimit, reinforcements...) | ✅ plain textcfg |
| CAPABILITIES.TXT | 2 | obfuscated binary (CD-key/online caps) | ⬜ encrypted, skip |
| .MBX | 79 | mailbox text (// comments + BEGIN TEXT blocks) | ✅ obn-style |
| .SCT/.OBN | ~240 | scripts + mission text | ✅ sct.c / obn.c |
| .LWO | few | LightWave 3D "FORM...LWOB" | ✅ standard |
| .BIK | 13 | RAD Bink video ("BIKi" magic) - cutscenes | ✅ standard (ffmpeg/rad) |
| .JPG | 66 | standard JPEG | ✅ standard |

## 4. Suggested order of attack

1. ~~**Data parsers** (0x420000-0x43ffff)~~ — ✅ DONE: ENT/WEAPONS/EQUIPMENT/ATM/TEC/LOC/PRP/SCT/SQD all parse E2E.
2. **Map/session load** (0x4e0000) — ✅ DONE: mission.c loads all 7 mission file types through the real VFS API; 15/15 campaign missions pass in e2e.sh.
3. **Script engine** (0x500000) — ✅ parser + dispatcher + runtime done (script.c/scriptrt.c, 84/84 .SCT run via e2e.sh); remaining: real AddEntity/CreateTrigger handlers (need entity/trigger systems)
4. **Entity/combat** (0x4a0000-0x4dffff) — ✅ FULL HEADLESS LOOP WORKS: session.c loads mission, runs scripts, spawns entities, fires triggers, steps movement, applies orders, builds+spawns squads (e2e: session_test, squad_test, move_test, combat_test, trigger_test). entdb 316/316, entcfg 182, combat 245/245, triggers 84/84, squads 13/46. **← remaining**: combat targeting, formation movement, netcode sync
5. **Renderer** (0x520000-0x53ffff) — DirectDraw (Windows-only; can't test headless). .SWD texture path mapped (pixels + .PAL palette + sibling .TGA dims, FUN_00521420); .MOD binary partially decoded. **← next major**
4. **Entity/combat** (0x4a0000-0x4dffff) — the actual RTS gameplay.
3. **Script engine** (0x500000) — mission trigger logic (CreateTrigger TeamEnterArea/Random...).
4. **Entity/combat** (0x4a0000-0x4dffff) — the actual RTS gameplay.
5. **Renderer** (0x520000-0x53ffff) — DirectDraw, biggest visual payoff. Windows-only.
6. **UI/menus** (0x440000-0x47ffff) — ✅ DIALOGS/*.TXT widget layouts parsed (dialog.c, 347/347 files; PICTURE/BUTTON/TEXT/LIST/...); remaining: widget runtime + MFC replacement on Windows.
7. **Audio** — dsound wrappers + .WAV/.MPD playback.
8. **Netcode** — 🟡 protocol mapped: CL_Session::Parse* (0x4a2xxx) — u16 entity ids into a 600-entry table (DAT_006e6320); messages: CreateEntity (FUN_004a2610), DestroyEntity (FUN_004a26b0), EntityUpdate, CreateProjectile, SquadStats, PowerUpdate, SoundTrack, PingReply, EntityCache/WeaponCache/MovieCache, SetupComplete, HandleCommand (IGC). Replace Titan/WON (0x580000-0x5bffff) with own impl or stub for single-player; single-player already works headless.
9. **Replace third-party**: ImageMagick -> stb_image, ad API -> drop, HTTP -> own/skip.

## 5. Build targets

- Linux headless: ✅ `cmake -B build && cmake --build build` builds all 12 targets; `gc` runs SDF vector tests. ZLIB optional (only gcsdf needs it).
- Windows mingw: full game possible once DirectDraw TUs are cleaned.
- **Linking strategy**: `scripts/gen_stubs.py` regenerates `funstubs.c` (no-op per FUN_ without a real impl; REAL_IMPL list in the script). Binary links today; each cleaned TU moves a FUN_ from stub to real.
