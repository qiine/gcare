/* Token-based text config parser for Ground Control data files.
 * Cleaned from the tokenizer FUN_005e8980 + parser pattern in FUN_004212c0.
 *
 * Model: whitespace-delimited tokens, "//" skips to end of line.
 * Read a token; if it matches a key in the table, consume `arity` value
 * tokens and emit them via the callback; otherwise skip the token.
 */
#include "textcfg.h"
#include <string.h>
#include <ctype.h>

/* Read the next token from *pp (bounded by end). Skips whitespace and
 * // comments. Writes NUL-terminated token into buf. Returns 1 if a token
 * was read, 0 at end of input. */
static int next_token(const char **pp, const char *end, char *buf, int buf_size) {
    const char *p = *pp;
    for (;;) {
        while (p < end && isspace((unsigned char)*p)) p++;
        if (p + 1 < end && p[0] == '/' && p[1] == '/') {
            while (p < end && *p != '\n') p++;
            continue;
        }
        break;
    }
    if (p >= end) { *pp = p; return 0; }
    int n = 0;
    while (p < end && !isspace((unsigned char)*p) && n < buf_size - 1)
        buf[n++] = *p++;
    buf[n] = '\0';
    *pp = p;
    return 1;
}

static int key_equals(const char *tok, const char *key) {
    /* case-insensitive compare */
    while (*tok && *key) {
        if (toupper((unsigned char)*tok) != toupper((unsigned char)*key)) return 0;
        tok++; key++;
    }
    return *tok == '\0' && *key == '\0';
}

int textcfg_parse(const char *data, size_t size,
                  const textcfg_key_t *keys, textcfg_cb cb, void *user) {
    const char *p = data;
    const char *end = data + size;
    char tok[256], val[512];
    int count = 0;

    while (next_token(&p, end, tok, sizeof(tok))) {
        const textcfg_key_t *hit = NULL;
        for (const textcfg_key_t *k = keys; k->key; k++) {
            if (key_equals(tok, k->key)) { hit = k; break; }
        }
        if (!hit) continue;  /* unknown token: skip (free text, etc.) */

        for (int i = 0; i < hit->arity; i++) {
            if (!next_token(&p, end, val, sizeof(val))) break;
            if (!cb(hit->key, val, user)) return count;
            count++;
        }
    }
    return count;
}
