/*******************************************************************************
* djinterp [utility]                                               timer_tests.h
*
* The timer family's suite in DTest's C face (modules/test/c/test_suite.h):
* timer.h's two timers and their limited forms, timer_atomic.h's lock-free
* kind, timer_mutex.h's guarded kind, timer_event.h's bindings, and timer.h's
* interface over any timer, one block each.
*   Most tests run once per width: a test X-macro, D_TESTS_TIMER_TYPES, adds
* each width's maximum to timer.h's rows, and a test made from it is a helper
* per width that a row calls for each in turn. The readings are the tests'
* own, through the _at forms, so every time is exact; the default clocks are
* tested on their own.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/timer/timer_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  The widths, with their maxima
         1.  D_TESTS_TIMER_TYPES
         2.  D_TESTS_TIMER_ATOMIC_TYPES
    2.  Threads
         1.  D_TESTS_TIMER_THREADS
         2.  d_tests_timer_run_threads (timer_tests_atomic.c)
2.  TESTS
    -----
    1.  The timers (timer_tests_timer.c)
    2.  The limited timers (timer_tests_limited.c)
    3.  The atomic kind (timer_tests_atomic.c)
    4.  The guarded kind (timer_tests_mutex.c)
    5.  Events (timer_tests_event.c)
    6.  Any timer (timer_tests_ref.c)
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_UTIL_TIMER_TESTS_H
#define DJINTERP_TESTS_C_UTIL_TIMER_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_*
// tested
#include "../../../../../inc/djinterp/c/util/timer/timer.h"         // plain
#include "../../../../../inc/djinterp/c/util/timer/timer_atomic.h"  // CAS
#include "../../../../../inc/djinterp/c/util/timer/timer_mutex.h"   // locked
#include "../../../../../inc/djinterp/c/util/timer/timer_event.h"   // events
#include "../../../../../inc/djinterp/c/event/event_dispatcher_common.h"  // fire


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    The widths, with their maxima
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_TIMER_TYPES
//   x-macro: D_TIMER_TYPES's rows with each width's maximum, a row each:
// X(suffix, tick type, counter type, arithmetic class, default clock, MAX).
#define D_TESTS_TIMER_TYPES(X)                                                \
    X(us32, uint32_t, D_COUNTER_U32, 32, d_clock_us, UINT32_MAX)              \
    X(ns64, uint64_t, D_COUNTER_U64, 64, d_clock_ns, UINT64_MAX)

// 1.1.2
// D_TESTS_TIMER_ATOMIC_TYPES
//   X-macro: D_TIMER_ATOMIC_TYPES's rows, as (suffix, tick type, counter
// type, arithmetic class, default clock, the most an atomic timer holds).
#define D_TESTS_TIMER_ATOMIC_TYPES(X)  D_TIMER_ATOMIC_TYPES(X)

// 1.2    Threads
//------------------------------------------------------------------------------
// 1.2.1
// D_TESTS_TIMER_THREADS
//   constant: how many threads the thread tests run.
#define D_TESTS_TIMER_THREADS 8

// D_TESTS_TIMER_STEPS
//   constant: how many steps each of those threads makes.
#define D_TESTS_TIMER_STEPS 5000

// 1.2.2
// d_tests_timer_run_threads (timer_tests_atomic.c)
/**
 * @brief Runs D_TESTS_TIMER_THREADS threads of `_work` on `_shared` and waits
 *        for all of them.
 *
 * @param[in]     _work    what each thread runs.
 * @param[in,out] _shared  the state every thread shares.
 * @return true when every thread started and joined.
 */
bool
d_tests_timer_run_threads(
    dj_thread_func_t _work,
    void*            _shared
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    The timers (timer_tests_timer.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the zero-filled timer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_zero(void);

/**
 * @brief Tests intervals.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_start_stop(void);

/**
 * @brief Tests the two widths' readings.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_readings(void);

/**
 * @brief Tests add and sub.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_steps(void);

/**
 * @brief Tests merge, compare and reset.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_merge(void);

/**
 * @brief Tests the default clocks.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_clock(void);

/**
 * @brief Tests NULL everywhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_null(void);

// 2.2    The limited timers (timer_tests_limited.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the zero-filled limited timer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_limited_zero(void);

/**
 * @brief Tests the limit.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_limited_expiry(void);

/**
 * @brief Tests the base.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_limited_base(void);

/**
 * @brief Tests NULL.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_limited_null(void);

// 2.3    The atomic kind (timer_tests_atomic.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests init.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_init(void);

/**
 * @brief Tests intervals.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_start_stop(void);

/**
 * @brief Tests what the folding costs, pinned.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_fold(void);

/**
 * @brief Tests merge, merge_timer, compare and reset.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_merge(void);

/**
 * @brief Tests the limited atomic timer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_limited(void);

/**
 * @brief Tests eight threads at once.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_threads(void);

/**
 * @brief Tests eight threads starting and stopping shared timers with the plain
 *        forms: an atomic us32 timer directly, and an atomic timer of each
 *        width and a mutex us32 timer through references.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_wall(void);

/**
 * @brief Tests NULL everywhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_atomic_null(void);

// 2.4    The guarded kind (timer_tests_mutex.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests setting up and releasing.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_mutex_lifetime(void);

/**
 * @brief Tests timer.h's behaviour, exactly.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_mutex_operations(void);

/**
 * @brief Tests merging.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_mutex_merge(void);

/**
 * @brief Tests the limited guarded timer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_mutex_limited(void);

/**
 * @brief Tests eight threads at once.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_mutex_threads(void);

/**
 * @brief Tests NULL everywhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_mutex_null(void);

// 2.5    Events (timer_tests_event.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the one init function, over every kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_event_init(void);

/**
 * @brief Tests timing between two events.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_event_span(void);

/**
 * @brief Tests the other operations, in the timer's own unit.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_event_operations(void);

/**
 * @brief Tests one key, every kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_event_kinds(void);

/**
 * @brief Tests the edges.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_event_null(void);

// 2.6    Any timer (timer_tests_ref.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the makers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_ref_make(void);

/**
 * @brief Tests one sequence, every kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_ref_operations(void);

/**
 * @brief Tests 64-bit amounts and readings on a 32-bit timer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_ref_amounts(void);

/**
 * @brief Tests the clock and the tick.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_ref_clock(void);

/**
 * @brief Tests no timer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_timer_ref_none(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_timer_timer_rows
//   constant: the timers block's rows.
static const struct dj_test_case_spec dj_internal_tests_timer_timer_rows[] =
{
    { "d_tests_timer_zero",
      "a zero-filled timer of either width is stopped at zero, and runs",
      d_tests_timer_zero },
    { "d_tests_timer_start_stop",
      "intervals accumulate; a second start or stop is refused",
      d_tests_timer_start_stop },
    { "d_tests_timer_readings",
      "a us32 interval is measured modulo 2^32; an ns64 one never backward",
      d_tests_timer_readings },
    { "d_tests_timer_steps",
      "add and sub saturate at the width's maximum and at zero",
      d_tests_timer_steps },
    { "d_tests_timer_merge",
      "merge adds the source's time, itself included; compare and reset",
      d_tests_timer_merge },
    { "d_tests_timer_clock",
      "the default clocks run forward, in their units; plain forms use them",
      d_tests_timer_clock },
    { "d_tests_timer_null",
      "every function takes NULL: queries answer 0, operations fail",
      d_tests_timer_null }
};

// dj_internal_tests_timer_limited_rows
//   constant: the limited timers block's rows.
static const struct dj_test_case_spec dj_internal_tests_timer_limited_rows[] =
{
    { "d_tests_timer_limited_zero",
      "a zero-filled limited timer's limit is the width's maximum",
      d_tests_timer_limited_zero },
    { "d_tests_timer_limited_expiry",
      "expired and remaining track the limit; time goes on past it",
      d_tests_timer_limited_expiry },
    { "d_tests_timer_limited_base",
      "every other function works on the base; its ref is the base's",
      d_tests_timer_limited_base },
    { "d_tests_timer_limited_null",
      "NULL: the limit is the maximum, never expired, nothing remaining",
      d_tests_timer_limited_null }
};

// dj_internal_tests_timer_atomic_rows
//   constant: the atomic block's rows.
static const struct dj_test_case_spec dj_internal_tests_timer_atomic_rows[] =
{
    { "d_tests_timer_atomic_init",
      "init stops it at zero; static zero is a stopped timer",
      d_tests_timer_atomic_init },
    { "d_tests_timer_atomic_start_stop",
      "intervals accumulate, wrapped readings too; a second start refused",
      d_tests_timer_atomic_start_stop },
    { "d_tests_timer_atomic_fold",
      "stopped, it saturates at its half range; running, it moves modulo",
      d_tests_timer_atomic_fold },
    { "d_tests_timer_atomic_merge",
      "merge from an atomic or plain timer or itself; compare and reset",
      d_tests_timer_atomic_merge },
    { "d_tests_timer_atomic_limited",
      "a limited atomic timer expires; a limit past its range is its range",
      d_tests_timer_atomic_limited },
    { "d_tests_timer_atomic_threads",
      "eight threads lose no time, and every start meets one stop",
      d_tests_timer_atomic_threads },
    { "d_tests_timer_atomic_wall",
      "threads that start and stop one timer never read past the wall clock",
      d_tests_timer_atomic_wall },
    { "d_tests_timer_atomic_null",
      "every function takes NULL: queries answer 0, operations fail",
      d_tests_timer_atomic_null }
};

// dj_internal_tests_timer_mutex_rows
//   constant: the guarded block's rows.
static const struct dj_test_case_spec dj_internal_tests_timer_mutex_rows[] =
{
    { "d_tests_timer_mutex_lifetime",
      "init makes it ready; destroy and a zero-filled one are inert",
      d_tests_timer_mutex_lifetime },
    { "d_tests_timer_mutex_operations",
      "every operation is timer.h's, exact, under the lock",
      d_tests_timer_mutex_operations },
    { "d_tests_timer_mutex_merge",
      "merge from a guarded or a plain timer, itself and each other too",
      d_tests_timer_mutex_merge },
    { "d_tests_timer_mutex_limited",
      "a limited guarded timer sets up, expires and releases its base",
      d_tests_timer_mutex_limited },
    { "d_tests_timer_mutex_threads",
      "eight threads lose no time, and every start meets one stop",
      d_tests_timer_mutex_threads },
    { "d_tests_timer_mutex_null",
      "every function takes NULL: queries answer 0, operations fail",
      d_tests_timer_mutex_null }
};

// dj_internal_tests_timer_event_rows
//   constant: the events block's rows.
static const struct dj_test_case_spec dj_internal_tests_timer_event_rows[] =
{
    { "d_tests_timer_event_init",
      "init aims one binding type at a timer of either width and any kind",
      d_tests_timer_event_init },
    { "d_tests_timer_event_span",
      "START on one key and STOP on another time the span between them",
      d_tests_timer_event_span },
    { "d_tests_timer_event_operations",
      "increment, decrement, add-the-payload and reset, in the timer's unit",
      d_tests_timer_event_operations },
    { "d_tests_timer_event_kinds",
      "one key fans out to a plain, an atomic and a guarded timer",
      d_tests_timer_event_kinds },
    { "d_tests_timer_event_null",
      "a NULL binding, no timer, or an unknown operation does nothing",
      d_tests_timer_event_null }
};

// dj_internal_tests_timer_ref_rows
//   constant: the any-timer block's rows.
static const struct dj_test_case_spec dj_internal_tests_timer_ref_rows[] =
{
    { "d_tests_timer_ref_make",
      "each kind's _ref carries its table, the timer and its width",
      d_tests_timer_ref_make },
    { "d_tests_timer_ref_operations",
      "start, stop, elapsed, steps and reset act the same on every kind",
      d_tests_timer_ref_operations },
    { "d_tests_timer_ref_amounts",
      "an amount past a us32 timer's range is cut and reported",
      d_tests_timer_ref_amounts },
    { "d_tests_timer_ref_clock",
      "a reference reads its width's clock, and knows its tick",
      d_tests_timer_ref_clock },
    { "d_tests_timer_ref_none",
      "no timer, or an unknown width: operations fail, queries answer 0",
      d_tests_timer_ref_none }
};

// dj_internal_tests_timer_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_timer_blocks[] =
{
    { "timer",
      "timer.h's two timers",
      dj_internal_tests_timer_timer_rows,
      sizeof(dj_internal_tests_timer_timer_rows) /
          sizeof(dj_internal_tests_timer_timer_rows[0]) },
    { "limited",
      "timer.h's limited timers",
      dj_internal_tests_timer_limited_rows,
      sizeof(dj_internal_tests_timer_limited_rows) /
          sizeof(dj_internal_tests_timer_limited_rows[0]) },
    { "atomic",
      "timer_atomic.h's lock-free timers",
      dj_internal_tests_timer_atomic_rows,
      sizeof(dj_internal_tests_timer_atomic_rows) /
          sizeof(dj_internal_tests_timer_atomic_rows[0]) },
    { "mutex",
      "timer_mutex.h's guarded timers",
      dj_internal_tests_timer_mutex_rows,
      sizeof(dj_internal_tests_timer_mutex_rows) /
          sizeof(dj_internal_tests_timer_mutex_rows[0]) },
    { "event",
      "timer_event.h's handlers, bound on the event core",
      dj_internal_tests_timer_event_rows,
      sizeof(dj_internal_tests_timer_event_rows) /
          sizeof(dj_internal_tests_timer_event_rows[0]) },
    { "ref",
      "timer.h's interface over any timer",
      dj_internal_tests_timer_ref_rows,
      sizeof(dj_internal_tests_timer_ref_rows) /
          sizeof(dj_internal_tests_timer_ref_rows[0]) }
};

// dj_internal_tests_timer_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_timer_module =
{
    "timer",
    "c/util/timer: the two timers, limited, atomic, guarded, by event and ref",
    dj_internal_tests_timer_blocks,
    sizeof(dj_internal_tests_timer_blocks) /
    sizeof(dj_internal_tests_timer_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_timer_spec(void)
{
    return &dj_internal_tests_timer_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_TIMER_TESTS_H
