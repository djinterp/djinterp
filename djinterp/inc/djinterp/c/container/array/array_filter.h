/*******************************************************************************
* djinterp [c][container]                                         array_filter.h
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
* ZERO-OVERHEAD GUARANTEE:
*   When D_CFG_CONTAINER_ARRAY_FILTER is 0, this header expands to nothing
* beyond its include guard.  No structs, no function declarations, no macros.
*
* DESIGN NOTES:
*   - All functions accept raw (void*, count, element_size) triples so that
*     any contiguous container can use them.
*   - Higher-level typed wrappers are provided as macros that infer
*     element_size from the container struct.
*   - Filter chains and results use the types from filter.h directly;
*     contiguous_filter.h does not duplicate them.
*   - Predicate logic comes from predicate.h via fn_predicate.
*
*
* path:      /inc/djinterp/c/container/array/array_filter.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.19
*                                                            revised: 2026.10.03
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONTIGUOUS FILTER RESULT
    ------------------------
2.  SINGLE-OPERATION FILTER FUNCTIONS
    ---------------------------------
    1.  take operations
    2.  skip operations
    3.  range and slice operations
    4.  predicate-based operations
    5.  index-based operations
    6.  transformation operations
3.  IN-PLACE FILTER OPERATIONS
    --------------------------
    1.  in-place predicate filter
    2.  in-place positional operations
4.  CHAIN AND COMBINATOR APPLICATION
    --------------------------------
    1.  chain application
    2.  combinator application
5.  QUERY FUNCTIONS
    ---------------
    1.  counting
    2.  existence
    3.  search
6.  RESULT MANAGEMENT
    -----------------
    1.  result access
    2.  result ownership transfer
    3.  result cleanup
7.  CONVENIENCE MACROS
    ------------------
8.  FLUENT BUILDER HELPERS
    ----------------------
    1.  builder application
*/

#ifndef DJINTERP_C_CONTAINER_ARRAY_ARRAY_FILTER_H
#define DJINTERP_C_CONTAINER_ARRAY_ARRAY_FILTER_H 1

// djinterp
#include "../../djinterp.h"
#include "../container.h"           // the D_CFG_CONTAINER_ARRAY_FILTER cascade

//   THE GATE THE HEADER PROMISES. The block above states a zero-overhead
// guarantee - "when D_CFG_CONTAINER_ARRAY_FILTER is 0, this header expands
// to nothing beyond its include guard" - and this #if keeps it: off, which
// is the cascade's default, the header adds nothing but the two includes
// above, which it needs to read the knob; on, it includes dmemory.h and the
// functional module's filter.h, whose chains and results the wrappers below
// take and return.
#if D_CFG_IS_ON(D_CFG_CONTAINER_ARRAY_FILTER)
#include "../../memory/dmemory.h"
#include "../../functional/filter.h"
#include "../container_codes.h"  // dj_container_status_t


//==============================================================================
// 1.  CONTIGUOUS FILTER RESULT
//==============================================================================

// dj_contiguous_filter_result
//   struct: result of a contiguous filter operation. Wraps the generic
// dj_filter_result with container-specific metadata. The filtered data is a
// contiguous block owned by this result.
struct dj_contiguous_filter_result
{
    void*                     data;           // filtered elements (owned)
    size_t                    count;          // number of filtered elements
    size_t                    element_size;   // size of each element
    size_t*                   source_indices; // original indices (may be NULL)
    enum dj_filter_result_type status;         // operation status
};


//==============================================================================
// 2.  SINGLE-OPERATION FILTER FUNCTIONS
//==============================================================================

// 2.1    take operations
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_take_first(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);
struct dj_contiguous_filter_result d_contiguous_filter_take_last(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);
struct dj_contiguous_filter_result d_contiguous_filter_take_nth(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);
struct dj_contiguous_filter_result d_contiguous_filter_head(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);
struct dj_contiguous_filter_result d_contiguous_filter_tail(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);

// 2.2    skip operations
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_skip_first(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);
struct dj_contiguous_filter_result d_contiguous_filter_skip_last(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _n
);
struct dj_contiguous_filter_result d_contiguous_filter_init(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);
struct dj_contiguous_filter_result d_contiguous_filter_rest(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);

// 2.3    range and slice operations
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_range(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _start,
    size_t      _end
);
struct dj_contiguous_filter_result d_contiguous_filter_slice(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    size_t      _start,
    size_t      _end,
    size_t      _step
);

// 2.4    predicate-based operations
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_where(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);
struct dj_contiguous_filter_result d_contiguous_filter_where_not(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 2.5    index-based operations
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_at_indices(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const size_t* _indices,
    size_t        _index_count
);

// 2.6    transformation operations
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_distinct(
    const void*            _elements,
    size_t                 _count,
    size_t                 _element_size,
    fn_function_comparator _comparator
);
struct dj_contiguous_filter_result d_contiguous_filter_reverse(
    const void* _elements,
    size_t      _count,
    size_t      _element_size
);


//==============================================================================
// 3.  IN-PLACE FILTER OPERATIONS
//==============================================================================

// 3.1    in-place predicate filter
//------------------------------------------------------------------------------
size_t d_contiguous_filter_in_place(
    void*        _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);
size_t d_contiguous_filter_in_place_not(
    void*        _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 3.2    in-place positional operations
//------------------------------------------------------------------------------
size_t d_contiguous_filter_in_place_take_first(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _n
);
size_t d_contiguous_filter_in_place_skip_first(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _n
);
size_t d_contiguous_filter_in_place_distinct(
    void*                  _elements,
    size_t                 _count,
    size_t                 _element_size,
    fn_function_comparator _comparator
);


//==============================================================================
// 4.  CHAIN AND COMBINATOR APPLICATION
//==============================================================================

// 4.1    chain application
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_apply_chain(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
);

// 4.2    combinator application
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_apply_union(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_union* _combo,
    fn_function_comparator        _comparator
);
struct dj_contiguous_filter_result d_contiguous_filter_apply_intersection(
    const void*                          _elements,
    size_t                               _count,
    size_t                               _element_size,
    const struct dj_filter_intersection* _combo,
    fn_function_comparator               _comparator
);
struct dj_contiguous_filter_result d_contiguous_filter_apply_difference(
    const void*                        _elements,
    size_t                             _count,
    size_t                             _element_size,
    const struct dj_filter_difference* _diff,
    fn_function_comparator             _comparator
);


//==============================================================================
// 5.  QUERY FUNCTIONS
//==============================================================================

// 5.1    counting
//------------------------------------------------------------------------------
size_t d_contiguous_filter_count_where(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 5.2    existence
//------------------------------------------------------------------------------
dj_container_status_t d_contiguous_filter_any_match(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);
dj_container_status_t d_contiguous_filter_all_match(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);
dj_container_status_t d_contiguous_filter_none_match(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context
);

// 5.3    search
//------------------------------------------------------------------------------
dj_container_status_t d_contiguous_filter_find_first(
    const void*  _elements,
    size_t       _count,
    size_t       _element_size,
    fn_predicate _test,
    void*        _context,
    void**       _out
);
dj_container_status_t d_contiguous_filter_find_last(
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

// 6.1    result access
//------------------------------------------------------------------------------
dj_container_status_t d_contiguous_filter_result_data(
    const struct dj_contiguous_filter_result* _result,
    void**                                    _out
);
size_t d_contiguous_filter_result_count(
    const struct dj_contiguous_filter_result* _result
);
dj_container_status_t d_contiguous_filter_result_ok(
    const struct dj_contiguous_filter_result* _result
);

// 6.2    result ownership transfer
//------------------------------------------------------------------------------
dj_container_status_t d_contiguous_filter_result_release(
    struct dj_contiguous_filter_result* _result,
    size_t*                             _out_count,
    void**                              _out
);

// 6.3    result cleanup
//------------------------------------------------------------------------------
void d_contiguous_filter_result_free(
    struct dj_contiguous_filter_result* _result
);


//==============================================================================
// 7.  CONVENIENCE MACROS
//==============================================================================

// D_CONTIGUOUS_FILTER_WHERE
//   macro: applies `predicate` to every element of `arr`, deriving the element
// stride from `type` and passing a NULL predicate context.
#define D_CONTIGUOUS_FILTER_WHERE(type, \
                             arr,       \
                             count,     \
                             predicate) \
    d_contiguous_filter_where((arr),    \
                         (count),       \
                         sizeof(type),  \
                         (predicate),   \
                         NULL)

// D_CONTIGUOUS_FILTER_WHERE_CTX
//   macro: as D_CONTIGUOUS_FILTER_WHERE, but forwards `ctx` to the predicate
// so it can carry state without a global.
#define D_CONTIGUOUS_FILTER_WHERE_CTX(type, \
                                 arr,       \
                                 count,     \
                                 predicate, \
                                 ctx)       \
    d_contiguous_filter_where((arr),        \
                         (count),           \
                         sizeof(type),      \
                         (predicate),       \
                         (ctx))

// D_CONTIGUOUS_FILTER_FIRST_N
//   macro: takes the leading `n` elements of `arr`, deriving the element
// stride from `type`. A count shorter than `n` yields the whole array.
#define D_CONTIGUOUS_FILTER_FIRST_N(type,   \
                               arr,         \
                               count,       \
                               n)           \
    d_contiguous_filter_take_first((arr),   \
                              (count),      \
                              sizeof(type), \
                              (n))

// D_CONTIGUOUS_FILTER_LAST_N
//   macro: takes the trailing `n` elements of `arr`, deriving the element
// stride from `type`. A count shorter than `n` yields the whole array.
#define D_CONTIGUOUS_FILTER_LAST_N(type,   \
                              arr,         \
                              count,       \
                              n)           \
    d_contiguous_filter_take_last((arr),   \
                             (count),      \
                             sizeof(type), \
                             (n))

// D_CONTIGUOUS_FILTER_RANGE
//   macro: takes the half-open element range [start, end) of `arr`, deriving
// the element stride from `type`.
#define D_CONTIGUOUS_FILTER_RANGE(type, \
                             arr,       \
                             count,     \
                             start,     \
                             end)       \
    d_contiguous_filter_range((arr),    \
                         (count),       \
                         sizeof(type),  \
                         (start),       \
                         (end))

// D_CONTIGUOUS_FILTER_SLICE
//   macro: takes every `step`-th element of `arr` across [start, end),
// deriving the element stride from `type`.
#define D_CONTIGUOUS_FILTER_SLICE(type, \
                             arr,       \
                             count,     \
                             start,     \
                             end,       \
                             step)      \
    d_contiguous_filter_slice((arr),    \
                         (count),       \
                         sizeof(type),  \
                         (start),       \
                         (end),         \
                         (step))

// D_CONTIGUOUS_FILTER_DISTINCT
//   macro: drops duplicate elements of `arr` as judged by the comparator
// `cmp`, deriving the element stride from `type`.
#define D_CONTIGUOUS_FILTER_DISTINCT(type, \
                                arr,       \
                                count,     \
                                cmp)       \
    d_contiguous_filter_distinct((arr),    \
                            (count),       \
                            sizeof(type),  \
                            (cmp))

// D_CONTIGUOUS_FILTER_IN_PLACE
//   macro: compacts `arr` in place, keeping only the elements `predicate`
// accepts. Writes through the caller's storage rather than allocating, so no
// result needs releasing.
#define D_CONTIGUOUS_FILTER_IN_PLACE(type, \
                                arr,       \
                                count,     \
                                predicate) \
    d_contiguous_filter_in_place((arr),    \
                            (count),       \
                            sizeof(type),  \
                            (predicate),   \
                            NULL)


//==============================================================================
// 8.  FLUENT BUILDER HELPERS
//==============================================================================

// D_CONTIGUOUS_FILTER_BEGIN
//   macro: opens a filter chain by allocating a builder; pair it with
// D_CONTIGUOUS_FILTER_END, which consumes the builder.
#define D_CONTIGUOUS_FILTER_BEGIN() d_filter_builder_new()

// D_CONTIGUOUS_FILTER_END
//   macro: closes a filter chain, applying the accumulated builder to `arr`
// with the element stride derived from `type`.
#define D_CONTIGUOUS_FILTER_END(builder,         \
                           type,                 \
                           arr,                  \
                           count)                \
    d_contiguous_filter_apply_builder((builder), \
                                 (arr),          \
                                 (count),        \
                                 sizeof(type))

// 8.1    builder application
//------------------------------------------------------------------------------
struct dj_contiguous_filter_result d_contiguous_filter_apply_builder(
    struct dj_filter_builder* _builder,
    const void*               _elements,
    size_t                    _count,
    size_t                    _element_size
);


#endif  // D_CFG_CONTAINER_ARRAY_FILTER


#endif  // DJINTERP_C_CONTAINER_ARRAY_ARRAY_FILTER_H
