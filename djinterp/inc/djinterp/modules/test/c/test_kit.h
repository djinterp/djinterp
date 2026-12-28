/*******************************************************************************
* djinterp [test]                                                     test_kit.h
*
* Checks a test makes over time, over its whole run, and over an action.
*   D_TEST_REQUIRE_EVENTUALLY(done, 500) holds when `done` becomes true
* within 500 ms: it is evaluated, and again every D_CFG_TEST_POLL_MS until
* it holds or the time is out, one more time at the end, and makes one check;
* a failure says how long it waited and how many times it looked.
*
*   D_TEST_PLAN(4) says a test makes four checks: when it ends, a test that
* ran and was not skipped, but made another number, fails with a check that
* says how many it made. A test that stops early on a failed REQUIRE fails
* already, and the plan says so too. D_TEST_SUITE_PLAN(suite, 4) plans the
* suite's open test.
*
*   D_TEST_REQUIRE_CHANGES_BY(list_count(l), 1, list_push(l, 7)) reads the
* value, does the action, reads the value again, and holds when it moved by
* exactly 1; D_TEST_REQUIRE_UNCHANGED(value, action) holds when it did not
* move. The value is read as a signed integer, twice, and a failure shows the
* change and both readings.
*
*   Each check has the three forms the others have: D_TEST_REQUIRE_* returns
* false from the test when it fails; D_TEST_EXPECT_* records and goes on;
* D_TEST_CHECK_*(suite, ...) records in the suite given, or, given NULL, as
* the first two do. These forms are statements: a check that loops, or does
* an action between two readings, has no value to give.
*
* HOW TO USE
* ----------
*     static bool
*     tests_queue_worker(void)
*     {
*         struct queue* q = queue_new();
*
*         D_TEST_PLAN(3);
*         D_TEST_REQUIRE_CHANGES_BY(queue_length(q), 1, queue_put(q, 7));
*         worker_start(q);
*         D_TEST_REQUIRE_EVENTUALLY(queue_length(q) == 0, 1000);
*         D_TEST_REQUIRE_UNCHANGED(queue_length(q), queue_peek(q));
*         queue_free(q);
*
*         return true;
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_POLL_MS, in modules/test/config/c/cfg_test_suite.h: how long
* D_TEST_*_EVENTUALLY waits between two looks, 10 ms by default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_kit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_test_poll
2.  FUNCTIONS
    ---------
    1.  Eventually
    2.  The plan
    3.  Changes
3.  CHECK MACROS
    ------------
    1.  D_TEST_*_EVENTUALLY
    2.  D_TEST_PLAN
    3.  D_TEST_*_CHANGES_BY
    4.  D_TEST_*_UNCHANGED
*/

#ifndef DJINTERP_C_TEST_KIT_H
#define DJINTERP_C_TEST_KIT_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"         // framework root
#include "../config/c/cfg_test_suite.h"  // D_CFG_TEST_POLL_MS
#include "./test_compare.h"              // D_INTERNAL_TEST_INT
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    dj_test_poll
//------------------------------------------------------------------------------
// dj_test_poll
//   struct: an eventually check under way: when it began, how long it may
// take, and how many times it has looked.
struct dj_test_poll
{
    uint64_t      started_ns;  // when it began, on the monotonic clock
    unsigned long limit_ms;    // how long it may take
    size_t        tries;       // how many times it has looked
};

// dj_test_suite
//   struct: test_suite.h's suite, opaque here.
struct dj_test_suite;

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Eventually
//------------------------------------------------------------------------------

/**
 * @brief Begins an eventually check.
 *
 * @param[out] _poll      the check.
 * @param[in]  _limit_ms  how long it may take.
 */
void
d_test_poll_start(
    struct dj_test_poll* _poll,
    unsigned long        _limit_ms
);

/**
 * @brief Counts a look that did not hold, and waits for the next one.
 *
 * @param[in,out] _poll  the check.
 * @return `true` after waiting D_CFG_TEST_POLL_MS, or less where the time
 *         ends sooner, when there is time for another look; `false` when
 *         the time is out.
 */
bool
d_test_poll_again(
    struct dj_test_poll* _poll
);

/**
 * @brief Records an eventually check: `_held` is whether the last look held.
 *
 * @param[in,out] _suite   the suite, or `NULL` for the suite being run or
 *                         the check sink installed.
 * @param[in]     _poll    the check.
 * @param[in]     _held    whether its last look held.
 * @param[in]     _expr    the expression, as written.
 * @param[in]     _file    the source file; may be `NULL`.
 * @param[in]     _line    the source line.
 * @return `_held`.
 *
 * Its text is "EXPR, within N ms"; a failure's message says how long it
 * waited and how many times it looked.
 */
bool
d_test_poll_check(
    struct dj_test_suite*      _suite,
    const struct dj_test_poll* _poll,
    bool                       _held,
    const char*                _expr,
    const char*                _file,
    int                        _line
);

// 2.2    The plan
//------------------------------------------------------------------------------

/**
 * @brief Plans the suite's open test: it is to make `_count` checks.
 *
 * @param[in,out] _suite  the suite, or `NULL` for the suite being run or the
 *                        check sink installed.
 * @param[in]     _count  the checks it is to make.
 * @return `true` when a test took the plan; `false` with none open, and no
 *         sink that takes plans.
 *
 * A second plan replaces the first. When the test ends, having run and not
 * been skipped, a count that differs is a failed check of its own.
 */
bool
d_test_suite_plan(
    struct dj_test_suite* _suite,
    size_t                _count
);

// 2.3    Changes
//------------------------------------------------------------------------------

/**
 * @brief Records a check that a value moved by `_by` over an action.
 *
 * @param[in,out] _suite        the suite, or `NULL` for the suite being run
 *                              or the check sink installed.
 * @param[in]     _before       the value's first reading.
 * @param[in]     _after        its second, after the action.
 * @param[in]     _by           the change asked for; 0 for none.
 * @param[in]     _value_text   the value, as written.
 * @param[in]     _by_text      the change, as written; `NULL` for none
 *                              asked, which reads "is unchanged".
 * @param[in]     _action_text  the action, as written.
 * @param[in]     _file         the source file; may be `NULL`.
 * @param[in]     _line         the source line.
 * @return whether `_after - _before` is `_by`.
 *
 * Its values are the change, with both readings, and the change asked
 * for, kept as test_compare.h keeps a check's.
 */
bool
d_test_changed_by(
    struct dj_test_suite* _suite,
    D_INTERNAL_TEST_INT   _before,
    D_INTERNAL_TEST_INT   _after,
    D_INTERNAL_TEST_INT   _by,
    const char*           _value_text,
    const char*           _by_text,
    const char*           _action_text,
    const char*           _file,
    int                   _line
);

D_EXTERN_C_END


//==============================================================================
// 3.  CHECK MACROS
//==============================================================================

// D_INTERNAL_TEST_EVENTUALLY
//   macro: looks at _expr until it holds or _ms are out, then records the
// check in _suite; _then runs after a failure.
#define D_INTERNAL_TEST_EVENTUALLY(_suite, _expr, _ms, _then)                  \
    do                                                                         \
    {                                                                          \
        struct dj_test_poll d_internal_poll;                                   \
        bool                d_internal_held = false;                           \
                                                                               \
        d_test_poll_start(&d_internal_poll,                                    \
                          (_ms));                                              \
                                                                               \
        while ( (!(d_internal_held = ((_expr) ? true : false))) &&             \
                (d_test_poll_again(&d_internal_poll)) )                        \
        {                                                                      \
        }                                                                      \
                                                                               \
        if (!d_test_poll_check((_suite),                                       \
                               &d_internal_poll,                               \
                               d_internal_held,                                \
                               #_expr,                                         \
                               __FILE__,                                       \
                               __LINE__))                                      \
        {                                                                      \
            _then;                                                             \
        }                                                                      \
    } while (0)

// D_INTERNAL_TEST_CHANGES
//   macro: reads _value, does _action, reads it again, and records whether
// it moved by _by in _suite; _by_text is NULL for "is unchanged"; _then runs
// after a failure.
#define D_INTERNAL_TEST_CHANGES(_suite, _value, _by, _by_text, _action, _then) \
    do                                                                         \
    {                                                                          \
        const D_INTERNAL_TEST_INT d_internal_before =                          \
            (D_INTERNAL_TEST_INT)(_value);                                     \
                                                                               \
        _action;                                                               \
                                                                               \
        if (!d_test_changed_by((_suite),                                       \
                               d_internal_before,                              \
                               (D_INTERNAL_TEST_INT)(_value),                  \
                               (D_INTERNAL_TEST_INT)(_by),                     \
                               #_value,                                        \
                               (_by_text),                                     \
                               #_action,                                       \
                               __FILE__,                                       \
                               __LINE__))                                      \
        {                                                                      \
            _then;                                                             \
        }                                                                      \
    } while (0)

// 3.1    D_TEST_*_EVENTUALLY
//------------------------------------------------------------------------------
// D_TEST_EXPECT_EVENTUALLY
//   macro: inside a spec test, records whether _expr holds within _ms
// milliseconds, looking again every D_CFG_TEST_POLL_MS, and goes on.
#define D_TEST_EXPECT_EVENTUALLY(_expr, _ms)                                   \
    D_INTERNAL_TEST_EVENTUALLY(NULL, _expr, _ms, (void)0)

// D_TEST_REQUIRE_EVENTUALLY
//   macro: D_TEST_EXPECT_EVENTUALLY, returning false from the test when it
// fails.
#define D_TEST_REQUIRE_EVENTUALLY(_expr, _ms)                                  \
    D_INTERNAL_TEST_EVENTUALLY(NULL, _expr, _ms, return false)

// D_TEST_CHECK_EVENTUALLY
//   macro: records in _suite (or, given NULL, as D_TEST_EXPECT_EVENTUALLY
// does) whether _expr holds within _ms milliseconds.
#define D_TEST_CHECK_EVENTUALLY(_suite, _expr, _ms)                            \
    D_INTERNAL_TEST_EVENTUALLY((_suite), _expr, _ms, (void)0)

// 3.2    D_TEST_PLAN
//------------------------------------------------------------------------------
// D_TEST_PLAN
//   macro: inside a spec test, says the test is to make _count checks.
#define D_TEST_PLAN(_count)                                                    \
    ((void)d_test_suite_plan(NULL,                                             \
                             (size_t)(_count)))

// D_TEST_SUITE_PLAN
//   macro: says the suite's open test is to make _count checks.
#define D_TEST_SUITE_PLAN(_suite, _count)                                      \
    ((void)d_test_suite_plan((_suite),                                         \
                             (size_t)(_count)))

// 3.3    D_TEST_*_CHANGES_BY
//------------------------------------------------------------------------------
// D_TEST_EXPECT_CHANGES_BY
//   macro: inside a spec test, records whether _value moves by exactly _by
// over _action, and goes on.
#define D_TEST_EXPECT_CHANGES_BY(_value, _by, _action)                         \
    D_INTERNAL_TEST_CHANGES(NULL, _value, _by, #_by, _action, (void)0)

// D_TEST_REQUIRE_CHANGES_BY
//   macro: D_TEST_EXPECT_CHANGES_BY, returning false from the test when it
// fails.
#define D_TEST_REQUIRE_CHANGES_BY(_value, _by, _action)                        \
    D_INTERNAL_TEST_CHANGES(NULL, _value, _by, #_by, _action, return false)

// D_TEST_CHECK_CHANGES_BY
//   macro: records in _suite (or, given NULL, as D_TEST_EXPECT_CHANGES_BY
// does) whether _value moves by exactly _by over _action.
#define D_TEST_CHECK_CHANGES_BY(_suite, _value, _by, _action)                  \
    D_INTERNAL_TEST_CHANGES((_suite), _value, _by, #_by, _action, (void)0)

// 3.4    D_TEST_*_UNCHANGED
//------------------------------------------------------------------------------
// D_TEST_EXPECT_UNCHANGED
//   macro: inside a spec test, records whether _value stays as it is over
// _action, and goes on.
#define D_TEST_EXPECT_UNCHANGED(_value, _action)                               \
    D_INTERNAL_TEST_CHANGES(NULL, _value, 0, NULL, _action, (void)0)

// D_TEST_REQUIRE_UNCHANGED
//   macro: D_TEST_EXPECT_UNCHANGED, returning false from the test when it
// fails.
#define D_TEST_REQUIRE_UNCHANGED(_value, _action)                              \
    D_INTERNAL_TEST_CHANGES(NULL, _value, 0, NULL, _action, return false)

// D_TEST_CHECK_UNCHANGED
//   macro: records in _suite (or, given NULL, as D_TEST_EXPECT_UNCHANGED
// does) whether _value stays as it is over _action.
#define D_TEST_CHECK_UNCHANGED(_suite, _value, _action)                        \
    D_INTERNAL_TEST_CHANGES((_suite), _value, 0, NULL, _action, (void)0)


#endif  // DJINTERP_C_TEST_KIT_H
