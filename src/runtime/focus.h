#ifndef CF_RUNTIME_FOCUS_H
#define CF_RUNTIME_FOCUS_H
/*
 * What the runtime told the screen owner about its visibility, and whether a key can bring it back.
 * The focus event may never return (phone call, car AA 2026-12-18) while the terminalUI is in front
 * again and its keys arrive: the first such key resumes the overlay instead of reaching the module.
 */
typedef struct CfFocus {
    int vis;      /* -1 unknown, 0 hidden, 1 visible */
    int lost;     /* hidden by a focus event (not by the camera guard, not by the module leaving) */
    int leaving;  /* the module asked to leave fullscreen */
} CfFocus;

int cf_focus_startup_open(const CfFocus *f, unsigned long elapsed);
void cf_focus_reset(CfFocus *f);
/* A VISIBILITY event coming from the focus path. */
void cf_focus_event(CfFocus *f, unsigned visible);
/* A VISIBILITY sent by the runtime itself (camera guard, return to Apps). */
void cf_focus_set(CfFocus *f, unsigned visible);
void cf_focus_leave(CfFocus *f);
/* 1 when this key must resume the overlay (and is consumed). hold: camera guard window. */
int cf_focus_key(CfFocus *f, int hold);

#endif
