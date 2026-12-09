/* Exercise the real private backend with native GF calls replaced at its boundary. */
#define CICFW_GFX_HOST_TEST
#include <sys/types.h>
#include <errno.h>
int kill(pid_t p, int signal) { (void)p; (void)signal; errno=ESRCH; return -1; }
#include "gfx/qnx_backend.c"
#include <assert.h>
#include <stdlib.h>
static unsigned char target[16];
static void *source_pixels;
static int target_handle, source_handle, context_handle;
static int source_frees, target_frees, context_frees, blits, begins, ends, updates;
static int fail_blit;
int gf_dev_attach(void **p, const char *n, CfGfDeviceInfo *i)
{ (void)n; (void)i; *p=&target_handle; return 0; }
void gf_dev_detach(void *p) { (void)p; }
int gf_display_attach(void **p, void *d, unsigned n, CfGfDisplayInfo *i)
{ (void)d; (void)n; *p=&target_handle; i->width=2; i->height=2; return 0; }
void gf_display_detach(void *p) { (void)p; }
int gf_surface_attach_by_sid(void **p, void *d, unsigned sid)
{ (void)d; assert(sid==66); *p=&target_handle; return 0; }
CfGfSurfaceInfo *gf_surface_get_info(void *p, CfGfSurfaceInfo *i)
{ assert(p==&target_handle); i->sid=66; i->width=2; i->height=2;
  i->stride=8; i->format=0x1420; i->flags=0x1028079;
  i->vaddr=target; return i; }
void gf_surface_free(void *p)
{ if(p==&target_handle) ++target_frees; else { assert(p==&source_handle); ++source_frees; } }
int gf_surface_attach(void **p, void *d, int w, int h, int stride, unsigned fmt,
                      const void *palette, unsigned char *pixels, unsigned flags)
{ (void)d; assert(w==2 && h==2 && stride==8 && fmt==0x1420 && !palette && !flags);
  source_pixels=pixels; *p=&source_handle; return 0; }
int gf_context_create(void **p) { *p=&context_handle; return 0; }
void gf_context_free(void *p) { assert(p==&context_handle); ++context_frees; }
int gf_context_set_surface(void *p, void *s)
{ assert(p==&context_handle && s==&target_handle); return 0; }
int gf_draw_begin(void *p) { assert(p==&context_handle); ++begins; return 0; }
void gf_draw_end(void *p) { assert(p==&context_handle); ++ends; }
int gf_draw_flush(void *p) { assert(p==&context_handle); return 0; }
int gf_draw_blit2(void *p, void *src, void *dst, int x1, int y1, int x2, int y2, int dx, int dy)
{ assert(p==&context_handle && src==&source_handle && !dst);
  { int x,y; assert(x1>=0 && y1>=0 && x2<=1 && y2<=1 && dx==x1 && dy==y1); ++blits;
  if(fail_blit) return 7;
  for(y=y1;y<=y2;++y) for(x=x1;x<=x2;++x) memcpy(target+(y*2+x)*4,(unsigned char *)source_pixels+(y*2+x)*4,4); }
  return 0; }
int lmgrComponentConnect(void) { return 0; }
int lmgrComponentDisconnect(void) { return 0; }
int lmgrRegisterDisplayable(int c,int w,int h,int f) { (void)c;(void)w;(void)h;(void)f;return 0; }
int lmgrUnregisterDisplayable(int c) { (void)c;return 0; }
int lmgrGetVfb(int c,int v[3]) { (void)c;v[0]=66;v[1]=-1;v[2]=10;return 0; }
int lmgrUpdateVfb(int c) { (void)c;++updates;return 0; }
int lmgrShowDisplayables(int *c,int n,int d) { (void)c;(void)n;(void)d;return 0; }
int main(void)
{
    CfQnxGfx q;
    CfGfxSurface s;
    int w,h;
    memset(target,0x55,sizeof target);
    assert(cf_qnx_gfx_init(&q,&w,&h)==0);
    assert(cf_qnx_lmgr_ops.map(&q,66,&s)==0);
    assert(s.pixels!=target); /* Never expose the target's vaddr as writable CPU memory. */
    memset(s.pixels,0xab,16);
    assert(target[0]==0x55);
    assert(cf_qnx_lmgr_ops.update(&q,301)==0);
    assert(target[0]==0xab && blits==1 && updates==1 && begins==1 && ends==1);
    fail_blit=1;
    assert(cf_qnx_lmgr_ops.update(&q,301)!=0);
    assert(updates==1 && begins==2 && ends==2);
    fail_blit=0;
    /* Rectangle: only pixel (1,1) reaches the target. */
    memset(target,0x55,sizeof target); memset(s.pixels,0xcd,16);
    assert(cf_qnx_lmgr_ops.update_rect(&q,301,1,1,1,1)==0);
    assert(target[12]==0xcd && target[0]==0x55 && target[8]==0x55 && updates==2);
    assert(cf_qnx_lmgr_ops.update_rect(&q,301,1,1,2,1)!=0); /* outside surface */
    cf_qnx_lmgr_ops.unmap(&q,66);
    assert(q.master==0); /* last buffer gone: shared staging freed */
    cf_qnx_gfx_finish(&q);
    assert(source_frees==1 && target_frees==1 && context_frees==1);
    puts("GF-owned targets, staging blit and cleanup passed");
    return 0;
}
