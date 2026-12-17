/*******************************************************************************
* djinterp [utility]                                         timer_tests_mutex.c
*
* The timer suite, block "mutex": timer_mutex.h's guarded timers, each test
* once per width, alone and under eight threads.
*
*
* path:      /tests/djinterp/c/util/timer/timer_tests_mutex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.17
*******************************************************************************/

#include "./timer_tests.h"  // corresponding header

// djinterp
#include "../../../../../inc/djinterp/c/util/counter/counter_atomic.h"  // tally
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // d_timer_ref_add
#include "../../../../../inc/djinterp/c/util/timer/timer_mutex.h"  // d_timer_mutex_us32_init
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // dj_thread_result_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t
// std
#include <string.h>  // memset


// D_INTERNAL_TESTS_LIFETIME
//   macro: makes d_tests_timer_mutex_lifetime_<t>, the test of
// d_tests_timer_mutex_lifetime for one type.
#define D_INTERNAL_TESTS_LIFETIME(SFX, U, TYPE, CLASS, CLOCK, MAX)            \
static                                                                        \
bool                                                                          \
d_tests_timer_mutex_lifetime_##SFX(void)                                      \
{                                                                             \
    struct dj_timer_mutex_##SFX timer;                                        \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_init(&timer));                       \
    D_TEST_REQUIRE(timer.ready);                                              \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_running(&timer));                   \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_add(&timer,                          \
                                             (U)4));                          \
    d_timer_mutex_##SFX##_destroy(&timer);                                    \
    D_TEST_REQUIRE(!timer.ready);                                             \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_add(&timer,                         \
                                              (U)1));                         \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_start_at(&timer,                    \
                                                   (U)1));                    \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&timer) == 0u);              \
    d_timer_mutex_##SFX##_destroy(&timer);                                    \
                                                                              \
    memset(&timer,                                                            \
           0,                                                                 \
           sizeof(timer));                                                    \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_start(&timer));                     \
    D_TEST_REQUIRE(!d_timer_ref_add(d_timer_mutex_##SFX##_ref(&timer),        \
                                    1u));                                     \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_LIFETIME)

/*
d_tests_timer_mutex_lifetime
  Setting up and releasing.
  Tests the following:
  - init stops the timer at zero and makes it ready
  - a destroyed timer, and a zero-filled one, are not ready: operations fail
    and queries answer 0; destroying twice is harmless
*/
bool
d_tests_timer_mutex_lifetime(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_mutex_lifetime_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_OPERATIONS
//   macro: makes d_tests_timer_mutex_operations_<t>, the test of
// d_tests_timer_mutex_operations for one type.
#define D_INTERNAL_TESTS_OPERATIONS(SFX, U, TYPE, CLASS, CLOCK, MAX)          \
static                                                                        \
bool                                                                          \
d_tests_timer_mutex_operations_##SFX(void)                                    \
{                                                                             \
    struct dj_timer_mutex_##SFX timer;                                        \
    struct dj_timer_##SFX       copy;                                         \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_init(&timer));                       \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_add(&timer,                          \
                                             (U)10));                         \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_start_at(&timer,                     \
                                                  (U)100));                   \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_start_at(&timer,                    \
                                                   (U)110));                  \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_running(&timer));                    \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_sub(&timer,                         \
                                              (U)50));                        \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed_at(&timer,                   \
                                                    (U)200)                   \
                   == 100u);                                                  \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_snapshot(&timer,                     \
                                                  &copy));                    \
    D_TEST_REQUIRE(d_timer_##SFX##_running(&copy));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed_at(&copy,                          \
                                              (U)200) == 100u);               \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_stop_at(&timer,                      \
                                                 (U)200));                    \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_stop_at(&timer,                     \
                                                  (U)300));                   \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&timer) == 100u);            \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_add(&timer,                         \
                                              (U)(MAX)));                     \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&timer) == (U)(MAX));        \
                                                                              \
    d_timer_mutex_##SFX##_reset(&timer);                                      \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&timer) == 0u);              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_start(&timer));                      \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_stop(&timer));                       \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_running(&timer));                   \
                                                                              \
    d_timer_mutex_##SFX##_destroy(&timer);                                    \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_OPERATIONS)

/*
d_tests_timer_mutex_operations
  timer.h's behaviour, exactly.
  Tests the following:
  - start, stop, elapsed and running as timer.h's, a second start refused
  - add and sub on a running timer move the closed time only, and saturate
    at the width's maximum and at zero, as timer.h's do
  - a snapshot is the plain timer; reset stops it at zero
  - the plain forms read the default clock
*/
bool
d_tests_timer_mutex_operations(void)
{
    struct dj_timer_mutex_us32 small;

    // a us32 interval across the wrap, as timer.h measures it
    D_TEST_REQUIRE(d_timer_mutex_us32_init(&small));
    D_TEST_REQUIRE(d_timer_mutex_us32_start_at(&small,
                                               0xFFFFFF00u));
    D_TEST_REQUIRE(d_timer_mutex_us32_stop_at(&small,
                                              0x100u));
    D_TEST_REQUIRE(d_timer_mutex_us32_elapsed(&small) == 0x200u);
    d_timer_mutex_us32_destroy(&small);

// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_mutex_operations_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_MERGE
//   macro: makes d_tests_timer_mutex_merge_<t>, the test of
// d_tests_timer_mutex_merge for one type.
#define D_INTERNAL_TESTS_MERGE(SFX, U, TYPE, CLASS, CLOCK, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_timer_mutex_merge_##SFX(void)                                         \
{                                                                             \
    struct dj_timer_mutex_##SFX total;                                        \
    struct dj_timer_mutex_##SFX part;                                         \
    struct dj_timer_##SFX       mine = { 0 };                                 \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_init(&total));                       \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_init(&part));                        \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_add(&total,                          \
                                             (U)3));                          \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_add(&part,                           \
                                             (U)7));                          \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_merge(&total,                        \
                                               &part));                       \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&total) == 10u);             \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_merge(&total,                        \
                                               &total));                      \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&total) == 20u);             \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_merge(&part,                         \
                                               &total));                      \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_merge(&total,                        \
                                               &part));                       \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&part) == 27u);              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&total) == 47u);             \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&mine,                            \
                                            (U)0));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&mine,                             \
                                           (U)3));                            \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_merge_timer(&total,                  \
                                                     &mine));                 \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&total) == 50u);             \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_compare(&total,                      \
                                                 &part) == 1);                \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_compare(NULL,                        \
                                                 &part) == -1);               \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_start_at(&part,                      \
                                                  (U)100));                   \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_merge_at(&total,                     \
                                                  &part,                      \
                                                  (U)103));                   \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&total) == 80u);             \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_compare_at(&total,                   \
                                                    &part,                    \
                                                    (U)153)                   \
                   == 0);                                                     \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&mine,                            \
                                            (U)10));                          \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_merge_timer_at(&total,               \
                                                        &mine,                \
                                                        (U)13));              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(&total) == 86u);             \
                                                                              \
    d_timer_mutex_##SFX##_destroy(&total);                                    \
    d_timer_mutex_##SFX##_destroy(&part);                                     \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_MERGE)

/*
d_tests_timer_mutex_merge
  Merging.
  Tests the following:
  - merge adds a guarded source's time; merge_timer a plain timer's; their
    _at forms count a running source's open interval to the reading given
  - a timer merged into itself doubles; two merged into each other each
    gain the other's time
  - compare orders by time so far, NULL as zero
*/
bool
d_tests_timer_mutex_merge(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_mutex_merge_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_LIMITED
//   macro: makes d_tests_timer_mutex_limited_<t>, the test of
// d_tests_timer_mutex_limited for one type.
#define D_INTERNAL_TESTS_LIMITED(SFX, U, TYPE, CLASS, CLOCK, MAX)             \
static                                                                        \
bool                                                                          \
d_tests_timer_mutex_limited_##SFX(void)                                       \
{                                                                             \
    struct dj_timer_mutex_##SFX##_limited timer;                              \
    struct dj_timer_ref                   ref;                                \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_limited_init(&timer,                 \
                                                      (U)100));               \
    D_TEST_REQUIRE(timer.base.ready);                                         \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_limited_limit(&timer) == 100u);      \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_start_at(&timer.base,                \
                                                  (U)1000));                  \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_limited_remaining_at(&timer,         \
                                                              (U)1030)        \
                   == 70u);                                                   \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_limited_expired_at(&timer,          \
                                                             (U)1099));       \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_limited_expired_at(&timer,           \
                                                            (U)1100));        \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_stop_at(&timer.base,                 \
                                                 (U)1250));                   \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_limited_expired(&timer));            \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_limited_remaining(&timer) == 0u);    \
                                                                              \
    ref = d_timer_mutex_##SFX##_limited_ref(&timer);                          \
    D_TEST_REQUIRE( (ref.ops == &dj_timer_mutex_ops) &&                        \
                    (ref.timer == &timer.base) );                             \
                                                                              \
    d_timer_mutex_##SFX##_limited_destroy(&timer);                            \
    D_TEST_REQUIRE(!timer.base.ready);                                        \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_limited_init(NULL,                  \
                                                       (U)1));                \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_LIMITED)

/*
d_tests_timer_mutex_limited
  The limited guarded timer.
  Tests the following:
  - init sets the limit and sets up the base
  - expired and remaining track the limit, open interval included
  - destroy releases the base; its reference is the base's, on the mutex
    table
*/
bool
d_tests_timer_mutex_limited(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_mutex_limited_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// dj_tests_timer_mutex_shared
//   struct: what the threads share.
struct dj_tests_timer_mutex_shared
{
    struct dj_timer_mutex_ns64   sum;
    struct dj_timer_mutex_ns64   toggled;
    struct dj_counter_atomic_u32 starts;
    struct dj_counter_atomic_u32 stops;
};

/**
 * @brief A thread's work: D_TESTS_TIMER_STEPS adds, and as many tries at a
 *        start and a stop.
 *
 * @param[in,out] _shared  the struct dj_tests_timer_mutex_shared.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_tests_timer_mutex_worker(
    void* _shared
)
{
    struct dj_tests_timer_mutex_shared* shared =
        (struct dj_tests_timer_mutex_shared*)_shared;
    int i;

    for (i = 0; i < D_TESTS_TIMER_STEPS; ++i)
    {
        (void)d_timer_mutex_ns64_add(&shared->sum,
                                     1u);

        if (d_timer_mutex_ns64_start_at(&shared->toggled,
                                        (uint64_t)i))
        {
            (void)d_counter_atomic_u32_add(&shared->starts,
                                           1u);
        }

        if (d_timer_mutex_ns64_stop_at(&shared->toggled,
                                       (uint64_t)i))
        {
            (void)d_counter_atomic_u32_add(&shared->stops,
                                           1u);
        }
    }

    return D_THREAD_SUCCESS;
}

/*
d_tests_timer_mutex_threads
  Eight threads at once.
  Tests the following:
  - adds from every thread land: the time is threads * steps
  - threads starting and stopping one timer: every start that succeeded
    was met by one stop that did, but for one still open
*/
bool
d_tests_timer_mutex_threads(void)
{
    static struct dj_tests_timer_mutex_shared shared;
    uint32_t                                  starts;
    uint32_t                                  stops;

    D_TEST_REQUIRE(d_timer_mutex_ns64_init(&shared.sum));
    D_TEST_REQUIRE(d_timer_mutex_ns64_init(&shared.toggled));
    d_counter_atomic_u32_init(&shared.starts,
                              0u);
    d_counter_atomic_u32_init(&shared.stops,
                              0u);

    D_TEST_REQUIRE(d_tests_timer_run_threads(
                       d_internal_tests_timer_mutex_worker,
                       &shared));

    D_TEST_REQUIRE(d_timer_mutex_ns64_elapsed(&shared.sum) ==
                   (uint64_t)D_TESTS_TIMER_THREADS *
                   (uint64_t)D_TESTS_TIMER_STEPS);

    starts = d_counter_atomic_u32_value(&shared.starts);
    stops  = d_counter_atomic_u32_value(&shared.stops);
    D_TEST_REQUIRE(starts > 0u);
    D_TEST_REQUIRE(starts - stops ==
                   (d_timer_mutex_ns64_running(&shared.toggled) ? 1u : 0u));

    d_timer_mutex_ns64_destroy(&shared.sum);
    d_timer_mutex_ns64_destroy(&shared.toggled);

    return true;
}

// D_INTERNAL_TESTS_NULL
//   macro: makes d_tests_timer_mutex_null_<t>, the test of
// d_tests_timer_mutex_null for one type.
#define D_INTERNAL_TESTS_NULL(SFX, U, TYPE, CLASS, CLOCK, MAX)                \
static                                                                        \
bool                                                                          \
d_tests_timer_mutex_null_##SFX(void)                                          \
{                                                                             \
    struct dj_timer_mutex_##SFX timer;                                        \
    struct dj_timer_##SFX       copy;                                         \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_init(&timer));                       \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_init(NULL));                        \
    d_timer_mutex_##SFX##_destroy(NULL);                                      \
    d_timer_mutex_##SFX##_reset(NULL);                                        \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_start(NULL));                       \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_stop_at(NULL,                       \
                                                  (U)1));                     \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_add(NULL,                           \
                                              (U)1));                         \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_sub(NULL,                           \
                                              (U)1));                         \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_merge(NULL,                         \
                                                &timer));                     \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_merge(&timer,                       \
                                                NULL));                       \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_merge_timer(&timer,                 \
                                                      NULL));                 \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_elapsed(NULL) == 0u);                \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_running(NULL));                     \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_snapshot(NULL,                      \
                                                   &copy));                   \
    D_TEST_REQUIRE( (!copy.running) &&                                        \
                    (copy.elapsed == 0u) );                                   \
    D_TEST_REQUIRE(!d_timer_mutex_##SFX##_snapshot(&timer,                    \
                                                   NULL));                    \
    D_TEST_REQUIRE(!d_timer_ref_is_valid(d_timer_mutex_##SFX##_ref(NULL)));   \
                                                                              \
    d_timer_mutex_##SFX##_destroy(&timer);                                    \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_NULL)

/*
d_tests_timer_mutex_null
  NULL everywhere.
  Tests the following:
  - init refuses NULL; destroy and reset ignore it
  - start, stop, add, sub and both merges fail
  - queries answer 0; a snapshot of NULL is a stopped zero timer, and fails
  - _ref of NULL is no timer
*/
bool
d_tests_timer_mutex_null(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_mutex_null_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
