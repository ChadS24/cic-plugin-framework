#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "gfx/pixels.h"

int main(void)
{
    unsigned char a[24], b[24];
    const unsigned char pixels[8] = {0, 0, 255, 255, 255, 0, 0, 255};
    CfGfxSurface s;
    memset(a, 0x55, sizeof a);
    s.pixels = a; s.capacity = sizeof a; s.width = 2; s.height = 2;
    s.stride = 12; s.format = CF_GFX_BGRA8888;
    assert(cf_gfx_blit(&s, 0, 1, 2, 1, pixels, sizeof pixels) == 0);
    assert(memcmp(a + 12, pixels, 8) == 0);
    assert(a[0] == 0x55 && a[20] == 0x55 && a[23] == 0x55);
    memcpy(b, a, sizeof a);
    assert(cf_gfx_blit(&s, -1, 0, 2, 1, pixels, 8) != 0);
    assert(cf_gfx_blit(&s, 1, 0, 2, 1, pixels, 8) != 0);
    assert(cf_gfx_blit(&s, 0, 2, 2, 1, pixels, 8) != 0);
    assert(cf_gfx_blit(&s, 0, 0, 2, 1, pixels, 7) != 0);
    s.stride = 7;
    assert(cf_gfx_blit(&s, 0, 0, 2, 1, pixels, 8) != 0);
    s.stride = 12; s.capacity = 23;
    assert(cf_gfx_blit(&s, 0, 0, 2, 1, pixels, 8) != 0);
    s.capacity = sizeof a; s.format = 99;
    assert(cf_gfx_blit(&s, 0, 0, 2, 1, pixels, 8) != 0);
    assert(memcmp(a, b, sizeof a) == 0);
    s.format = CF_GFX_RGB565_LE; s.stride = 6;
    assert(cf_gfx_blit(&s, 0, 0, 2, 1, pixels, 8) == 0);
    assert(a[0] == 0 && a[1] == 0xf8 && a[2] == 0x1f && a[3] == 0);
    s.width = 0;
    assert(cf_gfx_blit(&s, 0, 0, 1, 1, pixels, 8) != 0);
    s.width = 2147483647;
    assert(cf_gfx_blit(&s, 0, 0, 1, 1, pixels, 8) != 0);
    puts("gfx pixel bounds/stride/BGRA/RGB565 passed");
    return 0;
}
