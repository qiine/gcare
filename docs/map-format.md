# Ground Control mission file formats

From `extracted/DARKCONS0.sdf/MISSIONS/M1/` and the decompiled loaders
(`FUN_004a1640` = `CL_Session::SetupWorld`, `FUN_004e5950` = `Map::Load`, ...).

A mission directory `Missions/<M>/` contains (all prefixed with the mission name):

| File | Format | Loader | Content |
|---|---|---|---|
| `<M>.MAP` | binary | FUN_004e5b00 | 255-byte header read (contains `GenEd Version 3.604\0`), u32 width=0x80, u32 height=0x80, then 128x128 byte grid into `DAT_0072f420`, u8 name-count, then count 256-byte name strings (e.g. `GLA_Mou2`, `LA_Mou3` = mountain/region names) |
| `<M>.SLP` | binary | FUN_004e8200 | raw 512x512 byte slope grid (exactly 0x40000 bytes, no header), row-flipped into a global 256KB buffer |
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

## Grid layouts

- **.SLP slope grid**: 512x512 bytes, 1 byte/cell, stored in a 0x40000 buffer.
  Cell lookup (FUN_004e83d0): `cell = base + 0xc + x + y * 0x100` (row stride 256).
  Grid->world (FUN_004e8380): `world = (grid + DAT_00611380) * DAT_006130b8`.
- **.MAP grid**: 128x128 bytes into `DAT_0072f420` (from FUN_004e5b00: 255B hdr,
  u32 w=128, u32 h=128, 16384 bytes, u8 count, count*256B names).
- **Heightmap**: 512x512 8-bit TGA, vertically flipped into `DAT_0072f4a0` (FUN_004e59d0).
- **Lightmap**: 512x512 RGB TGA into `DAT_0072f4a2` (FUN_004e5a60).

## Text formats

.ENV, .OBN, .PRP, .SQD, .DSC, .ENT all share the same token-based syntax
(see `docs/ent-format.md`): whitespace tokens, `//` comments, key + fixed
number of value tokens, unknown tokens skipped.
