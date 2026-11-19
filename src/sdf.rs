//! Ground Control `.sdf` archive format, reverse engineered from SDFextract.exe
//! (Massive Entertainment, 2001) via Ghidra decompilation.
//!
//! Layout (little-endian):
//! ```text
//! 0x00  u32   magic: "RYS" + version byte (0x87535952 for v7)
//! 0x04  u32   total file size (plain, validated against the real file)
//! 0x08  u32   entry count      \  obfuscated: each of these is a separate
//! 0x0c  u32   directory size    > 4-byte "read", XOR-rolling-key with
//! 0x10  ...   directory blob     /  seed ~4 ^ 0x6d3ae31b, then the blob is
//!                                    read in one piece with its own seed
//! ```
//!
//! Directory blob: `count` u32 offsets (relative to blob start), each pointing
//! at an entry:
//! ```text
//! entry: u32 compressed_size, u32 file_offset, u8 flags, char name[] (NUL)
//!   flags & 0x08 -> data obfuscated (rolling XOR, seed ~size ^ 0x6d3ae31b)
//!   flags & 0x80 -> data = u32 uncompressed_size + zlib stream
//! ```
//!
//! Rolling XOR (FUN_00401270 in SDFextract.exe), version 7 seed constant:
//! ```text
//! key = ~size ^ 0x6d3ae31b          // size = length of this read in bytes
//! per 4-byte word: word ^= key; key = ror32(key, key & 0x1f) ^ remaining
//! ```

pub const MAGIC_V7: u32 = 0x8753_5952; // "RYS\x87"
const KEY_SEED_V7: u32 = 0x6d3a_e31b;
const KEY_SEED_V56: u32 = 0x7e18_3c5a;

pub fn version_of(magic: u32) -> u32 {
    (magic >> 24) & 0x3f
}

fn seed(version: u32, size: u32) -> u32 {
    let c = match version {
        5 | 6 => KEY_SEED_V56,
        _ => KEY_SEED_V7,
    };
    !size ^ c
}

/// In-place rolling XOR deobfuscation, exactly as FUN_00401270 does it.
pub fn deobfuscate(buf: &mut [u8], version: u32) {
    let mut key = seed(version, buf.len() as u32);
    let mut remaining = buf.len() as u32;
    for chunk in buf.chunks_exact_mut(4) {
        let word = u32::from_le_bytes([chunk[0], chunk[1], chunk[2], chunk[3]]);
        chunk.copy_from_slice(&(word ^ key).to_le_bytes());
        let shift = key & 0x1f;
        key = key.rotate_right(shift) ^ remaining;
        remaining = remaining.wrapping_sub(4);
    }
}

fn deobf_read4(raw: &[u8], off: usize, version: u32) -> u32 {
    let mut b = raw[off..off + 4].to_vec();
    deobfuscate(&mut b, version);
    u32::from_le_bytes(b.try_into().unwrap())
}

#[derive(Debug, Clone)]
pub struct Entry {
    pub name: String,
    pub file_offset: u32,
    pub comp_size: u32,
    pub flags: u8,
}

#[derive(Debug)]
pub struct Sdf {
    pub version: u32,
    pub file_size: u32,
    pub entries: Vec<Entry>,
}

impl Sdf {
    pub fn parse(raw: &[u8]) -> Option<Sdf> {
        if raw.len() < 16 {
            return None;
        }
        let magic = u32::from_le_bytes(raw[0..4].try_into().unwrap());
        let version = version_of(magic);
        let _ = MAGIC_V7;
        if &raw[..3] != b"RYS" || !(5..=7).contains(&version) {
            return None;
        }
        let file_size = u32::from_le_bytes(raw[4..8].try_into().unwrap());
        let count = deobf_read4(raw, 8, version);
        let dir_size = deobf_read4(raw, 12, version) as usize;
        if 16 + dir_size > raw.len() {
            return None;
        }
        let mut blob = raw[16..16 + dir_size].to_vec();
        deobfuscate(&mut blob, version);

        let mut entries = Vec::new();
        for i in 0..count as usize {
            let off = u32::from_le_bytes(blob[4 * i..4 * i + 4].try_into().unwrap()) as usize;
            if off + 9 > blob.len() {
                break;
            }
            let comp_size = u32::from_le_bytes(blob[off..off + 4].try_into().unwrap());
            let file_offset = u32::from_le_bytes(blob[off + 4..off + 8].try_into().unwrap());
            let flags = blob[off + 8];
            let name_end = blob[off + 9..]
                .iter()
                .position(|b| *b == 0)
                .map(|p| off + 9 + p)
                .unwrap_or(blob.len());
            let name = String::from_utf8_lossy(&blob[off + 9..name_end]).into_owned();
            entries.push(Entry { name, file_offset, comp_size, flags });
        }
        Some(Sdf { version, file_size, entries })
    }

    /// Extract one entry's payload: deobfuscate if needed, inflate if needed.
    /// File payloads are `[u32 uncompressed_size][zlib stream]`.
    pub fn extract<'a>(&self, raw: &'a [u8], e: &Entry) -> Option<Vec<u8>> {
        let start = e.file_offset as usize;
        let end = start + e.comp_size as usize;
        if end > raw.len() {
            return None;
        }
        let mut data = raw[start..end].to_vec();
        if e.flags & 0x08 != 0 {
            deobfuscate(&mut data, self.version);
        }
        if data.len() > 4 && data[4] == 0x78 {
            use std::io::Read;
            let mut dec = flate2::read::ZlibDecoder::new(&data[4..]);
            let mut out = Vec::new();
            if dec.read_to_end(&mut out).is_ok() && !out.is_empty() {
                return Some(out);
            }
        }
        Some(data)
    }

    /// Parse a nested directory. For directory entries the parent entry's
    /// first u32 is the sub-entry count; at file_offset the archive stores
    /// [u32 dir_size][blob], each read deobfuscated separately.
    pub fn parse_dir_blob(&self, raw: &[u8], count: u32) -> Option<Vec<Entry>> {
        if raw.len() < 4 {
            return None;
        }
        let dir_size = deobf_read4(raw, 0, self.version) as usize;
        if 4 + dir_size > raw.len() || count as usize * 4 > dir_size {
            return None;
        }
        let mut tab = raw[4..4 + dir_size].to_vec();
        deobfuscate(&mut tab, self.version);
        let tab = &tab[..];
        let mut entries = Vec::new();
        for i in 0..count as usize {
            let off = u32::from_le_bytes(tab[4 * i..4 * i + 4].try_into().unwrap()) as usize;
            if off + 9 > tab.len() {
                break;
            }
            let comp_size = u32::from_le_bytes(tab[off..off + 4].try_into().unwrap());
            let file_offset = u32::from_le_bytes(tab[off + 4..off + 8].try_into().unwrap());
            let flags = tab[off + 8];
            let name_end = tab[off + 9..]
                .iter()
                .position(|b| *b == 0)
                .map(|p| off + 9 + p)
                .unwrap_or(tab.len());
            let name = String::from_utf8_lossy(&tab[off + 9..name_end]).into_owned();
            entries.push(Entry { name, file_offset, comp_size, flags });
        }
        Some(entries)
    }
}
