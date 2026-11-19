/* Core CRT-equivalent utilities used across the decompiled game.
 * Real implementations replacing the funstubs entries:
 *   FUN_005407a3 = strcmp (case-sensitive), FUN_00548c10 = stricmp (case-insens)
 *   FUN_00540798 = atoi, FUN_0053ea11 = atof, FUN_0053f29e = vsprintf-style
 *   FUN_005e7e4a = path join ("a" + "b" -> "a\\b" or "a/b")
 */
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>

/* FUN_00548c10: case-insensitive compare (CRT _stricmp). Returns 0 if equal. */
int FUN_00548c10(const char *a, const char *b) {
    return strcasecmp(a, b);
}

/* FUN_005407a3: strcmp (case-sensitive per DAT_00c0d5ac==0 path). */
int FUN_005407a3(const char *a, const char *b) {
    return strcmp(a, b);
}

/* FUN_00540798: atoi */
int FUN_00540798(const char *s) {
    return (int)strtol(s, NULL, 10);
}

/* FUN_0053ea11: atof */
double FUN_0053ea11(const char *s) {
    return strtod(s, NULL);
}

/* FUN_0053f29e: sprintf-style into dst (dst is a CString/char buf in callers) */
int FUN_0053f29e(char *dst, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vsprintf(dst, fmt, ap);
    va_end(ap);
    return n;
}

/* FUN_005e7e4a: join two path parts with the platform separator.
 * Original builds "<a>\\<b>" on Windows. We use '/' for portability;
 * the VFS normalizes both. */
int FUN_005e7e4a(char *dst, const char *a, const char *b) {
    if (!a && !b) { dst[0] = 0; return 0; }
    if (!a) return sprintf(dst, "%s", b ? b : "");
    if (!b) return sprintf(dst, "%s", a);
    /* avoid double separator */
    size_t la = strlen(a);
    if (la > 0 && (a[la - 1] == '/' || a[la - 1] == '\\'))
        return sprintf(dst, "%s%s", a, b);
    return sprintf(dst, "%s/%s", a, b);
}

/* ends-with helper (used as FUN_00548c10(path, suffix) == 0 in some spots) */
int gc_str_ends_with(const char *s, const char *suffix) {
    size_t ls = strlen(s), lf = strlen(suffix);
    if (lf > ls) return 0;
    return strcasecmp(s + ls - lf, suffix) == 0;
}
