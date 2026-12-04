#include "../core/pumpcore.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    pg_t p; pg_init(&p, 1000000, 200000);
    assert(pg_start(&p) == -1);                    /* no rate yet */
    assert(pg_set_rate(&p, 100) == 0 && pg_start(&p) == 0);
    assert(p.state == PG_RUNNING);
    /* normal ticks */
    uint64_t t = 1000000;
    for (int i = 0; i < 100; i++, t += 1000000) pg_tick(&p, t, t + 50000);
    assert(p.state == PG_RUNNING && p.deadline_misses == 0 && p.jitter_max_ns == 0);
    /* occlusion needs 5 consecutive high-pressure ticks */
    pg_sample_pressure(&p, 200);
    for (int i = 0; i < 4; i++, t += 1000000) pg_tick(&p, t, t + 1000);
    assert(p.state == PG_RUNNING);
    pg_sample_pressure(&p, 10); pg_tick(&p, t, t + 1000); t += 1000000;   /* resets counter */
    pg_sample_pressure(&p, 200);
    for (int i = 0; i < 5; i++, t += 1000000) pg_tick(&p, t, t + 1000);
    assert(p.state == PG_ALARM && p.alarm == PG_ALARM_OCCLUSION && p.rate_mlh == 0);
    assert(pg_start(&p) == -1);
    pg_clear_alarm(&p); assert(p.state == PG_IDLE);
    /* over-rate command trips alarm */
    assert(pg_set_rate(&p, 900) == -1 && p.alarm == PG_ALARM_OVERRATE);
    pg_clear_alarm(&p);
    /* deadline miss while running */
    pg_sample_pressure(&p, 0);
    assert(pg_set_rate(&p, 50) == 0 && pg_start(&p) == 0);
    pg_tick(&p, t, t + 500000);
    assert(p.state == PG_ALARM && p.alarm == PG_ALARM_DEADLINE && p.deadline_misses == 1);
    /* jitter stats */
    pg_init(&p, 1000000, 200000);
    pg_tick(&p, 1000000, 1000001);
    pg_tick(&p, 2025000, 2025001);                 /* 25 us late -> bucket 2 */
    assert(p.jitter_max_ns == 25000);
    assert(pg_jitter_percentile_ns(&p, 99) == 30000);
    puts("core tests passed");
    return 0;
}
