// mpd_dump: inspect a .MPD music file. Format: 4-byte header + raw MP3 stream
// (frame sync 0xFFF3 at offset 4). This tool reports the header and validates
// the MP3 sync, and can write the stripped .mp3.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

int main(int argc, char **argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mpd_dump <file.mpd> [out.mp3]\n"); return 1; }
    FILE *f = std::fopen(argv[1], "rb");
    if (!f) { std::perror(argv[1]); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    uint8_t *buf = (uint8_t *)std::malloc(size);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    std::fclose(f);
    if (size < 8) { std::fprintf(stderr, "too small\n"); return 1; }
    uint32_t hdr;
    std::memcpy(&hdr, buf, 4);
    // MP3 frame sync = 11 bits set: buf[4]==0xFF && (buf[5]&0xE0)==0xE0
    bool sync = buf[4] == 0xFF && (buf[5] & 0xE0) == 0xE0;
    std::printf("%s: %ld bytes, hdr=0x%08x, mp3_sync_at_4=%s (0x%02x%02x)\n",
                argv[1], size, hdr, sync ? "yes" : "NO", buf[4], buf[5]);
    if (argc > 2) {
        FILE *o = std::fopen(argv[2], "wb");
        if (o) { std::fwrite(buf + 4, 1, size - 4, o); std::fclose(o); }
        std::printf("wrote %s (%ld bytes of MP3)\n", argv[2], size - 4);
    }
    std::free(buf);
    return sync ? 0 : 1;
}
