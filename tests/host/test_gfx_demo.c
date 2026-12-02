#include <assert.h>
#include <stdio.h>
#include "gfx/demo.h"
static unsigned frames;
static int fail;
static unsigned width = 800;
static int present(void *u, const unsigned char *p, size_t n)
{
    unsigned colored = 0;
    size_t i;
    (void)u;
    assert(n == (size_t)width * 480u * 4u);
    for (i = 0; i < n; i += 4) if (p[i] != p[i + 2]) ++colored;
    assert(colored > 100); /* Real LVGL draws colored calibration patches. */
    ++frames;
    return fail ? -1 : 0;
}
int main(void)
{
    CfGfxDemo d;
    unsigned i;
    assert(cf_gfx_demo_init(&d, 800, 480, present, 0) == 0);
    for (i = 0; i < 20; ++i) assert(cf_gfx_demo_step(&d, 50) == 0);
    assert(frames > 2);
    /* At 1000 ms, the 20% bar must be visible, not only the changing text. */
    {
        const unsigned char *p = d.canvas.pixels + 300u * d.canvas.stride + 120u * 4u;
        assert(p[0] == 0xac && p[1] == 0xc6 && p[2] == 0x21);
    }
    {
        FILE *f = fopen("out/host/lvgl-demo.ppm", "wb");
        size_t p;
        assert(f);
        fprintf(f, "P6\n800 480\n255\n");
        for (p = 0; p < d.canvas.capacity; p += 4) {
            fputc(d.canvas.pixels[p + 2], f);
            fputc(d.canvas.pixels[p + 1], f);
            fputc(d.canvas.pixels[p], f);
        }
        fclose(f);
    }
    fail = 1;
    for (i = 0; i < 20 && !d.error; ++i) cf_gfx_demo_step(&d, 50);
    assert(d.error);
    cf_gfx_demo_finish(&d);
    fail = 0; frames = 0; width = 1280;
    assert(cf_gfx_demo_init(&d, 1280, 480, present, 0) == 0);
    for (i = 0; i < 20; ++i) assert(cf_gfx_demo_step(&d, 50) == 0);
    assert(frames > 2);
    cf_gfx_demo_finish(&d);
    puts("real LVGL rendering/animation/flush failure passed");
    return 0;
}
