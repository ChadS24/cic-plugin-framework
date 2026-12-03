#include "lmgr.h"
#include <string.h>

static int collect(CfLmgr *l)
{
    int v[3], i, rc;
    CfGfxSurface s;
    if (l->ops->get_vfb(l->user, CF_GFX_CID, v) != 0) return -1;
    /* CIC lmgrGetVfb @0x1f2c validates word 0 as the primary surface SID.
     * The remaining words are not additional color buffers. Discover flips by
     * querying again after UpdateVfb; never interpret metadata as a surface. */
    if (v[0] < 0) return -1;
    for (i = 0; i < l->count; ++i) if (l->sid[i] == v[0]) return 0;
    memset(&s, 0, sizeof s);
    rc = l->ops->map(l->user, v[0], &s);
    if (rc != 0) return -1; /* A cached old SID cannot substitute for the current one. */
    if (!cf_gfx_surface_valid(&s) || s.width != l->width || s.height != l->height ||
        l->count == CF_GFX_MAX_BUFFERS) {
        l->ops->unmap(l->user, v[0]);
        return -1;
    }
    l->sid[l->count] = v[0];
    l->surface[l->count++] = s;
    return 0;
}

int cf_lmgr_open(CfLmgr *l, const CfLmgrOps *o, void *u, int w, int h)
{
    memset(l, 0, sizeof *l);
    if (!o || !o->connect || !o->disconnect || !o->register_view ||
        !o->unregister_view || !o->get_vfb || !o->map || !o->unmap ||
        !o->update || !o->show || w < 1 || h < 1 ||
        w > CF_GFX_MAX_WIDTH || h > CF_GFX_MAX_HEIGHT) return -1;
    l->ops = o; l->user = u; l->width = w; l->height = h;
    if (o->connect(u) != 0) return -1;
    l->connected = 1;
    if (o->register_view(u, CF_GFX_CID, w, h) != 0) goto fail;
    l->registered = 1;
    if (collect(l) != 0) goto fail;
    return 0;
fail:
    cf_lmgr_close(l);
    return -1;
}
int cf_lmgr_present(CfLmgr *l, const unsigned char *p, size_t n)
{
    int pass, i, before;
    if (!l->registered || !p || n != (size_t)l->width * (unsigned)l->height * 4u) return -1;
    for (pass = 0; pass <= CF_GFX_MAX_BUFFERS; ++pass) {
        before = l->count;
        for (i = 0; i < before; ++i)
            if (cf_gfx_blit(&l->surface[i], 0, 0, l->width, l->height, p, n) != 0) return -1;
        if (l->ops->update(l->user, CF_GFX_CID) != 0 || collect(l) != 0) return -1;
        if (before == l->count) {
            if (l->show_attempted) return 0;
            l->show_attempted = 1; /* A failed request may already have side effects. */
            return l->ops->show(l->user, CF_GFX_CID);
        }
    }
    return -1;
}
int cf_lmgr_close(CfLmgr *l)
{
    int rc = 0;
    if (l->show_attempted) {
        rc = l->ops->show(l->user, 256);
        l->show_attempted = 0;
    }
    while (l->count) {
        --l->count;
        l->ops->unmap(l->user, l->sid[l->count]);
    }
    if (l->registered) {
        l->ops->unregister_view(l->user, CF_GFX_CID);
        l->registered = 0;
    }
    if (l->connected) {
        l->ops->disconnect(l->user);
        l->connected = 0;
    }
    return rc;
}
