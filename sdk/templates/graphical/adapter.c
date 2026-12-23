/* Native adapter: public module ABI and OS transport only. No UI/LVGL here. */
#include "transport.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __QNXNTO__
#include <spawn.h>
#endif
#define QUEUE_SIZE 128
struct State {
    const CicFwHostV1 *host;
    pthread_t thread;
    pthread_mutex_t lock;
    CfwMessage queue[QUEUE_SIZE];
    unsigned head, count, focus_epoch;
    int stop, launch, visible;
    char dir[1024];
    char status[CICFW_ROW_MAX];
};
static void terminate_child(pid_t pid)
{
    int status, i;
    if (pid <= 0) return;
    if (waitpid(pid, &status, WNOHANG) != 0) return;
    kill(pid, SIGTERM);
    for (i = 0; i < 50; ++i) {
        if (waitpid(pid, &status, WNOHANG) != 0) return;
        usleep(10000);
    }
    kill(pid, SIGKILL);
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
}
/* Starts the renderer with `channel` as its transport; returns its PID or -1.
 * HmiMain is multithreaded and QNX 6.3 fork() then fails with ENOSYS, so the CIC
 * build uses spawn(): the child gets /dev/null as 0..2 and the transport as 3. */
static pid_t launch_renderer(const char *dir, int channel)
{
    char executable[1200], number[32], parent[32];
    pid_t pid;
    snprintf(executable, sizeof executable, "%s/renderer", dir);
    snprintf(parent, sizeof parent, "%ld", (long)getpid());
#ifdef __QNXNTO__
    {
        char *argv[5];
        int map[4], null = open("/dev/null", O_RDWR);
        if (null < 0) return -1;
        map[0] = map[1] = map[2] = null; map[3] = channel;
        argv[0] = executable; argv[1] = "3"; argv[2] = parent; argv[3] = (char *)dir; argv[4] = 0;
        pid = spawn(executable, 4, map, 0, argv, 0);
        close(null);
    }
#else
    snprintf(number, sizeof number, "%d", channel);
    pid = fork();
    if (pid == 0) {
        long limit = sysconf(_SC_OPEN_MAX); int i;
        if (limit < 0) limit = 1024;
        for (i = 3; i < limit; ++i) if (i != channel) close(i);
        execl(executable, executable, number, parent, dir, (char *)0);
        _exit(127);
    }
#endif
    (void)number;
    return pid;
}
static void worker_error(struct State *state, const char *text)
{
    pthread_mutex_lock(&state->lock);
    snprintf(state->status, sizeof state->status, "%s", text);
    if (!state->stop) state->host->request_leave_fullscreen(state->host->ctx);
    pthread_mutex_unlock(&state->lock);
}
static void *worker(void *unused)
{
    pid_t pid = -1;
    int fd = -1, ready = 0, previous = -1, status;
    unsigned observed_epoch = 0;
    struct State *state = (struct State *)unused;
    for (;;) {
        int stop, launch, visible;
        unsigned epoch;
        CfwMessage msg;
        pthread_mutex_lock(&state->lock);
        stop = state->stop; launch = state->launch; visible = state->visible; epoch = state->focus_epoch;
        state->launch = 0;
        pthread_mutex_unlock(&state->lock);
        if (stop) break;
        if (launch && pid <= 0) {
            int pair[2];
            if (socketpair(AF_UNIX, SOCK_DGRAM, 0, pair) == 0) {
                fcntl(pair[0], F_SETFD, FD_CLOEXEC);
                pid = launch_renderer(state->dir, pair[1]);
                close(pair[1]);
                if (pid > 0) {
                    fd = pair[0]; fcntl(fd, F_SETFL, O_NONBLOCK);
                    ready = 0; previous = -1;
                } else {
                    close(pair[0]); worker_error(state, "Renderer could not start; retry");
                }
            } else worker_error(state, "Renderer transport unavailable; retry");
        }
        if (pid > 0) {
            while (recv(fd, &msg, sizeof msg, 0) == sizeof msg) {
                if (msg.kind == CFW_MSG_READY) ready = 1;
                if (msg.kind == CFW_MSG_EXIT) {
                    pthread_mutex_lock(&state->lock);
                    if (!state->stop && state->host->request_leave_fullscreen)
                        state->host->request_leave_fullscreen(state->host->ctx);
                    state->visible = 0;
                    pthread_mutex_unlock(&state->lock);
                }
            }
            /* Even a hide/show between polls must release the old overlay. */
            if (ready && epoch != observed_epoch) {
                if (previous == 1) {
                    memset(&msg, 0, sizeof msg); msg.kind = CFW_MSG_VISIBLE;
                    if (send(fd, &msg, sizeof msg, 0) != sizeof msg) { usleep(10000); continue; }
                    previous = 0;
                }
                observed_epoch = epoch;
            }
            if (ready && visible != previous) {
                memset(&msg, 0, sizeof msg); msg.kind = CFW_MSG_VISIBLE; msg.visible = visible;
                if (send(fd, &msg, sizeof msg, 0) == sizeof msg) previous = visible;
            }
            if (ready && previous == visible) {
                pthread_mutex_lock(&state->lock);
                if (state->count) {
                    msg = state->queue[state->head];
                    if (send(fd, &msg, sizeof msg, 0) == sizeof msg) {
                        state->head = (state->head + 1) % QUEUE_SIZE; --state->count;
                    }
                }
                pthread_mutex_unlock(&state->lock);
            }
            if (waitpid(pid, &status, WNOHANG) == pid) {
                close(fd); fd = -1; pid = -1; ready = 0;
                pthread_mutex_lock(&state->lock);
                state->head = state->count = 0;
                if (WIFEXITED(status) && WEXITSTATUS(status))
                    snprintf(state->status, sizeof state->status, "%s", "Update CFW: UI/LVGL unavailable or incompatible");
                else if (WIFSIGNALED(status))
                    snprintf(state->status, sizeof state->status, "%s", "Renderer failed; restart plugin or inspect CFW logs");
                if (!state->stop && state->host->request_leave_fullscreen)
                    state->host->request_leave_fullscreen(state->host->ctx);
                pthread_mutex_unlock(&state->lock);
            }
        }
        usleep(10000);
    }
    if (fd >= 0) close(fd);
    terminate_child(pid);
    pthread_mutex_destroy(&state->lock); free(state);
    return 0;
}
static int init(const CicFwHostV1 *host, void **self)
{
    struct State *state;
    unsigned required = CICFW_HOST_CAP_KEY | CICFW_HOST_CAP_VISIBILITY;
    if (!host || host->abi_major != CICFW_MODULE_ABI_MAJOR ||
        host->struct_size < offsetof(CicFwHostV1, request_leave_fullscreen) + sizeof(host->request_leave_fullscreen) ||
        (host->capabilities & required) != required || !host->request_leave_fullscreen || !host->enter_fullscreen ||
        !host->dir || strlen(host->dir) >= 1024) return -1;
    state = (struct State *)calloc(1, sizeof *state);
    if (!state) return -1;
    state->host = host; strcpy(state->dir, host->dir);
    if (pthread_mutex_init(&state->lock, 0)) { free(state); return -1; }
    if (pthread_create(&state->thread, 0, worker, state)) {
        pthread_mutex_destroy(&state->lock); free(state); return -1;
    }
    pthread_detach(state->thread);
    *self = state; return 0;
}
static void shutdown_module(void *self)
{
    struct State *state = (struct State *)self;
    pthread_mutex_lock(&state->lock); state->stop = 1; state->host = 0; pthread_mutex_unlock(&state->lock);
    /* Worker owns its storage and reaping; shutdown only revokes the host lease. */
}
static int rows(void *self, char result[][CICFW_ROW_MAX], int max)
{
    struct State *state = (struct State *)self;
    if (max < 1) return 0;
    pthread_mutex_lock(&state->lock);
    if (state->status[0]) snprintf(result[0], CICFW_ROW_MAX, "%s", state->status);
    else snprintf(result[0], CICFW_ROW_MAX, "Open %s", "@PLUGIN_NAME@");
    pthread_mutex_unlock(&state->lock); return 1;
}
static int select_row(void *self, int row)
{
    struct State *state = (struct State *)self;
    if (row != 0) return CICFW_SEL_STAY;
    pthread_mutex_lock(&state->lock); state->launch = 1; state->visible = 1; state->status[0] = 0; pthread_mutex_unlock(&state->lock);
    state->host->enter_fullscreen(state->host->ctx);
    return CICFW_SEL_STAY;
}
static int32_t event(void *self, uint32_t kind, uint32_t id, const void *parcel)
{
    struct State *state = (struct State *)self;
    if (kind == CICFW_MOD_EV_VISIBILITY) {
        pthread_mutex_lock(&state->lock);
        state->visible = id != 0;
        /* Inputs from an old focus must never execute when focus returns. */
        if (!id) { state->head = state->count = 0; ++state->focus_epoch; }
        pthread_mutex_unlock(&state->lock); return 1;
    }
    if (kind == CICFW_MOD_EV_KEY && parcel) {
        const CicFwKeyEventV1 *key = (const CicFwKeyEventV1 *)parcel;
        if (key->struct_size < sizeof *key || !key->pressed) return 1;
        pthread_mutex_lock(&state->lock);
        if (state->visible) {
            CfwMessage *msg;
            /* Bounded nonblocking queue. BACK replaces queued navigation on overflow. */
            if (state->count == QUEUE_SIZE && key->key == CICFW_KEY_BACK) state->head = state->count = 0;
            if (state->count < QUEUE_SIZE) {
                msg = &state->queue[(state->head + state->count) % QUEUE_SIZE];
                memset(msg, 0, sizeof *msg); msg->kind = CFW_MSG_KEY; msg->key = *key;
                if (msg->key.steps > 32) msg->key.steps = 32;
                ++state->count;
            }
        }
        pthread_mutex_unlock(&state->lock); return 1;
    }
    return 0;
}
static const CicFwModuleV1 module = {CICFW_MODULE_ABI_MAJOR, sizeof(CicFwModuleV1), init, shutdown_module, rows, select_row, event};
const CicFwModuleV1 *cicfw_module_query(void) { return &module; }
