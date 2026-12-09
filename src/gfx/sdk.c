#include "cicfw/gfx.h"
#include "qnx_backend.h"
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#ifndef CF_GFX_LOCK
#define CF_GFX_LOCK "/tmp/cicfw-gfx.lock"
#endif
#ifndef CF_GFX_OWNER
#define CF_GFX_OWNER "/tmp/cicfw-gfx.owner"
#endif
#ifndef CF_GFX_RECOVERY_LOCK
#define CF_GFX_RECOVERY_LOCK "/tmp/cicfw-gfx.recovery"
#endif
static struct {
    CfQnxGfx q;
    CfLmgr layer;
    unsigned char *packed;
    int width, height, live;
} S;

static int sdk_open(void **ctx, int *w, int *h)
{
    int fd, init=0;
    if (!ctx || !w || !h) return -1;
    *ctx=0;
    if (S.live || access(CF_GFX_RECOVERY_LOCK,F_OK)==0) return -1;
    fd=open(CF_GFX_LOCK,O_WRONLY|O_CREAT|O_EXCL,0600);
    if (fd<0) return -1;
    close(fd);
    memset(&S,0,sizeof S);
    if (cf_qnx_gfx_init(&S.q,&S.width,&S.height)!=0) goto fail;
    init=1;
    S.q.owner_path=CF_GFX_OWNER;
    if (cf_lmgr_open(&S.layer,&cf_qnx_lmgr_ops,&S.q,S.width,S.height)!=0) goto fail;
    S.packed=malloc((size_t)S.width*(unsigned)S.height*4u);
    if (!S.packed) { cf_lmgr_close(&S.layer); goto fail; }
    S.live=1; *ctx=&S; *w=S.width; *h=S.height;
    return 0;
fail:
    if (init) cf_qnx_gfx_finish(&S.q);
    if (access(CF_GFX_OWNER,F_OK)!=0) unlink(CF_GFX_LOCK);
    return -1;
}
static int sdk_present(void *ctx,const unsigned char *p,unsigned stride)
{
    unsigned row, bytes;
    if (ctx!=&S || !S.live || !p) return -1;
    bytes=(unsigned)S.width*4u;
    if (stride<bytes || stride>1048576u) return -1;
    if (stride==bytes) /* already packed: no intermediate copy */
        return cf_lmgr_present(&S.layer,p,(size_t)bytes*(unsigned)S.height);
    for (row=0; row<(unsigned)S.height; ++row)
        memcpy(S.packed+(size_t)row*bytes,p+(size_t)row*stride,bytes);
    return cf_lmgr_present(&S.layer,S.packed,(size_t)bytes*(unsigned)S.height);
}
static int sdk_present_rect(void *ctx,const unsigned char *p,unsigned stride,
                            int x,int y,int w,int h)
{
    if (ctx!=&S || !S.live || !p || stride>1048576u) return -1;
    return cf_lmgr_present_rect(&S.layer,p,stride,x,y,w,h);
}
static int sdk_close(void *ctx)
{
    int rc;
    if (ctx!=&S || !S.live) return -1;
    S.live=0;
    rc=cf_lmgr_close(&S.layer);
    cf_qnx_gfx_finish(&S.q);
    free(S.packed); S.packed=0;
    if (access(CF_GFX_OWNER,F_OK)==0) rc=-1;
    if (rc==0) unlink(CF_GFX_LOCK);
    return rc;
}
static int sdk_restore(void)
{
    int fd,rc;
    if (S.live) return -1;
    /* Serialize rescuers so two stale PID checks cannot revoke a replacement
     * renderer after the first rescue has released the main lock. */
    fd=open(CF_GFX_RECOVERY_LOCK,O_WRONLY|O_CREAT|O_EXCL,0600);
    if (fd<0) return -1;
    close(fd);
    rc=cf_qnx_gfx_restore(CF_GFX_OWNER);
    if (rc==0 && unlink(CF_GFX_LOCK)!=0 && access(CF_GFX_LOCK,F_OK)==0) rc=-1;
    unlink(CF_GFX_RECOVERY_LOCK);
    return rc;
}
static const CicFwGfxV1 api={CICFW_GFX_ABI_MAJOR,sizeof(CicFwGfxV1),
    sdk_open,sdk_present,sdk_close,sdk_restore,sdk_present_rect};
const CicFwGfxV1 *cicfw_gfx_query(void) { return &api; }
