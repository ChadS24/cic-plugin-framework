#ifndef CICFW_DIAG_H
#define CICFW_DIAG_H
/* Read-only ECU diagnosis over the CIC's own MOIP service (127.0.0.1:10200).
 *
 * Route (car-proven for the JBE, 2026-12-20, MOIP-IOC-USB 1.6):
 *   CIC registers as diagnosis model 06/F4, sends FktID 0050 OpType 0 (Start)
 *   with payload [F4, ecu, service...]; the gateway answers OpType 0C with
 *   [ecu, F4, response...]. DDE (0x12) through the same route: pending.
 *
 * Blocking I/O: never call these from the HMI thread. One session belongs to
 * one thread. Deadlines are absolute cicfw_clock_ms() values (uint32 wrap).
 * The send/receive/close shapes match N57TransportOps, so apps can attach a
 * session to their own UDS/KWP layer through a three-line adapter. */
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CICFW_DIAG_MAX 512u
#define CICFW_DIAG_TESTER 0xf7u  /* F7/FA reach PT-CAN (DDE); F4 only K-CAN (car 2026-12-20) */
#define CICFW_MOIP_PORT 10200u

typedef unsigned int cicfw_u32;

typedef struct {
    unsigned source, target, size;
    unsigned char bytes[CICFW_DIAG_MAX];
} CicFwDiagFrame;

typedef struct {
    long sock;            /* -1 when closed */
    unsigned tester;      /* model instance = tester address (default F4) */
    int listed;           /* 06/<tester> was in the registry at open */
    int network;          /* -1 unknown, 0 off, 1 on */
    int snapshot;         /* full registry seen */
    int gateway;          /* 06/<tester> present in registry */
    int registered;       /* REG_MODEL sent */
    unsigned most_error;  /* last MOST error code (0 = none) */
    unsigned most_info;
    unsigned char rx[2048];
} CicFwMoip;

/* Parsed MOIP frame. */
enum {
    CICFW_MOIP_EV_OTHER = 0,
    CICFW_MOIP_EV_VERSION,   /* a = major, b = minor */
    CICFW_MOIP_EV_STATUS,    /* a = network (0/1) or -1 for other status */
    CICFW_MOIP_EV_REGISTRY,  /* a = change, b = F4 present (1/0) */
    CICFW_MOIP_EV_DIAG,      /* frame filled */
    CICFW_MOIP_EV_PROCESSING,/* 0B/0A: request accepted, still working */
    CICFW_MOIP_EV_ERROR      /* a = MOST error code, b = info */
};
typedef struct {
    int type, a, b;
    CicFwDiagFrame frame;
} CicFwMoipEvent;

cicfw_u32 cicfw_clock_ms(void);

/* Service allowlist (read-only). Returns 1 if the request may be sent:
 * 1A (KWP ident), 21 (KWP local id), 22 (read DID), 17/18 (KWP read DTC),
 * 19 (UDS read DTC), 3E (tester present), 2C 01/03 on F2xx/F3xx (dynamic
 * DID in ECU RAM, used by BMW STATUS_BLOCK jobs), 2C 10 <id16>... (KWP DDE
 * live values, up to 16 ids). Everything else, notably
 * 10, 11, 14, 27, 2E, 2F, 30, 31, 34-37, 3B, 85, is refused. */
int cicfw_diag_allowed(const unsigned char *req, unsigned size);

/* Pure helpers (no I/O), exposed for tests and tools. */
int cicfw_moip_build_request(unsigned char *out, unsigned cap, unsigned tester, unsigned target,
                             const unsigned char *req, unsigned size);
int cicfw_moip_parse(const unsigned char *b, unsigned len, unsigned tester, CicFwMoipEvent *ev);

/* Session. open: 0 ok, -1 I/O or protocol, -2 network off, -3 no 06/F4 in
 * registry before deadline. The 2 s settle after REG_MODEL is included. */
int cicfw_moip_open(CicFwMoip *m, unsigned port, cicfw_u32 deadline);
/* Experimental: register as diagnosis model 06/<tester> instead of 06/F4.
 * Only F4 is car-proven. An instance missing from the registry is still
 * tried (result -3 is reserved for F4). */
int cicfw_moip_open_as(CicFwMoip *m, unsigned port, unsigned tester, cicfw_u32 deadline);
/* send: 0 sent, -1 refused/I/O. tester must equal the session tester. */
int cicfw_moip_send(void *ctx, unsigned target, unsigned tester,
                    const unsigned char *req, unsigned size, cicfw_u32 deadline);
/* receive: 1 frame, 0 timeout, -1 I/O, MOST error or registration lost
 * (see most_error). Processing notifications are consumed silently. */
int cicfw_moip_receive(void *ctx, CicFwDiagFrame *frame, cicfw_u32 deadline);
void cicfw_moip_close(void *ctx);

/* Convenience: open (if closed), send, wait for the reply from target.
 * Handles 7F xx 78 (response pending) up to pending_ms. Result:
 * 0 positive, 1 negative (*nrc set), 2 timeout, -1 refused/I/O/MOST error.
 * Any result other than 0/1 closes the session. */
int cicfw_diag_query(CicFwMoip *m, unsigned target, const unsigned char *req, unsigned size,
                     CicFwDiagFrame *reply, unsigned *nrc,
                     unsigned response_ms, unsigned pending_ms);

#ifdef __cplusplus
}
#endif
#endif
