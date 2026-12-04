/*
 * pumpd - PumpGuard daemon for QNX SDP 8.0.
 *
 * QNX-specific mechanisms used (these are the files reviewers should look at):
 *   - Resource manager  : /dev/pump  (dispatch_create, resmgr_attach, iofunc_*)
 *   - Native IPC        : timer expiry delivered as a *pulse* on a private channel
 *                         (ChannelCreate / ConnectAttach / SIGEV_PULSE_INIT / MsgReceive)
 *   - Real-time sched   : control thread runs SCHED_FIFO, higher priority than the
 *                         resource-manager thread, so client I/O can never delay a tick
 *
 * STATUS: written against the documented QNX 8.0 APIs but NOT yet compiled on a real
 * QNX SDP 8.0 toolchain (no licence/SDP available when scaffolded). See docs/STATUS.md.
 */
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/siginfo.h>

#include "../core/pumpcore.h"

#define PERIOD_NS    1000000ull   /* 1 ms control loop */
#define DEADLINE_NS   200000ull   /* tick work must finish inside 200 us */
#define CTRL_PRIO     60
#define PULSE_TICK    (_PULSE_CODE_MINAVAIL + 1)
#define STATUS_MAX    1024

static pg_t pg;
static pthread_mutex_t pg_lock = PTHREAD_MUTEX_INITIALIZER;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/* ---------------- real-time control thread ---------------- */
static void *control_thread(void *arg)
{
    (void)arg;
    struct sched_param sp = { .sched_priority = CTRL_PRIO };
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);

    int chid = ChannelCreate(0);
    if (chid == -1) { perror("ChannelCreate"); return NULL; }
    int coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);
    if (coid == -1) { perror("ConnectAttach"); return NULL; }

    struct sigevent ev;
    SIGEV_PULSE_INIT(&ev, coid, SIGEV_PULSE_PRIO_INHERIT, PULSE_TICK, 0);
    timer_t tid;
    if (timer_create(CLOCK_MONOTONIC, &ev, &tid) == -1) { perror("timer_create"); return NULL; }
    struct itimerspec its = {
        .it_value    = { 0, PERIOD_NS },
        .it_interval = { 0, PERIOD_NS },
    };
    timer_settime(tid, 0, &its, NULL);

    struct _pulse pulse;
    for (;;) {
        int rcvid = MsgReceive(chid, &pulse, sizeof pulse, NULL);
        if (rcvid != 0 || pulse.code != PULSE_TICK) continue;   /* pulses return rcvid 0 */
        uint64_t t0 = now_ns();
        pthread_mutex_lock(&pg_lock);
        pg_tick(&pg, t0, now_ns());
        pthread_mutex_unlock(&pg_lock);
    }
    return NULL;
}

/* ---------------- resource manager: /dev/pump ---------------- */
static int format_status(char *buf, size_t n)
{
    pthread_mutex_lock(&pg_lock);
    int len = snprintf(buf, n,
        "state=%s alarm=%s rate_mlh=%u pressure_kpa=%u ticks=%llu misses=%llu "
        "jitter_p50_ns=%llu jitter_p99_ns=%llu jitter_max_ns=%llu\nhist=",
        pg_state_str(pg.state), pg_alarm_str(pg.alarm), pg.rate_mlh, pg.pressure_kpa,
        (unsigned long long)pg.ticks, (unsigned long long)pg.deadline_misses,
        (unsigned long long)pg_jitter_percentile_ns(&pg, 50),
        (unsigned long long)pg_jitter_percentile_ns(&pg, 99),
        (unsigned long long)pg.jitter_max_ns);
    for (int i = 0; i < PG_HIST_BUCKETS && len > 0 && (size_t)len < n; i++)
        len += snprintf(buf + len, n - (size_t)len, "%s%llu", i ? "," : "", (unsigned long long)pg.hist[i]);
    if (len > 0 && (size_t)len < n - 1) { buf[len++] = '\n'; buf[len] = 0; }
    pthread_mutex_unlock(&pg_lock);
    return len;
}

static int io_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int status = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (status != EOK) return status;
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) return ENOSYS;

    char text[STATUS_MAX];
    int len = format_status(text, sizeof text);
    if (len < 0) len = 0;
    if ((size_t)len >= sizeof text) len = (int)sizeof text - 1;

    int off = (int)ocb->offset;
    int nbytes = off >= len ? 0 : len - off;
    if ((int)msg->i.nbytes < nbytes) nbytes = (int)msg->i.nbytes;

    _IO_SET_READ_NBYTES(ctp, nbytes);
    if (nbytes > 0) {
        resmgr_msgwrite(ctp, text + off, (size_t)nbytes, 0);
        ocb->offset += nbytes;
    }
    if (msg->i.nbytes > 0) ocb->attr->flags |= IOFUNC_ATTR_ATIME;
    return _RESMGR_NPARTS(0);
}

static void handle_command(char *cmd)
{
    unsigned v;
    pthread_mutex_lock(&pg_lock);
    if (sscanf(cmd, "rate %u", &v) == 1)          pg_set_rate(&pg, v);
    else if (!strncmp(cmd, "start", 5))           pg_start(&pg);
    else if (!strncmp(cmd, "stop", 4))            pg_stop(&pg);
    else if (!strncmp(cmd, "clear", 5))           pg_clear_alarm(&pg);
    else if (sscanf(cmd, "pressure %u", &v) == 1) pg_sample_pressure(&pg, v);  /* simulated sensor input */
    pthread_mutex_unlock(&pg_lock);
}

static int io_write(resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb)
{
    int status = iofunc_write_verify(ctp, msg, ocb, NULL);
    if (status != EOK) return status;
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) return ENOSYS;

    char buf[128];
    size_t n = msg->i.nbytes < sizeof buf - 1 ? msg->i.nbytes : sizeof buf - 1;
    if (resmgr_msgread(ctp, buf, n, sizeof(msg->i)) == -1) return errno;
    buf[n] = 0;
    handle_command(buf);

    _IO_SET_WRITE_NBYTES(ctp, msg->i.nbytes);
    if (msg->i.nbytes > 0) ocb->attr->flags |= IOFUNC_ATTR_MTIME | IOFUNC_ATTR_CTIME;
    return _RESMGR_NPARTS(0);
}

int main(void)
{
    pg_init(&pg, PERIOD_NS, DEADLINE_NS);

    pthread_t th;
    if (pthread_create(&th, NULL, control_thread, NULL) != 0) { perror("pthread_create"); return EXIT_FAILURE; }

    dispatch_t *dpp = dispatch_create();
    if (!dpp) { perror("dispatch_create"); return EXIT_FAILURE; }

    resmgr_attr_t rattr;
    memset(&rattr, 0, sizeof rattr);
    rattr.nparts_max = 1;
    rattr.msg_max_size = 2048;

    resmgr_connect_funcs_t connect_funcs;
    resmgr_io_funcs_t io_funcs;
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs, _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read  = io_read;
    io_funcs.write = io_write;

    iofunc_attr_t attr;
    iofunc_attr_init(&attr, S_IFCHR | 0666, NULL, NULL);

    if (resmgr_attach(dpp, &rattr, "/dev/pump", _FTYPE_ANY, 0, &connect_funcs, &io_funcs, &attr) == -1) {
        perror("resmgr_attach");
        return EXIT_FAILURE;
    }

    dispatch_context_t *ctp = dispatch_context_alloc(dpp);
    for (;;) {
        ctp = dispatch_block(ctp);
        if (!ctp) { perror("dispatch_block"); return EXIT_FAILURE; }
        dispatch_handler(ctp);
    }
}
