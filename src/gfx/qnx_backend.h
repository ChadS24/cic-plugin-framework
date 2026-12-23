#ifndef CF_GFX_QNX_BACKEND_H
#define CF_GFX_QNX_BACKEND_H
#include "lmgr.h"
typedef struct {
    void *dev, *display;
    void *handles[CF_GFX_MAX_BUFFERS + 1];
    void *sources[CF_GFX_MAX_BUFFERS + 1];
    void *contexts[CF_GFX_MAX_BUFFERS + 1];
    unsigned char *pixels[CF_GFX_MAX_BUFFERS + 1];
    int widths[CF_GFX_MAX_BUFFERS + 1], heights[CF_GFX_MAX_BUFFERS + 1];
    int sid[CF_GFX_MAX_BUFFERS + 1];
    unsigned char *dvaddr[CF_GFX_MAX_BUFFERS + 1];
    unsigned dstride[CF_GFX_MAX_BUFFERS + 1], dformat[CF_GFX_MAX_BUFFERS + 1];
    unsigned char fresh[CF_GFX_MAX_BUFFERS + 1]; /* has none of the earlier frames */
    int direct;            /* 0 not measured, 1 CPU writes to the VFB, -1 GF blit from master */
    /* Byte k of a VFB pixel is byte order[k] of our BGRA pixel, or fixed[k] if order[k] is 4. */
    unsigned char order[4], fixed[4];
    unsigned char *shadow; /* cached copy of what every non-fresh VFB shows */
    /* One staging image shared by every VFB source, for the GF blit. */
    unsigned char *master;
    int master_w, master_h;
    const char *owner_path;
    int restore_failed;
} CfQnxGfx;
extern const CfLmgrOps cf_qnx_lmgr_ops;
int cf_qnx_gfx_init(CfQnxGfx *, int *, int *);
void cf_qnx_gfx_finish(CfQnxGfx *);
int cf_qnx_gfx_restore(const char *owner_path);
#endif
