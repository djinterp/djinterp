/*******************************************************************************
* djinterp [functional]                                                 filter.c
*
*   The filtering framework filter.h declares: filter operations (take, skip,
* range, slice, where, at indices, distinct, reverse), chains that apply them
* in order, and the union, intersection and difference of their results, over
* arrays of any element size. Predicates and their combinators come from
* predicate.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/functional/filter.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/functional/filter.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, free, realloc, calloc
#include <string.h>  // memset, memcpy, strlen, memmove, memcmp, strcmp, strstr
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"    // d_ckd_add, d_ckd_mul
#include "../../../../inc/djinterp/c/string_fn.h"  // d_strtok_r
#include "../../../../inc/djinterp/c/dio.h"        // d_sscanf_s
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


/**
 * @brief Allocates room for a run of elements, refusing a size that wraps.
 *
 * @param[in] _count         the number of elements.
 * @param[in] _element_size  the size of each, in bytes.
 * @return the allocation, or NULL when _count elements of _element_size
 *         bytes do not fit in a size_t or the allocation fails.
 *
 * Every run this file allocates is a count times a size; a size that wraps
 * would allocate less than the copy that follows writes, so it is refused
 * here, once, and reported as the allocation failure each caller already
 * handles. A run of no elements asks for a byte: malloc may give NULL for a
 * size of 0, which each caller would take for memory refused.
 */
static
void*
d_internal_filter_alloc_n(
    size_t _count,
    size_t _element_size
)
{
    size_t bytes = 0;

    // a size that wraps cannot be allocated
    if (d_ckd_mul(&bytes,
                  _count,
                  _element_size))
    {
        return NULL;
    }

    return malloc((bytes > 0) ? bytes : 1);
}


//==============================================================================
// 1.  FILTER OPERATION CREATION
//==============================================================================

/*
d_filter_take_first
  Creates a filter operation that takes the first n elements.
*/
struct dj_filter_operation*
d_filter_take_first(
    size_t _n
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_TAKE_FIRST;
    op->params.count = _n;

    return op;
}

/*
d_filter_take_last
  Creates a filter operation that takes the last n elements.
*/
struct dj_filter_operation*
d_filter_take_last(
    size_t _n
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_TAKE_LAST;
    op->params.count = _n;

    return op;
}

/*
d_filter_take_nth
  Creates a filter operation that takes every nth element.
*/
struct dj_filter_operation*
d_filter_take_nth(
    size_t _n
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type        = D_FILTER_OP_TAKE_NTH;
    op->params.step = (_n == 0) ? 1 : _n;

    return op;
}

/*
d_filter_head
  Creates a filter operation that takes only the first element.

Parameter(s):
  (none)
Return:
  A dj_filter_operation configured for head behavior.
*/
struct dj_filter_operation*
d_filter_head(void)
{
    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_HEAD;
    op->params.count = 1;

    return op;
}

/*
d_filter_tail
  Creates a filter operation that takes only the last element.

Parameter(s):
  (none)
Return:
  A dj_filter_operation configured for tail behavior.
*/
struct dj_filter_operation*
d_filter_tail(void)
{
    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_TAIL;
    op->params.count = 1;

    return op;
}

/*
d_filter_skip_first
  Creates a filter operation that skips the first n elements.
*/
struct dj_filter_operation*
d_filter_skip_first(
    size_t _n
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_SKIP_FIRST;
    op->params.count = _n;

    return op;
}

/*
d_filter_skip_last
  Creates a filter operation that skips the last n elements.
*/
struct dj_filter_operation*
d_filter_skip_last(
    size_t _n
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_SKIP_LAST;
    op->params.count = _n;

    return op;
}

/*
d_filter_init
  Creates a filter operation that takes all elements except the last.

Parameter(s):
  (none)
Return:
  A dj_filter_operation configured for init behavior.
*/
struct dj_filter_operation*
d_filter_init(void)
{
    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type = D_FILTER_OP_INIT;

    return op;
}

/*
d_filter_rest
  Creates a filter operation that takes all elements except the first.

Parameter(s):
  (none)
Return:
  A dj_filter_operation configured for rest behavior.
*/
struct dj_filter_operation*
d_filter_rest(void)
{
    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type = D_FILTER_OP_REST;

    return op;
}

/*
d_filter_range
  Creates a filter operation that selects elements in the range [_start, _end).
*/
struct dj_filter_operation*
d_filter_range(
    size_t _start,
    size_t _end
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_RANGE;
    op->params.start = _start;
    op->params.end   = _end;

    return op;
}

/*
d_filter_slice
  Creates a filter operation that selects elements in a slice
[_start:_end:_step].
*/
struct dj_filter_operation*
d_filter_slice(
    size_t _start,
    size_t _end,
    size_t _step
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_SLICE;
    op->params.start = _start;
    op->params.end   = _end;
    op->params.step  = (_step == 0) ? 1 : _step;

    return op;
}

/*
d_filter_where
  Creates a filter operation that selects elements matching a predicate.
*/
struct dj_filter_operation*
d_filter_where(
    fn_predicate _test
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type           = D_FILTER_OP_WHERE;
    op->params.test    = _test;
    op->params.context = NULL;

    return op;
}

/*
d_filter_where_context
  Creates a filter operation that selects elements matching a predicate with a
context parameter.
*/
struct dj_filter_operation*
d_filter_where_context(
    fn_predicate _test,
    void*        _context
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type           = D_FILTER_OP_WHERE;
    op->params.test    = _test;
    op->params.context = _context;

    return op;
}

/*
d_filter_where_not
  Creates a filter operation that selects elements not matching a predicate.
*/
struct dj_filter_operation*
d_filter_where_not(
    fn_predicate _test
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type           = D_FILTER_OP_WHERE_NOT;
    op->params.test    = _test;
    op->params.context = NULL;

    return op;
}

/*
d_filter_where_not_context
  Creates a filter operation that selects elements not matching a predicate,
with a context parameter.
*/
struct dj_filter_operation*
d_filter_where_not_context(
    fn_predicate _test,
    void*        _context
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type           = D_FILTER_OP_WHERE_NOT;
    op->params.test    = _test;
    op->params.context = _context;

    return op;
}

/*
d_filter_at
  Creates a filter operation that selects a single element by index.
*/
struct dj_filter_operation*
d_filter_at(
    size_t _index
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type         = D_FILTER_OP_INDICES;
    op->params.start = _index;
    op->params.count = 1;

    return op;
}

/*
d_filter_at_indices
  Creates a filter operation that selects elements at specific indices. Copies
the indices array.
*/
struct dj_filter_operation*
d_filter_at_indices(
    const size_t* _indices,
    size_t        _count
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type                = D_FILTER_OP_INDICES;
    op->params.indices      = NULL;
    op->params.indices_count = _count;

    if ( (_indices) &&
         (_count > 0) )
    {
        size_t bytes = 0;

        //   a size that wraps cannot be allocated; an operation that kept
        // its count without its indices would be read past NULL, so either
        // failure frees it
        op->params.indices = (d_ckd_mul(&bytes,
                                        _count,
                                        sizeof(size_t)))
                                 ? NULL
                                 : malloc(bytes);

        if (!op->params.indices)
        {
            free(op);

            return NULL;
        }

        memcpy(op->params.indices,
               _indices,
               bytes);
    }

    return op;
}

/*
d_filter_distinct
  Creates a filter operation that removes duplicate elements using a comparator.
*/
struct dj_filter_operation*
d_filter_distinct(
    fn_comparator_context _comparator
)
{

    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    // ensure that memory allocation was successful
    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));

    op->type              = D_FILTER_OP_DISTINCT;
    op->params.comparator = _comparator;

    return op;
}

/*
d_filter_reverse
  Creates a filter operation that reverses element order.

Parameter(s):
  (none)
Return:
  A dj_filter_operation configured for reversal.
*/
struct dj_filter_operation*
d_filter_reverse(void)
{
    struct dj_filter_operation* op = malloc(sizeof(struct dj_filter_operation));

    if (!op)
    {
        return NULL;
    }

    memset(op,
           0,
           sizeof(*op));
    op->type = D_FILTER_OP_REVERSE;

    return op;
}

/*
d_filter_operation_free
  Frees resources owned by a filter operation.
*/
void
d_filter_operation_free(
    struct dj_filter_operation* _op
)
{
    if (!_op)
    {
        return;
    }

    if (_op->name)
    {
        free(_op->name);
        _op->name = NULL;
    }

    if (_op->params.indices)
    {
        free(_op->params.indices);
        _op->params.indices = NULL;
    }

    return;
}


//==============================================================================
// 2.  FILTER CHAIN MANAGEMENT
//==============================================================================

/**
 * @brief Copies an operation with what it owns, its name and its indices, so
 *        that the copy and the original are each freed on their own.
 *
 * @param[out] _copy  receives the copy; on a failure it owns nothing.
 * @param[in]  _op    the operation to copy.
 * @return `true` if it was copied, or `false` if an allocation failed.
 */
static
bool
d_internal_filter_operation_copy(
    struct dj_filter_operation*       _copy,
    const struct dj_filter_operation* _op
)
{
    memcpy(_copy,
           _op,
           sizeof(*_copy));
    _copy->name           = NULL;
    _copy->params.indices = NULL;

    if ( (_op->params.indices) &&
         (_op->params.indices_count > 0) )
    {
        _copy->params.indices =
            d_internal_filter_alloc_n(_op->params.indices_count,
                                      sizeof(size_t));

        if (!_copy->params.indices)
        {
            return false;
        }

        memcpy(_copy->params.indices,
               _op->params.indices,
               _op->params.indices_count * sizeof(size_t));
    }

    if (_op->name)
    {
        const size_t bytes = strlen(_op->name) + 1;

        _copy->name = malloc(bytes);

        if (!_copy->name)
        {
            d_filter_operation_free(_copy);

            return false;
        }

        memcpy(_copy->name,
               _op->name,
               bytes);
    }

    return true;
}

/**
 * @brief Adds a copy of an operation to a chain, with what it owns.
 *
 * @param[in,out] _chain  the chain to add to.
 * @param[in]     _op     the operation, which stays its owner's.
 * @return `true` if it was added, or `false` if an allocation failed.
 */
static
bool
d_internal_filter_chain_add_copy(
    struct dj_filter_chain*           _chain,
    const struct dj_filter_operation* _op
)
{
    struct dj_filter_operation copy;  // filled before it is read

    if (!d_internal_filter_operation_copy(&copy,
                                          _op))
    {
        return false;
    }

    if (!d_filter_chain_add(_chain,
                            &copy))
    {
        d_filter_operation_free(&copy);

        return false;
    }

    return true;
}

/**
 * @brief Adds a copy of each of a chain's operations to a chain, which is left
 *        as it was when one of them cannot be had.
 *
 * @param[in,out] _chain   the chain to add to.
 * @param[in]     _source  the chain whose operations are copied; it may be
 *                         _chain itself.
 * @return `true` if every operation was added.
 */
static
bool
d_internal_filter_chain_add_copies(
    struct dj_filter_chain*       _chain,
    const struct dj_filter_chain* _source
)
{
    const size_t before = _chain->count;
    const size_t count  = _source->count;  // it grows where it is _chain's
    bool         added  = true;

    for (size_t i = 0;
         ( (added) &&
           (i < count) );
         i++)
    {
        added = d_internal_filter_chain_add_copy(_chain,
                                                 &_source->operations[i]);
    }

    // some of the operations would be another filter
    while ( (!added) &&
            (_chain->count > before) )
    {
        (void)d_filter_chain_remove(_chain,
                                    _chain->count - 1);
    }

    return added;
}

/*
d_filter_chain_new
  Creates a new empty filter chain.

Parameter(s):
  (none)
Return:
  A pointer to a newly allocated dj_filter_chain, or NULL if allocation
fails.
*/
struct dj_filter_chain*
d_filter_chain_new(void)
{
    struct dj_filter_chain* chain = malloc(sizeof(struct dj_filter_chain));

    if (!chain)
    {
        return NULL;
    }

    chain->operations      = NULL;
    chain->count           = 0;
    chain->capacity        = 0;
    chain->owns_operations = true;

    return chain;
}

/*
d_filter_chain_new_with_capacity
  Creates a new filter chain with a pre-allocated capacity.
*/
struct dj_filter_chain*
d_filter_chain_new_with_capacity(
    size_t _capacity
)
{

    struct dj_filter_chain* chain = malloc(sizeof(struct dj_filter_chain));

    if (!chain)
    {
        return NULL;
    }

    chain->operations      = NULL;
    chain->count           = 0;
    chain->capacity        = 0;
    chain->owns_operations = true;

    if (_capacity > 0)
    {
        size_t bytes = 0;

        // a size that wraps cannot be allocated: it fails as an allocation does
        chain->operations = (d_ckd_mul(&bytes,
                                       _capacity,
                                       sizeof(struct dj_filter_operation)))
                                ? NULL
                                : malloc(bytes);

        if (!chain->operations)
        {
            free(chain);

            return NULL;
        }

        chain->capacity = _capacity;
    }

    return chain;
}

/*
d_filter_chain_clone
  Creates a deep copy of a filter chain: names and indices are copied too, so
the two are freed each on its own.
*/
struct dj_filter_chain*
d_filter_chain_clone(
    const struct dj_filter_chain* _chain
)
{

    if (!_chain)
    {
        return NULL;
    }

    struct dj_filter_chain* clone =
        d_filter_chain_new_with_capacity(_chain->capacity);

    if (!clone)
    {
        return NULL;
    }

    if (!d_internal_filter_chain_add_copies(clone,
                                            _chain))
    {
        d_filter_chain_free(clone);

        return NULL;
    }

    return clone;
}

/*
d_filter_chain_add
  Adds a filter operation to the end of a chain, growing capacity as needed.
*/
bool
d_filter_chain_add(
    struct dj_filter_chain*           _chain,
    const struct dj_filter_operation* _op
)
{
    if ( (!_chain) ||
         (!_op) )
    {
        return false;
    }

    size_t new_capacity = 0;

    // grow capacity if needed
    if (_chain->count >= _chain->capacity)
    {
        new_capacity = 4;

        size_t bytes = 0;

        // a doubled capacity or a size that wraps would shrink the chain
        if ( ( (_chain->capacity != 0) &&
               (d_ckd_mul(&new_capacity,
                          _chain->capacity,
                          2)) ) ||
             (d_ckd_mul(&bytes,
                        new_capacity,
                        sizeof(struct dj_filter_operation))) )
        {
            return false;
        }

        struct dj_filter_operation* new_ops =
            (struct dj_filter_operation*)realloc(_chain->operations,
                                                 bytes);

        if (!new_ops)
        {
            return false;
        }

        _chain->operations = new_ops;
        _chain->capacity   = new_capacity;
    }

    memcpy(&_chain->operations[_chain->count],
           _op,
           sizeof(*_op));
    _chain->count++;

    return true;
}

/**
 * @brief Adds an operation a constructor just made, and frees its shell either
 *        way: after a successful add the chain holds its contents
 *        (d_filter_chain_add's note); after a failed one they are freed here.
 *
 * @note A NULL operation (its allocation failed) adds nothing.
 *
 * @param[in,out] _chain  the chain to add to.
 * @param[in,out] _op     the operation a constructor just made; NULL (its
 *                        allocation failed) adds nothing. Its shell is freed
 *                        either way.
 * @return `true` if the operation was added.
 */
static
bool
d_internal_filter_chain_adopt(
    struct dj_filter_chain*     _chain,
    struct dj_filter_operation* _op
)
{

    bool added = d_filter_chain_add(_chain,
                                    _op);

    if (!added)
    {
        d_filter_operation_free(_op);
    }

    free(_op);

    return added;
}

/*
d_filter_chain_add_take_first
  Convenience function to add a take-first operation to a chain.
*/
bool
d_filter_chain_add_take_first(
    struct dj_filter_chain* _chain,
    size_t                  _n
)
{
    return d_internal_filter_chain_adopt(_chain,
                                         d_filter_take_first(_n));
}

/*
d_filter_chain_add_take_last
  Convenience function to add a take-last operation to a chain.
*/
bool
d_filter_chain_add_take_last(
    struct dj_filter_chain* _chain,
    size_t                  _n
)
{
    return d_internal_filter_chain_adopt(_chain,
                                         d_filter_take_last(_n));
}

/*
d_filter_chain_add_skip_first
  Convenience function to add a skip-first operation to a chain.
*/
bool
d_filter_chain_add_skip_first(
    struct dj_filter_chain* _chain,
    size_t                  _n
)
{
    return d_internal_filter_chain_adopt(_chain,
                                         d_filter_skip_first(_n));
}

/*
d_filter_chain_add_skip_last
  Convenience function to add a skip-last operation to a chain.
*/
bool
d_filter_chain_add_skip_last(
    struct dj_filter_chain* _chain,
    size_t                  _n
)
{
    return d_internal_filter_chain_adopt(_chain,
                                         d_filter_skip_last(_n));
}

/*
d_filter_chain_add_range
  Convenience function to add a range operation to a chain.
*/
bool
d_filter_chain_add_range(
    struct dj_filter_chain* _chain,
    size_t                  _start,
    size_t                  _end
)
{
    return d_internal_filter_chain_adopt(_chain,
                                         d_filter_range(_start,
                                                        _end));
}

/*
d_filter_chain_add_where
  Convenience function to add a where (predicate) operation to a chain.
*/
bool
d_filter_chain_add_where(
    struct dj_filter_chain* _chain,
    fn_predicate            _test
)
{
    return d_internal_filter_chain_adopt(_chain,
                                         d_filter_where(_test));
}

/*
d_filter_chain_add_where_context
  Convenience function to add a context-predicate operation to a chain.
*/
bool
d_filter_chain_add_where_context(
    struct dj_filter_chain* _chain,
    fn_predicate            _test,
    void*                   _context
)
{
    return d_internal_filter_chain_adopt(_chain,
                                         d_filter_where_context(_test,
                                                                _context));
}

/*
d_filter_chain_concat
  Creates a new chain by concatenating two chains.
*/
struct dj_filter_chain*
d_filter_chain_concat(
    const struct dj_filter_chain* _first,
    const struct dj_filter_chain* _second
)
{
    if ( (!_first) ||
         (!_second) )
    {
        return NULL;
    }

    size_t total = 0;

    // a sum that wraps cannot be allocated
    if (d_ckd_add(&total,
                  _first->count,
                  _second->count))
    {
        return NULL;
    }

    struct dj_filter_chain* result = d_filter_chain_new_with_capacity(total);

    if (!result)
    {
        return NULL;
    }

    if ( (!d_internal_filter_chain_add_copies(result,
                                              _first)) ||
         (!d_internal_filter_chain_add_copies(result,
                                              _second)) )
    {
        d_filter_chain_free(result);

        return NULL;
    }

    return result;
}

/*
d_filter_chain_append
  Appends all operations from a source chain to a destination chain.
*/
bool
d_filter_chain_append(
    struct dj_filter_chain*       _dest,
    const struct dj_filter_chain* _source
)
{
    if ( (!_dest) ||
         (!_source) )
    {
        return false;
    }

    return d_internal_filter_chain_add_copies(_dest,
                                              _source);
}

/*
d_filter_chain_insert
  Inserts a filter operation at a specific index in the chain.
*/
bool
d_filter_chain_insert(
    struct dj_filter_chain*           _chain,
    size_t                            _index,
    const struct dj_filter_operation* _op
)
{
    if ( (!_chain)  ||
         (!_op)     ||
         (_index > _chain->count) )
    {
        return false;
    }

    size_t new_capacity = 0;

    // grow capacity if needed
    if (_chain->count >= _chain->capacity)
    {
        new_capacity = 4;

        size_t bytes = 0;

        // a doubled capacity or a size that wraps would shrink the chain
        if ( ( (_chain->capacity != 0) &&
               (d_ckd_mul(&new_capacity,
                          _chain->capacity,
                          2)) ) ||
             (d_ckd_mul(&bytes,
                        new_capacity,
                        sizeof(struct dj_filter_operation))) )
        {
            return false;
        }

        struct dj_filter_operation* new_ops =
            (struct dj_filter_operation*)realloc(_chain->operations,
                                                 bytes);

        if (!new_ops)
        {
            return false;
        }

        _chain->operations = new_ops;
        _chain->capacity   = new_capacity;
    }

    // shift elements to make room
    if (_index < _chain->count)
    {
        memmove(&_chain->operations[_index + 1],
                &_chain->operations[_index],
                (_chain->count - _index)
                * sizeof(struct dj_filter_operation));
    }

    memcpy(&_chain->operations[_index],
           _op,
           sizeof(*_op));
    _chain->count++;

    return true;
}

/*
d_filter_chain_remove
  Removes a filter operation at a specific index from the chain.
*/
bool
d_filter_chain_remove(
    struct dj_filter_chain* _chain,
    size_t                  _index
)
{
    if ( (!_chain) ||
         (_index >= _chain->count) )
    {
        return false;
    }

    d_filter_operation_free(&_chain->operations[_index]);

    if (_index < _chain->count - 1)
    {
        memmove(&_chain->operations[_index],
                &_chain->operations[_index + 1],
                (_chain->count - _index - 1)
                * sizeof(struct dj_filter_operation));
    }

    _chain->count--;

    return true;
}

/*
d_filter_chain_clear
  Removes all operations from a chain without freeing the chain itself.
*/
void
d_filter_chain_clear(
    struct dj_filter_chain* _chain
)
{
    if (!_chain)
    {
        return;
    }

    for (size_t i = 0; i < _chain->count; i++)
    {
        d_filter_operation_free(&_chain->operations[i]);
    }

    _chain->count = 0;

    return;
}

/*
d_filter_chain_length
  Returns the number of operations in a chain.
*/
size_t
d_filter_chain_length(
    const struct dj_filter_chain* _chain
)
{
    if (!_chain)
    {
        return 0;
    }

    return _chain->count;
}

/*
d_filter_chain_is_empty
  Tests whether a chain has no operations.
*/
bool
d_filter_chain_is_empty(
    const struct dj_filter_chain* _chain
)
{
    if (!_chain)
    {
        return true;
    }

    return (_chain->count == 0);
}

/*
d_filter_chain_free
  Frees a filter chain and all owned operations.
*/
void
d_filter_chain_free(
    struct dj_filter_chain* _chain
)
{
    if (!_chain)
    {
        return;
    }

    if (_chain->operations)
    {
        for (size_t i = 0; i < _chain->count; i++)
        {
            d_filter_operation_free(&_chain->operations[i]);
        }

        free(_chain->operations);
    }

    free(_chain);

    return;
}


//==============================================================================
// 3.  FILTER APPLICATION ENGINE
//==============================================================================

/**
 * @brief An empty result: a block of one element, so that a caller tells it
 *        from failure by its pointer, and a count of 0.
 *
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     receives 0.
 * @return The block, or NULL if it cannot be allocated.
 */
static
void*
d_internal_filter_empty(
    size_t  _element_size,
    size_t* _out_count
)
{
    *_out_count = 0;

    return malloc(_element_size);
}

/**
 * @brief Copies the _n elements of _input from index _start on, which the
 *        caller has bounded by the input's count.
 *
 * @param[in]  _input         the source array.
 * @param[in]  _start         the first element copied.
 * @param[in]  _n             the number of elements copied.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     receives _n on success.
 * @return The copy, or NULL if its size does not fit in a size_t or it cannot
 *         be allocated.
 */
static
void*
d_internal_filter_span(
    const void* _input,
    size_t      _start,
    size_t      _n,
    size_t      _element_size,
    size_t*     _out_count
)
{

    void* output = d_internal_filter_alloc_n(_n,
                                             _element_size);

    if (output)
    {
        memcpy(output,
               (const char*)_input + (_start * _element_size),
               _n * _element_size);
        *_out_count = _n;
    }

    return output;
}

/**
 * @brief Copies the elements of _input at _start, _start + _step, ... before
 *        _end. They are counted and walked by their number, so a step near
 *        SIZE_MAX can wrap neither the count nor the index; a step of 0 is 1,
 *        as d_filter_slice makes it.
 *
 * @param[in]  _input         the source array.
 * @param[in]  _start         the first index.
 * @param[in]  _end           the exclusive end, which the caller has clamped to
 *                            the input's count.
 * @param[in]  _step          the distance between the indices copied.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     receives the number copied, on success.
 * @return The copy, or NULL if its size does not fit in a size_t or it cannot
 *         be allocated.
 */
static
void*
d_internal_filter_stride(
    const void* _input,
    size_t      _start,
    size_t      _end,
    size_t      _step,
    size_t      _element_size,
    size_t*     _out_count
)
{
    if (_step == 0)
    {
        _step = 1;
    }

    size_t count = (_start < _end) ? (((_end - _start - 1) / _step) + 1) : 0;
    void* output = d_internal_filter_alloc_n(count,
                                             _element_size);

    if (!output)
    {
        return NULL;
    }

    for (size_t k = 0; k < count; k++)
    {
        memcpy((char*)output + (k * _element_size),
               (const char*)_input
               + ((_start + (k * _step)) * _element_size),
               _element_size);
    }

    *_out_count = count;

    return output;
}

/**
 * @brief Copies the elements of _input that _op's predicate accepts, or, for
 *        D_FILTER_OP_WHERE_NOT, rejects.
 *
 * @param[in]  _op            a WHERE or WHERE_NOT operation.
 * @param[in]  _input         the source array.
 * @param[in]  _count         the number of elements in the input.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     receives the number copied, on success.
 * @return The copy, or NULL if the operation has no predicate, or room for
 *         _count elements does not fit in a size_t or cannot be allocated.
 */
static
void*
d_internal_filter_where(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size,
    size_t*                           _out_count
)
{
    const char* in_bytes = (const char*)_input;

    if (!_op->params.test)
    {
        return NULL;
    }

    char* out_bytes = (char*)d_internal_filter_alloc_n(_count,
                                                       _element_size);

    if (!out_bytes)
    {
        return NULL;
    }

    size_t kept = 0;

    for (size_t i = 0; i < _count; i++)
    {
        const void* element = in_bytes + (i * _element_size);

        bool matches = _op->params.test(element,
                                        _op->params.context);

        if (_op->type == D_FILTER_OP_WHERE_NOT)
        {
            matches = !matches;
        }

        if (matches)
        {
            memcpy(out_bytes + (kept * _element_size),
                   element,
                   _element_size);
            kept++;
        }
    }

    *_out_count = kept;

    return out_bytes;
}

/**
 * @brief Copies the elements of _input at _op's indices: the one index
 *        d_filter_at records in params.start, or d_filter_at_indices' list. An
 *        index past the input is skipped.
 *
 * @param[in]  _op            an INDICES operation.
 * @param[in]  _input         the source array.
 * @param[in]  _count         the number of elements in the input.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     receives the number copied, on success.
 * @return The copy, or NULL if its size does not fit in a size_t or it cannot
 *         be allocated.
 */
static
void*
d_internal_filter_indices(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size,
    size_t*                           _out_count
)
{
    const char* in_bytes = (const char*)_input;

    // a single index (from d_filter_at)
    if ( (_op->params.indices == NULL) &&
         (_op->params.count == 1) )
    {
        if (_op->params.start >= _count)
        {
            return d_internal_filter_empty(_element_size,
                                           _out_count);
        }

        return d_internal_filter_span(_input,
                                      _op->params.start,
                                      1,
                                      _element_size,
                                      _out_count);
    }

    // a list of indices (from d_filter_at_indices)
    if ( (!_op->params.indices) ||
         (_op->params.indices_count == 0) )
    {
        return d_internal_filter_empty(_element_size,
                                       _out_count);
    }

    char* out_bytes =
        (char*)d_internal_filter_alloc_n(_op->params.indices_count,
                                         _element_size);

    if (!out_bytes)
    {
        return NULL;
    }

    size_t kept = 0;

    for (size_t i = 0; i < _op->params.indices_count; i++)
    {
        size_t idx = _op->params.indices[i];

        if (idx < _count)
        {
            memcpy(out_bytes + (kept * _element_size),
                   in_bytes + (idx * _element_size),
                   _element_size);
            kept++;
        }
    }

    *_out_count = kept;

    return out_bytes;
}

/**
 * @brief Copies _input in reverse order.
 *
 * @param[in]  _input         the source array.
 * @param[in]  _count         the number of elements in the input.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     receives _count on success.
 * @return The copy, or NULL if its size does not fit in a size_t or it cannot
 *         be allocated.
 */
static
void*
d_internal_filter_reverse(
    const void* _input,
    size_t      _count,
    size_t      _element_size,
    size_t*     _out_count
)
{
    const char* in_bytes = (const char*)_input;

    char* out_bytes = (char*)d_internal_filter_alloc_n(_count,
                                                       _element_size);

    if (!out_bytes)
    {
        return NULL;
    }

    for (size_t i = 0; i < _count; i++)
    {
        memcpy(out_bytes + (i * _element_size),
               in_bytes + ((_count - 1 - i) * _element_size),
               _element_size);
    }

    *_out_count = _count;

    return out_bytes;
}

/**
 * @brief Copies the elements of _input that no earlier element equals, by _op's
 *        comparator.
 *
 * @param[in]  _op            a DISTINCT operation.
 * @param[in]  _input         the source array.
 * @param[in]  _count         the number of elements in the input.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     receives the number copied, on success.
 * @return The copy, or NULL if the operation has no comparator, or room for
 *         _count elements does not fit in a size_t or cannot be allocated.
 */
static
void*
d_internal_filter_distinct(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size,
    size_t*                           _out_count
)
{
    const char* in_bytes = (const char*)_input;
    size_t      j        = 0;

    if (!_op->params.comparator)
    {
        return NULL;
    }

    char* out_bytes = (char*)d_internal_filter_alloc_n(_count,
                                                       _element_size);

    if (!out_bytes)
    {
        return NULL;
    }

    size_t kept = 0;

    for (size_t i = 0; i < _count; i++)
    {
        const void* element = in_bytes + (i * _element_size);

        // a match among the kept elements makes it a duplicate
        for (j = 0; j < kept; j++)
        {
            if (_op->params.comparator(element,
                                       out_bytes + (j * _element_size),
                                       _op->params.context) == 0)
            {
                break;
            }
        }

        if (j == kept)
        {
            memcpy(out_bytes + (kept * _element_size),
                   element,
                   _element_size);
            kept++;
        }
    }

    *_out_count = kept;

    return out_bytes;
}

/**
 * @brief Applies an operation that keeps or drops elements at an end:
 *        take first or last, head, tail, skip first or last, rest and init.
 *
 * @param[in]  _op            the operation; not NULL.
 * @param[in]  _input         the source array; not NULL.
 * @param[in]  _count         the number of elements in the input.
 * @param[in]  _element_size  the size in bytes of each element; not 0.
 * @param[out] _out_count     receives the result count; not NULL.
 * @return the result, as d_internal_filter_apply_operation gives it.
 */
static
void*
d_internal_filter_ends(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size,
    size_t*                           _out_count
)
{
    size_t n = 0;

    switch (_op->type)
    {
        case D_FILTER_OP_TAKE_FIRST:
        case D_FILTER_OP_HEAD:
            n = (_op->params.count < _count) ? _op->params.count : _count;

            return d_internal_filter_span(_input,
                                          0,
                                          n,
                                          _element_size,
                                          _out_count);

        case D_FILTER_OP_TAKE_LAST:
        case D_FILTER_OP_TAIL:
            n = (_op->params.count < _count) ? _op->params.count : _count;

            return d_internal_filter_span(_input,
                                          _count - n,
                                          n,
                                          _element_size,
                                          _out_count);

        case D_FILTER_OP_SKIP_FIRST:
        case D_FILTER_OP_REST:
            n = (_op->type == D_FILTER_OP_REST) ? 1 : _op->params.count;

            return (n >= _count)
                       ? d_internal_filter_empty(_element_size,
                                                 _out_count)
                       : d_internal_filter_span(_input,
                                                n,
                                                _count - n,
                                                _element_size,
                                                _out_count);

        case D_FILTER_OP_SKIP_LAST:
        case D_FILTER_OP_INIT:
            n = (_op->type == D_FILTER_OP_INIT) ? 1 : _op->params.count;

            return (n >= _count)
                       ? d_internal_filter_empty(_element_size,
                                                 _out_count)
                       : d_internal_filter_span(_input,
                                                0,
                                                _count - n,
                                                _element_size,
                                                _out_count);

        default:

            return NULL;
    }
}

/**
 * @brief Applies an operation that keeps a window of positions: take every
 *        nth, range and slice.
 *
 * @param[in]  _op            the operation; not NULL.
 * @param[in]  _input         the source array; not NULL.
 * @param[in]  _count         the number of elements in the input.
 * @param[in]  _element_size  the size in bytes of each element; not 0.
 * @param[out] _out_count     receives the result count; not NULL.
 * @return the result, as d_internal_filter_apply_operation gives it.
 */
static
void*
d_internal_filter_window(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size,
    size_t*                           _out_count
)
{
    size_t end = 0;

    switch (_op->type)
    {
        case D_FILTER_OP_TAKE_NTH:
            return d_internal_filter_stride(_input,
                                            0,
                                            _count,
                                            _op->params.step,
                                            _element_size,
                                            _out_count);

        case D_FILTER_OP_RANGE:
        case D_FILTER_OP_SLICE:
            end = (_op->params.end < _count) ? _op->params.end : _count;

            if (_op->params.start >= _count)
            {
                return d_internal_filter_empty(_element_size,
                                               _out_count);
            }

            // a range is a slice of step 1, empty where it starts at its end
            if (_op->type == D_FILTER_OP_SLICE)
            {
                return d_internal_filter_stride(_input,
                                                _op->params.start,
                                                end,
                                                _op->params.step,
                                                _element_size,
                                                _out_count);
            }

            return (_op->params.start >= end)
                       ? d_internal_filter_empty(_element_size,
                                                 _out_count)
                       : d_internal_filter_span(_input,
                                                _op->params.start,
                                                end - _op->params.start,
                                                _element_size,
                                                _out_count);

        default:

            return NULL;
    }
}

/**
 * @brief Internal implementation for applying a single filter operation to an
 *        input array. Handles all operation types, each through one of the
 *        helpers above. Allocates and returns a new array containing the
 *        result.
 *
 * @param[in]  _op            the filter operation to apply.
 * @param[in]  _input         the source array.
 * @param[in]  _count         the number of elements in the input.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _out_count     output parameter for the result count.
 * @return A pointer to a newly allocated array containing the filtered result,
 *         or NULL on failure. Caller is responsible for freeing the result. An
 *         empty result is a block of one element with *_out_count 0.
 */
static
void*
d_internal_filter_apply_operation(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size,
    size_t*                           _out_count
)
{
    if ( (!_op)         ||
         (!_input)      ||
         (!_out_count)  ||
         (_element_size == 0) )
    {
        return NULL;
    }

    *_out_count = 0;

    switch (_op->type)
    {
        case D_FILTER_OP_TAKE_FIRST:
        case D_FILTER_OP_HEAD:
        case D_FILTER_OP_TAKE_LAST:
        case D_FILTER_OP_TAIL:
        case D_FILTER_OP_SKIP_FIRST:
        case D_FILTER_OP_REST:
        case D_FILTER_OP_SKIP_LAST:
        case D_FILTER_OP_INIT:
            return d_internal_filter_ends(_op,
                                          _input,
                                          _count,
                                          _element_size,
                                          _out_count);

        case D_FILTER_OP_TAKE_NTH:
        case D_FILTER_OP_RANGE:
        case D_FILTER_OP_SLICE:
            return d_internal_filter_window(_op,
                                            _input,
                                            _count,
                                            _element_size,
                                            _out_count);

        case D_FILTER_OP_WHERE:
        case D_FILTER_OP_WHERE_NOT:
            return d_internal_filter_where(_op,
                                           _input,
                                           _count,
                                           _element_size,
                                           _out_count);

        case D_FILTER_OP_INDICES:
            return d_internal_filter_indices(_op,
                                             _input,
                                             _count,
                                             _element_size,
                                             _out_count);

        case D_FILTER_OP_REVERSE:
            return d_internal_filter_reverse(_input,
                                             _count,
                                             _element_size,
                                             _out_count);

        case D_FILTER_OP_DISTINCT:
            return d_internal_filter_distinct(_op,
                                              _input,
                                              _count,
                                              _element_size,
                                              _out_count);

        case D_FILTER_OP_NONE:
            return d_internal_filter_span(_input,
                                          0,
                                          _count,
                                          _element_size,
                                          _out_count);

        default:

            return NULL;
    }
}

/*
d_filter_apply_operation
  Applies a single filter operation to an input array and returns a result
structure.
*/
struct dj_filter_result*
d_filter_apply_operation(
    const struct dj_filter_operation* _op,
    const void*                       _input,
    size_t                            _count,
    size_t                            _element_size
)
{
    struct dj_filter_result* result = malloc(sizeof(struct dj_filter_result));

    if (!result)
    {
        return NULL;
    }

    memset(result,
           0,
           sizeof(*result));

    if ( (!_op)     ||
         (!_input)  ||
         (_element_size == 0) )
    {
        result->status = D_FILTER_RESULT_INVALID;

        return result;
    }

    size_t out_count = 0;

    void* output = d_internal_filter_apply_operation(_op,
                                                     _input,
                                                     _count,
                                                     _element_size,
                                                     &out_count);

    if (!output)
    {
        result->status = D_FILTER_RESULT_ERROR;

        return result;
    }

    result->elements = output;
    result->count    = out_count;
    result->status   = (out_count == 0)
                       ? D_FILTER_RESULT_EMPTY
                       : D_FILTER_RESULT_SUCCESS;

    return result;
}

/*
d_filter_apply_chain
  Applies a chain of filter operations sequentially to an input array. Each
operation's output becomes the next operation's input.
*/
struct dj_filter_result*
d_filter_apply_chain(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
)
{
    struct dj_filter_result* result = malloc(sizeof(struct dj_filter_result));

    if (!result)
    {
        return NULL;
    }

    memset(result,
           0,
           sizeof(*result));

    if ( (!_chain)  ||
         (!_input)  ||
         (_element_size == 0) )
    {
        result->status = D_FILTER_RESULT_INVALID;

        return result;
    }

    // empty chain returns a copy of the input
    if (_chain->count == 0)
    {
        result->elements = d_internal_filter_alloc_n(_count,
                                                     _element_size);

        if (!result->elements)
        {
            result->status = D_FILTER_RESULT_NO_MEMORY;

            return result;
        }

        memcpy(result->elements,
               _input,
               _count * _element_size);
        result->count  = _count;
        result->status = D_FILTER_RESULT_SUCCESS;

        return result;
    }

    // copy input for first operation
    void* current_data = d_internal_filter_alloc_n(_count,
                                                   _element_size);

    if (!current_data)
    {
        result->status = D_FILTER_RESULT_NO_MEMORY;

        return result;
    }

    memcpy(current_data,
           _input,
           _count * _element_size);
    size_t current_count = _count;

    size_t next_count = 0;

    // apply each operation in sequence
    for (size_t i = 0; i < _chain->count; i++)
    {
        void* next_data =
            d_internal_filter_apply_operation(&_chain->operations[i],
                                              current_data,
                                              current_count,
                                              _element_size,
                                              &next_count);
        free(current_data);

        if (!next_data)
        {
            result->status = D_FILTER_RESULT_ERROR;

            return result;
        }

        current_data  = next_data;
        current_count = next_count;
    }

    result->elements = current_data;
    result->count    = current_count;
    result->status   = (current_count == 0)
                       ? D_FILTER_RESULT_EMPTY
                       : D_FILTER_RESULT_SUCCESS;

    return result;
}

/*
d_filter_apply_in_place
  Applies a filter chain in-place, modifying the original array.
*/
size_t
d_filter_apply_in_place(
    const struct dj_filter_chain* _chain,
    void*                         _data,
    size_t                        _count,
    size_t                        _element_size
)
{

    if ( (!_chain)  ||
         (!_data)   ||
         (_element_size == 0) )
    {
        return 0;
    }

    struct dj_filter_result* result = d_filter_apply_chain(_chain,
                                                           _data,
                                                           _count,
                                                           _element_size);

    if (!result)
    {
        return 0;
    }

    //   a list of indices may name an element more than once, and so ask for
    // more than the array holds: that fails, and leaves the array as it was
    if ( ( (result->status != D_FILTER_RESULT_SUCCESS) &&
           (result->status != D_FILTER_RESULT_EMPTY) ) ||
         (result->count > _count) )
    {
        d_filter_result_free(result);
        free(result);

        return 0;
    }

    size_t new_count = result->count;

    if (new_count > 0)
    {
        memcpy(_data,
               result->elements,
               new_count * _element_size);
    }

    d_filter_result_free(result);
    free(result);

    return new_count;
}

/*
d_filter_chain_matches_element
  Tests whether a single element passes a filter chain. Intended for per-element
evaluation in contexts where the caller iterates manually (e.g. buffer_common
filtering across non-contiguous storage).

  For chains containing only predicate operations (WHERE / WHERE_NOT), the
predicates are evaluated directly without allocation. For chains that also
contain positional or structural operations, the element is wrapped in a
1-element array and evaluated through d_filter_apply_chain.
*/
bool
d_filter_chain_matches_element(
    const struct dj_filter_chain* _chain,
    const void*                   _element,
    size_t                        _element_size
)
{
    size_t i = 0;

    if ( (!_chain)    ||
         (!_element)  ||
         (_element_size == 0) )
    {
        return false;
    }

    // empty chain matches everything
    if (_chain->count == 0)
    {
        return true;
    }

    // fast path: if every operation is a predicate (WHERE / WHERE_NOT),
    // evaluate directly without allocation
    bool all_predicates = true;

    for (i = 0; i < _chain->count; i++)
    {
        if ( (_chain->operations[i].type != D_FILTER_OP_WHERE) &&
             (_chain->operations[i].type != D_FILTER_OP_WHERE_NOT) )
        {
            all_predicates = false;

            break;
        }
    }

    bool matches = false;

    if (all_predicates)
    {
        for (i = 0; i < _chain->count; i++)
        {
            const struct dj_filter_operation* op = &_chain->operations[i];

            if (!op->params.test)
            {
                return false;
            }

            matches = op->params.test(_element,
                                      op->params.context);

            if (op->type == D_FILTER_OP_WHERE_NOT)
            {
                matches = !matches;
            }

            if (!matches)
            {
                return false;
            }
        }

        return true;
    }

    // general path: wrap in 1-element array and apply chain
    struct dj_filter_result* result = d_filter_apply_chain(_chain,
                                                           _element,
                                                           1,
                                                           _element_size);

    if (!result)
    {
        return false;
    }

    if ( (result->status != D_FILTER_RESULT_SUCCESS) &&
         (result->status != D_FILTER_RESULT_EMPTY) )
    {
        d_filter_result_free(result);
        free(result);

        return false;
    }

    // an element that a list of indices names twice passes too
    matches = (result->count > 0);

    d_filter_result_free(result);
    free(result);

    return matches;
}

/*
d_filter_result_free
  Frees all resources owned by a filter result.
*/
void
d_filter_result_free(
    struct dj_filter_result* _result
)
{
    if (!_result)
    {
        return;
    }

    if (_result->elements)
    {
        free(_result->elements);
        _result->elements = NULL;
    }

    if (_result->indices)
    {
        free(_result->indices);
        _result->indices = NULL;
    }

    if (_result->error_message)
    {
        free(_result->error_message);
        _result->error_message = NULL;
    }

    _result->count  = 0;
    _result->status = D_FILTER_RESULT_SUCCESS;

    return;
}


//==============================================================================
// 4.  FILTER COMBINATORS
//==============================================================================

/*
d_filter_union_new
  Creates a new filter union combinator with pre-allocated capacity.
*/
struct dj_filter_union*
d_filter_union_new(
    size_t _capacity
)
{

    struct dj_filter_union* u = malloc(sizeof(struct dj_filter_union));

    if (!u)
    {
        return NULL;
    }

    u->filters  = NULL;
    u->count    = 0;
    u->capacity = _capacity;

    if (_capacity > 0)
    {
        u->filters = d_internal_filter_alloc_n(_capacity,
                                               sizeof(struct dj_filter_chain*));

        if (!u->filters)
        {
            free(u);

            return NULL;
        }
    }

    return u;
}

/*
d_filter_intersection_new
  Creates a new filter intersection combinator with pre-allocated capacity.
*/
struct dj_filter_intersection*
d_filter_intersection_new(
    size_t _capacity
)
{

    struct dj_filter_intersection* inter =
        malloc(sizeof(struct dj_filter_intersection));

    if (!inter)
    {
        return NULL;
    }

    inter->filters  = NULL;
    inter->count    = 0;
    inter->capacity = _capacity;

    if (_capacity > 0)
    {
        inter->filters =
            d_internal_filter_alloc_n(_capacity,
                                      sizeof(struct dj_filter_chain*));

        if (!inter->filters)
        {
            free(inter);

            return NULL;
        }
    }

    return inter;
}

/*
d_filter_difference_new
  Creates a new filter difference combinator (include - exclude).
*/
struct dj_filter_difference*
d_filter_difference_new(
    struct dj_filter_chain* _include,
    struct dj_filter_chain* _exclude
)
{

    struct dj_filter_difference* diff =
        malloc(sizeof(struct dj_filter_difference));

    if (!diff)
    {
        return NULL;
    }

    diff->include = _include;
    diff->exclude = _exclude;

    return diff;
}

/*
d_filter_union_add
  Adds a filter chain to a union combinator.
*/
bool
d_filter_union_add(
    struct dj_filter_union*       _union,
    const struct dj_filter_chain* _filter
)
{
    if ( (!_union)   ||
         (!_filter)  ||
         (_union->count >= _union->capacity) )
    {
        return false;
    }

    _union->filters[_union->count] = (struct dj_filter_chain*)_filter;
    _union->count++;

    return true;
}

/*
d_filter_intersection_add
  Adds a filter chain to an intersection combinator.
*/
bool
d_filter_intersection_add(
    struct dj_filter_intersection* _intersection,
    const struct dj_filter_chain*  _filter
)
{
    if ( (!_intersection)  ||
         (!_filter)        ||
         (_intersection->count >= _intersection->capacity) )
    {
        return false;
    }

    _intersection->filters[_intersection->count] =
        (struct dj_filter_chain*)_filter;
    _intersection->count++;

    return true;
}

/*
d_filter_union_free
  Frees a filter union combinator. Does not free the contained chains.
*/
void
d_filter_union_free(
    struct dj_filter_union* _union
)
{
    if (!_union)
    {
        return;
    }

    if (_union->filters)
    {
        free(_union->filters);
    }

    free(_union);

    return;
}

/*
d_filter_intersection_free
  Frees a filter intersection combinator. Does not free the contained chains.
*/
void
d_filter_intersection_free(
    struct dj_filter_intersection* _intersection
)
{
    if (!_intersection)
    {
        return;
    }

    if (_intersection->filters)
    {
        free(_intersection->filters);
    }

    free(_intersection);

    return;
}

/*
d_filter_difference_free
  Frees a filter difference combinator. Does not free the contained chains.
*/
void
d_filter_difference_free(
    struct dj_filter_difference* _difference
)
{
    if (!_difference)
    {
        return;
    }

    free(_difference);

    return;
}


//==============================================================================
// 5.  COMBINATOR APPLICATION
//==============================================================================

/**
 * @brief Whether a chain's result is one a set operation can use: it exists,
 *        and succeeded or came out empty.
 *
 * @param[in] _result  a result of d_filter_apply_chain, or NULL.
 * @return true if the result can be used, false otherwise.
 */
static
bool
d_internal_filter_chain_ok(
    const struct dj_filter_result* _result
)
{
    return ( (_result) &&
             ( (_result->status == D_FILTER_RESULT_SUCCESS) ||
               (_result->status == D_FILTER_RESULT_EMPTY) ) );
}

/**
 * @brief Frees a chain's result and its elements; NULL is ignored.
 *
 * @param[in,out] _result  the result, or NULL.
 */
static
void
d_internal_filter_drop(
    struct dj_filter_result* _result
)
{
    d_filter_result_free(_result);
    free(_result);

    return;
}

/**
 * @brief Marks, in _included, the first unmarked input element equal byte for
 *        byte to each element of _found.
 *
 * @param[in]     _found         a sub-filter's result.
 * @param[in,out] _included      one flag per input element.
 * @param[in]     _input         the input the sub-filter was applied to.
 * @param[in]     _count         the number of elements in the input.
 * @param[in]     _element_size  the size in bytes of each element.
 */
static
void
d_internal_filter_mark(
    const struct dj_filter_result* _found,
    bool*                          _included,
    const void*                    _input,
    size_t                         _count,
    size_t                         _element_size
)
{
    const char* in_bytes  = (const char*)_input;
    const char* res_bytes = (const char*)_found->elements;

    for (size_t j = 0; j < _found->count; j++)
    {
        for (size_t k = 0; k < _count; k++)
        {
            if ( (!_included[k]) &&
                 (memcmp(res_bytes + (j * _element_size),
                         in_bytes + (k * _element_size),
                         _element_size) == 0) )
            {
                _included[k] = true;

                break;
            }
        }
    }

    return;
}

/**
 * @brief Fills _result with the input elements _included marks, in input order:
 *        EMPTY with a one-element block where none is marked, NO_MEMORY where
 *        the copy cannot be made, SUCCESS otherwise.
 *
 * @param[in,out] _result        the result to fill.
 * @param[in]     _included      one flag per input element.
 * @param[in]     _input         the input.
 * @param[in]     _count         the number of elements in the input.
 * @param[in]     _element_size  the size in bytes of each element.
 */
static
void
d_internal_filter_gather(
    struct dj_filter_result* _result,
    const bool*              _included,
    const void*              _input,
    size_t                   _count,
    size_t                   _element_size
)
{
    const char* in_bytes = (const char*)_input;
    size_t      i        = 0;

    size_t out_count = 0;

    for (i = 0; i < _count; i++)
    {
        out_count += (_included[i]) ? 1u : 0u;
    }

    if (out_count == 0)
    {
        _result->status   = D_FILTER_RESULT_EMPTY;
        _result->elements = malloc(_element_size);

        return;
    }

    char* out_bytes = (char*)d_internal_filter_alloc_n(out_count,
                                                       _element_size);

    if (!out_bytes)
    {
        _result->status = D_FILTER_RESULT_NO_MEMORY;

        return;
    }

    out_count = 0;

    for (i = 0; i < _count; i++)
    {
        if (_included[i])
        {
            memcpy(out_bytes + (out_count * _element_size),
                   in_bytes + (i * _element_size),
                   _element_size);
            out_count++;
        }
    }

    _result->elements = out_bytes;
    _result->count    = out_count;
    _result->status   = D_FILTER_RESULT_SUCCESS;

    return;
}

/**
 * @brief Fills _result with the elements of _include that no element of
 *        _exclude equals byte for byte, in order: EMPTY where none is left,
 *        NO_MEMORY where the copy cannot be made, SUCCESS otherwise.
 *
 * @param[in,out] _result        the result to fill.
 * @param[in]     _include       the include chain's result.
 * @param[in]     _exclude       the exclude chain's result.
 * @param[in]     _element_size  the size in bytes of each element.
 */
static
void
d_internal_filter_subtract(
    struct dj_filter_result*       _result,
    const struct dj_filter_result* _include,
    const struct dj_filter_result* _exclude,
    size_t                         _element_size
)
{
    const char* inc_bytes = (const char*)_include->elements;
    const char* exc_bytes = (const char*)_exclude->elements;
    size_t      j         = 0;

    char* out_bytes = (char*)d_internal_filter_alloc_n(_include->count,
                                                       _element_size);

    if (!out_bytes)
    {
        _result->status = D_FILTER_RESULT_NO_MEMORY;

        return;
    }

    size_t out_count = 0;

    for (size_t i = 0; i < _include->count; i++)
    {
        // a match in the exclude result removes the element
        for (j = 0; j < _exclude->count; j++)
        {
            if (memcmp(inc_bytes + (i * _element_size),
                       exc_bytes + (j * _element_size),
                       _element_size) == 0)
            {
                break;
            }
        }

        if (j == _exclude->count)
        {
            memcpy(out_bytes + (out_count * _element_size),
                   inc_bytes + (i * _element_size),
                   _element_size);
            out_count++;
        }
    }

    _result->elements = out_bytes;
    _result->count    = out_count;
    _result->status   = (out_count == 0)
                        ? D_FILTER_RESULT_EMPTY
                        : D_FILTER_RESULT_SUCCESS;

    return;
}

/*
d_filter_apply_union
  Applies a union combinator, returning elements matching any filter. Uses byte
comparison to map sub-filter results back to original input indices, preserving
original element order.
*/
struct dj_filter_result*
d_filter_apply_union(
    const struct dj_filter_union* _union,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
)
{
    struct dj_filter_result* result = malloc(sizeof(struct dj_filter_result));

    if (!result)
    {
        return NULL;
    }

    memset(result,
           0,
           sizeof(*result));

    if ( (!_union)  ||
         (!_input)  ||
         (_element_size == 0) )
    {
        result->status = D_FILTER_RESULT_INVALID;

        return result;
    }

    // of no elements, room for one: calloc may give NULL for none
    bool* included = (bool*)calloc((_count > 0) ? _count : 1,
                                   sizeof(bool));

    if (!included)
    {
        result->status = D_FILTER_RESULT_NO_MEMORY;

        return result;
    }

    // for each sub-filter, apply and mark matching indices
    for (size_t i = 0; i < _union->count; i++)
    {
        struct dj_filter_result* sub_result =
            d_filter_apply_chain(_union->filters[i],
                                 _input,
                                 _count,
                                 _element_size);

        // a sub-filter that failed leaves the union unknown, so the
        // failure is the result, as in d_filter_apply_intersection
        if (!d_internal_filter_chain_ok(sub_result))
        {
            d_internal_filter_drop(sub_result);
            free(included);
            result->status = D_FILTER_RESULT_ERROR;

            return result;
        }

        d_internal_filter_mark(sub_result,
                               included,
                               _input,
                               _count,
                               _element_size);
        d_internal_filter_drop(sub_result);
    }

    d_internal_filter_gather(result,
                             included,
                             _input,
                             _count,
                             _element_size);
    free(included);

    return result;
}

/*
d_filter_apply_intersection
  Applies an intersection combinator, returning only elements that pass all
contained filter chains. Applies chains sequentially so each narrows the result
set.
*/
struct dj_filter_result*
d_filter_apply_intersection(
    const struct dj_filter_intersection* _inter,
    const void*                          _input,
    size_t                               _count,
    size_t                               _element_size
)
{
    struct dj_filter_result* result = malloc(sizeof(struct dj_filter_result));

    if (!result)
    {
        return NULL;
    }

    memset(result,
           0,
           sizeof(*result));

    if ( (!_inter)  ||
         (!_input)  ||
         (_element_size == 0) )
    {
        result->status = D_FILTER_RESULT_INVALID;

        return result;
    }

    // start with a copy of the input
    void* current_data = d_internal_filter_alloc_n(_count,
                                                   _element_size);

    if (!current_data)
    {
        result->status = D_FILTER_RESULT_NO_MEMORY;

        return result;
    }

    memcpy(current_data,
           _input,
           _count * _element_size);
    size_t current_count = _count;

    // apply each chain sequentially, narrowing the result
    for (size_t i = 0; i < _inter->count; i++)
    {
        struct dj_filter_result* sub_result =
            d_filter_apply_chain(_inter->filters[i],
                                 current_data,
                                 current_count,
                                 _element_size);
        free(current_data);

        if ( (!sub_result) ||
             ( (sub_result->status != D_FILTER_RESULT_SUCCESS) &&
               (sub_result->status != D_FILTER_RESULT_EMPTY) ) )
        {
            d_filter_result_free(sub_result);
            free(sub_result);
            result->status = D_FILTER_RESULT_ERROR;

            return result;
        }

        current_data  = sub_result->elements;
        current_count = sub_result->count;

        // detach from sub_result so we don't double-free
        sub_result->elements = NULL;
        sub_result->count    = 0;
        d_filter_result_free(sub_result);
        free(sub_result);

        // early exit if empty
        if (current_count == 0)
        {
            break;
        }
    }

    result->elements = current_data;
    result->count    = current_count;
    result->status   = (current_count == 0)
                       ? D_FILTER_RESULT_EMPTY
                       : D_FILTER_RESULT_SUCCESS;

    return result;
}

/*
d_filter_apply_difference
  Applies a difference combinator (include - exclude). Returns elements that
pass the include chain but do not appear in the exclude chain's results.
*/
struct dj_filter_result*
d_filter_apply_difference(
    const struct dj_filter_difference* _diff,
    const void*                        _input,
    size_t                             _count,
    size_t                             _element_size
)
{

    struct dj_filter_result* result = malloc(sizeof(struct dj_filter_result));

    if (!result)
    {
        return NULL;
    }

    memset(result,
           0,
           sizeof(*result));

    if ( (!_diff)   ||
         (!_input)  ||
         (_element_size == 0) )
    {
        result->status = D_FILTER_RESULT_INVALID;

        return result;
    }

    // apply include chain
    struct dj_filter_result* include_result =
        d_filter_apply_chain(_diff->include,
                             _input,
                             _count,
                             _element_size);

    if (!d_internal_filter_chain_ok(include_result))
    {
        d_internal_filter_drop(include_result);
        result->status = D_FILTER_RESULT_ERROR;

        return result;
    }

    if (include_result->count == 0)
    {
        result->status   = D_FILTER_RESULT_EMPTY;
        result->elements = include_result->elements;
        include_result->elements = NULL;
        d_internal_filter_drop(include_result);

        return result;
    }

    // apply exclude chain
    struct dj_filter_result* exclude_result =
        d_filter_apply_chain(_diff->exclude,
                             _input,
                             _count,
                             _element_size);

    // A minus a set that could not be computed is not A: the failure is
    // the result, as when the include chain fails
    if (!d_internal_filter_chain_ok(exclude_result))
    {
        d_internal_filter_drop(exclude_result);
        d_internal_filter_drop(include_result);
        result->status = D_FILTER_RESULT_ERROR;

        return result;
    }

    // subtract: keep include elements not in exclude
    d_internal_filter_subtract(result,
                               include_result,
                               exclude_result,
                               _element_size);
    d_internal_filter_drop(include_result);
    d_internal_filter_drop(exclude_result);

    return result;
}


//==============================================================================
// 6.  COUNTING AND QUERYING
//==============================================================================

/*
d_filter_count_matches
  Counts elements matching a filter chain without returning them.
*/
size_t
d_filter_count_matches(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
)
{

    struct dj_filter_result* result = d_filter_apply_chain(_chain,
                                                           _input,
                                                           _count,
                                                           _element_size);

    if ( (!result) ||
         ((result->status != D_FILTER_RESULT_SUCCESS) &&
          (result->status != D_FILTER_RESULT_EMPTY)) )
    {
        d_filter_result_free(result);
        free(result);

        return 0;
    }

    size_t match_count = result->count;

    d_filter_result_free(result);
    free(result);

    return match_count;
}

/*
d_filter_any_match
  Tests whether any element matches a filter chain.
*/
bool
d_filter_any_match(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
)
{
    return (d_filter_count_matches(_chain,
                                   _input,
                                   _count,
                                   _element_size) > 0);
}

/*
d_filter_all_match
  Tests whether all elements match a filter chain.
*/
bool
d_filter_all_match(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
)
{
    return (d_filter_count_matches(_chain,
                                   _input,
                                   _count,
                                   _element_size) == _count);
}

/*
d_filter_none_match
  Tests whether no elements match a filter chain.
*/
bool
d_filter_none_match(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
)
{
    struct dj_filter_result* result = d_filter_apply_chain(_chain,
                                                           _input,
                                                           _count,
                                                           _element_size);

    // where a chain failed on the way, nobody has seen that none matches
    const bool none = ( (result != NULL)                               &&
                        (result->status != D_FILTER_RESULT_ERROR)      &&
                        (result->status != D_FILTER_RESULT_NO_MEMORY)  &&
                        (result->count == 0) );

    d_filter_result_free(result);
    free(result);

    return none;
}

/**
 * @brief The indices of the elements that remain after a chain, and whether
 *        they could be found: no index is an answer, unlike no memory.
 *
 * @param[in]  _chain         the filter chain.
 * @param[in]  _input         the source array.
 * @param[in]  _count         the number of elements.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[out] _indices       receives the indices, which the caller frees;
 *                            NULL when none remains, and on a failure.
 * @param[out] _out_count     receives their number.
 * @return `true` if they were found, or `false` if the chain or an allocation
 *         failed.
 */
static
bool
d_internal_filter_find_indices(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size,
    size_t**                      _indices,
    size_t*                       _out_count
)
{
    *(_indices)   = NULL;
    *(_out_count) = 0;

    struct dj_filter_result* result = d_filter_apply_chain(_chain,
                                                           _input,
                                                           _count,
                                                           _element_size);

    if ( (!result) ||
         ( (result->status != D_FILTER_RESULT_SUCCESS) &&
           (result->status != D_FILTER_RESULT_EMPTY) ) )
    {
        d_filter_result_free(result);
        free(result);

        return false;
    }

    if (result->count == 0)
    {
        d_filter_result_free(result);
        free(result);

        return true;
    }

    size_t* indices = d_internal_filter_alloc_n(result->count,
                                                sizeof(size_t));
    bool* used = calloc(_count,
                        sizeof(bool));

    if ( (!indices) ||
         (!used) )
    {
        free(indices);
        free(used);

        d_filter_result_free(result);
        free(result);

        return false;
    }

    const char* in_bytes  = (const char*)_input;
    const char* res_bytes = (const char*)result->elements;
    size_t      idx_count = 0;

    for (size_t i = 0; i < result->count; i++)
    {
        size_t found = _count;

        // the first equal element that is not used yet; where all of them
        // are, a list of indices named one twice, and the first is it
        for (size_t k = 0;
             ( (k < _count) &&
               ( (found == _count) ||
                 (used[found]) ) );
             k++)
        {
            if ( ( (found == _count) ||
                   (!used[k]) ) &&
                 (memcmp(res_bytes + (i * _element_size),
                         in_bytes + (k * _element_size),
                         _element_size) == 0) )
            {
                found = k;
            }
        }

        if (found < _count)
        {
            indices[idx_count] = found;
            idx_count++;
            used[found] = true;
        }
    }

    free(used);
    d_filter_result_free(result);
    free(result);

    *(_indices)   = indices;
    *(_out_count) = idx_count;

    return true;
}

/*
d_filter_get_indices
  Returns indices of elements remaining after applying a filter chain. Applies
the chain, then matches result elements back to original input indices by byte
comparison.
*/
size_t*
d_filter_get_indices(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size,
    size_t*                       _out_count
)
{
    if (!_out_count)
    {
        return NULL;
    }

    size_t* indices = NULL;

    (void)d_internal_filter_find_indices(_chain,
                                         _input,
                                         _count,
                                         _element_size,
                                         &indices,
                                         _out_count);

    return indices;
}


//==============================================================================
// 7.  UTILITY FUNCTIONS
//==============================================================================

/*
d_filter_operation_is_valid
  Tests whether a filter operation is valid.
*/
bool
d_filter_operation_is_valid(
    const struct dj_filter_operation* _op
)
{
    if (!_op)
    {
        return false;
    }

    if ( (_op->type < D_FILTER_OP_NONE) ||
         (_op->type > D_FILTER_OP_REST) )
    {
        return false;
    }

    // validate predicate ops have a test function
    if ( ( (_op->type == D_FILTER_OP_WHERE) ||
           (_op->type == D_FILTER_OP_WHERE_NOT) ) &&
         (!_op->params.test) )
    {
        return false;
    }

    // validate distinct has a comparator
    if ( (_op->type == D_FILTER_OP_DISTINCT) &&
         (!_op->params.comparator) )
    {
        return false;
    }

    return true;
}

/*
d_filter_chain_is_valid
  Tests whether a filter chain is valid (all operations valid).
*/
bool
d_filter_chain_is_valid(
    const struct dj_filter_chain* _chain
)
{
    if (!_chain)
    {
        return false;
    }

    for (size_t i = 0; i < _chain->count; i++)
    {
        if (!d_filter_operation_is_valid(&_chain->operations[i]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Internal helper returning the string name for an operation type.
 *
 * @param[in] _type  the operation type.
 * @return A static string name.
 */
static
const char*
d_internal_filter_op_type_name(
    enum dj_filter_op_type _type
)
{
    switch (_type)
    {
        case D_FILTER_OP_NONE:       return "none";
        case D_FILTER_OP_TAKE_FIRST: return "take_first";
        case D_FILTER_OP_TAKE_LAST:  return "take_last";
        case D_FILTER_OP_SKIP_FIRST: return "skip_first";
        case D_FILTER_OP_SKIP_LAST:  return "skip_last";
        case D_FILTER_OP_TAKE_NTH:   return "take_nth";
        case D_FILTER_OP_RANGE:      return "range";
        case D_FILTER_OP_WHERE:      return "where";
        case D_FILTER_OP_WHERE_NOT:  return "where_not";
        case D_FILTER_OP_INDICES:    return "indices";
        case D_FILTER_OP_DISTINCT:   return "distinct";
        case D_FILTER_OP_REVERSE:    return "reverse";
        case D_FILTER_OP_SLICE:      return "slice";
        case D_FILTER_OP_HEAD:       return "head";
        case D_FILTER_OP_TAIL:       return "tail";
        case D_FILTER_OP_INIT:       return "init";
        case D_FILTER_OP_REST:       return "rest";
        default:                     return "unknown";
    }
}

// D_INTERNAL_FILTER_PREDICATE_HEX_SIZE
//   constant: chars needed to render a predicate pointer as "0x" and two hex
// digits per byte, including the terminating null character.
#define D_INTERNAL_FILTER_PREDICATE_HEX_SIZE ((2 * sizeof(fn_predicate)) + 3)

/**
 * @brief Internal helper that renders a predicate pointer's value as "0x" and
 *        two lowercase hex digits per byte, most significant byte first. `%p`
 *        cannot print it: it takes a `void*`, and ISO C defines no conversion
 *        between function and object pointers. The pointer object's own bytes
 *        are the portable view of its value, since C lets any object be read as
 *        an array of `unsigned char`, so the pointer is taken here as a
 *        function pointer and never converted.
 *
 * @param[in,out] _buffer  destination; holds
 *                         D_INTERNAL_FILTER_PREDICATE_HEX_SIZE chars.
 * @param[in]     _test    the predicate pointer to render.
 */
static
void
d_internal_filter_predicate_to_hex(
    char*        _buffer,
    fn_predicate _test
)
{
    static const char  HEX_DIGITS[] = "0123456789abcdef";
    const unsigned int probe                       = 1u;
    unsigned char      bytes[sizeof(fn_predicate)] = {0};

    memcpy(bytes,
           &_test,
           sizeof(bytes));

    unsigned char low_first = 0;

    // an unsigned int's low-order byte comes first in memory exactly when
    // the platform is little-endian; the digits start from the most
    // significant byte either way, as an address is read
    memcpy(&low_first,
           &probe,
           1);

    _buffer[0] = '0';
    _buffer[1] = 'x';

    for (size_t i = 0; i < sizeof(bytes); i++)
    {
        size_t b = (low_first == 1u) ? (sizeof(bytes) - 1 - i) : i;

        _buffer[2 + (2 * i)] = HEX_DIGITS[bytes[b] >> 4];
        _buffer[3 + (2 * i)] = HEX_DIGITS[bytes[b] & 0x0Fu];
    }

    _buffer[2 + (2 * sizeof(bytes))] = '\0';

    return;
}

/*
d_filter_operation_to_string
  Creates a human-readable string description of a filter operation.
*/
char*
d_filter_operation_to_string(
    const struct dj_filter_operation* _op
)
{
    char test_hex[D_INTERNAL_FILTER_PREDICATE_HEX_SIZE] = {0};

    if (!_op)
    {
        return NULL;
    }

    size_t buf_size = 128;
    char*  buffer   = malloc(buf_size);

    if (!buffer)
    {
        return NULL;
    }

    switch (_op->type)
    {
        case D_FILTER_OP_TAKE_FIRST:
        case D_FILTER_OP_TAKE_LAST:
        case D_FILTER_OP_SKIP_FIRST:
        case D_FILTER_OP_SKIP_LAST:
            snprintf(buffer,
                     buf_size,
                     "%s(%zu)",
                     d_internal_filter_op_type_name(_op->type),
                     _op->params.count);

            break;

        case D_FILTER_OP_TAKE_NTH:
            snprintf(buffer,
                     buf_size,
                     "take_nth(%zu)",
                     _op->params.step);

            break;

        case D_FILTER_OP_RANGE:
            snprintf(buffer,
                     buf_size,
                     "range(%zu, %zu)",
                     _op->params.start,
                     _op->params.end);

            break;

        case D_FILTER_OP_SLICE:
            snprintf(buffer,
                     buf_size,
                     "slice(%zu, %zu, %zu)",
                     _op->params.start,
                     _op->params.end,
                     _op->params.step);

            break;

        case D_FILTER_OP_WHERE:
        case D_FILTER_OP_WHERE_NOT:
            d_internal_filter_predicate_to_hex(test_hex,
                                               _op->params.test);
            snprintf(buffer,
                     buf_size,
                     "%s(%s)",
                     d_internal_filter_op_type_name(_op->type),
                     test_hex);

            break;

        case D_FILTER_OP_INDICES:
            snprintf(buffer,
                     buf_size,
                     "indices(%zu)",
                     _op->params.indices_count);

            break;

        default:
            snprintf(buffer,
                     buf_size,
                     "%s",
                     d_internal_filter_op_type_name(_op->type));

            break;
    }

    return buffer;
}

/*
d_filter_chain_to_string
  Creates a human-readable string description of a filter chain. Operations are
separated by " -> ". The text grows with each of them, and is given up when one
cannot be written.
*/
char*
d_filter_chain_to_string(
    const struct dj_filter_chain* _chain
)
{
    if (!_chain)
    {
        return NULL;
    }

    char* buffer = NULL;

    if (_chain->count == 0)
    {
        buffer = malloc(8);

        if (buffer)
        {
            snprintf(buffer,
                     8,
                     "(empty)");
        }

        return buffer;
    }

    const size_t arrow_len = strlen(" -> ");
    size_t       offset    = 0;

    for (size_t i = 0; i < _chain->count; i++)
    {
        char* op_str = d_filter_operation_to_string(&_chain->operations[i]);

        const size_t op_len = (op_str) ? strlen(op_str) : 0;
        char*        grown  = (op_str)
                                  ? realloc(buffer,
                                            offset + arrow_len + op_len + 1)
                                  : NULL;

        // a text that lacks an operation is another chain's
        if (!grown)
        {
            free(op_str);
            free(buffer);

            return NULL;
        }

        buffer = grown;

        if (i > 0)
        {
            memcpy(buffer + offset,
                   " -> ",
                   arrow_len);
            offset += arrow_len;
        }

        memcpy(buffer + offset,
               op_str,
               op_len + 1);
        offset += op_len;
        free(op_str);
    }

    return buffer;
}

/**
 * @brief Gives the operation named by _str without arguments: "head",
 *        "tail", "init", "rest" or "reverse".
 *
 * @param[in]  _str    the name; not NULL.
 * @param[out] _known  receives `false` when _str names none of them, and is
 *                     left as it is otherwise.
 * @return a new operation, or NULL when _str names none of them or the
 *         operation cannot be allocated.
 */
static
struct dj_filter_operation*
d_internal_filter_operation_from_name(
    const char* _str,
    bool*       _known
)
{
    if (strcmp(_str,
               "head") == 0)
    {
        return d_filter_head();
    }

    if (strcmp(_str,
               "tail") == 0)
    {
        return d_filter_tail();
    }

    if (strcmp(_str,
               "init") == 0)
    {
        return d_filter_init();
    }

    if (strcmp(_str,
               "rest") == 0)
    {
        return d_filter_rest();
    }

    if (strcmp(_str,
               "reverse") == 0)
    {
        return d_filter_reverse();
    }

    // unknown format
    *_known = false;

    return NULL;
}

/**
 * @brief Reads an operation, and tells a text that names none from one whose
 *        operation cannot be allocated.
 *
 * @param[in]  _str    the text; not NULL.
 * @param[out] _known  receives whether _str names an operation.
 * @return a new operation, or NULL when _str names none or the operation
 *         cannot be allocated.
 */
static
struct dj_filter_operation*
d_internal_filter_operation_read(
    const char* _str,
    bool*       _known
)
{
    size_t n = 0;

    *_known = true;

    // parse known formats; each constructor allocates the operation it
    // returns, so nothing is allocated here
    if (d_sscanf_s(_str,
                   "take_first(%zu)",
                   &n) == 1)
    {
        return d_filter_take_first(n);
    }

    if (d_sscanf_s(_str,
                   "take_last(%zu)",
                   &n) == 1)
    {
        return d_filter_take_last(n);
    }

    if (d_sscanf_s(_str,
                   "skip_first(%zu)",
                   &n) == 1)
    {
        return d_filter_skip_first(n);
    }

    if (d_sscanf_s(_str,
                   "skip_last(%zu)",
                   &n) == 1)
    {
        return d_filter_skip_last(n);
    }

    if (d_sscanf_s(_str,
                   "take_nth(%zu)",
                   &n) == 1)
    {
        return d_filter_take_nth(n);
    }

    size_t s = 0;
    size_t e = 0;

    if (d_sscanf_s(_str,
                   "range(%zu, %zu)",
                   &s,
                   &e) == 2)
    {
        return d_filter_range(s,
                              e);
    }

    size_t step = 0;

    if (d_sscanf_s(_str,
                   "slice(%zu, %zu, %zu)",
                   &s,
                   &e,
                   &step) == 3)
    {
        return d_filter_slice(s,
                              e,
                              step);
    }

    // the operations named without arguments
    return d_internal_filter_operation_from_name(_str,
                                                 _known);
}

/*
d_filter_operation_from_string
  Parses a string into a filter operation. Supports basic formats:
"take_first(N)", "take_last(N)", "skip_first(N)", "skip_last(N)", "take_nth(N)",
"range(S, E)", "slice(S, E, P)", "head", "tail", "init", "rest", "reverse".
*/
struct dj_filter_operation*
d_filter_operation_from_string(
    const char* _str
)
{
    bool known = false;

    return (_str)
        ? d_internal_filter_operation_read(_str,
                                           &known)
        : NULL;
}

/*
d_filter_chain_from_string
  Parses a string into a filter chain. Operations are separated by " -> ", as
d_filter_chain_to_string writes them, or by "|". Each operation is parsed as
d_filter_operation_from_string does; a part that names none is left out, and
one that cannot be allocated fails the whole.
*/
struct dj_filter_chain*
d_filter_chain_from_string(
    const char* _str
)
{
    if (!_str)
    {
        return NULL;
    }

    struct dj_filter_chain* chain = d_filter_chain_new();

    if (!chain)
    {
        return NULL;
    }

    size_t len = strlen(_str);

    char* copy = malloc(len + 1);

    if (!copy)
    {
        d_filter_chain_free(chain);

        return NULL;
    }

    memcpy(copy,
           _str,
           len + 1);

    // an arrow separates as a bar does
    for (char* arrow = strstr(copy,
                              "->");
         arrow != NULL;
         arrow = strstr(arrow + 2,
                        "->"))
    {
        arrow[0] = '|';
        arrow[1] = '|';
    }

    char* save_ptr = NULL;
    char* token    = d_strtok_r(copy,
                                "|",
                                &save_ptr);

    while (token)
    {
        // trim leading whitespace
        while (*token == ' ')
        {
            token++;
        }

        // trim trailing whitespace
        len = strlen(token);

        while ( (len > 0) &&
                (token[len - 1] == ' ') )
        {
            token[len - 1] = '\0';
            len--;
        }

        if (len > 0)
        {
            bool                        known = false;
            struct dj_filter_operation* op    =
                d_internal_filter_operation_read(token,
                                                 &known);

            // a chain that lacks one of its operations is another filter
            if ( (known) &&
                 (!d_internal_filter_chain_adopt(chain,
                                                 op)) )
            {
                free(copy);
                d_filter_chain_free(chain);

                return NULL;
            }
        }

        token = d_strtok_r(NULL,
                           "|",
                           &save_ptr);
    }

    free(copy);

    return chain;
}

/*
d_filter_chain_optimize
  Creates an optimized copy of a filter chain. Current optimizations: - Adjacent
take_first ops are merged to the smaller count - Adjacent skip_first ops are
merged to the sum, which stops at SIZE_MAX - Remove no-ops
*/
struct dj_filter_chain*
d_filter_chain_optimize(
    const struct dj_filter_chain* _chain
)
{
    if (!_chain)
    {
        return NULL;
    }

    struct dj_filter_chain* result = d_filter_chain_new();

    if (!result)
    {
        return NULL;
    }

    struct dj_filter_operation prev = {0};

    memset(&prev,
           0,
           sizeof(prev));

    bool has_prev = false;

    for (size_t i = 0; i < _chain->count; i++)
    {
        struct dj_filter_operation curr = _chain->operations[i];

        // skip no-ops
        if (curr.type == D_FILTER_OP_NONE)
        {
            continue;
        }

        if (has_prev)
        {
            // merge adjacent take_first
            if ( (prev.type == D_FILTER_OP_TAKE_FIRST) &&
                 (curr.type == D_FILTER_OP_TAKE_FIRST) )
            {
                prev.params.count = (prev.params.count < curr.params.count)
                    ? prev.params.count
                    : curr.params.count;

                continue;
            }

            // merge adjacent skip_first
            if ( (prev.type == D_FILTER_OP_SKIP_FIRST) &&
                 (curr.type == D_FILTER_OP_SKIP_FIRST) )
            {
                // a sum that wrapped would let through what both skip
                if (d_ckd_add(&prev.params.count,
                              prev.params.count,
                              curr.params.count))
                {
                    prev.params.count = SIZE_MAX;
                }

                continue;
            }

            // flush prev; a chain that lacks it is another filter
            if (!d_internal_filter_chain_add_copy(result,
                                                  &prev))
            {
                d_filter_chain_free(result);

                return NULL;
            }
        }

        prev     = curr;
        has_prev = true;
    }

    // flush last buffered op
    if ( (has_prev) &&
         (!d_internal_filter_chain_add_copy(result,
                                            &prev)) )
    {
        d_filter_chain_free(result);

        return NULL;
    }

    return result;
}

/*
d_filter_estimate_result_size
  Estimates the result size for a filter chain. Walks the chain and estimates
conservatively based on operation types.
*/
size_t
d_filter_estimate_result_size(
    const struct dj_filter_chain* _chain,
    size_t                        _input_count
)
{
    if (!_chain)
    {
        return 0;
    }

    size_t estimated = _input_count;

    for (size_t i = 0; i < _chain->count; i++)
    {

        const struct dj_filter_operation* op = &_chain->operations[i];

        switch (op->type)
        {
            case D_FILTER_OP_TAKE_FIRST:
            case D_FILTER_OP_TAKE_LAST:
            case D_FILTER_OP_HEAD:
            case D_FILTER_OP_TAIL:
                if (op->params.count < estimated)
                {
                    estimated = op->params.count;
                }

                break;

            case D_FILTER_OP_SKIP_FIRST:
            case D_FILTER_OP_SKIP_LAST:
                if (op->params.count < estimated)
                {
                    estimated -= op->params.count;
                }
                else
                {
                    estimated = 0;
                }

                break;

            case D_FILTER_OP_INIT:
            case D_FILTER_OP_REST:
                if (estimated > 0)
                {
                    estimated--;
                }

                break;

            case D_FILTER_OP_RANGE:
                if ( (op->params.start < estimated) &&
                     (op->params.end > op->params.start) )
                {
                    size_t range = op->params.end - op->params.start;

                    if (range < estimated)
                    {
                        estimated = range;
                    }
                }
                else
                {
                    estimated = 0;
                }

                break;

            case D_FILTER_OP_INDICES:
                //   d_filter_at keeps its one index apart from any list, and
                // a list may name an element more than once
                if (estimated > 0)
                {
                    estimated = (op->params.indices)
                                    ? op->params.indices_count
                                    : op->params.count;
                }

                break;

            default:
                // WHERE, DISTINCT, etc. are data-dependent;
                // keep current estimate
                break;
        }
    }

    return estimated;
}


//==============================================================================
// 8.  ITERATOR INTERFACE
//==============================================================================

/*
d_filter_iterator_new
  Creates a new filter iterator. Precomputes matching indices by applying the
filter chain and mapping results back to original positions.
*/
struct dj_filter_iterator*
d_filter_iterator_new(
    const struct dj_filter_chain* _chain,
    const void*                   _input,
    size_t                        _count,
    size_t                        _element_size
)
{
    struct dj_filter_iterator* iter = malloc(sizeof(struct dj_filter_iterator));

    if (!iter)
    {
        return NULL;
    }

    iter->input         = _input;
    iter->input_count   = _count;
    iter->element_size  = _element_size;
    iter->chain         = _chain;
    iter->indices       = NULL;
    iter->indices_count = 0;
    iter->indices_pos   = 0;
    iter->exhausted     = true;

    size_t idx_count = 0;

    // precompute matching indices
    if ( (_chain)      &&
         (_input)      &&
         (_count > 0)  &&
         (_element_size > 0) )
    {
        // elements that cannot be found are not elements that aren't there
        if (!d_internal_filter_find_indices(_chain,
                                            _input,
                                            _count,
                                            _element_size,
                                            &iter->indices,
                                            &idx_count))
        {
            free(iter);

            return NULL;
        }

        iter->indices_count = idx_count;
        iter->exhausted     = (idx_count == 0);
    }

    return iter;
}

/*
d_filter_iterator_has_next
  Tests whether the iterator has more elements.
*/
bool
d_filter_iterator_has_next(
    const struct dj_filter_iterator* _iter
)
{
    if (!_iter)
    {
        return false;
    }

    return (!_iter->exhausted);
}

/*
d_filter_iterator_next
  Advances the iterator and returns the next matching element.
*/
void*
d_filter_iterator_next(
    struct dj_filter_iterator* _iter
)
{
    if ( (!_iter) ||
         (_iter->exhausted) )
    {
        return NULL;
    }

    const char* bytes   = (const char*)_iter->input;
    size_t      idx     = _iter->indices[_iter->indices_pos];
    void*       element = (void*)(bytes + (idx * _iter->element_size));

    _iter->indices_pos++;

    if (_iter->indices_pos >= _iter->indices_count)
    {
        _iter->exhausted = true;
    }

    return element;
}

/*
d_filter_iterator_reset
  Resets the iterator to the beginning.
*/
void
d_filter_iterator_reset(
    struct dj_filter_iterator* _iter
)
{
    if (!_iter)
    {
        return;
    }

    _iter->indices_pos = 0;
    _iter->exhausted   = (_iter->indices_count == 0);

    return;
}

/*
d_filter_iterator_free
  Frees all resources owned by a filter iterator.
*/
void
d_filter_iterator_free(
    struct dj_filter_iterator* _iter
)
{
    if (!_iter)
    {
        return;
    }

    if (_iter->indices)
    {
        free(_iter->indices);
    }

    free(_iter);

    return;
}


//==============================================================================
// 9.  FLUENT FILTER BUILDER
//==============================================================================

/*
d_filter_builder_new
  Creates a new fluent filter builder.

Parameter(s):
  (none)
Return:
  A pointer to a newly allocated builder, or NULL on failure.
*/
struct dj_filter_builder*
d_filter_builder_new(void)
{
    struct dj_filter_builder* builder =
        malloc(sizeof(struct dj_filter_builder));

    if (!builder)
    {
        return NULL;
    }

    builder->chain         = d_filter_chain_new();
    builder->error_code    = 0;
    builder->error_message = NULL;

    if (!builder->chain)
    {
        free(builder);

        return NULL;
    }

    return builder;
}

/*
d_filter_builder_from_chain
  Creates a filter builder from an existing chain.
*/
struct dj_filter_builder*
d_filter_builder_from_chain(
    struct dj_filter_chain* _chain
)
{

    struct dj_filter_builder* builder =
        malloc(sizeof(struct dj_filter_builder));

    if (!builder)
    {
        return NULL;
    }

    builder->chain         = _chain;
    builder->error_code    = 0;
    builder->error_message = NULL;

    return builder;
}

/**
 * @brief Internal helper that adds an operation to the builder's chain and
 *        handles error propagation.
 *
 * @param[in,out] _builder  the builder.
 * @param[in,out] _op       the operation to add.
 * @return The builder pointer for chaining.
 */
static
struct dj_filter_builder*
d_internal_filter_builder_add_op(
    struct dj_filter_builder*   _builder,
    struct dj_filter_operation* _op
)
{
    //   the operation is the builder's to dispose of: a builder already in
    // error, or a missing one, adds nothing
    if ( (!_builder) ||
         (_builder->error_code != 0) )
    {
        d_filter_operation_free(_op);
        free(_op);

        return _builder;
    }

    if (!d_internal_filter_chain_adopt(_builder->chain,
                                       _op))
    {
        _builder->error_code = -1;
    }

    return _builder;
}

/*
d_filter_builder_take_first
  Adds a take-first operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_take_first(
    struct dj_filter_builder* _builder,
    size_t                    _n
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_take_first(_n));
}

/*
d_filter_builder_take_last
  Adds a take-last operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_take_last(
    struct dj_filter_builder* _builder,
    size_t                    _n
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_take_last(_n));
}

/*
d_filter_builder_take_nth
  Adds a take-nth operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_take_nth(
    struct dj_filter_builder* _builder,
    size_t                    _n
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_take_nth(_n));
}

/*
d_filter_builder_skip_first
  Adds a skip-first operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_skip_first(
    struct dj_filter_builder* _builder,
    size_t                    _n
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_skip_first(_n));
}

/*
d_filter_builder_skip_last
  Adds a skip-last operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_skip_last(
    struct dj_filter_builder* _builder,
    size_t                    _n
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_skip_last(_n));
}

/*
d_filter_builder_where
  Adds a where (predicate) operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_where(
    struct dj_filter_builder* _builder,
    fn_predicate              _test
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_where(_test));
}

/*
d_filter_builder_where_context
  Adds a context-predicate operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_where_context(
    struct dj_filter_builder* _builder,
    fn_predicate              _test,
    void*                     _context
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_where_context(_test,
                                                                   _context));
}

/*
d_filter_builder_where_not
  Adds a negated predicate operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_where_not(
    struct dj_filter_builder* _builder,
    fn_predicate              _test
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_where_not(_test));
}

/*
d_filter_builder_range
  Adds a range operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_range(
    struct dj_filter_builder* _builder,
    size_t                    _start,
    size_t                    _end
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_range(_start,
                                                           _end));
}

/*
d_filter_builder_slice
  Adds a slice operation to the builder.
*/

/*
d_filter_builder_slice
  Adds a slice operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_slice(
    struct dj_filter_builder* _builder,
    size_t                    _start,
    size_t                    _end,
    size_t                    _step
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_slice(_start,
                                                           _end,
                                                           _step));
}

/*
d_filter_builder_distinct
  Adds a distinct operation to the builder.

Parameter(s):
  _builder: the builder.
  _cmp:     the comparator for detecting duplicates.
Return:
  The builder pointer for chaining.
*/
struct dj_filter_builder*
d_filter_builder_distinct(
    struct dj_filter_builder* _builder,
    fn_comparator_context     _comparator
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_distinct(_comparator));
}

/*
d_filter_builder_reverse
  Adds a reverse operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_reverse(
    struct dj_filter_builder* _builder
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_reverse());
}

/*
d_filter_builder_at
  Adds a single-index selection operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_at(
    struct dj_filter_builder* _builder,
    size_t                    _index
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_at(_index));
}

/*
d_filter_builder_at_indices
  Adds a multi-index selection operation to the builder.
*/
struct dj_filter_builder*
d_filter_builder_at_indices(
    struct dj_filter_builder* _builder,
    const size_t*             _indices,
    size_t                    _n
)
{
    return d_internal_filter_builder_add_op(_builder,
                                            d_filter_at_indices(_indices,
                                                                _n));
}

/*
d_filter_builder_build
  Finalizes the builder and returns the constructed chain. The builder no longer
owns the chain after this call.
*/
struct dj_filter_chain*
d_filter_builder_build(
    struct dj_filter_builder* _builder
)
{
    //   a chain that lacks the operation that failed is another filter: it
    // stays the builder's, which frees it
    if ( (!_builder) ||
         (_builder->error_code != 0) )
    {
        return NULL;
    }

    struct dj_filter_chain* chain = _builder->chain;
    _builder->chain = NULL;

    return chain;
}

/*
d_filter_builder_apply
  Finalizes the builder and applies the chain to input data.
*/
struct dj_filter_result*
d_filter_builder_apply(
    struct dj_filter_builder* _builder,
    const void*               _input,
    size_t                    _count,
    size_t                    _element_size
)
{

    struct dj_filter_result* result = malloc(sizeof(struct dj_filter_result));

    if (!result)
    {
        return NULL;
    }

    memset(result,
           0,
           sizeof(*result));

    if ( (!_builder) ||
         (!_builder->chain) )
    {
        result->status = D_FILTER_RESULT_INVALID;

        return result;
    }

    // a chain that lacks the operation that failed is another filter
    if (_builder->error_code != 0)
    {
        result->status = D_FILTER_RESULT_ERROR;

        return result;
    }

    // delegate to apply_chain which returns a pointer
    {

        struct dj_filter_result* chain_result =
            d_filter_apply_chain(_builder->chain,
                                 _input,
                                 _count,
                                 _element_size);

        if (!chain_result)
        {
            result->status = D_FILTER_RESULT_ERROR;

            return result;
        }

        // transfer ownership
        *(result) = *(chain_result);

        free(chain_result);
    }

    return result;
}

/*
d_filter_builder_has_error
  Tests whether the builder has encountered an error.
*/
bool
d_filter_builder_has_error(
    const struct dj_filter_builder* _builder
)
{
    if (!_builder)
    {
        return true;
    }

    return (_builder->error_code != 0);
}

/*
d_filter_builder_get_error_code
  Returns the builder's error code.
*/
int
d_filter_builder_get_error_code(
    const struct dj_filter_builder* _builder
)
{
    if (!_builder)
    {
        return -1;
    }

    return _builder->error_code;
}

/*
d_filter_builder_get_error_message
  Returns the builder's error message.
*/
char*
d_filter_builder_get_error_message(
    const struct dj_filter_builder* _builder
)
{
    if (!_builder)
    {
        return NULL;
    }

    return _builder->error_message;
}

/*
d_filter_builder_free
  Frees all resources owned by a filter builder.
*/
void
d_filter_builder_free(
    struct dj_filter_builder* _builder
)
{
    if (!_builder)
    {
        return;
    }

    if (_builder->chain)
    {
        d_filter_chain_free(_builder->chain);
    }

    if (_builder->error_message)
    {
        free(_builder->error_message);
    }

    free(_builder);

    return;
}
