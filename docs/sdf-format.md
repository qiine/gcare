# Ground Control `.sdf` archive format

Reverse engineered from the shipped game (GOG Anthology) and the official
`SDFextract.exe` (Massive Entertainment, 2001) via Ghidra decompilation.
All integers little-endian.

## File header

```text
0x00  u32   magic: "RYS" + version byte
             0x87535952 -> version 7, header size 0x80
             0x07535952 -> version 7 (streaming archives), header size 0x40
0x04  u32   total file size (plain, validated by the game)
0x08  u32   entry count     (obfuscated, see below)
0x0c  u32   directory size  (obfuscated)
0x10  ...   directory blob  (obfuscated)
```

Version is `(magic >> 24) & 0x3f` (7 for all Anthology archives).

## Obfuscation (rolling XOR, "FUN_00401270" in SDFextract.exe)

Applied per logical read (each read re-seeds with its own byte length):

```text
key = ~read_size ^ 0x6d3ae31b        // version 7 (0x7e183c5a for versions 5/6)
per 4-byte word:
    word ^= key
    key = ror32(key, key & 0x1f) ^ remaining_bytes
```

## Directory blob

`count` u32 offsets (relative to blob start), each pointing at an entry:

```text
entry:  u32 field0   // files: compressed size; directories: sub-entry count
        u32 offset   // file offset of payload
        u8  flags    // bit0 = directory, bit3 = obfuscated, bit7 = zlib
        char name[]  // NUL-terminated
```

## Payloads

- Directory entry: at `offset` lies `[u32 dir_size][directory blob]`, each
  read deobfuscated separately. Recurses.
- File entry: `[u32 uncompressed_size][zlib stream]` (bit7 set / 0x78 at +4).

## Tool

`cargo run -- <file.sdf> <outdir>` extracts the full tree (28k+ files from the
Anthology). See `src/sdf.rs`.
