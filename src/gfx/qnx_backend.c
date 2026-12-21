/* Private CIC SH4 declarations, not the later QNX/ARM surface layout.
 * Offsets verified in local libgf.so.1 gf_surface_get_info @0x12d40.
 * Source hash/provenance and unverified assumptions: docs/develop/lvgl-standalone.md. */
#include "qnx_backend.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#ifndef CICFW_GFX_HOST_TEST
#include <sys/mman.h>
#endif

/* The staging image is read by GF's blitter, not by the CPU: SH4 data cache is
 * write-back, so cached CPU writes may never reach RAM before the blit (car
 * 0.8.3: white overlay with faint text; the emulator has no cache). Use
 * physically contiguous, uncached memory, as QNX does for DMA buffers. */
static unsigned char *staging_alloc(size_t bytes)
{
#if defined(PROT_NOCACHE) && defined(MAP_PHYS)
    void *p = mmap(0, bytes, PROT_READ | PROT_WRITE | PROT_NOCACHE,
                   MAP_PHYS | MAP_ANON, NOFD, 0);
    if (p == MAP_FAILED) { fprintf(stderr, "staging mmap nocache failed: %d\n", errno); return 0; }
    memset(p, 0, bytes);
    fprintf(stderr, "staging %lu B uncached contiguous\n", (unsigned long)bytes);
    return p;
#else
    return calloc(1, bytes);
#endif
}
static void staging_free(unsigned char *p, int w, int h)
{
    if (!p) return;
#if defined(PROT_NOCACHE) && defined(MAP_PHYS)
    munmap(p, (size_t)w * (unsigned)h * 4u);
#else
    (void)w; (void)h; free(p);
#endif
}

#pragma pack(1)
typedef struct {
    unsigned ndisplays, flags;
    const char *description;
    unsigned vendor, device;
    int index;
    long reserved[3];
} CfGfDeviceInfo;
typedef struct {
    unsigned nlayers, main_layer;
    unsigned short width, height;
    unsigned format;
    int refresh;
    long reserved[6];
} CfGfDisplayInfo;
typedef struct {
    unsigned sid;
    int width, height;
    unsigned format, stride;
    unsigned char *vaddr;
    unsigned long long paddr;
    int ncolors;
    void *colors;
    unsigned flags;
    long reserved[6];
} CfGfSurfaceInfo;
#pragma pack()
#ifndef CICFW_GFX_HOST_TEST
typedef char cf_gf_sh4_pointer[(sizeof(void *) == 4) ? 1 : -1];
typedef char cf_gf_vaddr_offset[(offsetof(CfGfSurfaceInfo, vaddr) == 20) ? 1 : -1];
typedef char cf_gf_flags_offset[(offsetof(CfGfSurfaceInfo, flags) == 40) ? 1 : -1];
#endif

extern int gf_dev_attach(void **, const char *, CfGfDeviceInfo *);
extern void gf_dev_detach(void *);
extern int gf_display_attach(void **, void *, unsigned, CfGfDisplayInfo *);
extern void gf_display_detach(void *);
extern int gf_surface_attach_by_sid(void **, void *, unsigned);
extern CfGfSurfaceInfo *gf_surface_get_info(void *, CfGfSurfaceInfo *);
extern void gf_surface_free(void *);
extern int gf_surface_attach(void **, void *, int, int, int, unsigned,
                             const void *, unsigned char *, unsigned);
extern int gf_context_create(void **);
extern void gf_context_free(void *);
extern int gf_context_set_surface(void *, void *);
extern int gf_draw_begin(void *);
extern void gf_draw_end(void *);
extern int gf_draw_flush(void *);
extern int gf_draw_blit2(void *, void *, void *, int, int, int, int, int, int);
extern void gf_context_set_fgcolor(void *, unsigned);
extern void gf_draw_rect(void *, int, int, int, int);
#include <time.h>
extern int lmgrComponentConnect(void);
extern int lmgrComponentDisconnect(void);
extern int lmgrRegisterDisplayable(int, int, int, int);
extern int lmgrUnregisterDisplayable(int);
extern int lmgrGetVfb(int, int[3]);
extern int lmgrUpdateVfb(int);
extern int lmgrShowDisplayables(int *, int, int);

static int connect_(void *u) { (void)u; return lmgrComponentConnect(); }
static void disconnect_(void *u) { (void)u; lmgrComponentDisconnect(); }
static int owner_write(CfQnxGfx *q, int registered, int create)
{
    FILE *f;
    int fd, rc;
    if (!q->owner_path) return 0;
    fd = open(q->owner_path, O_WRONLY | (create ? O_CREAT | O_EXCL : O_TRUNC), 0600);
    if (fd < 0) return -1;
    f = fdopen(fd, "w");
    if (!f) { close(fd); return -1; }
    rc = fprintf(f, "CFW_GFX_OWNER_V1 %ld %d\n", (long)getpid(), registered) < 0 ? -1 : 0;
    if (fclose(f) != 0) rc = -1;
    return rc;
}
static int register_(void *u, int c, int w, int h)
{
    CfQnxGfx *q = u;
    int rc = lmgrRegisterDisplayable(c, w, h, 0);
    if (rc != 0) return rc;
    if (owner_write(q, 1, 1) != 0) {
        lmgrUnregisterDisplayable(c);
        fprintf(stderr, "could not record displayable ownership\n");
        return -1;
    }
    return 0;
}
static void unregister_(void *u, int c)
{
    CfQnxGfx *q = u;
    int rc = lmgrUnregisterDisplayable(c);
    if (rc != 0) fprintf(stderr, "unregister %d failed: %d; ownership retained for rescue\n", c, rc);
    else if (q->owner_path) {
        if (q->restore_failed) owner_write(q, 0, 0);
        else unlink(q->owner_path);
    }
}
/* Diagnostic: log every distinct GetVfb answer and describe words 1/2 (the AA
 * splash calls word 2 "alpha sid"). Read-only: attach, get_info, free. */
static void vfb_describe(CfQnxGfx *q, int k, int sid)
{
    void *h = 0;
    CfGfSurfaceInfo info;
    int rc;
    if (sid < 0) return;
    rc = gf_surface_attach_by_sid(&h, q->dev, (unsigned)sid);
    if (rc != 0) { fprintf(stderr, "VFBDIAG word%d sid=%d attach rc=%d\n", k, sid, rc); return; }
    memset(&info, 0, sizeof info);
    if (gf_surface_get_info(h, &info))
        fprintf(stderr, "VFBDIAG word%d sid=%d %dx%d format=%x stride=%u flags=%x\n",
                k, sid, info.width, info.height, info.format, info.stride, info.flags);
    else fprintf(stderr, "VFBDIAG word%d sid=%d get_info failed\n", k, sid);
    gf_surface_free(h);
}
static int get_(void *u, int c, int v[3])
{
    static int last[3] = {-2, -2, -2};
    CfQnxGfx *q = u;
    int rc = lmgrGetVfb(c, v);
    if (rc == 0 && (v[0] != last[0] || v[1] != last[1] || v[2] != last[2])) {
        int k;
        fprintf(stderr, "VFBDIAG cid=%d words={%d,%d,%d}\n", c, v[0], v[1], v[2]);
        for (k = 1; k < 3; ++k) if (v[k] != last[k]) vfb_describe(q, k, v[k]);
        last[0] = v[0]; last[1] = v[1]; last[2] = v[2];
    } else if (rc != 0) fprintf(stderr, "VFBDIAG cid=%d GetVfb rc=%d\n", c, rc);
    return rc;
}

#ifdef CF_GFXDIAG
/* GFXDIAG (temporary, car white-background hunt). Only in libcicfw-gfx.so builds
 * with -DCF_GFXDIAG; never in the installer splash. Timed phases from the first
 * present, one per 10 s, logged to stderr:
 *  1 HWFILL : gf_draw_rect green on the VFB, no blit   -> tests GF hw draw path
 *  2 BLITBARS: staging = vertical bars R,G,B,W,K, blit2 -> tests attach+blit2
 *  3 CPUBARS: CPU writes horizontal bars R,G,B to VFB vaddr -> tests direct path
 *  4 normal (staging restored after phase 2). */
#define GFXDIAG_PHASE_S 10
static int diag_phase(void)
{
    static time_t t0;
    static int last = -1;
    int ph;
    if (!t0) t0 = time(0);
    ph = (int)((time(0) - t0) / GFXDIAG_PHASE_S) + 1;
    if (ph > 4) ph = 4;
    if (ph != last) { fprintf(stderr, "GFXDIAG phase %d\n", ph); last = ph; }
    return ph;
}
static void bars_v(unsigned char *p, int w, int h, unsigned stride)
{
    static const unsigned c[5] = {0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu, 0xFFFFFFFFu, 0xFF000000u};
    int x, y;
    for (y = 0; y < h; ++y) {
        unsigned *row = (unsigned *)(p + (size_t)y * stride);
        for (x = 0; x < w; ++x) row[x] = c[x * 5 / w];
    }
}
static void bars_h(unsigned char *p, int w, int h, unsigned stride)
{
    static const unsigned c[3] = {0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu};
    int x, y;
    for (y = 0; y < h; ++y) {
        unsigned *row = (unsigned *)(p + (size_t)y * stride);
        unsigned v = c[y * 3 / h];
        for (x = 0; x < w; ++x) row[x] = v;
    }
}
/* returns 1 if the diag phase handled the present */
static int diag_present(CfQnxGfx *q)
{
    static unsigned char *backup;
    static int logged[4];
    int ph = diag_phase(), i, rc;
    if (ph == 2 && !backup && q->master) {
        size_t n = (size_t)q->master_w * (unsigned)q->master_h * 4u;
        backup = malloc(n);
        if (backup) memcpy(backup, q->master, n);
        bars_v(q->master, q->master_w, q->master_h, (unsigned)q->master_w * 4u);
    }
    if (ph >= 3 && backup) {
        memcpy(q->master, backup, (size_t)q->master_w * (unsigned)q->master_h * 4u);
        free(backup); backup = (unsigned char *)1; /* never again */
    }
    if (ph == 4) return 0;
    for (i = 0; i <= CF_GFX_MAX_BUFFERS; ++i) if (q->handles[i]) {
        if (ph == 3) {
            if (q->dvaddr[i]) bars_h(q->dvaddr[i], q->widths[i], q->heights[i], q->dstride[i]);
            rc = 0;
        } else {
            if (gf_draw_begin(q->contexts[i]) != 0) return 1;
            if (ph == 1) {
                gf_context_set_fgcolor(q->contexts[i], 0x0000FF00u);
                gf_draw_rect(q->contexts[i], 0, 0, q->widths[i] - 1, q->heights[i] - 1);
                rc = 0;
            } else rc = gf_draw_blit2(q->contexts[i], q->sources[i], 0, 0, 0,
                                     q->widths[i] - 1, q->heights[i] - 1, 0, 0);
            if (rc == 0) rc = gf_draw_flush(q->contexts[i]);
            gf_draw_end(q->contexts[i]);
        }
        if (!logged[ph - 1]) fprintf(stderr, "GFXDIAG phase %d sid=%d rc=%d vaddr=%p stride=%u\n",
                                     ph, q->sid[i], rc, q->dvaddr[i], q->dstride[i]);
    }
    logged[ph - 1] = 1;
    return 1;
}
#else
static int diag_present(CfQnxGfx *q) { (void)q; return 0; }
#endif
static int update_(void *u, int c)
{
    CfQnxGfx *q = u;
    int i, rc;
    if (diag_present(q)) return lmgrUpdateVfb(c);
    for (i = 0; i <= CF_GFX_MAX_BUFFERS; ++i) if (q->handles[i]) {
        if (gf_draw_begin(q->contexts[i]) != 0) return -1;
        rc = gf_draw_blit2(q->contexts[i], q->sources[i], 0, 0, 0,
                           q->widths[i] - 1, q->heights[i] - 1, 0, 0);
        if (rc == 0) rc = gf_draw_flush(q->contexts[i]);
        gf_draw_end(q->contexts[i]);
        if (rc != 0) { fprintf(stderr, "GF blit/flush failed: %d\n", rc); return -1; }
    }
    return lmgrUpdateVfb(c);
}
static int update_rect_(void *u, int c, int x, int y, int w, int h)
{
    CfQnxGfx *q = u;
    int i, rc;
    if (diag_present(q)) return lmgrUpdateVfb(c);
    for (i = 0; i <= CF_GFX_MAX_BUFFERS; ++i) if (q->handles[i]) {
        if (x + w > q->widths[i] || y + h > q->heights[i]) return -1;
        if (gf_draw_begin(q->contexts[i]) != 0) return -1;
        rc = gf_draw_blit2(q->contexts[i], q->sources[i], 0, x, y,
                           x + w - 1, y + h - 1, x, y);
        if (rc == 0) rc = gf_draw_flush(q->contexts[i]);
        gf_draw_end(q->contexts[i]);
        if (rc != 0) { fprintf(stderr, "GF rect blit/flush failed: %d\n", rc); return -1; }
    }
    return lmgrUpdateVfb(c);
}
static int show_(void *u, int c)
{
    CfQnxGfx *q = u;
    int rc = lmgrShowDisplayables(&c, 1, 0);
    if (c == 256) q->restore_failed = rc != 0;
    return rc;
}

static int map_(void *user, int sid, CfGfxSurface *s)
{
    CfQnxGfx *q = user;
    CfGfSurfaceInfo info;
    void *handle = 0, *source = 0, *context = 0;
    unsigned char *pixels = 0;
    size_t bytes;
    int i;
    if (gf_surface_attach_by_sid(&handle, q->dev, (unsigned)sid) != 0) return 1;
    memset(&info, 0, sizeof info);
    if (!gf_surface_get_info(handle, &info)) { gf_surface_free(handle); return -1; }
    fprintf(stderr, "VFB sid=%d %dx%d format=%x stride=%u flags=%x vaddr=%p\n",
            sid, info.width, info.height, info.format, info.stride, info.flags, info.vaddr);
    /* GF owns the destination's mapping/format/coherency. Only wrap our own
     * BGRA8888 staging memory and transfer through a GF drawing context, as the
     * AA splash does. Destination vaddr and guessed CPU flags are never used. */
    if (info.format == 0x1420u || info.format == 0x1310u) s->format = CF_GFX_BGRA8888;
    else { gf_surface_free(handle); return 1; }
    if (info.sid != (unsigned)sid ||
        info.width < 1 || info.width > CF_GFX_MAX_WIDTH ||
        info.height < 1 || info.height > CF_GFX_MAX_HEIGHT || info.stride > 1048576u) {
        gf_surface_free(handle); return -1;
    }
    for (i = 0; i <= CF_GFX_MAX_BUFFERS; ++i) if (!q->handles[i]) break;
    if (i > CF_GFX_MAX_BUFFERS) { gf_surface_free(handle); return -1; }
    bytes = (size_t)info.width * (unsigned)info.height * 4u;
    if (!q->master) {
        q->master = staging_alloc(bytes);
        q->master_w = info.width; q->master_h = info.height;
    }
    if (!q->master || q->master_w != info.width || q->master_h != info.height) {
        gf_surface_free(handle); return -1;
    }
    pixels = q->master;
    if (gf_surface_attach(&source, q->dev, info.width, info.height,
            info.width * 4, 0x1420u, 0, pixels, 0) != 0 ||
        gf_context_create(&context) != 0 || gf_context_set_surface(context, handle) != 0) {
        if (context) gf_context_free(context);
        if (source) gf_surface_free(source);
        gf_surface_free(handle); return -1;
    }
    q->handles[i] = handle; q->sid[i] = sid;
    q->dvaddr[i] = info.vaddr; q->dstride[i] = info.stride;
    q->sources[i] = source; q->contexts[i] = context; q->pixels[i] = pixels;
    q->widths[i] = info.width; q->heights[i] = info.height;
    s->pixels = pixels; s->width = info.width; s->height = info.height;
    s->stride = (unsigned)info.width * 4u; s->capacity = bytes;
    return 0;
}
static void unmap_(void *user, int sid)
{
    CfQnxGfx *q = user;
    int i;
    for (i = 0; i <= CF_GFX_MAX_BUFFERS; ++i) if (q->handles[i] && q->sid[i] == sid) {
        gf_context_free(q->contexts[i]); q->contexts[i] = 0;
        gf_surface_free(q->sources[i]); q->sources[i] = 0;
        gf_surface_free(q->handles[i]); q->handles[i] = 0;
        q->pixels[i] = 0;
        for (i = 0; i <= CF_GFX_MAX_BUFFERS; ++i) if (q->handles[i]) return;
        staging_free(q->master, q->master_w, q->master_h); q->master = 0; return;
    }
}
const CfLmgrOps cf_qnx_lmgr_ops = {
    connect_, disconnect_, register_, unregister_, get_, map_, unmap_, update_, show_,
    update_rect_
};
int cf_qnx_gfx_init(CfQnxGfx *q, int *w, int *h)
{
    CfGfDeviceInfo dev;
    CfGfDisplayInfo disp;
    memset(q, 0, sizeof *q); memset(&dev, 0, sizeof dev); memset(&disp, 0, sizeof disp);
    if (gf_dev_attach(&q->dev, (const char *)0, &dev) != 0) return -1;
    if (gf_display_attach(&q->display, q->dev, 0, &disp) != 0) {
        cf_qnx_gfx_finish(q); return -1;
    }
    *w = disp.width; *h = disp.height;
    fprintf(stderr, "CIC display %dx%d format=%x; cid=%d\n", *w, *h, disp.format, CF_GFX_CID);
    if (*w < 1 || *h < 1 || *w > CF_GFX_MAX_WIDTH || *h > CF_GFX_MAX_HEIGHT) {
        cf_qnx_gfx_finish(q); return -1;
    }
    return 0;
}
void cf_qnx_gfx_finish(CfQnxGfx *q)
{
    int i;
    for (i = 0; i <= CF_GFX_MAX_BUFFERS; ++i) if (q->handles[i]) {
        unmap_(q, q->sid[i]);
    }
    staging_free(q->master, q->master_w, q->master_h); q->master = 0;
    if (q->display) { gf_display_detach(q->display); q->display = 0; }
    if (q->dev) { gf_dev_detach(q->dev); q->dev = 0; }
}
int cf_qnx_gfx_restore(const char *owner_path)
{
    int cid = 256, rc, registered;
    long pid;
    char magic[32];
    FILE *f;
    if (!owner_path || !(f = fopen(owner_path, "r"))) return -1;
    rc = fscanf(f, "%31s %ld %d", magic, &pid, &registered);
    fclose(f);
    if (rc != 3 || strcmp(magic, "CFW_GFX_OWNER_V1") || pid <= 1 ||
        (registered != 0 && registered != 1)) return -1;
    /* Never revoke a living renderer's displayable or a different invocation. */
    if (kill((pid_t)pid, 0) == 0 || errno != ESRCH) return -1;
    if (lmgrComponentConnect() != 0) return -1;
    rc = lmgrShowDisplayables(&cid, 1, 0);
    if (rc == 0 && registered) rc = lmgrUnregisterDisplayable(CF_GFX_CID);
    lmgrComponentDisconnect();
    if (rc == 0) unlink(owner_path);
    return rc;
}
