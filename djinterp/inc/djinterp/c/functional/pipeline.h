/*******************************************************************************
* djinterp [functional]                                               pipeline.h
*
* Function pipeline for chaining operations in the functional module.
*   Provides a pipeline struct that holds intermediate results and supports
* chainable map, filter, fold, for-each, take, and skip operations. Each
* operation accepts a void* _context parameter (may be NULL) that is
* forwarded to the callback.
*
* HOW TO USE
* ----------
*   Include pipeline.h to chain operations over an array:
* d_functional_pipeline_begin (or _begin_copy) starts a pipeline,
* d_functional_pipeline_map, _filter, _fold, _for_each, _take and _skip each
* give the next stage, and d_functional_pipeline_end hands back the result
* (d_functional_pipeline_free releases a pipeline not ended). An error at any
* stage carries through the rest.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/functional/pipeline.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.09
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PIPELINE
    --------
    1.  Types
         1.  dj_functional_pipeline
    2.  Pipeline creation
         1.  d_functional_pipeline_begin
         2.  d_functional_pipeline_begin_copy
    3.  Pipeline operations (chainable)
         1.  d_functional_pipeline_map
         2.  d_functional_pipeline_filter
         3.  d_functional_pipeline_fold
         4.  d_functional_pipeline_for_each
         5.  d_functional_pipeline_take
         6.  d_functional_pipeline_skip
    4.  Pipeline finalization
         1.  d_functional_pipeline_end
         2.  d_functional_pipeline_free
    5.  Macros
         1.  D_FUNCTIONAL_PIPELINE
         2.  D_FUNCTIONAL_PIPE
*/

#ifndef DJINTERP_C_FUNCTIONAL_PIPELINE_H
#define DJINTERP_C_FUNCTIONAL_PIPELINE_H 1

// std
#include <stdlib.h>  // size_t
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // size_t, bool, fn_transformer


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PIPELINE
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_functional_pipeline
//   struct: holds intermediate results for a function pipeline.
// Operations return a new pipeline struct, allowing chaining. If an error
// occurs at any stage, subsequent operations are no-ops and the error_code
// is propagated through.
struct dj_functional_pipeline
{
    void*  data;           // current data pointer
    size_t element_size;   // size of each element
    size_t count;          // number of elements
    bool   owns_data;      // whether pipeline owns the data
    int    error_code;     // error status (0 = success)
};

// 1.2    Pipeline creation
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Starts a pipeline over a caller's array, as a view: the pipeline reads
 *        the array but does not own it.
 *
 * @param[in] _data          the array; may be NULL only when _count is 0.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size of each element, in bytes.
 * @return the pipeline; its error_code is EINVAL when the array or the size is
 *         missing.
 */
struct dj_functional_pipeline
d_functional_pipeline_begin(
    void*  _data,
    size_t _count,
    size_t _element_size
);

// 1.2.2
/**
 * @brief Starts a pipeline over its own copy of a caller's array.
 *
 * @param[in] _data          the array to copy; may be NULL only when _count is
 *                           0.
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size of each element, in bytes.
 * @return the pipeline, owning its copy; its error_code is EINVAL for a bad
 *         argument or ENOMEM when the copy cannot be made.
 */
struct dj_functional_pipeline
d_functional_pipeline_begin_copy(
    const void* _data,
    size_t      _count,
    size_t      _element_size
);

// 1.3    Pipeline operations (chainable)
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Applies a transformer to every element, writing the results to a new
 *        block the pipeline owns, of the same element size.
 *
 * @param[in] _pipe       the pipeline; one that has failed passes through
 *                        unchanged.
 * @param[in] _transform  the transformer.
 * @param[in] _context    passed to the callback with each element; may be NULL.
 * @return the next pipeline. On failure its error_code is set (EINVAL for a bad
 *         argument, ENOMEM when memory runs out) and every later stage passes
 *         it through.
 */
struct dj_functional_pipeline
d_functional_pipeline_map(
    struct dj_functional_pipeline _pipe,
    fn_transformer                _transform,
    void*                         _context
);

// 1.3.2
/**
 * @brief Keeps the elements a predicate accepts, in order.
 *
 * @note An owned block is compacted in place; a view is copied first, since the
 *       caller's array is not the pipeline's to rearrange.
 *
 * @param[in] _pipe     the pipeline; one that has failed passes through
 *                      unchanged.
 * @param[in] _test     the predicate.
 * @param[in] _context  passed to the callback with each element; may be NULL.
 * @return the next pipeline. On failure its error_code is set (EINVAL for a bad
 *         argument, ENOMEM when memory runs out) and every later stage passes
 *         it through.
 */
struct dj_functional_pipeline
d_functional_pipeline_filter(
    struct dj_functional_pipeline _pipe,
    fn_predicate                  _test,
    void*                         _context
);

// 1.3.3
/**
 * @brief Reduces the pipeline to one owned element of _accumulator_size bytes,
 *        combining the elements in order.
 *
 * @param[in] _pipe              the pipeline; one that has failed passes
 *                               through unchanged.
 * @param[in] _initial           the starting value, _accumulator_size bytes;
 *                               NULL starts from zero.
 * @param[in] _accumulator_size  the size of the accumulator, in bytes.
 * @param[in] _combine           the accumulator, which folds one element into
 *                               the result.
 * @param[in] _context           passed to the callback with each element; may
 *                               be NULL.
 * @return the next pipeline. On failure its error_code is set (EINVAL for a bad
 *         argument, ENOMEM when memory runs out) and every later stage passes
 *         it through.
 */
struct dj_functional_pipeline
d_functional_pipeline_fold(
    struct dj_functional_pipeline _pipe,
    void*                         _initial,
    size_t                        _accumulator_size,
    fn_accumulator                _combine,
    void*                         _context
);

// 1.3.4
/**
 * @brief Calls a consumer on every element, in order, and passes the pipeline
 *        on unchanged.
 *
 * @param[in] _pipe     the pipeline; one that has failed passes through
 *                      unchanged.
 * @param[in] _apply    the consumer.
 * @param[in] _context  passed to the callback with each element; may be NULL.
 * @return the next pipeline. On failure its error_code is set (EINVAL for a bad
 *         argument, ENOMEM when memory runs out) and every later stage passes
 *         it through.
 */
struct dj_functional_pipeline
d_functional_pipeline_for_each(
    struct dj_functional_pipeline _pipe,
    fn_consumer                   _apply,
    void*                         _context
);

// 1.3.5
/**
 * @brief Keeps the first _n elements, or all of them when there are fewer.
 *
 * @param[in] _pipe  the pipeline; one that has failed passes through unchanged.
 * @param[in] _n     the number to keep.
 * @return the next pipeline; a failed one passes through.
 */
struct dj_functional_pipeline
d_functional_pipeline_take(
    struct dj_functional_pipeline _pipe,
    size_t                        _n
);

// 1.3.6
/**
 * @brief Drops the first _n elements, or all of them when there are fewer.
 *
 * @note A view moves its start; an owned block keeps its start, which free
 *       needs, and moves the kept elements down.
 *
 * @param[in] _pipe  the pipeline; one that has failed passes through unchanged.
 * @param[in] _n     the number to drop.
 * @return the next pipeline; a failed one passes through.
 */
struct dj_functional_pipeline
d_functional_pipeline_skip(
    struct dj_functional_pipeline _pipe,
    size_t                        _n
);

// 1.4    Pipeline finalization
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Ends the pipeline and hands the caller its elements in a block of the
 *        caller's own, to release with free().
 *
 * @note An owned block is handed over and a view is copied, so after end the
 *       pipeline must not also be freed. A failed pipeline's own block is
 *       released here.
 *
 * @param[in]  _pipe       the pipeline.
 * @param[out] _out_count  receives the number of elements; may be NULL.
 * @return the block, or NULL for a failed pipeline or an empty result (with a
 *         count of 0): check error_code first to tell them apart.
 */
void*
d_functional_pipeline_end(
    struct dj_functional_pipeline _pipe,
    size_t*                       _out_count
);

// 1.4.2
/**
 * @brief Releases a pipeline that was not ended: its block, if it owns one.
 *
 * @param[in,out] _pipe  the pipeline; NULL does nothing.
 */
void
d_functional_pipeline_free(
    struct dj_functional_pipeline* _pipe
);

// 1.5    Macros
//------------------------------------------------------------------------------
// 1.5.1
// D_FUNCTIONAL_PIPELINE
//   macro: starts a function pipeline.
#define D_FUNCTIONAL_PIPELINE(data, count, size)                               \
    d_functional_pipeline_begin((data), (count), (size))

// 1.5.2
// D_FUNCTIONAL_PIPE
//   macro: applies an operation in a pipeline (alias for readability).
#define D_FUNCTIONAL_PIPE(pipe, op) op(pipe)

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_PIPELINE_H
