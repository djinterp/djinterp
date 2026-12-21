/*******************************************************************************
* djinterp [wasm]                                                  probe_clock.c
*
* The clocks, through the host's d_host_clock. With a clock (main): time()
* is past 2026-01-01, clock_gettime's real time agrees with it, the
* monotonic clock does not go back, and clock() starts at 0 and does not go
* back. Without one (the export d_probe_clock_none, for a host whose clock
* answers -1): time() and clock() give -1, and clock_gettime and
* timespec_get fail, with ENOSYS. A line per check, then 0 when all held.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/probe_clock.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <errno.h>  // errno, ENOSYS
#include <stdio.h>  // printf
#include <time.h>   // the clocks


static int g_failed = 0;

/**
 * @brief Prints one check's result, and counts it if it failed.
 *
 * @param[in] _what  what was checked.
 * @param[in] _held  nonzero when it held.
 */
static
void
d_probe_clock_check(
    const char* _what,
    int         _held
)
{
    printf("%s %s\n",
           _held ? "held:  " : "FAILED:",
           _what);
    g_failed += _held ? 0 : 1;

    return;
}

int
main(void)
{
    struct timespec real;
    struct timespec first;
    struct timespec second;
    const time_t    now   = time(NULL);
    const clock_t   start = clock();

    d_probe_clock_check("time() is past 2026-01-01",
                        now > 1767225600);
    d_probe_clock_check("clock_gettime(CLOCK_REALTIME) agrees with time()",
                        (clock_gettime(CLOCK_REALTIME,
                                       &real) == 0)  &&
                        (real.tv_sec - now >= 0)     &&
                        (real.tv_sec - now <= 1)     &&
                        (real.tv_nsec >= 0)          &&
                        (real.tv_nsec < 1000000000L));
    d_probe_clock_check("CLOCK_MONOTONIC does not go back",
                        (clock_gettime(CLOCK_MONOTONIC,
                                       &first) == 0)   &&
                        (clock_gettime(CLOCK_MONOTONIC,
                                       &second) == 0)  &&
                        ( (second.tv_sec > first.tv_sec) ||
                          ( (second.tv_sec == first.tv_sec) &&
                            (second.tv_nsec >= first.tv_nsec) ) ));
    d_probe_clock_check("clock() starts at 0 and does not go back",
                        (start == 0) && (clock() >= start));
    d_probe_clock_check("timespec_get(TIME_UTC) gives TIME_UTC",
                        timespec_get(&real,
                                     TIME_UTC) == TIME_UTC);
    d_probe_clock_check("another clock is refused, EINVAL",
                        (clock_gettime(7,
                                       &real) == -1) && (errno == EINVAL));

    return g_failed;
}

__attribute__((export_name("d_probe_clock_none"))) int
d_probe_clock_none(void)
{
    struct timespec ts;

    errno = 0;
    d_probe_clock_check("time() gives -1, ENOSYS",
                        (time(NULL) == (time_t)-1) && (errno == ENOSYS));
    errno = 0;
    d_probe_clock_check("clock() gives -1, ENOSYS",
                        (clock() == (clock_t)-1) && (errno == ENOSYS));
    errno = 0;
    d_probe_clock_check("clock_gettime fails, ENOSYS",
                        (clock_gettime(CLOCK_MONOTONIC,
                                       &ts) == -1) &&
                        (errno == ENOSYS));
    d_probe_clock_check("timespec_get gives 0",
                        timespec_get(&ts,
                                     TIME_UTC) == 0);

    return g_failed;
}
