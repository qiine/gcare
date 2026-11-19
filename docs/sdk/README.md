# Official GC SDK reference docs

Copied from the local SDK copy (gitignored, contains upstream binaries):
- repo-local: `Complete GC SDK/`
- also at: `/home/qm/Personal/Assets/Software/RepoHub/Tools/Media/VideoGames/GroundControl/Complete GC SDK/`
These are the original Massive Entertainment SDK documents:

| File | Tool | Notes |
|---|---|---|
| `SDFman.txt` | SDFman.exe | SDF archive packer - confirms mod SDFs: `<name>0.sdf` (data), `<name>1.sdf` (streaming: sound/music/video) |
| `SDFextract.txt` | SDFextract.exe | Official extractor (we decompiled this into `ghidra-out/sdfextract.c`) |
| `GC-MOD-SDK2-ReadMe1st.TXT` | Mod SDK 2.0 | Testbed setup: extract all SDFs into `Testbed/`, mod via `mods/<name>0.sdf` + `mods/<name>1.sdf` |
| `Mp3ToMpd-readme.txt` | Mp3ToMpd.exe | MP3 -> MPD (game music format) converter |
| `SqdED_manual.txt` | SqdEd.exe | Squad file editor manual |
| `readme.txt` (gcheightmaps) | - | Mission heightmap TGA naming: `Mission<N>HeightMap.tga`, `W_Mission<N>...` (World?) |

The `.doc` files (GenEd manual, BrfEd2 manual, GC-MOD-SDK2-Main.doc, groundcontrolmodsdk.doc)
are binary Word docs - kept in `Complete GC SDK/` only.
