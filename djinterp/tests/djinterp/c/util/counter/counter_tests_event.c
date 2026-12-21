/*******************************************************************************
* djinterp [utility]                                       counter_tests_event.c
*
* The counter suite, block "event": counter_event.h's bindings, fired through
* a real dispatcher from the event core, on counters of several types and
* every kind.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/counter/counter_tests_event.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./counter_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_u8
#include "../../../../../inc/djinterp/c/util/counter/counter_atomic.h"  // dj_counter_atomic_i64
#include "../../../../../inc/djinterp/c/util/counter/counter_mutex.h"  // dj_counter_mutex_u16_bounded
#include "../../../../../inc/djinterp/c/util/counter/counter_event.h"  // dj_counter_event
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/event/event_dispatcher_common.h"  // dj_event_dispatcher
#include "../../../../../inc/djinterp/c/event/event_common.h"  // dj_handler_id
#include "../../../../../inc/djinterp/c/event/event_handler_common.h"  // dj_event_step
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MIN


// D_TESTS_COUNTER_KEY_HIT
//   constant: the hit event's key. The keys are the events the tests count. Any
// keys would do, the event core's name hashes (d_event_key_of_name) among them;
// small numbers read better in a failure.
#define D_TESTS_COUNTER_KEY_HIT    ((dj_event_key)101)
// D_TESTS_COUNTER_KEY_MISS
//   constant: the miss event's key.
#define D_TESTS_COUNTER_KEY_MISS   ((dj_event_key)102)
// D_TESTS_COUNTER_KEY_UNDO
//   constant: the undo event's key.
#define D_TESTS_COUNTER_KEY_UNDO   ((dj_event_key)103)
// D_TESTS_COUNTER_KEY_BYTES
//   constant: the bytes event's key.
#define D_TESTS_COUNTER_KEY_BYTES  ((dj_event_key)104)
// D_TESTS_COUNTER_KEY_CLEAR
//   constant: the clear event's key.
#define D_TESTS_COUNTER_KEY_CLEAR  ((dj_event_key)105)

/*
d_tests_counter_event_init
  The one init function, over every kind.
  Tests the following:
  - init sets the target, the operation and the amount
  - the target carries its kind's table and its type, so one binding type
    aims at any counter
*/
bool
d_tests_counter_event_init(void)
{
    struct dj_counter_u8    plain   = { 0 };
    struct dj_counter_event binding = { 0 };

    struct dj_counter_atomic_i64 shared;  // filled before it is read
    d_counter_atomic_i64_init(&shared,
                              0);
    struct dj_counter_mutex_u16_bounded guarded;  // filled before it is read
    D_TEST_REQUIRE(d_counter_mutex_u16_bounded_init(&guarded,
                                                    1,
                                                    0,
                                                    9));

    d_counter_event_init(&binding,
                         d_counter_u8_ref(&plain),
                         D_COUNTER_EVENT_DECREMENT,
                         7);
    D_TEST_REQUIRE(binding.target.counter == &plain);
    D_TEST_REQUIRE(binding.target.ops == &dj_counter_plain_ops);
    D_TEST_REQUIRE(binding.target.type == (unsigned char)D_COUNTER_U8);
    D_TEST_REQUIRE(binding.op == D_COUNTER_EVENT_DECREMENT);
    D_TEST_REQUIRE(binding.amount == 7);

    d_counter_event_init(&binding,
                         d_counter_atomic_i64_ref(&shared),
                         D_COUNTER_EVENT_RESET,
                         0);
    D_TEST_REQUIRE(binding.target.counter == &shared);
    D_TEST_REQUIRE(binding.target.ops == &dj_counter_atomic_ops);
    D_TEST_REQUIRE(binding.target.type == (unsigned char)D_COUNTER_I64);
    D_TEST_REQUIRE(binding.op == D_COUNTER_EVENT_RESET);

    d_counter_event_init(&binding,
                         d_counter_mutex_u16_bounded_ref(&guarded),
                         D_COUNTER_EVENT_INCREMENT,
                         1);
    D_TEST_REQUIRE(binding.target.ops == &dj_counter_mutex_bounded_ops);

    d_counter_mutex_u16_bounded_destroy(&guarded);

    return true;
}

/*
d_tests_counter_event_counts
  Counting an event.
  Tests the following:
  - each firing of the bound key moves the counter by the amount
  - firing another key moves nothing
  - after unbinding, firing moves nothing
*/
bool
d_tests_counter_event_counts(void)
{
    struct dj_event_dispatcher dispatcher = { 0 };
    struct dj_counter_u16      hits       = { 0 };
    struct dj_counter_event    binding    = { 0 };
    dj_handler_id              id         = D_HANDLER_ID_NULL;

    D_TEST_REQUIRE(d_event_dispatcher_init(&dispatcher,
                                           0,
                                           0,
                                           0,
                                           0) ==
                   D_EVENT_OK);

    d_counter_event_init(&binding,
                         d_counter_u16_ref(&hits),
                         D_COUNTER_EVENT_INCREMENT,
                         2);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_HIT,
                                           d_counter_event_step(&binding),
                                           NULL,
                                           &id) == D_EVENT_OK);
    D_TEST_REQUIRE(id != D_HANDLER_ID_NULL);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_HIT,
                                  NULL);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_HIT,
                                  NULL);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_MISS,
                                  NULL);
    D_TEST_REQUIRE(d_counter_u16_value(&hits) == 4);

    D_TEST_REQUIRE(d_event_dispatcher_unbind(&dispatcher,
                                             id) ==
                   D_EVENT_OK);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_HIT,
                                  NULL);
    D_TEST_REQUIRE(d_counter_u16_value(&hits) == 4);

    d_event_dispatcher_dispose(&dispatcher);

    return true;
}

/*
d_tests_counter_event_operations
  The operations.
  Tests the following:
  - DECREMENT moves down by the amount; INCREMENT by a negative amount
    moves down too
  - ADD moves by the int64_t the payload holds, either sign, and a NULL
    payload moves nothing
  - RESET returns the counter to its start
*/
bool
d_tests_counter_event_operations(void)
{
    struct dj_event_dispatcher dispatcher = { 0 };
    struct dj_counter_event    undo       = { 0 };
    struct dj_counter_event    back       = { 0 };
    struct dj_counter_event    bytes      = { 0 };
    struct dj_counter_event    clear      = { 0 };
    int64_t                    size       = 40;

    D_TEST_REQUIRE(d_event_dispatcher_init(&dispatcher,
                                           0,
                                           0,
                                           0,
                                           0) ==
                   D_EVENT_OK);

    struct dj_counter_i32 tally;  // filled before it is read
    d_counter_i32_init(&tally,
                       10);
    d_counter_event_init(&undo,
                         d_counter_i32_ref(&tally),
                         D_COUNTER_EVENT_DECREMENT,
                         3);
    d_counter_event_init(&back,
                         d_counter_i32_ref(&tally),
                         D_COUNTER_EVENT_INCREMENT,
                         -4);
    d_counter_event_init(&bytes,
                         d_counter_i32_ref(&tally),
                         D_COUNTER_EVENT_ADD,
                         0);
    d_counter_event_init(&clear,
                         d_counter_i32_ref(&tally),
                         D_COUNTER_EVENT_RESET,
                         0);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_UNDO,
                                           d_counter_event_step(&undo),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_MISS,
                                           d_counter_event_step(&back),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_BYTES,
                                           d_counter_event_step(&bytes),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_CLEAR,
                                           d_counter_event_step(&clear),
                                           NULL,
                                           NULL) == D_EVENT_OK);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_UNDO,
                                  NULL);
    D_TEST_REQUIRE(d_counter_i32_value(&tally) == 7);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_MISS,
                                  NULL);
    D_TEST_REQUIRE(d_counter_i32_value(&tally) == 3);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_BYTES,
                                  &size);
    D_TEST_REQUIRE(d_counter_i32_value(&tally) == 43);
    size = -50;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_BYTES,
                                  &size);
    D_TEST_REQUIRE(d_counter_i32_value(&tally) == -7);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_BYTES,
                                  NULL);
    D_TEST_REQUIRE(d_counter_i32_value(&tally) == -7);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_CLEAR,
                                  NULL);
    D_TEST_REQUIRE(d_counter_i32_value(&tally) == 10);

    d_event_dispatcher_dispose(&dispatcher);

    return true;
}

/*
d_tests_counter_event_extremes
  INT64_MIN, which has no negation.
  Tests the following:
  - DECREMENT by INT64_MIN moves up by 2^63, and saturates where that is
    past the counter's maximum
  - INCREMENT by INT64_MIN moves down by 2^63
  - ADD of INT64_MIN to a u64 counter at its maximum lands on 2^63 - 1
  - a cut step still passes the event on
*/
bool
d_tests_counter_event_extremes(void)
{
    struct dj_counter_i64   wide    = { 0 };
    struct dj_counter_event binding = { 0 };
    int64_t                 lowest  = INT64_MIN;

    d_counter_event_init(&binding,
                         d_counter_i64_ref(&wide),
                         D_COUNTER_EVENT_DECREMENT,
                         INT64_MIN);
    D_TEST_REQUIRE(d_counter_event_apply(NULL,
                                         &binding) == D_VERDICT_PASS);
    D_TEST_REQUIRE(d_counter_i64_value(&wide) == INT64_MAX);

    d_counter_event_init(&binding,
                         d_counter_i64_ref(&wide),
                         D_COUNTER_EVENT_INCREMENT,
                         INT64_MIN);
    (void)d_counter_event_apply(NULL,
                                &binding);
    D_TEST_REQUIRE(d_counter_i64_value(&wide) == -1);

    struct dj_counter_u64 high;  // filled before it is read
    d_counter_u64_init(&high,
                       UINT64_MAX);
    d_counter_event_init(&binding,
                         d_counter_u64_ref(&high),
                         D_COUNTER_EVENT_ADD,
                         0);
    (void)d_counter_event_apply(&lowest,
                                &binding);
    D_TEST_REQUIRE(d_counter_u64_value(&high) == (uint64_t)INT64_MAX);

    return true;
}

/*
d_tests_counter_event_kinds
  One key, every kind.
  Tests the following:
  - one key bound to a plain, an atomic and a guarded counter moves all
    three on each firing, each by its own amount
  - a counter at its bound still lets the bindings after it run
*/
bool
d_tests_counter_event_kinds(void)
{
    struct dj_event_dispatcher dispatcher = { 0 };
    struct dj_counter_event    cap_hit    = { 0 };
    struct dj_counter_event    shared_hit = { 0 };
    struct dj_counter_event    guard_hit  = { 0 };

    D_TEST_REQUIRE(d_event_dispatcher_init(&dispatcher,
                                           0,
                                           0,
                                           0,
                                           0) ==
                   D_EVENT_OK);
    struct dj_counter_u8_bounded capped;  // filled before it is read
    D_TEST_REQUIRE(d_counter_u8_bounded_init(&capped,
                                             0,
                                             0,
                                             1));
    struct dj_counter_atomic_i16 shared;  // filled before it is read
    d_counter_atomic_i16_init(&shared,
                              0);
    struct dj_counter_mutex_u32 guarded;  // filled before it is read
    D_TEST_REQUIRE(d_counter_mutex_u32_init(&guarded,
                                            0));

    d_counter_event_init(&cap_hit,
                         d_counter_u8_bounded_ref(&capped),
                         D_COUNTER_EVENT_INCREMENT,
                         1);
    d_counter_event_init(&shared_hit,
                         d_counter_atomic_i16_ref(&shared),
                         D_COUNTER_EVENT_DECREMENT,
                         2);
    d_counter_event_init(&guard_hit,
                         d_counter_mutex_u32_ref(&guarded),
                         D_COUNTER_EVENT_INCREMENT,
                         3);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_HIT,
                                           d_counter_event_step(&cap_hit),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_HIT,
                                           d_counter_event_step(&shared_hit),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_COUNTER_KEY_HIT,
                                           d_counter_event_step(&guard_hit),
                                           NULL,
                                           NULL) == D_EVENT_OK);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_HIT,
                                  NULL);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_HIT,
                                  NULL);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_COUNTER_KEY_HIT,
                                  NULL);

    D_TEST_REQUIRE(d_counter_u8_bounded_value(&capped) == 1);
    D_TEST_REQUIRE(d_counter_atomic_i16_value(&shared) == -6);
    D_TEST_REQUIRE(d_counter_mutex_u32_value(&guarded) == 9u);

    d_counter_mutex_u32_destroy(&guarded);
    d_event_dispatcher_dispose(&dispatcher);

    return true;
}

/*
d_tests_counter_event_null
  The edges.
  Tests the following:
  - the step on a NULL binding, one with no target, or one whose operation is
    outside the enum passes and does nothing
  - the step is d_counter_event_apply over the binding
  - init on NULL does nothing
*/
bool
d_tests_counter_event_null(void)
{
    struct dj_counter_u32   counter = { 0 };
    struct dj_counter_event binding = { 0 };

    d_counter_event_init(&binding,
                         d_counter_u32_ref(NULL),
                         D_COUNTER_EVENT_INCREMENT,
                         1);
    D_TEST_REQUIRE(!d_counter_ref_is_valid(binding.target));
    D_TEST_REQUIRE(d_counter_event_apply(NULL,
                                         NULL) == D_VERDICT_PASS);
    D_TEST_REQUIRE(d_counter_event_apply(NULL,
                                         &binding) == D_VERDICT_PASS);

    d_counter_event_init(&binding,
                         d_counter_u32_ref(&counter),
                         (enum dj_counter_event_op)99,
                         1);
    D_TEST_REQUIRE(d_counter_event_apply(NULL,
                                         &binding) == D_VERDICT_PASS);
    D_TEST_REQUIRE(d_counter_u32_value(&counter) == 0u);

    struct dj_event_step step = d_counter_event_step(&binding);
    D_TEST_REQUIRE(step.fn == d_counter_event_apply);
    D_TEST_REQUIRE(step.state == &binding);

    d_counter_event_init(NULL,
                         d_counter_u32_ref(&counter),
                         D_COUNTER_EVENT_RESET,
                         0);

    return true;
}
