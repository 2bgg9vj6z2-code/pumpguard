/* PumpGuard core: portable (no QNX dependency) safety state machine + latency stats.
 * Builds on any POSIX host (unit-tested) and on QNX 8.0 (used by pumpd). */
#ifndef PUMPCORE_H
#define PUMPCORE_H
#include <stdint.h>

#define PG_MAX_RATE_MLH   999u      /* hard ceiling, mL/h */
#define PG_HIST_BUCKETS   32        /* 10 us wide buckets, last = overflow */
#define PG_BUCKET_NS      10000u

typedef enum { PG_IDLE = 0, PG_RUNNING, PG_ALARM } pg_state_t;
typedef enum { PG_ALARM_NONE = 0, PG_ALARM_OCCLUSION, PG_ALARM_DEADLINE, PG_ALARM_OVERRATE } pg_alarm_t;

typedef struct {
    pg_state_t  state;
    pg_alarm_t  alarm;
    uint32_t    rate_mlh;           /* commanded rate */
    uint32_t    max_rate_mlh;       /* configured limit (<= PG_MAX_RATE_MLH) */
    uint32_t    pressure_kpa;       /* last sensor sample */
    uint32_t    occl_limit_kpa;     /* occlusion threshold */
    uint32_t    occl_ticks_needed;  /* consecutive ticks above limit */
    uint32_t    occl_ticks;
    uint64_t    deadline_ns;        /* control tick must finish within this */
    uint64_t    ticks;
    uint64_t    deadline_misses;
    /* timer-jitter statistics (actual period - nominal period), |abs| in ns */
    uint64_t    jitter_max_ns;
    uint64_t    jitter_sum_ns;
    uint64_t    hist[PG_HIST_BUCKETS];
    uint64_t    last_tick_ns;
    uint64_t    period_ns;
} pg_t;

void        pg_init(pg_t *p, uint64_t period_ns, uint64_t deadline_ns);
int         pg_set_rate(pg_t *p, uint32_t mlh);      /* 0 ok, -1 rejected */
int         pg_start(pg_t *p);
void        pg_stop(pg_t *p);
void        pg_clear_alarm(pg_t *p);
void        pg_sample_pressure(pg_t *p, uint32_t kpa);
/* Called once per control tick. now_ns = time the tick fired, done_ns = time
 * control work finished (used for deadline accounting). */
void        pg_tick(pg_t *p, uint64_t now_ns, uint64_t done_ns);
uint64_t    pg_jitter_percentile_ns(const pg_t *p, unsigned pct); /* upper bucket bound */
const char *pg_state_str(pg_state_t s);
const char *pg_alarm_str(pg_alarm_t a);
#endif
