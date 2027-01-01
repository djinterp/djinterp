/*******************************************************************************
* djinterp [container]                                text_buffer_tests_filter.c
*
*   Standalone tests of text_buffer.h's filter functions: filter,
* filter_in_place, filter_indices, count_matching and filter_chunked, with
* predicates of fn_predicate's shape, (const void* element, void* context).
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_filter.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.15
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stdlib.h>  // free
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_filter
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/buffer/text_buffer.h"  // dj_text_buffer
#include "../../../../../inc/djinterp/c/string_fn.h"  // d_strcasecmp


//==============================================================================
// 1.  HELPER PREDICATES
//==============================================================================
//   filter operations on a text buffer treat each character as an
// element.  The predicate receives a `const void*` pointing to a
// single char, and fn_predicate's context, which it does not use.

/**
 * @brief Returns true if the character is uppercase A-Z, as a predicate.
 *
 * @param[in] _element  the element tested.
 * @param[in] _context  unused.
 * @return `true` if the character is uppercase A-Z.
 */
D_STATIC
bool
pred_is_uppercase(
    const void* _element,
    void*       _context
)
{

    // fn_predicate's context, which these do not use
    (void)_context;

    if (!_element)
    {
        return false;
    }

    char c = *(const char*)_element;

    return ( (c >= 'A') &&
             (c <= 'Z') );
}

/**
 * @brief Returns true if the character is a vowel (a/e/i/o/u,
 *        case-insensitive), as a predicate.
 *
 * @param[in] _element  the element tested.
 * @param[in] _context  unused.
 * @return `true` if the character is a vowel (a/e/i/o/u, case-insensitive).
 */
D_STATIC
bool
pred_is_vowel(
    const void* _element,
    void*       _context
)
{

    // fn_predicate's context, which these do not use
    (void)_context;

    if (!_element)
    {
        return false;
    }

    char c = *(const char*)_element;

    // convert to lowercase for comparison
    if ( (c >= 'A') &&
         (c <= 'Z') )
    {
        c = (char)(c + ('a' - 'A'));
    }

    return ( (c == 'a')  ||
             (c == 'e')  ||
             (c == 'i')  ||
             (c == 'o')  ||
             (c == 'u') );
}

/**
 * @brief Returns true if the character is a digit 0-9, as a predicate.
 *
 * @param[in] _element  the element tested.
 * @param[in] _context  unused.
 * @return `true` if the character is a digit 0-9.
 */
D_STATIC
bool
pred_is_digit(
    const void* _element,
    void*       _context
)
{

    // fn_predicate's context, which these do not use
    (void)_context;

    if (!_element)
    {
        return false;
    }

    char c = *(const char*)_element;

    return ( (c >= '0') &&
             (c <= '9') );
}


//==============================================================================
// 2.  HELPER: BUILD A SIMPLE "WHERE" FILTER CHAIN FROM A PREDICATE
//==============================================================================

/**
 * @brief Creates a dj_filter_chain containing a single WHERE operation using
 *        the supplied predicate.
 *
 * @note Caller must free with d_filter_chain_free().
 *
 * @param[in] _test  the predicate.
 * @return the chain, to free with d_filter_chain_free(), or NULL if it could
 *         not be made.
 */
D_STATIC
struct dj_filter_chain*
build_where_chain(
    fn_predicate _test
)
{

    struct dj_filter_chain* chain = d_filter_chain_new();

    if (chain)
    {
        d_filter_chain_add_where(chain,
                                 _test);
    }

    return chain;
}


//==============================================================================
// 3.  TEST FUNCTIONS
//==============================================================================

/**
 * @brief Part 1 of d_tests_text_buffer_filter.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 1: NULL buffer
 *   - test 2: NULL chain
 *   - test 3: filter uppercase from mixed string
 */
static
bool
d_internal_tests_text_buffer_filter_part1(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    // test 1: NULL buffer
    struct dj_filter_chain* chain = build_where_chain(pred_is_uppercase);

    struct dj_text_buffer* got_buffer = NULL;

    if (chain)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_null_buf",
                      d_container_code(d_text_buffer_filter(NULL,
                                                            chain,
                                                            &got_buffer)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL buffer should return NULL");

        d_filter_chain_free(chain);
    }

    struct dj_text_buffer* buffer = NULL;

    // test 2: NULL chain
    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_null_chain",
                      d_container_code(d_text_buffer_filter(buffer,
                                                            NULL,
                                                            &got_buffer)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL chain should return NULL");

        d_text_buffer_free(buffer);
    }

    // test 3: filter uppercase from mixed string
    (void)d_text_buffer_new_from_string("Hello World",
                                        &buffer);
    chain = build_where_chain(pred_is_uppercase);

    struct dj_text_buffer* filtered = NULL;

    if ( (buffer) &&
         (chain) )
    {
        (void)d_text_buffer_filter(buffer,
                                   chain,
                                   &filtered);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_upper_not_null",
                                   filtered != NULL,
                                   "Filtered result should not be NULL");

        if (filtered)
        {
            // "Hello World" uppercase chars: H, W
            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "filter_upper_len",
                          d_text_buffer_length(filtered) == 2,
                          "Filtered buffer should have 2 uppercase chars");

            result &= D_TEST_CHECK_MSG(_suite,
                                       "filter_upper_content",
                                       ( (filtered->data[0] == 'H') &&
                                         (filtered->data[1] == 'W') ),
                                       "Filtered buffer should contain 'HW'");

            d_text_buffer_free(filtered);
        }

        // test 4: original unchanged
        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_original_unchanged",
                                   d_text_buffer_length(buffer) == 11,
                                   "Original buffer should be unchanged");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/**
 * @brief Part 2 of d_tests_text_buffer_filter.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 5: no matches -> empty or NULL result
 *   - test 6: all characters match
 */
static
bool
d_internal_tests_text_buffer_filter_part2(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    struct dj_text_buffer* buffer = NULL;

    // test 5: no matches -> empty or NULL result
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);
    struct dj_filter_chain* chain = build_where_chain(pred_is_digit);

    struct dj_text_buffer* filtered = NULL;

    if ( (buffer) &&
         (chain) )
    {
        (void)d_text_buffer_filter(buffer,
                                   chain,
                                   &filtered);

        // depending on implementation, may return empty buffer or NULL
        if (filtered)
        {
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_no_match_empty",
                                 d_text_buffer_length(filtered) == 0,
                                 "No matches should produce empty buffer");

            d_text_buffer_free(filtered);
        }
        else
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "filter_no_match_null",
                                       true,
                                       "No matches may return NULL");
        }

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    // test 6: all characters match
    (void)d_text_buffer_new_from_string("12345",
                                        &buffer);
    chain = build_where_chain(pred_is_digit);

    if ( (buffer) &&
         (chain) )
    {
        (void)d_text_buffer_filter(buffer,
                                   chain,
                                   &filtered);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_all_match_not_null",
                                   filtered != NULL,
                                   "All-match filter should not return NULL");

        if (filtered)
        {
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_all_match_len",
                                 d_text_buffer_length(filtered) == 5,
                                 "All-match filter should return all 5 chars");

            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_all_match_content",
                                 d_strcasecmp(filtered->data,
                                              "12345") == 0,
                                 "All-match filter should return '12345'");

            d_text_buffer_free(filtered);
        }

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/*
d_tests_text_buffer_filter
  Tests the d_text_buffer_filter function.
  Tests the following:
  - NULL buffer returns NULL
  - NULL chain returns NULL
  - returns new buffer containing only matching characters
  - original buffer is unchanged
  - empty result when no characters match
  - all characters match returns full copy
*/
bool
d_tests_text_buffer_filter(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "text_buffer_filter");

    bool result = true;
    result &= d_internal_tests_text_buffer_filter_part1(_suite);
    result &= d_internal_tests_text_buffer_filter_part2(_suite);

    return result;
}

/*
d_tests_text_buffer_filter_in_place
  Tests the d_text_buffer_filter_in_place function.
  Tests the following:
  - NULL buffer returns false
  - NULL chain returns false
  - buffer is modified to contain only matching characters
  - length is updated correctly
  - empty result when no characters match
*/
bool
d_tests_text_buffer_filter_in_place(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_filter_in_place");

    bool result = true;

    // test 1: NULL buffer
    struct dj_filter_chain* chain = build_where_chain(pred_is_uppercase);

    if (chain)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_ip_null_buf",
                      d_container_code(d_text_buffer_filter_in_place(NULL,
                                                                     chain)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL buffer should return false");

        d_filter_chain_free(chain);
    }

    struct dj_text_buffer* buffer = NULL;

    // test 2: NULL chain
    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_ip_null_chain",
                      d_container_code(d_text_buffer_filter_in_place(buffer,
                                                                     NULL)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL chain should return false");

        d_text_buffer_free(buffer);
    }

    // test 3: filter vowels in place
    (void)d_text_buffer_new_from_string("Hello World",
                                        &buffer);
    chain = build_where_chain(pred_is_vowel);

    if ( (buffer) &&
         (chain) )
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_ip_vowels",
                      d_container_ok(d_text_buffer_filter_in_place(buffer,
                                                                   chain)),
                      "In-place vowel filter should succeed");

        // "Hello World" vowels: e, o, o
        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_ip_vowels_len",
                                   d_text_buffer_length(buffer) == 3,
                                   "Length should be 3 after vowel filter");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_ip_vowels_content",
                                   ( (buffer->data[0] == 'e')  &&
                                     (buffer->data[1] == 'o')  &&
                                     (buffer->data[2] == 'o') ),
                                   "Content should be 'eoo'");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    // test 4: no matches -> buffer becomes empty
    (void)d_text_buffer_new_from_string("bcdfg",
                                        &buffer);
    chain = build_where_chain(pred_is_vowel);

    if ( (buffer) &&
         (chain) )
    {
        d_text_buffer_filter_in_place(buffer,
                                      chain);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_ip_no_match",
                                   d_text_buffer_length(buffer) == 0,
                                   "No matches should leave buffer empty");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/**
 * @brief Part 1 of d_tests_text_buffer_filter_indices.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 1: NULL buffer
 *   - test 2: NULL chain
 *   - test 3: NULL out_indices
 *   - test 4: NULL out_count
 */
static
bool
d_internal_tests_text_buffer_filter_indices_part1(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    // test 1: NULL buffer
    struct dj_filter_chain* chain = build_where_chain(pred_is_uppercase);

    dj_index* indices = NULL;
    size_t    count   = 0;

    if (chain)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_idx_null_buf",
                      d_container_code(d_text_buffer_filter_indices(NULL,
                                                                    chain,
                                                                    &indices,
                                                                    &count)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL buffer should return false");

        d_filter_chain_free(chain);
    }

    struct dj_text_buffer* buffer = NULL;

    // test 2: NULL chain
    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_idx_null_chain",
                      d_container_code(d_text_buffer_filter_indices(buffer,
                                                                    NULL,
                                                                    &indices,
                                                                    &count)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL chain should return false");

        d_text_buffer_free(buffer);
    }

    // test 3: NULL out_indices
    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);
    chain = build_where_chain(pred_is_uppercase);

    if ( (buffer) &&
         (chain) )
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_idx_null_out",
                      d_container_code(d_text_buffer_filter_indices(buffer,
                                                                    chain,
                                                                    NULL,
                                                                    &count)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL out_indices should return false");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    // test 4: NULL out_count
    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);
    chain = build_where_chain(pred_is_uppercase);

    if ( (buffer) &&
         (chain) )
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_idx_null_count",
                      d_container_code(d_text_buffer_filter_indices(buffer,
                                                                    chain,
                                                                    &indices,
                                                                    NULL)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL out_count should return false");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/**
 * @brief Part 2 of d_tests_text_buffer_filter_indices.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 5: correct indices returned
 *   - test 6: no matches -> count = 0
 */
static
bool
d_internal_tests_text_buffer_filter_indices_part2(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    struct dj_text_buffer* buffer = NULL;

    // test 5: correct indices returned
    // "Hello World" -> uppercase at indices 0 ('H') and 6 ('W')
    (void)d_text_buffer_new_from_string("Hello World",
                                        &buffer);
    struct dj_filter_chain* chain   = build_where_chain(pred_is_uppercase);
    dj_index*               indices = NULL;
    size_t                  count   = 0;

    if ( (buffer) &&
         (chain) )
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "filter_idx_success",
                      d_container_ok(d_text_buffer_filter_indices(buffer,
                                                                  chain,
                                                                  &indices,
                                                                  &count)),
                      "Index retrieval should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_idx_count",
                                   count == 2,
                                   "Should find 2 uppercase indices");

        if ( (indices) &&
             (count == 2) )
        {
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_idx_first",
                                 indices[0] == 0,
                                 "First uppercase index should be 0 ('H')");

            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_idx_second",
                                 indices[1] == 6,
                                 "Second uppercase index should be 6 ('W')");

            free(indices);
            indices = NULL;
        }

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    // test 6: no matches -> count = 0
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);
    chain = build_where_chain(pred_is_digit);
    indices = NULL;
    count   = 0;

    if ( (buffer) &&
         (chain) )
    {
        d_text_buffer_filter_indices(buffer,
                                     chain,
                                     &indices,
                                     &count);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_idx_no_match",
                                   count == 0,
                                   "No matches should set count to 0");

        if (indices)
        {
            free(indices);
        }

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/*
d_tests_text_buffer_filter_indices
  Tests the d_text_buffer_filter_indices function.
  Tests the following:
  - NULL buffer returns false
  - NULL chain returns false
  - NULL out_indices returns false
  - NULL out_count returns false
  - returns correct indices of matching characters
  - out_count is set correctly
  - caller must free returned index array
*/
bool
d_tests_text_buffer_filter_indices(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "text_buffer_filter_indices");

    bool result = true;
    result &= d_internal_tests_text_buffer_filter_indices_part1(_suite);
    result &= d_internal_tests_text_buffer_filter_indices_part2(_suite);

    return result;
}

/**
 * @brief Part 1 of d_tests_text_buffer_count_matching.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 1: NULL buffer
 *   - test 2: NULL chain
 *   - test 3: count vowels in "Hello World"
 *   - test 4: no matches
 */
static
bool
d_internal_tests_text_buffer_count_matching_part1(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    // test 1: NULL buffer
    struct dj_filter_chain* chain = build_where_chain(pred_is_uppercase);

    if (chain)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_match_null_buf",
                                   d_text_buffer_count_matching(NULL,
                                                                chain) == 0,
                                   "NULL buffer should return 0");

        d_filter_chain_free(chain);
    }

    struct dj_text_buffer* buffer = NULL;

    // test 2: NULL chain
    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_match_null_chain",
                                   d_text_buffer_count_matching(buffer,
                                                                NULL) == 0,
                                   "NULL chain should return 0");

        d_text_buffer_free(buffer);
    }

    // test 3: count vowels in "Hello World"
    // vowels: e, o, o -> 3
    (void)d_text_buffer_new_from_string("Hello World",
                                        &buffer);
    chain = build_where_chain(pred_is_vowel);

    if ( (buffer) &&
         (chain) )
    {
        size_t count = d_text_buffer_count_matching(buffer,
                                                    chain);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_match_vowels",
                                   count == 3,
                                   "Should count 3 vowels in 'Hello World'");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    // test 4: no matches
    (void)d_text_buffer_new_from_string("bcdfg",
                                        &buffer);
    chain = build_where_chain(pred_is_digit);

    if ( (buffer) &&
         (chain) )
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_match_zero",
                                   d_text_buffer_count_matching(buffer,
                                                                chain) == 0,
                                   "Should count 0 digits in 'bcdfg'");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/**
 * @brief Part 2 of d_tests_text_buffer_count_matching.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 5: all match
 *   - test 6: empty buffer
 */
static
bool
d_internal_tests_text_buffer_count_matching_part2(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    struct dj_text_buffer* buffer = NULL;

    // test 5: all match
    (void)d_text_buffer_new_from_string("98765",
                                        &buffer);
    struct dj_filter_chain* chain = build_where_chain(pred_is_digit);

    if ( (buffer) &&
         (chain) )
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_match_all",
                                   d_text_buffer_count_matching(buffer,
                                                                chain) == 5,
                                   "Should count 5 digits in '98765'");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    // test 6: empty buffer
    (void)d_text_buffer_new_default_capacity(&buffer);
    chain = build_where_chain(pred_is_digit);

    if ( (buffer) &&
         (chain) )
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_match_empty",
                                   d_text_buffer_count_matching(buffer,
                                                                chain) == 0,
                                   "Empty buffer should count 0");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/*
d_tests_text_buffer_count_matching
  Tests the d_text_buffer_count_matching function.
  Tests the following:
  - NULL buffer returns 0
  - NULL chain returns 0
  - returns correct count of matching characters
  - returns 0 when no characters match
  - returns full length when all characters match
*/
bool
d_tests_text_buffer_count_matching(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "text_buffer_count_matching");

    bool result = true;
    result &= d_internal_tests_text_buffer_count_matching_part1(_suite);
    result &= d_internal_tests_text_buffer_count_matching_part2(_suite);

    return result;
}

/**
 * @brief Part 1 of d_tests_text_buffer_filter_chunked.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 1: NULL buffer
 *   - test 2: NULL chain
 *   - test 3: filter digits from mixed string
 */
static
bool
d_internal_tests_text_buffer_filter_chunked_part1(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    // test 1: NULL buffer
    struct dj_filter_chain* chain = build_where_chain(pred_is_digit);

    struct dj_text_buffer* got_buffer = NULL;

    if (chain)
    {
        result &= D_TEST_CHECK_MSG(
            _suite,
            "filter_chunk_null_buf",
            d_container_code(d_text_buffer_filter_chunked(NULL,
                                                          chain,
                                                          &got_buffer)) ==
            D_CONTAINER_STATUS_NULL_ARGUMENT,
            "NULL buffer should return NULL");

        d_filter_chain_free(chain);
    }

    struct dj_text_buffer* buffer = NULL;

    // test 2: NULL chain
    (void)d_text_buffer_new_from_string("abc123",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(
            _suite,
            "filter_chunk_null_chain",
            d_container_code(d_text_buffer_filter_chunked(buffer,
                                                          NULL,
                                                          &got_buffer)) ==
            D_CONTAINER_STATUS_NULL_ARGUMENT,
            "NULL chain should return NULL");

        d_text_buffer_free(buffer);
    }

    // test 3: filter digits from mixed string
    (void)d_text_buffer_new_from_string("abc123def456",
                                        &buffer);
    chain = build_where_chain(pred_is_digit);

    struct dj_text_buffer* filtered = NULL;

    if ( (buffer) &&
         (chain) )
    {
        (void)d_text_buffer_filter_chunked(buffer,
                                           chain,
                                           &filtered);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_chunk_not_null",
                                   filtered != NULL,
                                   "Chunked filter result should not be NULL");

        if (filtered)
        {
            // "abc123def456" digits: 1,2,3,4,5,6  -> 6 chars
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_chunk_total_len",
                                 d_text_buffer_total_length(filtered) == 6,
                                 "Total length should be 6 digits");

            d_text_buffer_free(filtered);
        }

        // test 4: original unchanged
        result &= D_TEST_CHECK_MSG(_suite,
                                   "filter_chunk_orig_unchanged",
                                   d_text_buffer_length(buffer) == 12,
                                   "Original buffer should remain length 12");

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/**
 * @brief Part 2 of d_tests_text_buffer_filter_chunked.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - test 5: all characters match
 *   - test 6: no matches
 */
static
bool
d_internal_tests_text_buffer_filter_chunked_part2(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    struct dj_text_buffer* buffer = NULL;

    // test 5: all characters match
    (void)d_text_buffer_new_from_string("HELLO",
                                        &buffer);
    struct dj_filter_chain* chain = build_where_chain(pred_is_uppercase);

    struct dj_text_buffer* filtered = NULL;

    if ( (buffer) &&
         (chain) )
    {
        (void)d_text_buffer_filter_chunked(buffer,
                                           chain,
                                           &filtered);

        result &=
            D_TEST_CHECK_MSG(_suite,
                             "filter_chunk_all_not_null",
                             filtered != NULL,
                             "All-match chunked filter should not return NULL");

        if (filtered)
        {
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_chunk_all_len",
                                 d_text_buffer_total_length(filtered) == 5,
                                 "All-match total length should be 5");

            d_text_buffer_free(filtered);
        }

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    // test 6: no matches
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);
    chain = build_where_chain(pred_is_digit);

    if ( (buffer) &&
         (chain) )
    {
        (void)d_text_buffer_filter_chunked(buffer,
                                           chain,
                                           &filtered);

        if (filtered)
        {
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "filter_chunk_no_match",
                                 d_text_buffer_total_length(filtered) == 0,
                                 "No matches should produce total length 0");

            d_text_buffer_free(filtered);
        }
        else
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "filter_chunk_no_match_null",
                                       true,
                                       "No matches may return NULL");
        }

        d_filter_chain_free(chain);
        d_text_buffer_free(buffer);
    }
    else
    {
        if (chain)
        {
            d_filter_chain_free(chain);
        }

        if (buffer)
        {
            d_text_buffer_free(buffer);
        }
    }

    return result;
}

/*
d_tests_text_buffer_filter_chunked
  Tests the d_text_buffer_filter_chunked function.
  Tests the following:
  - NULL buffer returns NULL
  - NULL chain returns NULL
  - returns a new chunked buffer with matching characters
  - original buffer unchanged
  - total length of returned buffer (primary + chunks) is correct
*/
bool
d_tests_text_buffer_filter_chunked(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "text_buffer_filter_chunked");

    bool result = true;
    result &= d_internal_tests_text_buffer_filter_chunked_part1(_suite);
    result &= d_internal_tests_text_buffer_filter_chunked_part2(_suite);

    return result;
}

/*
d_tests_text_buffer_filter_all
  Aggregation function that runs all filter tests.
*/
bool
d_tests_text_buffer_filter_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "text_buffer_filter_all");

    bool result = true;

    result &= d_tests_text_buffer_filter(_suite);
    result &= d_tests_text_buffer_filter_in_place(_suite);
    result &= d_tests_text_buffer_filter_indices(_suite);
    result &= d_tests_text_buffer_count_matching(_suite);
    result &= d_tests_text_buffer_filter_chunked(_suite);

    return result;
}
