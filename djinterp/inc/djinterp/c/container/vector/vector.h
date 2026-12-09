/*******************************************************************************
* djinterp [c][container]                                               vector.h
*
*   A `dj_vector` is a dynamically-resizable vector. This module provides a
* struct-based wrapper around the vector_common functions for convenient use.
*
* HOW TO USE
* ----------
*   Include vector.h for a growable array of elements of one size: d_vector_new
* (or _from_args) makes one; push_back, pop_front, set, erase and
* append_elements change it; back and the other accessors read it; d_vector_free
* releases it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it.
*
*
* path:      /inc/djinterp/c/container/vector/vector.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.30
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VECTOR
    ------
    1.  Macros
         1.  D_VECTOR_INIT
         2.  D_VECTOR_INIT_CAPACITY
         3.  dj_vector
    2.  Creation and initialization
    3.  Creation and initialization
         1.  d_vector_new
         2.  d_vector_new_default
         3.  d_vector_new_from_array
         4.  d_vector_new_from_args
         5.  d_vector_new_copy
         6.  d_vector_new_fill
    4.  Element access
         1.  d_vector_push_back
         2.  d_vector_push_front
         3.  d_vector_pop_back
         4.  d_vector_pop_front
         5.  d_vector_at
         6.  d_vector_front
         7.  d_vector_back
         8.  d_vector_data
         9.  d_vector_get
         10. d_vector_set
    5.  Insertion and removal
         1.  d_vector_insert_element
         2.  d_vector_insert_elements
         3.  d_vector_erase
         4.  d_vector_erase_through
         5.  d_vector_append_element
         6.  d_vector_append_elements
         7.  d_vector_append_vector
         8.  d_vector_prepend_element
         9.  d_vector_prepend_elements
         10. d_vector_prepend_vector
    6.  Search
         1.  d_vector_find
         2.  d_vector_find_last
         3.  d_vector_contains
         4.  d_vector_count_value
    7.  Capacity and state queries
         1.  d_vector_ensure_capacity
         2.  d_vector_is_empty
         3.  d_vector_is_full
         4.  d_vector_size
         5.  d_vector_capacity
         6.  d_vector_element_size
    8.  Mutation and reordering
         1.  d_vector_reserve
         2.  d_vector_grow
         3.  d_vector_maybe_shrink
         4.  d_vector_clear
         5.  d_vector_resize
         6.  d_vector_resize_fill
         7.  d_vector_swap
         8.  d_vector_reverse
         9.  d_vector_sort
    9.  Conversion and reporting
         1.  d_vector_shrink_to_fit
         2.  d_vector_copy_to
    10. Operations
         1.  d_vector_available
    11. Destruction
         1.  d_vector_free
         2.  d_vector_free_deep
*/

#ifndef DJINTERP_C_CONTAINER_VECTOR_H
#define DJINTERP_C_CONTAINER_VECTOR_H 1

// std
#include <math.h>    // fabs, sqrt
#include <stdarg.h>  // va_list, va_start, va_end (the source's)
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../dmacro.h"          // D_ARRAY_COUNT_T
#include "../../memory/dmemory.h"  // d_memcpy_s, d_memdup
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "./vector_common.h"       // _Static_assert, d_vector_common_init
#include "../container_codes.h"    // dj_container_status_t


#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN


//==============================================================================
// 1.  VECTOR
//==============================================================================


// 1.1    Macros
//------------------------------------------------------------------------------
// 1.1.1
// D_VECTOR_INIT
//   macro: brace initializer for a stack-allocated `dj_vector`. Backs the
// vector with a compound literal of `element_type` and sets `capacity` equal
// to `count`, so the vector starts full and cannot grow without first being
// given heap storage.
#define D_VECTOR_INIT(element_type, ...)                                       \
    {                                                                          \
        .elements     = (element_type[]){ __VA_ARGS__ },                       \
        .element_size = sizeof(element_type),                                  \
        .capacity     = D_ARRAY_COUNT_T(element_type,                          \
                                        __VA_ARGS__),                          \
        .count        = D_ARRAY_COUNT_T(element_type,                          \
                                        __VA_ARGS__)                           \
    }

// 1.1.2
// D_VECTOR_INIT_CAPACITY
//   macro: as D_VECTOR_INIT, but takes `initial_capacity` explicitly. The
// caller is responsible for the literal being large enough; a capacity above
// the number of arguments does not itself reserve storage.
#define D_VECTOR_INIT_CAPACITY(element_type,                                   \
                               initial_capacity,                               \
                               ...)                                            \
    {                                                                          \
        .elements     = (element_type[]){ __VA_ARGS__ },                       \
        .element_size = sizeof(element_type),                                  \
        .capacity     = initial_capacity,                                      \
        .count        = D_ARRAY_COUNT_T(element_type,                          \
                                        __VA_ARGS__)                           \
    }

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 1.1.3
// dj_vector
//   struct: a resizable array that stores its own element stride, so
// operations need not be told the element size. `capacity` is the allocated
// element count and `count` the number in use.
struct dj_vector
{
    void*  elements;
    size_t element_size;
    size_t capacity;
    size_t count;
};

// constructor functions

// 1.2    Creation and initialization
//------------------------------------------------------------------------------

// 1.3    Creation and initialization
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Creates a new generic `dj_vector` with the specified element size and
 *        initial capacity.
 *
 * @param[in]  _element_size      the size, in bytes, of each individual
 *                                element.
 * @param[in]  _initial_capacity  the initial capacity in number of elements.
 * @param[out] _out               receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_vector_new(
    size_t             _element_size,
    size_t             _initial_capacity,
    struct dj_vector** _out
);

// 1.3.2
/**
 * @brief Creates a new generic vector with the specified element size and
 *        default initial capacity.
 *
 * @param[in]  _element_size  size in bytes of each element.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT
 *         if an argument is outside its domain; NO_MEMORY if an allocation
 *         fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_new_default(
    size_t             _element_size,
    struct dj_vector** _out
);

// 1.3.3
/**
 * @brief Creates a new generic vector initialized with elements from a source
 *        array.
 *
 * @param[in]  _element_size  size in bytes of each element.
 * @param[in]  _source        pointer to array of elements to copy from.
 * @param[in]  _count         number of elements in the source array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_vector structure containing copies of the source elements;
 *         NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_new_from_array(
    size_t             _element_size,
    const void*        _source,
    size_t             _count,
    struct dj_vector** _out
);

// 1.3.4
/**
 * @brief Creates a new generic vector initialized with variadic arguments.
 *
 * @param[in]  _element_size  size in bytes of each element.
 * @param[in]  _arg_count     number of arguments that follow.
 * @param[out] _out           receives the result; must not be NULL.
 * @param[in]  ...            variadic arguments to initialize the vector with
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_vector_new_from_args(
    size_t             _element_size,
    size_t             _arg_count,
    struct dj_vector** _out,
    ...
);

// 1.3.5
/**
 * @brief Creates a new generic vector as a copy of an existing vector.
 *
 * @param[in]  _other  pointer to the source `dj_vector` to copy from.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_vector structure containing copies of the source elements;
 *         NULL_ARGUMENT if _other or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_vector_new_copy(
    const struct dj_vector* _other,
    struct dj_vector**      _out
);

// 1.3.6
/**
 * @brief Creates a new generic vector filled with a specified value.
 *
 * @param[in]  _element_size  size in bytes of each element.
 * @param[in]  _count         number of elements to create.
 * @param[in]  _value         pointer to value to fill the vector with.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_vector_new_fill(
    size_t             _element_size,
    size_t             _count,
    const void*        _value,
    struct dj_vector** _out
);

// 1.4    Element access
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Appends an element to the end of the vector.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _value   pointer to element value to append.
 * @return D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if
 *         _vector or _value is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit.
 */
dj_container_status_t
d_vector_push_back(
    struct dj_vector* _vector,
    const void*       _value
);

// 1.4.2
/**
 * @brief Prepends an element to the beginning of the vector.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _value   pointer to element value to prepend.
 * @return D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if
 *         _vector or _value is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit.
 */
dj_container_status_t
d_vector_push_front(
    struct dj_vector* _vector,
    const void*       _value
);

// 1.4.3
/**
 * @brief Removes and optionally returns the last element from the vector.
 *
 * @param[in,out] _vector     pointer to the `dj_vector` to modify.
 * @param[out]    _out_value  optional pointer to receive the removed element
 *                            (may be NULL).
 * @return D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; EMPTY if there is no element to give back.
 */
dj_container_status_t
d_vector_pop_back(
    struct dj_vector* _vector,
    void*             _out_value
);

// 1.4.4
/**
 * @brief Removes and optionally returns the first element from the vector.
 *
 * @param[in,out] _vector     pointer to the `dj_vector` to modify.
 * @param[out]    _out_value  optional pointer to receive the removed element
 *                            (may be NULL).
 * @return D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; EMPTY if there is no element to give back.
 */
dj_container_status_t
d_vector_pop_front(
    struct dj_vector* _vector,
    void*             _out_value
);

// 1.4.5
/**
 * @brief Returns a pointer to the element at the specified index.
 *
 * @param[in]  _vector  pointer to the `dj_vector` to access.
 * @param[in]  _index   index of element to retrieve (supports negative
 *                      indexing).
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the element;
 *         NULL_ARGUMENT if _vector or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; INDEX_RANGE if an index or a range is
 *         past the end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_at(
    const struct dj_vector* _vector,
    dj_index                _index,
    void**                  _out
);

// 1.4.6
/**
 * @brief Returns a pointer to the first element in the vector.
 *
 * @param[in]  _vector  pointer to the `dj_vector` to access.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the first element;
 *         NULL_ARGUMENT if _vector or _out is NULL; EMPTY if there is no
 *         element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_front(
    const struct dj_vector* _vector,
    void**                  _out
);

// 1.4.7
/**
 * @brief Returns a pointer to the last element in the vector.
 *
 * @param[in]  _vector  pointer to the `dj_vector` to access.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the last element;
 *         NULL_ARGUMENT if _vector or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; EMPTY if there is no element to give
 *         back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_back(
    const struct dj_vector* _vector,
    void**                  _out
);

// 1.4.8
/**
 * @brief Returns a pointer to the underlying array data.
 *
 * @param[in]  _vector  pointer to the `dj_vector` to access.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the underlying array;
 *         NULL_ARGUMENT if _vector or _out is NULL. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_vector_data(
    const struct dj_vector* _vector,
    void**                  _out
);

// 1.4.9
/**
 * @brief Copies the element at the specified index to the output buffer.
 *
 * @param[in]  _vector     pointer to the `dj_vector` to access.
 * @param[in]  _index      index of element to retrieve (supports negative
 *                         indexing).
 * @param[out] _out_value  pointer to buffer to receive the element.
 * @return D_CONTAINER_STATUS_OK if the element was copied; NULL_ARGUMENT if
 *         _vector or _out_value is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_vector_get(
    const struct dj_vector* _vector,
    dj_index                _index,
    void*                   _out_value
);

// 1.4.10
/**
 * @brief Sets the element at the specified index to a new value.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _index   index of element to set (supports negative indexing).
 * @param[in]     _value   pointer to new value to assign.
 * @return D_CONTAINER_STATUS_OK if the element was set; NULL_ARGUMENT if
 *         _vector or _value is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_vector_set(
    struct dj_vector* _vector,
    dj_index          _index,
    const void*       _value
);

// 1.5    Insertion and removal
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Inserts an element at the specified index.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _index   the element the new one goes before; -1 is the last
 *                         element, and the count (the end position) appends.
 * @param[in]     _value   pointer to element value to insert.
 * @return D_CONTAINER_STATUS_OK if the element was inserted; NULL_ARGUMENT if
 *         _vector or _value is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; INDEX_RANGE if an index or a range is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_vector_insert_element(
    struct dj_vector* _vector,
    dj_index          _index,
    const void*       _value
);

// 1.5.2
/**
 * @brief Inserts multiple elements at the specified index.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _index   the element the new one goes before; -1 is the last
 *                         element, and the count (the end position) appends.
 * @param[in]     _source  pointer to array of elements to insert.
 * @param[in]     _count   number of elements to insert.
 * @return D_CONTAINER_STATUS_OK if the elements were inserted; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_vector_insert_elements(
    struct dj_vector* _vector,
    dj_index          _index,
    const void*       _source,
    size_t            _count
);

// 1.5.3
/**
 * @brief Removes the element at the specified index.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _index   index of element to remove (supports negative
 *                         indexing).
 * @return D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_vector_erase(
    struct dj_vector* _vector,
    dj_index          _index
);

// 1.5.4
/**
 * @brief Removes elements in the specified index range [_start, _end].
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _start   the first index of the range; a negative index counts
 *                         from the end.
 * @param[in]     _end     the last index of the range, which is included; a
 *                         negative index counts from the end.
 * @return D_CONTAINER_STATUS_OK if the elements were removed; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_vector_erase_through(
    struct dj_vector* _vector,
    dj_index          _start,
    dj_index          _end
);

// 1.5.5
/**
 * @brief Appends a single element to the end of the vector.
 *
 * @param[in,out] _vector   pointer to the `dj_vector` to modify.
 * @param[in]     _element  pointer to element to append.
 * @return D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_append_element(
    struct dj_vector* _vector,
    const void*       _element
);

// 1.5.6
/**
 * @brief Appends multiple elements to the end of the vector.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _source  pointer to array of elements to append.
 * @param[in]     _count   number of elements to append.
 * @return D_CONTAINER_STATUS_OK if the elements were appended; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_append_elements(
    struct dj_vector* _vector,
    const void*       _source,
    size_t            _count
);

// 1.5.7
/**
 * @brief Appends all elements from a source vector to the destination vector.
 *
 * @param[in,out] _destination  pointer to the destination `dj_vector`.
 * @param[in]     _source       pointer to the source `dj_vector` to append
 *                              from.
 * @return D_CONTAINER_STATUS_OK if all elements were appended; NULL_ARGUMENT if
 *         _destination or _source is NULL; INVALID_ARGUMENT if the element
 *         sizes differ; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit.
 */
dj_container_status_t
d_vector_append_vector(
    struct dj_vector*       _destination,
    const struct dj_vector* _source
);

// 1.5.8
/**
 * @brief Prepends a single element to the beginning of the vector.
 *
 * @param[in,out] _vector   pointer to the `dj_vector` to modify.
 * @param[in]     _element  pointer to element to prepend.
 * @return D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_vector_prepend_element(
    struct dj_vector* _vector,
    const void*       _element
);

// 1.5.9
/**
 * @brief Prepends multiple elements to the beginning of the vector.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to modify.
 * @param[in]     _source  pointer to array of elements to prepend.
 * @param[in]     _count   number of elements to prepend.
 * @return D_CONTAINER_STATUS_OK if the elements were prepended; NULL_ARGUMENT
 *         if _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_vector_prepend_elements(
    struct dj_vector* _vector,
    const void*       _source,
    size_t            _count
);

// 1.5.10
/**
 * @brief Prepends all elements from a source vector to the destination vector.
 *
 * @param[in,out] _destination  pointer to the destination `dj_vector`.
 * @param[in]     _source       pointer to the source `dj_vector` to prepend
 *                              from.
 * @return D_CONTAINER_STATUS_OK if all elements were prepended; NULL_ARGUMENT
 *         if _destination or _source is NULL; INVALID_ARGUMENT if the element
 *         sizes differ; INDEX_RANGE if an index or a range is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_vector_prepend_vector(
    struct dj_vector*       _destination,
    const struct dj_vector* _source
);

// 1.6    Search
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Finds the first occurrence of a value using a comparator function.
 *
 * @param[in]  _vector      pointer to the `dj_vector` to search.
 * @param[in]  _value       pointer to value to search for.
 * @param[in]  _comparator  function to compare elements.
 * @param[out] _out         receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _vector, _comparator or _out is
 *         NULL; INVALID_ARGUMENT if an argument is outside its domain. On a
 *         failure or NO, *_out is 0.
 */
dj_container_status_t
d_vector_find(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator,
    size_t*                 _out
);

// 1.6.2
/**
 * @brief Finds the last occurrence of a value using a comparator function.
 *
 * @param[in]  _vector      pointer to the `dj_vector` to search.
 * @param[in]  _value       pointer to value to search for.
 * @param[in]  _comparator  function to compare elements.
 * @param[out] _out         receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence;
 *         NO if not found; NULL_ARGUMENT if _vector, _comparator or _out is
 *         NULL. On a failure or NO, *_out is 0.
 */
dj_container_status_t
d_vector_find_last(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator,
    size_t*                 _out
);

// 1.6.3
/**
 * @brief Checks if the vector contains a value using a comparator function.
 *
 * @param[in] _vector      pointer to the `dj_vector` to search.
 * @param[in] _value       pointer to value to search for.
 * @param[in] _comparator  function to compare elements.
 * @return D_CONTAINER_STATUS_OK if the value was found; NO if not;
 *         NULL_ARGUMENT if a required pointer is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain.
 */
dj_container_status_t
d_vector_contains(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator
);

// 1.6.4
/**
 * @brief Counts occurrences of a value using a comparator function.
 *
 * @param[in] _vector      pointer to the `dj_vector` to search.
 * @param[in] _value       pointer to value to count.
 * @param[in] _comparator  function to compare elements.
 * @return Number of occurrences, or 0 if not found or parameters are invalid.
 */
size_t
d_vector_count_value(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator
);

// 1.7    Capacity and state queries
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Ensures the vector has at least the required capacity.
 *
 * @param[in,out] _vector    pointer to the `dj_vector` to modify.
 * @param[in]     _required  minimum capacity required.
 * @return D_CONTAINER_STATUS_OK if sufficient capacity exists; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_ensure_capacity(
    struct dj_vector* _vector,
    size_t            _required
);

// 1.7.2
/**
 * @brief Checks if the vector contains no elements.
 *
 * @param[in] _vector  pointer to the `dj_vector` to query.
 * @return D_CONTAINER_STATUS_OK if the vector is empty; NO if not;
 *         NULL_ARGUMENT if _vector is NULL.
 */
dj_container_status_t
d_vector_is_empty(
    const struct dj_vector* _vector
);

// 1.7.3
/**
 * @brief Checks if the vector's count equals its capacity.
 *
 * @param[in] _vector  pointer to the `dj_vector` to query.
 * @return D_CONTAINER_STATUS_OK if count equals capacity; NO if not;
 *         NULL_ARGUMENT if _vector is NULL.
 */
dj_container_status_t
d_vector_is_full(
    const struct dj_vector* _vector
);

// 1.7.4
/**
 * @brief Returns the number of elements in the vector.
 *
 * @param[in] _vector  pointer to the `dj_vector` to query.
 * @return The number of elements, or 0 if _vector is NULL.
 */
size_t
d_vector_size(
    const struct dj_vector* _vector
);

// 1.7.5
/**
 * @brief Returns the current capacity of the vector.
 *
 * @param[in] _vector  pointer to the `dj_vector` to query.
 * @return The current capacity, or 0 if _vector is NULL.
 */
size_t
d_vector_capacity(
    const struct dj_vector* _vector
);

// 1.7.6
/**
 * @brief Returns the size in bytes of each element.
 *
 * @param[in] _vector  pointer to the `dj_vector` to query.
 * @return The element size, or 0 if _vector is NULL.
 */
size_t
d_vector_element_size(
    const struct dj_vector* _vector
);

// 1.8    Mutation and reordering
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Reserves storage for at least the specified number of elements.
 *
 * @param[in,out] _vector        pointer to the `dj_vector` to modify.
 * @param[in]     _new_capacity  minimum capacity to reserve.
 * @return D_CONTAINER_STATUS_OK if reservation was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_reserve(
    struct dj_vector* _vector,
    size_t            _new_capacity
);

// 1.8.2
/**
 * @brief Grows the vector's capacity using the default growth factor.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to grow.
 * @return D_CONTAINER_STATUS_OK if growth was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_grow(
    struct dj_vector* _vector
);

// 1.8.3
/**
 * @brief Shrinks the vector's capacity if usage is below the shrink threshold.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to potentially shrink.
 * @return D_CONTAINER_STATUS_OK if operation completed (shrink may;
 *         NULL_ARGUMENT if _vector is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain.
 */
dj_container_status_t
d_vector_maybe_shrink(
    struct dj_vector* _vector
);

// 1.8.4
/**
 * @brief Removes all elements from the vector without deallocating storage.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to clear.
 */
void
d_vector_clear(
    struct dj_vector* _vector
);

// 1.8.5
/**
 * @brief Resizes the vector to contain exactly _new_count elements. New
 *        elements are zero-initialized.
 *
 * @param[in,out] _vector     pointer to the `dj_vector` to resize.
 * @param[in]     _new_count  new number of elements.
 * @return D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_resize(
    struct dj_vector* _vector,
    size_t            _new_count
);

// 1.8.6
/**
 * @brief Resizes the vector to contain exactly _new_count elements. New
 *        elements are initialized to the specified fill value.
 *
 * @param[in,out] _vector      pointer to the `dj_vector` to resize.
 * @param[in]     _new_count   new number of elements.
 * @param[in]     _fill_value  pointer to value to fill new elements with.
 * @return D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_resize_fill(
    struct dj_vector* _vector,
    size_t            _new_count,
    const void*       _fill_value
);

// 1.8.7
/**
 * @brief Swaps two elements in the vector.
 *
 * @param[in,out] _vector   pointer to the `dj_vector` to modify.
 * @param[in]     _index_a  index of first element (supports negative indexing).
 * @param[in]     _index_b  index of second element (supports negative
 *                          indexing).
 * @return D_CONTAINER_STATUS_OK if swap was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails.
 */
dj_container_status_t
d_vector_swap(
    struct dj_vector* _vector,
    dj_index          _index_a,
    dj_index          _index_b
);

// 1.8.8
/**
 * @brief Reverses the order of elements in the vector.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to reverse.
 * @return D_CONTAINER_STATUS_OK if reverse was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_vector_reverse(
    struct dj_vector* _vector
);

// 1.8.9
/**
 * @brief Sorts the elements in the vector using the provided comparator.
 *
 * @param[in,out] _vector      pointer to the `dj_vector` to sort.
 * @param[in]     _comparator  function to compare elements.
 */
void
d_vector_sort(
    struct dj_vector* _vector,
    fn_comparator     _comparator
);

// 1.9    Conversion and reporting
//------------------------------------------------------------------------------
// 1.9.1
/**
 * @brief Reduces capacity to match the current count.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to shrink.
 * @return D_CONTAINER_STATUS_OK if shrink was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_shrink_to_fit(
    struct dj_vector* _vector
);

// 1.9.2
/**
 * @brief Copies the vector's elements to a destination buffer.
 *
 * @param[in]     _vector         pointer to the source `dj_vector`.
 * @param[in,out] _destination    pointer to destination buffer.
 * @param[in]     _dest_capacity  capacity of destination buffer (in elements).
 * @return D_CONTAINER_STATUS_OK if copy was successful; NULL_ARGUMENT if
 *         _vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_vector_copy_to(
    const struct dj_vector* _vector,
    void*                   _destination,
    size_t                  _dest_capacity
);

// 1.10   Operations
//------------------------------------------------------------------------------
// 1.10.1
/**
 * @brief Returns the number of elements that can be added without reallocation.
 *
 * @param[in] _vector  pointer to the `dj_vector` to query.
 * @return The number of available slots, or 0 if _vector is NULL.
 */
size_t
d_vector_available(
    const struct dj_vector* _vector
);

// 1.11   Destruction
//------------------------------------------------------------------------------
// 1.11.1
/**
 * @brief Deallocates a vector and its internal storage.
 *
 * @param[in,out] _vector  pointer to the `dj_vector` to deallocate.
 */
void
d_vector_free(
    struct dj_vector* _vector
);

// 1.11.2
/**
 * @brief Deallocates a vector, its internal storage, and all pointed-to
 *        objects. This function treats each element as a pointer and frees what
 *        it points to.
 *
 * @param[in,out] _vector   pointer to the `dj_vector` to deallocate.
 * @param[in]     _free_fn  function to use for freeing each pointed-to object.
 */
void
d_vector_free_deep(
    struct dj_vector* _vector,
    fn_free           _free_fn
);

#endif  // DJINTERP_C_CONTAINER_VECTOR_H
