/*******************************************************************************
* djinterp [utility]                                        timer_tests_atomic.c
*
* The timer suite, block "atomic": timer_atomic.h's lock-free timers, each
* test once per width this build has an atomic for, alone and under eight
* threads, with the mutex kind beside them where threads race to start and
* stop one timer. The suite's thread runner lives here.
*
*
* path:      /tests/djinterp/c/util/timer/timer_tests_atomic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.17
*******************************************************************************/

#include "./timer_tests.h"  // corresponding header

// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/counter/counter_atomic.h"  // tally
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // dj_thread_func_t
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ref
#include "../../../../../inc/djinterp/c/util/timer/timer_atomic.h"  // dj_timer_atomic_ops
#include "../../../../../inc/djinterp/c/util/timer/timer_mutex.h"  // dj_timer_mutex_us32
#include "../../../../../inc/djinterp/env/c/env_long_long.h"  // D_ENV_HAS_LONG_LONG
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // D_COUNTER_U32
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/*
d_tests_timer_run_threads
  Starts every thread it can, then joins every one it started; a thread that
cannot start ends the starting.
*/
bool
d_tests_timer_run_threads(
    dj_thread_func_t _work,
    void*            _shared
)
{
    dj_thread_t threads[D_TESTS_TIMER_THREADS];
    int         started = 0;
    bool        ok      = true;
    int         i;

    for (i = 0; i < D_TESTS_TIMER_THREADS; ++i)
    {
        if (d_thread_create(&threads[i],
                            _work,
                            _shared) != D_MUTEX_SUCCESS)
        {
            ok = false;

            break;
        }

        ++started;
    }

    for (i = 0; i < started; ++i)
    {
        if (d_thread_join(threads[i],
                          NULL) != D_MUTEX_SUCCESS)
        {
            ok = false;
        }
    }

    return ok;
}

// D_INTERNAL_TESTS_INIT
//   macro: makes d_tests_timer_atomic_init_<t>, the test of
// d_tests_timer_atomic_init for one type.
#define D_INTERNAL_TESTS_INIT(SFX, U, TYPE, CLASS, CLOCK, MOST)               \
static                                                                        \
bool                                                                          \
d_tests_timer_atomic_init_##SFX(void)                                         \
{                                                                             \
    static struct dj_timer_atomic_##SFX blank;                                \
    struct dj_timer_atomic_##SFX        timer;                                \
                                                                              \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_running(&blank));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&blank) == 0u);             \
                                                                              \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&timer,                    \
                                                   (U)5));                    \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_running(&timer));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed_at(&timer,                  \
                                                     (U)50) == 0u);           \
                                                                              \
    D_TEST_REQUIRE((MOST) == (U)((U)~(U)0 >> 1));                             \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_TESTS_INIT)

/*
d_tests_timer_atomic_init
  init.
  Tests the following:
  - a timer of static storage is stopped at zero before any init
  - init stops a running timer at zero
  - D_TIMER_ATOMIC_US32_MAX and _NS64_MAX are half each width's range
*/
bool
d_tests_timer_atomic_init(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MOST)                     \
    D_TEST_REQUIRE(d_tests_timer_atomic_init_##SFX());

    D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_START_STOP
//   macro: makes d_tests_timer_atomic_start_stop_<t>, the test of
// d_tests_timer_atomic_start_stop for one type.
#define D_INTERNAL_TESTS_START_STOP(SFX, U, TYPE, CLASS, CLOCK, MOST)         \
static                                                                        \
bool                                                                          \
d_tests_timer_atomic_start_stop_##SFX(void)                                   \
{                                                                             \
    struct dj_timer_atomic_##SFX timer;                                       \
                                                                              \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&timer,                    \
                                                   (U)100));                  \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_start_at(&timer,                   \
                                                    (U)120));                 \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed_at(&timer,                  \
                                                     (U)150) == 50u);         \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_stop_at(&timer,                     \
                                                  (U)350));                   \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_stop_at(&timer,                    \
                                                   (U)400));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) == 250u);           \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&timer,                    \
                                                   (U)1000));                 \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_stop_at(&timer,                     \
                                                  (U)1010));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) == 260u);           \
                                                                              \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&timer,                    \
                                                   (U)((U)~(U)0 - 0xFFu)));   \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_stop_at(&timer,                     \
                                                  (U)0x100u));                \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) == 0x200u);         \
                                                                              \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start(&timer));                     \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_start(&timer));                    \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_stop(&timer));                      \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_stop(&timer));                     \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) < (U)60000000u);    \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_TESTS_START_STOP)

/*
d_tests_timer_atomic_start_stop
  Intervals.
  Tests the following:
  - start opens an interval and stop closes it; the time while running
    counts the open interval; intervals accumulate
  - a second start, or a stop when stopped, is refused and changes nothing
  - a reading that wrapped past the width still gives the interval exactly,
    since an interval is measured modulo the timer's range
  - the plain forms read the default clock
*/
bool
d_tests_timer_atomic_start_stop(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MOST)                     \
    D_TEST_REQUIRE(d_tests_timer_atomic_start_stop_##SFX());

    D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_FOLD
//   macro: makes d_tests_timer_atomic_fold_<t>, the test of
// d_tests_timer_atomic_fold for one type.
#define D_INTERNAL_TESTS_FOLD(SFX, U, TYPE, CLASS, CLOCK, MOST)               \
static                                                                        \
bool                                                                          \
d_tests_timer_atomic_fold_##SFX(void)                                         \
{                                                                             \
    struct dj_timer_atomic_##SFX timer;                                       \
                                                                              \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_add(&timer,                         \
                                              (U)((MOST) - 5u)));             \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_add(&timer,                        \
                                               (U)10));                       \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) == (MOST));         \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_sub(&timer,                        \
                                               (U)~(U)0));                    \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) == 0u);             \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_add(&timer,                        \
                                               (U)~(U)0));                    \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) == (MOST));         \
                                                                              \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_add(&timer,                         \
                                              (U)10));                        \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&timer,                    \
                                                   (U)100));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_sub(&timer,                         \
                                              (U)50));                        \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed_at(&timer,                  \
                                                     (U)200) == 60u);         \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_add(&timer,                         \
                                              (U)30));                        \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed_at(&timer,                  \
                                                     (U)200) == 90u);         \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_stop_at(&timer,                     \
                                                  (U)200));                   \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&timer) == 90u);            \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_TESTS_FOLD)

/*
d_tests_timer_atomic_fold
  What the folding costs, pinned.
  Tests the following:
  - stopped, add stops at the most the timer holds and sub at zero, each
    reporting the cut; an amount past the most is cut to it
  - running, add and sub move the whole time, open interval included,
    modulo the range: taking more than the closed time is taken from the
    open interval too
*/
bool
d_tests_timer_atomic_fold(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MOST)                     \
    D_TEST_REQUIRE(d_tests_timer_atomic_fold_##SFX());

    D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_MERGE
//   macro: makes d_tests_timer_atomic_merge_<t>, the test of
// d_tests_timer_atomic_merge for one type.
#define D_INTERNAL_TESTS_MERGE(SFX, U, TYPE, CLASS, CLOCK, MOST)              \
static                                                                        \
bool                                                                          \
d_tests_timer_atomic_merge_##SFX(void)                                        \
{                                                                             \
    struct dj_timer_atomic_##SFX total;                                       \
    struct dj_timer_atomic_##SFX part;                                        \
    struct dj_timer_##SFX        mine = { 0 };                                \
                                                                              \
    d_timer_atomic_##SFX##_init(&total);                                      \
    d_timer_atomic_##SFX##_init(&part);                                       \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_add(&total,                         \
                                              (U)3));                         \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&part,                     \
                                                   (U)10));                   \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_stop_at(&part,                      \
                                                  (U)17));                    \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_merge(&total,                       \
                                                &part));                      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&total) == 10u);            \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_merge(&total,                       \
                                                &total));                     \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&total) == 20u);            \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&mine,                            \
                                            (U)0));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&mine,                             \
                                           (U)5));                            \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_merge_timer(&total,                 \
                                                      &mine));                \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&total) == 25u);            \
                                                                              \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_compare(&total,                     \
                                                  &part) == 1);               \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_compare(&part,                      \
                                                  &total) == -1);             \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_compare(NULL,                       \
                                                  &part) == -1);              \
                                                                              \
    d_timer_atomic_##SFX##_reset(&total);                                     \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&total) == 0u);             \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_running(&total));                  \
                                                                              \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&part,                     \
                                                   (U)100));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_merge_at(&total,                    \
                                                   &part,                     \
                                                   (U)110));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&total) == 17u);            \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_compare_at(&total,                  \
                                                     &part,                   \
                                                     (U)110)                  \
                   == 0);                                                     \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&mine,                            \
                                            (U)50));                          \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_merge_timer_at(&total,              \
                                                         &mine,               \
                                                         (U)54));             \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(&total) == 26u);            \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_TESTS_MERGE)

/*
d_tests_timer_atomic_merge
  merge, merge_timer, compare and reset.
  Tests the following:
  - merge adds an atomic source's time; merge_timer a plain timer's; their
    _at forms count a running source's open interval to the reading given
  - a timer merged into itself doubles
  - compare orders by time so far, NULL as zero; reset stops it at zero
*/
bool
d_tests_timer_atomic_merge(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MOST)                     \
    D_TEST_REQUIRE(d_tests_timer_atomic_merge_##SFX());

    D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_LIMITED
//   macro: makes d_tests_timer_atomic_limited_<t>, the test of
// d_tests_timer_atomic_limited for one type.
#define D_INTERNAL_TESTS_LIMITED(SFX, U, TYPE, CLASS, CLOCK, MOST)            \
static                                                                        \
bool                                                                          \
d_tests_timer_atomic_limited_##SFX(void)                                      \
{                                                                             \
    struct dj_timer_atomic_##SFX##_limited timer;                             \
    struct dj_timer_ref                    ref;                               \
                                                                              \
    d_timer_atomic_##SFX##_limited_init(&timer,                               \
                                        (U)~(U)0);                            \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_limited_limit(&timer) == (MOST));   \
                                                                              \
    d_timer_atomic_##SFX##_limited_init(&timer,                               \
                                        (U)100);                              \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_limited_limit(&timer) == 100u);     \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_start_at(&timer.base,               \
                                                   (U)1000));                 \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_limited_remaining_at(&timer,        \
                                                               (U)1030)       \
                   == 70u);                                                   \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_limited_expired_at(&timer,         \
                                                              (U)1099));      \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_limited_expired_at(&timer,          \
                                                             (U)1100));       \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_stop_at(&timer.base,                \
                                                  (U)1250));                  \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_limited_expired(&timer));           \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_limited_remaining(&timer) == 0u);   \
                                                                              \
    ref = d_timer_atomic_##SFX##_limited_ref(&timer);                         \
    D_TEST_REQUIRE( (ref.ops == &dj_timer_atomic_ops) &&                       \
                    (ref.timer == &timer.base) );                             \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_TESTS_LIMITED)

/*
d_tests_timer_atomic_limited
  The limited atomic timer.
  Tests the following:
  - init stops it at zero with the limit; a limit past the most the timer
    holds is that most
  - expired and remaining track the limit, open interval included
  - its reference is its base's, on the atomic table
*/
bool
d_tests_timer_atomic_limited(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MOST)                     \
    D_TEST_REQUIRE(d_tests_timer_atomic_limited_##SFX());

    D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// dj_tests_timer_atomic_shared
//   struct: what the threads share.
struct dj_tests_timer_atomic_shared
{
    struct dj_timer_atomic_us32  sum;
    struct dj_timer_atomic_us32  toggled;
    struct dj_counter_atomic_u32 starts;
    struct dj_counter_atomic_u32 stops;
};

/**
 * @brief A thread's work: D_TESTS_TIMER_STEPS adds, and as many tries at a
 *        start and a stop.
 *
 * @param[in,out] _shared  the struct dj_tests_timer_atomic_shared.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_tests_timer_atomic_worker(
    void* _shared
)
{
    struct dj_tests_timer_atomic_shared* shared =
        (struct dj_tests_timer_atomic_shared*)_shared;
    int i;

    for (i = 0; i < D_TESTS_TIMER_STEPS; ++i)
    {
        (void)d_timer_atomic_us32_add(&shared->sum,
                                      1u);

        if (d_timer_atomic_us32_start_at(&shared->toggled,
                                         (uint32_t)i))
        {
            (void)d_counter_atomic_u32_add(&shared->starts,
                                           1u);
        }

        if (d_timer_atomic_us32_stop_at(&shared->toggled,
                                        (uint32_t)i))
        {
            (void)d_counter_atomic_u32_add(&shared->stops,
                                           1u);
        }
    }

    return D_THREAD_SUCCESS;
}

/*
d_tests_timer_atomic_threads
  Eight threads at once.
  Tests the following:
  - adds from every thread land: the time is threads * steps
  - threads starting and stopping one timer: every start that succeeded
    was met by one stop that did, but for one still open
*/
bool
d_tests_timer_atomic_threads(void)
{
    static struct dj_tests_timer_atomic_shared shared;
    uint32_t                                   starts;
    uint32_t                                   stops;

    d_timer_atomic_us32_init(&shared.sum);
    d_timer_atomic_us32_init(&shared.toggled);
    d_counter_atomic_u32_init(&shared.starts,
                              0u);
    d_counter_atomic_u32_init(&shared.stops,
                              0u);

    D_TEST_REQUIRE(d_tests_timer_run_threads(
                       d_internal_tests_timer_atomic_worker,
                       &shared));

    D_TEST_REQUIRE(d_timer_atomic_us32_elapsed(&shared.sum) ==
                   (uint32_t)D_TESTS_TIMER_THREADS *
                   (uint32_t)D_TESTS_TIMER_STEPS);

    starts = d_counter_atomic_u32_value(&shared.starts);
    stops  = d_counter_atomic_u32_value(&shared.stops);
    D_TEST_REQUIRE(starts > 0u);
    D_TEST_REQUIRE(starts - stops ==
                   (d_timer_atomic_us32_running(&shared.toggled) ? 1u : 0u));

    return true;
}

// dj_tests_timer_wall_shared
//   struct: what the threads share: the timers, where the wall clock began,
// and how often a timer read past it.
struct dj_tests_timer_wall_shared
{
    struct dj_timer_atomic_us32  atomic;
    struct dj_timer_mutex_us32   locked;
    struct dj_timer_ref          refs[3];
    size_t                       ref_count;
    uint64_t                     began_us;
    uint64_t                     began_ns;
    struct dj_counter_atomic_u32 past;
#if D_ENV_HAS_LONG_LONG
    struct dj_timer_atomic_ns64  atomic64;
#endif
};

/**
 * @brief Whether a time read from `_ref` is past the wall clock since the
 *        threads began, in the timer's own unit.
 *
 * @param[in] _shared  the struct dj_tests_timer_wall_shared.
 * @param[in] _ref     a timer of it.
 * @return `true` when the timer reads more time than has passed.
 */
static
bool
d_internal_tests_timer_wall_past(
    const struct dj_tests_timer_wall_shared* _shared,
    struct dj_timer_ref                      _ref
)
{
    const uint64_t time = d_timer_ref_elapsed(_ref);

    // the wall after the time, so a correct timer is never past it
    return (_ref.type == D_COUNTER_U32)
        ? (time > d_clock_us() - _shared->began_us)
        : (time > d_clock_ns() - _shared->began_ns);
}

/**
 * @brief A thread's work: D_TESTS_TIMER_STEPS starts and stops of every
 *        timer, each checked against the wall clock after its stop.
 *
 * @param[in,out] _shared  the struct dj_tests_timer_wall_shared.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_tests_timer_wall_worker(
    void* _shared
)
{
    struct dj_tests_timer_wall_shared* shared =
        (struct dj_tests_timer_wall_shared*)_shared;
    int    i;
    size_t r;

    for (i = 0; i < D_TESTS_TIMER_STEPS; ++i)
    {
        (void)d_timer_atomic_us32_start(&shared->atomic);
        (void)d_timer_atomic_us32_stop(&shared->atomic);

        if (d_timer_atomic_us32_elapsed(&shared->atomic) >
            d_clock_us() - shared->began_us)
        {
            (void)d_counter_atomic_u32_add(&shared->past,
                                           1u);
        }

        for (r = 0; r < shared->ref_count; ++r)
        {
            (void)d_timer_ref_start(shared->refs[r]);
            (void)d_timer_ref_stop(shared->refs[r]);

            if (d_internal_tests_timer_wall_past(shared,
                                                 shared->refs[r]))
            {
                (void)d_counter_atomic_u32_add(&shared->past,
                                               1u);
            }
        }
    }

    return D_THREAD_SUCCESS;
}

/*
d_tests_timer_atomic_wall
  Eight threads starting and stopping shared timers with the plain forms:
an atomic us32 timer directly, and an atomic timer of each width and a
mutex us32 timer through references.
  Tests the following:
  - no timer's time passes the wall clock's since it was set up, read
    after it: a plain form's reading is never older than the interval it
    closes, though another thread stopped and reopened the timer between
    the call and its reading
*/
bool
d_tests_timer_atomic_wall(void)
{
    static struct dj_tests_timer_wall_shared shared;

    d_timer_atomic_us32_init(&shared.atomic);
    D_TEST_REQUIRE(d_timer_mutex_us32_init(&shared.locked));
    d_counter_atomic_u32_init(&shared.past,
                              0u);

    shared.ref_count = 0;
    shared.refs[shared.ref_count++] = d_timer_atomic_us32_ref(&shared.atomic);
    shared.refs[shared.ref_count++] = d_timer_mutex_us32_ref(&shared.locked);
#if D_ENV_HAS_LONG_LONG
    d_timer_atomic_ns64_init(&shared.atomic64);
    shared.refs[shared.ref_count++] =
        d_timer_atomic_ns64_ref(&shared.atomic64);
#endif

    // the wall begins before any thread can read a clock
    shared.began_us = d_clock_us();
    shared.began_ns = d_clock_ns();

    D_TEST_REQUIRE(d_tests_timer_run_threads(d_internal_tests_timer_wall_worker,
                                             &shared));

    d_timer_mutex_us32_destroy(&shared.locked);

    D_TEST_REQUIRE(d_counter_atomic_u32_value(&shared.past) == 0u);

    return true;
}

// D_INTERNAL_TESTS_NULL
//   macro: makes d_tests_timer_atomic_null_<t>, the test of
// d_tests_timer_atomic_null for one type.
#define D_INTERNAL_TESTS_NULL(SFX, U, TYPE, CLASS, CLOCK, MOST)               \
static                                                                        \
bool                                                                          \
d_tests_timer_atomic_null_##SFX(void)                                         \
{                                                                             \
    struct dj_timer_atomic_##SFX timer;                                       \
                                                                              \
    d_timer_atomic_##SFX##_init(&timer);                                      \
    d_timer_atomic_##SFX##_init(NULL);                                        \
    d_timer_atomic_##SFX##_reset(NULL);                                       \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_start(NULL));                      \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_start_at(NULL,                     \
                                                    (U)1));                   \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_stop(NULL));                       \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_stop_at(NULL,                      \
                                                   (U)1));                    \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_add(NULL,                          \
                                               (U)1));                        \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_sub(NULL,                          \
                                               (U)1));                        \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_merge(NULL,                        \
                                                 &timer));                    \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_merge(&timer,                      \
                                                 NULL));                      \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_merge_timer(&timer,                \
                                                       NULL));                \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed(NULL) == 0u);               \
    D_TEST_REQUIRE(d_timer_atomic_##SFX##_elapsed_at(NULL,                    \
                                                     (U)9) == 0u);            \
    D_TEST_REQUIRE(!d_timer_atomic_##SFX##_running(NULL));                    \
    D_TEST_REQUIRE(!d_timer_ref_is_valid(d_timer_atomic_##SFX##_ref(NULL)));  \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_TESTS_NULL)

/*
d_tests_timer_atomic_null
  NULL everywhere.
  Tests the following:
  - init and reset ignore NULL; start, stop, add, sub and both merges fail
  - elapsed answers 0 and running false
  - _ref of NULL is no timer
*/
bool
d_tests_timer_atomic_null(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MOST)                     \
    D_TEST_REQUIRE(d_tests_timer_atomic_null_##SFX());

    D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
