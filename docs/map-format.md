# Ground Control mission file formats

From `extracted/DARKCONS0.sdf/MISSIONS/M1/` and the decompiled loaders
(`FUN_004a1640` = `CL_Session::SetupWorld`, `FUN_004e5950` = `Map::Load`, ...).

A mission directory `Missions/<M>/` contains (all prefixed with the mission name):

| File | Format | Loader | Content |
|---|---|---|---|
| `<M>.MAP` | binary | FUN_004e8200 | 1024x1024 grid, 16 bytes/cell (4 MB payload after header). Header starts with `GenEd Version 3.604\0` |
| `<M>HEIGHTMAP.TGA` | TGA 512x512 8-bit | FUN_004e59d0 | heightmap, vertically flipped into `DAT_0072f4a0` |
| `<M>LIGHTMAP.TGA` | TGA 512x512 RGB | FUN_004e5a60 | baked lightmap into `DAT_0072f4a2` |
| `<M>BUMPMAP.TGA` | TGA | FUN_0043a6a0 | normal/bump map |
| `<M>CLOUDMAP.TGA` | TGA | FUN_0043a6a0 | cloud layer |
| `<M>.SLP` | binary | FUN_004e5b00 | 256-byte name, u32+u32, 128*128 bytes into `DAT_0072f420`, u8 count, then count 256-byte strings |
| `<M>.MIS` | binary (24+ bytes) | FUN_004e6290 | mission info: u32 header, 8-byte mod name (`DARKCONS`), version/flag bytes |
| `<M>.PRP` | text (// comments) | FUN_004e5cb0 | entity placements / map properties (token format like .ENT) |
| `<M>.ENV` | text | env loader | fog, sun, sky, playfield origin/aspect |
| `<M>.OBN` / `.OBD` | text | loc loader | `//BEGIN TEXT <id>` ... `//END TEXT <id>` localization strings |
| `<M>.SQD` | text | squad loader | `[CRAYVEN]` section, then SQUAD blocks (entity, weapon, equip x2, count) |
| `<M>.DSC` | text | briefing | `[SUCCESS]` / `[FAILURE]` / `[SUCCESSVOICE]` sections |
| `<M>.MBX` | text | | mail/messages |
| `<M>.SCT` | text | | script triggers |
| `<M>MINIMAP.TGA`, `<M>MEGAMAP.TGA`, `<M>BRIEFINGMAP.TGA`, ... | TGA/JPG | UI | minimap, briefing screen |
| `<M>NAME.TXT`, `HISTORY.TXT` | text | | display name, campaign history |

## Map grid layout (from FUN_004e83d0)

Cell lookup: `cell = base + (x >> 2) + y + z * 0x100` where the grid base is
the 4 MB block loaded from .MAP. Each cell is 4 bytes (packed flags/height/etc);
`FUN_004e8380` converts grid coords back to world floats via `DAT_006130b8`
(cell size) and `DAT_00611380` (origin offset).

## Text formats

.ENV, .OBN, .PRP, .SQD, .DSC, .ENT all share the same token-based syntax
(see `docs/ent-format.md`): whitespace tokens, `//` comments, key + fixed
number of value tokens, unknown tokens skipped.
