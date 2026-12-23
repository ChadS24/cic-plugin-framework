/* MOIP diag framing and allowlist. Diag replies are the JBE payloads seen in
 * the car (CICD16.TXT, 2026-12-20). */
#include "cicfw/diag.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static unsigned wrap(unsigned char *f, unsigned char op, const unsigned char *data, unsigned n)
{
    unsigned len = 12u + n;
    f[0] = (unsigned char)(len >> 8); f[1] = (unsigned char)len; f[2] = 2; f[3] = 0xdb;
    f[4] = 0; f[5] = 0; f[6] = 6; f[7] = 0xf4; f[8] = 0; f[9] = 0x50; f[10] = op; f[11] = 0;
    memcpy(f + 12, data, n);
    return len;
}

int main(void)
{
    unsigned char out[64], f[128];
    CicFwMoipEvent ev;
    static const unsigned char kwp_reply[] = {0x00, 0xf4, 0x5a, 0x80, 0x00, 0x00, 0x09, 0x30, 0x57,
        0x40, 0x05, 0x40, 0x0d, 0xd0, 0x57, 0x45, 0x20, 0x11, 0x11, 0x0c};
    static const unsigned char nrc_reply[] = {0x00, 0xf4, 0x7f, 0x22, 0x12};
    static const unsigned char err[] = {0x04, 0x02};
    static const unsigned char reg_full[] = {0, 20, 2, 0xdb, 0, 0, 2, 0, 10, 1, 12, 0,
        0, 0, 6, 0xf4, 0, 0, 0x31, 1};
    unsigned n;

    /* build: matches the bytes 1.6 sent (F4 00 1A 80). */
    CHECK(cicfw_moip_build_request(out, sizeof out, 0xf4, 0x00, (const unsigned char *)"\x1a\x80", 2) == 16);
    CHECK(!memcmp(out, "\x00\x10\x02\xdb\x00\x00\x06\xf4\x00\x50\x00\x00\xf4\x00\x1a\x80", 16));
    CHECK(cicfw_moip_build_request(out, sizeof out, 0xf4, 0x12, (const unsigned char *)"\x22\xf1\x50", 3) == 17);
    CHECK(out[13] == 0x12 && out[1] == 17);
    CHECK(cicfw_moip_build_request(out, sizeof out, 0xf4, 0xf4, (const unsigned char *)"\x1a\x80", 2) < 0);
    CHECK(cicfw_moip_build_request(out, 10, 0xf4, 0x12, (const unsigned char *)"\x1a\x80", 2) < 0);

    CHECK(cicfw_moip_build_request(out, sizeof out, 0xef, 0x12, (const unsigned char *)"\x22\xf1\x50", 3) == 17);
    CHECK(out[7] == 0xef && out[12] == 0xef && out[13] == 0x12);
    /* parse: positive KWP reply and NRC from the car. */
    n = wrap(f, 0x0c, kwp_reply, sizeof kwp_reply);
    CHECK(!cicfw_moip_parse(f, n, 0xf4, &ev));
    CHECK(ev.type == CICFW_MOIP_EV_DIAG && ev.frame.source == 0 && ev.frame.target == 0xf4);
    CHECK(ev.frame.size == 18 && ev.frame.bytes[0] == 0x5a && ev.frame.bytes[17] == 0x0c);
    n = wrap(f, 0x0c, nrc_reply, sizeof nrc_reply);
    CHECK(!cicfw_moip_parse(f, n, 0xf4, &ev));
    CHECK(ev.type == CICFW_MOIP_EV_DIAG && ev.frame.size == 3 && ev.frame.bytes[2] == 0x12);
    n = wrap(f, 0x0f, err, sizeof err);
    CHECK(!cicfw_moip_parse(f, n, 0xf4, &ev) && ev.type == CICFW_MOIP_EV_ERROR && ev.a == 4 && ev.b == 2);
    n = wrap(f, 0x0b, err, 0);
    CHECK(!cicfw_moip_parse(f, n, 0xf4, &ev) && ev.type == CICFW_MOIP_EV_PROCESSING);
    CHECK(!cicfw_moip_parse(reg_full, sizeof reg_full, 0xf4, &ev));
    CHECK(ev.type == CICFW_MOIP_EV_REGISTRY && ev.a == 4 && ev.b == 1);
    CHECK(!cicfw_moip_parse((const unsigned char *)"\x00\x04\x03\x04", 4, 0xf4, &ev) &&
          ev.type == CICFW_MOIP_EV_STATUS && ev.a == 1);
    CHECK(cicfw_moip_parse((const unsigned char *)"\x00\x05\x03\x04", 4, 0xf4, &ev) < 0);

    /* allowlist */
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x1a\x80", 2));
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x22\xf1\x50", 3));
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x22\x52\x05\x45\x17", 5));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x22\xf1", 2));
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x2c\x03\xf3\x03", 4));
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x2c\x01\xf3\x03\x59\x55\x01\x02\x48\xa5\x01\x02", 12));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x2c\x01\x12\x34\x59\x55\x01\x02", 8));
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x19\x02\xff", 3));
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x2c\x10\x18\x81", 4));
    CHECK(cicfw_diag_allowed((const unsigned char *)"\x2c\x10\x04\x58\x04\x54", 6));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x2c\x10\x18", 3));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x2c\x10\x18\x81\x00", 5));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x2c\x02\x18\x81", 4));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x14\xff\xff\xff", 4));
    CHECK(cicfw_diag_clear_allowed((const unsigned char *)"\x14\xff\xff\xff", 4));
    CHECK(cicfw_diag_clear_allowed((const unsigned char *)"\x14\xff\x00", 3));
    CHECK(cicfw_diag_clear_allowed((const unsigned char *)"\x14\xff\xff", 3));
    CHECK(!cicfw_diag_clear_allowed((const unsigned char *)"\x14\x12\x34\x56", 4));
    CHECK(!cicfw_diag_clear_allowed((const unsigned char *)"\x14\xff", 2));
    CHECK(!cicfw_diag_clear_allowed((const unsigned char *)"\x14", 0));
    CHECK(!cicfw_diag_clear_allowed((const unsigned char *)"\x31\xff\xff\xff", 4));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x2e\xf1\x90\x00", 4));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x31\x01\x0f\x0b", 4));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x11\x01", 2));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x10\x03", 2));
    CHECK(!cicfw_diag_allowed((const unsigned char *)"\x3b\x00", 2));
    CHECK(!cicfw_diag_allowed(0, 0));

    if (!fails) printf("test_moip_diag OK\n");
    return fails ? 1 : 0;
}
