/*******************************************************************************
* djinterp [utility]                                       counter_tests_mutex.c
*
* The counter suite, block "mutex": counter_mutex.h's guarded counters, each
* test once per type, alone and under eight threads.
*
*
* path:      /tests/djinterp/c/util/counter/counter_tests_mutex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.17
*******************************************************************************/

#include "./counter_tests.h"  // corresponding header

// std
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // d_counter_ref_add
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // dj_thread_result_t
#include "../../../../../inc/djinterp/c/util/counter/counter_mutex.h"  // d_counter_mutex_i64_add
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, UINT8_MAX


// D_INTERNAL_TESTS_UMAX
//   macro: the unsigned type's maximum, the largest amount.
#define D_INTERNAL_TESTS_UMAX(U)  ((U)~(U)0)

// D_INTERNAL_TESTS_LIFETIME
//   macro: makes d_tests_counter_mutex_lifetime_<t>, the test of
// d_tests_counter_mutex_lifetime for one type.
#define D_INTERNAL_TESTS_LIFETIME(SFX, T, U, TYPE, CLASS, MIN, MAX)           \
static                                                                        \
bool                                                                          \
d_tests_counter_mutex_lifetime_##SFX(void)                                    \
{                                                                             \
    struct dj_counter_mutex_##SFX           counter;                          \
    struct dj_counter_mutex_##SFX##_bounded held;                             \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&counter,                     \
                                                (T)4));                       \
    D_TEST_REQUIRE(counter.ready);                                            \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&counter) == (T)4);          \
    d_counter_mutex_##SFX##_destroy(&counter);                                \
    D_TEST_REQUIRE(!counter.ready);                                           \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_add(&counter,                     \
                                                (U)1));                       \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&counter) == (T)0);          \
    d_counter_mutex_##SFX##_destroy(&counter);                                \
                                                                              \
    memset(&counter,                                                          \
           0,                                                                 \
           sizeof(counter));                                                  \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_add(&counter,                     \
                                                (U)1));                       \
    D_TEST_REQUIRE(!d_counter_ref_add(d_counter_mutex_##SFX##_ref(&counter),  \
                                      1u));                                   \
                                                                              \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_bounded_init(&held,               \
                                                         (T)1,                \
                                                         (T)2,                \
                                                         (T)9));              \
    D_TEST_REQUIRE(!held.ready);                                              \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_bounded_add(&held,                \
                                                        (U)1));               \
    d_counter_mutex_##SFX##_bounded_destroy(&held);                           \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_init(&held,                \
                                                        (T)3,                 \
                                                        (T)2,                 \
                                                        (T)9));               \
    D_TEST_REQUIRE(held.ready);                                               \
    d_counter_mutex_##SFX##_bounded_destroy(&held);                           \
    D_TEST_REQUIRE(!held.ready);                                              \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_LIFETIME)

/*
d_tests_counter_mutex_lifetime
  Setting up and releasing.
  Tests the following:
  - init sets the counter and makes it ready
  - a destroyed counter, and a zero-filled one, are not ready: operations
    fail and queries answer 0; destroying twice is harmless
  - a bounded init that counter.h refuses makes no lock, and leaves the
    counter not ready
*/
bool
d_tests_counter_mutex_lifetime(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_mutex_lifetime_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_STEPS
//   macro: makes d_tests_counter_mutex_steps_<t>, the test of
// d_tests_counter_mutex_steps for one type.
#define D_INTERNAL_TESTS_STEPS(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_mutex_steps_##SFX(void)                                       \
{                                                                             \
    struct dj_counter_mutex_##SFX counter;                                    \
    struct dj_counter_mutex_##SFX other;                                      \
    struct dj_counter_##SFX       copy;                                       \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&counter,                     \
                                                (T)1));                       \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&other,                       \
                                                (T)(MAX)));                   \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_add(&counter,                      \
                                               (U)2));                        \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_sub(&counter,                      \
                                               (U)1));                        \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&counter) == (T)2);          \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_delta(&counter) == 1);             \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_snapshot(&counter,                 \
                                                    &copy));                  \
    D_TEST_REQUIRE( (copy.initial == (T)1) &&                                 \
                    (copy.value == (T)2) );                                   \
                                                                              \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_add(&counter,                     \
                                                D_INTERNAL_TESTS_UMAX(U)));   \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&counter) == (T)(MAX));      \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_at_max(&counter));                 \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_compare(&counter,                  \
                                                   &other) == 0);             \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_sub(&counter,                      \
                                               D_INTERNAL_TESTS_UMAX(U)));    \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&counter) == (T)(MIN));      \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_at_min(&counter));                 \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_sub(&counter,                     \
                                                (U)1));                       \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_compare(&counter,                  \
                                                   &other) == -1);            \
                                                                              \
    d_counter_mutex_##SFX##_reset(&counter);                                  \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&counter) == (T)1);          \
                                                                              \
    d_counter_mutex_##SFX##_destroy(&counter);                                \
    d_counter_mutex_##SFX##_destroy(&other);                                  \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_STEPS)

/*
d_tests_counter_mutex_steps
  One thread, the plain counter's behaviour.
  Tests the following:
  - add and sub apply whole within the type and saturate at its limits,
    with the cut reported and at_max or at_min following
  - delta, compare and reset are the plain counter's
  - a snapshot is the plain counter, start and value
*/
bool
d_tests_counter_mutex_steps(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_mutex_steps_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_BOUNDED
//   macro: makes d_tests_counter_mutex_bounded_<t>, the test of
// d_tests_counter_mutex_bounded for one type.
#define D_INTERNAL_TESTS_BOUNDED(SFX, T, U, TYPE, CLASS, MIN, MAX)            \
static                                                                        \
bool                                                                          \
d_tests_counter_mutex_bounded_##SFX(void)                                     \
{                                                                             \
    struct dj_counter_mutex_##SFX##_bounded counter;                          \
    struct dj_counter_##SFX##_bounded       copy;                             \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_init(&counter,             \
                                                        (T)5,                 \
                                                        (T)2,                 \
                                                        (T)9));               \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_lower(&counter) == (T)2);  \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_upper(&counter) == (T)9);  \
                                                                              \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_bounded_add(&counter,             \
                                                        (U)10));              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_value(&counter) == (T)9);  \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_at_max(&counter));         \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_delta(&counter) == 4);     \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_bounded_sub(&counter,             \
                                                        (U)10));              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_value(&counter) == (T)2);  \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_at_min(&counter));         \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_compare(&counter,          \
                                                           &counter) == 0);   \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_snapshot(&counter,         \
                                                            &copy));          \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_lower(&copy) == (T)2);           \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(&copy) == (T)9);           \
                                                                              \
    d_counter_mutex_##SFX##_bounded_reset(&counter);                          \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_value(&counter) == (T)5);  \
                                                                              \
    d_counter_mutex_##SFX##_bounded_destroy(&counter);                        \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_BOUNDED)

/*
d_tests_counter_mutex_bounded
  The bounded guarded counter.
  Tests the following:
  - init keeps the start and the range
  - add and sub stop at the bounds, at_min and at_max following
  - a snapshot carries the bounds; reset returns to the start
*/
bool
d_tests_counter_mutex_bounded(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_mutex_bounded_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_MERGE
//   macro: makes d_tests_counter_mutex_merge_<t>, the test of
// d_tests_counter_mutex_merge for one type.
#define D_INTERNAL_TESTS_MERGE(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_mutex_merge_##SFX(void)                                       \
{                                                                             \
    struct dj_counter_mutex_##SFX           total;                            \
    struct dj_counter_mutex_##SFX           part;                             \
    struct dj_counter_mutex_##SFX##_bounded held;                             \
    struct dj_counter_mutex_##SFX##_bounded other;                            \
    struct dj_counter_##SFX                 mine;                             \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&total,                       \
                                                (T)1));                       \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&part,                        \
                                                (T)3));                       \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_add(&part,                         \
                                               (U)4));                        \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_merge(&total,                      \
                                                 &part));                     \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&total) == (T)5);            \
                                                                              \
    d_counter_##SFX##_init(&mine,                                             \
                           (T)9);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&mine,                               \
                                         (U)3));                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_merge_counter(&total,              \
                                                         &mine));             \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&total) == (T)2);            \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_init(&held,                \
                                                        (T)5,                 \
                                                        (T)0,                 \
                                                        (T)20));              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_add(&held,                 \
                                                       (U)6));                \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_merge_bounded(&total,              \
                                                         &held));             \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&total) == (T)8);            \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_merge(&total,                      \
                                                 &total));                    \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&total) == (T)15);           \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_merge(&part,                       \
                                                 &total));                    \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_merge(&total,                      \
                                                 &part));                     \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&part) == (T)21);            \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&total) == (T)33);           \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_init(&other,               \
                                                        (T)1,                 \
                                                        (T)0,                 \
                                                        (T)10));              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_merge(&other,              \
                                                         &held));             \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_value(&other) == (T)7);    \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_bounded_merge_unbounded(&other,   \
                                                                    &part));  \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_value(&other) == (T)10);   \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_merge_counter(&other,      \
                                                                 &mine));     \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_value(&other) == (T)7);    \
                                                                              \
    d_counter_mutex_##SFX##_destroy(&total);                                  \
    d_counter_mutex_##SFX##_destroy(&part);                                   \
    d_counter_mutex_##SFX##_bounded_destroy(&held);                           \
    d_counter_mutex_##SFX##_bounded_destroy(&other);                          \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_MERGE)

/*
d_tests_counter_mutex_merge
  Merging into a guarded counter.
  Tests the following:
  - merge, merge_bounded and merge_counter add a guarded, a bounded guarded
    and a plain source's movement, either sign
  - a counter merged into itself adds its movement once, and two merged into
    each other each gain the other's
  - the bounded forms hold the movement in the destination's bounds
*/
bool
d_tests_counter_mutex_merge(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_mutex_merge_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// dj_tests_counter_mutex_shared
//   struct: what the threads share: the counters, and a tally of the steps
// that applied whole.
struct dj_tests_counter_mutex_shared
{
    struct dj_counter_mutex_i64         sum;
    struct dj_counter_mutex_u8          small;
    struct dj_counter_mutex_u16_bounded held;
    struct dj_counter_mutex_u32         small_whole;
    struct dj_counter_mutex_u32         held_whole;
};

/**
 * @brief A thread's work: D_TESTS_COUNTER_STEPS steps on each counter.
 *
 * @param[in,out] _shared  the struct dj_tests_counter_mutex_shared.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_tests_counter_mutex_worker(
    void* _shared
)
{
    struct dj_tests_counter_mutex_shared* shared =
        (struct dj_tests_counter_mutex_shared*)_shared;
    int i;

    for (i = 0; i < D_TESTS_COUNTER_STEPS; ++i)
    {
        (void)d_counter_mutex_i64_add(&shared->sum,
                                      1);

        if (d_counter_mutex_u8_add(&shared->small,
                                   1))
        {
            (void)d_counter_mutex_u32_add(&shared->small_whole,
                                          1);
        }

        if (d_counter_mutex_u16_bounded_add(&shared->held,
                                            1))
        {
            (void)d_counter_mutex_u32_add(&shared->held_whole,
                                          1);
        }
    }

    return D_THREAD_SUCCESS;
}

/*
d_tests_counter_mutex_threads
  Eight threads at once.
  Tests the following:
  - on an i64 counter, every step lands: the total is threads * steps
  - on a u8 counter steps saturate, and exactly the room the counter had
    applies whole across the threads: 255 of them
  - on a bounded u16 counter, the same within its bounds
*/
bool
d_tests_counter_mutex_threads(void)
{
    static struct dj_tests_counter_mutex_shared shared;
    bool                                        ok;

    D_TEST_REQUIRE(d_counter_mutex_i64_init(&shared.sum,
                                            0));
    D_TEST_REQUIRE(d_counter_mutex_u8_init(&shared.small,
                                           0));
    D_TEST_REQUIRE(d_counter_mutex_u16_bounded_init(&shared.held,
                                                    100,
                                                    100,
                                                    1100));
    D_TEST_REQUIRE(d_counter_mutex_u32_init(&shared.small_whole,
                                            0));
    D_TEST_REQUIRE(d_counter_mutex_u32_init(&shared.held_whole,
                                            0));

    ok = d_tests_counter_run_threads(d_internal_tests_counter_mutex_worker,
                                     &shared);

    D_TEST_REQUIRE(ok);
    D_TEST_REQUIRE(d_counter_mutex_i64_value(&shared.sum) ==
                   (int64_t)D_TESTS_COUNTER_THREADS *
                   (int64_t)D_TESTS_COUNTER_STEPS);
    D_TEST_REQUIRE(d_counter_mutex_u8_value(&shared.small) == UINT8_MAX);
    D_TEST_REQUIRE(d_counter_mutex_u32_value(&shared.small_whole) ==
                   (uint32_t)UINT8_MAX);
    D_TEST_REQUIRE(d_counter_mutex_u16_bounded_value(&shared.held) == 1100);
    D_TEST_REQUIRE(d_counter_mutex_u32_value(&shared.held_whole) == 1000u);

    d_counter_mutex_i64_destroy(&shared.sum);
    d_counter_mutex_u8_destroy(&shared.small);
    d_counter_mutex_u16_bounded_destroy(&shared.held);
    d_counter_mutex_u32_destroy(&shared.small_whole);
    d_counter_mutex_u32_destroy(&shared.held_whole);

    return true;
}

// D_INTERNAL_TESTS_NULL
//   macro: makes d_tests_counter_mutex_null_<t>, the test of
// d_tests_counter_mutex_null for one type.
#define D_INTERNAL_TESTS_NULL(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_mutex_null_##SFX(void)                                        \
{                                                                             \
    struct dj_counter_mutex_##SFX counter;                                    \
    struct dj_counter_##SFX       copy;                                       \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&counter,                     \
                                                (T)1));                       \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_init(NULL,                        \
                                                 (T)1));                      \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_bounded_init(NULL,                \
                                                         (T)1,                \
                                                         (T)0,                \
                                                         (T)9));              \
    d_counter_mutex_##SFX##_destroy(NULL);                                    \
    d_counter_mutex_##SFX##_reset(NULL);                                      \
                                                                              \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_add(NULL,                         \
                                                (U)1));                       \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_sub(NULL,                         \
                                                (U)1));                       \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_merge(NULL,                       \
                                                  &counter));                 \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_merge(&counter,                   \
                                                  NULL));                     \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_merge_counter(&counter,           \
                                                          NULL));             \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_merge_bounded(&counter,           \
                                                          NULL));             \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_bounded_add(NULL,                 \
                                                        (U)1));               \
                                                                              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(NULL) == (T)0);              \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_delta(NULL) == 0);                 \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_lower(NULL) == (T)(MIN));  \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_snapshot(NULL,                    \
                                                     &copy));                 \
    D_TEST_REQUIRE( (copy.initial == (T)0) &&                                 \
                    (copy.value == (T)0) );                                   \
    D_TEST_REQUIRE(!d_counter_mutex_##SFX##_snapshot(&counter,                \
                                                     NULL));                  \
    D_TEST_REQUIRE(!d_counter_ref_is_valid(                                   \
                       d_counter_mutex_##SFX##_ref(NULL)));                   \
                                                                              \
    d_counter_mutex_##SFX##_destroy(&counter);                                \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_NULL)

/*
d_tests_counter_mutex_null
  NULL everywhere.
  Tests the following:
  - init refuses NULL; destroy and reset ignore it
  - add, sub and every merge fail, with NULL on either side
  - queries answer 0; a snapshot of NULL is zero-filled and fails
  - _ref of NULL is no counter
*/
bool
d_tests_counter_mutex_null(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_mutex_null_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
