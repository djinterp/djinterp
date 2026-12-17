/*******************************************************************************
* djinterp [utility]                                      counter_tests_atomic.c
*
* The counter suite, block "atomic": counter_atomic.h's lock-free counters,
* each test once per type this build has an atomic for, alone and under
* eight threads. The suite's thread runner lives here.
*
*
* path:      /tests/djinterp/c/util/counter/counter_tests_atomic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.17
*******************************************************************************/

#include "./counter_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // dj_thread_func_t
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/counter/counter_atomic.h"  // dj_counter_atomic_u32
#include "../../../../../inc/djinterp/c/sync/datomic.h"  // dj_atomic_uint32
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // d_counter_ref_is_valid
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, INT8_MAX


// D_INTERNAL_TESTS_UMAX
//   macro: the unsigned type's maximum, the largest amount.
#define D_INTERNAL_TESTS_UMAX(U)  ((U)~(U)0)

/*
d_tests_counter_run_threads
  Starts every thread it can, then joins every one it started; a thread that
cannot start ends the starting.
*/
bool
d_tests_counter_run_threads(
    dj_thread_func_t _work,
    void*            _shared
)
{
    dj_thread_t threads[D_TESTS_COUNTER_THREADS];
    int         started = 0;
    bool        ok      = true;
    int         i;

    for (i = 0; i < D_TESTS_COUNTER_THREADS; ++i)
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
//   macro: makes d_tests_counter_atomic_init_<t>, the test of
// d_tests_counter_atomic_init for one type.
#define D_INTERNAL_TESTS_INIT(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_atomic_init_##SFX(void)                                       \
{                                                                             \
    static struct dj_counter_atomic_##SFX blank;                              \
    struct dj_counter_atomic_##SFX        counter;                            \
    struct dj_counter_##SFX               copy;                               \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&blank) == (T)0);           \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_delta(&blank) == 0);              \
                                                                              \
    d_counter_atomic_##SFX##_init(&counter,                                   \
                                  (T)(MIN));                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter) == (T)(MIN));     \
    d_counter_atomic_##SFX##_init(&counter,                                   \
                                  (T)(MAX));                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter) == (T)(MAX));     \
                                                                              \
    d_counter_atomic_##SFX##_init(&counter,                                   \
                                  (T)5);                                      \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_add(&counter,                     \
                                                (U)2));                       \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_snapshot(&counter,                \
                                                     &copy));                 \
    D_TEST_REQUIRE(copy.initial == (T)5);                                     \
    D_TEST_REQUIRE(copy.value == (T)7);                                       \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_TESTS_INIT)

/*
d_tests_counter_atomic_init
  init and the plain copy.
  Tests the following:
  - init sets the start and the value, at either extreme too
  - a snapshot is the plain counter with the same start and value
  - a counter of static storage is at 0 before any init
*/
bool
d_tests_counter_atomic_init(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_atomic_init_##SFX());

    D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_STEPS
//   macro: makes d_tests_counter_atomic_steps_<t>, the test of
// d_tests_counter_atomic_steps for one type.
#define D_INTERNAL_TESTS_STEPS(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_atomic_steps_##SFX(void)                                      \
{                                                                             \
    struct dj_counter_atomic_##SFX counter;                                   \
    struct dj_counter_atomic_##SFX other;                                     \
                                                                              \
    d_counter_atomic_##SFX##_init(&counter,                                   \
                                  (T)1);                                      \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_add(&counter,                     \
                                                (U)2));                       \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_add(&counter,                     \
                                                (U)0));                       \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_sub(&counter,                     \
                                                (U)1));                       \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter) == (T)2);         \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_delta(&counter) == 1);            \
                                                                              \
    d_counter_atomic_##SFX##_init(&counter,                                   \
                                  (T)((MAX) - 2));                            \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_add(&counter,                    \
                                                 (U)3));                      \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter) == (T)(MAX));     \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_at_max(&counter));                \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_add(&counter,                    \
                                                 (U)1));                      \
                                                                              \
    d_counter_atomic_##SFX##_init(&counter,                                   \
                                  (T)((MIN) + 2));                            \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_sub(&counter,                    \
                                                 (U)3));                      \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter) == (T)(MIN));     \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_at_min(&counter));                \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_add(&counter,                     \
                                                D_INTERNAL_TESTS_UMAX(U)));   \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter) == (T)(MAX));     \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_sub(&counter,                     \
                                                D_INTERNAL_TESTS_UMAX(U)));   \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter) == (T)(MIN));     \
                                                                              \
    d_counter_atomic_##SFX##_init(&other,                                     \
                                  (T)(MAX));                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_compare(&counter,                 \
                                                    &other) == -1);           \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_compare(&other,                   \
                                                    &counter) == 1);          \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_compare(&other,                   \
                                                    &other) == 0);            \
                                                                              \
    d_counter_atomic_##SFX##_reset(&counter);                                 \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&counter)                   \
                   == (T)((MIN) + 2));                                        \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_TESTS_STEPS)

/*
d_tests_counter_atomic_steps
  One thread, the plain counter's behaviour.
  Tests the following:
  - add and sub apply whole within the type, and saturate at its limits
    with the cut reported, at_max and at_min following
  - the whole range is one add of the unsigned maximum, and back
  - delta, compare and reset are the plain counter's
*/
bool
d_tests_counter_atomic_steps(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_atomic_steps_##SFX());

    D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_BOUNDED
//   macro: makes d_tests_counter_atomic_bounded_<t>, the test of
// d_tests_counter_atomic_bounded for one type.
#define D_INTERNAL_TESTS_BOUNDED(SFX, T, U, TYPE, CLASS, MIN, MAX)            \
static                                                                        \
bool                                                                          \
d_tests_counter_atomic_bounded_##SFX(void)                                    \
{                                                                             \
    struct dj_counter_atomic_##SFX##_bounded counter;                         \
    struct dj_counter_##SFX##_bounded        copy;                            \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_init(&counter,            \
                                                         (T)5,                \
                                                         (T)2,                \
                                                         (T)9));              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_lower(&counter)           \
                   == (T)2);                                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_upper(&counter)           \
                   == (T)9);                                                  \
                                                                              \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_bounded_add(&counter,            \
                                                         (U)10));             \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_value(&counter)           \
                   == (T)9);                                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_at_max(&counter));        \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_delta(&counter) == 4);    \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_bounded_sub(&counter,            \
                                                         (U)10));             \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_value(&counter)           \
                   == (T)2);                                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_at_min(&counter));        \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_snapshot(&counter,        \
                                                             &copy));         \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_lower(&copy) == (T)2);           \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(&copy) == (T)9);           \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&copy) == (T)2);           \
                                                                              \
    d_counter_atomic_##SFX##_bounded_reset(&counter);                         \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_value(&counter)           \
                   == (T)5);                                                  \
                                                                              \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_bounded_init(&counter,           \
                                                          (T)5,               \
                                                          (T)9,               \
                                                          (T)2));             \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_value(&counter)           \
                   == (T)0);                                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_lower(&counter)           \
                   == (T)(MIN));                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_upper(&counter)           \
                   == (T)(MAX));                                              \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_TESTS_BOUNDED)

/*
d_tests_counter_atomic_bounded
  The bounded atomic counter.
  Tests the following:
  - init keeps the start and the range, and refuses what counter.h's
    bounded init refuses, leaving it at 0 over the type's whole range
  - add and sub stop at the bounds, at_min and at_max following
  - a snapshot carries the bounds; reset returns to the start
*/
bool
d_tests_counter_atomic_bounded(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_atomic_bounded_##SFX());

    D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_MERGE
//   macro: makes d_tests_counter_atomic_merge_<t>, the test of
// d_tests_counter_atomic_merge for one type.
#define D_INTERNAL_TESTS_MERGE(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_atomic_merge_##SFX(void)                                      \
{                                                                             \
    struct dj_counter_atomic_##SFX           total;                           \
    struct dj_counter_atomic_##SFX           part;                            \
    struct dj_counter_atomic_##SFX##_bounded held;                            \
    struct dj_counter_atomic_##SFX##_bounded other;                           \
    struct dj_counter_##SFX                  mine;                            \
                                                                              \
    d_counter_atomic_##SFX##_init(&total,                                     \
                                  (T)1);                                      \
    d_counter_atomic_##SFX##_init(&part,                                      \
                                  (T)3);                                      \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_add(&part,                        \
                                                (U)4));                       \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_merge(&total,                     \
                                                  &part));                    \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&total) == (T)5);           \
                                                                              \
    d_counter_##SFX##_init(&mine,                                             \
                           (T)9);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&mine,                               \
                                         (U)3));                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_merge_counter(&total,             \
                                                          &mine));            \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&total) == (T)2);           \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_init(&held,               \
                                                         (T)5,                \
                                                         (T)0,                \
                                                         (T)20));             \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_add(&held,                \
                                                        (U)6));               \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_merge_bounded(&total,             \
                                                          &held));            \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&total) == (T)8);           \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_merge(&total,                     \
                                                  &total));                   \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&total) == (T)15);          \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_init(&other,              \
                                                         (T)1,                \
                                                         (T)0,                \
                                                         (T)10));             \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_merge(&other,             \
                                                          &held));            \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_value(&other) == (T)7);   \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_bounded_merge_unbounded(&other,  \
                                                                     &part)); \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_value(&other)             \
                   == (T)10);                                                 \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_merge_counter(&other,     \
                                                                  &mine));    \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_value(&other) == (T)7);   \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_TESTS_MERGE)

/*
d_tests_counter_atomic_merge
  Merging into an atomic counter.
  Tests the following:
  - merge, merge_bounded and merge_counter add an atomic, a bounded atomic
    and a plain source's movement, either sign
  - the bounded forms hold the movement in the destination's bounds
  - a counter merged into itself adds its movement once
*/
bool
d_tests_counter_atomic_merge(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_atomic_merge_##SFX());

    D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// dj_tests_counter_atomic_shared
//   struct: what the threads share: the counters, and a tally of the steps
// that applied whole.
struct dj_tests_counter_atomic_shared
{
    struct dj_counter_atomic_u32        sum;
    struct dj_counter_atomic_i8         small;
    struct dj_counter_atomic_i16_bounded held;
    struct dj_counter_atomic_i32        net;
    struct dj_counter_atomic_u32        small_whole;
    struct dj_counter_atomic_u32        held_whole;
    dj_atomic_uint32                    turn;
};

/**
 * @brief A thread's work: D_TESTS_COUNTER_STEPS steps on each counter.
 *
 * @param[in,out] _shared  the struct dj_tests_counter_atomic_shared.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_tests_counter_atomic_worker(
    void* _shared
)
{
    struct dj_tests_counter_atomic_shared* shared =
        (struct dj_tests_counter_atomic_shared*)_shared;
    // alternate threads add and sub on the net counter
    const bool is_up = (d_atomic_fetch_add_uint32(&shared->turn,
                                                  1u) % 2u)
                       == 0u;
    int        i;

    for (i = 0; i < D_TESTS_COUNTER_STEPS; ++i)
    {
        (void)d_counter_atomic_u32_add(&shared->sum,
                                       1);

        if (d_counter_atomic_i8_add(&shared->small,
                                    1))
        {
            (void)d_counter_atomic_u32_add(&shared->small_whole,
                                           1);
        }

        if (d_counter_atomic_i16_bounded_add(&shared->held,
                                             1))
        {
            (void)d_counter_atomic_u32_add(&shared->held_whole,
                                           1);
        }

        (void)( is_up ? d_counter_atomic_i32_add(&shared->net,
                                                 1)
                      : d_counter_atomic_i32_sub(&shared->net,
                                                 1) );
    }

    return D_THREAD_SUCCESS;
}

/*
d_tests_counter_atomic_threads
  Eight threads at once.
  Tests the following:
  - on a u32 counter, every step lands: the total is threads * steps
  - on an i8 counter steps saturate, and exactly the room the counter had
    applies whole across the threads: 127 of them, no more and no fewer
  - on a bounded i16 counter, the same within its bounds
  - four threads adding and four taking away cancel on an i32 counter
*/
bool
d_tests_counter_atomic_threads(void)
{
    static struct dj_tests_counter_atomic_shared shared;

    d_counter_atomic_u32_init(&shared.sum,
                              0);
    d_counter_atomic_i8_init(&shared.small,
                             0);
    D_TEST_REQUIRE(d_counter_atomic_i16_bounded_init(&shared.held,
                                                     0,
                                                     -5,
                                                     1000));
    d_counter_atomic_i32_init(&shared.net,
                              0);
    d_counter_atomic_u32_init(&shared.small_whole,
                              0);
    d_counter_atomic_u32_init(&shared.held_whole,
                              0);
    d_atomic_init_uint32(&shared.turn,
                         0u);

    D_TEST_REQUIRE(d_tests_counter_run_threads(
                       d_internal_tests_counter_atomic_worker,
                       &shared));

    D_TEST_REQUIRE(d_counter_atomic_u32_value(&shared.sum) ==
                   (uint32_t)D_TESTS_COUNTER_THREADS *
                   (uint32_t)D_TESTS_COUNTER_STEPS);

    D_TEST_REQUIRE(d_counter_atomic_i8_value(&shared.small) == INT8_MAX);
    D_TEST_REQUIRE(d_counter_atomic_u32_value(&shared.small_whole) ==
                   (uint32_t)INT8_MAX);

    D_TEST_REQUIRE(d_counter_atomic_i16_bounded_value(&shared.held) == 1000);
    D_TEST_REQUIRE(d_counter_atomic_u32_value(&shared.held_whole) == 1000u);

    // half the threads added and half took away, one at a time each
    D_TEST_REQUIRE(d_counter_atomic_i32_value(&shared.net) == 0);

    return true;
}

// D_INTERNAL_TESTS_NULL
//   macro: makes d_tests_counter_atomic_null_<t>, the test of
// d_tests_counter_atomic_null for one type.
#define D_INTERNAL_TESTS_NULL(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_atomic_null_##SFX(void)                                       \
{                                                                             \
    struct dj_counter_atomic_##SFX           counter;                         \
    struct dj_counter_atomic_##SFX##_bounded held;                            \
    struct dj_counter_##SFX                  copy;                            \
                                                                              \
    d_counter_atomic_##SFX##_init(&counter,                                   \
                                  (T)1);                                      \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_init(&held,               \
                                                         (T)1,                \
                                                         (T)0,                \
                                                         (T)9));              \
    d_counter_atomic_##SFX##_init(NULL,                                       \
                                  (T)1);                                      \
    d_counter_atomic_##SFX##_reset(NULL);                                     \
    d_counter_atomic_##SFX##_bounded_reset(NULL);                             \
                                                                              \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_add(NULL,                        \
                                                 (U)1));                      \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_sub(NULL,                        \
                                                 (U)1));                      \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_merge(NULL,                      \
                                                   &counter));                \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_merge(&counter,                  \
                                                   NULL));                    \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_merge_counter(&counter,          \
                                                           NULL));            \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_merge_bounded(&counter,          \
                                                           NULL));            \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_bounded_add(NULL,                \
                                                         (U)1));              \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_bounded_merge(&held,             \
                                                           NULL));            \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_bounded_init(NULL,               \
                                                          (T)1,               \
                                                          (T)0,               \
                                                          (T)9));             \
                                                                              \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(NULL) == (T)0);             \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_delta(NULL) == 0);                \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_upper(NULL)               \
                   == (T)(MAX));                                              \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_snapshot(NULL,                   \
                                                      &copy));                \
    D_TEST_REQUIRE( (copy.initial == (T)0) &&                                 \
                    (copy.value == (T)0) );                                   \
    D_TEST_REQUIRE(!d_counter_atomic_##SFX##_snapshot(&counter,               \
                                                      NULL));                 \
    D_TEST_REQUIRE(!d_counter_ref_is_valid(                                   \
                       d_counter_atomic_##SFX##_ref(NULL)));                  \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_TESTS_NULL)

/*
d_tests_counter_atomic_null
  NULL everywhere.
  Tests the following:
  - init and reset ignore NULL; add, sub and every merge fail
  - value and delta answer 0; a snapshot of NULL is zero-filled and fails
  - _ref of NULL is no counter
*/
bool
d_tests_counter_atomic_null(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_atomic_null_##SFX());

    D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
