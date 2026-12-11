/*******************************************************************************
* djinterp [container]                                registry_tests_iterators.c
*
*
* path:      /tests/djinterp/c/container/registry/registry_tests_iterators.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.19
*                                                            revised: 2026.12.06
*******************************************************************************/
// djinterp
#include "./registry_tests.h"  // dj_test_row, d_tests_registry_iterator_new
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


//==============================================================================
// 1.  HELPER CALLBACKS
//==============================================================================

/**
 * @brief Returns true if the row's value field is > 0, as a predicate.
 *
 * @param[in] _row      the row tested, a struct dj_test_row.
 * @param[in] _context  unused.
 * @return `true` if the row's value field is > 0.
 */
static
bool
pred_value_positive(
    const void* _row,
    const void* _context
)
{

    (void)_context;

    if (!_row)
    {
        return false;
    }

    const struct dj_test_row* r = (const struct dj_test_row*)_row;

    return (r->value > 0);
}

/**
 * @brief Returns true if the row's value field is even, as a predicate.
 *
 * @param[in] _row      the row tested, a struct dj_test_row.
 * @param[in] _context  unused.
 * @return `true` if the row's value field is even.
 */
static
bool
pred_value_even(
    const void* _row,
    const void* _context
)
{

    (void)_context;

    if (!_row)
    {
        return false;
    }

    const struct dj_test_row* r = (const struct dj_test_row*)_row;

    return ((r->value % 2) == 0);
}

/**
 * @brief Adds each row's value to an int accumulator.
 *
 * @note Context is an int*. Always returns true (full traversal), as a visitor.
 *
 * @param[in,out] _row      the row visited, a struct dj_test_row.
 * @param[in]     _context  points to the int sum.
 * @return `true`: the traversal always continues.
 */
static
bool
visitor_sum_values(
    void* _row,
    void* _context
)
{
    if ( (!_row) ||
         (!_context) )
    {
        return true;
    }

    struct dj_test_row* r   = (struct dj_test_row*)_row;
    int*                sum = (int*)_context;

    *sum += r->value;

    return true;
}

/**
 * @brief Counts visits via context (int*).
 *
 * @note Returns false after 3 visits to test early termination, as a visitor.
 *
 * @param[in,out] _row      the row visited, unused.
 * @param[in]     _context  points to the int visit count.
 * @return `false` from the third visit on, or when _context is NULL; `true`
 *         before.
 */
static
bool
visitor_stop_at_three(
    void* _row,
    void* _context
)
{

    (void)_row;

    if (!_context)
    {
        return false;
    }

    int* count = (int*)_context;
    *count += 1;

    return (*count < 3);
}


//==============================================================================
// 2.  TEST FUNCTIONS
//==============================================================================

/*
d_tests_registry_iterator_new
  Tests the d_registry_iterator_new function.
  Tests the following:
  - returns iterator with registry set
  - current starts at 0
  - filter is NULL
  - filter_ctx is NULL
*/
bool
d_tests_registry_iterator_new(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_iterator_new");

    bool result = true;

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    if (reg)
    {
        struct dj_registry_iterator it = d_registry_iterator_new(reg);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "iter_new_reg",
                                   it.registry == reg,
                                   "Iterator should reference the registry");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "iter_new_current",
                                   it.current == 0,
                                   "Iterator should start at 0");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "iter_new_filter",
                                   it.filter == NULL,
                                   "Iterator filter should be NULL");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "iter_new_ctx",
                                   it.filter_ctx == NULL,
                                   "Iterator filter_ctx should be NULL");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_iterator_filtered
  Tests the d_registry_iterator_filtered function.
  Tests the following:
  - registry, filter, and context are stored
  - current starts at 0
*/
bool
d_tests_registry_iterator_filtered(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_iterator_filtered");

    bool result = true;
    int  ctx    = 42;

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    if (reg)
    {
        struct dj_registry_iterator it = d_registry_iterator_filtered(
                                             reg,
                                             pred_value_positive,
                                             &ctx);

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "iter_filt_reg",
                      it.registry == reg,
                      "Filtered iterator should reference the registry");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "iter_filt_current",
                                   it.current == 0,
                                   "Filtered iterator should start at 0");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "iter_filt_fn",
                                   it.filter == pred_value_positive,
                                   "Filter function should be stored");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "iter_filt_ctx",
                                   it.filter_ctx == &ctx,
                                   "Filter context should be stored");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_iterator_has_next
  Tests the d_registry_iterator_has_next function.
  Tests the following:
  - NULL iterator returns false
  - NULL registry in iterator returns false
  - empty registry returns false
  - populated registry returns true
  - returns false when exhausted
  - filtered iterator skips non-matching rows
*/
bool
d_tests_registry_iterator_has_next(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_iterator_has_next");

    bool result = true;

    // test 1: NULL iterator
    result &= D_TEST_CHECK_MSG(_suite,
                               "has_next_null",
                               d_container_code(d_registry_iterator_has_next(
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL iterator should return false");

    struct dj_registry_iterator it = {0};

    // test 2: NULL registry in iterator
    it.registry   = NULL;
    it.current    = 0;
    it.filter     = NULL;
    it.filter_ctx = NULL;

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "has_next_null_reg",
                  d_container_code(d_registry_iterator_has_next(&it)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT,
                  "Iterator with NULL registry should return false");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row = {0};

    if (reg)
    {
        // test 3: empty
        it = d_registry_iterator_new(reg);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "has_next_empty",
                      d_container_code(d_registry_iterator_has_next(
                                           &it)) == D_CONTAINER_STATUS_NO,
                      "Empty registry iterator should return false");

        // populate
        row.key = "a";  row.value = -1;
        d_registry_add(reg,
                       &row);
        row.key = "b";  row.value = 5;
        d_registry_add(reg,
                       &row);
        row.key = "c";  row.value = -2;
        d_registry_add(reg,
                       &row);

        // test 4: populated
        it = d_registry_iterator_new(reg);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "has_next_populated",
                      d_container_yes(d_registry_iterator_has_next(&it)),
                      "Populated registry iterator should return true");

        // test 5: exhausted
        it.current = 3;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "has_next_exhausted",
                                   d_container_code(
                                       d_registry_iterator_has_next(
                                           &it)) == D_CONTAINER_STATUS_NO,
                                   "Exhausted iterator should return false");

        // test 6: filtered (only value > 0 => row "b")
        it = d_registry_iterator_filtered(reg,
                                          pred_value_positive,
                                          NULL);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "has_next_filtered",
                      d_container_yes(d_registry_iterator_has_next(&it)),
                      "Filtered iterator should find row with value > 0");

        // advance past all rows
        it.current = 3;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "has_next_filt_exhausted",
                      d_container_code(d_registry_iterator_has_next(
                                           &it)) == D_CONTAINER_STATUS_NO,
                      "Filtered exhausted iterator should return false");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_iterator_next
  Tests the d_registry_iterator_next function.
  Tests the following:
  - NULL iterator returns NULL
  - NULL registry returns NULL
  - iterates through all rows in order
  - returns NULL when exhausted
  - filtered iterator skips non-matching rows
*/
bool
d_tests_registry_iterator_next(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_iterator_next");

    bool result = true;

    void* got = NULL;

    // test 1: NULL iterator
    result &= D_TEST_CHECK_MSG(_suite,
                               "next_null",
                               d_container_code(d_registry_iterator_next(
                                                    NULL,
                                                    &got)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL iterator should return NULL");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_registry_iterator it  = {0};
    struct dj_test_row          row = {0};
    struct dj_test_row*         r   = NULL;

    if (reg)
    {
        row.key = "alpha";  row.value = 10;
        d_registry_add(reg,
                       &row);
        row.key = "beta";   row.value = -5;
        d_registry_add(reg,
                       &row);
        row.key = "gamma";  row.value = 20;
        d_registry_add(reg,
                       &row);

        // test 2: iterate all
        it = d_registry_iterator_new(reg);
        int visit_count = 0;

        while (d_container_yes(d_registry_iterator_has_next(&it)))
        {
            (void)d_registry_iterator_next(&it,
                                           &got);
            r = (struct dj_test_row*)got;

            if (r)
            {
                visit_count++;
            }
        }

        result &= D_TEST_CHECK_MSG(_suite,
                                   "next_all",
                                   visit_count == 3,
                                   "Should iterate through all 3 rows");

        // test 3: exhausted returns NULL
        result &= D_TEST_CHECK_MSG(_suite,
                                   "next_exhausted",
                                   d_container_code(
                                       d_registry_iterator_next(
                                           &it,
                                           &got)) == D_CONTAINER_STATUS_EMPTY,
                                   "Exhausted iterator should return NULL");

        // test 4: filtered iterator skips beta (value < 0)
        it = d_registry_iterator_filtered(reg,
                                          pred_value_positive,
                                          NULL);
        visit_count = 0;

        while (d_container_yes(d_registry_iterator_next(&it,
                                                        &got)))
        {
            r = (struct dj_test_row*)got;

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "next_filt_positive",
                          r->value > 0,
                          "Filtered next should only return positive values");

            visit_count++;
        }

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "next_filt_count",
                      visit_count == 2,
                      "Filtered iterator should visit 2 rows (alpha, gamma)");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_iterator_reset
  Tests the d_registry_iterator_reset function.
  Tests the following:
  - NULL iterator does not crash
  - resets current back to 0
  - can iterate again after reset
*/
bool
d_tests_registry_iterator_reset(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_iterator_reset");

    bool result = true;

    // test 1: NULL does not crash
    d_registry_iterator_reset(NULL);
    result &= D_TEST_CHECK_MSG(_suite,
                               "reset_null",
                               true,
                               "NULL iterator reset should not crash");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_registry_iterator it  = {0};
    struct dj_test_row          row = {0};
    void*                       got = NULL;

    if (reg)
    {
        row.key = "a";  row.value = 1;
        d_registry_add(reg,
                       &row);
        row.key = "b";  row.value = 2;
        d_registry_add(reg,
                       &row);

        // exhaust iterator
        it = d_registry_iterator_new(reg);
        int count1 = 0;

        while (d_container_yes(d_registry_iterator_next(&it,
                                                        &got)))
        {
            count1++;
        }

        // test 2: reset
        d_registry_iterator_reset(&it);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reset_current",
                                   it.current == 0,
                                   "Current should be 0 after reset");

        // test 3: iterate again
        int count2 = 0;

        while (d_container_yes(d_registry_iterator_next(&it,
                                                        &got)))
        {
            count2++;
        }

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reset_reiterate",
                                   ( (count1 == count2) &&
                                     (count2 == 2) ),
                                   "Should iterate same count after reset");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_foreach
  Tests the d_registry_foreach function.
  Tests the following:
  - NULL registry does not crash
  - NULL visitor does not crash
  - visits all rows in order
  - context pointer is passed through
  - returning false from visitor stops iteration early
*/
bool
d_tests_registry_foreach(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_foreach");

    bool result = true;

    int sum = 0;

    // test 1: NULL registry
    d_registry_foreach(NULL,
                       visitor_sum_values,
                       &sum);
    result &= D_TEST_CHECK_MSG(_suite,
                               "foreach_null_reg",
                               true,
                               "NULL registry foreach should not crash");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row         = {0};
    int                visit_count = 0;

    if (reg)
    {
        // test 2: NULL visitor
        d_registry_foreach(reg,
                           NULL,
                           NULL);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "foreach_null_visitor",
                                   true,
                                   "NULL visitor foreach should not crash");

        // populate
        row.key = "a";  row.value = 10;
        d_registry_add(reg,
                       &row);
        row.key = "b";  row.value = 20;
        d_registry_add(reg,
                       &row);
        row.key = "c";  row.value = 30;
        d_registry_add(reg,
                       &row);
        row.key = "d";  row.value = 40;
        d_registry_add(reg,
                       &row);
        row.key = "e";  row.value = 50;
        d_registry_add(reg,
                       &row);

        // test 3: visit all, sum values
        sum = 0;
        d_registry_foreach(reg,
                           visitor_sum_values,
                           &sum);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "foreach_sum",
                                   sum == 150,
                                   "Sum of all values should be 150");

        // test 4: early termination (stops after 3)
        visit_count = 0;
        d_registry_foreach(reg,
                           visitor_stop_at_three,
                           &visit_count);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "foreach_early_stop",
                      visit_count == 3,
                      "Visitor returning false should stop at 3 visits");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_foreach_if
  Tests the d_registry_foreach_if function.
  Tests the following:
  - NULL registry does not crash
  - NULL visitor does not crash
  - NULL predicate visits all rows (no filtering)
  - with predicate, only matching rows are visited
  - early termination works with predicate
*/
bool
d_tests_registry_foreach_if(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_foreach_if");

    bool result = true;

    // test 1: NULL registry
    int sum = 0;
    d_registry_foreach_if(NULL,
                          pred_value_even,
                          NULL,
                          visitor_sum_values,
                          &sum);
    result &= D_TEST_CHECK_MSG(_suite,
                               "foreach_if_null_reg",
                               true,
                               "NULL registry foreach_if should not crash");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row = {0};

    if (reg)
    {
        // test 2: NULL visitor
        d_registry_foreach_if(reg,
                              pred_value_even,
                              NULL,
                              NULL,
                              NULL);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "foreach_if_null_visitor",
                                   true,
                                   "NULL visitor foreach_if should not crash");

        // populate
        row.key = "a";  row.value = 1;
        d_registry_add(reg,
                       &row);
        row.key = "b";  row.value = 2;
        d_registry_add(reg,
                       &row);
        row.key = "c";  row.value = 3;
        d_registry_add(reg,
                       &row);
        row.key = "d";  row.value = 4;
        d_registry_add(reg,
                       &row);

        // test 3: NULL predicate visits all
        sum = 0;
        d_registry_foreach_if(reg,
                              NULL,
                              NULL,
                              visitor_sum_values,
                              &sum);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "foreach_if_null_pred",
                      sum == 10,
                      "NULL predicate should visit all rows (sum=10)");

        // test 4: with predicate, only even values
        sum = 0;
        d_registry_foreach_if(reg,
                              pred_value_even,
                              NULL,
                              visitor_sum_values,
                              &sum);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "foreach_if_even",
                                   sum == 6,
                                   "Even predicate should sum to 6 (2+4)");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_iterators_all
  Aggregation function that runs all iterator tests.
*/
bool
d_tests_registry_iterators_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "registry_iterators_all");

    bool result = true;

    result &= d_tests_registry_iterator_new(_suite);
    result &= d_tests_registry_iterator_filtered(_suite);
    result &= d_tests_registry_iterator_has_next(_suite);
    result &= d_tests_registry_iterator_next(_suite);
    result &= d_tests_registry_iterator_reset(_suite);
    result &= d_tests_registry_foreach(_suite);
    result &= d_tests_registry_foreach_if(_suite);

    return result;
}
