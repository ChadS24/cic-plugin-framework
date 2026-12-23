#include "lmgr.h"
#include <string.h>

static int shared_earlier(const CfLmgr *l, int i);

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
    if (l->ops->push) return cf_lmgr_present_rect(l, p, (unsigned)l->width * 4u, 0, 0, l->width, l->height);
    for (pass = 0; pass <= CF_GFX_MAX_BUFFERS; ++pass) {
        before = l->count;
        for (i = 0; i < before; ++i)
            if (!shared_earlier(l, i) &&
                cf_gfx_blit(&l->surface[i], 0, 0, l->width, l->height, p, n) != 0) return -1;
        if (l->ops->update(l->user, CF_GFX_CID) != 0 || collect(l) != 0) return -1;
        if (before == l->count) {
            if (l->show_attempted) return 0;
            l->show_attempted = 1; /* A failed request may already have side effects. */
            return l->ops->show(l->user, CF_GFX_CID);
        }
    }
    return -1;
}
/* Surfaces may share pixel memory (QNX backend: one staging for all VFBs);
 * write each distinct memory once. */
static int shared_earlier(const CfLmgr *l, int i)
{
    int j;
    for (j = 0; j < i; ++j) if (l->surface[j].pixels == l->surface[i].pixels) return 1;
    return 0;
}
int cf_lmgr_present_rect(CfLmgr *l, const unsigned char *p, unsigned stride,
                         int x, int y, int w, int h)
{
    int pass, i, before;
    if (!l->registered || !p || x < 0 || y < 0 || w < 1 || h < 1 ||
        x >= l->width || y >= l->height || w > l->width - x || h > l->height - y ||
        stride < (unsigned)w * 4u) return -1;
    /* Before the first show the overlay has no content yet: callers send a full
     * frame first; a partial one would show stale memory around it. */
    if (!l->show_attempted && (x || y || w != l->width || h != l->height)) return -1;
    if (l->ops->push) {
        for (pass = 0; pass <= CF_GFX_MAX_BUFFERS; ++pass) {
            int sent = l->ops->push(l->user, p, stride, x, y, w, h);
            if (sent < 0) return -1;
            if (!sent && l->show_attempted) return 0; /* the screen already shows this */
            before = l->count;
            if (l->ops->update(l->user, CF_GFX_CID) != 0 || collect(l) != 0) return -1;
            if (before == l->count) {
                if (l->show_attempted) return 0;
                l->show_attempted = 1;
                return l->ops->show(l->user, CF_GFX_CID);
            }
        }
        return -1;
    }
    for (i = 0; i < l->count; ++i)
        if (!shared_earlier(l, i) && cf_gfx_blit_rect(&l->surface[i], x, y, w, h, p, stride) != 0)
            return -1;
    for (pass = 0; pass <= CF_GFX_MAX_BUFFERS; ++pass) {
        before = l->count;
        if (l->ops->update(l->user, CF_GFX_CID) != 0 || collect(l) != 0) return -1;
        if (before == l->count) {
            if (l->show_attempted) return 0;
            l->show_attempted = 1;
            return l->ops->show(l->user, CF_GFX_CID);
        }
        /* A newly discovered buffer has none of the earlier frames: give it the
         * whole image from the first buffer, then push everything once. */
        for (i = before; i < l->count; ++i) {
            if (shared_earlier(l, i)) continue;
            if (l->surface[i].capacity < l->surface[0].capacity ||
                l->surface[i].stride != l->surface[0].stride ||
                l->surface[i].format != l->surface[0].format) return -1;
            memcpy(l->surface[i].pixels, l->surface[0].pixels, l->surface[0].capacity);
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
