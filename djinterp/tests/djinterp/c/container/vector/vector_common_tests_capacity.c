/*******************************************************************************
* djinterp [container]                            vector_common_tests_capacity.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_common_tests_capacity.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./vector_common_tests.h"  // d_tests_vector_common_reserve
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_vector_common_reserve
  Tests the d_vector_common_reserve function for reserving storage capacity.
  Tests the following:
  - NULL parameter handling
  - zero element_size rejection
  - no-op when new capacity <= current capacity
  - successful reallocation when growing
  - capacity correctly updated after reservation
  - existing elements preserved after reallocation
*/
bool
d_tests_vector_common_reserve(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_common_reserve");

    bool result = true;

    // test 1: NULL elements pointer should fail
    size_t capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_null_elements",
                               d_container_code(
                                   d_vector_common_reserve(
                                       NULL,
                                       5,
                                       &capacity,
                                       sizeof(int),
                                       20)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements pointer should return D_FAILURE");

    // test 2: NULL capacity pointer should fail
    void* elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_null_capacity",
                               d_container_code(
                                   d_vector_common_reserve(
                                       &elements,
                                       5,
                                       NULL,
                                       sizeof(int),
                                       20)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL capacity pointer should return D_FAILURE");

    free(elements);

    // test 3: zero element_size should fail
    elements = malloc(10 * sizeof(int));
    capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_zero_element_size",
                               d_container_code(d_vector_common_reserve(
                                                    &elements,
                                                    5,
                                                    &capacity,
                                                    0,
                                                    20)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return D_FAILURE");

    free(elements);

    // test 4: new capacity <= current capacity should be no-op success
    elements = malloc(20 * sizeof(int));
    capacity = 20;
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "reserve_no_op_success",
                  d_container_ok(d_vector_common_reserve(&elements,
                                                         5,
                                                         &capacity,
                                                         sizeof(int),
                                                         10)),
                  "Smaller capacity should return D_SUCCESS (no-op)");

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "reserve_no_op_capacity_unchanged",
                  capacity == 20,
                  "Capacity should remain unchanged for smaller request");

    free(elements);

    // test 5: successful reservation with larger capacity
    elements = NULL;
    capacity = 0;

    size_t count = 0;

    // initialize first
    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         5);

    // add some elements to verify preservation
    {
        int* int_elements = (int*)elements;
        int_elements[0] = 100;
        int_elements[1] = 200;
        int_elements[2] = 300;
        count = 3;
    }

    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_grow_success",
                               d_container_ok(d_vector_common_reserve(
                                                  &elements,
                                                  count,
                                                  &capacity,
                                                  sizeof(int),
                                                  50)),
                               "Growing capacity should return D_SUCCESS");

    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_grow_capacity_updated",
                               capacity == 50,
                               "Capacity should be updated to new value");

    // test 6: verify existing elements preserved
    {
        int* int_elements = (int*)elements;
        bool preserved    = (int_elements[0] == 100)  &&
                            (int_elements[1] == 200)  &&
                            (int_elements[2] == 300);

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "reserve_elements_preserved",
                      preserved,
                      "Existing elements should be preserved after reserve");
    }

    if (elements)
    {
        free(elements);
    }

    return result;
}

/*
d_tests_vector_common_shrink_to_fit
  Tests the d_vector_common_shrink_to_fit function for reducing capacity.
  Tests the following:
  - NULL parameter handling
  - zero element_size rejection
  - no-op when capacity equals count
  - empty vector handling (count == 0)
  - successful shrink for non-empty vector
  - elements preserved after shrink
*/
bool
d_tests_vector_common_shrink_to_fit(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_common_shrink_to_fit");

    bool result = true;

    // test 1: NULL elements pointer should fail
    size_t capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "shrink_null_elements",
                               d_container_code(d_vector_common_shrink_to_fit(
                                                    NULL,
                                                    5,
                                                    &capacity,
                                                    sizeof(int))) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements pointer should return D_FAILURE");

    // test 2: NULL capacity pointer should fail
    void* elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "shrink_null_capacity",
                               d_container_code(d_vector_common_shrink_to_fit(
                                                    &elements,
                                                    5,
                                                    NULL,
                                                    sizeof(int))) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL capacity pointer should return D_FAILURE");

    free(elements);

    // test 3: zero element_size should fail
    elements = malloc(10 * sizeof(int));
    capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "shrink_zero_element_size",
                               d_container_code(d_vector_common_shrink_to_fit(
                                                    &elements,
                                                    5,
                                                    &capacity,
                                                    0)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return D_FAILURE");

    free(elements);

    // test 4: no-op when capacity equals count
    elements = malloc(5 * sizeof(int));
    capacity = 5;
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "shrink_equal_no_op",
                  d_container_ok(d_vector_common_shrink_to_fit(&elements,
                                                               5,
                                                               &capacity,
                                                               sizeof(int))),
                  "Equal capacity and count should return D_SUCCESS");

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "shrink_equal_capacity_unchanged",
                  capacity == 5,
                  "Capacity should remain unchanged when equal to count");

    free(elements);

    // test 5: empty vector (count == 0) should free and nullify
    elements = malloc(10 * sizeof(int));
    capacity = 10;
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "shrink_empty_success",
                  d_container_ok(d_vector_common_shrink_to_fit(&elements,
                                                               0,
                                                               &capacity,
                                                               sizeof(int))),
                  "Shrinking empty vector should return D_SUCCESS");

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "shrink_empty_elements_null",
                  elements == NULL,
                  "Elements should be NULL after shrinking empty vector");

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "shrink_empty_capacity_zero",
                  capacity == 0,
                  "Capacity should be 0 after shrinking empty vector");

    // test 6: successful shrink for non-empty vector
    elements = NULL;
    capacity = 0;

    size_t count = 0;

    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         50);

    // add some elements
    {
        int* int_elements = (int*)elements;
        int_elements[0] = 111;
        int_elements[1] = 222;
        int_elements[2] = 333;
        count = 3;
    }

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "shrink_valid_success",
                  d_container_ok(d_vector_common_shrink_to_fit(&elements,
                                                               count,
                                                               &capacity,
                                                               sizeof(int))),
                  "Shrinking valid vector should return D_SUCCESS");

    result &= D_TEST_CHECK_MSG(_suite,
                               "shrink_valid_capacity_reduced",
                               capacity == 3,
                               "Capacity should be reduced to count");

    // test 7: verify elements preserved
    {
        int* int_elements = (int*)elements;
        bool preserved    = (int_elements[0] == 111)  &&
                            (int_elements[1] == 222)  &&
                            (int_elements[2] == 333);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_elements_preserved",
                                   preserved,
                                   "Elements should be preserved after shrink");
    }

    if (elements)
    {
        free(elements);
    }

    return result;
}

/*
d_tests_vector_common_ensure_capacity
  Tests the d_vector_common_ensure_capacity function for ensuring minimum
  capacity exists.
  Tests the following:
  - NULL parameter handling
  - zero element_size rejection
  - no-op when sufficient capacity exists
  - growth by the growth ratio, whatever it is set to
  - capacity never less than required
*/
bool
d_tests_vector_common_ensure_capacity(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_common_ensure_capacity");

    bool result = true;

    // test 1: NULL elements pointer should fail
    size_t capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_null_elements",
                               d_container_code(
                                   d_vector_common_ensure_capacity(
                                       NULL,
                                       5,
                                       &capacity,
                                       sizeof(int),
                                       20)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements pointer should return D_FAILURE");

    // test 2: NULL capacity pointer should fail
    void* elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_null_capacity",
                               d_container_code(
                                   d_vector_common_ensure_capacity(
                                       &elements,
                                       5,
                                       NULL,
                                       sizeof(int),
                                       20)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL capacity pointer should return D_FAILURE");

    free(elements);

    // test 3: zero element_size should fail
    elements = malloc(10 * sizeof(int));
    capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_zero_element_size",
                               d_container_code(d_vector_common_ensure_capacity(
                                                    &elements,
                                                    5,
                                                    &capacity,
                                                    0,
                                                    20)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return D_FAILURE");

    free(elements);

    // test 4: no-op when sufficient capacity exists
    elements = malloc(20 * sizeof(int));
    capacity = 20;
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "ensure_sufficient_no_op",
                  d_container_ok(d_vector_common_ensure_capacity(&elements,
                                                                 5,
                                                                 &capacity,
                                                                 sizeof(int),
                                                                 10)),
                  "Sufficient capacity should return D_SUCCESS (no-op)");

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "ensure_sufficient_unchanged",
                  capacity == 20,
                  "Capacity should remain unchanged when sufficient");

    free(elements);

    // test 5: growth from zero capacity
    elements = NULL;
    capacity = 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_from_zero_success",
                               d_container_ok(d_vector_common_ensure_capacity(
                                                  &elements,
                                                  0,
                                                  &capacity,
                                                  sizeof(int),
                                                  10)),
                               "Growing from zero capacity should succeed");

    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_from_zero_meets_required",
                               capacity >= 10,
                               "Capacity should be at least required amount");

    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_from_zero_allocated",
                               elements != NULL,
                               "Elements should be allocated");

    if (elements)
    {
        free(elements);
    }

    // test 6: growth applies growth factor
    elements = NULL;
    capacity = 0;

    size_t count = 0;

    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         10);

    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_growth_factor_success",
                               d_container_ok(d_vector_common_ensure_capacity(
                                                  &elements,
                                                  count,
                                                  &capacity,
                                                  sizeof(int),
                                                  15)),
                               "Growth with factor should succeed");

    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_growth_factor_meets_required",
                               capacity >= 15,
                               "Capacity should meet required amount");

    // the capacity is the first step of the ratio from 10 that reaches 15,
    // each step adding at least one: 20 at the default 2/1, 15 at 3/2
    size_t expected = 10;

    while (expected < 15)
    {
        size_t step = ((expected * (size_t)D_VECTOR_GROWTH_NUM) /
                       (size_t)D_VECTOR_GROWTH_DEN);
        expected = (step > expected) ? step : (expected + 1);
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "ensure_growth_factor_applied",
                              (capacity == expected),
                              "Capacity grows by the ratio until it fits") &&
             result;

    if (elements)
    {
        free(elements);
    }

    return result;
}

/*
d_tests_vector_common_grow
  Tests the d_vector_common_grow function, which grows capacity by the
  growth ratio (doubling it at the default 2/1).
  Tests the following:
  - NULL parameter handling
  - zero element_size rejection
  - growth from zero capacity (uses default)
  - growth by the growth ratio, whatever it is set to
  - existing elements preserved
*/
bool
d_tests_vector_common_grow(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_common_grow");

    bool result = true;

    // test 1: NULL elements pointer should fail
    size_t capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "grow_null_elements",
                               d_container_code(d_vector_common_grow(
                                                    NULL,
                                                    5,
                                                    &capacity,
                                                    sizeof(int))) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements pointer should return D_FAILURE");

    // test 2: NULL capacity pointer should fail
    void* elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "grow_null_capacity",
                               d_container_code(d_vector_common_grow(
                                                    &elements,
                                                    5,
                                                    NULL,
                                                    sizeof(int))) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL capacity pointer should return D_FAILURE");

    free(elements);

    // test 3: zero element_size should fail
    elements = malloc(10 * sizeof(int));
    capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "grow_zero_element_size",
                               d_container_code(d_vector_common_grow(&elements,
                                                                     5,
                                                                     &capacity,
                                                                     0)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return D_FAILURE");

    free(elements);

    // test 4: growth from zero capacity uses default
    elements = NULL;
    capacity = 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "grow_from_zero_success",
                               d_container_ok(d_vector_common_grow(
                                                  &elements,
                                                  0,
                                                  &capacity,
                                                  sizeof(int))),
                               "Growing from zero capacity should succeed");

    result &= D_TEST_CHECK_MSG(_suite,
                               "grow_from_zero_default",
                               capacity == D_VECTOR_DEFAULT_CAPACITY,
                               "Zero capacity should grow to default capacity");

    if (elements)
    {
        free(elements);
    }

    // test 5: growth with growth factor applied
    elements = NULL;
    capacity = 0;

    size_t count = 0;

    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         16);

    // add elements
    {
        int* int_elements = (int*)elements;
        int_elements[0] = 1;
        int_elements[1] = 2;
        int_elements[2] = 3;
        count = 3;
    }

    result &= D_TEST_CHECK_MSG(_suite,
                               "grow_factor_success",
                               d_container_ok(d_vector_common_grow(
                                                  &elements,
                                                  count,
                                                  &capacity,
                                                  sizeof(int))),
                               "Growing with factor should succeed");

    // 16 grows by the ratio, and by at least one: to 32 at the default 2/1,
    // 24 at 3/2
    size_t expected = ((16 * (size_t)D_VECTOR_GROWTH_NUM) /
                       (size_t)D_VECTOR_GROWTH_DEN);
    expected = (expected > 16) ? expected : 17;
    result  &= D_TEST_CHECK_MSG(_suite,
                                "grow_factor_doubled",
                                (capacity == expected),
                                "Capacity grows by the ratio");

    // test 6: verify elements preserved
    {
        int* int_elements = (int*)elements;
        bool preserved    = (int_elements[0] == 1)  &&
                            (int_elements[1] == 2)  &&
                            (int_elements[2] == 3);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "grow_elements_preserved",
                                   preserved,
                                   "Elements should be preserved after growth");
    }

    if (elements)
    {
        free(elements);
    }

    return result;
}

/*
d_tests_vector_common_maybe_shrink
  Tests the d_vector_common_maybe_shrink function for conditional shrinking.
  Tests the following:
  - NULL parameter handling
  - zero element_size rejection
  - no shrink when capacity at or below minimum
  - no shrink when usage above threshold
  - successful shrink when usage below threshold
  - elements preserved after shrink
*/
bool
d_tests_vector_common_maybe_shrink(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_common_maybe_shrink");

    bool result = true;

    // test 1: NULL elements pointer should fail
    size_t capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_null_elements",
                               d_container_code(d_vector_common_maybe_shrink(
                                                    NULL,
                                                    1,
                                                    &capacity,
                                                    sizeof(int))) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements pointer should return D_FAILURE");

    // test 2: NULL capacity pointer should fail
    void* elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_null_capacity",
                               d_container_code(d_vector_common_maybe_shrink(
                                                    &elements,
                                                    1,
                                                    NULL,
                                                    sizeof(int))) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL capacity pointer should return D_FAILURE");

    free(elements);

    // test 3: zero element_size should fail
    elements = malloc(10 * sizeof(int));
    capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_zero_element_size",
                               d_container_code(d_vector_common_maybe_shrink(
                                                    &elements,
                                                    1,
                                                    &capacity,
                                                    0)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return D_FAILURE");

    free(elements);

    // test 4: no shrink when capacity at minimum
    elements = malloc(D_VECTOR_MIN_CAPACITY * sizeof(int));
    capacity = D_VECTOR_MIN_CAPACITY;
    size_t count = 1;
    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_at_min_success",
                               d_container_ok(d_vector_common_maybe_shrink(
                                                  &elements,
                                                  count,
                                                  &capacity,
                                                  sizeof(int))),
                               "At minimum capacity should return D_SUCCESS");

    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_at_min_unchanged",
                               capacity == D_VECTOR_MIN_CAPACITY,
                               "Capacity should remain at minimum");

    free(elements);

    // test 5: no shrink when usage above threshold (25%)
    elements = NULL;
    count    = 0;
    capacity = 0;
    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         100);
    count = 30;  // 30% usage, above 25% threshold

    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_above_threshold_success",
                               d_container_ok(d_vector_common_maybe_shrink(
                                                  &elements,
                                                  count,
                                                  &capacity,
                                                  sizeof(int))),
                               "Above threshold should return D_SUCCESS");

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "maybe_shrink_above_threshold_unchanged",
                  capacity == 100,
                  "Capacity should remain unchanged above threshold");

    if (elements)
    {
        free(elements);
    }

    // test 6: shrink when usage below threshold
    elements = NULL;
    count    = 0;
    capacity = 0;
    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         100);

    // add a few elements
    {
        int* int_elements = (int*)elements;
        int_elements[0] = 10;
        int_elements[1] = 20;
        count = 2;  // 2% usage, well below 25% threshold
    }

    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_below_threshold_success",
                               d_container_ok(d_vector_common_maybe_shrink(
                                                  &elements,
                                                  count,
                                                  &capacity,
                                                  sizeof(int))),
                               "Below threshold should return D_SUCCESS");

    result &= D_TEST_CHECK_MSG(_suite,
                               "maybe_shrink_below_threshold_reduced",
                               capacity < 100,
                               "Capacity should be reduced below threshold");

    // test 7: verify elements preserved
    {
        int* int_elements = (int*)elements;
        bool preserved    = (int_elements[0] == 10) &&
                            (int_elements[1] == 20);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "maybe_shrink_elements_preserved",
                                   preserved,
                                   "Elements should be preserved after shrink");
    }

    if (elements)
    {
        free(elements);
    }

    return result;
}

/*
d_tests_vector_common_available
  Tests the d_vector_common_available function for computing available slots.
  Tests the following:
  - empty vector (full capacity available)
  - partially filled vector
  - full vector (no available slots)
  - count exceeds capacity edge case
*/
bool
d_tests_vector_common_available(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "vector_common_available");

    bool result = true;

    // test 1: empty vector has full capacity available
    size_t available = d_vector_common_available(0,
                                                 10);
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "available_empty",
                  available == 10,
                  "Empty vector should have full capacity available");

    // test 2: partially filled vector
    available = d_vector_common_available(3,
                                          10);
    result &=
        D_TEST_CHECK_MSG(
            _suite,
            "available_partial",
            available == 7,
            "Partially filled vector should have (capacity - count) available");

    // test 3: full vector has no available slots
    available = d_vector_common_available(10,
                                          10);
    result   &= D_TEST_CHECK_MSG(_suite,
                                 "available_full",
                                 available == 0,
                                 "Full vector should have 0 available slots");

    // test 4: count exceeds capacity (edge case, returns 0)
    available = d_vector_common_available(15,
                                          10);
    result   &= D_TEST_CHECK_MSG(_suite,
                                 "available_overflow",
                                 available == 0,
                                 "Count > capacity should return 0");

    // test 5: both zero
    available = d_vector_common_available(0,
                                          0);
    result   &= D_TEST_CHECK_MSG(_suite,
                                 "available_both_zero",
                                 available == 0,
                                 "Both zero should return 0");

    return result;
}

/*
d_tests_vector_common_next_capacity
  Tests d_vector_common_next_capacity, the growth ratio's arithmetic.
  Tests the following:
  - zero capacity grows to the default
  - a capacity grows by D_VECTOR_GROWTH_NUM / D_VECTOR_GROWTH_DEN, and always
    by at least one
  - growth stops at the largest capacity whose size in bytes fits a size_t
  - a product that overflows grows as far as fits, without wrapping
  - a product past SIZE_MAX whose true result fits isn't capped
  - in the factor leaf, the factor is derived in 1024ths
  - a zero element size, and grow() at the cap, refuse to grow
*/
bool
d_tests_vector_common_next_capacity(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "vector_common_next_capacity");

    bool result = true;

    result &= D_TEST_CHECK_MSG(_suite,
                               "next_from_zero",
                               (d_vector_common_next_capacity(0,
                                                              sizeof(int)) ==
                                D_VECTOR_DEFAULT_CAPACITY),
                               "Zero capacity grows to the default");

    size_t expected = ((8 * (size_t)D_VECTOR_GROWTH_NUM) /
                       (size_t)D_VECTOR_GROWTH_DEN);
    result  &= D_TEST_CHECK_MSG(_suite,
                                "next_by_ratio",
                                (d_vector_common_next_capacity(8,
                                                               sizeof(int)) ==
                                 expected),
                                "A capacity grows by the ratio");

    result &= D_TEST_CHECK_MSG(_suite,
                               "next_always_grows",
                               (d_vector_common_next_capacity(
                                    1,
                                    sizeof(int)) >= 2),
                               "Growth adds at least one");

    result &= D_TEST_CHECK_MSG(_suite,
                               "next_zero_element_size",
                               (d_vector_common_next_capacity(5,
                                                              0) == 5),
                               "A zero element size doesn't grow");

    // with this element size, at most 4 elements fit a size_t's bytes
    size_t big = SIZE_MAX / 4;

    result &= D_TEST_CHECK_MSG(_suite,
                               "next_capped",
                               (d_vector_common_next_capacity(3,
                                                              big) == 4),
                               "Growth stops at the cap");

    result &= D_TEST_CHECK_MSG(_suite,
                               "next_at_cap",
                               (d_vector_common_next_capacity(4,
                                                              big) == 4),
                               "At the cap, nothing changes");

    // one short of SIZE_MAX, any ratio over 1 passes it
    result &= D_TEST_CHECK_MSG(_suite,
                               "next_overflow",
                               (d_vector_common_next_capacity(SIZE_MAX - 1,
                                                              1) == SIZE_MAX),
                               "An overflow grows as far as fits");

    // _current * NUM passes SIZE_MAX here whenever DEN > 1, though the
    // grown capacity fits for any ratio under 4; the remainder is 1000
    size_t capacity = (SIZE_MAX / 4) + 1 + 1000;
    expected = ( ((capacity / (size_t)D_VECTOR_GROWTH_DEN) *
                  (size_t)D_VECTOR_GROWTH_NUM) +
                 (((capacity % (size_t)D_VECTOR_GROWTH_DEN) *
                   (size_t)D_VECTOR_GROWTH_NUM) /
                  (size_t)D_VECTOR_GROWTH_DEN) );
    result   = D_TEST_CHECK_MSG(_suite,
                                "next_exact",
                                ( (((size_t)D_VECTOR_GROWTH_NUM /
                                    (size_t)D_VECTOR_GROWTH_DEN) >= 4) ||
                                  (d_vector_common_next_capacity(capacity,
                                                                 1) ==
                                   expected) ),
                                "A true result that fits isn't capped") &&
               result;

#ifdef D_TESTS_VECTOR_GROWTH_EXPECT
    result &= D_TEST_CHECK_MSG(_suite,
                               "factor_derived",
                               ( ((size_t)D_VECTOR_GROWTH_NUM ==
                                  (size_t)(D_TESTS_VECTOR_GROWTH_EXPECT)) &&
                                 ((size_t)D_VECTOR_GROWTH_DEN == 1024) ),
                               "The factor is derived in 1024ths");
#endif  // D_TESTS_VECTOR_GROWTH_EXPECT

    // grow() at the cap refuses before it allocates anything
    void* elements = &capacity;
    capacity = 4;
    result = ( (D_TEST_CHECK_MSG(
                    _suite,
                    "grow_at_cap",
                    ( (d_container_failed(d_vector_common_grow(&elements,
                                                               0,
                                                               &capacity,
                                                               big)))  &&
                      (capacity == 4)                                  &&
                      (elements == &capacity) ),
                    "grow() at the cap fails, changing nothing")) &&
               (result) );

    return result;
}

/*
d_tests_vector_common_capacity_all
  Aggregation function that runs all capacity management tests.
  Tests the following:
  - d_vector_common_reserve
  - d_vector_common_shrink_to_fit
  - d_vector_common_ensure_capacity
  - d_vector_common_grow
  - d_vector_common_maybe_shrink
  - d_vector_common_available
*/
bool
d_tests_vector_common_capacity_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "vector_common_capacity_all");

    bool result = true;

    result &= d_tests_vector_common_reserve(_suite);
    result &= d_tests_vector_common_shrink_to_fit(_suite);
    result &= d_tests_vector_common_ensure_capacity(_suite);
    result &= d_tests_vector_common_grow(_suite);
    result &= d_tests_vector_common_next_capacity(_suite);
    result &= d_tests_vector_common_maybe_shrink(_suite);
    result &= d_tests_vector_common_available(_suite);

    return result;
}
