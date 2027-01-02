/*******************************************************************************
* djinterp [container]                                            array_filter.h
*
* Zero-overhead filter functionality for contiguous containers.
*   Provides thin wrappers around the functional module's filter.h that are
* tailored for contiguous data structures (dj_array, dj_vector, raw C arrays).
* All operations are gated behind compile-time configuration toggles so that
* disabled functionality produces zero code.
*
* CONFIGURATION:
*   The toggle checked here is D_CFG_CONTAINER_ARRAY_FILTER, whose
* inheritance chain is:
*       D_CFG_FILTER -> D_CFG_CONTAINER_FILTER ->
*       D_CFG_CONTAINER_ARRAY_FILTER.
*
*   Include this header from a concrete container header (e.g.
* array.h, vector.h) to gain filter support for that container.
*
*   Zero-overhead guarantee:
*   When D_CFG_CONTAINER_ARRAY_FILTER is 0, this header expands to nothing
* beyond its include guard.  No structs, no function declarations, no macros.
*
*   Design notes:
*   - All functions accept raw (void*, count, element_size) triples so that
*     any contiguous container can use them.
*   - Higher-level typed wrappers are provided as macros that infer
*     element_size from the container struct.
*   - Filter chains and results use the types from filter.h directly;
*     contiguous_filter.h does not duplicate them.
*   - Predicate logic comes from predicate.h via fn_predicate.
*
* HOW TO USE
* ----------
*   Include array_filter.h to filter a contiguous array without copying through
* a chain: d_contiguous_filter_take_first, _skip_last, _range, _where, _reverse
* and the rest give a new array; their in_place forms work on the array itself;
* d_contiguous_filter_apply_chain runs a filter chain.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_ARRAY_FILTER (cfg_container.h) builds it; it follows
* D_CFG_CONTAINER_FILTER and the global D_CFG_FILTER unless set itself. With it
* off, this header declares nothing.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/array/array_filter.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.19
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONTIGUOUS FILTER RESULT
    ------------------------
    1.  dj_contiguous_filter_result
2.  SINGLE-OPERATION FILTER FUNCTIONS
    ---------------------------------
    1.  Take operations
         1.  d_contiguous_filter_take_first
         2.  d_contiguous_filter_take_last
         3.  d_contiguous_filter_take_nth
         4.  d_contiguous_filter_head
         5.  d_contiguous_filter_tail
    2.  Skip operations
         1.  d_contiguous_filter_skip_first
         2.  d_contiguous_filter_skip_last
         3.  d_contiguous_filter_init
         4.  d_contiguous_filter_rest
    3.  Range and slice operations
         1.  d_contiguous_filter_range
         2.  d_contiguous_filter_slice
    4.  Predicate-based operations
         1.  d_contiguous_filter_where
         2.  d_contiguous_filter_where_not
    5.  Index-based operations
         1.  d_contiguous_filter_at_indices
    6.  Transformation operations
         1.  d_contiguous_filter_distinct
         2.  d_contiguous_filter_reverse
3.  IN-PLACE FILTER OPERATIONS
    --------------------------
    1.  In-place predicate filter
         1.  d_contiguous_filter_in_place
         2.  d_contiguous_filter_in_place_not
    2.  In-place positional operations
         1.  d_contiguous_filter_in_place_take_first
         2.  d_contiguous_filter_in_place_skip_first
         3.  d_contiguous_filter_in_place_distinct
4.  CHAIN AND COMBINATOR APPLICATION
    --------------------------------
    1.  Chain application
         1.  d_contiguous_filter_apply_chain
    2.  Combinator application
         1.  d_contiguous_filter_apply_union
         2.  d_contiguous_filter_apply_intersection
         3.  d_contiguous_filter_apply_difference
5.  QUERY FUNCTIONS
    ---------------
    1.  Counting
         1.  d_contiguous_filter_count_where
    2.  Existence
         1.  d_contiguous_filter_any_match
         2.  d_contiguous_filter_all_match
         3.  d_contiguous_filter_none_match
    3.  Search
         1.  d_contiguous_filter_find_first
         2.  d_contiguous_filter_find_last
6.  RESULT MANAGEMENT
    -----------------
    1.  Result access
         1.  d_contiguous_filter_result_data
         2.  d_contiguous_filter_result_count
         3.  d_contiguous_filter_result_ok
    2.  Result ownership transfer
         1.  d_contiguous_filter_result_release
    3.  Result cleanup
         1.  d_contiguous_filter_result_free
7.  CONVENIENCE MACROS
    ------------------
    1.  D_CONTIGUOUS_FILTER_WHERE
    2.  D_CONTIGUOUS_FILTER_WHERE_CTX
    3.  D_CONTIGUOUS_FILTER_FIRST_N
    4.  D_CONTIGUOUS_FILTER_LAST_N
    5.  D_CONTIGUOUS_FILTER_RANGE
    6.  D_CONTIGUOUS_FILTER_SLICE
    7.  D_CONTIGUOUS_FILTER_DISTINCT
    8.  D_CONTIGUOUS_FILTER_IN_PLACE
8.  FLUENT BUILDER HELPERS
    ----------------------
    1.  Macros
         1.  D_CONTIGUOUS_FILTER_BEGIN
         2.  D_CONTIGUOUS_FILTER_END
    2.  Builder application
         1.  d_contiguous_filter_apply_builder
*/

#ifndef DJINTERP_C_CONTAINER_ARRAY_FILTER_H
#define DJINTERP_C_CONTAINER_ARRAY_FILTER_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../djinterp.h"  // framework root
#include "../container.h"    // the D_CFG_CONTAINER_ARRAY_FILTER cascade


//   the gate the header promises. The block above states a zero-overhead
// guarantee - "when D_CFG_CONTAINER_ARRAY_FILTER is 0, this header expands to
// nothing beyond its include guard" - and this #if keeps it: off, which is the
// cascade's default, the header adds nothing but the two includes above, which
// it needs to read the knob; on, it includes dmemory.h and the functional
// module's filter.h, whose chains and results the wrappers below take and
// return.
#if D_CFG_IS_ON(D_CFG_CONTAINER_ARRAY_FILTER)
#include "../../memory/dmemory.h"     // d_memcpy_s, d_memdup
#include "../../functional/filter.h"  // dj_filter_result_type, dj_filter_chain
#include "../container_codes.h"       // dj_container_status_t

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONTIGUOUS FILTER RESULT
//==============================================================================

// 1.1
// dj_contiguous_filter_result
//   struct: result of a contiguous filter operation. Wraps the generic
// dj_filter_result with container-specific metadata. The filtered data is a
// contiguous block owned by this result.
struct dj_contiguous_filter_result
{
    void*                      data;            // filtered elements (owned)
    size_t                     count;           // number of filtered elements
    size_t                     element_size;    // size of each element
    size_t*                    source_indices;  // original indices, or NULL
    enum dj_filter_result_type status;          // operation status
};


//==============================================================================
// 2.  SINGLE-OPERATION FILTER FUNCTIONS
//==============================================================================

// 2.1    Take operations
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Returns a new result containing the first _n elements.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _n             number of elements to take.
 * @return dj_contiguous_filter_result owning a copy of the first min(_n,
 *         _count) elements.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_take_first(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);

// 2.1.2
/**
 * @brief Returns a new result containing the last _n elements.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _n             number of elements to take from the end.
 * @return dj_contiguous_filter_result owning a copy of the last min(_n, _count)
 *         elements.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_take_last(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);

// 2.1.3
/**
 * @brief Returns every _n-th element (indices 0, _n, 2*_n, ...).
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _n             step interval (must be > 0).
 * @return dj_contiguous_filter_result owning a copy of every _n-th element. On
 *         failure, an INVALID error for bad arguments, or a NO_MEMORY error if
 *         the bytes needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_take_nth(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);

// 2.1.4
/**
 * @brief Returns a result containing only the first element.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @return dj_contiguous_filter_result owning a copy of the first element, or
 *         empty if the source is empty.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_head(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);

// 2.1.5
/**
 * @brief Returns a result containing only the last element.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @return dj_contiguous_filter_result owning a copy of the last element, or
 *         empty if the source is empty.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_tail(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);

// 2.2    Skip operations
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Returns all elements except the first _n.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _n             number of elements to skip from the front.
 * @return dj_contiguous_filter_result owning a copy of elements [_n .. _count).
 */
struct dj_contiguous_filter_result
d_contiguous_filter_skip_first(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);

// 2.2.2
/**
 * @brief Returns all elements except the last _n.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _n             number of elements to skip from the end.
 * @return dj_contiguous_filter_result owning a copy of elements [0 .. _count -
 *         _n).
 */
struct dj_contiguous_filter_result
d_contiguous_filter_skip_last(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);

// 2.2.3
/**
 * @brief Returns all elements except the last (Haskell-style init).
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @return dj_contiguous_filter_result owning elements [0 .. _count - 1).
 */
struct dj_contiguous_filter_result
d_contiguous_filter_init(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);

// 2.2.4
/**
 * @brief Returns all elements except the first (Haskell-style tail / rest).
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @return dj_contiguous_filter_result owning elements [1 .. _count).
 */
struct dj_contiguous_filter_result
d_contiguous_filter_rest(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);

// 2.3    Range and slice operations
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Returns elements in the half-open range [_start, _end). Clamps _end to
 *        _count.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _start         start index (inclusive).
 * @param[in] _end           end index (exclusive).
 * @return dj_contiguous_filter_result owning a copy of the selected range.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_range(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _start,
    size_t      _end
);

// 2.3.2
/**
 * @brief Returns elements selected by [_start : _end : _step] semantics. Clamps
 *        _end to _count.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _start         start index (inclusive).
 * @param[in] _end           end index (exclusive).
 * @param[in] _step          step interval (must be > 0).
 * @return dj_contiguous_filter_result owning a copy of the selected elements.
 *         On failure, an INVALID error for bad arguments, or a NO_MEMORY error
 *         if the bytes needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_slice(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _start,
    size_t      _end,
    size_t      _step
);

// 2.4    Predicate-based operations
//------------------------------------------------------------------------------
// 2.4.1
/**
 * @brief Returns all elements for which _test returns true. Performs a two-pass
 *        approach: first counts matching elements, then copies.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements in source.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context passed to the predicate.
 * @return dj_contiguous_filter_result owning a copy of all matching elements.
 *         On failure, an INVALID error for bad arguments, or a NO_MEMORY error
 *         if the bytes needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_where(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 2.4.2
/**
 * @brief Returns all elements for which _test returns false.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements in source.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _test          predicate function; elements that FAIL are
 *                               kept.
 * @param[in,out] _context       opaque context passed to the predicate.
 * @return dj_contiguous_filter_result owning a copy of all non-matching
 *         elements. On failure, an INVALID error for bad arguments, or a
 *         NO_MEMORY error if the bytes needed do not fit in a size_t or
 *         allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_where_not(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 2.5    Index-based operations
//------------------------------------------------------------------------------
// 2.5.1
/**
 * @brief Returns elements at the specified indices. Duplicate indices are
 *        honoured (the same element is copied multiple times). Out-of-bounds
 *        indices are silently skipped.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _indices       array of indices to select.
 * @param[in] _index_count   number of indices.
 * @return dj_contiguous_filter_result owning copies of the selected elements.
 *         On failure, an INVALID error for bad arguments, or a NO_MEMORY error
 *         if the bytes needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_at_indices(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const size_t* _indices,
    size_t        _index_count
);

// 2.6    Transformation operations
//------------------------------------------------------------------------------
// 2.6.1
/**
 * @brief Returns a copy of the data with duplicate elements removed. Preserves
 *        the order of first occurrence. Uses an O(n^2) scan suitable for
 *        moderate data sizes; a sort-based approach can be substituted for
 *        large datasets.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _comparator    three-way comparator for element equality (0 ==
 *                           equal).
 * @return dj_contiguous_filter_result owning a deduplicated copy. On failure,
 *         an INVALID error for bad arguments, or a NO_MEMORY error if the bytes
 *         needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_distinct(
    const void*           _elements,
    size_t                _count,
    size_t                _element_size,
    fn_comparator_context _comparator
);

// 2.6.2
/**
 * @brief Returns a copy of the data with elements in reverse order.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements in source.
 * @param[in] _element_size  size of each element in bytes.
 * @return dj_contiguous_filter_result owning a reversed copy. On failure, an
 *         INVALID error for bad arguments, or a NO_MEMORY error if the bytes
 *         needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_reverse(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);


//==============================================================================
// 3.  IN-PLACE FILTER OPERATIONS
//==============================================================================

// 3.1    In-place predicate filter
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Filters the data in-place, keeping only elements where _test returns
 *        true. Surviving elements are compacted to the front of the buffer.
 *
 * @param[in,out] _elements      mutable source array.
 * @param[in]     _count         number of elements in source.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context passed to the predicate.
 * @return New count of surviving elements.
 */
size_t
d_contiguous_filter_in_place(
    void*        _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 3.1.2
/**
 * @brief Filters the data in-place, keeping only elements where _test returns
 *        false.
 *
 * @param[in,out] _elements      mutable source array.
 * @param[in]     _count         number of elements in source.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _test          predicate function; elements that FAIL are
 *                               kept.
 * @param[in,out] _context       opaque context passed to the predicate.
 * @return New count of surviving elements.
 */
size_t
d_contiguous_filter_in_place_not(
    void*        _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 3.2    In-place positional operations
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Truncates the data in-place to the first _n elements. (No data is
 *        moved; the caller simply uses the returned count.).
 *
 * @param[in,out] _elements      mutable source array (unused but validated).
 * @param[in]     _count         number of elements in source.
 * @param[in]     _element_size  size of each element in bytes (unused but
 *                               present for API consistency).
 * @param[in]     _n             number of elements to keep.
 * @return min(_n, _count).
 */
size_t
d_contiguous_filter_in_place_take_first(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _n
);

// 3.2.2
/**
 * @brief Removes the first _n elements by shifting the remainder to the front.
 *
 * @param[in,out] _elements      mutable source array.
 * @param[in]     _count         number of elements in source.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _n             number of elements to skip.
 * @return New count after shifting (_count - _n, or 0 if _n >= _count).
 */
size_t
d_contiguous_filter_in_place_skip_first(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _n
);

// 3.2.3
/**
 * @brief Removes duplicate elements in-place. Preserves order of first
 *        occurrence.
 *
 * @param[in,out] _elements      mutable source array.
 * @param[in]     _count         number of elements in source.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _comparator    three-way comparator (0 == equal).
 * @return New count of unique elements.
 */
size_t
d_contiguous_filter_in_place_distinct(
    void*                 _elements,
    size_t                _count,
    size_t                _element_size,
    fn_comparator_context _comparator
);


//==============================================================================
// 4.  CHAIN AND COMBINATOR APPLICATION
//==============================================================================

// 4.1    Chain application
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief Sequentially applies each operation in a filter chain, piping the
 *        output of one step as the input of the next.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements.
 * @param[in] _element_size  element size in bytes.
 * @param[in] _chain         chain of operations to apply.
 * @return dj_contiguous_filter_result for the final output.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_apply_chain(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
);

// 4.2    Combinator application
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief Applies multiple filter chains and produces their union (elements that
 *        appear in any chain's output). Deduplication uses the provided
 *        comparator.
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements.
 * @param[in] _element_size  element size in bytes.
 * @param[in] _combo         union combinator containing multiple chains.
 * @param[in] _comparator    comparator for deduplication.
 * @return dj_contiguous_filter_result owning the union of all chain outputs. On
 *         failure, an INVALID error for bad arguments, or a NO_MEMORY error if
 *         the bytes needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_apply_union(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_union* _combo,
    fn_comparator_context         _comparator
);

// 4.2.2
/**
 * @brief Applies multiple filter chains and produces their intersection
 *        (elements that appear in every chain's output).
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements.
 * @param[in] _element_size  element size in bytes.
 * @param[in] _combo         intersection combinator.
 * @param[in] _comparator    comparator for element equality.
 * @return dj_contiguous_filter_result owning the intersection. On failure, an
 *         INVALID error for bad arguments, or a NO_MEMORY error if the bytes
 *         needed do not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_apply_intersection(
    const void*                          _elements,
    size_t                               _count,
    size_t                               _element_size,
    const struct dj_filter_intersection* _combo,
    fn_comparator_context                _comparator
);

// 4.2.3
/**
 * @brief Applies two filter chains (A and B) and returns A - B (elements in A's
 *        output that do not appear in B's output).
 *
 * @param[in] _elements      source array.
 * @param[in] _count         number of elements.
 * @param[in] _element_size  element size in bytes.
 * @param[in] _diff          difference combinator (contains include and exclude
 *                           chains).
 * @param[in] _comparator    comparator for element equality.
 * @return dj_contiguous_filter_result owning A minus B. On failure, an INVALID
 *         error for bad arguments, or a NO_MEMORY error if the bytes needed do
 *         not fit in a size_t or allocation fails.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_apply_difference(
    const void*                        _elements,
    size_t                             _count,
    size_t                             _element_size,
    const struct dj_filter_difference* _diff,
    fn_comparator_context              _comparator
);


//==============================================================================
// 5.  QUERY FUNCTIONS
//==============================================================================

// 5.1    Counting
//------------------------------------------------------------------------------
// 5.1.1
/**
 * @brief Counts the number of elements satisfying a predicate.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  element size in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context.
 * @return Number of elements for which _test returns true.
 */
size_t
d_contiguous_filter_count_where(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 5.2    Existence
//------------------------------------------------------------------------------
// 5.2.1
/**
 * @brief Returns true if at least one element satisfies the predicate.
 *        Short-circuits on first match.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  element size in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context.
 * @return D_CONTAINER_STATUS_OK if an element matches; NO if none does, or
 *         there are no elements; NULL_ARGUMENT if there are elements and
 *         _elements or _test is NULL.
 */
dj_container_status_t
d_contiguous_filter_any_match(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 5.2.2
/**
 * @brief Returns true if every element satisfies the predicate (vacuously true
 *        for empty inputs). Short-circuits on first non-match.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  element size in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context.
 * @return D_CONTAINER_STATUS_OK if every element matches, or there are no
 *         elements; NO if one does not; NULL_ARGUMENT if there are elements and
 *         _elements or _test is NULL.
 */
dj_container_status_t
d_contiguous_filter_all_match(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 5.2.3
/**
 * @brief Returns true if no element satisfies the predicate (vacuously true for
 *        empty inputs). Short-circuits on first match.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  element size in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context.
 * @return D_CONTAINER_STATUS_OK if no element matches, or there are no
 *         elements; NO if one does; NULL_ARGUMENT if there are elements and
 *         _elements or _test is NULL.
 */
dj_container_status_t
d_contiguous_filter_none_match(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 5.3    Search
//------------------------------------------------------------------------------
// 5.3.1
/**
 * @brief Finds the first element of the source array that matches. Does NOT
 *        allocate; *_out points into the original array.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  element size in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context.
 * @param[out]    _out           receives the matching element.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing into _elements at the
 *         first match; NO if no element matches, or there are no elements;
 *         NULL_ARGUMENT if _out is NULL, or there are elements and _elements or
 *         _test is NULL. *_out is NULL unless the status is OK.
 */
dj_container_status_t
d_contiguous_filter_find_first(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context,
    void**       _out
);

// 5.3.2
/**
 * @brief Finds the last element of the source array that matches. Does NOT
 *        allocate; *_out points into the original array.
 *
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  element size in bytes.
 * @param[in]     _test          predicate function.
 * @param[in,out] _context       opaque context.
 * @param[out]    _out           receives the matching element.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing into _elements at the last
 *         match; NO if no element matches, or there are no elements;
 *         NULL_ARGUMENT if _out is NULL, or there are elements and _elements or
 *         _test is NULL. *_out is NULL unless the status is OK.
 */
dj_container_status_t
d_contiguous_filter_find_last(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context,
    void**       _out
);


//==============================================================================
// 6.  RESULT MANAGEMENT
//==============================================================================

// 6.1    Result access
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief Returns the data pointer from a filter result.
 *
 * @param[in]  _result  pointer to the result.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out set to the result's data, NULL when
 *         it has none; NULL_ARGUMENT if _result or _out is NULL.
 */
dj_container_status_t
d_contiguous_filter_result_data(
    const struct dj_contiguous_filter_result* _result,
    void**                                    _out
);

// 6.1.2
/**
 * @brief Returns the element count from a filter result.
 *
 * @param[in] _result  pointer to the result.
 * @return Number of elements, or 0 if _result is NULL.
 */
size_t
d_contiguous_filter_result_count(
    const struct dj_contiguous_filter_result* _result
);

// 6.1.3
/**
 * @brief Returns true if the result status is non-negative (SUCCESS or EMPTY).
 *
 * @param[in] _result  pointer to the result.
 * @return D_CONTAINER_STATUS_OK if the result's status is SUCCESS or EMPTY; NO
 *         if it is an error; NULL_ARGUMENT if _result is NULL.
 */
dj_container_status_t
d_contiguous_filter_result_ok(
    const struct dj_contiguous_filter_result* _result
);

// 6.2    Result ownership transfer
//------------------------------------------------------------------------------
// 6.2.1
/**
 * @brief Transfers ownership of the data buffer to the caller. After this call,
 *        the result's data pointer is set to NULL.
 *
 * @param[in,out] _result     pointer to the result.
 * @param[out]    _out_count  (optional) receives the element count.
 * @param[out]    _out        receives the data.
 * @return D_CONTAINER_STATUS_OK, with *_out set to the data, which the caller
 *         now owns and must free (NULL when the result had none); NULL_ARGUMENT
 *         if _result or _out is NULL. *_out_count, when given, receives the
 *         count, or 0 on failure.
 */
dj_container_status_t
d_contiguous_filter_result_release(
    struct dj_contiguous_filter_result* _result,
    size_t*                             _out_count,
    void**                              _out
);

// 6.3    Result cleanup
//------------------------------------------------------------------------------
// 6.3.1
/**
 * @brief Frees the data buffer and source_indices owned by the result. Safe to
 *        call on NULL or already-freed results.
 *
 * @param[in,out] _result  pointer to the result (may be NULL).
 */
void
d_contiguous_filter_result_free(
    struct dj_contiguous_filter_result* _result
);


//==============================================================================
// 7.  CONVENIENCE MACROS
//==============================================================================

// 7.1
// D_CONTIGUOUS_FILTER_WHERE
//   macro: applies `predicate` to every element of `arr`, deriving the element
// stride from `type` and passing a NULL predicate context.
#define D_CONTIGUOUS_FILTER_WHERE(type,                                        \
                             arr,                                              \
                             count,                                            \
                             predicate)                                        \
    d_contiguous_filter_where((arr),                                           \
                         (count),                                              \
                         sizeof(type),                                         \
                         (predicate),                                          \
                         NULL)

// 7.2
// D_CONTIGUOUS_FILTER_WHERE_CTX
//   macro: as D_CONTIGUOUS_FILTER_WHERE, but forwards `ctx` to the predicate
// so it can carry state without a global.
#define D_CONTIGUOUS_FILTER_WHERE_CTX(type,                                    \
                                 arr,                                          \
                                 count,                                        \
                                 predicate,                                    \
                                 ctx)                                          \
    d_contiguous_filter_where((arr),                                           \
                         (count),                                              \
                         sizeof(type),                                         \
                         (predicate),                                          \
                         (ctx))

// 7.3
// D_CONTIGUOUS_FILTER_FIRST_N
//   macro: takes the leading `n` elements of `arr`, deriving the element
// stride from `type`. A count shorter than `n` yields the whole array.
#define D_CONTIGUOUS_FILTER_FIRST_N(type,                                      \
                               arr,                                            \
                               count,                                          \
                               n)                                              \
    d_contiguous_filter_take_first((arr),                                      \
                              (count),                                         \
                              sizeof(type),                                    \
                              (n))

// 7.4
// D_CONTIGUOUS_FILTER_LAST_N
//   macro: takes the trailing `n` elements of `arr`, deriving the element
// stride from `type`. A count shorter than `n` yields the whole array.
#define D_CONTIGUOUS_FILTER_LAST_N(type,                                       \
                              arr,                                             \
                              count,                                           \
                              n)                                               \
    d_contiguous_filter_take_last((arr),                                       \
                             (count),                                          \
                             sizeof(type),                                     \
                             (n))

// 7.5
// D_CONTIGUOUS_FILTER_RANGE
//   macro: takes the half-open element range [start, end) of `arr`, deriving
// the element stride from `type`.
#define D_CONTIGUOUS_FILTER_RANGE(type,                                        \
                             arr,                                              \
                             count,                                            \
                             start,                                            \
                             end)                                              \
    d_contiguous_filter_range((arr),                                           \
                         (count),                                              \
                         sizeof(type),                                         \
                         (start),                                              \
                         (end))

// 7.6
// D_CONTIGUOUS_FILTER_SLICE
//   macro: takes every `step`-th element of `arr` across [start, end),
// deriving the element stride from `type`.
#define D_CONTIGUOUS_FILTER_SLICE(type,                                        \
                             arr,                                              \
                             count,                                            \
                             start,                                            \
                             end,                                              \
                             step)                                             \
    d_contiguous_filter_slice((arr),                                           \
                         (count),                                              \
                         sizeof(type),                                         \
                         (start),                                              \
                         (end),                                                \
                         (step))

// 7.7
// D_CONTIGUOUS_FILTER_DISTINCT
//   macro: drops duplicate elements of `arr` as judged by the comparator
// `cmp`, deriving the element stride from `type`.
#define D_CONTIGUOUS_FILTER_DISTINCT(type,                                     \
                                arr,                                           \
                                count,                                         \
                                cmp)                                           \
    d_contiguous_filter_distinct((arr),                                        \
                            (count),                                           \
                            sizeof(type),                                      \
                            (cmp))

// 7.8
// D_CONTIGUOUS_FILTER_IN_PLACE
//   macro: compacts `arr` in place, keeping only the elements `predicate`
// accepts. Writes through the caller's storage rather than allocating, so no
// result needs releasing.
#define D_CONTIGUOUS_FILTER_IN_PLACE(type,                                     \
                                arr,                                           \
                                count,                                         \
                                predicate)                                     \
    d_contiguous_filter_in_place((arr),                                        \
                            (count),                                           \
                            sizeof(type),                                      \
                            (predicate),                                       \
                            NULL)


//==============================================================================
// 8.  FLUENT BUILDER HELPERS
//==============================================================================

// 8.1    Macros
//------------------------------------------------------------------------------
// 8.1.1
// D_CONTIGUOUS_FILTER_BEGIN
//   macro: opens a filter chain by allocating a builder; pair it with
// D_CONTIGUOUS_FILTER_END, which consumes the builder.
#define D_CONTIGUOUS_FILTER_BEGIN() d_filter_builder_new()

// 8.1.2
// D_CONTIGUOUS_FILTER_END
//   macro: closes a filter chain, applying the accumulated builder to `arr`
// with the element stride derived from `type`.
#define D_CONTIGUOUS_FILTER_END(builder,                                       \
                           type,                                               \
                           arr,                                                \
                           count)                                              \
    d_contiguous_filter_apply_builder((builder),                               \
                                 (arr),                                        \
                                 (count),                                      \
                                 sizeof(type))

// 8.2    Builder application
//------------------------------------------------------------------------------
// 8.2.1
/**
 * @brief Bridges the fluent builder API to contiguous_filter semantics. Builds
 *        a chain from the builder, applies it, and returns an
 *        contiguous_filter_result. The builder is consumed: it is freed on
 *        every path but a NULL builder.
 *
 * @param[in,out] _builder       the fluent filter builder.
 * @param[in]     _elements      source array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  element size in bytes.
 * @return dj_contiguous_filter_result for the composed operation.
 */
struct dj_contiguous_filter_result
d_contiguous_filter_apply_builder(
    struct dj_filter_builder* _builder,
    const void*               _elements,
    size_t                    _count,
    size_t                    _element_size
);

D_EXTERN_C_END

#endif  // D_CFG_CONTAINER_ARRAY_FILTER


#endif  // DJINTERP_C_CONTAINER_ARRAY_FILTER_H
