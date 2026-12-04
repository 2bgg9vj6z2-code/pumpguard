/* jitter_probe - measures periodic wake-up jitter. Portable POSIX: the same source
 * runs on QNX 8.0 (target) and Linux (baseline), so results are directly comparable.
 *   jitter_probe [-p period_us] [-n samples] [-l busy_threads] [-r rt_prio] > out.csv
 * Output CSV: sample,latency_ns   (latency = actual wake time - intended wake time) */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static volatile int stop_load;
static void *burn(void *a) { (void)a; volatile unsigned long x = 0; while (!stop_load) x++; return NULL; }

static void add_ns(struct timespec *t, long ns)
{
    t->tv_nsec += ns;
    while (t->tv_nsec >= 1000000000L) { t->tv_nsec -= 1000000000L; t->tv_sec++; }
}

int main(int argc, char **argv)
{
    long period_us = 1000, n = 10000; int load = 0, prio = 50, c;
    while ((c = getopt(argc, argv, "p:n:l:r:")) != -1) {
        if (c == 'p') period_us = atol(optarg);
        else if (c == 'n') n = atol(optarg);
        else if (c == 'l') load = atoi(optarg);
        else if (c == 'r') prio = atoi(optarg);
    }
    pthread_t th[64];
    if (load > 64) load = 64;
    for (int i = 0; i < load; i++) pthread_create(&th[i], NULL, burn, NULL);

    struct sched_param sp = { .sched_priority = prio };
    if (prio > 0 && sched_setscheduler(0, SCHED_FIFO, &sp) != 0)
        perror("sched_setscheduler (continuing with default policy)");

    long *lat = malloc(sizeof(long) * (size_t)n);
    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (long i = 0; i < n; i++) {
        add_ns(&next, period_us * 1000L);
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        lat[i] = (now.tv_sec - next.tv_sec) * 1000000000L + (now.tv_nsec - next.tv_nsec);
    }
    stop_load = 1;
    for (int i = 0; i < load; i++) pthread_join(th[i], NULL);
    puts("sample,latency_ns");
    for (long i = 0; i < n; i++) printf("%ld,%ld\n", i, lat[i]);
    free(lat);
    return 0;
}
