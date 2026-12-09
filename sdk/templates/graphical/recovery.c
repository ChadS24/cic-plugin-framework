/* Independent overlay watchdog. This executable never links UI or LVGL. */
#include <cicfw/gfx.h>
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
int main(int argc, char **argv)
{
    long owner;
    const CicFwGfxV1 *gfx;
    int ready;
    if (argc != 3 || (owner = strtol(argv[1], 0, 10)) <= 1 || (ready = atoi(argv[2])) < 0) return 2;
    gfx = cicfw_gfx_query();
    if (!gfx || gfx->abi_major != CICFW_GFX_ABI_MAJOR || gfx->struct_size < CICFW_GFX_BASE_SIZE || !gfx->restore) return 3;
    if (write(ready, "R", 1) != 1) return 5;
    close(ready);
    while (kill((pid_t)owner, 0) == 0 || errno == EPERM) usleep(100000);
    return gfx->restore() ? 4 : 0;
}
