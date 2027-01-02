/*******************************************************************************
* djinterp [test]                                             test_timer_tests.h
*
* DTest's suite for its C timer, test_timer.h, and its event tie-in,
* test_timer_event.h, in the C spec form: the test timer and the span
* bindings, one block each.
*   Every test drives its timers with readings of its own - the _at forms,
* and readings the events carry - so every time it checks is exact.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/util/timer/test_timer_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The test timer
    2.  Events
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_TIMER_TESTS_H
#define DJINTERP_TESTS_C_TEST_TIMER_TESTS_H 1

// djinterp
#include "../../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../../../inc/djinterp/modules/test/c/util/timer/test_timer.h"  // timer
#include "../../../../../../../inc/djinterp/modules/test/c/util/timer/test_timer_event.h"  // d_test_timer_event_init, for the suite
#include "../../../../../../../inc/djinterp/c/event/event_dispatcher_common.h"  // fire


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The test timer
//------------------------------------------------------------------------------
bool
d_tests_test_timer_init(void);

bool
d_tests_test_timer_start_stop(void);

bool
d_tests_test_timer_operations(void);

bool
d_tests_test_timer_elapsed_ms(void);

bool
d_tests_test_timer_null(void);

// 1.2    Events
//------------------------------------------------------------------------------
bool
d_tests_test_timer_event_init(void);

bool
d_tests_test_timer_event_span(void);

bool
d_tests_test_timer_event_twice(void);

bool
d_tests_test_timer_event_null(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_timer_timer_rows
//   constant: the test timer block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_timer_timer_rows[] =
{
    { "d_tests_test_timer_init",
      "init and D_TEST_TIMER_INIT: stopped, at zero",
      d_tests_test_timer_init, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_timer_start_stop",
      "intervals accumulate at the readings given; a second start refused",
      d_tests_test_timer_start_stop, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_timer_operations",
      "the five operations are timer.h's, on the timer it wraps",
      d_tests_test_timer_operations, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_timer_elapsed_ms",
      "elapsed_ms is the nanoseconds over a million",
      d_tests_test_timer_elapsed_ms, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_timer_null",
      "every function takes NULL: queries answer 0, operations fail",
      d_tests_test_timer_null, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_timer_event_rows
//   constant: the events block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_timer_event_rows[] =
{
    { "d_tests_test_timer_event_init",
      "init aims a start and a stop binding at the test timer",
      d_tests_test_timer_event_init, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_timer_event_span",
      "the start event opens an interval and the stop event closes it",
      d_tests_test_timer_event_span, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_timer_event_twice",
      "a start that arrives twice, or a stray stop, corrupts nothing",
      d_tests_test_timer_event_twice, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_timer_event_null",
      "no timer, or NULL bindings: init does nothing, firing passes",
      d_tests_test_timer_event_null, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_timer_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_timer_blocks[] =
{
    { "timer",
      "the test timer: timer.h's timer, as DTest's",
      dj_internal_tests_test_timer_timer_rows,
      sizeof(dj_internal_tests_test_timer_timer_rows) /
          sizeof(dj_internal_tests_test_timer_timer_rows[0]) },
    { "event",
      "test_timer_event.h's span bindings, on the event core",
      dj_internal_tests_test_timer_event_rows,
      sizeof(dj_internal_tests_test_timer_event_rows) /
          sizeof(dj_internal_tests_test_timer_event_rows[0]) }
};

// dj_internal_tests_test_timer_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_timer_module =
{
    "test_timer",
    "modules/test/c: DTest's test timer and its events",
    dj_internal_tests_test_timer_blocks,
    sizeof(dj_internal_tests_test_timer_blocks) /
    sizeof(dj_internal_tests_test_timer_blocks[0])
};

// d_tests_test_timer_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_timer_spec(void)
{
    return &dj_internal_tests_test_timer_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_TIMER_TESTS_H
