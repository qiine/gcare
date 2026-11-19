# GroundControlRE

Reverse engineering of Ground Control Anthology (Massive Entertainment, 2000),
inspired by decomp projects like zeldaret/tp.

This repository does not contain any game assets or assembly whatsoever. An
existing copy of the game is required.

target linux and windows 10/11 


## What works

- **SDF archive extractor** (pure Rust): fully decodes the game's `.sdf`
  archives, including the rolling-XOR obfuscation and nested directories.
  Extracted all 10 archives (28,280 files).

  ```sh
  cargo run -- "/path/to/Ground Control Anthology/data/Data0.sdf" out
  ```

- **Ghidra headless pipeline**: `scripts/DecompileAll.java` decompiles a PE
  to C via the nix Ghidra 12.2 package.

## Layout

- `src/` - Rust tool (`sdf.rs` = format parser, `main.rs` = CLI)
- `docs/sdf-format.md` - the reverse engineered SDF format spec
- `scripts/` - Ghidra headless scripts
- `ghidra-out/` - decompiled reference C (SDFextract.exe, gc.exe)
- `extracted/` - unpacked game data (gitignored)

## References

- Official SDK: `Complete GC SDK` (SDFextract.exe, SDFman, GenEd, mod docs)
- Game install: `steamapps/common/Ground Control Anthology/`
