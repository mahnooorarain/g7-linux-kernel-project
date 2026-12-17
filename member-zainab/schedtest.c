#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sched.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>

#define N 4

struct result { int id, nice, prio; double cpu; long vcsw, ivcsw; };

static double now_s(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

int main(int argc, char **argv)
{
    char mode = argc > 1 ? argv[1][0] : 'A';
    int secs = argc > 2 ? atoi(argv[2]) : 5;
    int nice_v[N] = {0, 5, 10, 15};
    int prio[N] = {20, 20, 20, 20};
    int policy = SCHED_RR;

    if (mode == 'B') { int p[N] = {10, 20, 30, 40}; for (int i = 0; i < N; i++) prio[i] = p[i]; }
    if (mode == 'C') { policy = SCHED_OTHER; for (int i = 0; i < N; i++) prio[i] = 0; }

    /* Purpose: pin everything to CPU 0 so processes really compete */
    cpu_set_t set; CPU_ZERO(&set); CPU_SET(0, &set);
    sched_setaffinity(0, sizeof(set), &set);

    /* Purpose: shared deadline so every child stops at the same moment */
    double *deadline = mmap(NULL, sizeof(double), PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int go[2], res[2];
    pipe(go); pipe(res);

    for (int i = 0; i < N; i++) {
        if (fork() == 0) {
            close(go[1]); close(res[0]);
            setpriority(PRIO_PROCESS, 0, nice_v[i]);
            struct sched_param sp = { .sched_priority = prio[i] };
            if (sched_setscheduler(0, policy, &sp) == -1) { perror("sched_setscheduler"); _exit(1); }

            char c;
            read(go[0], &c, 1);              /* wait for the start signal */

            volatile unsigned long cnt = 0;
            while (now_s() < *deadline) cnt++;   /* CPU-bound work */

            struct rusage u; getrusage(RUSAGE_SELF, &u);
            struct result r = { i + 1, nice_v[i], prio[i],
                u.ru_utime.tv_sec + u.ru_utime.tv_usec / 1e6 +
                u.ru_stime.tv_sec + u.ru_stime.tv_usec / 1e6,
                u.ru_nvcsw, u.ru_nivcsw };
            write(res[1], &r, sizeof(r));
            _exit(0);
        }
    }

    close(go[0]); close(res[1]);
    *deadline = now_s() + secs;
    close(go[1]);                            /* start signal for all children */

    struct result rs[N]; double total = 0; long tot_iv = 0;
    for (int i = 0; i < N; i++) {
        struct result r;
        read(res[0], &r, sizeof(r));
        rs[r.id - 1] = r;
        total += r.cpu; tot_iv += r.ivcsw;
    }
    while (wait(NULL) > 0);

    printf("\n--- MODE %c | %s | %d s | timeslice %s ms ---\n", mode,
           policy == SCHED_RR ? "SCHED_RR" : "SCHED_OTHER", secs,
           "(see /proc/sys/kernel/sched_rr_timeslice_ms)");
    for (int i = 0; i < N; i++)
        printf("P%d | nice %2d | prio %2d | CPU %.3f s | share %6.2f%% | vcsw %ld | ivcsw %ld\n",
               rs[i].id, rs[i].nice, rs[i].prio, rs[i].cpu,
               total > 0 ? rs[i].cpu / total * 100 : 0, rs[i].vcsw, rs[i].ivcsw);
    printf("Total CPU %.3f s | total involuntary switches %ld\n", total, tot_iv);
    return 0;
}
