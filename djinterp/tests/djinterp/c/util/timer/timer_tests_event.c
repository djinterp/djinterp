/*******************************************************************************
* djinterp [utility]                                         timer_tests_event.c
*
* The timer suite, block "event": timer_event.h's bindings, fired through a
* real dispatcher from the event core, on timers of both widths and every
* kind. The occurrences carry their readings, so every span is exact.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/timer/timer_tests_event.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "./timer_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/timer/timer.h"    // dj_timer_us32
#include "../../../../../inc/djinterp/c/util/timer/timer_atomic.h"  // dj_timer_atomic_us32
#include "../../../../../inc/djinterp/c/util/timer/timer_mutex.h"  // dj_timer_mutex_ns64
#include "../../../../../inc/djinterp/c/util/timer/timer_event.h"  // dj_timer_event
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // D_COUNTER_U32
#include "../../../../../inc/djinterp/c/event/event_dispatcher_common.h"  // dj_event_dispatcher
#include "../../../../../inc/djinterp/c/event/event_common.h"  // D_EVENT_OK
#include "../../../../../inc/djinterp/c/event/event_handler_common.h"  // dj_event_step
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, INT64_MIN


// D_TESTS_TIMER_KEY_OPEN
//   constant: the open event's key. The keys are the events the tests time.
#define D_TESTS_TIMER_KEY_OPEN   ((dj_event_key)201)
// D_TESTS_TIMER_KEY_CLOSE
//   constant: the close event's key.
#define D_TESTS_TIMER_KEY_CLOSE  ((dj_event_key)202)
// D_TESTS_TIMER_KEY_MORE
//   constant: the more event's key.
#define D_TESTS_TIMER_KEY_MORE   ((dj_event_key)203)
// D_TESTS_TIMER_KEY_LESS
//   constant: the less event's key.
#define D_TESTS_TIMER_KEY_LESS   ((dj_event_key)204)
// D_TESTS_TIMER_KEY_TOOK
//   constant: the took event's key.
#define D_TESTS_TIMER_KEY_TOOK   ((dj_event_key)205)
// D_TESTS_TIMER_KEY_CLEAR
//   constant: the clear event's key.
#define D_TESTS_TIMER_KEY_CLEAR  ((dj_event_key)206)

/*
d_tests_timer_event_init
  The one init function, over every kind.
  Tests the following:
  - init sets the target, the operation and the amount
  - the target carries its kind's table and its width
*/
bool
d_tests_timer_event_init(void)
{
    struct dj_timer_us32  plain   = { 0 };
    struct dj_timer_event binding = { 0 };

    struct dj_timer_atomic_us32 shared;  // filled before it is read
    d_timer_atomic_us32_init(&shared);
    struct dj_timer_mutex_ns64 guarded;  // filled before it is read
    D_TEST_REQUIRE(d_timer_mutex_ns64_init(&guarded));

    d_timer_event_init(&binding,
                       d_timer_us32_ref(&plain),
                       D_TIMER_EVENT_DECREMENT,
                       7);
    D_TEST_REQUIRE(binding.target.timer == &plain);
    D_TEST_REQUIRE(binding.target.ops == &dj_timer_plain_ops);
    D_TEST_REQUIRE(binding.target.type == (unsigned char)D_COUNTER_U32);
    D_TEST_REQUIRE(binding.op == D_TIMER_EVENT_DECREMENT);
    D_TEST_REQUIRE(binding.amount == 7);

    d_timer_event_init(&binding,
                       d_timer_atomic_us32_ref(&shared),
                       D_TIMER_EVENT_START,
                       0);
    D_TEST_REQUIRE(binding.target.ops == &dj_timer_atomic_ops);

    d_timer_event_init(&binding,
                       d_timer_mutex_ns64_ref(&guarded),
                       D_TIMER_EVENT_RESET,
                       0);
    D_TEST_REQUIRE(binding.target.ops == &dj_timer_mutex_ops);
    D_TEST_REQUIRE(binding.target.type == (unsigned char)D_COUNTER_U64);

    d_timer_mutex_ns64_destroy(&guarded);

    return true;
}

/*
d_tests_timer_event_span
  Timing between two events.
  Tests the following:
  - START on one key and STOP on another time the span between the
    readings the occurrences carry
  - spans accumulate
  - a second START while running, or a STOP while stopped, changes nothing
  - with no reading, START and STOP read the default clock
*/
bool
d_tests_timer_event_span(void)
{
    struct dj_event_dispatcher dispatcher = { 0 };
    struct dj_timer_ns64       span       = { 0 };
    struct dj_timer_event      open       = { 0 };
    struct dj_timer_event      close      = { 0 };
    uint64_t                   now        = 100;

    D_TEST_REQUIRE(d_event_dispatcher_init(&dispatcher,
                                           0,
                                           0,
                                           0,
                                           0) ==
                   D_EVENT_OK);

    d_timer_event_init(&open,
                       d_timer_ns64_ref(&span),
                       D_TIMER_EVENT_START,
                       0);
    d_timer_event_init(&close,
                       d_timer_ns64_ref(&span),
                       D_TIMER_EVENT_STOP,
                       0);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_OPEN,
                                           d_timer_event_step(&open),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_CLOSE,
                                           d_timer_event_step(&close),
                                           NULL,
                                           NULL) == D_EVENT_OK);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_OPEN,
                                  &now);
    now = 160;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_OPEN,
                                  &now);
    now = 175;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_CLOSE,
                                  &now);
    D_TEST_REQUIRE(d_timer_ns64_elapsed(&span) == 75u);

    now = 500;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_CLOSE,
                                  &now);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_OPEN,
                                  &now);
    now = 525;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_CLOSE,
                                  &now);
    D_TEST_REQUIRE(d_timer_ns64_elapsed(&span) == 100u);

    // the default clock, when the occurrence carries no reading
    d_timer_ns64_reset(&span);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_OPEN,
                                  NULL);
    D_TEST_REQUIRE(d_timer_ns64_running(&span));
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_CLOSE,
                                  NULL);
    D_TEST_REQUIRE(!d_timer_ns64_running(&span));
    D_TEST_REQUIRE(d_timer_ns64_elapsed(&span) < 60000000000ull);

    d_event_dispatcher_dispose(&dispatcher);

    return true;
}

/*
d_tests_timer_event_operations
  The other operations, in the timer's own unit.
  Tests the following:
  - INCREMENT and DECREMENT move by the amount, either sign, INT64_MIN
    included
  - ADD moves by the int64_t the payload holds, and a NULL payload moves
    nothing
  - RESET stops the timer at zero
*/
bool
d_tests_timer_event_operations(void)
{
    struct dj_event_dispatcher dispatcher = { 0 };
    struct dj_timer_us32       timer      = { 0 };
    struct dj_timer_event      more       = { 0 };
    struct dj_timer_event      less       = { 0 };
    struct dj_timer_event      took       = { 0 };
    struct dj_timer_event      clear      = { 0 };
    int64_t                    amount     = 40;

    D_TEST_REQUIRE(d_event_dispatcher_init(&dispatcher,
                                           0,
                                           0,
                                           0,
                                           0) ==
                   D_EVENT_OK);

    d_timer_event_init(&more,
                       d_timer_us32_ref(&timer),
                       D_TIMER_EVENT_INCREMENT,
                       25);
    d_timer_event_init(&less,
                       d_timer_us32_ref(&timer),
                       D_TIMER_EVENT_DECREMENT,
                       10);
    d_timer_event_init(&took,
                       d_timer_us32_ref(&timer),
                       D_TIMER_EVENT_ADD,
                       0);
    d_timer_event_init(&clear,
                       d_timer_us32_ref(&timer),
                       D_TIMER_EVENT_RESET,
                       0);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_MORE,
                                           d_timer_event_step(&more),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_LESS,
                                           d_timer_event_step(&less),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_TOOK,
                                           d_timer_event_step(&took),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_CLEAR,
                                           d_timer_event_step(&clear),
                                           NULL,
                                           NULL) == D_EVENT_OK);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_MORE,
                                  NULL);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_LESS,
                                  NULL);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == 15u);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_TOOK,
                                  &amount);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == 55u);
    amount = -50;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_TOOK,
                                  &amount);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == 5u);
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_TOOK,
                                  NULL);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == 5u);

    // DECREMENT by a negative amount adds; INT64_MIN adds 2^63, saturating
    less.amount = -3;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_LESS,
                                  NULL);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == 8u);
    less.amount = INT64_MIN;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_LESS,
                                  NULL);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == UINT32_MAX);
    more.amount = INT64_MIN;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_MORE,
                                  NULL);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == 0u);

    D_TEST_REQUIRE(d_timer_us32_start_at(&timer,
                                         10u));
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_CLEAR,
                                  NULL);
    D_TEST_REQUIRE(!d_timer_us32_running(&timer));
    D_TEST_REQUIRE(d_timer_us32_elapsed(&timer) == 0u);

    d_event_dispatcher_dispose(&dispatcher);

    return true;
}

/*
d_tests_timer_event_kinds
  One key, every kind.
  Tests the following:
  - one key bound to a plain, an atomic and a guarded timer acts on all
    three, each in its own unit
  - a timer already running lets the bindings after it run
*/
bool
d_tests_timer_event_kinds(void)
{
    struct dj_event_dispatcher dispatcher = { 0 };
    struct dj_timer_us32       plain      = { 0 };
    struct dj_timer_event      plain_on   = { 0 };
    struct dj_timer_event      shared_on  = { 0 };
    struct dj_timer_event      guard_on   = { 0 };
    struct dj_timer_event      plain_off  = { 0 };
    struct dj_timer_event      shared_off = { 0 };
    struct dj_timer_event      guard_off  = { 0 };
    uint64_t                   now        = 1000;

    D_TEST_REQUIRE(d_event_dispatcher_init(&dispatcher,
                                           0,
                                           0,
                                           0,
                                           0) ==
                   D_EVENT_OK);
    struct dj_timer_atomic_us32 shared;  // filled before it is read
    d_timer_atomic_us32_init(&shared);
    struct dj_timer_mutex_ns64 guarded;  // filled before it is read
    D_TEST_REQUIRE(d_timer_mutex_ns64_init(&guarded));
    D_TEST_REQUIRE(d_timer_us32_start_at(&plain,
                                         900u));

    d_timer_event_init(&plain_on,
                       d_timer_us32_ref(&plain),
                       D_TIMER_EVENT_START,
                       0);
    d_timer_event_init(&shared_on,
                       d_timer_atomic_us32_ref(&shared),
                       D_TIMER_EVENT_START,
                       0);
    d_timer_event_init(&guard_on,
                       d_timer_mutex_ns64_ref(&guarded),
                       D_TIMER_EVENT_START,
                       0);
    d_timer_event_init(&plain_off,
                       d_timer_us32_ref(&plain),
                       D_TIMER_EVENT_STOP,
                       0);
    d_timer_event_init(&shared_off,
                       d_timer_atomic_us32_ref(&shared),
                       D_TIMER_EVENT_STOP,
                       0);
    d_timer_event_init(&guard_off,
                       d_timer_mutex_ns64_ref(&guarded),
                       D_TIMER_EVENT_STOP,
                       0);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_OPEN,
                                           d_timer_event_step(&plain_on),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_OPEN,
                                           d_timer_event_step(&shared_on),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_OPEN,
                                           d_timer_event_step(&guard_on),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_CLOSE,
                                           d_timer_event_step(&plain_off),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_CLOSE,
                                           d_timer_event_step(&shared_off),
                                           NULL,
                                           NULL) == D_EVENT_OK);
    D_TEST_REQUIRE(d_event_dispatcher_bind(&dispatcher,
                                           D_TESTS_TIMER_KEY_CLOSE,
                                           d_timer_event_step(&guard_off),
                                           NULL,
                                           NULL) == D_EVENT_OK);

    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_OPEN,
                                  &now);
    now = 1040;
    (void)d_event_dispatcher_fire(&dispatcher,
                                  D_TESTS_TIMER_KEY_CLOSE,
                                  &now);

    // the plain timer was already open at 900
    D_TEST_REQUIRE(d_timer_us32_elapsed(&plain) == 140u);
    D_TEST_REQUIRE(d_timer_atomic_us32_elapsed(&shared) == 40u);
    D_TEST_REQUIRE(d_timer_mutex_ns64_elapsed(&guarded) == 40u);

    d_timer_mutex_ns64_destroy(&guarded);
    d_event_dispatcher_dispose(&dispatcher);

    return true;
}

/*
d_tests_timer_event_null
  The edges.
  Tests the following:
  - the step on a NULL binding, one with no target, or one whose operation is
    outside the enum passes and does nothing
  - the step is d_timer_event_apply over the binding
  - init on NULL does nothing
*/
bool
d_tests_timer_event_null(void)
{
    struct dj_timer_ns64  timer   = { 0 };
    struct dj_timer_event binding = { 0 };
    uint64_t              now     = 5;

    d_timer_event_init(&binding,
                       d_timer_ns64_ref(NULL),
                       D_TIMER_EVENT_START,
                       0);
    D_TEST_REQUIRE(!d_timer_ref_is_valid(binding.target));
    D_TEST_REQUIRE(d_timer_event_apply(NULL,
                                       NULL) == D_VERDICT_PASS);
    D_TEST_REQUIRE(d_timer_event_apply(&now,
                                       &binding) == D_VERDICT_PASS);

    d_timer_event_init(&binding,
                       d_timer_ns64_ref(&timer),
                       (enum dj_timer_event_op)99,
                       1);
    D_TEST_REQUIRE(d_timer_event_apply(&now,
                                       &binding) == D_VERDICT_PASS);
    D_TEST_REQUIRE(!d_timer_ns64_running(&timer));
    D_TEST_REQUIRE(d_timer_ns64_elapsed(&timer) == 0u);

    struct dj_event_step step = d_timer_event_step(&binding);
    D_TEST_REQUIRE(step.fn == d_timer_event_apply);
    D_TEST_REQUIRE(step.state == &binding);

    d_timer_event_init(NULL,
                       d_timer_ns64_ref(&timer),
                       D_TIMER_EVENT_RESET,
                       0);

    return true;
}
