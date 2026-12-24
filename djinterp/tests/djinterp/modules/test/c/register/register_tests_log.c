/*******************************************************************************
* djinterp [test]                                           register_tests_log.c
*
* The log of the tests that ran, which register_tests.h declares: the
* numbers in the order they came, up to 64.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/test/c/register/register_tests_log.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./register_tests.h"  // corresponding header


// dj_internal_tests_register_numbers
//   variable: the numbers, in the order they came.
static int dj_internal_tests_register_numbers[64];

// dj_internal_tests_register_count
//   variable: how many came.
static size_t dj_internal_tests_register_count = 0u;

// dj_internal_tests_register_failing
//   variable: whether delta/fails_when_asked fails.
static bool dj_internal_tests_register_failing = false;

/*
d_tests_register_fail
  The supplied main's run never asks, so its tests all pass.
*/
void
d_tests_register_fail(
    bool _fail
)
{
    dj_internal_tests_register_failing = _fail;

    return;
}

/*
d_tests_register_failing
  What the test reads.
*/
bool
d_tests_register_failing(void)
{
    return dj_internal_tests_register_failing;
}

/*
d_tests_register_ran
  A number past the 64th is counted and not kept.
*/
bool
d_tests_register_ran(
    int _number
)
{
    if (dj_internal_tests_register_count < 64u)
    {
        dj_internal_tests_register_numbers[dj_internal_tests_register_count] =
            _number;
    }

    dj_internal_tests_register_count++;

    return true;
}

/*
d_tests_register_forget
  The next test is the log's first.
*/
void
d_tests_register_forget(void)
{
    dj_internal_tests_register_count = 0u;

    return;
}

/*
d_tests_register_log
  The count may pass 64; the numbers stop there.
*/
size_t
d_tests_register_log(
    const int** _numbers
)
{
    if (_numbers)
    {
        *_numbers = dj_internal_tests_register_numbers;
    }

    return dj_internal_tests_register_count;
}
