# Ground Control `.ENT` entity definition format

Reverse engineered from extracted `ENTFILES/*.ENT` (316 files in DARKCONS0.sdf)
and the decompiled parser `FUN_004212c0` @ 0x004212c0 in `ghidra-out/gc.c`.

## Syntax

Token-based, not line-based:

- Whitespace-delimited **tokens** (spaces, tabs, newlines all equivalent).
- `//` starts a comment running to end of line.
- A **key** token is matched (case-insensitively) against the parser's hardcoded
  key table. On match, the parser consumes a fixed number of **value tokens**
  (`arity`) and stores them in the entity struct.
- Tokens that don't match any key are **skipped silently** (used for free-text
  description lines like `Create an aimer`).
- Flag keys have arity 0 (no value token consumed).

## Key table (from decompiled FUN_004212c0, arity verified against all 316 files)

| Key | Arity | Meaning |
|---|---|---|
| ModName | 1 | mod identifier (GC, DARKCONS, ...) |
| Class | 1 | SQUAD or BUILDING |
| Force | 1 | CRAYVEN or WRATH (or PHOENIX) |
| Branch | 1 | INFANTRY, TANK, AERODYNE, FIXEDGUN, BUILDING, SUPPORT |
| MoverType | 1 | vehicle, hover |
| Model | 1 | LWO model/animation name |
| WreckModel | 1 | wreck model (repeatable) |
| DeathChunkModel | 1 | death debris model |
| DeathChunkSpeedScale | 1 | |
| DeathChunkTimeToLive | 1 | |
| Radius / Height / PivotHeight | 1 each | collision cylinder |
| SlopeModifier | 4 | count, sizeX, height, sizeZ |
| SlopeBorder | 1 | |
| ChildOffset | 3 | X Y Z |
| BarrelOffset | 3 | X Y Z |
| FireOffset | 3 | X Y Z |
| FireOffsetCount | 1 | |
| TurnOffset | 1 | |
| StaticFireDir | 3 | X Y Z |
| AimerXDegLimits / AimerYDegLimits | 2 each | min max |
| MaxUnits | 1 | squad size |
| DefaultTeam | 1 | 0-based default team |
| Name / Description | 1 each | localization IDs |
| BranchSortOrderValue | 1 | UI sort |
| MultiplayerScorePerEntity | 1 | |
| Button | 1 | UI icon tga |
| MinimapImportance | 1 | |
| Acceleration / Friction / MaxSpeed / TurnSpeed / HeadTurnSpeed | 1 each | movement |
| ViewRange / Perception / Stealth / FlyingHeight | 1 each | sensors |
| ProjectileProtection / EnergyProtection / Power | 1 each | combat stats |
| AmbientSound / SoundBank | 1 each | audio |
| AmbientSoundBaseFrequency / TurretSoundBaseFrequency | 1 each | |
| EasterEggAnimalType | 1 | |
| StayVisibleWhenSeen | 0 | flag |
| NoTeamMarker / RadarSight | 0 | flag |
| UseAimer / AimerControl / AimerInXControl / AimerInYControl | 0 | flag |
| Healer / APCLoadable / FleshFlag / NoDefaultDeathEffect / Deployable / Tutorial | 0 | flag |
| APCButton | 1 | |

## Tool

`ent_dump <file.ent>` (src/tools/ent_dump.cpp) parses any .ENT with the generic
token parser in `src/game/textcfg.c` and prints `key = value` pairs.
Verified against all 316 files in DARKCONS0.sdf/ENTFILES.
