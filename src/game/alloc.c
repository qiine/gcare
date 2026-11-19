/* Memory allocator wrappers.
 * FUN_005e89be = malloc with OOM callback (PTR_FUN_00687080), FUN_005e89e7 =
 * free via FUN_0053f750 (debug-tracked, falls back to HeapFree). Both are thin
 * wrappers over the CRT heap. */
#include <stdlib.h>
#include <stddef.h>

/* OOM handler hook (DAT_/PTR_FUN_00687080): called with the requested size,
 * return nonzero to retry the allocation. NULL = no handler. */
static int (*g_oom_handler)(size_t) = NULL;

void *FUN_005e89be(size_t size) {
    for (;;) {
        void *p = malloc(size);
        if (p) return p;
        if (!g_oom_handler) return NULL;
        if (!g_oom_handler(size)) return NULL;
    }
}

void FUN_005e89e7(void *ptr) {
    free(ptr);
}
