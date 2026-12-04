/* Public C89 graphics provider. CFW owns GF/layermanager, callers own pixels.
 * Renderer processes only: never load this library in HmiMain.
 * All calls on one thread. No LVGL dependency and no BMW types in this ABI. */
#ifndef CICFW_GFX_H
#define CICFW_GFX_H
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
} CicFwGfxV1;
typedef const CicFwGfxV1 *(*CicFwGfxQueryFn)(void);
const CicFwGfxV1 *cicfw_gfx_query(void);
#ifdef __cplusplus
}
#endif
#endif
