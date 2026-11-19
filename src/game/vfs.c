/* Virtual file system: real files + mounted SDF archives.
 * Cleaned from the FUN_00410xxx / FUN_00411xxx / FUN_00412xxx cluster in gc.c.
 *
 * The game keeps a linked list of mounted archives (g_archive_list,
 * DAT_0069b688). File lookups first try the real FS (CreateFileA), then
 * search each mounted archive. This is the layer every other system uses.
 */
#include "gc.h"
#include "sdf.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#ifndef _WIN32
#define strdup(s) gc_strdup(s)
static char *gc_strdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}
#endif

#ifdef _WIN32
#include <windows.h>
#define GC_OPEN(path) CreateFileA((path), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL)
#define GC_CLOSE(h) CloseHandle(h)
#define GC_VALID(h) ((h) != INVALID_HANDLE_VALUE)
#else
/* Headless: plain fopen */
#include <stdio.h>
#define GC_OPEN(path) ((void *)fopen((path), "rb"))
#define GC_CLOSE(h) fclose((FILE *)h)
#define GC_VALID(h) ((h) != NULL)
#endif

/* Archive mount node (was the 0x1c-byte struct allocated in FUN_00412870).
 * Layout from FUN_00410c10/FUN_00410dc0:
 *   +0x00  handle wrap ptr  (file HANDLE)
 *   +0x04  mapping wrap ptr (HANDLE)
 *   +0x08  mapped view ptr  (or NULL)
 *   +0x0c  archive path     (char*)
 *   +0x10  header size      (0x40/0x80/0x88/0x8)
 *   +0x14  ?                  (0)
 *   +0x18  version            (magic>>24 & 0x3f)
 *   +0x1c  node link (next)
 *   +0x15  mapped flag (byte)
 */
typedef struct gc_archive {
    void  *file_handle;
    void  *mapping_handle;
    void  *mapped_view;
    char  *path;
    uint32_t header_size;
    uint32_t field_14;
    uint32_t version;
    uint8_t  mapped;
    struct gc_archive *next;
} gc_archive_t;

static gc_archive_t *g_archive_list = NULL;   /* DAT_0069b688 */
int g_vfs_error = 0;                          /* DAT_0069b68c */
static char g_vfs_root[512] = "";             /* headless: prefix for real-FS lookups */

extern void *FUN_005e89be(int size);          /* malloc */
extern void  FUN_005e89e7(void *ptr);         /* free */

/* Mount an SDF archive: open file, validate magic/version/size.
 * Returns 1 on success (archive added to list), 0 on failure.
 * Cleaned from FUN_00412870 + FUN_00410dc0. */
int gc_vfs_mount(const char *path, int streaming) {
    (void)streaming;  /* streaming archives (v7 header 0x40) handled by version check */
    void *h = GC_OPEN(path);
    if (!GC_VALID(h)) {
        g_vfs_error = 0;
        return 0;
    }

    uint32_t magic = 0;
#ifdef _WIN32
    DWORD got = 0;
    if (!ReadFile(h, &magic, 4, &got, NULL) || got != 4) {
        GC_CLOSE(h);
        g_vfs_error = 1;
        return 0;
    }
#else
    if (fread(&magic, 4, 1, (FILE *)h) != 1) {
        GC_CLOSE(h);
        g_vfs_error = 1;
        return 0;
    }
#endif

    uint32_t version = (magic >> 24) & 0x3f;
    uint32_t header_size;
    if (magic == 0x07535952)      header_size = 0x40;   /* streaming v7 */
    else if (magic == 0x87535952) header_size = 0x80;   /* v7 */
    else if (magic == 0xc7535952) header_size = 0x88;
    else if (magic == 0x47535952) header_size = 0x08;
    else {
        GC_CLOSE(h);
        g_vfs_error = 2;
        return 0;
    }

    /* For version > 5, read and validate the file size field */
    if (version > 5) {
        uint32_t size_field = 0;
#ifdef _WIN32
        DWORD got = 0;
        if (!ReadFile(h, &size_field, 4, &got, NULL) || got != 4) {
            GC_CLOSE(h);
            g_vfs_error = 1;
            return 0;
        }
        DWORD real_size = GetFileSize(h, NULL);
        if (size_field != real_size) {
            GC_CLOSE(h);
            g_vfs_error = 3;
            return 0;
        }
#else
        if (fread(&size_field, 4, 1, (FILE *)h) != 1) {
            GC_CLOSE(h);
            g_vfs_error = 1;
            return 0;
        }
        fseek((FILE *)h, 0, SEEK_END);
        long real_size = ftell((FILE *)h);
        fseek((FILE *)h, 8, SEEK_SET);
        if (size_field != (uint32_t)real_size) {
            GC_CLOSE(h);
            g_vfs_error = 3;
            return 0;
        }
#endif
    }

    /* Allocate mount node and prepend to list */
    gc_archive_t *node = (gc_archive_t *)FUN_005e89be(sizeof(gc_archive_t));
    if (!node) {
        GC_CLOSE(h);
        return 0;
    }
    memset(node, 0, sizeof(*node));
    node->file_handle = h;
    node->path = strdup(path);
    node->header_size = header_size;
    node->version = version;
    node->mapped = 0;
    node->next = g_archive_list;
    g_archive_list = node;
    return 1;
}

/* Unmount all archives. Cleaned from FUN_004128e0. */
void gc_vfs_unmount_all(void) {
    while (g_archive_list) {
        gc_archive_t *node = g_archive_list;
        g_archive_list = node->next;
        if (node->mapped_view) {
#ifdef _WIN32
            UnmapViewOfFile(node->mapped_view);
#endif
        }
        if (node->mapping_handle) GC_CLOSE(node->mapping_handle);
        if (node->file_handle) GC_CLOSE(node->file_handle);
        free(node->path);
        FUN_005e89e7(node);
    }
}

/* Check if a file exists on the real FS (with g_vfs_root prefix) or in any
 * mounted archive. Cleaned from FUN_00412460. */
int gc_vfs_exists(const char *path) {
    char full[1024];
    if (g_vfs_root[0]) snprintf(full, sizeof full, "%s/%s", g_vfs_root, path);
    else snprintf(full, sizeof full, "%s", path);
    void *h = GC_OPEN(full);
    if (GC_VALID(h)) {
        GC_CLOSE(h);
        return 1;
    }
    /* TODO: search mounted archives via sdf_dir lookup */
    g_vfs_error = 0;
    return 0;
}

/* ---- In-memory file object (the original "current file" struct) ----
 * Layout from FUN_00412050/FUN_004120a0: +0x08 data, +0x0c size, +0x10 pos. */
typedef struct {
    uint8_t *data;   /* +0x08 */
    uint32_t size;   /* +0x0c */
    uint32_t pos;    /* +0x10 */
} vfs_file_t;

static vfs_file_t *g_cur_file = NULL;   /* the one open file (original model) */

/* Set the VFS root dir (headless/testing): VFS paths resolve as root/path. */
void gc_vfs_set_root(const char *root) {
    strncpy(g_vfs_root, root ? root : "", sizeof(g_vfs_root) - 1);
    g_vfs_root[sizeof(g_vfs_root) - 1] = 0;
}

/* FUN_00411830(path, flags): open a file into memory. Returns 1 on success.
 * Headless: read whole file from real FS (with g_vfs_root prefix). */
int FUN_00411830(const char *path, unsigned int flags) {
    (void)flags;
    if (g_cur_file) { free(g_cur_file->data); free(g_cur_file); g_cur_file = NULL; }
    char full[1024];
    if (g_vfs_root[0])
        snprintf(full, sizeof full, "%s/%s", g_vfs_root, path);
    else
        snprintf(full, sizeof full, "%s", path);
    path = full;
#ifdef _WIN32
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD sz = GetFileSize(h, NULL);
    vfs_file_t *f = (vfs_file_t *)calloc(1, sizeof(vfs_file_t));
    f->data = (uint8_t *)malloc(sz);
    DWORD got = 0;
    ReadFile(h, f->data, sz, &got, NULL);
    CloseHandle(h);
    f->size = sz; f->pos = 0;
#else
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    vfs_file_t *f = (vfs_file_t *)calloc(1, sizeof(vfs_file_t));
    f->data = (uint8_t *)malloc(sz ? sz : 1);
    if (fread(f->data, 1, sz, fp) != (size_t)sz) { fclose(fp); free(f->data); free(f); return 0; }
    fclose(fp);
    f->size = (uint32_t)sz; f->pos = 0;
#endif
    g_cur_file = f;
    return 1;
}

/* FUN_00411e20: close current file */
void FUN_00411e20(void) {
    if (g_cur_file) { free(g_cur_file->data); free(g_cur_file); g_cur_file = NULL; }
}

/* Access the whole current file buffer (headless convenience). */
const uint8_t *gc_vfs_current(const uint32_t **size_out) {
    if (!g_cur_file) { if (size_out) *size_out = NULL; return NULL; }
    if (size_out) *size_out = &g_cur_file->size;
    return g_cur_file->data;
}

/* FUN_00412050(obj, dst, n): read n bytes at pos. */
void FUN_00412050(vfs_file_t *f, void *dst, unsigned int n) {
    if (!f || n == 0) return;
    if (f->pos + n > f->size) n = f->size - f->pos;
    if (n == 0) return;
    memcpy(dst, f->data + f->pos, n);
    f->pos += n;
}

/* FUN_004121e0(obj, dst, max): read a line (up to \n), NUL-terminate. */
void FUN_004121e0(vfs_file_t *f, char *dst, int max) {
    if (!f || max < 1) { if (dst) dst[0] = 0; return; }
    int i = 0;
    while (f->pos < f->size && i < max - 1) {
        char c = (char)f->data[f->pos++];
        if (c == '\n') break;
        if (c == '\r') continue;
        dst[i++] = c;
    }
    dst[i] = 0;
}

/* FUN_004120a0(obj, dst, max): read a whitespace-delimited token. */
void FUN_004120a0(vfs_file_t *f, char *dst, int max) {
    if (!f || max < 1) { if (dst) dst[0] = 0; return; }
    /* skip leading whitespace */
    while (f->pos < f->size && isspace(f->data[f->pos])) f->pos++;
    int i = 0;
    while (f->pos < f->size && i < max - 1) {
        char c = (char)f->data[f->pos];
        if (isspace((unsigned char)c)) break;
        dst[i++] = f->data[f->pos++];
    }
    dst[i] = 0;
};
