/*******************************************************************************
* djinterp [functional]                                  filter_tests_complete.c
*
*   Tests that what is made from a chain is all of it: a copy that owns what it
* holds, a text that names every operation and is read back, an optimized chain
* that filters as the original does, every element from an iterator, and no
* chain at all from a builder that could not add an operation.
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/filter_tests_complete.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcmp, memcpy, strcmp, strstr
// djinterp
#include "./filter_tests.h"  // d_tests_filter_complete_all
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


// D_TESTS_FILTER_MOST
//   constant: the greatest size_t, as a length or a step.
#define D_TESTS_FILTER_MOST ((size_t)-1)

/**
 * @brief Adds an operation to a chain and frees what the chain did not take.
 *
 * @param[in,out] _chain  the chain; may be NULL.
 * @param[in,out] _op     the operation; may be NULL.
 * @return `true` if it was added.
 */
static
bool
d_internal_tests_filter_put(
    struct dj_filter_chain*     _chain,
    struct dj_filter_operation* _op
)
{
    const bool added = d_filter_chain_add(_chain,
                                          _op);

    if (!added)
    {
        d_filter_operation_free(_op);
    }

    free(_op);

    return added;
}

/**
 * @brief A chain that owns memory of its own: the elements 1, 0 and 2 by a
 *        list, which is named "picked", and then the first two of them.
 *
 * @return the chain, or NULL if an allocation failed.
 */
static
struct dj_filter_chain*
d_internal_tests_filter_owner(void)
{
    static const char       name[]    = "picked";
    const size_t            indices[] = {1, 0, 2};
    struct dj_filter_chain* chain     = d_filter_chain_new();

    if ( (!chain)                                                ||
         (!d_internal_tests_filter_put(chain,
                                       d_filter_at_indices(indices,
                                                           3)))  ||
         (!d_filter_chain_add_take_first(chain,
                                         2)) )
    {
        d_filter_chain_free(chain);

        return NULL;
    }

    chain->operations[0].name = malloc(sizeof(name));

    if (chain->operations[0].name)
    {
        memcpy(chain->operations[0].name,
               name,
               sizeof(name));
    }

    return chain;
}

/**
 * @brief Whether a chain, applied to 10, 20, 30, 40, gives the elements
 *        expected.
 *
 * @param[in] _chain   the chain; may be NULL.
 * @param[in] _wanted  the elements.
 * @param[in] _count   their number.
 * @return `true` if it gives them, in their order, and no others.
 */
static
bool
d_internal_tests_filter_gives(
    const struct dj_filter_chain* _chain,
    const int*                    _wanted,
    size_t                        _count
)
{
    const int                input[] = {10, 20, 30, 40};
    struct dj_filter_result* result  = d_filter_apply_chain(_chain,
                                                            input,
                                                            4,
                                                            sizeof(int));
    const bool               right   =
        ( (result != NULL)           &&
          (result->status >= 0)      &&
          (result->count == _count)  &&
          ( (_count == 0) ||
            (memcmp(result->elements,
                    _wanted,
                    _count * sizeof(int)) == 0) ) );

    d_filter_result_free(result);
    free(result);

    return right;
}

/**
 * @brief Whether the first operation of a copy owns its indices and its name:
 *        the same as the original's, at places of their own.
 *
 * @param[in] _copy  the copy; may be NULL.
 * @param[in] _from  the original.
 * @return `true` if it does.
 */
static
bool
d_internal_tests_filter_owns(
    const struct dj_filter_operation* _copy,
    const struct dj_filter_operation* _from
)
{
    return ( (_copy->params.indices != NULL)                   &&
             (_copy->params.indices != _from->params.indices)  &&
             (_copy->params.indices_count == 3)                &&
             (memcmp(_copy->params.indices,
                     _from->params.indices,
                     3 * sizeof(size_t)) == 0)                 &&
             (_copy->name != NULL)                             &&
             (_from->name != NULL)                             &&
             (_copy->name != _from->name)                      &&
             (strcmp(_copy->name,
                     _from->name) == 0) );
}

/*
d_tests_filter_copies_own
  Tests that a chain made from another owns what it holds. The copies shared the
original's indices and names, so that freeing both freed them twice.
  Tests the following:
  - a clone, a concatenation, an appended and an optimized chain have indices
    and names of their own
  - each still filters after the original is freed
  - a chain appended to itself has its operations twice, and ends
*/
bool
d_tests_filter_copies_own(
    struct dj_test_suite* _suite
)
{
    const int               once[]   = {20, 10};
    const int               twice[]  = {10, 20};
    bool                    result   = true;
    struct dj_filter_chain* chain    = d_internal_tests_filter_owner();
    struct dj_filter_chain* appended = d_filter_chain_new();

    d_test_suite_test(_suite,
                      "filter_copies_own");

    if ( (!chain) ||
         (!appended) )
    {
        d_filter_chain_free(chain);
        d_filter_chain_free(appended);
        d_test_suite_skip(_suite,
                          "no memory for the chains");

        return true;
    }

    struct dj_filter_chain* clone     = d_filter_chain_clone(chain);
    struct dj_filter_chain* joined    = d_filter_chain_concat(chain,
                                                              chain);
    struct dj_filter_chain* optimized = d_filter_chain_optimize(chain);

    // test 1: each has memory of its own
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "clone_owns",
                  ( (clone != NULL)      &&
                    (clone->count == 2)  &&
                    (d_internal_tests_filter_owns(&clone->operations[0],
                                                  &chain->operations[0])) ),
                  "a clone should own its indices and names");
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "concat_owns",
                  ( (joined != NULL)                                       &&
                    (joined->count == 4)                                   &&
                    (d_internal_tests_filter_owns(&joined->operations[0],
                                                  &chain->operations[0]))  &&
                    (d_internal_tests_filter_owns(&joined->operations[2],
                                                  &chain->operations[0]))  &&
                    (d_internal_tests_filter_owns(&joined->operations[2],
                                                  &joined->operations[0])) ),
                  "a concatenation should own what both chains gave it");
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "append_owns",
                  ( (d_filter_chain_append(appended,
                                           chain))  &&
                    (appended->count == 2)          &&
                    (d_internal_tests_filter_owns(&appended->operations[0],
                                                  &chain->operations[0])) ),
                  "a chain should own what was appended to it");
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "optimize_owns",
                  ( (optimized != NULL)      &&
                    (optimized->count == 2)  &&
                    (d_internal_tests_filter_owns(&optimized->operations[0],
                                                  &chain->operations[0])) ),
                  "an optimized chain should own its indices and names");

    // test 2: a chain appended to itself
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "append_itself",
                  ( (d_filter_chain_append(chain,
                                           chain))  &&
                    (chain->count == 4)             &&
                    (d_internal_tests_filter_gives(chain,
                                                   twice,
                                                   2)) ),
                  "a chain appended to itself should filter twice");

    d_filter_chain_free(chain);

    // test 3: each filters without the original
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copies_outlive",
                  ( (d_internal_tests_filter_gives(clone,
                                                   once,
                                                   2))  &&
                    (d_internal_tests_filter_gives(appended,
                                                   once,
                                                   2))  &&
                    (d_internal_tests_filter_gives(optimized,
                                                   once,
                                                   2))  &&
                    (d_internal_tests_filter_gives(joined,
                                                   twice,
                                                   2)) ),
                  "the copies should filter after the original is freed");

    d_filter_chain_free(clone);
    d_filter_chain_free(joined);
    d_filter_chain_free(appended);
    d_filter_chain_free(optimized);

    return result;
}

/*
d_tests_filter_text_complete
  Tests that a chain's text names every operation, and is read back. The text
gave each operation 64 characters and dropped one that was longer; the reading
split at "|" alone, and took a text of several operations for its first.
  Tests the following:
  - the text of two operations reads back as both, with their numbers
  - an operation of the greatest numbers is written, and read back
  - "|" separates too, and with it a mixture
  - a part that names no operation is left out
*/
bool
d_tests_filter_text_complete(
    struct dj_test_suite* _suite
)
{
    bool                    result = true;
    char*                   text   = NULL;
    struct dj_filter_chain* read   = NULL;
    struct dj_filter_chain* chain  = d_filter_chain_new();

    d_test_suite_test(_suite,
                      "filter_text_complete");

    // test 1: two operations, there and back
    if ( (d_filter_chain_add_take_first(chain,
                                        3)) &&
         (d_internal_tests_filter_put(chain,
                                      d_filter_slice(1,
                                                     9,
                                                     2))) )
    {
        text = d_filter_chain_to_string(chain);
        read = d_filter_chain_from_string(text);
    }

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "text_names_both",
                  ( (text != NULL) &&
                    (strcmp(text,
                            "take_first(3) -> slice(1, 9, 2)") == 0) ),
                  "the text should name both operations");
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "text_reads_back",
                  ( (read != NULL)                                   &&
                    (read->count == 2)                               &&
                    (read->operations[0].type ==
                     D_FILTER_OP_TAKE_FIRST)                         &&
                    (read->operations[0].params.count == 3)          &&
                    (read->operations[1].type == D_FILTER_OP_SLICE)  &&
                    (read->operations[1].params.start == 1)          &&
                    (read->operations[1].params.end == 9)            &&
                    (read->operations[1].params.step == 2) ),
                  "the text should read back as both operations");
    d_filter_chain_free(read);
    d_filter_chain_free(chain);
    free(text);
    text  = NULL;
    read  = NULL;
    chain = d_filter_chain_new();

    // test 2: the greatest numbers
    if (d_internal_tests_filter_put(chain,
                                    d_filter_slice(D_TESTS_FILTER_MOST - 2,
                                                   D_TESTS_FILTER_MOST,
                                                   D_TESTS_FILTER_MOST - 1)))
    {
        text = d_filter_chain_to_string(chain);
        read = d_filter_chain_from_string(text);
    }

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "text_of_great_numbers",
                  ( (text != NULL)               &&
                    (strstr(text,
                            "slice(") == text)   &&
                    (read != NULL)               &&
                    (read->count == 1)           &&
                    (read->operations[0].params.start ==
                     (D_TESTS_FILTER_MOST - 2))  &&
                    (read->operations[0].params.end ==
                     D_TESTS_FILTER_MOST)        &&
                    (read->operations[0].params.step ==
                     (D_TESTS_FILTER_MOST - 1)) ),
                  "a long operation should be written, and read back");
    d_filter_chain_free(read);
    d_filter_chain_free(chain);
    free(text);

    // test 3: both separators, and a part that names nothing
    read = d_filter_chain_from_string(
               "take_first(3)|reverse -> nothing_known(4) -> head");
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "text_separators",
                  ( (read != NULL)                                     &&
                    (read->count == 3)                                 &&
                    (read->operations[0].type ==
                     D_FILTER_OP_TAKE_FIRST)                           &&
                    (read->operations[1].type == D_FILTER_OP_REVERSE)  &&
                    (read->operations[2].type == D_FILTER_OP_HEAD) ),
                  "\"|\" and \"->\" should both separate");
    d_filter_chain_free(read);

    return result;
}

/*
d_tests_filter_elements_complete
  Tests the elements at the edges: a list of indices that names one twice, the
one index of d_filter_at, and counts near SIZE_MAX.
  Tests the following:
  - skipping all and one more is still skipping all, once optimized
  - in place, more elements than the array holds are refused, and the array is
    left as it was; they were written past its end
  - an element that a list names twice passes, and an iterator gives it twice
  - the estimate is no less than what a chain gives
*/
bool
d_tests_filter_elements_complete(
    struct dj_test_suite* _suite
)
{
    const size_t               again[]   = {1, 0, 1};
    int                        pair[]    = {10, 20};
    size_t                     seen      = 0;
    bool                       result    = true;
    struct dj_filter_iterator* iterator  = NULL;
    struct dj_filter_chain*    skipping  = d_filter_chain_new();
    struct dj_filter_chain*    repeating = d_filter_chain_new();
    struct dj_filter_chain*    single    = d_filter_chain_new();
    struct dj_filter_chain*    optimized = NULL;

    d_test_suite_test(_suite,
                      "filter_elements_complete");

    if ( (!d_filter_chain_add_skip_first(skipping,
                                         D_TESTS_FILTER_MOST))   ||
         (!d_filter_chain_add_skip_first(skipping,
                                         1))                     ||
         (!d_internal_tests_filter_put(repeating,
                                       d_filter_at_indices(again,
                                                           3)))  ||
         (!d_internal_tests_filter_put(single,
                                       d_filter_at(3))) )
    {
        d_filter_chain_free(skipping);
        d_filter_chain_free(repeating);
        d_filter_chain_free(single);
        d_test_suite_skip(_suite,
                          "no memory for the chains");

        return true;
    }

    // test 1: the sum of the skips
    optimized = d_filter_chain_optimize(skipping);
    result &= D_TEST_CHECK_MSG(_suite,
                               "optimize_skips_all",
                               ( (optimized != NULL)      &&
                                 (optimized->count == 1)  &&
                                 (d_internal_tests_filter_gives(optimized,
                                                                NULL,
                                                                0)) ),
                               "a sum of skips should not wrap");
    d_filter_chain_free(optimized);

    // test 2: three elements do not fit in an array of two
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "in_place_too_many",
                  ( (d_filter_apply_in_place(repeating,
                                             pair,
                                             2,
                                             sizeof(int)) == 0)  &&
                    (pair[0] == 10)                              &&
                    (pair[1] == 20) ),
                  "more elements than there is room for should be refused");

    // test 3: named twice, given twice
    iterator = d_filter_iterator_new(repeating,
                                     pair,
                                     2,
                                     sizeof(int));

    while ( (iterator)  &&
            (seen < 9)  &&
            (d_filter_iterator_next(iterator)) )
    {
        ++seen;
    }

    result &= D_TEST_CHECK_MSG(_suite,
                               "iterator_gives_twice",
                               seen == 3,
                               "an iterator should give each of the three");
    d_filter_iterator_free(iterator);
    d_filter_chain_free(repeating);
    repeating = d_filter_chain_new();

    {
        const size_t twice[] = {0, 0};

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "element_named_twice",
                      ( (d_internal_tests_filter_put(
                             repeating,
                             d_filter_at_indices(twice,
                                                 2)))  &&
                        (d_filter_chain_matches_element(repeating,
                                                        pair,
                                                        sizeof(int))) ),
                      "an element that a list names twice should pass");
    }

    // test 4: what to make room for
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "estimate_indices",
                  ( (d_filter_estimate_result_size(single,
                                                   10) == 1)  &&
                    (d_filter_estimate_result_size(repeating,
                                                   1) == 2)   &&
                    (d_filter_estimate_result_size(repeating,
                                                   0) == 0) ),
                  "the estimate should count what a list names");

    d_filter_chain_free(skipping);
    d_filter_chain_free(repeating);
    d_filter_chain_free(single);

    return result;
}

/*
d_tests_filter_builder_complete
  Tests that a builder which could not add an operation gives no chain. It gave
the rest of it, which lets through what the missing operation held back.
  Tests the following:
  - an operation that cannot be allocated leaves the builder in error
  - applying it says ERROR, and gives nothing
  - building it gives NULL
*/
bool
d_tests_filter_builder_complete(
    struct dj_test_suite* _suite
)
{
    const int                 input[] = {1, 2, 3};
    const size_t              indices[] = {0};
    bool                      result  = true;
    struct dj_filter_builder* builder = d_filter_builder_new();

    d_test_suite_test(_suite,
                      "filter_builder_complete");

    // a list whose bytes do not fit in a size_t is never allocated, nor read
    builder = d_filter_builder_at_indices(builder,
                                          indices,
                                          D_TESTS_FILTER_MOST);
    builder = d_filter_builder_take_first(builder,
                                          2);
    result &= D_TEST_CHECK_MSG(_suite,
                               "builder_in_error",
                               ( (builder != NULL) &&
                                 (d_filter_builder_has_error(builder)) ),
                               "the builder should be in error");

    {
        struct dj_filter_result* applied = d_filter_builder_apply(builder,
                                                                  input,
                                                                  3,
                                                                  sizeof(int));

        result &= D_TEST_CHECK_MSG(_suite,
                                   "builder_error_applies_nothing",
                                   ( (applied != NULL)        &&
                                     (applied->status ==
                                      D_FILTER_RESULT_ERROR)  &&
                                     (applied->count == 0) ),
                                   "a builder in error should filter nothing");
        d_filter_result_free(applied);
        free(applied);
    }

    result &= D_TEST_CHECK_MSG(_suite,
                               "builder_error_builds_null",
                               d_filter_builder_build(builder) == NULL,
                               "a builder in error should give no chain");
    d_filter_builder_free(builder);

    return result;
}

/*
d_tests_filter_complete_all
  Aggregation function that runs all of this file's tests.
*/
bool
d_tests_filter_complete_all(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    d_test_suite_block(_suite,
                       "filter_complete_all");

    result &= d_tests_filter_copies_own(_suite);
    result &= d_tests_filter_text_complete(_suite);
    result &= d_tests_filter_elements_complete(_suite);
    result &= d_tests_filter_builder_complete(_suite);

    return result;
}
