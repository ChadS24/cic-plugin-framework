#include "runtime/focus.h"

int cf_focus_startup_open(const CfFocus *f, unsigned long elapsed)
{
    return !f->leaving && f->vis != 0 && (f->vis < 0 || elapsed < 1000UL);
}

void cf_focus_reset(CfFocus *f)
{
    f->vis = -1;
    f->lost = f->leaving = 0;
}

void cf_focus_event(CfFocus *f, unsigned visible)
{
    f->vis = visible ? 1 : 0;
    f->lost = !visible && !f->leaving;
}

void cf_focus_set(CfFocus *f, unsigned visible)
{
    f->vis = visible ? 1 : 0;
    f->lost = 0;
}

void cf_focus_leave(CfFocus *f)
{
    f->leaving = 1;
    f->lost = 0;
}

int cf_focus_key(CfFocus *f, int hold)
{
    if (f->vis != 0 || !f->lost || f->leaving || hold)
        return 0;
    f->vis = 1;
    f->lost = 0;
    return 1;
}
