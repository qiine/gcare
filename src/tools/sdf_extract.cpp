// gcsdf - extract the game's .sdf archives.
// Usage: gcsdf <file.sdf> [outdir]
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <zlib.h>

extern "C" {
#include "../game/sdf.h"
#include "../game/sdf_dir.h"
}

namespace fs = std::filesystem;

static std::vector<uint8_t> read_file(const char* path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        std::fprintf(stderr, "read %s: cannot open\n", path);
        return {};
    }
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),
                                 std::istreambuf_iterator<char>());
}

static bool write_file(const fs::path& path, const uint8_t* data, size_t len) {
    fs::create_directories(path.parent_path());
    std::ofstream f(path, std::ios::binary);
    if (!f) {
        std::fprintf(stderr, "write %s: cannot create\n", path.string().c_str());
        return false;
    }
    f.write(reinterpret_cast<const char*>(data), len);
    return f.good();
}

// Decompress zlib stream at data[4..] (first u32 is uncompressed size).
static bool inflate_payload(const uint8_t* data, size_t len, std::vector<uint8_t>& out) {
    if (len < 5 || data[4] != 0x78) return false;
    uLongf dest_len = 0;
    std::memcpy(&dest_len, data, 4);
    out.resize(dest_len);
    int rc = uncompress(out.data(), &dest_len, data + 4, len - 4);
    if (rc != Z_OK) return false;
    out.resize(dest_len);
    return !out.empty();
}

static int extract_entries(const std::vector<uint8_t>& raw, uint32_t version,
                           const sdf_entry_t* entries, int count,
                           const fs::path& outdir, int& ok_count) {
    for (int i = 0; i < count; i++) {
        const sdf_entry_t& e = entries[i];
        std::string rel = e.name;
        for (auto& c : rel) if (c == '\\') c = '/';
        fs::path out = outdir / rel;

        if (e.flags & SDF_FLAG_DIR) {
            // Nested directory: payload at e.offset is [u32 dir_size][blob]
            if (e.offset + 4 > raw.size()) {
                std::fprintf(stderr, "dir %s: offset out of range\n", rel.c_str());
                continue;
            }
            uint32_t sub_dir_size;
            std::memcpy(&sub_dir_size, raw.data() + e.offset, 4);
            // Deobfuscate the dir_size word first (it's its own 4-byte read)
            sdf_deobfuscate(&sub_dir_size, 4, version);
            size_t blob_off = e.offset + 4;
            if (blob_off + sub_dir_size > raw.size()) {
                std::fprintf(stderr, "dir %s: blob out of range\n", rel.c_str());
                continue;
            }
            std::vector<uint8_t> blob(raw.begin() + blob_off,
                                      raw.begin() + blob_off + sub_dir_size);
            std::vector<sdf_entry_t> sub(e.field0);
            int n = sdf_parse_dir(blob.data(), sub_dir_size, e.field0, version,
                                  sub.data(), (int)sub.size());
            fs::create_directories(out);
            extract_entries(raw, version, sub.data(), n, out, ok_count);
        } else {
            // File entry
            size_t start = e.offset;
            size_t end = start + e.field0;
            if (end > raw.size()) {
                std::fprintf(stderr, "extract %s: out of range\n", rel.c_str());
                continue;
            }
            std::vector<uint8_t> data(raw.begin() + start, raw.begin() + end);
            if (e.flags & SDF_FLAG_OBFUSCATED) {
                sdf_deobfuscate(reinterpret_cast<uint32_t*>(data.data()),
                                (uint32_t)data.size(), version);
            }
            if (e.flags & SDF_FLAG_ZLIB) {
                std::vector<uint8_t> inflated;
                if (inflate_payload(data.data(), data.size(), inflated)) {
                    data = std::move(inflated);
                }
            }
            if (write_file(out, data.data(), data.size())) {
                ok_count++;
                std::printf("%10zu  %s\n", data.size(), out.string().c_str());
            }
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: gcsdf <file.sdf> [outdir]\n");
        return 2;
    }
    const char* sdf_path = argv[1];
    fs::path outdir = argc >= 3 ? argv[2] : "out";

    auto raw = read_file(sdf_path);
    if (raw.empty()) return 1;
    std::printf("file: %s (%zu bytes)\n", sdf_path, raw.size());

    if (raw.size() < 16) {
        std::fprintf(stderr, "file too small\n");
        return 1;
    }
    sdf_header_t hdr;
    if (!sdf_parse_header(raw.data(), &hdr)) {
        std::fprintf(stderr, "not an SDF archive (bad magic)\n");
        return 1;
    }
    std::printf("version=%u file_size=%u (matches: %s) entries=%u dir_size=%u\n",
                hdr.version, hdr.file_size,
                hdr.file_size == raw.size() ? "yes" : "no",
                hdr.entry_count, hdr.dir_size);

    if (16 + hdr.dir_size > raw.size()) {
        std::fprintf(stderr, "directory blob out of range\n");
        return 1;
    }
    std::vector<uint8_t> blob(raw.begin() + 16, raw.begin() + 16 + hdr.dir_size);
    std::vector<sdf_entry_t> entries(hdr.entry_count);
    int n = sdf_parse_dir(blob.data(), hdr.dir_size, hdr.entry_count,
                          hdr.version, entries.data(), (int)entries.size());

    fs::create_directories(outdir);
    int ok = 0;
    extract_entries(raw, hdr.version, entries.data(), n, outdir, ok);
    std::printf("extracted %d files -> %s\n", ok, outdir.string().c_str());
    return 0;
}
