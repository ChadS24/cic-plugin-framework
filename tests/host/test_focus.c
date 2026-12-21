#include "runtime/focus.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    CfFocus f;
    cf_focus_reset(&f);
    assert(f.vis == -1 && !cf_focus_key(&f, 0));                 /* nothing known: keys go to the module */
    cf_focus_event(&f, 1);
    assert(!cf_focus_key(&f, 0));                                /* visible: normal keys */
    cf_focus_event(&f, 0);
    assert(f.vis == 0 && f.lost);
    assert(!cf_focus_key(&f, 1) && f.vis == 0);                  /* camera guard window: no resume */
    assert(cf_focus_key(&f, 0) == 1 && f.vis == 1 && !f.lost);   /* first key resumes and is consumed */
    assert(!cf_focus_key(&f, 0));                                /* the next one is the module's */

    /* Hidden by the camera guard or by the module leaving: a key never resumes. */
    cf_focus_event(&f, 1);
    cf_focus_set(&f, 0);
    assert(!cf_focus_key(&f, 0));
    cf_focus_event(&f, 1);
    cf_focus_leave(&f);
    cf_focus_event(&f, 0);
    assert(f.vis == 0 && !f.lost && !cf_focus_key(&f, 0));
    cf_focus_reset(&f);
    cf_focus_event(&f, 0);
    cf_focus_event(&f, 1);                                       /* focus came back by itself */
    assert(!f.lost && !cf_focus_key(&f, 0));
    cf_focus_reset(&f);
    assert(cf_focus_startup_open(&f, 20));
    cf_focus_event(&f, 1);
    assert(cf_focus_startup_open(&f, 100));
    assert(!cf_focus_startup_open(&f, 1000));
    cf_focus_leave(&f);
    assert(!cf_focus_startup_open(&f, 200));
    cf_focus_reset(&f);
    cf_focus_event(&f, 0);
    assert(!cf_focus_startup_open(&f, 200));
    puts("test_focus OK");
    return 0;
}
