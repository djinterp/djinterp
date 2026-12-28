/*******************************************************************************
* djinterp [test]                                                   wrap_tests.c
*
* test_wrap.c's wrappers of the C library's time calls, in a program whose
* link wraps them (dtest_wrap_libc): with a test's clock on, clock_gettime,
* gettimeofday, time and timespec_get read it, and nanosleep,
* clock_nanosleep, usleep and sleep move it and return at once; with none,
* each is the C library's, and its sources see D_TEST_WRAPPED_TIME 1
* (test_wrap.h). Registered tests, run by djinterp_c_test_main's main, on an
* ELF system with POSIX, where the wrap is.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/wrap/wrap_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#define D_TEST_MODULE wrap
// std
#include <sys/time.h>  // gettimeofday
#include <time.h>      // clock_gettime, nanosleep, time
#include <unistd.h>    // sleep, usleep
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST
#include "../../../../../../inc/djinterp/modules/test/c/test_wrap.h"   // D_TEST_WRAPPED_TIME


// usleep is not POSIX 2008's: glibc declares it for _DEFAULT_SOURCE, which a
// strict level leaves out
int
usleep(
    unsigned int _usec
);

/*
d_internal_tests_wrap_ns
  A reading in nanoseconds.
*/
static int64_t
d_internal_tests_wrap_ns(
    clockid_t _clock_id
)
{
    struct timespec ts = {0};

    (void)clock_gettime(_clock_id,
                        &ts);

    return ((int64_t)ts.tv_sec * 1000000000) + (int64_t)ts.tv_nsec;
}

D_TEST(time, reads, "clock_gettime, gettimeofday and time read the clock")
{
    struct timeval tv    = {0};
    int64_t        first = 0;

    D_TEST_REQUIRE(d_test_clock_begin());
    first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) == first);
    D_TEST_REQUIRE(d_test_clock_advance_ms(2500));
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first ==
                  (int64_t)2500000000);

    // the calendar
    D_TEST_REQUIRE(d_test_clock_set_wall_ns((int64_t)1000000 * 1000000000 +
                                            500000000));
    D_TEST_EXPECT(time(NULL) == (time_t)1000000);
    D_TEST_EXPECT(gettimeofday(&tv,
                               NULL) == 0);
    D_TEST_EXPECT( (tv.tv_sec == 1000000) &&
                   (tv.tv_usec == 500000) );
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_REALTIME) ==
                  (int64_t)1000000 * 1000000000 + 500000000);
    d_test_clock_end();

    return true;
}

D_TEST(time, sleeps, "the C library's sleeps move the clock, at once")
{
    const struct timespec hour  = { 3600, 0 };
    int64_t               real  = 0;
    int64_t               first = 0;
    struct timespec       to    = {0};

    D_TEST_REQUIRE(d_test_clock_begin());
    real  = d_test_clock_real_ns();
    first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);
    D_TEST_EXPECT(nanosleep(&hour,
                            NULL) == 0);
    D_TEST_EXPECT(sleep(60u) == 0u);
    D_TEST_EXPECT(usleep(250000u) == 0);
    D_TEST_EXPECT(clock_nanosleep(CLOCK_MONOTONIC,
                                  0,
                                  &hour,
                                  NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first ==
                  (int64_t)7260250000000);

    // to a time ahead: the clock moves to it; to one passed, not at all
    to.tv_sec  = (time_t)((first / 1000000000) + 10000);
    to.tv_nsec = 0;
    D_TEST_EXPECT(clock_nanosleep(CLOCK_MONOTONIC,
                                  TIMER_ABSTIME,
                                  &to,
                                  NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) ==
                  (int64_t)to.tv_sec * 1000000000);
    D_TEST_EXPECT(clock_nanosleep(CLOCK_MONOTONIC,
                                  TIMER_ABSTIME,
                                  &to,
                                  NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) ==
                  (int64_t)to.tv_sec * 1000000000);
    D_TEST_EXPECT(d_test_clock_sleeps() == 5u);

    // none of it in real time
    D_TEST_EXPECT(d_test_clock_real_ns() - real < 1000000000);
    d_test_clock_end();

    return true;
}

D_TEST(time, wrapped, "the program's sources are told the calls are wrapped")
{
    D_TEST_EXPECT(D_TEST_WRAPPED_TIME == 1);

    return true;
}

D_TEST(time, platform, "with no clock on, each call is the C library's")
{
    const struct timespec tick  = { 0, 2000000 };
    const int64_t         first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);

    D_TEST_REQUIRE(!d_test_clock_on());
    D_TEST_EXPECT(nanosleep(&tick,
                            NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first >=
                  2000000);
    D_TEST_EXPECT(time(NULL) > (time_t)(86400 * 365));

    return true;
}

D_TEST_TAGGED(time, tagged, "a test tagged clock reads it through the calls",
              D_TEST_CLOCK_TAG)
{
    const int64_t first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);

    D_TEST_REQUIRE(d_test_clock_on());
    D_TEST_EXPECT(sleep(5u) == 0u);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first ==
                  (int64_t)5000000000);

    return true;
}
