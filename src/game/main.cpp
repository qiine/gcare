// Entry point placeholder for the recompiled Ground Control binary.
// Decompiled reference: ghidra-out/gc.c (8754 functions).
#include <cstdio>
#include <cstdint>
#include "sdf.h"

// First 16 bytes of the real data/Data0.sdf (recorded input for the test).
static const uint8_t data0_head[16] = {
    0x52, 0x59, 0x53, 0x87, 0xf9, 0x37, 0x04, 0x00,
    0xe8, 0x1c, 0xc5, 0x92, 0x2d, 0x1c, 0xc5, 0x92
};

int main(int argc, char** argv) {
    sdf_header_t hdr;
    if (!sdf_parse_header(data0_head, &hdr)) {
        std::printf("FAIL: bad magic\n");
        return 1;
    }
    std::printf("version=%u file_size=%u entries=%u dir_size=%u\n",
                hdr.version, hdr.file_size, hdr.entry_count, hdr.dir_size);
    // Expected values measured from the real archive:
    if (hdr.version == 7 && hdr.file_size == 276473 &&
        hdr.entry_count == 8 && hdr.dir_size == 205) {
        std::printf("sdf header test: OK\n");
        return 0;
    }
    std::printf("sdf header test: FAIL\n");
    return 1;
}
