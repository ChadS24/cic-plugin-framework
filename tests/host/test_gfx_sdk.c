/* Test the actual public facade; only platform calls are mocked. */
#define CF_GFX_LOCK "out/host/sdk.lock"
#define CF_GFX_OWNER "out/host/sdk.owner"
#define CF_GFX_RECOVERY_LOCK "out/host/sdk.recovery"
#include "gfx/sdk.c"
#include <assert.h>
#include <stdio.h>
static int inited, opened, presents, closed, fail_present, fail_close, rescues, rescue_result=-1;
int cf_qnx_gfx_init(CfQnxGfx *q, int *w, int *h)
{ memset(q,0,sizeof *q); *w=2; *h=2; ++inited; return 0; }
void cf_qnx_gfx_finish(CfQnxGfx *q) { (void)q; --inited; }
int cf_qnx_gfx_restore(const char *p) { (void)p; ++rescues; return rescue_result; }
const CfLmgrOps cf_qnx_lmgr_ops = {0};
int cf_lmgr_open(CfLmgr *l,const CfLmgrOps *o,void *q,int w,int h)
{ (void)l;(void)o;(void)q; assert(w==2&&h==2); ++opened; return 0; }
int cf_lmgr_present(CfLmgr *l,const unsigned char *p,size_t n)
{ (void)l; assert(n==16); assert(p[0]==1&&p[8]==2); ++presents; return fail_present?-1:0; }
static int rects;
int cf_lmgr_present_rect(CfLmgr *l,const unsigned char *p,unsigned stride,int x,int y,int w,int h)
{ (void)l; assert(p[0]==2 && stride==12 && x==0 && y==1 && w==1 && h==1); ++rects; return 0; }
int cf_lmgr_close(CfLmgr *l) { (void)l; ++closed; return fail_close?-1:0; }
int main(void)
{
    const CicFwGfxV1 *api=cicfw_gfx_query();
    unsigned char frame[24]={1,0,0,0,0,0,0,0,99,99,99,99,2};
    void *ctx=0,*other=0; int w,h;
    unlink(CF_GFX_LOCK); unlink(CF_GFX_OWNER);
    assert(api->abi_major==1 && api->struct_size==sizeof *api);
    assert(api->open(0,&w,&h)!=0);
    assert(api->open(&ctx,&w,&h)==0 && w==2 && h==2);
    assert(api->open(&other,&w,&h)!=0 && other==0);
    assert(api->present(ctx,frame,7)!=0);
    assert(api->present(ctx,frame,12)==0 && presents==1);
    assert(api->struct_size>=CICFW_GFX_RECT_SIZE && api->present_rect);
    assert(api->present_rect(0,frame+12,12,0,1,1,1)!=0 && rects==0);
    assert(api->present_rect(ctx,frame+12,12,0,1,1,1)==0 && rects==1);
    fail_present=1; assert(api->present(ctx,frame,12)!=0);
    assert(api->close(ctx)==0 && closed==1 && inited==0);
    assert(access(CF_GFX_LOCK,0)!=0);
    assert(api->close(ctx)!=0);
    assert(api->restore()!=0 && rescues==1); /* failed recovery never removes lock */
    { int fd=open(CF_GFX_RECOVERY_LOCK,O_WRONLY|O_CREAT|O_EXCL,0600); assert(fd>=0); close(fd); }
    assert(api->restore()!=0 && rescues==1); /* another rescuer owns recovery lock */
    assert(api->open(&other,&w,&h)!=0); unlink(CF_GFX_RECOVERY_LOCK);
    rescue_result=0; assert(api->restore()==0 && rescues==2);
    fail_present=0; assert(api->open(&ctx,&w,&h)==0);
    fail_close=1; assert(api->close(ctx)!=0);
    assert(access(CF_GFX_LOCK,0)==0); /* don't release failed recovery */
    unlink(CF_GFX_LOCK);
    puts("test_gfx_sdk OK");
    return 0;
}
