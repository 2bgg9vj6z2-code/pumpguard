#include "pumpcore.h"
#include <string.h>

void pg_init(pg_t *p, uint64_t period_ns, uint64_t deadline_ns)
{
    memset(p, 0, sizeof *p);
    p->state = PG_IDLE;
    p->period_ns = period_ns;
    p->deadline_ns = deadline_ns;
    p->max_rate_mlh = 500;
    p->occl_limit_kpa = 150;
    p->occl_ticks_needed = 5;
}

int pg_set_rate(pg_t *p, uint32_t mlh)
{
    if (mlh > p->max_rate_mlh || mlh > PG_MAX_RATE_MLH) {
        p->state = PG_ALARM;
        p->alarm = PG_ALARM_OVERRATE;
        p->rate_mlh = 0;
        return -1;
    }
    if (p->state == PG_ALARM) return -1;      /* must clear alarm first */
    p->rate_mlh = mlh;
    return 0;
}

int pg_start(pg_t *p)
{
    if (p->state == PG_ALARM || p->rate_mlh == 0) return -1;
    p->state = PG_RUNNING;
    return 0;
}

void pg_stop(pg_t *p) { if (p->state == PG_RUNNING) p->state = PG_IDLE; }

void pg_clear_alarm(pg_t *p)
{
    if (p->state == PG_ALARM) { p->state = PG_IDLE; p->alarm = PG_ALARM_NONE; p->occl_ticks = 0; }
}

void pg_sample_pressure(pg_t *p, uint32_t kpa) { p->pressure_kpa = kpa; }

static void raise_alarm(pg_t *p, pg_alarm_t a)
{
    p->state = PG_ALARM;
    p->alarm = a;
    p->rate_mlh = 0;       /* fail safe: stop delivery */
}

void pg_tick(pg_t *p, uint64_t now_ns, uint64_t done_ns)
{
    p->ticks++;
    if (p->last_tick_ns) {
        uint64_t actual = now_ns - p->last_tick_ns;
        uint64_t j = actual > p->period_ns ? actual - p->period_ns : p->period_ns - actual;
        if (j > p->jitter_max_ns) p->jitter_max_ns = j;
        p->jitter_sum_ns += j;
        uint64_t b = j / PG_BUCKET_NS;
        if (b >= PG_HIST_BUCKETS) b = PG_HIST_BUCKETS - 1;
        p->hist[b]++;
    }
    p->last_tick_ns = now_ns;

    if (done_ns - now_ns > p->deadline_ns) {
        p->deadline_misses++;
        if (p->state == PG_RUNNING) raise_alarm(p, PG_ALARM_DEADLINE);
    }
    if (p->state != PG_RUNNING) { p->occl_ticks = 0; return; }

    if (p->pressure_kpa > p->occl_limit_kpa) {
        if (++p->occl_ticks >= p->occl_ticks_needed) raise_alarm(p, PG_ALARM_OCCLUSION);
    } else {
        p->occl_ticks = 0;
    }
}

uint64_t pg_jitter_percentile_ns(const pg_t *p, unsigned pct)
{
    uint64_t total = 0, acc = 0;
    for (int i = 0; i < PG_HIST_BUCKETS; i++) total += p->hist[i];
    if (!total) return 0;
    uint64_t target = (total * pct + 99) / 100;
    for (int i = 0; i < PG_HIST_BUCKETS; i++) {
        acc += p->hist[i];
        if (acc >= target) return (uint64_t)(i + 1) * PG_BUCKET_NS;
    }
    return (uint64_t)PG_HIST_BUCKETS * PG_BUCKET_NS;
}

const char *pg_state_str(pg_state_t s)
{ return s == PG_IDLE ? "IDLE" : s == PG_RUNNING ? "RUNNING" : "ALARM"; }

const char *pg_alarm_str(pg_alarm_t a)
{
    switch (a) {
    case PG_ALARM_OCCLUSION: return "OCCLUSION";
    case PG_ALARM_DEADLINE:  return "DEADLINE";
    case PG_ALARM_OVERRATE:  return "OVERRATE";
    default: return "NONE";
    }
}
