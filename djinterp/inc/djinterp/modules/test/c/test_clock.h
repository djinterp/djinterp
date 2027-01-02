/*******************************************************************************
* djinterp [test]                                                   test_clock.h
*
* A test's clock: a time the test holds, which the code's clocks read and its
* sleeps move, so a test of a timeout takes no time and reads the same times
* in every run.
*   A test turns its clock on with d_test_clock_begin, or by its tag, clock,
* and the clock is off again when the test ends. It starts frozen at the
* moment it is turned on, the monotonic clocks at the platform's reading and
* the calendar at the platform's date, and it moves only when the test moves
* it (d_test_clock_advance_ns and _ms; d_test_clock_set_wall_ns for the
* calendar), when the code sleeps (the sleep returns at once, the clock moved
* by its length), and, by the options, by a step at each reading or at a rate
* of real time, so code that polls the clock without sleeping still sees time
* pass.
*   The clock is the thread's (D_TEST_CLOCK_THREAD, the default), so tests
* side by side in threads keep apart; or, by an option or the tag
* clock:process, the whole process's (D_TEST_CLOCK_PROCESS), for code that
* starts threads of its own. A test with a process-wide clock runs alone
* under jobs: beside others, it fails, as a test that changes anything else
* of the process's does (test_jobs.h).
*   The code's clocks reach it through dtime's time source (dtime.h, section
* 10): d_clock_gettime, d_timespec_get and the d_monotonic_time_ functions
* read it, and through them d_clock_ns and every timer; d_nanosleep,
* d_usleep and d_sleep_ms move it. The C library's own calls reach it where a
* program links DTest's wrappers (test_wrap.h). DTest's own limits, timings
* and waits read and sleep the platform's clock: d_test_clock_real_ns,
* d_test_clock_real_wall_ns and d_test_clock_real_sleep_ms.
*
* HOW TO USE
* ----------
*     D_TEST(cache, expires, "an entry expires after its lifetime")
*     {
*         D_TEST_REQUIRE(d_test_clock_begin());
*         cache_put(c, "k", 1, 30000);         // a 30 second lifetime
*         d_test_clock_advance_ms(29999);
*         D_TEST_EXPECT(cache_get(c, "k") != NULL);
*         d_test_clock_advance_ms(1);
*         D_TEST_EXPECT(cache_get(c, "k") == NULL);
*
*         return true;
*     }
*
* OPTIONS
* -------
*   The run's clock_step (--clock-step=US), clock_rate (--clock-rate=R) and
* clock_scope (--clock-scope=thread|process) make each test's clock as it
* begins (test_suite_options.h); a test may give its own a step or a rate.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_CLOCK_STEP_US (0), D_CFG_TEST_CLOCK_RATE (0, thousandths of
* real time) and D_CFG_TEST_CLOCK_SCOPE (0, the thread's) are the options'
* defaults (cfg_test_suite.h). D_CFG_TIME_SOURCE 0 (dtime.h) leaves the
* code's clocks out of a test's reach.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_clock.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS AND TYPES
    -------------------
    1.  D_TEST_CLOCK_THREAD
    2.  D_TEST_CLOCK_PROCESS
    3.  D_TEST_CLOCK_TAG
    4.  D_TEST_CLOCK_PROCESS_TAG
    5.  dj_test_clock_settings
2.  FUNCTIONS
    ---------
    1.  On and off
    2.  Moving it
    3.  What the code did
    4.  The platform's clock
    5.  A run's settings
*/

#ifndef DJINTERP_C_TEST_CLOCK_H
#define DJINTERP_C_TEST_CLOCK_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t


//==============================================================================
// 1.  CONSTANTS AND TYPES
//==============================================================================

// 1.1
// D_TEST_CLOCK_THREAD
//   constant: a test's clock is its thread's: the code it runs in that
// thread reads it, and other threads the platform's.
#define D_TEST_CLOCK_THREAD 0

// 1.2
// D_TEST_CLOCK_PROCESS
//   constant: a test's clock is the whole process's: every thread without a
// clock of its own reads it.
#define D_TEST_CLOCK_PROCESS 1

// 1.3
// D_TEST_CLOCK_TAG
//   constant: the tag that starts a test with its clock on, in the run's
// scope.
#define D_TEST_CLOCK_TAG "clock"

// 1.4
// D_TEST_CLOCK_PROCESS_TAG
//   constant: the tag that starts a test with the process's clock on.
#define D_TEST_CLOCK_PROCESS_TAG "clock:process"

// D_INTERNAL_TEST_CLOCK_EVERY_THREAD
//   constant: what a test does that takes the process's clock, as a refusal
// beside other tests in threads names it (test_jobs.h).
#define D_INTERNAL_TEST_CLOCK_EVERY_THREAD                                     \
    "it turns on a clock for every thread"

// D_INTERNAL_TEST_CLOCK_REFUSED
//   constant: the failure of a test whose tag asks for the process's clock
// beside other tests in threads, as d_test_jobs_refuses words it.
#define D_INTERNAL_TEST_CLOCK_REFUSED                                          \
    D_INTERNAL_TEST_CLOCK_EVERY_THREAD ", which is the whole process's: in "  \
    "a run of worker threads, a test that does so is tagged serial"

// 1.5
// dj_test_clock_settings
//   struct: how a run makes each test's clock as it begins: its step, its
// rate and its scope.
struct dj_test_clock_settings
{
    unsigned long step_us;     // a reading moves it by this; 0 for none
    unsigned long rate_milli;  // thousandths of real time; 0 frozen
    int           scope;       // D_TEST_CLOCK_THREAD or _PROCESS
};

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    On and off
//------------------------------------------------------------------------------
/**
 * @brief Turns the test's clock on, frozen at this moment, in the run's
 *        scope (clock_scope).
 *
 * @return `true` when it is on; `false` where a process-wide clock is
 *         refused, beside other tests in threads, which fails the test.
 */
bool
d_test_clock_begin(void);

/**
 * @brief Turns the test's clock on, frozen at this moment, in a scope.
 *
 * @param[in] _scope  D_TEST_CLOCK_THREAD or D_TEST_CLOCK_PROCESS.
 * @return `true` when it is on; `false` for another scope, or where a
 *         process-wide clock is refused, which fails the test.
 */
bool
d_test_clock_begin_in(
    int _scope
);

/**
 * @brief Turns off the clock the calling thread turned on; the runners call
 *        it as each test ends.
 */
void
d_test_clock_end(void);

/**
 * @brief Whether the calling thread reads a test's clock, its own or the
 *        process's.
 *
 * @return `true` when it does.
 */
bool
d_test_clock_on(void);

// 2.2    Moving it
//------------------------------------------------------------------------------
/**
 * @brief Moves the test's clock forward, the calendar with it.
 *
 * @param[in] _ns  nanoseconds, not below 0.
 * @return `true` when it moved; `false` with no clock on, or for a move back.
 */
bool
d_test_clock_advance_ns(
    int64_t _ns
);

/**
 * @brief Moves the test's clock forward, in milliseconds.
 *
 * @param[in] _ms  milliseconds, not below 0.
 * @return as d_test_clock_advance_ns().
 */
bool
d_test_clock_advance_ms(
    int64_t _ms
);

/**
 * @brief Sets the test's calendar, which may go back as a wall clock may;
 *        the monotonic clocks stay where they are.
 *
 * @param[in] _ns  nanoseconds since 1970-01-01T00:00:00Z.
 * @return `true` when it was set; `false` with no clock on.
 */
bool
d_test_clock_set_wall_ns(
    int64_t _ns
);

/**
 * @brief The test's monotonic reading, without stepping it; the platform's
 *        with no clock on.
 *
 * @return nanoseconds.
 */
int64_t
d_test_clock_now_ns(void);

/**
 * @brief Gives the test's clock a step at each reading, from now.
 *
 * @param[in] _us  microseconds; 0 for none.
 * @return `true` with a clock on.
 */
bool
d_test_clock_step_us(
    unsigned long _us
);

/**
 * @brief Gives the test's clock a rate of real time, from now.
 *
 * @param[in] _milli  thousandths of real time: 1000 for real time, 2000 for
 *                    twice as fast; 0 frozen.
 * @return `true` with a clock on.
 */
bool
d_test_clock_rate(
    unsigned long _milli
);

// 2.3    What the code did
//------------------------------------------------------------------------------
/**
 * @brief How long the code slept on the test's clock since it was turned on.
 *
 * @return nanoseconds; 0 with no clock on.
 */
uint64_t
d_test_clock_slept_ns(void);

/**
 * @brief How many sleeps the code took on the test's clock.
 *
 * @return the count; 0 with no clock on.
 */
size_t
d_test_clock_sleeps(void);

/**
 * @brief How many readings the code took of the test's clock.
 *
 * @return the count; 0 with no clock on.
 */
size_t
d_test_clock_readings(void);

// 2.4    The platform's clock
//------------------------------------------------------------------------------
/**
 * @brief The platform's monotonic clock, past any test's clock and DTest's
 *        wrappers of the C library: what DTest's own limits and timings
 *        read.
 *
 * @return nanoseconds from a fixed origin; 0 where no clock can be read.
 */
int64_t
d_test_clock_real_ns(void);

/**
 * @brief The platform's calendar, past any test's clock and DTest's wrappers
 *        of the C library: what DTest's own deadlines are made from.
 *
 * @return nanoseconds since 1970-01-01T00:00:00Z; 0 where it cannot be
 *         read.
 */
int64_t
d_test_clock_real_wall_ns(void);

/**
 * @brief Sleeps as the platform does, past any test's clock.
 *
 * @param[in] _ms  milliseconds.
 * @return `0`, or `-1` with errno set, as d_nanosleep().
 */
int
d_test_clock_real_sleep_ms(
    unsigned long _ms
);

// 2.5    A run's settings
//------------------------------------------------------------------------------
/**
 * @brief Sets how the calling thread's tests make their clocks, where no C
 *        suite runs to say: the C++ face's runs and its worker threads.
 *
 * @param[in]  _settings  the settings; `NULL` for the knobs'.
 * @param[out] _was       receives the thread's settings before; may be
 *                        `NULL`.
 */
void
d_test_clock_configure(
    const struct dj_test_clock_settings* _settings,
    struct dj_test_clock_settings*       _was
);

/**
 * @brief The settings the calling thread's next clock is made with: the
 *        running C suite's options, else the thread's (d_test_clock_configure),
 *        else the knobs'.
 *
 * @param[out] _out  receives them.
 */
void
d_test_clock_settings(
    struct dj_test_clock_settings* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_CLOCK_H
