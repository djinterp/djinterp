/*******************************************************************************
* djinterp [test]                                             register_tests_a.c
*
* Registered tests in a module the file names: block beta first, then two
* in block alpha, written after the one that runs first, so the run's order
* is read from the lines, not the order of writing; and a contract's
* instance, a block of its own, its tests reading the instance's table.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/test/c/register/register_tests_a.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#define D_TEST_MODULE registered  // this file's module
// djinterp
#include "./register_tests.h"  // d_tests_register_ran


D_TEST(beta, b_one, "the only test in block beta")
{
    D_TEST_EXPECT(1 + 1 == 2);

    return d_tests_register_ran(7);
}

D_TEST(alpha, a_two, "the first in block alpha, by its line")
{
    D_TEST_EXPECT(true);

    return d_tests_register_ran(4);
}

D_TEST(alpha, a_one, "the second in block alpha, by its line")
{
    D_TEST_REQUIRE(2 > 1);

    return d_tests_register_ran(5);
}

// dj_internal_tests_register_numbers
//   struct: the table the contract counted is written against: two numbers.
struct dj_internal_tests_register_numbers
{
    int one;
    int two;
};

static const struct dj_internal_tests_register_numbers
dj_internal_tests_register_first = { 9, 10 };

static bool
d_internal_tests_register_counted_one(void)
{
    const struct dj_internal_tests_register_numbers* const numbers =
        D_TEST_CONTRACT_TABLE(struct dj_internal_tests_register_numbers);

    D_TEST_REQUIRE(numbers != NULL);
    D_TEST_EXPECT(d_test_contract_name()[0] == 'f');

    return d_tests_register_ran(numbers->one);
}

static bool
d_internal_tests_register_counted_two(void)
{
    const struct dj_internal_tests_register_numbers* const numbers =
        D_TEST_CONTRACT_TABLE(struct dj_internal_tests_register_numbers);

    D_TEST_REQUIRE(numbers != NULL);

    return d_tests_register_ran(numbers->two);
}

// counted
//   constant: a contract: its two tests, each logging one of its table's
// numbers.
static const struct dj_test_case_spec counted[] =
{
    D_TEST_CASE(d_internal_tests_register_counted_one,
                "the table's first number"),
    D_TEST_CASE(d_internal_tests_register_counted_two,
                "the table's second number")
};

D_TEST_CONTRACT_RUN(counted, first, "the first numbers",
                    &dj_internal_tests_register_first, NULL);
