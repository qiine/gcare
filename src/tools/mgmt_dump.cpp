// mgmt_dump: parse MANAGEMENTDATA flat-record files (EQUIPMENT.TXT, *.ATM)
// with the generic token/line textcfg model. E2E against shipped data.
//
// Usage: mgmt_dump <file> <key1,key2,...>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

/* We reuse a minimal inline parser here: keys are tokens, values are lines. */

static const char *skip_ws(const char *p, const char *end) {
    for (;;) {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
        if (p + 1 < end && p[0] == '/' && p[1] == '/') {
            while (p < end && *p != '\n') p++;
            continue;
        }
        return p;
    }
}

static int tok(const char **pp, const char *end, char *buf, int n) {
    const char *p = skip_ws(*pp, end);
    if (p >= end) return 0;
    int i = 0;
    while (p < end && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = 0;
    *pp = p;
    return 1;
}

static int line(const char **pp, const char *end, char *buf, int n) {
    const char *p = skip_ws(*pp, end);
    if (p >= end) return 0;
    int i = 0;
    while (p < end && *p != '\n' && i < n - 1) buf[i++] = *p++;
    buf[i] = 0;
    for (char *c = buf; *c; c++) if (c[0] == '/' && c[1] == '/') { *c = 0; break; }
    while (i > 0 && (buf[i-1] == ' ' || buf[i-1] == '\t' || buf[i-1] == '\r')) buf[--i] = 0;
    if (p < end && *p == '\n') p++;
    *pp = p;
    return 1;
}

int main(int argc, char **argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: mgmt_dump <file> <csv-keys>\n"); return 1; }
    FILE *f = std::fopen(argv[1], "rb");
    if (!f) { std::perror(argv[1]); return 1; }
    std::fseek(f, 0, SEEK_END); long size = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    char *buf = (char *)std::malloc(size + 1);
    if (std::fread(buf, 1, size, f) != (size_t)size) return 1;
    buf[size] = 0; std::fclose(f);

    /* build key set from csv */
    char keys[64][64]; int nk = 0;
    for (char *k = strtok(argv[2], ","); k && nk < 64; k = strtok(nullptr, ","))
        std::snprintf(keys[nk++], 64, "%s", k);

    const char *p = buf, *end = buf + size;
    char t[128], v[512];
    int pairs = 0;
    while (tok(&p, end, t, sizeof t)) {
        int known = 0;
        for (int i = 0; i < nk; i++) if (strcasecmp(t, keys[i]) == 0) { known = 1; break; }
        if (!known) continue;
        if (line(&p, end, v, sizeof v)) { std::printf("%s = %s\n", t, v); pairs++; }
    }
    std::printf("--- %d pairs ---\n", pairs);
    std::free(buf);
    return 0;
}
