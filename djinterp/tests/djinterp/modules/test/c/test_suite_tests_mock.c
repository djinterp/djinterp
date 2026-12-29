/*******************************************************************************
* djinterp [test]                                        test_suite_tests_mock.c
*
* test_suite.h's suite, section 32, and test_mock.h: mocks of functions, fakes
* told beforehand which calls to expect. Expectations met and answered (a
* result in turn, what an argument points to, a function of the fake's
* kind), each kind of argument matcher, the counts; the failures (a call
* none meets, one past an expectation's most, one short of its least, one
* out of its sequence); uninteresting calls noted, allowed or failed, as the
* mock or the run chooses; each test's own frame, which a run inside it does
* not see; and the option's flag.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_mock.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free
#include <string.h>  // memcpy, memset


// the fakes the mocks are made of
//------------------------------------------------------------------------------

// dj_tests_mock_point
//   struct: an argument passed by value.
struct dj_tests_mock_point
{
    int x;
    int y;
};

D_TEST_FAKE_VALUE(int, d_tests_mock_send, const char*, size_t)
D_TEST_FAKE_VOID(d_tests_mock_led, int)
D_TEST_FAKE_VOID(d_tests_mock_ping)
D_TEST_FAKE_VALUE(int, d_tests_mock_read, int*)
D_TEST_FAKE_VALUE(double, d_tests_mock_scale, double)
D_TEST_FAKE_VOID(d_tests_mock_move, struct dj_tests_mock_point)

// dj_internal_tests_mock_led_seen
//   variable: what the function a led's expectation calls was given.
static int dj_internal_tests_mock_led_seen = 0;

// a function of the led fake's kind, which an expectation calls
static void
d_internal_tests_mock_led_does(
    int _level
)
{
    dj_internal_tests_mock_led_seen = _level;

    return;
}

// a function of the send fake's kind, whose result the call returns
static int
d_internal_tests_mock_send_does(
    const char* _line,
    size_t      _length
)
{
    return (int)_length + ((_line) ? 100 : 0);
}

// a test's own matcher: an even integer
static bool
d_internal_tests_mock_even(
    const void* _arg,
    size_t      _size,
    void*       _context
)
{
    int value = 0;

    (void)_context;

    if (_size != sizeof(int))
    {
        return false;
    }

    memcpy(&value,
           _arg,
           sizeof(value));

    return ((value % 2) == 0);
}

/**
 * @brief Runs rows as a one-block module in a quiet inner suite that shows
 *        every check and note, its run's choice for an uninteresting call
 *        given, and gives back its report.
 *
 * @param[in]  _rows     the rows.
 * @param[in]  _count    how many.
 * @param[in]  _calls    the run's D_TEST_MOCK_CALLS_*.
 * @param[out] _summary  receives the run's counts.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_mock_run(
    const struct dj_test_case_spec* _rows,
    size_t                          _count,
    int                             _calls,
    struct dj_test_summary*         _summary
)
{
    struct dj_test_block_spec    block  = {0};
    struct dj_test_module_spec   module = {0};
    struct dj_test_suite_options options;
    FILE*                        stream = NULL;
    int                          code   = 0;
    struct dj_test_suite* const  suite  =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_CHECKS,
                                 &stream);

    if (!suite)
    {
        return NULL;
    }

    block.name         = "inner_block";
    block.descriptor   = "the inner block";
    block.tests        = _rows;
    block.count        = _count;
    module.name        = "inner";
    module.descriptor  = "the inner module";
    module.blocks      = &block;
    module.count       = 1;
    d_test_suite_options_init(&options);
    options.show       = D_TEST_SUITE_SHOW_CHECKS;
    options.stream     = stream;
    options.mock_calls = _calls;
    d_test_suite_set_options(suite,
                             &options);
    d_test_suite_add_module(suite,
                            &module);

    return d_tests_test_suite_report(suite,
                                     stream,
                                     &code,
                                     _summary);
}

// the inner tests
//------------------------------------------------------------------------------

// a call none of its fake's expectations meets, and the one left short
static bool
d_internal_tests_mock_unexpected(void)
{
    struct dj_test_mock_expect* const sent =
        D_TEST_MOCK_EXPECT(d_tests_mock_send);

    D_TEST_MOCK_ARG_STR(sent, 0, "ready");
    (void)d_tests_mock_send("other",
                            3u);

    return true;
}

// a call past its expectation's most
static bool
d_internal_tests_mock_too_many(void)
{
    struct dj_test_mock_expect* const lit =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);

    D_TEST_MOCK_ARG_INT(lit, 0, D_TEST_OP_EQ, 3);
    d_tests_mock_led(3);
    d_tests_mock_led(3);

    return true;
}

// an expectation short of its least
static bool
d_internal_tests_mock_short(void)
{
    struct dj_test_mock_expect* const pinged =
        D_TEST_MOCK_EXPECT(d_tests_mock_ping);

    D_TEST_MOCK_AT_LEAST(pinged, 2);
    d_tests_mock_ping();

    return true;
}

// a mock of two fakes: the one with no expectation is uninteresting
static bool
d_internal_tests_mock_stray(void)
{
    struct dj_test_mock* const        board = D_TEST_MOCK(d_tests_mock_led);
    struct dj_test_mock_expect* const lit   =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);

    D_TEST_REQUIRE(D_TEST_MOCK_ADD(board, d_tests_mock_ping));
    D_TEST_MOCK_ARG_INT(lit, 0, D_TEST_OP_EQ, 1);
    d_tests_mock_led(1);
    d_tests_mock_ping();

    return true;
}

// the same, its mock strict
static bool
d_internal_tests_mock_stray_strict(void)
{
    struct dj_test_mock* const board = D_TEST_MOCK(d_tests_mock_ping);

    D_TEST_MOCK_STRICT(board);
    d_tests_mock_ping();

    return true;
}

// the same, its mock nice
static bool
d_internal_tests_mock_stray_nice(void)
{
    struct dj_test_mock* const board = D_TEST_MOCK(d_tests_mock_ping);

    D_TEST_MOCK_NICE(board);
    d_tests_mock_ping();

    return true;
}

// an order kept, then broken
static bool
d_internal_tests_mock_out_of_turn(void)
{
    struct dj_test_mock_sequence* const order = D_TEST_MOCK_SEQUENCE();
    struct dj_test_mock_expect* const   one   =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);
    struct dj_test_mock_expect* const   two   =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);

    D_TEST_MOCK_ARG_INT(one, 0, D_TEST_OP_EQ, 1);
    D_TEST_MOCK_ARG_INT(two, 0, D_TEST_OP_EQ, 2);
    D_TEST_MOCK_IN(one, order);
    D_TEST_MOCK_IN(two, order);
    d_tests_mock_led(2);
    d_tests_mock_led(1);

    return true;
}

// one expectation ahead of two others, each in a sequence of its own,
// whose calls may come in either order after it
static bool
d_internal_tests_mock_two_orders(void)
{
    struct dj_test_mock_sequence* const left  = D_TEST_MOCK_SEQUENCE();
    struct dj_test_mock_sequence* const right = D_TEST_MOCK_SEQUENCE();
    struct dj_test_mock_expect* const   first =
        D_TEST_MOCK_EXPECT(d_tests_mock_ping);
    struct dj_test_mock_expect* const   one   =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);
    struct dj_test_mock_expect* const   two   =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);

    D_TEST_MOCK_ARG_INT(one, 0, D_TEST_OP_EQ, 1);
    D_TEST_MOCK_ARG_INT(two, 0, D_TEST_OP_EQ, 2);
    D_TEST_MOCK_IN(first, left);
    D_TEST_MOCK_IN(first, right);
    D_TEST_MOCK_IN(first, right);
    D_TEST_MOCK_IN(one, left);
    D_TEST_MOCK_IN(two, right);
    d_tests_mock_ping();
    d_tests_mock_led(2);
    d_tests_mock_led(1);

    return true;
}

// the same, the second sequence's call before the first's
static bool
d_internal_tests_mock_two_orders_broken(void)
{
    struct dj_test_mock_sequence* const left  = D_TEST_MOCK_SEQUENCE();
    struct dj_test_mock_sequence* const right = D_TEST_MOCK_SEQUENCE();
    struct dj_test_mock_expect* const   first =
        D_TEST_MOCK_EXPECT(d_tests_mock_ping);
    struct dj_test_mock_expect* const   one   =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);
    struct dj_test_mock_expect* const   two   =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);

    D_TEST_MOCK_ARG_INT(one, 0, D_TEST_OP_EQ, 1);
    D_TEST_MOCK_ARG_INT(two, 0, D_TEST_OP_EQ, 2);
    D_TEST_MOCK_IN(first, left);
    D_TEST_MOCK_IN(first, right);
    D_TEST_MOCK_IN(one, left);
    D_TEST_MOCK_IN(two, right);
    d_tests_mock_led(2);
    d_tests_mock_ping();
    d_tests_mock_led(1);

    return true;
}

// results of two types, and arguments past a fake's tenth
static bool
d_internal_tests_mock_misused(void)
{
    struct dj_test_mock_expect* const sent =
        D_TEST_MOCK_EXPECT(d_tests_mock_send);

    D_TEST_MOCK_ANY_TIMES(sent);
    D_TEST_MOCK_RETURNS(sent, int, 1);
    D_TEST_MOCK_RETURNS(sent, double, 2.0);
    D_TEST_MOCK_SETS(sent, 12, int, 3);
    D_TEST_MOCK_ARG_ANY(sent, 10);

    return true;
}

// checked before the test ends
static bool
d_internal_tests_mock_verified(void)
{
    struct dj_test_mock_expect* const pinged =
        D_TEST_MOCK_EXPECT(d_tests_mock_ping);

    (void)pinged;
    D_TEST_EXPECT(D_TEST_MOCK_VERIFY() == 1u);
    d_tests_mock_ping();

    return true;
}

// a call the inner test's own run makes, which sees none of the outer's
static bool
d_internal_tests_mock_inside(void)
{
    d_tests_mock_led(9);
    D_TEST_EXPECT(d_tests_mock_led_fake.call_count == 1u);

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_mock_failing_rows[] =
{
    D_TEST_CASE(d_internal_tests_mock_unexpected, "a call none meets"),
    D_TEST_CASE(d_internal_tests_mock_too_many, "a call past the most"),
    D_TEST_CASE(d_internal_tests_mock_short, "short of the least")
};

static const struct dj_test_case_spec
dj_internal_tests_mock_stray_rows[] =
{
    D_TEST_CASE(d_internal_tests_mock_stray, "an uninteresting call"),
    D_TEST_CASE(d_internal_tests_mock_stray_strict, "a strict mock's"),
    D_TEST_CASE(d_internal_tests_mock_stray_nice, "a nice mock's")
};

static const struct dj_test_case_spec
dj_internal_tests_mock_turn_rows[] =
{
    D_TEST_CASE(d_internal_tests_mock_out_of_turn, "an order broken"),
    D_TEST_CASE(d_internal_tests_mock_two_orders, "two orders kept"),
    D_TEST_CASE(d_internal_tests_mock_two_orders_broken, "one broken")
};

static const struct dj_test_case_spec
dj_internal_tests_mock_misused_rows[] =
{
    D_TEST_CASE(d_internal_tests_mock_misused, "a mock asked wrongly")
};

static const struct dj_test_case_spec
dj_internal_tests_mock_verify_rows[] =
{
    D_TEST_CASE(d_internal_tests_mock_verified, "checked before its end")
};

static const struct dj_test_case_spec
dj_internal_tests_mock_inside_rows[] =
{
    D_TEST_CASE(d_internal_tests_mock_inside, "a run inside a test")
};

// the tests
//------------------------------------------------------------------------------

/*
d_tests_test_suite_mock_met
  Expectations met and answered.
  Tests the following:
  - a call that meets each argument's matcher is answered by the
    expectation's result, and the fake still records it
  - results in turn, the last again, as many calls as results
  - what a pointer argument points to is set; a function of the fake's kind
    is called, a value fake returning its result
  - with no answer, the fake answers as a fake: its return_val
  - the last expectation made of those a call meets answers it
*/
bool
d_tests_test_suite_mock_met(void)
{
    struct dj_test_mock_expect* sent  = D_TEST_MOCK_EXPECT(d_tests_mock_send);
    struct dj_test_mock_expect* read  = D_TEST_MOCK_EXPECT(d_tests_mock_read);
    struct dj_test_mock_expect* lit   = D_TEST_MOCK_EXPECT(d_tests_mock_led);
    struct dj_test_mock_expect* other = NULL;
    int                         got   = 0;

    D_TEST_REQUIRE( (sent)  &&
                    (read)  &&
                    (lit) );

    // a result, the fake's record kept
    D_TEST_MOCK_ARG_STR(sent, 0, "ready");
    D_TEST_MOCK_ARG_SIZE(sent, 1, D_TEST_OP_EQ, 5u);
    D_TEST_MOCK_RETURNS(sent, int, 7);
    D_TEST_EXPECT(d_tests_mock_send("ready", 5u) == 7);
    D_TEST_EXPECT(d_tests_mock_send_fake.call_count == 1u);
    D_TEST_EXPECT(d_tests_mock_send_fake.arg1_val == 5u);

    // what an argument points to
    D_TEST_MOCK_SETS(read, 0, int, 42);
    D_TEST_MOCK_RETURNS(read, int, 0);
    D_TEST_EXPECT(d_tests_mock_read(&got) == 0);
    D_TEST_EXPECT(got == 42);

    // a function of the fake's kind
    D_TEST_MOCK_DOES(lit, d_internal_tests_mock_led_does);
    d_tests_mock_led(5);
    D_TEST_EXPECT(dj_internal_tests_mock_led_seen == 5);

    // results in turn: two calls, the second's result the second
    other = D_TEST_MOCK_EXPECT(d_tests_mock_send);
    D_TEST_MOCK_ARG_STR(other, 0, "twice");
    D_TEST_MOCK_RETURNS(other, int, 1);
    D_TEST_MOCK_RETURNS(other, int, 2);
    D_TEST_EXPECT(d_tests_mock_send("twice", 0u) == 1);
    D_TEST_EXPECT(d_tests_mock_send("twice", 0u) == 2);

    // the last made answers, here a function's result
    other = D_TEST_MOCK_EXPECT(d_tests_mock_send);
    D_TEST_MOCK_ARG_STR(other, 0, "late");
    D_TEST_MOCK_DOES(other, d_internal_tests_mock_send_does);
    D_TEST_EXPECT(d_tests_mock_send("late", 4u) == 104);

    // no answer: the fake's own, return_val
    other = D_TEST_MOCK_EXPECT(d_tests_mock_send);
    D_TEST_MOCK_ARG_STR(other, 0, "own");
    d_tests_mock_send_fake.return_val = -3;
    D_TEST_EXPECT(d_tests_mock_send("own", 1u) == -3);

    return true;
}

/*
d_tests_test_suite_mock_matchers
  Each kind of argument matcher.
  Tests the following:
  - integers by every operator; a pointer and NULL; a string's pattern; a
    double near another; a structure's own bytes and the bytes a pointer
    points to; the test's own matcher
  - counts: any number, none included; between a least and a most
*/
bool
d_tests_test_suite_mock_matchers(void)
{
    static const char                line[]  = "abc";
    const struct dj_tests_mock_point at      = { 1, 2 };
    struct dj_test_mock_expect*      even    = NULL;
    struct dj_test_mock_expect*      big     = NULL;
    struct dj_test_mock_expect*      near    = NULL;
    struct dj_test_mock_expect*      moved   = NULL;
    struct dj_test_mock_expect*      pattern = NULL;
    struct dj_test_mock_expect*      bytes   = NULL;
    struct dj_test_mock_expect*      none    = NULL;

    // the test's own matcher, and a comparison
    even = D_TEST_MOCK_EXPECT(d_tests_mock_led);
    D_TEST_MOCK_ARG_THAT(even, 0, d_internal_tests_mock_even, NULL);
    D_TEST_MOCK_ANY_TIMES(even);
    big  = D_TEST_MOCK_EXPECT(d_tests_mock_led);
    D_TEST_MOCK_ARG_INT(big, 0, D_TEST_OP_GT, 100);
    D_TEST_MOCK_BETWEEN(big, 1, 2);
    d_tests_mock_led(4);
    d_tests_mock_led(8);
    d_tests_mock_led(101);

    // near, within its tolerance
    near = D_TEST_MOCK_EXPECT(d_tests_mock_scale);
    D_TEST_MOCK_ARG_NEAR(near, 0, 1.5, 0.01);
    D_TEST_MOCK_RETURNS(near, double, 3.0);
    D_TEST_EXPECT(d_tests_mock_scale(1.505) == 3.0);

    // a structure's own bytes
    moved = D_TEST_MOCK_EXPECT(d_tests_mock_move);
    D_TEST_MOCK_ARG_BYTES(moved, 0, &at, sizeof(at));
    d_tests_mock_move(at);

    // a pattern, and the bytes a pointer points to
    pattern = D_TEST_MOCK_EXPECT(d_tests_mock_send);
    D_TEST_MOCK_ARG_STR_IS(pattern, 0, D_TEST_STR_STARTS, "ab");
    D_TEST_MOCK_ARG_SIZE(pattern, 1, D_TEST_OP_LE, 3u);
    bytes = D_TEST_MOCK_EXPECT(d_tests_mock_send);
    D_TEST_MOCK_ARG_MEM(bytes, 0, "xyz", 3u);
    D_TEST_MOCK_ARG_SIZE(bytes, 1, D_TEST_OP_NE, 0u);
    none  = D_TEST_MOCK_EXPECT(d_tests_mock_send);
    D_TEST_MOCK_ARG_NULL(none, 0);
    (void)d_tests_mock_send(line, 3u);
    (void)d_tests_mock_send("xyz-and-more", 12u);
    (void)d_tests_mock_send(NULL, 0u);

    return true;
}

/*
d_tests_test_suite_mock_failures
  What fails a test.
  Tests the following:
  - a call none of its fake's expectations meets: the call by its
    arguments, the expectations and the calls each took
  - a call past its expectation's most
  - an expectation short of its least, at the line it was made
*/
bool
d_tests_test_suite_mock_failures(void)
{
    struct dj_test_summary summary = {0};
    char* const            report  =
        d_internal_tests_mock_run(dj_internal_tests_mock_failing_rows,
                                  3u,
                                  D_TEST_MOCK_CALLS_NOTE,
                                  &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.tests_failed == 3u);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_tests_mock_send(\"other\", 0x"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "was not expected"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "its expectations: d_tests_mock_send(arg0 == "
                      "\"ready\")"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_tests_mock_led(3) was called more often than "
                      "expected"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "takes at most 1 call"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_tests_mock_ping() was called less often than "
                      "expected"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "1 call of its least 2"));
    free(report);

    return true;
}

/*
d_tests_test_suite_mock_misuse
  What a test asks of a mock wrongly fails it there.
  Tests the following:
  - a result of another size than the expectation's first
  - what an argument past a fake's tenth points to, and its matcher
*/
bool
d_tests_test_suite_mock_misuse(void)
{
    struct dj_test_summary summary = {0};
    char                   sizes[96] = {0};
    char* const            report  =
        d_internal_tests_mock_run(dj_internal_tests_mock_misused_rows,
                                  1u,
                                  D_TEST_MOCK_CALLS_NOTE,
                                  &summary);

    D_TEST_REQUIRE(report != NULL);
    (void)snprintf(sizes,
                   sizeof(sizes),
                   "a result of %lu bytes after ones of %lu",
                   (unsigned long)sizeof(double),
                   (unsigned long)sizeof(int));
    D_TEST_EXPECT(summary.tests_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              sizes));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "an expectation sets what an argument past a fake's "
                      "tenth points to"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "an expectation's matcher names an argument past a "
                      "fake's tenth"));
    free(report);

    return true;
}

/*
d_tests_test_suite_mock_uninteresting
  A call of a mock's fake with no expectation at all.
  Tests the following:
  - noted by default, the test passing; allowed quietly by a nice mock;
    failing in a strict mock
  - the run's choice where the mock has none: --mock-calls=fail fails it,
    allow passes it with no note
*/
bool
d_tests_test_suite_mock_uninteresting(void)
{
    struct dj_test_summary summary = {0};
    char*                  report  =
        d_internal_tests_mock_run(dj_internal_tests_mock_stray_rows,
                                  3u,
                                  D_TEST_MOCK_CALLS_NOTE,
                                  &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.tests == 3u);
    D_TEST_EXPECT(summary.tests_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "an uninteresting call: d_tests_mock_ping(), of a "
                      "mock with no expectation of it"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_tests_mock_ping() was called, uninteresting - its "
                      "mock, a strict one, has no expectation of it"));
    free(report);

    // the run's choice: fail
    memset(&summary,
           0,
           sizeof(summary));
    report = d_internal_tests_mock_run(dj_internal_tests_mock_stray_rows,
                                       1u,
                                       D_TEST_MOCK_CALLS_FAIL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.tests_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "its mock has no expectation of it, and the run fails "
                      "such calls (--mock-calls=fail)"));
    free(report);

    // and allow
    memset(&summary,
           0,
           sizeof(summary));
    report = d_internal_tests_mock_run(dj_internal_tests_mock_stray_rows,
                                       1u,
                                       D_TEST_MOCK_CALLS_ALLOW,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.tests == 1u) &&
                   (summary.tests_failed == 0u) );
    D_TEST_EXPECT(!d_tests_test_suite_contains(
                      report,
                      "of a mock with no expectation of it"));
    free(report);

    return true;
}

/*
d_tests_test_suite_mock_sequence
  Expectations in an order.
  Tests the following:
  - a call that meets the second before the first took its least fails,
    naming the first
  - the first, retired, meets no more: its call is unexpected, and it ends
    short
  - an expectation in two sequences comes before the later ones of each,
    which may come in either order after it; put in one twice, it keeps
    its place; and a call ahead of it in one retires it in both
*/
bool
d_tests_test_suite_mock_sequence(void)
{
    struct dj_test_summary summary = {0};
    char* const            report  =
        d_internal_tests_mock_run(dj_internal_tests_mock_turn_rows,
                                  3u,
                                  D_TEST_MOCK_CALLS_NOTE,
                                  &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.tests == 3u) &&
                   (summary.tests_failed == 2u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_tests_mock_led(arg0 == 2) met a call out of its "
                      "sequence - before it, d_tests_mock_ping()"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_tests_mock_ping() was not expected"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_tests_mock_led(arg0 == 2) met a call out of its "
                      "sequence"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "before it, d_tests_mock_led(arg0 == 1)"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "d_tests_mock_led(1) was not "
                                              "expected"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              ", retired"));
    free(report);

    return true;
}

/*
d_tests_test_suite_mock_frames
  Each test's own mocks.
  Tests the following:
  - a run inside a test sees none of the outer test's expectations: its
    call is a fake's, and the outer's expectation meets the outer's call
    after it
  - D_TEST_MOCK_VERIFY checks the frame's expectations before the test
    ends, and lets them go: the call after it is a fake's
  - the frame's choice is one of the three
*/
bool
d_tests_test_suite_mock_frames(void)
{
    struct dj_test_summary            summary = {0};
    struct dj_test_mock_expect* const lit     =
        D_TEST_MOCK_EXPECT(d_tests_mock_led);
    char*                             report  = NULL;

    D_TEST_MOCK_ARG_INT(lit, 0, D_TEST_OP_EQ, 9);

    // inside: the outer's expectation unseen
    report = d_internal_tests_mock_run(dj_internal_tests_mock_inside_rows,
                                       1u,
                                       D_TEST_MOCK_CALLS_FAIL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.tests == 1u) &&
                   (summary.tests_failed == 0u) );
    free(report);
    d_tests_mock_led(9);

    // checked before its end
    memset(&summary,
           0,
           sizeof(summary));
    report = d_internal_tests_mock_run(dj_internal_tests_mock_verify_rows,
                                       1u,
                                       D_TEST_MOCK_CALLS_NOTE,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.tests_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "0 calls of its 1"));
    free(report);
    D_TEST_EXPECT( (d_test_mocks_calls() >= D_TEST_MOCK_CALLS_NOTE) &&
                   (d_test_mocks_calls() <= D_TEST_MOCK_CALLS_FAIL) );

    return true;
}

/*
d_tests_test_suite_mock_flags
  The option.
  Tests the following:
  - the default is the knob's
  - --mock-calls= note, allow and fail; another word refused
*/
bool
d_tests_test_suite_mock_flags(void)
{
    struct dj_test_suite_options options;
    char*                        argv[2] = { "tests", NULL };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.mock_calls == D_INTERNAL_TEST_SUITE_MOCK_CALLS);
    options.stream = d_tests_test_suite_scratch();
    argv[1]        = "--mock-calls=fail";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.mock_calls == D_TEST_MOCK_CALLS_FAIL);
    argv[1]        = "--mock-calls=allow";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.mock_calls == D_TEST_MOCK_CALLS_ALLOW);
    argv[1]        = "--mock-calls=note";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.mock_calls == D_TEST_MOCK_CALLS_NOTE);
    argv[1]        = "--mock-calls=loud";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    if (options.stream)
    {
        (void)fclose(options.stream);
    }

    return true;
}
