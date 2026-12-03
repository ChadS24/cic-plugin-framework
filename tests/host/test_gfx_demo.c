#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "gfx/demo.h"
#include "gfx/splash.h"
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
/* El splash no pinta parches de color: solo comprueba el tamaño. */
static int present_any(void *u, const unsigned char *p, size_t n)
{
    (void)u; (void)p;
    assert(n == (size_t)width * 480u * 4u);
    ++frames;
    return 0;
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
    /* Splash del instalador: parseo y barra pintada (verde-azulado, rojo con ERR). */
    {
        CfSplash sp;
        char t[CF_SPLASH_TEXT_MAX];
        int pct = -1;
        const unsigned char *px;
        assert(cf_splash_parse("45 COPIANDO\n", &pct, t, sizeof t) == 0 && pct == 45 && !strcmp(t, "COPIANDO"));
        assert(cf_splash_parse("250 X", &pct, t, sizeof t) == 0 && pct == 100);
        assert(cf_splash_parse("ERR ERROR 86", &pct, t, sizeof t) == 1 && !strcmp(t, "ERROR 86"));
        assert(cf_splash_parse("hola", &pct, t, sizeof t) == -1);
        assert(cf_splash_parse("5 a\xc3\xb1o", &pct, t, sizeof t) == 0 && !strcmp(t, "a??o"));
        width = 800; frames = 0;
        assert(cf_splash_init(&sp, 800, 480, present_any, 0) == 0);
        cf_splash_set(&sp, "50 INSTALANDO");
        for (i = 0; i < 10; ++i) assert(cf_splash_step(&sp, 50) == 0);
        assert(frames > 0 && sp.pct == 50);
        px = sp.base.canvas.pixels + 255u * sp.base.canvas.stride + 200u * 4u; /* dentro de la barra, < 50 % */
        assert(px[0] == 0xac && px[1] == 0xc6 && px[2] == 0x21);
        cf_splash_set(&sp, "ERR FALLO");
        for (i = 0; i < 10; ++i) assert(cf_splash_step(&sp, 50) == 0);
        assert(px[0] == 0x3c && px[1] == 0x3c && px[2] == 0xd3);
        cf_splash_finish(&sp);
    }
    puts("real LVGL rendering/animation/flush failure passed");
    return 0;
}
