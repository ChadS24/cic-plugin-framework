/* Renderer owns LVGL/UI and all callbacks on this thread. */
#include "app.h"
#include "transport.h"
#include <cicfw/lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef CFW_PREVIEW
#include <cicfw/gfx.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif
static unsigned char *pixels;
static int display_width, display_height, running = 1;
static CicFwUi *ui;
static lv_disp_draw_buf_t draw_buffer;
static lv_disp_drv_t driver;
static lv_color_t *draw_pixels;
/* Area changed since the last presentation (inclusive bounds). */
static int dirty, dirty_x1, dirty_y1, dirty_x2, dirty_y2;
/* LV_COLOR_DEPTH 32: lv_color_t is already B,G,R,A in memory, so rows are
 * copied word by word; only alpha is forced opaque for the overlay. */
static void flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *colors)
{
    int x1 = area->x1 < 0 ? 0 : area->x1, y1 = area->y1 < 0 ? 0 : area->y1;
    int x2 = area->x2 >= display_width ? display_width - 1 : area->x2;
    int y2 = area->y2 >= display_height ? display_height - 1 : area->y2;
    int span = area->x2 - area->x1 + 1, w = x2 - x1 + 1, x, y;
    if (x1 <= x2 && y1 <= y2) {
        const lv_color_t *src = colors + (size_t)(y1 - area->y1) * span + (x1 - area->x1);
        for (y = y1; y <= y2; ++y, src += span) {
            uint32_t *dst = (uint32_t *)(pixels + ((size_t)y * display_width + x1) * 4);
            for (x = 0; x < w; ++x) dst[x] = src[x].full | 0xFF000000u;
        }
        if (!dirty) { dirty = 1; dirty_x1 = x1; dirty_y1 = y1; dirty_x2 = x2; dirty_y2 = y2; }
        else {
            if (x1 < dirty_x1) dirty_x1 = x1;
            if (y1 < dirty_y1) dirty_y1 = y1;
            if (x2 > dirty_x2) dirty_x2 = x2;
            if (y2 > dirty_y2) dirty_y2 = y2;
        }
    }
    lv_disp_flush_ready(drv);
}
static int setup(int width, int height)
{
    if (strcmp(cicfw_lvgl_contract(), CICFW_LVGL_CONTRACT) || strcmp(cicfw_ui_contract(), CICFW_UI_CONTRACT)) {
        fprintf(stderr, "CFW graphics contract mismatch; install matching framework and SDK\n"); return -1;
    }
    display_width = width; display_height = height;
    pixels = (unsigned char *)calloc((size_t)width * height, 4);
    draw_pixels = (lv_color_t *)calloc((size_t)width * 24, sizeof(lv_color_t));
    if (!pixels || !draw_pixels) return -1;
    lv_init();
    lv_disp_draw_buf_init(&draw_buffer, draw_pixels, 0, (uint32_t)width * 24);
    lv_disp_drv_init(&driver);
    driver.hor_res = width; driver.ver_res = height; driver.draw_buf = &draw_buffer; driver.flush_cb = flush;
    if (!lv_disp_drv_register(&driver)) return -1;
    ui = cicfw_ui_create(width, height, "@PLUGIN_NAME@");
    if (!ui || app_init(ui)) return -1;
    lv_scr_load(cicfw_ui_screen(ui));
    return 0;
}
static int dispatch(const CicFwKeyEventV1 *key)
{
    int action;
    if (key->struct_size < sizeof *key || !key->pressed) return 0;
    if ((key->key == CICFW_KEY_CW || key->key == CICFW_KEY_CCW) && !key->steps) return 0;
    /* BACK cannot be swallowed by application-specific navigation. */
    if (key->key != CICFW_KEY_BACK && app_key(key)) return 0;
    action = cicfw_ui_key(ui, key);
    if (action) app_action(action);
    if (action == CICFW_UI_EXIT) running = 0;
    return action;
}
static void frame(void)
{
    app_tick(20); lv_tick_inc(20); lv_timer_handler();
}
static void teardown(void)
{
    if (ui) { app_shutdown(); cicfw_ui_destroy(ui); ui = 0; }
    free(draw_pixels); free(pixels);
}
#ifdef CFW_PREVIEW
static int preview_key(uint32_t key, uint32_t steps, uint32_t pressed)
{
    CicFwKeyEventV1 e;
    e.struct_size = sizeof e; e.key = key; e.steps = steps; e.pressed = pressed;
    return dispatch(&e);
}
int main(int argc, char **argv)
{
    int width, x, y; FILE *f;
    if (argc != 3 || ((width = atoi(argv[1])) != 800 && width != 1280)) return 2;
    if (setup(width, 480)) return 3;
    frame(); frame();
    f = fopen(argv[2], "wb"); if (!f) return 4;
    for (y = 0; y < 480; ++y) for (x = 0; x < width; ++x) {
        unsigned char *p = pixels + (y * width + x) * 4;
        unsigned char rgb[3]; rgb[0] = p[2]; rgb[1] = p[1]; rgb[2] = p[0];
        if (fwrite(rgb, 1, 3, f) != 3) { fclose(f); return 4; }
    }
    fclose(f);
    /* Generic deterministic replay: app.c may replace demo content/navigation. */
    {
        static const uint32_t keys[] = {CICFW_KEY_CW, CICFW_KEY_CW, CICFW_KEY_CW,
            CICFW_KEY_PUSH, CICFW_KEY_BACK, CICFW_KEY_RIGHT, CICFW_KEY_LEFT,
            CICFW_KEY_CCW, CICFW_KEY_PUSH, CICFW_KEY_BACK, CICFW_KEY_BACK};
        unsigned i;
        for (i = 0; i < sizeof keys / sizeof keys[0] && running; ++i) {
            int action = preview_key(keys[i], i == 0 ? 0u : 1u, i == 1 ? 0u : 1u);
            printf("key=%u action=%d selected=%u tab=%u modal=%d\n", (unsigned)keys[i], action,
                cicfw_ui_selected(ui), cicfw_ui_tab(ui), cicfw_ui_dialog_open(ui));
            frame();
        }
    }
    teardown();
    puts("preview replay completed");
    return 0;
}
#else
static volatile sig_atomic_t stopped;
static void stop_signal(int sig) { (void)sig; stopped = 1; }
static pid_t watchdog(const char *dir, int transport)
{
    char binary[1200], pid[32], ready[32], byte;
    int channel[2], status; pid_t child; fd_set readers; struct timeval timeout;
    snprintf(binary, sizeof binary, "%s/recovery", dir);
    snprintf(pid, sizeof pid, "%ld", (long)getpid());
    if (pipe(channel)) return -1;
    snprintf(ready, sizeof ready, "%d", channel[1]);
    child = fork();
    if (child == 0) {
        close(channel[0]); close(transport);
        execl(binary, binary, pid, ready, (char *)0); _exit(127);
    }
    close(channel[1]);
    FD_ZERO(&readers); FD_SET(channel[0], &readers); timeout.tv_sec = 2; timeout.tv_usec = 0;
    if (child <= 0 || select(channel[0] + 1, &readers, 0, 0, &timeout) != 1 ||
        read(channel[0], &byte, 1) != 1 || byte != 'R') {
        close(channel[0]);
        if (child > 0) { kill(child, SIGKILL); while (waitpid(child, &status, 0) < 0 && errno == EINTR) {} }
        return -1;
    }
    close(channel[0]); return child;
}

static void stop_guardian(pid_t guardian)
{
    int status;
    if (waitpid(guardian, &status, WNOHANG) != 0) return;
    kill(guardian, SIGTERM);
    while (waitpid(guardian, &status, 0) < 0 && errno == EINTR) {}
}

int main(int argc, char **argv)
{
    int fd, visible = 0, width = 800, height = 480, exit_code = 0, recovery_needed = 0;
    pid_t parent, guardian; void *overlay = 0;
    const CicFwGfxV1 *gfx;
    int (*present_rect)(void *, const unsigned char *, unsigned, int, int, int, int) = 0;
    int need_full = 1;
    CfwMessage message;
    if (argc != 4 || (fd = atoi(argv[1])) < 0 || (parent = (pid_t)atol(argv[2])) <= 1) return 2;
    signal(SIGTERM, stop_signal); signal(SIGINT, stop_signal);
    gfx = cicfw_gfx_query();
    if (!gfx || gfx->abi_major != CICFW_GFX_ABI_MAJOR || gfx->struct_size < CICFW_GFX_BASE_SIZE ||
        !gfx->open || !gfx->close || !gfx->present) return 3;
    /* CFW 0.8.0-0.8.2 have no present_rect: full frames, only when something changed. */
    if (gfx->struct_size >= CICFW_GFX_RECT_SIZE) present_rect = gfx->present_rect;
    guardian = watchdog(argv[3], fd);
    if (guardian <= 0) return 3;
    /* No overlay allocation before actual visible transport arrives. */
    fcntl(fd, F_SETFL, O_NONBLOCK);
    memset(&message, 0, sizeof message); message.kind = CFW_MSG_READY;
    /* Startup handshake is retried while the parent lives (bounded by 5 sec). */
    {
        int tries = 0;
        while (send(fd, &message, sizeof message, 0) != sizeof message) {
            if (++tries == 250 || getppid() != parent || stopped) { teardown(); stop_guardian(guardian); return 6; }
            usleep(20000);
        }
    }
    while (running && !stopped && getppid() == parent) {
        int work = 0, status;
        if (waitpid(guardian, &status, WNOHANG) == guardian) { exit_code = 3; break; }
        while (work++ < 64 && recv(fd, &message, sizeof message, 0) == sizeof message) {
            if (message.kind == CFW_MSG_STOP) { running = 0; break; }
            if (message.kind == CFW_MSG_VISIBLE) {
                int next = message.visible != 0;
                if (next && !visible) {
                    int w = width, h = height;
                    if (gfx->open(&overlay, &w, &h)) {
                        /* Partial provider initialization can retain an owner receipt
                         * even without returning a context. Keep rescue independent. */
                        recovery_needed = 1; exit_code = 4; running = 0; break;
                    }
                    if (!ui) {
                        if (w <= 0 || w > 4096 || h <= 0 || h > 2160 || setup(w, h)) { exit_code = 5; running = 0; break; }
                        width = w; height = h;
                    } else if (w != width || h != height) { exit_code = 5; running = 0; break; }
                } else if (!next && visible) {
                    if (gfx->close(overlay)) { overlay = 0; recovery_needed = 1; exit_code = 4; running = 0; break; }
                    overlay = 0;
                }
                if (next && !visible) need_full = 1;
                visible = next;
            } else if (message.kind == CFW_MSG_KEY && visible) dispatch(&message.key);
        }
        if (visible && running) {
            int rc = 0;
            frame();
            /* The first presentation after open must cover the whole overlay;
             * afterwards only the area LVGL redrew, and nothing when idle. */
            if (need_full || (dirty && !present_rect))
                rc = gfx->present(overlay, pixels, (unsigned)width * 4);
            else if (dirty)
                rc = present_rect(overlay, pixels + ((size_t)dirty_y1 * width + dirty_x1) * 4,
                    (unsigned)width * 4, dirty_x1, dirty_y1,
                    dirty_x2 - dirty_x1 + 1, dirty_y2 - dirty_y1 + 1);
            need_full = 0; dirty = 0;
            if (rc) { exit_code = 4; running = 0; }
        }
        usleep(20000);
    }
    if (overlay && gfx->close(overlay)) recovery_needed = 1;
    /* Clean close has already restored ownership: reap our watchdog ourselves.
     * Failed close leaves the independent watchdog alive to retry after death. */
    if (!recovery_needed) stop_guardian(guardian);
    memset(&message, 0, sizeof message); message.kind = CFW_MSG_EXIT;
    if (!exit_code) send(fd, &message, sizeof message, 0);
    close(fd); teardown();
    return exit_code;
}
#endif
