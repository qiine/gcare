# gcare

**G**round **C**ontrol **A**nthology **R**everse **E**ngineered.

Static reverse engineering of a 2000-era real-time tactics game: a clean,
compilable C/C++ recompilation of the original `gc.exe`, in the spirit of
decomp projects like zeldaret/tp. All analysis is static (Ghidra headless);
the original binary is never executed here.

This repository contains **no game assets and no original binary code**. You
need an existing legally obtained copy of the game to extract data from and
to compare against (look in your Steam library install directory).

> Note: the project name and prose avoid the game's trademarks, but functional
> string literals (window class, UI text, asset filenames) are kept verbatim
> because they are part of the original binary's behavior.

## Publishing

The repo is intended to be safe to publish: it contains **no game assets, no
original binary, and no verbatim third-party SDK documents** (the local SDK
copy is gitignored). What remains is our own clean-room-style C/C++ code plus
format documentation. Renaming the repo to `gcare` on GitHub is recommended.

Targets: **Linux** and **Windows 10/11** (32-bit, via mingw-w64 cross-compile).
Languages: **C/C++** for all code; **Java** only for the Ghidra headless
decompile scripts.

---

## Quick start (Nix)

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

---

## Project layout

```
src/game/           cleaned, compilable C/C++ sources (the recompiled game)
src/tools/          CLI tools (gcsdf = SDF archive extractor)
docs/               reverse-engineered format specs (SDF)
scripts/            Ghidra headless scripts (Java)
flake.nix           Nix flake: dev shell + Linux/Windows build packages
toolchain-mingw.cmake  mingw-w64 cross-compile toolchain file
ghidra-out/         decompiled reference C from Ghidra (gitignored)
extracted/          unpacked game data (gitignored)
```

---

## References

- Official SDK: `Complete GC SDK` (SDFextract.exe, SDFman, GenEd, mod docs)
- Game install: your Steam library's install dir for the game (data/Data0.sdf etc.)
- Decomp inspiration: [zeldaret/tp](https://github.com/zeldaret/tp)
