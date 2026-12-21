/*******************************************************************************
* djinterp [test]                                                   test_timer.h
*
* DTest's timer for the C face: a wrapper over timer.h's nanosecond timer,
* struct dj_timer_ns64, and nothing more.
*   A struct dj_test_timer begins with a struct dj_timer_ns64, so a pointer to
* one is a pointer to the other: through d_test_timer_as_timer it takes every
* timer.h function of that width, and the merge_timer of the shared kinds
* (timer_atomic.h, timer_mutex.h). The functions below are timer.h's under
* DTest's names, with signed amounts, plus one DTest reports with: the elapsed
* time in milliseconds.
*   Nothing here knows about events: a suite starts and stops a test timer by
* hand, or binds the handlers of test_timer_event.h, the tie-in.
*
*   The clock is an argument. As in timer.h, a timer stores no clock. The plain
* forms read the monotonic clock, d_clock_ns; the _at forms take the reading, so
* a test drives a test timer with readings of its own and gets exact times.
*
*   Zero is a timer. A zero-filled struct dj_test_timer, or one set from
* D_TEST_TIMER_INIT, is a stopped timer at zero.
*
* HOW TO USE
* ----------
*     struct dj_test_timer span = D_TEST_TIMER_INIT;
*
*     d_test_timer_start(&span);
*     // the work
*     d_test_timer_stop(&span);
*     d_test_timer_elapsed_ms(&span);       // for the report
*
*   A test passes the readings itself:
*
*     d_test_timer_start_at(&span, 100);
*     d_test_timer_stop_at(&span, 175);     // 75 nanoseconds
*
*   test_timer_event.h times a span between two events instead.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The clock is each
* call's, as above.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/util/timer/test_timer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The test timer
         1.  dj_test_timer
         2.  D_TEST_TIMER_INIT
2.  OPERATIONS
    ----------
    1.  Initialization
    2.  Starting and stopping
    3.  The five operations
    4.  Queries
*/

#ifndef DJINTERP_C_TEST_UTIL_TIMER_TEST_TIMER_H
#define DJINTERP_C_TEST_UTIL_TIMER_TEST_TIMER_H 1

// djinterp
#include "../../../../../c/djinterp.h"          // framework root
#include "../../../../../c/util/timer/timer.h"  // dj_timer_ns64
// re_std
#include "../../../../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    The test timer
//------------------------------------------------------------------------------
// 1.1.1
// dj_test_timer
//   struct: timer.h's nanosecond timer, as DTest's.
struct dj_test_timer
{
    struct dj_timer_ns64 timer;  // the wrapped timer
};

// 1.1.2
// D_TEST_TIMER_INIT
//   constant: an initializer for a stopped timer at zero.
#define D_TEST_TIMER_INIT  { { 0u, 0u, false } }


//==============================================================================
// 2.  OPERATIONS
//==============================================================================
// timer.h's, function for function, with timer.h's contracts: NULL is
// accepted everywhere, an operation on NULL fails, and a query answers 0.
// Times are in nanoseconds.

// 2.1    Initialization
//------------------------------------------------------------------------------
/**
 * @brief Sets a stopped test timer at zero.
 *
 * @param[out] _timer  the timer to set; `NULL` is ignored.
 * @post `_timer` equals D_TEST_TIMER_INIT.
 */
void
d_test_timer_init(
    struct dj_test_timer* _timer
);

// 2.2    Starting and stopping
//------------------------------------------------------------------------------
/**
 * @brief Opens an interval at the reading `_now`.
 *
 * @param[in,out] _timer  the timer.
 * @param[in]     _now    the reading, in nanoseconds.
 * @return as d_timer_ns64_start_at: `false` when already running.
 */
bool
d_test_timer_start_at(
    struct dj_test_timer* _timer,
    uint64_t              _now
);

/**
 * @brief Opens an interval at the monotonic clock's reading.
 *
 * @param[in,out] _timer  the timer.
 * @return as d_timer_ns64_start.
 */
bool
d_test_timer_start(
    struct dj_test_timer* _timer
);

/**
 * @brief Closes the open interval at the reading `_now`.
 *
 * @param[in,out] _timer  the timer.
 * @param[in]     _now    the reading, in nanoseconds.
 * @return as d_timer_ns64_stop_at: `false` when not running.
 */
bool
d_test_timer_stop_at(
    struct dj_test_timer* _timer,
    uint64_t              _now
);

/**
 * @brief Closes the open interval at the monotonic clock's reading.
 *
 * @param[in,out] _timer  the timer.
 * @return as d_timer_ns64_stop.
 */
bool
d_test_timer_stop(
    struct dj_test_timer* _timer
);

// 2.3    The five operations
//------------------------------------------------------------------------------
/**
 * @brief Adds `_amount` nanoseconds to the elapsed time.
 *
 * @param[in,out] _timer   the timer.
 * @param[in]     _amount  the nanoseconds; negative removes time.
 * @return whether the whole amount applied: time is held in [0, UINT64_MAX].
 */
bool
d_test_timer_increment(
    struct dj_test_timer* _timer,
    int64_t               _amount
);

/**
 * @brief Removes `_amount` nanoseconds from the elapsed time.
 *
 * @param[in,out] _timer   the timer.
 * @param[in]     _amount  the nanoseconds; negative adds time.
 * @return as d_test_timer_increment, the other way.
 */
bool
d_test_timer_decrement(
    struct dj_test_timer* _timer,
    int64_t               _amount
);

/**
 * @brief Orders two test timers by elapsed time.
 *
 * @param[in] _a  the first timer; may be `NULL`.
 * @param[in] _b  the second timer; may be `NULL`.
 * @return as d_timer_ns64_compare: -1, 0 or 1, with `NULL` compared as a
 *         timer at zero.
 */
int
d_test_timer_compare(
    const struct dj_test_timer* _a,
    const struct dj_test_timer* _b
);

/**
 * @brief Adds `_source`'s elapsed time to `_destination`.
 *
 * @param[in,out] _destination  the timer that gains the time.
 * @param[in]     _source       the timer whose elapsed time is added.
 * @return as d_timer_ns64_merge.
 */
bool
d_test_timer_merge(
    struct dj_test_timer*       _destination,
    const struct dj_test_timer* _source
);

/**
 * @brief Stops a test timer and returns it to zero.
 *
 * @param[in,out] _timer  the timer; `NULL` is ignored.
 */
void
d_test_timer_reset(
    struct dj_test_timer* _timer
);

// 2.4    Queries
//------------------------------------------------------------------------------
/**
 * @brief Returns a test timer's elapsed time at the reading `_now`.
 *
 * @param[in] _timer  the timer; may be `NULL`.
 * @param[in] _now    the reading, used only while the timer runs.
 * @return the nanoseconds, the open interval included, held at INT64_MAX;
 *         0 for `NULL`.
 */
int64_t
d_test_timer_elapsed_at(
    const struct dj_test_timer* _timer,
    uint64_t                    _now
);

/**
 * @brief Returns a test timer's elapsed time in nanoseconds.
 *
 * @param[in] _timer  the timer; may be `NULL`.
 * @return as d_test_timer_elapsed_at, the monotonic clock read only while
 *         the timer runs.
 */
int64_t
d_test_timer_elapsed(
    const struct dj_test_timer* _timer
);

/**
 * @brief Returns a test timer's elapsed time in milliseconds, for reports.
 *
 * @param[in] _timer  the timer; may be `NULL`.
 * @return the nanoseconds divided by 1e6, or 0 for `NULL`.
 */
double
d_test_timer_elapsed_ms(
    const struct dj_test_timer* _timer
);

/**
 * @brief Whether a test timer has an open interval.
 *
 * @param[in] _timer  the timer; may be `NULL`.
 * @return as d_timer_ns64_running.
 */
bool
d_test_timer_running(
    const struct dj_test_timer* _timer
);

/**
 * @brief Returns a test timer as the timer it wraps.
 *
 * @param[in] _timer  the timer; may be `NULL`.
 * @return `&_timer->timer`, for timer.h's functions, or `NULL` for `NULL`.
 */
struct dj_timer_ns64*
d_test_timer_as_timer(
    struct dj_test_timer* _timer
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_UTIL_TIMER_TEST_TIMER_H
