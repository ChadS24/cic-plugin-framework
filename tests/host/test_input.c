#include "runtime/input.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    CicFwKeyEventV1 k;
    assert(cf_input_key((3u << 16) | 13u, 0, 0, &k) == 1);
    assert(k.key == CICFW_KEY_CW && k.steps == 3 && k.pressed == 1);
    assert(k.struct_size == sizeof k);
    assert(cf_input_key(14, 0, 0, &k) == 0); /* no invented detents */
    assert(cf_input_key(8, 0, 0, &k) == 1 && k.pressed == 1 && k.steps == 1);
    assert(cf_input_key(8, 1, 0, &k) == 1 && k.pressed == 0);
    assert(cf_input_key(8, 1, 1, &k) == 0); /* native long-release suppression */
    assert(cf_input_key(77, 0, 0, &k) == 0);
    assert(cf_input_key(2, 7, 0, &k) == 0); /* invalid boolean */
    puts("test_input OK");
    return 0;
}
