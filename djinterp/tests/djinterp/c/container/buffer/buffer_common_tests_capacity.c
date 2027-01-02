/*******************************************************************************
* djinterp [container]                            buffer_common_tests_capacity.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/buffer_common_tests_capacity.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <string.h>  // strstr
// djinterp
#include "./buffer_common_tests.h"  // d_tests_buffer_common_alloc
#include "../../../../../inc/djinterp/c/dstdlib.h"                  // d_getenv_copy
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


// D_TESTS_BUFFER_COMMON_UNDER_ASAN
//   constant: 1 when AddressSanitizer is compiled in, whose allocator aborts on
// a huge request unless ASAN_OPTIONS lets it return NULL.
#if defined(__SANITIZE_ADDRESS__)
    #define D_TESTS_BUFFER_COMMON_UNDER_ASAN 1
#elif defined(__has_feature)
    #if __has_feature(address_sanitizer)
        #define D_TESTS_BUFFER_COMMON_UNDER_ASAN 1
    #endif
#endif
#ifndef D_TESTS_BUFFER_COMMON_UNDER_ASAN
    #define D_TESTS_BUFFER_COMMON_UNDER_ASAN 0
#endif

/*
d_tests_buffer_common_alloc
  Tests the d_buffer_common_alloc function.
  Tests the following:
  - zero element_size returns NULL
  - zero capacity returns NULL
  - overflow detection (capacity * element_size > SIZE_MAX)
  - successful allocation returns non-NULL
  - allocated memory is zero-initialized
*/
bool
d_tests_buffer_common_alloc(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_alloc");

    bool result = true;

    void* got = NULL;

    // test 1: zero element_size should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "alloc_zero_elem_size",
                               d_container_code(d_buffer_common_alloc(0,
                                                                      10,
                                                                      &got)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return NULL");

    // test 2: zero capacity should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "alloc_zero_capacity",
                               d_container_code(d_buffer_common_alloc(
                                                    sizeof(int),
                                                    0,
                                                    &got)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero capacity should return NULL");

    // test 3: overflow should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "alloc_overflow",
                               d_container_code(d_buffer_common_alloc(SIZE_MAX,
                                                                      2,
                                                                      &got)) ==
                               D_CONTAINER_STATUS_OVERFLOW,
                               "Overflow should return NULL");

    void* mem = NULL;

    // test 4: successful allocation
    (void)d_buffer_common_alloc(sizeof(int),
                                16,
                                &mem);
    result &= D_TEST_CHECK_MSG(_suite,
                               "alloc_success",
                               mem != NULL,
                               "Valid allocation should return non-NULL");

    if (mem)
    {
        // test 5: memory should be zero-initialized
        int* arr      = (int*)mem;
        bool all_zero = true;

        for (size_t i = 0; i < 16; ++i)
        {
            if (arr[i] != 0)
            {
                all_zero = false;
            }
        }

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "alloc_zeroed",
                      all_zero,
                      "Allocated memory should be zero-initialized");

        d_buffer_common_free_data(mem);
    }

    return result;
}

/*
d_tests_buffer_common_out_of_memory
  Tests what the functions that allocate answer when there is no memory, by
asking for more than any allocator has. They answered OK, with a NULL, and what
was built on them then wrote through it. AddressSanitizer aborts on such a
request, so the test is skipped there unless ASAN_OPTIONS lets it return NULL.
  Tests the following:
  - d_buffer_common_alloc says NO_MEMORY, and gives NULL
  - d_buffer_common_init_sized says so too, and sets no capacity
  - d_buffer_common_init_fill says so, and fills nothing
  - d_buffer_common_init_from_data says so, and copies nothing
  - d_buffer_common_chunk_new says so, and gives NULL
*/
bool
d_tests_buffer_common_out_of_memory(
    struct dj_test_suite* _suite
)
{
    const size_t            huge     = (size_t)-1 - 4096u;
    const char              one      = 'x';
    void*                   got      = NULL;
    struct dj_buffer_chunk* chunk    = NULL;
    size_t                  count    = 0;
    size_t                  capacity = 0;
    bool                    result   = true;

    d_test_suite_test(_suite,
                      "buffer_common, out of memory");

#if D_TESTS_BUFFER_COMMON_UNDER_ASAN
    {
        char options[1024];  // filled next

        if ( (d_getenv_copy("ASAN_OPTIONS",
                            options,
                            sizeof(options),
                            NULL) != 0) ||
             (!strstr(options,
                      "allocator_may_return_null=1")) )
        {
            d_test_suite_skip(_suite,
                              "AddressSanitizer aborts on a huge request; set "
                              "ASAN_OPTIONS=allocator_may_return_null=1");

            return true;
        }
    }
#endif  // D_TESTS_BUFFER_COMMON_UNDER_ASAN

    // test 1: the allocation itself
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "no_memory_alloc",
                  ( (d_container_code(d_buffer_common_alloc(1,
                                                            huge,
                                                            &got)) ==
                     D_CONTAINER_STATUS_NO_MEMORY)  &&
                    (got == NULL) ),
                  "An allocation that fails should say NO_MEMORY");

    // test 2: a buffer of a size
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "no_memory_init_sized",
                  ( (d_container_code(d_buffer_common_init_sized(
                                          &got,
                                          &count,
                                          &capacity,
                                          1,
                                          huge)) ==
                     D_CONTAINER_STATUS_NO_MEMORY)  &&
                    (got == NULL)                   &&
                    (capacity == 0) ),
                  "A buffer without memory should have no capacity");

    // test 3: a buffer filled with one value
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "no_memory_init_fill",
                  ( (d_container_code(d_buffer_common_init_fill(
                                          &got,
                                          &count,
                                          &capacity,
                                          1,
                                          huge,
                                          &one)) ==
                     D_CONTAINER_STATUS_NO_MEMORY)  &&
                    (got == NULL)                   &&
                    (count == 0) ),
                  "A buffer without memory should hold nothing");

    // test 4: a buffer copied, with room to spare
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "no_memory_init_from_data",
                  ( (d_container_code(d_buffer_common_init_from_data(
                                          &got,
                                          &count,
                                          &capacity,
                                          1,
                                          &one,
                                          1,
                                          huge)) ==
                     D_CONTAINER_STATUS_NO_MEMORY)  &&
                    (got == NULL)                   &&
                    (count == 0) ),
                  "A copy without memory should hold nothing");

    // test 5: a chunk
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "no_memory_chunk_new",
                  ( (d_container_code(d_buffer_common_chunk_new(1,
                                                                huge,
                                                                &chunk)) ==
                     D_CONTAINER_STATUS_NO_MEMORY)  &&
                    (chunk == NULL) ),
                  "A chunk without memory should be NULL");

    return result;
}

/*
d_tests_buffer_common_calc_growth
  Tests the d_buffer_common_calc_growth function.
  Tests the following:
  - zero current capacity uses default
  - growth by factor produces larger capacity
  - result is at least the required capacity
  - small required returns factor-based growth
  - large required returns required directly
*/
bool
d_tests_buffer_common_calc_growth(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_calc_growth");

    bool result = true;

    // test 1: zero current capacity should use default
    size_t grown = d_buffer_common_calc_growth(0,
                                               1);
    result &= D_TEST_CHECK_MSG(_suite,
                               "calc_growth_zero_current",
                               grown >= D_BUFFER_DEFAULT_CAPACITY,
                               "Zero current should use default capacity");

    // test 2: growth factor applied
    grown  = d_buffer_common_calc_growth(100,
                                         101);
    result &= D_TEST_CHECK_MSG(_suite,
                               "calc_growth_factor_applied",
                               grown >= 101,
                               "Grown capacity should be >= required");

    result &= D_TEST_CHECK_MSG(_suite,
                               "calc_growth_exceeds_current",
                               grown > 100,
                               "Grown capacity should exceed current");

    // test 3: large required returns at least required
    grown  = d_buffer_common_calc_growth(100,
                                         10000);
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "calc_growth_large_required",
                  grown >= 10000,
                  "Should return at least the large required capacity");

    // test 4: small required returns factor-based growth
    grown  = d_buffer_common_calc_growth(100,
                                         50);
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "calc_growth_small_required",
                  grown >= 100,
                  "Factor-based growth should exceed small required");

    return result;
}

/*
d_tests_buffer_common_ensure_capacity
  Tests the d_buffer_common_ensure_capacity function.
  Tests the following:
  - NULL elements pointer rejection
  - NULL capacity pointer rejection
  - zero element_size rejection
  - already sufficient capacity is a no-op
  - successful growth when required exceeds current
  - capacity updated after growth
*/
bool
d_tests_buffer_common_ensure_capacity(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "buffer_common_ensure_capacity");

    bool result = true;

    // test 1: NULL elements should fail
    size_t capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_cap_null_elements",
                               d_container_code(
                                   d_buffer_common_ensure_capacity(
                                       NULL,
                                       &capacity,
                                       sizeof(int),
                                       20)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    // test 2: NULL capacity should fail
    void* elements = NULL;
    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_cap_null_capacity",
                               d_container_code(
                                   d_buffer_common_ensure_capacity(
                                       &elements,
                                       NULL,
                                       sizeof(int),
                                       20)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL capacity should return false");

    // test 3: zero element_size should fail
    elements = NULL;
    capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_cap_zero_elem_size",
                               d_container_code(d_buffer_common_ensure_capacity(
                                                    &elements,
                                                    &capacity,
                                                    0,
                                                    20)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return false");

    // test 4: sufficient capacity is a no-op
    (void)d_buffer_common_alloc(sizeof(int),
                                32,
                                &elements);

    if (elements)
    {
        capacity = 32;

        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_sufficient",
                                   d_container_ok(
                                       d_buffer_common_ensure_capacity(
                                           &elements,
                                           &capacity,
                                           sizeof(int),
                                           16)),
                                   "Sufficient capacity should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_sufficient_unchanged",
                                   capacity == 32,
                                   "Capacity should remain 32");

        // test 5: growth when required exceeds current
        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_grow_success",
                                   d_container_ok(
                                       d_buffer_common_ensure_capacity(
                                           &elements,
                                           &capacity,
                                           sizeof(int),
                                           100)),
                                   "Growth should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_grow_value",
                                   capacity >= 100,
                                   "Capacity should be >= 100 after growth");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_resize_to_fit
  Tests the d_buffer_common_resize_to_fit function.
  Tests the following:
  - NULL elements pointer rejection
  - NULL capacity pointer rejection
  - zero element_size rejection
  - zero count frees and nullifies elements
  - already exact capacity is a no-op
  - successful shrink to actual count
*/
bool
d_tests_buffer_common_resize_to_fit(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_resize_to_fit");

    bool result = true;

    // test 1: NULL elements should fail
    size_t capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "resize_to_fit_null_elements",
                               d_container_code(
                                   d_buffer_common_resize_to_fit(
                                       NULL,
                                       &capacity,
                                       sizeof(int),
                                       5)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    // test 2: NULL capacity should fail
    void* elements = NULL;
    result &= D_TEST_CHECK_MSG(_suite,
                               "resize_to_fit_null_capacity",
                               d_container_code(
                                   d_buffer_common_resize_to_fit(
                                       &elements,
                                       NULL,
                                       sizeof(int),
                                       5)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL capacity should return false");

    // test 3: zero element_size should fail
    elements = NULL;
    capacity = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "resize_to_fit_zero_elem_size",
                               d_container_code(d_buffer_common_resize_to_fit(
                                                    &elements,
                                                    &capacity,
                                                    0,
                                                    5)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return false");

    // test 4: zero count frees allocation
    capacity = 0;
    elements = NULL;

    size_t count = 0;

    d_buffer_common_init_sized(&elements,
                               &count,
                               &capacity,
                               sizeof(int),
                               64);

    if (elements)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_to_fit_zero_count",
                                   d_container_ok(d_buffer_common_resize_to_fit(
                                                      &elements,
                                                      &capacity,
                                                      sizeof(int),
                                                      0)),
                                   "Zero count should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_to_fit_zero_freed",
                                   ( (elements == NULL) &&
                                     (capacity == 0) ),
                                   "Elements should be NULL, capacity 0");
    }

    // test 5: shrink to actual count
    count    = 0;
    capacity = 0;
    elements = NULL;

    {
        int source[3] = {1, 2, 3};

        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       3,
                                       500);
    }

    if (elements)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_to_fit_precondition",
                                   capacity > 3,
                                   "Capacity should be > 3 before shrink");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_to_fit_shrink_success",
                                   d_container_ok(d_buffer_common_resize_to_fit(
                                                      &elements,
                                                      &capacity,
                                                      sizeof(int),
                                                      3)),
                                   "Shrink to fit should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_to_fit_shrink_value",
                                   capacity == 3,
                                   "Capacity should equal count (3)");

        // verify data integrity
        if (elements)
        {
            int* arr = (int*)elements;
            bool correct = ( (arr[0] == 1)  &&
                             (arr[1] == 2)  &&
                             (arr[2] == 3) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "resize_to_fit_data_intact",
                                       correct,
                                       "Data should be preserved after shrink");
        }

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_capacity_all
  Aggregation function that runs all capacity management tests.
*/
bool
d_tests_buffer_common_capacity_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "buffer_common_capacity_all");

    bool result = true;

    result &= d_tests_buffer_common_alloc(_suite);
    result &= d_tests_buffer_common_out_of_memory(_suite);
    result &= d_tests_buffer_common_calc_growth(_suite);
    result &= d_tests_buffer_common_ensure_capacity(_suite);
    result &= d_tests_buffer_common_resize_to_fit(_suite);

    return result;
}
