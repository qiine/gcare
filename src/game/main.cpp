// Entry point for the recompiled Ground Control binary.
// Decompiled reference: ghidra-out/gc.c (8754 functions).
//
// On Windows: calls gc_winmain() (the cleaned FUN_00404210).
// On Linux (headless): runs the SDF parser recorded-vector tests.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include "sdf.h"
#include "sdf_dir.h"
#include "gc.h"

#ifdef _WIN32
extern "C" int gc_winmain(HINSTANCE hInstance, int cmdline_unused, const char *cmdline, int show_cmd);
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR cmdline, int show) {
    return gc_winmain(hInst, 0, cmdline ? cmdline : "", show);
}
#else
int run_sdf_tests();  /* defined below */
#endif

// First 16 bytes of the real data/Data0.sdf (recorded input for the test).
static const uint8_t data0_head[16] = {
    0x52, 0x59, 0x53, 0x87, 0xf9, 0x37, 0x04, 0x00,
    0xe8, 0x1c, 0xc5, 0x92, 0x2d, 0x1c, 0xc5, 0x92
};

static int test_dir();

#ifndef _WIN32
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    return run_sdf_tests();
}

int run_sdf_tests() {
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
    } else {
        std::printf("sdf header test: FAIL\n");
        return 1;
    }
    return test_dir();
}

// First 80 bytes of Data0.sdf's directory blob (file offset 0x10), recorded.
static const uint8_t data0_dir[80] = {
    0x09,0x1c,0xc5,0x92, 0x7f,0x62,0xc9,0x14, 0xd7,0x2c,0x99,0x62,
    0xe2,0x96,0x4c,0xb1, 0x0c,0x64,0x8a,0x2d, 0x41,0xa9,0x23,0x53,
    0x8e,0xa9,0xe8,0xd4, 0xa2,0xe8,0xd4,0x28, 0x61,0x81,0x4e,0x8d,
    0xf6,0x40,0x2e,0xd0, 0xb8,0xa6,0x56,0x19, 0x51,0x95,0x31,0xd4,
    0x75,0x3e,0x63,0x3f, 0x49,0x74,0x51,0xf1, 0x65,0x92,0x3e,0xe8,
    0xf1,0xc5,0x6d,0xe8, 0xb6,0x98,0x05,0x6e, 0x0c,0xd8,0xb5,0x3b,
    0x81,0xfd,0x8f,0xfc, 0x0c,0xeb,0x8f,0xf5
};

static int test_dir() {
    // Real dir_size is 205; only the first 80 bytes were recorded, the rest
    // zero-filled (the rolling key only depends on size + position, so the
    // recorded prefix still decodes correctly).
    uint8_t blob[205] = {0};
    sdf_entry_t entries[8];
    int n;
    std::memcpy(blob, data0_dir, sizeof data0_dir);
    n = sdf_parse_dir(blob, 205, 8, 7, entries, 8);
    if (n >= 1 && std::strcmp(entries[0].name, "ATTRIBUTEMODIFIERS") == 0 &&
        entries[0].flags == 1 && entries[0].field0 == 18) {
        std::printf("dir test: OK (first entry '%s', flags=%#x, count=%u)\n",
                    entries[0].name, entries[0].flags, entries[0].field0);
        return 0;
    }
    std::printf("dir test: FAIL (n=%d name='%s')\n", n,
                n >= 1 ? entries[0].name : "");
    return 1;
}
#endif /* !_WIN32 */
