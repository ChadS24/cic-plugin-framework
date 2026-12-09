/* Public C89 graphics provider. CFW owns GF/layermanager, callers own pixels.
 * Renderer processes only: never load this library in HmiMain.
 * All calls on one thread. No LVGL dependency and no BMW types in this ABI. */
#ifndef CICFW_GFX_H
#define CICFW_GFX_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define CICFW_GFX_ABI_MAJOR 1u
#define CICFW_GFX_QUERY_SYMBOL "cicfw_gfx_query"
#define CICFW_GFX_LIBRARY "/mnt/hbdebug/cicfw/libcicfw-gfx.so"
typedef struct CicFwGfxV1 {
    uint32_t abi_major;
    uint32_t struct_size;
    /* Returns 0 and an opaque process-local handle, or -1. Exclusive overlay. */
    int (*open)(void **ctx, int *width, int *height);
    /* Full BGRA8888 frame; stride >= width*4. Pixels borrowed during call only. */
    int (*present)(void *ctx, const unsigned char *bgra, unsigned stride);
    /* Always invalidates ctx, including on failure; failed recovery keeps lock. */
    int (*close)(void *ctx);
    /* Restore only with valid ownership receipt and dead owning PID. */
    int (*restore)(void);
    /* Additive (CFW 0.8.3): check struct_size >= CICFW_GFX_RECT_SIZE first.
     * Updates only rectangle x,y,w,h of the overlay. bgra points at the
     * rectangle's top-left pixel; rows are stride bytes apart (>= w*4).
     * The first presentation after open must cover the whole overlay. */
    int (*present_rect)(void *ctx, const unsigned char *bgra, unsigned stride,
                        int x, int y, int w, int h);
} CicFwGfxV1;
/* Size of the original V1 table: what CFW 0.8.0-0.8.2 report. Validate
 * against this, not sizeof(CicFwGfxV1), to keep running on older CFW. */
#define CICFW_GFX_BASE_SIZE offsetof(CicFwGfxV1, present_rect)
#define CICFW_GFX_RECT_SIZE sizeof(CicFwGfxV1)
typedef const CicFwGfxV1 *(*CicFwGfxQueryFn)(void);
const CicFwGfxV1 *cicfw_gfx_query(void);
#ifdef __cplusplus
}
#endif
#endif
