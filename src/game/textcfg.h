#ifndef GC_TEXTCFG_H
#define GC_TEXTCFG_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Token-based parser for GC text config files (.ENT, .TEC, ...).
 *
 * The original tokenizer (FUN_005e8980) reads whitespace-delimited tokens and
 * skips "//" comments to end-of-line. The parser (FUN_004212c0) reads a token,
 * matches it against a hardcoded key table, and consumes a fixed number of
 * value tokens per key. Unrecognized tokens are skipped.
 *
 * We keep the same model: the caller provides a key table with per-key arity.
 */

typedef struct {
    const char *key;   /* uppercase key token, e.g. "MODEL" */
    int arity;         /* number of value tokens to consume (0 = flag) */
} textcfg_key_t;

/* Callback invoked for each (key, value) pair. Multi-token values invoke it
 * once per token with the same key. Return nonzero to continue, 0 to stop.
 * Returning 0 from an unknown-token skip is not triggered (skips are silent). */
typedef int (*textcfg_cb)(const char *key, const char *value, void *user);

/* Parse data as a token stream. keys[] is a NULL-terminated array.
 * Returns number of (key,value) pairs delivered. */
int textcfg_parse(const char *data, size_t size,
                  const textcfg_key_t *keys, textcfg_cb cb, void *user);

#ifdef __cplusplus
}
#endif

#endif
