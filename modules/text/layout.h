#ifndef PORTABLE_LAYOUT_H
#define PORTABLE_LAYOUT_H
#include <stddef.h>
#include <stdint.h>
typedef enum { TL_LEFT, TL_CENTER, TL_RIGHT } tl_align;
typedef enum { TL_OK, TL_TRUNCATED, TL_INVALID, TL_NO_SPACE } tl_status;
typedef struct {
    int width, height, min_px, max_px, gap_px, max_lines;
    tl_align align;
} tl_box;
typedef struct {
    size_t begin, end;
    uint32_t color;
} tl_span;
typedef struct {
    int px, lines, width, height;
    size_t glyphs, consumed;
} tl_result;
/* Integer advance at nominal size 25. Negative means missing. */
typedef int (*tl_advance)(void *ctx, uint32_t cp);
typedef void (*tl_emit)(void *ctx, uint32_t cp, int x, int y, int px, uint32_t color);
tl_status tl_layout(const char *bytes, size_t len, const tl_box *box,
                    uint32_t base, const tl_span *spans, size_t count,
                    tl_advance advance, tl_emit emit, void *ctx, tl_result *out);
#endif
