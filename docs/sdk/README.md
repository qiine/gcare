# Official SDK reference (local only)

The original developer's SDK (SDF packer/extractor, map editor, squad/briefing
editors, heightmaps) is kept **outside this repo** (gitignored) because it
contains upstream binaries and verbatim third-party docs:

- repo-local: `Complete GC SDK/`
- also at: `~/Personal/Assets/Software/RepoHub/Tools/Media/VideoGames/.../Complete GC SDK/`

Useful facts learned from it (summarized here, so the verbatim docs don't need
to be tracked):

- Mod archives are `<name>0.sdf` (data) + `<name>1.sdf` (streaming: sound/music/video).
- Mods load from `mods/<name>0.sdf` + `mods/<name>1.sdf` (see `PACKMOD` handling).
- Mission heightmaps are plain TGAs named `Mission<N>HeightMap.tga` (+ `W_` prefixed).
- `SDFextract.exe` is the official extractor (we decompiled it: `ghidra-out/sdfextract.c`).
