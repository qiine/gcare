
Static reverse engineering of a classic 2000-era RTS: a clean, compilable
C/C++ recompilation of the original `gc.exe`, in the spirit of decomp projects
like zeldaret/tp. All analysis is static (Ghidra headless); the original binary
is never executed here.

This repository contains **no game assets and no original binary code**. You
need an existing legally obtained copy of the game to extract data from and to
compare against.

Targets: **Linux** and **Windows 10/11** (32-bit, via mingw-w64 cross-compile).
Languages: **C/C++** for all code; **Java** only for the Ghidra headless
decompile scripts.

## Publishing

Safe to publish as-is: no game assets, no original binary, no third-party SDK
files or verbatim docs (any local SDK copy is gitignored). Prose avoids the
game's trademarks; functional string literals from the original binary (window
class, UI text, asset filenames) are kept verbatim because they are part of its
behavior. MIT licensed (see LICENSE.md). Rename the repo to `gcare` on GitHub.

Format facts distilled from the official SDK (our own summary, no upstream
files tracked): mod archives are `<name>0.sdf` (data) + `<name>1.sdf` (streaming
audio/video) loaded from `mods/`; mission heightmaps are plain TGAs named
`Mission<N>HeightMap.tga`.

---

## Quick start

Everything is pinned in a Nix flake, so the toolchain is reproducible:

```sh
nix develop          # enter dev shell (cmake, gcc, mingw, ghidra, jdk, zlib)
nix build            # build Linux binaries -> result/bin/{gc,gcsdf}
nix build .#windows  # cross-compile Windows .exe -> result/bin/{gc.exe,gcsdf.exe}
```

Without Nix, any system with cmake + a C++17 compiler + zlib works:

```sh
# Linux
cmake -B build && cmake --build build                                                     
# Windows
cmake -B build-win -DCMAKE_TOOLCHAIN_FILE=toolchain-mingw.cmake && cmake --build build-win 
```

---

## Workflow

The reverse-engineering pipeline has three stages:

### 1. Extract game data

The game ships its assets in obfuscated `.sdf` archives. `gcsdf` decodes them:

```sh
gcsdf "/path/to/game-install/data/Data0.sdf" extracted/
```

All 10 archives (~28,000 files) can be extracted this way. The format is fully
documented in [`docs/sdf-format.md`](docs/sdf-format.md): a rolling-XOR
obfuscation layer, a nested directory structure, and zlib-compressed payloads.

### 2. Decompile the binary

Ghidra headless mode decompiles the original `gc.exe` (and `SDFextract.exe`)
to C:

```sh
analyzeHeadless ghidra-proj gc-repo \
  -import "/path/to/gc.exe" \
  -scriptPath scripts \
  -postScript DecompileAll.java \
  -deleteProject
```

Output lands in `ghidra-out/` (gitignored). This requires the Ghidra + JDK
from the Nix shell.

### 3. Clean and recompile

The decompiled C is copied into `src/game/`, cleaned up translation unit by
translation unit, and compiled into a working `gc` binary. The SDF parser
(`sdf.c` / `sdf_dir.c`) is already done and verified against recorded vectors
from the real `Data0.sdf`.

---

## What works so far

| Component | Status |
|---|---|
| SDF archive format RE | done, spec in `docs/sdf-format.md` |
| ENT entity config format | done, spec in `docs/ent-format.md`, parser in `src/game/textcfg.c` (316/316 files parse) |
| `gcsdf` extractor tool (C++) | done, extracts all 10 archives |
| SDF parser in game code (`sdf.c`, `sdf_dir.c`) | done, tested against real data |
| Ghidra headless decompile pipeline | done (`scripts/DecompileAll.java`) |
| Game recompilation (`gc`) | in progress: core loop + VFS + dxinit + gamedata + textcfg cleaned (`gc.h`, `winmain.c`, `gameloop.c`, `render.c`, `vfs.c`, `dxinit.c`, `gamedata.c`, `textcfg.c`), compiles clean on Linux headless; remaining ~8600 FUN_ stubs to clean TU by TU |

