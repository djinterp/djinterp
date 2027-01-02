/*******************************************************************************
* djinterp [test]                                             test_event_tests.h
*
* test_event.h's suite in DTest's C face (modules/test/c/test_suite.h).
*   test_event.h holds two things that share a file and nothing else: the
* observation record, built by d_test_event_make, and the lifecycle alphabet
* with the dispatch table that fires it. The first block holds the record;
* the second, the alphabet's names and arities, which are claimed twice, by a
* macro and by a function, and must agree; the third, the payload; the
* fourth, the dispatch table: its storage, its bindings, the order and the
* fold of a fire, and its totals.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_event_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The record
    2.  The alphabet
    3.  The payload
    4.  Dispatch
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_EVENT_TESTS_H
#define DJINTERP_TESTS_C_TEST_EVENT_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../../../inc/djinterp/modules/test/c/test_event.h"  // tested


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The record
//------------------------------------------------------------------------------
bool d_tests_test_event_make(void);

bool d_tests_test_event_make_coerces(void);

bool d_tests_test_event_init_is_empty(void);

// 1.2    The alphabet
//------------------------------------------------------------------------------
bool d_tests_test_event_kind_names(void);

bool d_tests_test_event_arities(void);

bool d_tests_test_event_kind_is_builtin(void);

// 1.3    The payload
//------------------------------------------------------------------------------
bool d_tests_test_event_payload_make(void);

// 1.4    Dispatch
//------------------------------------------------------------------------------
bool d_tests_test_event_dispatch_init(void);

bool d_tests_test_event_dispatch_bind(void);

bool d_tests_test_event_dispatch_on(void);

bool d_tests_test_event_dispatch_fire_order(void);

bool d_tests_test_event_dispatch_fire_consume(void);

bool d_tests_test_event_dispatch_fire_totals(void);

bool d_tests_test_event_dispatch_fire_invalid(void);

bool d_tests_test_event_dispatch_count_for(void);

bool d_tests_test_event_dispatch_result_names(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_event_record_rows
//   constant: the record block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_event_record_rows[] =
{
    { "d_tests_test_event_make",
      "a record holds the id, status, message and context it was made with",
      d_tests_test_event_make, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_make_coerces",
      "a status outside the set is stored as error",
      d_tests_test_event_make_coerces, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_init_is_empty",
      "D_TEST_EVENT_INIT is the record d_test_event_make gives for nothing",
      d_tests_test_event_init_is_empty, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_event_alphabet_rows
//   constant: the alphabet block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_event_alphabet_rows[] =
{
    { "d_tests_test_event_kind_names",
      "each built-in kind has its name from test_event_names.h, else custom",
      d_tests_test_event_kind_names, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_arities",
      "each kind's arity is its macro's, and -1 outside the alphabet",
      d_tests_test_event_arities, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_kind_is_builtin",
      "0 to 12 are built in; -1 and 13 and above are not",
      d_tests_test_event_kind_is_builtin, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_event_payload_rows
//   constant: the payload block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_event_payload_rows[] =
{
    { "d_tests_test_event_payload_make",
      "a payload holds its kind and borrows its context",
      d_tests_test_event_payload_make, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_event_dispatch_rows
//   constant: the dispatch block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_event_dispatch_rows[] =
{
    { "d_tests_test_event_dispatch_init",
      "init empties a table to D_TEST_DISPATCH_INIT, and refuses NULL",
      d_tests_test_event_dispatch_init, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_bind",
      "storage is bound, rebinding keeps the totals and the bind counter",
      d_tests_test_event_dispatch_bind, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_on",
      "a binding takes the next order, a full table refuses, bad ones fail",
      d_tests_test_event_dispatch_on, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_fire_order",
      "a fire calls its kind's listeners in bind order, and no others",
      d_tests_test_event_dispatch_fire_order,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_fire_consume",
      "the first listener to consume halts the rest of that fire only",
      d_tests_test_event_dispatch_fire_consume,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_fire_totals",
      "fired, delivered, consumed and the last kind count what happened",
      d_tests_test_event_dispatch_fire_totals,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_fire_invalid",
      "a NULL table or payload, or a negative kind, is refused and counted",
      d_tests_test_event_dispatch_fire_invalid,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_count_for",
      "the listeners bound to a kind are counted, and NULL counts none",
      d_tests_test_event_dispatch_count_for,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_event_dispatch_result_names",
      "each result has its name, anything else is unknown",
      d_tests_test_event_dispatch_result_names,
      0u, NULL, NULL, __FILE__, __LINE__ }
};

// D_INTERNAL_TESTS_TEST_EVENT_COUNT
//   macro: the number of rows in a block's array.
#define D_INTERNAL_TESTS_TEST_EVENT_COUNT(_rows)                               \
    (sizeof(_rows) / sizeof((_rows)[0]))

// dj_internal_tests_test_event_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_event_blocks[] =
{
    { "record",
      "the observation record",
      dj_internal_tests_test_event_record_rows,
      D_INTERNAL_TESTS_TEST_EVENT_COUNT(
          dj_internal_tests_test_event_record_rows) },
    { "alphabet",
      "the lifecycle summands' names and arities",
      dj_internal_tests_test_event_alphabet_rows,
      D_INTERNAL_TESTS_TEST_EVENT_COUNT(
          dj_internal_tests_test_event_alphabet_rows) },
    { "payload",
      "a fired event's kind and arguments",
      dj_internal_tests_test_event_payload_rows,
      D_INTERNAL_TESTS_TEST_EVENT_COUNT(
          dj_internal_tests_test_event_payload_rows) },
    { "dispatch",
      "the listener table and its fold",
      dj_internal_tests_test_event_dispatch_rows,
      D_INTERNAL_TESTS_TEST_EVENT_COUNT(
          dj_internal_tests_test_event_dispatch_rows) }
};

// dj_internal_tests_test_event_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_event_module =
{
    "test_event",
    "modules/test/c/test_event.h: the record, the alphabet and dispatch",
    dj_internal_tests_test_event_blocks,
    D_INTERNAL_TESTS_TEST_EVENT_COUNT(dj_internal_tests_test_event_blocks)
};

// d_tests_test_event_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_event_spec(void)
{
    return &dj_internal_tests_test_event_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_EVENT_TESTS_H
