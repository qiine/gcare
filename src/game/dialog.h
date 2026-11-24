#ifndef GC_DIALOG_H
#define GC_DIALOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* UI dialog definition parser (DIALOGS .TXT files). One widget per line:
 *   <TYPE> [ID_xxx] <fields...>  (// comments, blank lines ignored)
 * Widget types seen in shipped data: PICTURE BUTTON TEXT DROPTARGET
 * SQUADBUTTON MOVIE SCROLLUP SCROLLDOWN SCROLLBAR MODEL BAR TEXTPRINTER
 * SOUND NEWSFLASH TIMER SQUADLIST WAMODEL BRIEFINGSCRIPT INPUT LIST ... */

#define GC_DIALOG_MAX_WIDGETS 4096
#define GC_DIALOG_MAX_FIELDS 32
#define GC_DIALOG_MAX_FIELD_LEN 128

typedef struct {
    char type[32];
    char fields[GC_DIALOG_MAX_FIELDS][GC_DIALOG_MAX_FIELD_LEN];
    int  field_count;
    int  line;
} gc_widget_t;

typedef struct {
    gc_widget_t widgets[GC_DIALOG_MAX_WIDGETS];
    int count;
} gc_dialog_t;

int dialog_parse(const char *data, size_t size, gc_dialog_t *out);

#ifdef __cplusplus
}
#endif

#endif
