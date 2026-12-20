/* moipq: one MOIP session, several read-only queries to one ECU.
 *   moipq [-p port] <ecu-hex> <request-hex> [request-hex ...]
 * Example (USB test): moipq 12 22F150 1A80
 * Prints one line per request; exit code = result of the last request
 * (0 positive, 1 NRC, 2 timeout, 3 refused/I/O, 4 open failed). */
#include "cicfw/diag.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int hexval(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int parse_hex(const char *s, unsigned char *out, unsigned cap)
{
    unsigned n = 0;
    while (s[0] && s[1]) {
        int h = hexval(s[0]), l = hexval(s[1]);
        if (h < 0 || l < 0 || n >= cap) return -1;
        out[n++] = (unsigned char)(h << 4 | l);
        s += 2;
    }
    return *s ? -1 : (int)n;
}

static void dump(const char *tag, const unsigned char *b, unsigned n)
{
    unsigned i;
    printf("%s", tag);
    for (i = 0; i < n; i++) printf("%02X", b[i]);
    printf("\n");
}

int main(int argc, char **argv)
{
    CicFwMoip m;
    CicFwDiagFrame reply;
    unsigned char req[128], ecu[1];
    unsigned port = 0, nrc;
    int i = 1, rc = 3, r, n, opened;
    cicfw_u32 t0;
    if (argc > 2 && !strcmp(argv[1], "-p")) { port = (unsigned)atoi(argv[2]); i = 3; }
    if (argc - i < 2 || parse_hex(argv[i], ecu, 1) != 1) {
        fprintf(stderr, "usage: moipq [-p port] <ecu-hex> <request-hex>...\n");
        return 3;
    }
    i++;
    t0 = cicfw_clock_ms();
    opened = cicfw_moip_open(&m, port, t0 + 10000u);
    printf("MOIPQ open=%d ms=%u network=%d gateway=%d\n", opened,
           (unsigned)(cicfw_clock_ms() - t0), m.network, m.gateway);
    fflush(stdout);
    if (opened) return 4;
    for (; i < argc; i++) {
        n = parse_hex(argv[i], req, sizeof req);
        if (n <= 0) { printf("MOIPQ %s bad-hex\n", argv[i]); rc = 3; continue; }
        if (!cicfw_diag_allowed(req, (unsigned)n)) { printf("MOIPQ %s refused\n", argv[i]); rc = 3; continue; }
        if (m.sock < 0 && cicfw_moip_open(&m, port, cicfw_clock_ms() + 10000u)) {
            printf("MOIPQ %s reopen-failed\n", argv[i]); return 4;
        }
        t0 = cicfw_clock_ms();
        r = cicfw_diag_query(&m, ecu[0], req, (unsigned)n, &reply, &nrc, 3000u, 5000u);
        printf("MOIPQ ecu=%02X req=%s result=%d ms=%u", ecu[0], argv[i], r,
               (unsigned)(cicfw_clock_ms() - t0));
        if (r == 1) printf(" nrc=%02X", nrc);
        if (r < 0 && m.most_error) printf(" most_error=%02X info=%02X", m.most_error, m.most_info);
        printf("\n");
        if (r == 0 || r == 1) dump("MOIPQ data=", reply.bytes, reply.size);
        fflush(stdout);
        rc = r < 0 ? 3 : r;
    }
    cicfw_moip_close(&m);
    return rc;
}
