/*******************************************************************************
* djinterp [test]                                       test_suite_tests_clock.c
*
* test_clock.h, through test_suite.h's suite: a test's clock, frozen at the
* platform's reading, moved by the test and by the code's sleeps, which
* return at once; djinterp's clocks reading it (dtime's, d_clock_ns, the
* calendar); a step at each reading and a rate of real time; a tagged test's
* clock turned on as it starts and off as it ends; dtime's time sources, the
* thread's before the process's; and the flags.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_clock.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp
// djinterp
#include "../../../../../inc/djinterp/c/dtime.h"              // d_sleep_ms
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // d_clock_ns


// a nested run's tests
//------------------------------------------------------------------------------

// dj_internal_tests_clock_on
//   variable: whether the nested test found its clock on, and its reading's
// moves, for the checks after the run.
static D_TESTS_TEST_SUITE_PER_THREAD int     dj_internal_tests_clock_on = -1;
static D_TESTS_TEST_SUITE_PER_THREAD int64_t dj_internal_tests_clock_moved = 0;

static bool
d_internal_tests_clock_tagged(void)
{
    const int64_t before = d_monotonic_time_ns();

    dj_internal_tests_clock_on = (d_test_clock_on()) ? 1 : 0;
    (void)d_sleep_ms(60000u);
    dj_internal_tests_clock_moved = d_monotonic_time_ns() - before;

    return true;
}

static bool
d_internal_tests_clock_untagged(void)
{
    dj_internal_tests_clock_on = (d_test_clock_on()) ? 1 : 0;

    return true;
}

static const struct dj_test_case_spec dj_internal_tests_clock_rows[] =
{
    D_TEST_CASE_TAGS(d_internal_tests_clock_tagged,
                     "a test tagged clock sleeps a minute at once",
                     D_TEST_CLOCK_TAG),
    D_TEST_CASE(d_internal_tests_clock_untagged,
                "a test with no tag reads the platform's clock")
};

static const struct dj_test_block_spec dj_internal_tests_clock_blocks[] =
{
    { "b", "a tagged test and one not", dj_internal_tests_clock_rows,
      sizeof(dj_internal_tests_clock_rows) /
          sizeof(dj_internal_tests_clock_rows[0]),
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec dj_internal_tests_clock_module =
{
    "m", "a test's clock, by its tag", dj_internal_tests_clock_blocks, 1u,
    NULL, NULL, NULL
};

/*
d_internal_tests_clock_run
  Runs the nested module, its report to a file of this process's, which is
then removed.
*/
static int
d_internal_tests_clock_run(
    const char* _filter
)
{
    const struct dj_test_module_spec* modules[1] =
        { &dj_internal_tests_clock_module };
    char                              path[512]   = {0};
    char                              output[600] = {0};
    char*                             argv[4]     = {NULL};
    int                               argc        = 0;
    int                               code        = 0;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_clock.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = (char*)_filter;
    code         = d_test_run_modules(argc,
                                      argv,
                                      "clock",
                                      modules,
                                      1u);
    (void)remove(path);

    return code;
}

// a time source of the test's own
//------------------------------------------------------------------------------

static int
d_internal_tests_clock_fixed(
    void*            _context,
    clockid_t        _clock_id,
    struct timespec* _tp
)
{
    (void)_clock_id;
    _tp->tv_sec  = *(const time_t*)_context;
    _tp->tv_nsec = 0;

    return 0;
}

// the tests
//------------------------------------------------------------------------------

/*
d_tests_test_suite_clock_frozen
  A clock turned on and moved.
  Tests the following:
  - off at first: d_test_clock_on is false, and a move is refused
  - on, frozen: djinterp's clocks read the same time twice, d_clock_ns too
  - a move forward moves every reading by it; a move back is refused
  - a sleep returns at once, the clock moved by its length, counted
  - the calendar follows the moves, and may be set back
  - off again: the platform's clock
*/
bool
d_tests_test_suite_clock_frozen(void)
{
    int64_t         first = 0;
    int64_t         real  = 0;
    uint64_t        ticks = 0u;
    struct timespec wall  = {0};

    D_TEST_REQUIRE(!d_test_clock_on());
    D_TEST_EXPECT(!d_test_clock_advance_ns(1));

    // frozen
    D_TEST_REQUIRE(d_test_clock_begin());
    D_TEST_EXPECT(d_test_clock_on());
    first = d_monotonic_time_ns();
    ticks = d_clock_ns();
    D_TEST_EXPECT(d_monotonic_time_ns() == first);
    D_TEST_EXPECT(d_clock_ns() == ticks);
    D_TEST_EXPECT(d_test_clock_now_ns() == first);
    D_TEST_EXPECT(d_test_clock_readings() == 4u);

    // moved by the test
    D_TEST_EXPECT(d_test_clock_advance_ms(1500));
    D_TEST_EXPECT(d_monotonic_time_ns() - first == 1500000000);
    D_TEST_EXPECT(!d_test_clock_advance_ns(-1));
    D_TEST_EXPECT(d_monotonic_time_ns() - first == 1500000000);

    // a sleep, at once
    real = d_test_clock_real_ns();
    D_TEST_EXPECT(d_sleep_ms(3600000u) == 0);
    D_TEST_EXPECT(d_test_clock_real_ns() - real < 1000000000);
    D_TEST_EXPECT(d_monotonic_time_ms() - (first / 1000000) == 3601500);
    D_TEST_EXPECT(d_test_clock_sleeps() == 1u);
    D_TEST_EXPECT(d_test_clock_slept_ns() == 3600000000000u);

    // the calendar, set
    D_TEST_EXPECT(d_test_clock_set_wall_ns((int64_t)86400 * 1000000000));
    D_TEST_EXPECT(d_timespec_get(&wall,
                                 TIME_UTC) == TIME_UTC);
    D_TEST_EXPECT( (wall.tv_sec == 86400) &&
                   (wall.tv_nsec == 0) );
    D_TEST_EXPECT(d_test_clock_advance_ms(250));
    D_TEST_EXPECT(d_clock_gettime(CLOCK_REALTIME,
                                  &wall) == 0);
    D_TEST_EXPECT( (wall.tv_sec == 86400) &&
                   (wall.tv_nsec == 250000000) );

    // off: the platform's again
    d_test_clock_end();
    D_TEST_EXPECT(!d_test_clock_on());
    D_TEST_EXPECT(d_time_source() == NULL);
    D_TEST_EXPECT(d_timespec_get(&wall,
                                 TIME_UTC) == TIME_UTC);
    D_TEST_EXPECT(wall.tv_sec > 86400 * 365);

    return true;
}

/*
d_tests_test_suite_clock_moving
  A clock that moves by itself.
  Tests the following:
  - a step moves each reading, from the next one on
  - a rate runs it at a multiple of real time, folded in when it changes
  - the CPU-time clocks stay the platform's
*/
bool
d_tests_test_suite_clock_moving(void)
{
    int64_t         first = 0;
    int64_t         later = 0;
    struct timespec cpu   = {0};

    D_TEST_REQUIRE(d_test_clock_begin());

    // a step of 1 ms a reading
    D_TEST_EXPECT(d_test_clock_step_us(1000u));
    first = d_monotonic_time_ns();
    D_TEST_EXPECT(d_monotonic_time_ns() - first == 1000000);
    D_TEST_EXPECT(d_monotonic_time_ns() - first == 2000000);
    D_TEST_EXPECT(d_test_clock_step_us(0u));

    // a thousand times real time: 20 real milliseconds are 20 seconds
    first = d_test_clock_now_ns();
    D_TEST_EXPECT(d_test_clock_rate(1000000u));
    D_TEST_EXPECT(d_test_clock_real_sleep_ms(20u) == 0);
    later = d_test_clock_now_ns();
    D_TEST_EXPECT(later - first >= (int64_t)20 * 1000000000);
    D_TEST_EXPECT(d_test_clock_rate(0u));
    first = d_test_clock_now_ns();
    D_TEST_EXPECT(d_test_clock_real_sleep_ms(5u) == 0);
    D_TEST_EXPECT(d_test_clock_now_ns() == first);

    // the CPU's clock is not the test's
#if defined(CLOCK_PROCESS_CPUTIME_ID)
    D_TEST_EXPECT(d_clock_gettime(CLOCK_PROCESS_CPUTIME_ID,
                                  &cpu) == 0);
#else
    (void)cpu;
#endif  // CLOCK_PROCESS_CPUTIME_ID

    d_test_clock_end();

    return true;
}

/*
d_tests_test_suite_clock_tagged
  A tagged test's clock, through a run.
  Tests the following:
  - a test tagged clock starts with its clock on, and its minute's sleep
    moves it a minute
  - the clock is off once it ends: the next test, untagged, reads the
    platform's, and so does this one
  - a run's step reaches a tagged test's clock
*/
bool
d_tests_test_suite_clock_tagged(void)
{
    dj_internal_tests_clock_on    = -1;
    dj_internal_tests_clock_moved = 0;
    D_TEST_REQUIRE(d_internal_tests_clock_run(
                       "--filter=m/b/d_internal_tests_clock_tagged") == 0);
    D_TEST_EXPECT(dj_internal_tests_clock_on == 1);
    D_TEST_EXPECT(dj_internal_tests_clock_moved == (int64_t)60 * 1000000000);
    D_TEST_EXPECT(!d_test_clock_on());

    // the untagged test
    dj_internal_tests_clock_on = -1;
    D_TEST_REQUIRE(d_internal_tests_clock_run(
                       "--filter=m/b/d_internal_tests_clock_untagged") == 0);
    D_TEST_EXPECT(dj_internal_tests_clock_on == 0);

    // a step of a second at each reading: the sleep's minute, and the
    // second the first reading's step adds
    D_TEST_REQUIRE(d_internal_tests_clock_run("--clock-step=1000000") == 0);
    D_TEST_EXPECT(dj_internal_tests_clock_moved ==
                  (int64_t)61 * 1000000000);

    return true;
}

/*
d_tests_test_suite_clock_sources
  dtime's time sources.
  Tests the following:
  - a thread's source is read before the process's, and each set gives the
    one before
  - a source that answers is what d_clock_gettime reads; none, the
    platform's
  - a test's clock stands in front of a source set before it, and puts it
    back as it ends
*/
bool
d_tests_test_suite_clock_sources(void)
{
    time_t                       at    = 1000;
    time_t                       other = 2000;
    const struct dj_time_source  mine  =
        { &d_internal_tests_clock_fixed, NULL, &at };
    const struct dj_time_source  all   =
        { &d_internal_tests_clock_fixed, NULL, &other };
    const struct dj_time_source* was   = NULL;
    struct timespec              ts    = {0};

    // the process's alone
    was = d_time_source_set_process(&all);
    D_TEST_REQUIRE(was == NULL);
    D_TEST_EXPECT(d_clock_gettime(CLOCK_MONOTONIC,
                                  &ts) == 0);
    D_TEST_EXPECT(ts.tv_sec == 2000);

    // the thread's first
    D_TEST_EXPECT(d_time_source_set(&mine) == NULL);
    D_TEST_EXPECT(d_time_source() == &mine);
    D_TEST_EXPECT(d_clock_gettime(CLOCK_MONOTONIC,
                                  &ts) == 0);
    D_TEST_EXPECT(ts.tv_sec == 1000);
    D_TEST_EXPECT(d_clock_gettime_platform(CLOCK_MONOTONIC,
                                           &ts) == 0);

    // a test's clock in front of it, and the source back after
    D_TEST_REQUIRE(d_test_clock_begin());
    D_TEST_EXPECT(d_time_source() != &mine);
    d_test_clock_end();
    D_TEST_EXPECT(d_time_source() == &mine);

    D_TEST_EXPECT(d_time_source_set(NULL) == &mine);
    D_TEST_EXPECT(d_time_source_set_process(NULL) == &all);
    D_TEST_EXPECT(d_time_source() == NULL);

    return true;
}

/*
d_tests_test_suite_clock_flags
  The flags and the settings.
  Tests the following:
  - --clock-step, --clock-rate and --clock-scope read into the options; a
    rate past three places, past a thousand or not a number refused
  - the settings: a configured thread's, the knobs' otherwise
*/
bool
d_tests_test_suite_clock_flags(void)
{
    struct dj_test_suite_options  options;
    struct dj_test_clock_settings settings = {0u, 0u, D_TEST_CLOCK_THREAD};
    struct dj_test_clock_settings was      = {0u, 0u, D_TEST_CLOCK_THREAD};
    const struct dj_test_clock_settings mine =
        {7u, 2500u, D_TEST_CLOCK_PROCESS};
    char* good[] = { "tests", "--clock-step=250", "--clock-rate=1.5",
                     "--clock-scope=process" };
    char* long_rate[] = { "tests", "--clock-rate=1.2345" };
    char* past[]      = { "tests", "--clock-rate=1001" };
    char* word[]      = { "tests", "--clock-rate=fast" };
    char* who[]       = { "tests", "--clock-scope=everyone" };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.clock_step_us ==
                  (unsigned long)D_INTERNAL_TEST_SUITE_CLOCK_STEP_US);
    D_TEST_EXPECT(options.clock_scope == D_INTERNAL_TEST_SUITE_CLOCK_SCOPE);
    D_TEST_REQUIRE(d_test_suite_options_parse(&options,
                                              4,
                                              good) == 0);
    D_TEST_EXPECT(options.clock_step_us == 250u);
    D_TEST_EXPECT(options.clock_rate == 1500u);
    D_TEST_EXPECT(options.clock_scope == D_TEST_CLOCK_PROCESS);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             long_rate) != 0);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             past) != 0);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             word) != 0);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             who) != 0);

    // a test's own call reads its suite's options; the thread's are the
    // C++ face's
    d_test_clock_settings(&settings);
    D_TEST_EXPECT(settings.scope == D_INTERNAL_TEST_SUITE_CLOCK_SCOPE);
    d_test_clock_configure(&mine,
                           &was);
    d_test_clock_configure(&was,
                           NULL);

    return true;
}
