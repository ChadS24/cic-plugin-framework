#include "demo.h"
#include "splash.h"
#include "qnx_backend.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t stopped;
static void stop_(int signo) { (void)signo; stopped = 1; }
static int present_(void *user, const unsigned char *p, size_t n)
{ return cf_lmgr_present((CfLmgr *)user, p, n); }
static int now_ms(unsigned long long *value)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return -1;
    *value = (unsigned long long)t.tv_sec * 1000u + (unsigned)t.tv_nsec / 1000000u;
    return 0;
}
/* Primera línea del archivo de progreso; 0 si no existe o está vacío. */
static int read_line(const char *path, char *buf, unsigned cap)
{
    FILE *f = fopen(path, "r");
    int ok;
    if (!f) return 0;
    ok = fgets(buf, (int)cap, f) != 0;
    fclose(f);
    return ok;
}

#define CF_SPLASH_DONE_MS   4000u       /* tras 100 o ERR, mostrar y salir */
#define CF_SPLASH_LOST_MS   30000u      /* archivo borrado: el instalador terminó */
#define CF_SPLASH_MAX_MS    (20u * 60000u)

/* Pantalla de progreso del instalador USB (--progress FILE [--owner path]). */
static int run_splash(const char *file, const char *owner_path)
{
    CfQnxGfx q;
    CfLmgr layer;
    CfSplash sp;
    unsigned long long start, last, now, done = 0, seen = 0;
    char line[96];
    int w, h, rc = 1;
    if (now_ms(&start) != 0) return 1;
    last = seen = start;
    if (cf_qnx_gfx_init(&q, &w, &h) != 0) { fprintf(stderr, "GF init failed\n"); return 1; }
    q.owner_path = owner_path;
    if (cf_lmgr_open(&layer, &cf_qnx_lmgr_ops, &q, w, h) != 0) {
        fprintf(stderr, "lmgr init failed\n"); cf_qnx_gfx_finish(&q); return 1;
    }
    if (cf_splash_init(&sp, w, h, present_, &layer) != 0) {
        fprintf(stderr, "LVGL init failed\n"); goto finish_layer;
    }
    rc = 0;
    while (!stopped) {
        if (now_ms(&now) != 0 || now < last) { rc = 1; break; }
        if (now - start >= CF_SPLASH_MAX_MS) break;
        if (read_line(file, line, sizeof line)) {
            seen = now;
            cf_splash_set(&sp, line);
            if (!done && (sp.error || sp.pct >= 100)) done = now;
        } else if (now - seen >= CF_SPLASH_LOST_MS) break;
        if (done && now - done >= CF_SPLASH_DONE_MS) break;
        if (cf_splash_step(&sp, (unsigned)(now - last)) != 0) { rc = 1; break; }
        last = now;
        usleep(100000);
    }
    cf_splash_finish(&sp);
finish_layer:
    if (cf_lmgr_close(&layer) != 0) { fprintf(stderr, "HMI restore failed\n"); rc = 1; }
    cf_qnx_gfx_finish(&q);
    return rc;
}

int main(int argc, char **argv)
{
    CfQnxGfx q;
    CfLmgr layer;
    CfGfxDemo demo;
    unsigned long long start, last, now;
    struct sigaction action;
    int w, h, seconds = 15, rc = 1;
    const char *owner_path = 0;
    if (argc == 3 && !strcmp(argv[1], "--restore")) return cf_qnx_gfx_restore(argv[2]) == 0 ? 0 : 1;
    if ((argc == 3 || argc == 5) && !strcmp(argv[1], "--progress")) {
        if (argc == 5 && (strcmp(argv[3], "--owner") || !*argv[4])) goto usage;
        memset(&action, 0, sizeof action);
        action.sa_handler = stop_;
        sigemptyset(&action.sa_mask);
        sigaction(SIGTERM, &action, 0);
        sigaction(SIGINT, &action, 0);
        sigaction(SIGHUP, &action, 0);
        return run_splash(argv[2], argc == 5 ? argv[4] : 0);
    }
    if ((argc == 3 || argc == 5) && !strcmp(argv[1], "--seconds")) {
        char *end;
        long n = strtol(argv[2], &end, 10);
        if (!*argv[2] || *end || n < 1 || n > 60) goto usage;
        seconds = (int)n;
        if (argc == 5) {
            if (strcmp(argv[3], "--owner") || !*argv[4]) goto usage;
            owner_path = argv[4];
        }
    } else if (argc != 1) goto usage;
    memset(&action, 0, sizeof action);
    action.sa_handler = stop_;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, 0) || sigaction(SIGINT, &action, 0) ||
        sigaction(SIGHUP, &action, 0)) { perror("sigaction"); return 1; }
    if (now_ms(&start) != 0) { perror("clock_gettime"); return 1; }
    last = start;
    if (cf_qnx_gfx_init(&q, &w, &h) != 0) { fprintf(stderr, "GF init failed\n"); return 1; }
    q.owner_path = owner_path;
    if (cf_lmgr_open(&layer, &cf_qnx_lmgr_ops, &q, w, h) != 0) {
        fprintf(stderr, "lmgr init failed\n"); cf_qnx_gfx_finish(&q); return 1;
    }
    if (cf_gfx_demo_init(&demo, w, h, present_, &layer) != 0) {
        fprintf(stderr, "LVGL init failed\n"); goto finish_layer;
    }
    rc = 0;
    while (!stopped) {
        if (now_ms(&now) != 0 || now < last) { rc = 1; break; }
        if (now - start >= (unsigned)seconds * 1000u) break;
        if (cf_gfx_demo_step(&demo, (unsigned)(now - last)) != 0) {
            fprintf(stderr, "flush/present failed\n"); rc = 1; break;
        }
        last = now;
        usleep(10000);
    }
    fprintf(stderr, "LVGL presents=%u elapsed_ms=%u; returning HMI\n",
            demo.presentations, (unsigned)(last - start));
    cf_gfx_demo_finish(&demo);
finish_layer:
    if (cf_lmgr_close(&layer) != 0) { fprintf(stderr, "HMI restore failed\n"); rc = 1; }
    cf_qnx_gfx_finish(&q);
    return rc;
usage:
    fprintf(stderr, "usage: cicfw-gfx [--seconds 1..60 [--owner path] | --progress file [--owner path] | --restore owner-path]\n");
    return 2;
}
