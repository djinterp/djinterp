/*******************************************************************************
* djinterp [test]                                        test_suite_tests_fake.c
*
* test_suite.h's suite, section 22, and test_fake.h: fakes of functions. Each
* kind and arity, results by value, sequence and custom function, the
* histories and their room, the order of calls across fakes, and the resets:
* one, every one, and the runner's before each test, before its hook and
* between attempts of a test run again.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_fake.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// the fakes
//------------------------------------------------------------------------------

// dj_tests_fake_point
//   struct: a result a fake returns by value.
struct dj_tests_fake_point
{
    int x;
    int y;
};

D_TEST_FAKE_VOID(d_tests_fake_ping)
D_TEST_FAKE_VOID(d_tests_fake_led, int)
D_TEST_FAKE_VALUE(int, d_tests_fake_send, const char*, size_t)
D_TEST_FAKE_VALUE(struct dj_tests_fake_point, d_tests_fake_at, double)
D_TEST_FAKE_VALUE(long, d_tests_fake_ten, int, int, int, int, int, int, int,
                  int, int, int)
D_TEST_FAKE_VALUE_DECLARE(unsigned, d_tests_fake_split, unsigned)
D_TEST_FAKE_VALUE_DEFINE(unsigned, d_tests_fake_split, unsigned)

/**
 * @brief A custom result: twice the length given.
 *
 * @param[in] _text    ignored.
 * @param[in] _length  the length.
 * @return twice it.
 */
static int
d_internal_tests_fake_twice(
    const char* _text,
    size_t      _length
)
{
    (void)_text;

    return (int)(_length * 2u);
}

/*
d_tests_test_suite_fake_calls
  A fake's record.
  Tests the following:
  - a void fake of no parameters and of one counts its calls and keeps its
    last argument; one of ten keeps each
  - a value fake returns return_val, then its sequence in turn, the last
    again once they run out, then custom_fake's result before either
  - a struct is returned by value; the declared and defined forms make one
    fake
  - the histories keep each call's arguments and results while there is
    room, and count those past it
  - the order of calls across the fakes, and its count
*/
bool
d_tests_test_suite_fake_calls(void)
{
    int                        seq[3] = { 7, 8, 9 };
    struct dj_tests_fake_point point  = {0};

    d_test_fakes_reset();
    d_tests_fake_ping();
    d_tests_fake_led(4);
    d_tests_fake_led(5);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_ping_fake.call_count, 1u);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_led_fake.call_count, 2u);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_led_fake.arg0_val, 5);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_led_fake.arg0_history[0], 4);
    D_TEST_EXPECT(d_tests_fake_ten(1, 2, 3, 4, 5, 6, 7, 8, 9, 10) == 0L);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_ten_fake.arg9_val, 10);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_ten_fake.arg4_history[0], 5);

    d_tests_fake_send_fake.return_val = 3;
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send("a", 1u), 3);
    D_TEST_FAKE_RETURN_SEQ(d_tests_fake_send, seq, 3);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send("b", 2u), 7);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send("c", 3u), 8);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send("d", 4u), 9);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send("e", 5u), 9);
    d_tests_fake_send_fake.custom_fake = d_internal_tests_fake_twice;
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send("f", 21u), 42);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_send_fake.call_count, 6u);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_send_fake.arg1_history[2], 3u);
    D_TEST_EXPECT(strcmp(d_tests_fake_send_fake.arg0_val, "f") == 0);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send_fake.return_val_history[4], 9);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send_fake.return_val_history[5], 42);

    d_tests_fake_at_fake.return_val.x = 6;
    point = d_tests_fake_at(1.5);
    D_TEST_EXPECT_EQ_INT(point.x, 6);
    D_TEST_EXPECT(d_tests_fake_at_fake.arg0_val == 1.5);
    D_TEST_EXPECT_EQ_UINT(d_tests_fake_split(3u), 0u);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_split_fake.call_count, 1u);

    // the room, and past it
    for (size_t i = 0; i < D_TEST_FAKE_HISTORY + 2u; i++)
    {
        d_tests_fake_led((int)i);
    }

    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_led_fake.arg_history_len,
                          D_TEST_FAKE_HISTORY);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_led_fake.arg_histories_dropped, 4u);

    // the order across the fakes
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(0, d_tests_fake_ping));
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(1, d_tests_fake_led));
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(3, d_tests_fake_ten));
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(4, d_tests_fake_send));
    D_TEST_EXPECT(!D_TEST_FAKE_CALLED_AT(4, d_tests_fake_led));
    D_TEST_EXPECT(d_test_fake_calls() == 12u + D_TEST_FAKE_HISTORY + 2u);
    D_TEST_EXPECT(d_test_fake_call(d_test_fake_calls()) == NULL);
    D_TEST_EXPECT(strcmp(d_test_fake_call(0)->name,
                         "d_tests_fake_ping") == 0);

    return true;
}

/*
d_tests_test_suite_fake_resets
  The resets.
  Tests the following:
  - D_TEST_FAKE_RESET forgets one fake's calls, arguments and results, and
    what it returns, its custom function too
  - d_test_fakes_reset forgets every fake's, and the order
  - NULL is ignored
*/
bool
d_tests_test_suite_fake_resets(void)
{
    d_tests_fake_send_fake.return_val  = 5;
    d_tests_fake_send_fake.custom_fake = d_internal_tests_fake_twice;
    (void)d_tests_fake_send("a", 1u);
    d_tests_fake_ping();
    D_TEST_FAKE_RESET(d_tests_fake_send);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_send_fake.call_count, 0u);
    D_TEST_EXPECT(d_tests_fake_send_fake.custom_fake == NULL);
    D_TEST_EXPECT_EQ_INT(d_tests_fake_send("b", 2u), 0);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_ping_fake.call_count, 1u);
    d_test_fakes_reset();
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_ping_fake.call_count, 0u);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_send_fake.call_count, 0u);
    D_TEST_EXPECT(d_test_fake_calls() == 0u);
    D_TEST_EXPECT(d_test_fake_call(0) == NULL);
    d_test_fake_reset(NULL);
    d_test_fake_enter(NULL);
    d_test_fake_called(NULL);

    return true;
}

// the inner tests: the runner's resets
//------------------------------------------------------------------------------

// dj_internal_tests_fake_seen
//   variable: what the inner tests found, a value each.
static size_t dj_internal_tests_fake_seen[4] = {0u};

// configures the fake for each test of the block
static bool
d_internal_tests_fake_before(void)
{
    d_tests_fake_send_fake.return_val = 11;

    return true;
}

// calls the fake twice
static bool
d_internal_tests_fake_first(void)
{
    (void)d_tests_fake_send("x", 1u);
    dj_internal_tests_fake_seen[0] = (size_t)d_tests_fake_send("y", 2u);
    D_TEST_EXPECT(true);

    return true;
}

// finds the fake as new, but for the hook's setting
static bool
d_internal_tests_fake_second(void)
{
    dj_internal_tests_fake_seen[1] = d_tests_fake_send_fake.call_count;
    dj_internal_tests_fake_seen[2] = (size_t)d_tests_fake_send("z", 3u);
    D_TEST_EXPECT(true);

    return true;
}

// fails on its first attempt, its fake new on its second
static bool
d_internal_tests_fake_retried(void)
{
    (void)d_tests_fake_send("r", 4u);
    dj_internal_tests_fake_seen[3]++;
    D_TEST_EXPECT(d_tests_fake_send_fake.call_count == 1u);
    D_TEST_EXPECT(dj_internal_tests_fake_seen[3] >= 2u);

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_fake_rows[] =
{
    D_TEST_CASE(d_internal_tests_fake_first, "calls the fake"),
    D_TEST_CASE(d_internal_tests_fake_second, "finds it new"),
    D_TEST_CASE(d_internal_tests_fake_retried, "run again, it new again")
};

static const struct dj_test_block_spec
dj_internal_tests_fake_blocks[] =
{
    { "calls", "tests of a fake", dj_internal_tests_fake_rows, 3u,
      NULL, NULL, d_internal_tests_fake_before, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_fake_module =
{
    "faked", "the inner module", dj_internal_tests_fake_blocks, 1u,
    NULL, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_fake_modules[] = { &dj_internal_tests_fake_module };

/*
d_tests_test_suite_fake_runner
  The runner's resets.
  Tests the following:
  - each test finds every fake as new: its calls forgotten, what it returns
    as the block's before_each set it, which runs after the reset
  - a test run again finds them new again on its next attempt
  - a suite run inside a test resets them too, as any run does
*/
bool
d_tests_test_suite_fake_runner(void)
{
    char* argv[5] = { "tests", "--output=none", "--no-table",
                      "--retries=1", NULL };
    int   code    = 0;

    d_tests_fake_ping();
    memset(dj_internal_tests_fake_seen,
           0,
           sizeof(dj_internal_tests_fake_seen));
    code = d_test_run_modules(4,
                              argv,
                              "faked",
                              dj_internal_tests_fake_modules,
                              1u);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT_EQ_SIZE(dj_internal_tests_fake_seen[0], 11u);
    D_TEST_EXPECT_EQ_SIZE(dj_internal_tests_fake_seen[1], 0u);
    D_TEST_EXPECT_EQ_SIZE(dj_internal_tests_fake_seen[2], 11u);
    D_TEST_EXPECT_EQ_SIZE(dj_internal_tests_fake_seen[3], 2u);
    D_TEST_EXPECT_EQ_SIZE(d_tests_fake_ping_fake.call_count, 0u);

    return true;
}
