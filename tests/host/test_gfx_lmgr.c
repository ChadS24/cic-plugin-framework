#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "gfx/lmgr.h"
static unsigned char buffers[6][16];
static int fail_at, phase, maps, unmaps, updates, restores, disconnects, registrations;
static int connect_(void *u) { (void)u; return fail_at == 1 ? -1 : 0; }
static void disconnect_(void *u) { (void)u; ++disconnects; }
static int register_(void *u, int c, int w, int h)
{ (void)u; assert(c == 301 && w == 2 && h == 2); ++registrations; return fail_at == 2 ? -1 : 0; }
static void unregister_(void *u, int c) { (void)u; assert(c == 301); --registrations; }
static int get_(void *u, int c, int v[3])
{ (void)u; (void)c; v[0] = phase ? 2 : 1; v[1] = -1; v[2] = 5; return fail_at == 3 ? -1 : 0; }
static int map_(void *u, int id, CfGfxSurface *s)
{ (void)u; ++maps; if (fail_at == 8 && id == 2) return 1;
  s->pixels = buffers[id]; s->width = 2; s->height = 2;
  s->stride = 8; s->capacity = 16; s->format = CF_GFX_BGRA8888; return fail_at == 4 ? -1 : 0; }
static void unmap_(void *u, int id) { (void)u; (void)id; ++unmaps; }
static int update_(void *u, int c)
{ (void)u; (void)c; ++updates; phase = 1; return fail_at == 5 ? -1 : 0; }
static int show_(void *u, int c)
{ (void)u; if (c == 256) { ++restores; return fail_at == 7 ? -1 : 0; }
  assert(c == 301); return fail_at == 6 ? -1 : 0; }
static const CfLmgrOps ops = {connect_, disconnect_, register_, unregister_, get_, map_, unmap_, update_, show_, 0};
static void reset(int f)
{ fail_at = f; phase = maps = unmaps = updates = restores = disconnects = registrations = 0;
  memset(buffers, 0, sizeof buffers); }
int main(void)
{
    CfLmgr l;
    unsigned char frame[16];
    int f;
    memset(frame, 0xad, sizeof frame);
    reset(0);
    assert(cf_lmgr_open(&l, &ops, 0, 2, 2) == 0);
    assert(maps == 1);
    assert(cf_lmgr_present(&l, frame, sizeof frame) == 0);
    assert(maps == 2 && updates == 2);
    assert(memcmp(buffers[1], frame, 16) == 0 && memcmp(buffers[2], frame, 16) == 0);
    assert(buffers[4][0] == 0 && buffers[5][0] == 0); /* Metadata must not be used as a surface SID. */
    assert(cf_lmgr_present(&l, frame, 15) != 0);
    assert(cf_lmgr_close(&l) == 0);
    assert(unmaps == 2 && restores == 1 && disconnects == 1 && registrations == 0);
    assert(cf_lmgr_close(&l) == 0 && restores == 1);
    for (f = 1; f <= 4; ++f) {
        reset(f);
        assert(cf_lmgr_open(&l, &ops, 0, 2, 2) != 0);
        assert(registrations == (f == 2 ? 1 : 0));
        assert(disconnects == (f == 1 ? 0 : 1));
        assert(cf_lmgr_close(&l) == 0);
    }
    reset(8);
    assert(cf_lmgr_open(&l, &ops, 0, 2, 2) == 0);
    assert(cf_lmgr_present(&l, frame, 16) != 0); /* Missing current SID cannot use stale cached buffers. */
    assert(cf_lmgr_close(&l) == 0);
    for (f = 5; f <= 7; ++f) {
        reset(f);
        assert(cf_lmgr_open(&l, &ops, 0, 2, 2) == 0);
        if (f < 7) assert(cf_lmgr_present(&l, frame, 16) != 0);
        else assert(cf_lmgr_present(&l, frame, 16) == 0);
        if (f == 7) assert(cf_lmgr_close(&l) != 0);
        else assert(cf_lmgr_close(&l) == 0);
        assert(unmaps == maps && disconnects == 1);
        if (f >= 6) assert(restores == 1);
    }
    /* Rectangle updates: full frame first, then only the rectangle changes. */
    reset(0);
    assert(cf_lmgr_open(&l, &ops, 0, 2, 2) == 0);
    {
        unsigned char px[4] = {7, 7, 7, 7};
        assert(cf_lmgr_present_rect(&l, px, 4, 1, 1, 1, 1) != 0); /* not before a full frame */
        assert(cf_lmgr_present_rect(&l, frame, 8, 0, 0, 2, 2) == 0);
        assert(maps == 2 && memcmp(buffers[2], frame, 16) == 0); /* new buffer got the full image */
        assert(cf_lmgr_present_rect(&l, px, 4, 1, 1, 1, 1) == 0);
        assert(memcmp(buffers[1] + 12, px, 4) == 0 && memcmp(buffers[2] + 12, px, 4) == 0);
        assert(memcmp(buffers[1], frame, 12) == 0 && memcmp(buffers[2], frame, 12) == 0);
        assert(cf_lmgr_present_rect(&l, px, 4, 1, 1, 2, 1) != 0); /* outside overlay */
        assert(cf_lmgr_present_rect(&l, px, 3, 1, 1, 1, 1) != 0); /* stride too small */
    }
    assert(cf_lmgr_close(&l) == 0);
    puts("gfx VFB discovery/failure/restore lifecycle passed");
    return 0;
}
