/*******************************************************************************
* djinterp [test]                                      test_event_tests_record.c
*
* test_event.h's suite, blocks "record", "alphabet" and "payload": the
* observation record, the thirteen summands' names and arities, and the
* payload a fire carries.
*   The arities are claimed twice, by the D_TEST_EVENT_ARITY_* macros and by
* d_test_event_arity, and the names twice, by test_event_names.h and by
* d_test_event_kind_name; each test here holds one claim to the other, row by
* row, so that neither can drift alone.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_event_tests_record.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_event_tests.h"  // corresponding header

// std
#include <string.h>  // strcmp
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_event_names.h"  // D_TEST_EVENT_NAMES


// dj_internal_tests_test_event_row
//   struct: one summand as the two lists give it: its kind, the name
// test_event_names.h gives it, and the arity its macro gives it.
struct dj_internal_tests_test_event_row
{
    enum dj_test_event_kind kind;
    const char*             name;
    int                     arity;
};

// D_INTERNAL_TESTS_TEST_EVENT_ROW
//   macro: one row of dj_internal_tests_test_event_rows, from
// D_TEST_EVENT_NAMES.
#define D_INTERNAL_TESTS_TEST_EVENT_ROW(_kind, _name)                          \
    { D_TEST_EVENT_##_kind, _name, D_TEST_EVENT_ARITY_##_kind },

// dj_internal_tests_test_event_rows
//   constant: the thirteen summands, in kind order.
static const struct dj_internal_tests_test_event_row
dj_internal_tests_test_event_rows[] =
{
    D_TEST_EVENT_NAMES(D_INTERNAL_TESTS_TEST_EVENT_ROW)
};

#undef D_INTERNAL_TESTS_TEST_EVENT_ROW


//==============================================================================
// 1.  THE RECORD
//==============================================================================

/*
d_tests_test_event_make
  d_test_event_make keeps what it is given.
  Tests the following:
  - the id, a status, the message and the context come back as given
  - a NULL message and context are kept as NULL
  - each of the five statuses is kept as itself
*/
bool
d_tests_test_event_make(void)
{
    int                  thing = 7;
    struct dj_test_event event;

    event = d_test_event_make((dj_test_event_id)42,
                              D_TEST_STATUS_FAILED,
                              "it broke",
                              &thing);

    D_TEST_REQUIRE(event.event == (dj_test_event_id)42);
    D_TEST_REQUIRE(event.status == D_TEST_STATUS_FAILED);
    D_TEST_REQUIRE(strcmp(event.message, "it broke") == 0);
    D_TEST_REQUIRE(event.context == &thing);

    event = d_test_event_make((dj_test_event_id)0,
                              D_TEST_STATUS_PASSED,
                              NULL,
                              NULL);

    D_TEST_REQUIRE(event.message == NULL);
    D_TEST_REQUIRE(event.context == NULL);

    // each status is kept
    for (int32_t status = 0; status < D_TEST_STATUS_COUNT; status++)
    {
        event = d_test_event_make((dj_test_event_id)1,
                                  status,
                                  NULL,
                                  NULL);

        D_TEST_REQUIRE(event.status == status);
    }

    return true;
}

/*
d_tests_test_event_make_coerces
  The record's one rule: a status outside the set is stored as error, so a
malformed record cannot later read as a pass.
  Tests the following:
  - -1, D_TEST_STATUS_COUNT and INT32_MAX are stored as error
  - INT32_MIN is stored as error
*/
bool
d_tests_test_event_make_coerces(void)
{
    const int32_t bad[4] = { -1, D_TEST_STATUS_COUNT, INT32_MAX, INT32_MIN };

    for (size_t i = 0; i < (sizeof(bad) / sizeof(bad[0])); i++)
    {
        const struct dj_test_event event =
            d_test_event_make((dj_test_event_id)3,
                              bad[i],
                              "odd",
                              NULL);

        D_TEST_REQUIRE(event.status == D_TEST_STATUS_ERROR);
        D_TEST_REQUIRE(event.event == (dj_test_event_id)3);
    }

    return true;
}

/*
d_tests_test_event_init_is_empty
  The two ways of saying "an empty record" agree.
  Tests the following:
  - D_TEST_EVENT_INIT is id 0, pending, no message, no context
  - d_test_event_make with those gives the same members
*/
bool
d_tests_test_event_init_is_empty(void)
{
    const struct dj_test_event empty = D_TEST_EVENT_INIT;
    const struct dj_test_event made  =
        d_test_event_make((dj_test_event_id)0,
                          D_TEST_STATUS_PENDING,
                          NULL,
                          NULL);

    D_TEST_REQUIRE(empty.event == (dj_test_event_id)0);
    D_TEST_REQUIRE(empty.status == D_TEST_STATUS_PENDING);
    D_TEST_REQUIRE(empty.message == NULL);
    D_TEST_REQUIRE(empty.context == NULL);

    D_TEST_REQUIRE(made.event == empty.event);
    D_TEST_REQUIRE(made.status == empty.status);
    D_TEST_REQUIRE(made.message == empty.message);
    D_TEST_REQUIRE(made.context == empty.context);

    return true;
}


//==============================================================================
// 2.  THE ALPHABET
//==============================================================================

/*
d_tests_test_event_kind_names
  d_test_event_kind_name reads the table test_event_names.h fills.
  Tests the following:
  - the list holds D_TEST_EVENT_KIND_COUNT rows, in kind order
  - each built-in kind's name is its row's
  - a kind past the alphabet, and a negative one, is "custom"
*/
bool
d_tests_test_event_kind_names(void)
{
    const size_t rows = sizeof(dj_internal_tests_test_event_rows) /
                        sizeof(dj_internal_tests_test_event_rows[0]);

    D_TEST_REQUIRE(rows == (size_t)D_TEST_EVENT_KIND_COUNT);

    for (size_t i = 0; i < rows; i++)
    {
        const struct dj_internal_tests_test_event_row* const row =
            &dj_internal_tests_test_event_rows[i];

        D_TEST_REQUIRE((size_t)row->kind == i);
        D_TEST_REQUIRE(strcmp(d_test_event_kind_name(row->kind),
                              row->name) == 0);
    }

    D_TEST_REQUIRE(strcmp(d_test_event_kind_name(
                              (enum dj_test_event_kind)
                                  D_TEST_EVENT_KIND_COUNT),
                          "custom") == 0);
    D_TEST_REQUIRE(strcmp(d_test_event_kind_name(
                              (enum dj_test_event_kind)-1),
                          "custom") == 0);

    return true;
}

/*
d_tests_test_event_arities
  d_test_event_arity, the runtime half, agrees with the macro half.
  Tests the following:
  - each built-in kind's arity is its D_TEST_EVENT_ARITY_* macro's
  - session_start takes none and check_failed five, as section 3 says
  - a kind past the alphabet, and a negative one, gives -1
*/
bool
d_tests_test_event_arities(void)
{
    const size_t rows = sizeof(dj_internal_tests_test_event_rows) /
                        sizeof(dj_internal_tests_test_event_rows[0]);

    for (size_t i = 0; i < rows; i++)
    {
        const struct dj_internal_tests_test_event_row* const row =
            &dj_internal_tests_test_event_rows[i];

        D_TEST_REQUIRE(d_test_event_arity(row->kind) == row->arity);
    }

    D_TEST_REQUIRE(d_test_event_arity(D_TEST_EVENT_SESSION_START) == 0);
    D_TEST_REQUIRE(d_test_event_arity(D_TEST_EVENT_CHECK_FAILED) == 5);
    D_TEST_REQUIRE(d_test_event_arity((enum dj_test_event_kind)
                                          D_TEST_EVENT_KIND_COUNT) == -1);
    D_TEST_REQUIRE(d_test_event_arity((enum dj_test_event_kind)-1) == -1);

    return true;
}

/*
d_tests_test_event_kind_is_builtin
  The alphabet's boundary, asked as a payload carries a kind.
  Tests the following:
  - 0 and D_TEST_EVENT_KIND_COUNT - 1 are built in
  - -1, D_TEST_EVENT_KIND_COUNT, INT32_MAX and INT32_MIN are not
*/
bool
d_tests_test_event_kind_is_builtin(void)
{
    D_TEST_REQUIRE(d_test_event_kind_is_builtin(0) == 1);
    D_TEST_REQUIRE(d_test_event_kind_is_builtin(D_TEST_EVENT_KIND_COUNT - 1) ==
                   1);
    D_TEST_REQUIRE(d_test_event_kind_is_builtin(-1) == 0);
    D_TEST_REQUIRE(d_test_event_kind_is_builtin(D_TEST_EVENT_KIND_COUNT) ==
                   0);
    D_TEST_REQUIRE(d_test_event_kind_is_builtin(INT32_MAX) == 0);
    D_TEST_REQUIRE(d_test_event_kind_is_builtin(INT32_MIN) == 0);

    return true;
}


//==============================================================================
// 3.  THE PAYLOAD
//==============================================================================

/*
d_tests_test_event_payload_make
  A payload is a kind and a borrowed pointer.
  Tests the following:
  - the kind is kept, a user kind past the alphabet too
  - the context is the caller's own pointer, not a copy
  - a NULL context is kept as NULL
*/
bool
d_tests_test_event_payload_make(void)
{
    struct { const void* node; int32_t before; int32_t after; } change;
    struct dj_test_event_payload payload;

    change.node   = &change;
    change.before = D_TEST_STATUS_PENDING;
    change.after  = D_TEST_STATUS_PASSED;

    payload = d_test_event_payload_make(D_TEST_EVENT_STATUS_CHANGE,
                                        &change);

    D_TEST_REQUIRE(payload.kind == D_TEST_EVENT_STATUS_CHANGE);
    D_TEST_REQUIRE(payload.context == (const void*)&change);

    payload = d_test_event_payload_make(D_TEST_EVENT_SESSION_START,
                                        NULL);

    D_TEST_REQUIRE(payload.kind == D_TEST_EVENT_SESSION_START);
    D_TEST_REQUIRE(payload.context == NULL);

    payload = d_test_event_payload_make((enum dj_test_event_kind)
                                            (D_TEST_EVENT_KIND_COUNT + 4),
                                        &change);

    D_TEST_REQUIRE(payload.kind == (D_TEST_EVENT_KIND_COUNT + 4));

    return true;
}
