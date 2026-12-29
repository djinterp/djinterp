/*******************************************************************************
* djinterp [functional]                                                 filter.h
*
* Collection filtering with expression-based selection.
*   Provides a comprehensive filtering framework for arrays that supports
* positional operations (take, skip, range, slice), predicate-based
* selection, index-based access, transformation operations (distinct,
* reverse), sequential chaining, and set-theoretic combinators (union,
* intersection, difference).
*
*   Predicate logic is handled by the predicate.h module; filter.h
* consumes fn_predicate function pointers and d_predicate_{and,or,not,xor}
* combinators rather than reimplementing its own expression tree.
*
*   Design philosophy:
*   - Operations are composable (can be chained sequentially)
*   - Operations are combinable (via union/intersection/difference)
*   - Each operation is independent and self-contained
*   - Reuses functional module types (fn_predicate, fn_comparator_context)
*   - Zero-cost abstractions where possible
*
*   Typical usage patterns:
*   - Take first N elements
*   - Skip M elements, then take N
*   - Filter by predicate(s) with complex boolean logic
*   - Combine multiple filters (union, intersection, difference)
*   - Chain operations (skip -> filter -> take)
*   - Range-based selection (elements [start, end))
*   - Iterate lazily over filtered results
*
* HOW TO USE
* ----------
*   Include filter.h to select elements of an array. An operation alone
* (d_filter_take_first, d_filter_skip_last, d_filter_range,
* d_filter_where_context, d_filter_at, d_filter_reverse and the rest) gives a
* new array; a filter chain (d_filter_chain_new_with_capacity, then its
* d_filter_chain_add_ calls) runs several in order; combinators join chains by
* union, intersection or difference.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header needs a 64-bit integer type
* and compiles to nothing where the build has none (RE_STD_HAS_INT64).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/functional/filter.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION
    -------------
    1.  D_FILTER_MAX_CHAIN_LENGTH
2.  CORE FILTER TYPES
    -----------------
    1.  dj_filter_op_type
    2.  dj_filter_result_type
    3.  dj_filter_op_params
    4.  dj_filter_operation
    5.  dj_filter_chain
    6.  dj_filter_result
3.  FILTER OPERATIONS
    -----------------
    1.  Take operations
         1.  d_filter_take_first
         2.  d_filter_take_last
         3.  d_filter_take_nth
         4.  d_filter_head
         5.  d_filter_tail
    2.  Skip operations
         1.  d_filter_skip_first
         2.  d_filter_skip_last
         3.  d_filter_init
         4.  d_filter_rest
    3.  Range and slice operations
         1.  d_filter_range
         2.  d_filter_slice
    4.  Predicate-based operations
         1.  d_filter_where
         2.  d_filter_where_context
         3.  d_filter_where_not
         4.  d_filter_where_not_context
    5.  Index-based operations
         1.  d_filter_at
         2.  d_filter_at_indices
    6.  Transformation operations
         1.  d_filter_distinct
         2.  d_filter_reverse
    7.  Operation cleanup
         1.  d_filter_operation_free
4.  FILTER CHAIN MANAGEMENT
    -----------------------
    1.  Chain creation
         1.  d_filter_chain_new
         2.  d_filter_chain_new_with_capacity
         3.  d_filter_chain_clone
    2.  Adding operations (generic)
         1.  d_filter_chain_add
    3.  Convenience add helpers
         1.  d_filter_chain_add_take_first
         2.  d_filter_chain_add_take_last
         3.  d_filter_chain_add_skip_first
         4.  d_filter_chain_add_skip_last
         5.  d_filter_chain_add_range
         6.  d_filter_chain_add_where
         7.  d_filter_chain_add_where_context
    4.  Combining chains
         1.  d_filter_chain_concat
         2.  d_filter_chain_append
    5.  Chain manipulation
         1.  d_filter_chain_insert
         2.  d_filter_chain_remove
         3.  d_filter_chain_clear
    6.  Chain properties
         1.  d_filter_chain_length
         2.  d_filter_chain_is_empty
    7.  Chain cleanup
         1.  d_filter_chain_free
5.  FILTER COMBINATORS
    ------------------
    1.  Types
         1.  dj_filter_union
         2.  dj_filter_intersection
         3.  dj_filter_difference
    2.  Combinator creation
         1.  d_filter_union_new
         2.  d_filter_intersection_new
         3.  d_filter_difference_new
    3.  Adding filters to combinators
         1.  d_filter_union_add
         2.  d_filter_intersection_add
    4.  Combinator cleanup
         1.  d_filter_union_free
         2.  d_filter_intersection_free
         3.  d_filter_difference_free
6.  EXECUTION AND APPLICATION
    -------------------------
    1.  Apply single operation
         1.  d_filter_apply_operation
    2.  Apply filter chain
         1.  d_filter_apply_chain
    3.  Apply combinators
         1.  d_filter_apply_union
         2.  d_filter_apply_intersection
         3.  d_filter_apply_difference
    4.  Counting and querying
         1.  d_filter_count_matches
         2.  d_filter_any_match
         3.  d_filter_all_match
         4.  d_filter_none_match
    5.  Index retrieval (no element copying)
         1.  d_filter_get_indices
    6.  In-place filtering (modifies original array)
         1.  d_filter_apply_in_place
    7.  Single-element evaluation
         1.  d_filter_chain_matches_element
    8.  Result management
         1.  d_filter_result_free
7.  UTILITY FUNCTIONS
    -----------------
    1.  Validation
         1.  d_filter_operation_is_valid
         2.  d_filter_chain_is_valid
    2.  Description / serialization
         1.  d_filter_operation_to_string
         2.  d_filter_chain_to_string
    3.  Parsing (from string)
         1.  d_filter_operation_from_string
         2.  d_filter_chain_from_string
    4.  Optimization
         1.  d_filter_chain_optimize
    5.  Statistics
         1.  d_filter_estimate_result_size
8.  ITERATOR INTERFACE
    ------------------
    1.  Types
         1.  dj_filter_iterator
    2.  Iterator creation
         1.  d_filter_iterator_new
    3.  Iterator operations
         1.  d_filter_iterator_has_next
         2.  d_filter_iterator_next
         3.  d_filter_iterator_reset
    4.  Iterator cleanup
         1.  d_filter_iterator_free
9.  FLUENT FILTER BUILDER
    ---------------------
    1.  Types
         1.  dj_filter_builder
    2.  Builder creation
         1.  d_filter_builder_new
         2.  d_filter_builder_from_chain
    3.  Fluent operations (return builder for chaining)
         1.  d_filter_builder_take_first
         2.  d_filter_builder_take_last
         3.  d_filter_builder_take_nth
         4.  d_filter_builder_skip_first
         5.  d_filter_builder_skip_last
         6.  d_filter_builder_where
         7.  d_filter_builder_where_context
         8.  d_filter_builder_where_not
         9.  d_filter_builder_range
         10. d_filter_builder_slice
         11. d_filter_builder_distinct
         12. d_filter_builder_reverse
         13. d_filter_builder_at
         14. d_filter_builder_at_indices
    4.  Builder finalization
         1.  d_filter_builder_build
         2.  d_filter_builder_apply
    5.  Builder error handling
         1.  d_filter_builder_has_error
         2.  d_filter_builder_get_error_code
         3.  d_filter_builder_get_error_message
    6.  Builder cleanup
         1.  d_filter_builder_free
10. CONVENIENCE MACROS
    ------------------
    1.  D_FILTER
    2.  D_FILTER_CHAIN_BEGIN
    3.  D_FILTER_CHAIN_ADD
    4.  D_FILTER_CHAIN_END
    5.  D_FILTER_FIRST_N
    6.  D_FILTER_LAST_N
    7.  D_FILTER_WHERE
    8.  D_FILTER_BEGIN
    9.  D_THEN_TAKE_FIRST
    10. D_THEN_TAKE_LAST
    11. D_THEN_SKIP_FIRST
    12. D_THEN_SKIP_LAST
    13. D_THEN_WHERE
    14. D_THEN_WHERE_NOT
    15. D_THEN_RANGE
    16. D_THEN_DISTINCT
    17. D_THEN_REVERSE
    18. D_FILTER_END
11. TYPED FILTER WRAPPERS (C11+)
    ----------------------------
    1.  D_FILTER_TYPED
*/

#ifndef DJINTERP_C_FUNCTIONAL_FILTER_H
#define DJINTERP_C_FUNCTIONAL_FILTER_H 1


//==============================================================================
// 1.  CONFIGURATION
//==============================================================================

// std
#include <stddef.h>  // size_t
#include <stdio.h>   // snprintf (the source's)
#include <stdlib.h>  // size_t
#include <string.h>  // memset, memcpy, memmove (the source's)
// djinterp
#include "../djinterp.h"        // framework root
#include "../memory/dmemory.h"  // d_memcpy_s, d_memdup
#include "../dio.h"             // d_sscanf_s (the source's)
#include "./functional.h"       // D_FUNCTIONAL_MAP, D_FUNCTIONAL_FOLD_LEFT
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // fixed-width types, for users


D_EXTERN_C_BEGIN

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

// 1.1
// D_FILTER_MAX_CHAIN_LENGTH
//   constant: maximum number of operations in a filter chain.
#ifndef D_FILTER_MAX_CHAIN_LENGTH
    #define D_FILTER_MAX_CHAIN_LENGTH 32
#endif  // D_FILTER_MAX_CHAIN_LENGTH


//==============================================================================
// 2.  CORE FILTER TYPES
//==============================================================================

// 2.1
// dj_filter_op_type
//   enum: types of filter operations.
enum dj_filter_op_type
{
    D_FILTER_OP_NONE        = 0x00,  // no operation
    D_FILTER_OP_TAKE_FIRST  = 0x01,  // take first n elements
    D_FILTER_OP_TAKE_LAST   = 0x02,  // take last n elements
    D_FILTER_OP_SKIP_FIRST  = 0x03,  // skip first n elements
    D_FILTER_OP_SKIP_LAST   = 0x04,  // skip last n elements
    D_FILTER_OP_TAKE_NTH    = 0x05,  // take every nth element
    D_FILTER_OP_RANGE       = 0x06,  // take elements in range [start, end)
    D_FILTER_OP_WHERE       = 0x07,  // filter by predicate
    D_FILTER_OP_WHERE_NOT   = 0x08,  // filter by negated predicate
    D_FILTER_OP_INDICES     = 0x09,  // take elements at specific indices
    D_FILTER_OP_DISTINCT    = 0x0A,  // remove duplicate elements
    D_FILTER_OP_REVERSE     = 0x0B,  // reverse element order
    D_FILTER_OP_SLICE       = 0x0C,  // take slice [start:end:step]
    D_FILTER_OP_HEAD        = 0x0D,  // alias for take_first(1)
    D_FILTER_OP_TAIL        = 0x0E,  // alias for take_last(1)
    D_FILTER_OP_INIT        = 0x0F,  // all except last
    D_FILTER_OP_REST        = 0x10   // all except first
};

// 2.2
// dj_filter_result_type
//   enum: result type of filter operation.
enum dj_filter_result_type
{
    D_FILTER_RESULT_SUCCESS    =  0,  // operation succeeded
    D_FILTER_RESULT_EMPTY      =  1,  // no elements matched
    D_FILTER_RESULT_ERROR      = -1,  // operation failed
    D_FILTER_RESULT_INVALID    = -2,  // invalid parameters
    D_FILTER_RESULT_NO_MEMORY  = -3   // allocation failed
};

// 2.3
// dj_filter_op_params
//   struct: parameters for a filter operation.
struct dj_filter_op_params
{
    size_t                count;          // count parameter (for take/skip)
    size_t                start;          // start index (for range/slice)
    size_t                end;            // end index (for range/slice)
    size_t                step;           // step size (for slice/nth)
    size_t*               indices;        // indices (for index-based ops)
    size_t                indices_count;  // number of indices
    fn_predicate          test;           // predicate function
    void*                 context;        // context for predicate
    fn_comparator_context comparator;     // comparator (for distinct)
};

// 2.4
// dj_filter_operation
//   struct: single filter operation in a chain.
struct dj_filter_operation
{
    enum dj_filter_op_type     type;    // operation type
    struct dj_filter_op_params params;  // operation parameters
    char*                      name;    // optional name/description
};

// 2.5
// dj_filter_chain
//   struct: chain of sequential filter operations.
struct dj_filter_chain
{
    struct dj_filter_operation* operations;       // array of operations
    size_t                      count;            // number of operations
    size_t                      capacity;         // allocated capacity
    bool                        owns_operations;  // whether chain owns ops
};

// 2.6
// dj_filter_result
//   struct: result of applying a filter.
struct dj_filter_result
{
    void*                      elements;       // resulting elements
    size_t                     count;          // number of results
    size_t*                    indices;        // original indices (if tracked)
    enum dj_filter_result_type status;         // operation status
    char*                      error_message;  // error description if failed
};


//==============================================================================
// 3.  FILTER OPERATIONS
//==============================================================================

// 3.1    Take operations
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Creates a filter operation that takes the first n elements.
 *
 * @param[in] _n  the number of elements to take from the beginning.
 * @return A dj_filter_operation configured for take-first behavior.
 */
struct dj_filter_operation*
d_filter_take_first(
    size_t _n
);

// 3.1.2
/**
 * @brief Creates a filter operation that takes the last n elements.
 *
 * @param[in] _n  the number of elements to take from the end.
 * @return A dj_filter_operation configured for take-last behavior.
 */
struct dj_filter_operation*
d_filter_take_last(
    size_t _n
);

// 3.1.3
/**
 * @brief Creates a filter operation that takes every nth element.
 *
 * @param[in] _n  the step between selected elements (0 defaults to 1).
 * @return A dj_filter_operation configured for take-nth behavior.
 */
struct dj_filter_operation*
d_filter_take_nth(
    size_t _n
);

// 3.1.4
/**
 * @brief Creates a filter operation that takes only the first element.
 *
 * @return A newly allocated dj_filter_operation configured for head behavior,
 *         or NULL if allocation fails; the caller frees it with free(), after
 *         d_filter_operation_free unless a chain took its contents.
 */
struct dj_filter_operation*
d_filter_head(void);

// 3.1.5
/**
 * @brief Creates a filter operation that takes only the last element.
 *
 * @return A newly allocated dj_filter_operation configured for tail behavior,
 *         or NULL if allocation fails; the caller frees it with free(), after
 *         d_filter_operation_free unless a chain took its contents.
 */
struct dj_filter_operation*
d_filter_tail(void);

// 3.2    Skip operations
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Creates a filter operation that skips the first n elements.
 *
 * @param[in] _n  the number of elements to skip from the beginning.
 * @return A dj_filter_operation configured for skip-first behavior.
 */
struct dj_filter_operation*
d_filter_skip_first(
    size_t _n
);

// 3.2.2
/**
 * @brief Creates a filter operation that skips the last n elements.
 *
 * @param[in] _n  the number of elements to skip from the end.
 * @return A dj_filter_operation configured for skip-last behavior.
 */
struct dj_filter_operation*
d_filter_skip_last(
    size_t _n
);

// 3.2.3
/**
 * @brief Creates a filter operation that takes every element but the last.
 *
 * @return A newly allocated dj_filter_operation configured for init behavior,
 *         or NULL if allocation fails; the caller frees it with free(), after
 *         d_filter_operation_free unless a chain took its contents.
 */
struct dj_filter_operation*
d_filter_init(void);

// 3.2.4
/**
 * @brief Creates a filter operation that takes every element but the first.
 *
 * @return A newly allocated dj_filter_operation configured for rest behavior,
 *         or NULL if allocation fails; the caller frees it with free(), after
 *         d_filter_operation_free unless a chain took its contents.
 */
struct dj_filter_operation*
d_filter_rest(void);

// 3.3    Range and slice operations
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief Creates a filter operation that selects elements in the range [_start,
 *        _end).
 *
 * @param[in] _start  the inclusive start index.
 * @param[in] _end    the exclusive end index.
 * @return A dj_filter_operation configured for range selection.
 */
struct dj_filter_operation*
d_filter_range(
    size_t _start,
    size_t _end
);

// 3.3.2
/**
 * @brief Creates a filter operation that selects elements in a slice
 *        [_start:_end:_step].
 *
 * @param[in] _start  the inclusive start index.
 * @param[in] _end    the exclusive end index.
 * @param[in] _step   the step size between selected elements (0 defaults to 1).
 * @return A dj_filter_operation configured for slice selection.
 */
struct dj_filter_operation*
d_filter_slice(
    size_t _start,
    size_t _end,
    size_t _step
);

// 3.4    Predicate-based operations
//------------------------------------------------------------------------------
// 3.4.1
/**
 * @brief Creates a filter operation that selects elements matching a predicate.
 *
 * @param[in] _test  the predicate function to test each element.
 * @return A dj_filter_operation configured for predicate-based filtering.
 */
struct dj_filter_operation*
d_filter_where(
    fn_predicate _test
);

// 3.4.2
/**
 * @brief Creates a filter operation that selects elements matching a predicate
 *        with a context parameter.
 *
 * @param[in]     _test     the predicate function to test each element.
 * @param[in,out] _context  the context pointer passed to the predicate.
 * @return A dj_filter_operation configured for context-predicate filtering.
 */
struct dj_filter_operation*
d_filter_where_context(
    fn_predicate _test,
    void*        _context
);

// 3.4.3
/**
 * @brief Creates a filter operation that selects elements not matching a
 *        predicate.
 *
 * @param[in] _test  the predicate function whose result will be negated.
 * @return A dj_filter_operation configured for negated predicate filtering.
 */
struct dj_filter_operation*
d_filter_where_not(
    fn_predicate _test
);

// 3.4.4
/**
 * @brief Creates a filter operation that selects elements not matching a
 *        predicate, with a context parameter.
 *
 * @param[in]     _test     the predicate function whose result will be negated.
 * @param[in,out] _context  the context pointer passed to the predicate.
 * @return A dj_filter_operation configured for negated context-predicate
 *         filtering.
 */
struct dj_filter_operation*
d_filter_where_not_context(
    fn_predicate _test,
    void*        _context
);

// 3.5    Index-based operations
//------------------------------------------------------------------------------
// 3.5.1
/**
 * @brief Creates a filter operation that selects a single element by index.
 *
 * @param[in] _index  the index of the element to select.
 * @return A dj_filter_operation configured for single-index selection.
 */
struct dj_filter_operation*
d_filter_at(
    size_t _index
);

// 3.5.2
/**
 * @brief Creates a filter operation that selects elements at specific indices.
 *        Copies the indices array.
 *
 * @param[in] _indices  the array of indices to select.
 * @param[in] _count    the number of indices.
 * @return A newly allocated dj_filter_operation configured for multi-index
 *         selection, or NULL if the bytes needed do not fit in a size_t or
 *         allocation fails. The operation owns its copy of the indices: the
 *         caller releases them with d_filter_operation_free and then frees the
 *         operation itself, unless it was added to a chain, which then owns
 *         them (see d_filter_chain_add).
 */
struct dj_filter_operation*
d_filter_at_indices(
    const size_t* _indices,
    size_t        _count
);

// 3.6    Transformation operations
//------------------------------------------------------------------------------
// 3.6.1
/**
 * @brief Creates a filter operation that removes duplicate elements using a
 *        comparator.
 *
 * @param[in] _comparator  the comparator function for detecting duplicates.
 * @return A dj_filter_operation configured for deduplication.
 */
struct dj_filter_operation*
d_filter_distinct(
    fn_comparator_context _comparator
);

// 3.6.2
/**
 * @brief Creates a filter operation that reverses the elements' order.
 *
 * @return A newly allocated dj_filter_operation configured for reverse
 *         behavior, or NULL if allocation fails; the caller frees it with
 *         free(), after d_filter_operation_free unless a chain took its
 *         contents.
 */
struct dj_filter_operation*
d_filter_reverse(void);

// 3.7    Operation cleanup
//------------------------------------------------------------------------------
// 3.7.1
/**
 * @brief Frees resources owned by a filter operation.
 *
 * @param[in,out] _op  the filter operation to clean up; may be NULL.
 */
void
d_filter_operation_free(
    struct dj_filter_operation* _op
);


//==============================================================================
// 4.  FILTER CHAIN MANAGEMENT
//==============================================================================

// 4.1    Chain creation
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief Creates a new, empty filter chain, which owns the operations added to
 *        it.
 *
 * @return A pointer to a newly allocated dj_filter_chain, to release with
 *         d_filter_chain_free, or NULL if allocation fails.
 */
struct dj_filter_chain*
d_filter_chain_new(void);

// 4.1.2
/**
 * @brief Creates a new filter chain with a pre-allocated capacity.
 *
 * @param[in] _capacity  the initial number of operations to allocate for.
 * @return A pointer to a newly allocated dj_filter_chain, or NULL if the bytes
 *         needed do not fit in a size_t or allocation fails.
 */
struct dj_filter_chain*
d_filter_chain_new_with_capacity(
    size_t _capacity
);

// 4.1.3
/**
 * @brief Creates a deep copy of a filter chain.
 *
 * @param[in] _chain  the chain to clone; may be NULL.
 * @return A pointer to a newly allocated copy, or NULL on failure.
 */
struct dj_filter_chain*
d_filter_chain_clone(
    const struct dj_filter_chain* _chain
);

// 4.2    Adding operations (generic)
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief Adds a filter operation to the end of a chain, growing capacity as
 *        needed.
 *
 * @note The chain copies the operation as it is, and so takes over what the
 *       operation owns (its name and indices): after a successful add, the
 *       caller frees only the operation itself, with free, and not its
 *       contents; d_filter_chain_free releases them.
 *
 * @param[in,out] _chain  the filter chain to add to.
 * @param[in]     _op     the filter operation to add.
 * @return `true` if the operation was added successfully; `false` if either
 *         parameter is NULL, the bytes needed do not fit in a size_t, or
 *         allocation fails.
 */
bool
d_filter_chain_add(
    struct dj_filter_chain*           _chain,
    const struct dj_filter_operation* _op
);

// 4.3    Convenience add helpers
//------------------------------------------------------------------------------
// 4.3.1
/**
 * @brief Convenience function to add a take-first operation to a chain.
 *
 * @param[in,out] _chain  the filter chain to add to.
 * @param[in]     _n      the number of elements to take.
 * @return A boolean value; true if the operation was added successfully.
 */
bool
d_filter_chain_add_take_first(
    struct dj_filter_chain* _chain,
    size_t                  _n
);

// 4.3.2
/**
 * @brief Convenience function to add a take-last operation to a chain.
 *
 * @param[in,out] _chain  the filter chain to add to.
 * @param[in]     _n      the number of elements to take.
 * @return A boolean value; true if the operation was added successfully.
 */
bool
d_filter_chain_add_take_last(
    struct dj_filter_chain* _chain,
    size_t                  _n
);

// 4.3.3
/**
 * @brief Convenience function to add a skip-first operation to a chain.
 *
 * @param[in,out] _chain  the filter chain to add to.
 * @param[in]     _n      the number of elements to skip.
 * @return A boolean value; true if the operation was added successfully.
 */
bool
d_filter_chain_add_skip_first(
    struct dj_filter_chain* _chain,
    size_t                  _n
);

// 4.3.4
/**
 * @brief Convenience function to add a skip-last operation to a chain.
 *
 * @param[in,out] _chain  the filter chain to add to.
 * @param[in]     _n      the number of elements to skip.
 * @return A boolean value; true if the operation was added successfully.
 */
bool
d_filter_chain_add_skip_last(
    struct dj_filter_chain* _chain,
    size_t                  _n
);

// 4.3.5
/**
 * @brief Convenience function to add a range operation to a chain.
 *
 * @param[in,out] _chain  the filter chain to add to.
 * @param[in]     _start  the inclusive start index.
 * @param[in]     _end    the exclusive end index.
 * @return A boolean value; true if the operation was added successfully.
 */
bool
d_filter_chain_add_range(
    struct dj_filter_chain* _chain,
    size_t                  _start,
    size_t                  _end
);

// 4.3.6
/**
 * @brief Convenience function to add a where (predicate) operation to a chain.
 *
 * @param[in,out] _chain  the filter chain to add to.
 * @param[in]     _test   the predicate function.
 * @return A boolean value; true if the operation was added successfully.
 */
bool
d_filter_chain_add_where(
    struct dj_filter_chain* _chain,
    fn_predicate            _test
);

// 4.3.7
/**
 * @brief Convenience function to add a context-predicate operation to a chain.
 *
 * @param[in,out] _chain    the filter chain to add to.
 * @param[in]     _test     the predicate function.
 * @param[in,out] _context  the context pointer for the predicate.
 * @return A boolean value; true if the operation was added successfully.
 */
bool
d_filter_chain_add_where_context(
    struct dj_filter_chain* _chain,
    fn_predicate            _test,
    void*                   _context
);

// 4.4    Combining chains
//------------------------------------------------------------------------------
// 4.4.1
/**
 * @brief Creates a new chain by concatenating two chains. It holds copies of
 *        their operations, so the three are freed each on its own.
 *
 * @param[in] _first   the first chain.
 * @param[in] _second  the second chain to append after the first.
 * @return A pointer to a newly allocated concatenated chain, or NULL on
 *         failure.
 */
struct dj_filter_chain*
d_filter_chain_concat(
    const struct dj_filter_chain* _first,
    const struct dj_filter_chain* _second
);

// 4.4.2
/**
 * @brief Appends copies of all operations of a source chain to a destination
 *        chain.
 *
 * @param[in,out] _dest    the destination chain to append to.
 * @param[in]     _source  the source chain to copy operations from; it may be
 *                         _dest itself.
 * @return A boolean value; true if all operations were appended. When one of
 *         them cannot be, _dest is left as it was.
 */
bool
d_filter_chain_append(
    struct dj_filter_chain*       _dest,
    const struct dj_filter_chain* _source
);

// 4.5    Chain manipulation
//------------------------------------------------------------------------------
// 4.5.1
/**
 * @brief Inserts a filter operation at a specific index in the chain.
 *
 * @note As with d_filter_chain_add, the chain takes over what the operation
 *       owns: after a successful insert, the caller frees only the operation.
 *
 * @param[in,out] _chain  the chain to insert into.
 * @param[in]     _index  the position to insert at.
 * @param[in]     _op     the operation to insert.
 * @return A boolean value; true if the operation was inserted successfully, and
 *         false if a parameter is invalid, the bytes needed do not fit in a
 *         size_t, or allocation fails.
 */
bool
d_filter_chain_insert(
    struct dj_filter_chain*           _chain,
    size_t                            _index,
    const struct dj_filter_operation* _op
);

// 4.5.2
/**
 * @brief Removes a filter operation at a specific index from the chain.
 *
 * @param[in,out] _chain  the chain to remove from.
 * @param[in]     _index  the position to remove at.
 * @return A boolean value; true if the operation was removed.
 */
bool
d_filter_chain_remove(
    struct dj_filter_chain* _chain,
    size_t                  _index
);

// 4.5.3
/**
 * @brief Removes all operations from a chain without freeing the chain itself.
 *
 * @param[in,out] _chain  the chain to clear.
 */
void
d_filter_chain_clear(
    struct dj_filter_chain* _chain
);

// 4.6    Chain properties
//------------------------------------------------------------------------------
// 4.6.1
/**
 * @brief Returns the number of operations in a chain.
 *
 * @param[in] _chain  the chain to query.
 * @return The number of operations, or 0 if _chain is NULL.
 */
size_t
d_filter_chain_length(
    const struct dj_filter_chain* _chain
);

// 4.6.2
/**
 * @brief Tests whether a chain has no operations.
 *
 * @param[in] _chain  the chain to query.
 * @return true if the chain is NULL or has no operations; false otherwise.
 */
bool
d_filter_chain_is_empty(
    const struct dj_filter_chain* _chain
);

// 4.7    Chain cleanup
//------------------------------------------------------------------------------
// 4.7.1
/**
 * @brief Frees a filter chain and all owned operations.
 *
 * @param[in,out] _chain  the filter chain to free; may be NULL.
 */
void
d_filter_chain_free(
    struct dj_filter_chain* _chain
);


//==============================================================================
// 5.  FILTER COMBINATORS
//==============================================================================

// 5.1    Types
//------------------------------------------------------------------------------
// 5.1.1
// dj_filter_union
//   struct: union of multiple filter chains (OR semantics).
// An element is included if it passes any of the contained chains.
struct dj_filter_union
{
    struct dj_filter_chain** filters;
    size_t                   count;
    size_t                   capacity;
};

// 5.1.2
// dj_filter_intersection
//   struct: intersection of multiple filter chains (AND semantics).
// An element is included only if it passes all contained chains.
struct dj_filter_intersection
{
    struct dj_filter_chain** filters;
    size_t                   count;
    size_t                   capacity;
};

// 5.1.3
// dj_filter_difference
//   struct: difference of two filter chains (A - B).
// An element is included if it passes `include` but not `exclude`.
struct dj_filter_difference
{
    struct dj_filter_chain* include;
    struct dj_filter_chain* exclude;
};

// 5.2    Combinator creation
//------------------------------------------------------------------------------
// 5.2.1
/**
 * @brief Creates a new filter union combinator with pre-allocated capacity.
 *
 * @param[in] _capacity  the initial number of filters to allocate for.
 * @return A pointer to a newly allocated dj_filter_union, or NULL on failure.
 */
struct dj_filter_union*
d_filter_union_new(
    size_t _capacity
);

// 5.2.2
/**
 * @brief Creates a new filter intersection combinator with pre-allocated
 *        capacity.
 *
 * @param[in] _capacity  the initial number of filters to allocate for.
 * @return A pointer to a newly allocated dj_filter_intersection, or NULL on
 *         failure.
 */
struct dj_filter_intersection*
d_filter_intersection_new(
    size_t _capacity
);

// 5.2.3
/**
 * @brief Creates a new filter difference combinator (include - exclude).
 *
 * @param[in,out] _include  the chain of elements to include.
 * @param[in,out] _exclude  the chain of elements to exclude.
 * @return A pointer to a newly allocated dj_filter_difference, or NULL on
 *         failure.
 */
struct dj_filter_difference*
d_filter_difference_new(
    struct dj_filter_chain* _include,
    struct dj_filter_chain* _exclude
);

// 5.3    Adding filters to combinators
//------------------------------------------------------------------------------
// 5.3.1
/**
 * @brief Adds a filter chain to a union combinator.
 *
 * @param[in,out] _union   the union combinator.
 * @param[in]     _filter  the filter chain to add.
 * @return A boolean value; true if the chain was added.
 */
bool
d_filter_union_add(
    struct dj_filter_union*       _union,
    const struct dj_filter_chain* _filter
);

// 5.3.2
/**
 * @brief Adds a filter chain to an intersection combinator.
 *
 * @param[in,out] _intersection  the intersection combinator.
 * @param[in]     _filter        the filter chain to add.
 * @return A boolean value; true if the chain was added.
 */
bool
d_filter_intersection_add(
    struct dj_filter_intersection* _intersection,
    const struct dj_filter_chain*  _filter
);

// 5.4    Combinator cleanup
//------------------------------------------------------------------------------
// 5.4.1
/**
 * @brief Frees a filter union combinator. Does not free the contained chains.
 *
 * @param[in,out] _union  the union to free; may be NULL.
 */
void
d_filter_union_free(
    struct dj_filter_union* _union
);

// 5.4.2
/**
 * @brief Frees a filter intersection combinator. Does not free the contained
 *        chains.
 *
 * @param[in,out] _intersection  the intersection to free; may be NULL.
 */
void
d_filter_intersection_free(
    struct dj_filter_intersection* _intersection
);

// 5.4.3
/**
 * @brief Frees a filter difference combinator. Does not free the contained
 *        chains.
 *
 * @param[in,out] _difference  the difference to free; may be NULL.
 */
void
d_filter_difference_free(
    struct dj_filter_difference* _difference
);


//==============================================================================
// 6.  EXECUTION AND APPLICATION
//==============================================================================

// 6.1    Apply single operation
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief Applies a single filter operation to an input array and returns a
 *        result structure.
 *
 * @param[in] _op            the filter operation to apply.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements in the input.
 * @param[in] _element_size  the size in bytes of each element.
 * @return A dj_filter_result containing the filtered elements and status.
 */
struct dj_filter_result*
d_filter_apply_operation(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size
);

// 6.2    Apply filter chain
//------------------------------------------------------------------------------
// 6.2.1
/**
 * @brief Applies a chain of filter operations sequentially to an input array.
 *        Each operation's output becomes the next operation's input.
 *
 * @param[in] _chain         the filter chain to apply.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements in the input.
 * @param[in] _element_size  the size in bytes of each element.
 * @return A dj_filter_result containing the final filtered elements and status.
 */
struct dj_filter_result*
d_filter_apply_chain(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
);

// 6.3    Apply combinators
//------------------------------------------------------------------------------
// 6.3.1
/**
 * @brief Applies a union combinator, returning elements matching any filter.
 *        Uses byte comparison to map sub-filter results back to original input
 *        indices, preserving original element order.
 *
 * @param[in] _union         the union combinator.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return A dj_filter_result containing the union of all filter results; its
 *         status is D_FILTER_RESULT_ERROR if any sub-filter failed. NULL only
 *         if the result itself cannot be allocated.
 */
struct dj_filter_result*
d_filter_apply_union(
    const struct dj_filter_union* _union,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
);

// 6.3.2
/**
 * @brief Applies an intersection combinator, returning only elements that pass
 *        all contained filter chains. Applies chains sequentially so each
 *        narrows the result set.
 *
 * @param[in] _inter         the intersection combinator.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return A dj_filter_result containing the intersection of all filter results;
 *         its status is D_FILTER_RESULT_ERROR if any sub-filter failed.
 */
struct dj_filter_result*
d_filter_apply_intersection(
    const struct dj_filter_intersection* _inter,
    const void*                          _input,
    size_t                               _count,
    size_t                               _element_size
);

// 6.3.3
/**
 * @brief Applies a difference combinator (include - exclude). Returns elements
 *        that pass the include chain but do not appear in the exclude chain's
 *        results.
 *
 * @param[in] _diff          the difference combinator.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return A dj_filter_result containing elements in include but not in exclude;
 *         its status is D_FILTER_RESULT_ERROR if either chain failed. NULL only
 *         if the result itself cannot be allocated.
 */
struct dj_filter_result*
d_filter_apply_difference(
    const struct dj_filter_difference* _diff,
    const void*                        _input,
    size_t                             _count,
    size_t                             _element_size
);

// 6.4    Counting and querying
//------------------------------------------------------------------------------
// 6.4.1
/**
 * @brief Counts elements matching a filter chain without returning them.
 *
 * @param[in] _chain         the filter chain to apply.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return The number of matching elements. Returns 0 on error.
 */
size_t
d_filter_count_matches(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
);

// 6.4.2
/**
 * @brief Tests whether any element matches a filter chain.
 *
 * @param[in] _chain         the filter chain to apply.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return true if at least one element matches.
 */
bool
d_filter_any_match(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
);

// 6.4.3
/**
 * @brief Tests whether all elements match a filter chain.
 *
 * @param[in] _chain         the filter chain to apply.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return true if all elements match.
 */
bool
d_filter_all_match(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
);

// 6.4.4
/**
 * @brief Tests whether no elements match a filter chain.
 *
 * @param[in] _chain         the filter chain to apply.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return true if no elements match; false if one does, or if applying the
 *         chain fails.
 */
bool
d_filter_none_match(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
);

// 6.5    Index retrieval (no element copying)
//------------------------------------------------------------------------------
// 6.5.1
/**
 * @brief Returns indices of elements remaining after applying a filter chain.
 *        Applies the chain, then matches result elements back to original input
 *        indices by byte comparison.
 *
 * @param[in]  _chain         the filter chain.
 * @param[in]  _input         the source array.
 * @param[in]  _count         the number of elements.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     output parameter for the number of indices.
 * @return A newly allocated array of indices, or NULL on error and when no
 *         element remains. Caller must free the result.
 */
size_t*
d_filter_get_indices(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size,
    size_t*                       _out_count
);

// 6.6    In-place filtering (modifies original array)
//------------------------------------------------------------------------------
// 6.6.1
/**
 * @brief Applies a filter chain in-place, modifying the original array.
 *
 * @param[in]     _chain         the filter chain to apply.
 * @param[in,out] _data          the array to filter in place.
 * @param[in]     _count         the number of elements in the array.
 * @param[in]     _element_size  the size in bytes of each element.
 * @return The number of elements remaining after filtering. Returns 0 if any
 *         parameter is invalid or the operation fails, which it does too when
 *         more would remain than the array holds: a list of indices may name an
 *         element more than once. The array is then as it was.
 */
size_t
d_filter_apply_in_place(
    const struct dj_filter_chain* _chain,
    void*                         _data,
    size_t                        _count,
    size_t                        _element_size
);

// 6.7    Single-element evaluation
//------------------------------------------------------------------------------
// 6.7.1
/**
 * @brief Tests whether a single element passes a filter chain. Intended for
 *        per-element evaluation in contexts where the caller iterates manually
 *        (e.g. buffer_common filtering across non-contiguous storage).
 *
 * @note For chains containing only predicate operations (WHERE / WHERE_NOT),
 *       the predicates are evaluated directly without allocation. For chains
 *       that also contain positional or structural operations, the element is
 *       wrapped in a 1-element array and evaluated through
 *       d_filter_apply_chain.
 *
 * @param[in] _chain         the filter chain to test against.
 * @param[in] _element       pointer to the element to test.
 * @param[in] _element_size  the size in bytes of the element.
 * @return true if the element survives the entire chain, false otherwise.
 */
bool
d_filter_chain_matches_element(
    const struct dj_filter_chain* _chain,
    const void*                   _element,
    size_t                        _element_size
);

// 6.8    Result management
//------------------------------------------------------------------------------
// 6.8.1
/**
 * @brief Frees all resources owned by a filter result.
 *
 * @param[in,out] _result  the filter result to clean up; may be NULL.
 */
void
d_filter_result_free(
    struct dj_filter_result* _result
);


//==============================================================================
// 7.  UTILITY FUNCTIONS
//==============================================================================

// 7.1    Validation
//------------------------------------------------------------------------------
// 7.1.1
/**
 * @brief Tests whether a filter operation is valid.
 *
 * @param[in] _op  the operation to validate.
 * @return true if the operation is valid.
 */
bool
d_filter_operation_is_valid(
    const struct dj_filter_operation* _op
);

// 7.1.2
/**
 * @brief Tests whether a filter chain is valid (all operations valid).
 *
 * @param[in] _chain  the chain to validate.
 * @return true if the chain is valid.
 */
bool
d_filter_chain_is_valid(
    const struct dj_filter_chain* _chain
);

// 7.2    Description / serialization
//------------------------------------------------------------------------------
// 7.2.1
/**
 * @brief Creates a human-readable string description of a filter operation.
 *
 * @param[in] _op  the operation to describe.
 * @return A newly allocated string, or NULL on failure. Caller must free.
 */
char*
d_filter_operation_to_string(
    const struct dj_filter_operation* _op
);

// 7.2.2
/**
 * @brief Creates a human-readable string description of a filter chain.
 *        Operations are separated by " -> ".
 *
 * @param[in] _chain  the chain to describe.
 * @return A newly allocated string, or NULL on failure. Caller must free.
 */
char*
d_filter_chain_to_string(
    const struct dj_filter_chain* _chain
);

// 7.3    Parsing (from string)
//------------------------------------------------------------------------------
// 7.3.1
/**
 * @brief Parses a string into a filter operation. Supports basic formats:
 *        "take_first(N)", "take_last(N)", "skip_first(N)", "skip_last(N)",
 *        "take_nth(N)", "range(S, E)", "slice(S, E, P)", "head", "tail",
 *        "init", "rest", "reverse".
 *
 * @param[in] _str  the string to parse.
 * @return A pointer to a newly allocated operation, or NULL on failure.
 */
struct dj_filter_operation*
d_filter_operation_from_string(
    const char* _str
);

// 7.3.2
/**
 * @brief Parses a string into a filter chain. Operations are separated by
 *        "->", as d_filter_chain_to_string writes them, or by "|". Each is
 *        parsed as d_filter_operation_from_string does; a part that names no
 *        operation is left out.
 *
 * @param[in] _str  the string to parse.
 * @return A pointer to a newly allocated chain, or NULL when _str is NULL or an
 *         allocation fails.
 */
struct dj_filter_chain*
d_filter_chain_from_string(
    const char* _str
);

// 7.4    Optimization
//------------------------------------------------------------------------------
// 7.4.1
/**
 * @brief Creates an optimized copy of a filter chain. Current optimizations: -
 *        Adjacent take_first ops are merged to the smaller count - Adjacent
 *        skip_first ops are merged to the sum, which stops at SIZE_MAX -
 *        Remove no-ops. The two chains are freed each on its own.
 *
 * @param[in] _chain  the chain to optimize.
 * @return A pointer to a newly allocated optimized chain, or NULL on failure.
 */
struct dj_filter_chain*
d_filter_chain_optimize(
    const struct dj_filter_chain* _chain
);

// 7.5    Statistics
//------------------------------------------------------------------------------
// 7.5.1
/**
 * @brief Estimates the result size for a filter chain. Walks the chain and
 *        estimates conservatively based on operation types.
 *
 * @param[in] _chain        the filter chain.
 * @param[in] _input_count  the number of input elements.
 * @return An estimated number of output elements.
 */
size_t
d_filter_estimate_result_size(
    const struct dj_filter_chain* _chain,
    size_t                        _input_count
);


//==============================================================================
// 8.  ITERATOR INTERFACE
//==============================================================================

// 8.1    Types
//------------------------------------------------------------------------------
// 8.1.1
// dj_filter_iterator
//   struct: iterator for lazily evaluating filtered results.
// Precomputes matching indices on creation, then yields elements one
// at a time via next(). The iterator does not own the input data.
struct dj_filter_iterator
{
    const void*                   input;          // input array
    size_t                        input_count;    // input element count
    size_t                        element_size;   // size of each element
    const struct dj_filter_chain* chain;          // filter chain (ref)
    size_t*                       indices;        // precomputed indices
    size_t                        indices_count;  // number of indices
    size_t                        indices_pos;    // current position
    bool                          exhausted;      // no more elements
};

// 8.2    Iterator creation
//------------------------------------------------------------------------------
// 8.2.1
/**
 * @brief Creates a new filter iterator. Precomputes matching indices by
 *        applying the filter chain and mapping results back to original
 *        positions.
 *
 * @param[in] _chain         the filter chain to iterate.
 * @param[in] _input         the source array.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size in bytes of each element.
 * @return A pointer to a newly allocated iterator, or NULL on failure.
 */
struct dj_filter_iterator*
d_filter_iterator_new(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
);

// 8.3    Iterator operations
//------------------------------------------------------------------------------
// 8.3.1
/**
 * @brief Tests whether the iterator has more elements.
 *
 * @param[in] _iter  the iterator to query.
 * @return true if more elements are available.
 */
bool
d_filter_iterator_has_next(
    const struct dj_filter_iterator* _iter
);

// 8.3.2
/**
 * @brief Advances the iterator and returns the next matching element.
 *
 * @param[in,out] _iter  the iterator to advance.
 * @return A pointer to the next matching element, or NULL if exhausted.
 */
void*
d_filter_iterator_next(
    struct dj_filter_iterator* _iter
);

// 8.3.3
/**
 * @brief Resets the iterator to the beginning.
 *
 * @param[in,out] _iter  the iterator to reset.
 */
void
d_filter_iterator_reset(
    struct dj_filter_iterator* _iter
);

// 8.4    Iterator cleanup
//------------------------------------------------------------------------------
// 8.4.1
/**
 * @brief Frees all resources owned by a filter iterator.
 *
 * @param[in,out] _iter  the iterator to free; may be NULL.
 */
void
d_filter_iterator_free(
    struct dj_filter_iterator* _iter
);


//==============================================================================
// 9.  FLUENT FILTER BUILDER
//==============================================================================

// 9.1    Types
//------------------------------------------------------------------------------
// 9.1.1
// dj_filter_builder
//   struct: fluent builder for constructing filter chains.
// Provides method-chaining style API where each operation returns the
// builder. If an error occurs, subsequent operations are no-ops and
// the error is propagated.
struct dj_filter_builder
{
    struct dj_filter_chain* chain;
    int                     error_code;
    char*                   error_message;
};

// 9.2    Builder creation
//------------------------------------------------------------------------------
// 9.2.1
/**
 * @brief Creates a new fluent filter builder, over a new empty chain.
 *
 * @return A pointer to a newly allocated builder, to release with
 *         d_filter_builder_free, or NULL on failure.
 */
struct dj_filter_builder*
d_filter_builder_new(void);

// 9.2.2
/**
 * @brief Creates a filter builder from an existing chain.
 *
 * @param[in,out] _chain  the chain to wrap.
 * @return A pointer to a newly allocated builder, or NULL on failure.
 */
struct dj_filter_builder*
d_filter_builder_from_chain(
    struct dj_filter_chain* _chain
);

// 9.3    Fluent operations (return builder for chaining)
//------------------------------------------------------------------------------
// 9.3.1
/**
 * @brief Adds a take-first operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _n        the number of elements to take.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_take_first(
    struct dj_filter_builder* _builder,
    size_t                    _n
);

// 9.3.2
/**
 * @brief Adds a take-last operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _n        the number of elements to take.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_take_last(
    struct dj_filter_builder* _builder,
    size_t                    _n
);

// 9.3.3
/**
 * @brief Adds a take-nth operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _n        the step between selected elements.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_take_nth(
    struct dj_filter_builder* _builder,
    size_t                    _n
);

// 9.3.4
/**
 * @brief Adds a skip-first operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _n        the number of elements to skip.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_skip_first(
    struct dj_filter_builder* _builder,
    size_t                    _n
);

// 9.3.5
/**
 * @brief Adds a skip-last operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _n        the number of elements to skip.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_skip_last(
    struct dj_filter_builder* _builder,
    size_t                    _n
);

// 9.3.6
/**
 * @brief Adds a where (predicate) operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _test     the predicate function.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_where(
    struct dj_filter_builder* _builder,
    fn_predicate              _test
);

// 9.3.7
/**
 * @brief Adds a context-predicate operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _test     the predicate function.
 * @param[in,out] _context  the context pointer.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_where_context(
    struct dj_filter_builder* _builder,
    fn_predicate              _test,
    void*                     _context
);

// 9.3.8
/**
 * @brief Adds a negated predicate operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _test     the predicate function.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_where_not(
    struct dj_filter_builder* _builder,
    fn_predicate              _test
);

// 9.3.9
/**
 * @brief Adds a range operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _start    the inclusive start index.
 * @param[in]     _end      the exclusive end index.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_range(
    struct dj_filter_builder* _builder,
    size_t                    _start,
    size_t                    _end
);

// 9.3.10
/**
 * @brief Adds a slice operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _start    the inclusive start index.
 * @param[in]     _end      the exclusive end index.
 * @param[in]     _step     the step between elements.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_slice(
    struct dj_filter_builder* _builder,
    size_t                    _start,
    size_t                    _end,
    size_t                    _step
);

// 9.3.11
/**
 * @brief Adds a distinct operation to the builder, which drops elements equal
 *        to one already kept.
 *
 * @note A builder already in error, or a NULL one, adds nothing.
 *
 * @param[in,out] _builder     the builder.
 * @param[in]     _comparator  the comparator that tells duplicates.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_distinct(
    struct dj_filter_builder* _builder,
    fn_comparator_context     _comparator
);

// 9.3.12
/**
 * @brief Adds a reverse operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_reverse(
    struct dj_filter_builder* _builder
);

// 9.3.13
/**
 * @brief Adds a single-index selection operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _index    the index to select.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_at(
    struct dj_filter_builder* _builder,
    size_t                    _index
);

// 9.3.14
/**
 * @brief Adds a multi-index selection operation to the builder.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _indices  the array of indices.
 * @param[in]     _n        the number of indices.
 * @return The builder pointer for chaining.
 */
struct dj_filter_builder*
d_filter_builder_at_indices(
    struct dj_filter_builder* _builder,
    const size_t*             _indices,
    size_t                    _n
);

// 9.4    Builder finalization
//------------------------------------------------------------------------------
// 9.4.1
/**
 * @brief Finalizes the builder and returns the constructed chain. The builder
 *        no longer owns the chain after this call.
 *
 * @param[in,out] _builder  the builder to finalize.
 * @return The constructed filter chain, or NULL on error. A builder that could
 *         not add an operation gives none, and keeps what it has until it is
 *         freed.
 */
struct dj_filter_chain*
d_filter_builder_build(
    struct dj_filter_builder* _builder
);

// 9.4.2
/**
 * @brief Finalizes the builder and applies the chain to input data.
 *
 * @param[in,out] _builder       the builder to finalize and apply.
 * @param[in]     _input         the source array.
 * @param[in]     _count         the number of elements.
 * @param[in]     _element_size  the size in bytes of each element.
 * @return A dj_filter_result containing the filtered output; its status is
 *         D_FILTER_RESULT_ERROR if the builder could not add an operation.
 */
struct dj_filter_result*
d_filter_builder_apply(
    struct dj_filter_builder* _builder,
    const void*               _input,
    size_t                    _count,
    size_t                    _element_size
);

// 9.5    Builder error handling
//------------------------------------------------------------------------------
// 9.5.1
/**
 * @brief Tests whether the builder has encountered an error.
 *
 * @param[in] _builder  the builder to query.
 * @return true if an error has occurred.
 */
bool
d_filter_builder_has_error(
    const struct dj_filter_builder* _builder
);

// 9.5.2
/**
 * @brief Returns the builder's error code.
 *
 * @param[in] _builder  the builder to query.
 * @return The error code, or -1 if _builder is NULL.
 */
int
d_filter_builder_get_error_code(
    const struct dj_filter_builder* _builder
);

// 9.5.3
/**
 * @brief Returns the builder's error message.
 *
 * @param[in] _builder  the builder to query.
 * @return The error message string, or NULL if no error.
 */
char*
d_filter_builder_get_error_message(
    const struct dj_filter_builder* _builder
);

// 9.6    Builder cleanup
//------------------------------------------------------------------------------
// 9.6.1
/**
 * @brief Frees all resources owned by a filter builder.
 *
 * @param[in,out] _builder  the builder to free; may be NULL.
 */
void
d_filter_builder_free(
    struct dj_filter_builder* _builder
);


//==============================================================================
// 10.  CONVENIENCE MACROS
//==============================================================================

// 10.1
// D_FILTER
//   macro: creates and applies a simple filter in one expression.
#define D_FILTER(INPUT, COUNT, SIZE, OP)                                       \
    d_filter_apply_operation((OP), (INPUT), (COUNT), (SIZE))

// 10.2
// D_FILTER_CHAIN_BEGIN
//   macro: creates a new filter chain.
#define D_FILTER_CHAIN_BEGIN() d_filter_chain_new()

// 10.3
// D_FILTER_CHAIN_ADD
//   macro: adds an operation to a chain.
#define D_FILTER_CHAIN_ADD(CHAIN, OP)                                          \
    d_filter_chain_add((CHAIN), (OP))

// 10.4
// D_FILTER_CHAIN_END
//   macro: identity macro for chain construction readability.
#define D_FILTER_CHAIN_END(CHAIN) (CHAIN)

// 10.5
// D_FILTER_FIRST_N
//   macro: shorthand for taking first n elements.
#define D_FILTER_FIRST_N(INPUT, COUNT, SIZE, N)                                \
    d_filter_apply_operation(                                                  \
        &(struct dj_filter_operation){                                         \
            .type = D_FILTER_OP_TAKE_FIRST,                                    \
            .params = { .count = (N) }                                         \
        },                                                                     \
        (INPUT), (COUNT), (SIZE))

// 10.6
// D_FILTER_LAST_N
//   macro: shorthand for taking last n elements.
#define D_FILTER_LAST_N(INPUT, COUNT, SIZE, N)                                 \
    d_filter_apply_operation(                                                  \
        &(struct dj_filter_operation){                                         \
            .type = D_FILTER_OP_TAKE_LAST,                                     \
            .params = { .count = (N) }                                         \
        },                                                                     \
        (INPUT), (COUNT), (SIZE))

// 10.7
// D_FILTER_WHERE
//   macro: shorthand for predicate-based filtering.
#define D_FILTER_WHERE(INPUT, COUNT, SIZE, PRED)                               \
    d_filter_apply_operation(                                                  \
        &(struct dj_filter_operation){                                         \
            .type = D_FILTER_OP_WHERE,                                         \
            .params = { .test = (PRED) }                                       \
        },                                                                     \
        (INPUT), (COUNT), (SIZE))

// 10.8
// D_FILTER_BEGIN
//   macro: starts a fluent filter chain.
#define D_FILTER_BEGIN() d_filter_builder_new()

// 10.9
// D_THEN_TAKE_FIRST
//   macro: chains take_first operation.
#define D_THEN_TAKE_FIRST(BUILDER, N)                                          \
    d_filter_builder_take_first((BUILDER), (N))

// 10.10
// D_THEN_TAKE_LAST
//   macro: chains take_last operation.
#define D_THEN_TAKE_LAST(BUILDER, N)                                           \
    d_filter_builder_take_last((BUILDER), (N))

// 10.11
// D_THEN_SKIP_FIRST
//   macro: chains skip_first operation.
#define D_THEN_SKIP_FIRST(BUILDER, N)                                          \
    d_filter_builder_skip_first((BUILDER), (N))

// 10.12
// D_THEN_SKIP_LAST
//   macro: chains skip_last operation.
#define D_THEN_SKIP_LAST(BUILDER, N)                                           \
    d_filter_builder_skip_last((BUILDER), (N))

// 10.13
// D_THEN_WHERE
//   macro: chains where (filter) operation.
#define D_THEN_WHERE(BUILDER, PRED)                                            \
    d_filter_builder_where((BUILDER), (PRED))

// 10.14
// D_THEN_WHERE_NOT
//   macro: chains where_not (negated filter) operation.
#define D_THEN_WHERE_NOT(BUILDER, PRED)                                        \
    d_filter_builder_where_not((BUILDER), (PRED))

// 10.15
// D_THEN_RANGE
//   macro: chains range operation.
#define D_THEN_RANGE(BUILDER, START, END)                                      \
    d_filter_builder_range((BUILDER), (START), (END))

// 10.16
// D_THEN_DISTINCT
//   macro: chains distinct operation.
#define D_THEN_DISTINCT(BUILDER, CMP)                                          \
    d_filter_builder_distinct((BUILDER), (CMP))

// 10.17
// D_THEN_REVERSE
//   macro: chains reverse operation.
#define D_THEN_REVERSE(BUILDER)                                                \
    d_filter_builder_reverse((BUILDER))

// 10.18
// D_FILTER_END
//   macro: finalizes and executes filter chain.
#define D_FILTER_END(BUILDER, INPUT, COUNT, SIZE)                              \
    d_filter_builder_apply((BUILDER), (INPUT), (COUNT), (SIZE))


//==============================================================================
// 11.  TYPED FILTER WRAPPERS (C11+)
//==============================================================================

#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)

// 11.1
// D_FILTER_TYPED
//   macro: type-safe filter application using _Generic.
#define D_FILTER_TYPED(INPUT, COUNT, OP)                                       \
    _Generic((INPUT),                                                          \
        int*:    d_filter_apply_operation(                                     \
                     &(OP), (INPUT), (COUNT), sizeof(int)),                    \
        double*: d_filter_apply_operation(                                     \
                     &(OP), (INPUT), (COUNT), sizeof(double)),                 \
        char*:   d_filter_apply_operation(                                     \
                     &(OP), (INPUT), (COUNT), sizeof(char)),                   \
        default: d_filter_apply_operation(                                     \
                     &(OP), (INPUT), (COUNT), sizeof(*(INPUT))))

#endif  // C11+

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_FILTER_H
