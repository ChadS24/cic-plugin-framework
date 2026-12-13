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
    unsigned dstride[CF_GFX_MAX_BUFFERS + 1];
    /* One staging image shared by every VFB source: written once per change. */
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
