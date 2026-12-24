/*******************************************************************************
* djinterp [container]                                                   array.h
*
* djinterp array container module
*   A safe fixed-size array container for arrays that will be resized
* infrequently or not at all.
*
*   Includes:
*   - macro initializers for stack-allocated literals
*   - heap-backed constructors:
*     - args, buffers, slices, ranges and merges
*   - manipulation functions:
*     - append, insert, prepend
*     - resizing (amount or factor)
*     - shifting (left, right, circular)
*     - reverse
*     - sort
*
*   See also:
*   - array_sorted.h   - for a sorted array container
*   - circular_array.h - for a circular array container
*   - ptr_array.h      - for an array container containing only pointers
*
*  For the dynamic array equivalents of the above containers, please consider:
*
* HOW TO USE
* ----------
*   Include array.h for a fixed-size array of elements of one size: d_array_new
* and its _from_, _copy, _fill, _merge and _slice forms make one (the _s forms
* make a dj_array_s, which also keeps its size), the manipulation functions
* append, insert, prepend, resize and remove, and d_array_free releases it.
* Every call that can fail returns a dj_container_status_t, its result through
* an out-parameter.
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
* path:      /inc/djinterp/c/container/array/array.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.30
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ARRAY
    -----
    1.  Macros
         1.  D_ARRAY_INIT
         2.  D_ARRAY_S_INIT
         3.  dj_array
    2.  The dj_array creation functions
         1.  d_array_new
         2.  d_array_new_default_size
         3.  d_array_new_from_arr
         4.  d_array_new_from_args
         5.  d_array_new_copy
         6.  d_array_new_copy_through
         7.  d_array_new_copy_through_reverse
         8.  d_array_new_fill
         9.  d_array_new_merge
         10. d_array_new_slice
         11. d_array_new_slice_reverse
         12. d_array_new_slice_through
         13. d_array_new_slice_through_reverse
    3.  The dj_array_s creation functions
         1.  d_array_s_new
         2.  d_array_s_new_default_size
         3.  d_array_s_new_from_arr
         4.  d_array_s_new_from_args
         5.  d_array_s_new_copy
         6.  d_array_s_new_copy_through
         7.  d_array_s_new_copy_through_reverse
         8.  d_array_s_new_fill
         9.  d_array_s_new_merge
         10. d_array_s_new_slice
         11. d_array_s_new_slice_reverse
         12. d_array_s_new_slice_through
         13. d_array_s_new_slice_through_reverse
    4.  The dj_array manipulation functions
         1.  d_array_append_element
         2.  d_array_append_elements
         3.  d_array_append_array
         4.  d_array_contains
         5.  d_array_fill
         6.  d_array_find
         7.  d_array_insert_element
         8.  d_array_insert_elements
         9.  d_array_insert_array
         10. d_array_is_empty
         11. d_array_prepend_element
         12. d_array_prepend_elements
         13. d_array_prepend_array
         14. d_array_resize_amount
         15. d_array_resize_factor
         16. d_array_reverse
         17. d_array_shift_left
         18. d_array_shift_left_circular
         19. d_array_shift_right
         20. d_array_shift_right_circular
         21. d_array_slice
         22. d_array_slice_range
         23. d_array_sort
    5.  Memory management
         1.  d_array_free
         2.  d_array_s_free
*/

#ifndef DJINTERP_C_CONTAINER_ARRAY_H
#define DJINTERP_C_CONTAINER_ARRAY_H 1

// std
#include <math.h>    // fabs, sqrt
#include <stdarg.h>  // va_list, va_start, va_end (the source's)
#include <stdlib.h>  // size_t
#include <string.h>  // memcmp (the source's)
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../dmacro.h"          // D_ARRAY_COUNT_T
#include "../../memory/dmemory.h"  // d_memcpy_s, d_memdup
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "./array_common.h"        // d_array_common_init_sized
#include "../container_codes.h"    // dj_container_status_t


D_EXTERN_C_BEGIN

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN


//==============================================================================
// 1.  ARRAY
//==============================================================================

// 1.1    Macros
//------------------------------------------------------------------------------
// 1.1.1
// D_ARRAY_INIT
//   macro: brace initializer for a stack-allocated `dj_array`. Sets `count`
// from the number of variadic arguments and points `elements` at a compound
// literal of `element_type`; the literal has automatic storage, so the array
// must not outlive the enclosing scope.
//   Example: struct dj_array arr = D_ARRAY_INIT(int, 1, 2, 3, 4, 5);
#define D_ARRAY_INIT(element_type, ...)                                        \
    {                                                                          \
        .count    = D_ARRAY_COUNT_T(element_type,                              \
                                    __VA_ARGS__),                              \
        .elements = (element_type[]){ __VA_ARGS__ }                            \
    }

// 1.1.2
// D_ARRAY_S_INIT
//   macro: brace initializer for a stack-allocated `dj_array_s`. As
// D_ARRAY_INIT, but also records `sizeof(element_type)` in `element_size`, so
// the resulting array carries its own stride and need not be told it again.
//   Example: struct dj_array_s arr = D_ARRAY_S_INIT(int, 1, 2, 3, 4, 5);
#define D_ARRAY_S_INIT(element_type, ...)                                      \
    {                                                                          \
        .count        = D_ARRAY_COUNT_T(element_type,                          \
                                        __VA_ARGS__),                          \
        .elements     = (element_type[]){ __VA_ARGS__ },                       \
        .element_size = sizeof(element_type)                                   \
    }

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 1.1.3
// dj_array
//   struct: a fixed-size array that carries its own length. The element stride
// is NOT stored, so every operation takes `_element_size` from the caller; use
// `dj_array_s` when the stride should travel with the array.
struct dj_array
{
    size_t count;       // number of elements currently held
    void*  elements;    // contiguous element storage, or NULL when empty
};
// dj_array_s
//   struct: a `dj_array` that also stores its element stride, so the size need
// not be supplied at each call. Layout matches `dj_array` in its first two
// members, so an `_s` array may be read through a `dj_array*`.
struct dj_array_s
{
    size_t count;           // number of elements currently held
    void*  elements;        // contiguous element storage, or NULL when empty
    size_t element_size;    // stride in bytes of a single element
};

// 1.2    The dj_array creation functions
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Allocates and initializes a new `dj_array` with specified element size
 *        and capacity.
 *
 * @param[in]  _element_size  size, in bytes, of each individual element to be
 *                            stored in the `dj_array`.
 * @param[in]  _initial_size  initial capacity to allocate for the array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_array_new(
    size_t            _element_size,
    size_t            _initial_size,
    struct dj_array** _out
);

// 1.2.2
/**
 * @brief Allocates and initializes a new `dj_array` with default capacity.
 *
 * @param[in]  _element_size  size in bytes of each element to be stored in the
 *                            array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_array_new_default_size(
    size_t            _element_size,
    struct dj_array** _out
);

// 1.2.3
/**
 * @brief Allocates and initializes a new `dj_array` by copying data from an
 *        existing array.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _source        pointer to the source array data to copy from.
 * @param[in]  _source_count  number of elements in the source array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_new_from_arr(
    size_t            _element_size,
    const void*       _source,
    size_t            _source_count,
    struct dj_array** _out
);

// 1.2.4
/**
 * @brief Allocates and initializes a new dj_array from variadic arguments.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _arg_count     number of variadic arguments to process.
 * @param[out] _out           receives the result; must not be NULL.
 * @param[in]  ...            variadic arguments containing the element data.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_array_new_from_args(
    size_t            _element_size,
    size_t            _arg_count,
    struct dj_array** _out,
    ...
);

// 1.2.5
/**
 * @brief Allocates and initializes a new dj_array by copying another dj_array.
 *
 * @param[in]  _source        pointer to the dj_array to copy from.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array copy; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_array_new_copy(
    const struct dj_array* _source,
    size_t                 _element_size,
    struct dj_array**      _out
);

// 1.2.6
/**
 * @brief Allocates and initializes a new dj_array by copying a range from
 *        another dj_array.
 *
 * @param[in]  _source        pointer to the dj_array to copy from.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array copy; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_new_copy_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
);

// 1.2.7
/**
 * @brief Allocates and initializes a new dj_array by copying a range from
 *        another dj_array in reverse order.
 *
 * @param[in]  _source        pointer to the dj_array to copy from.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         reversed dj_array copy; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_new_copy_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
);

// 1.2.8
/**
 * @brief Allocates and initializes a new dj_array filled with copies of a given
 *        value.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _initial_size  initial capacity and number of elements.
 * @param[in]  _value         pointer to the value to fill the array with.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         filled dj_array; NULL_ARGUMENT if _value or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_array_new_fill(
    size_t            _element_size,
    size_t            _initial_size,
    const void*       _value,
    struct dj_array** _out
);

// 1.2.9
/**
 * @brief Allocates and initializes a new dj_array by merging multiple arrays.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _count         number of arrays to merge.
 * @param[out] _out           receives the result; must not be NULL.
 * @param[in]  ...            variadic arguments containing pointers to dj_array
 *                            structures.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         merged dj_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_array_new_merge(
    size_t            _element_size,
    size_t            _count,
    struct dj_array** _out,
    ...
);

// 1.2.10
/**
 * @brief Allocates and initializes a new dj_array as a slice starting from the
 *        specified index.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the position the slice starts at, from 0 to the
 *                            source's count (supports negative indexing); from
 *                            the end, the slice is empty.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_new_slice(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array**      _out
);

// 1.2.11
/**
 * @brief Allocates and initializes a new dj_array as a reversed slice starting
 *        from the specified index.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the position the slice starts at, from 0 to the
 *                            source's count (supports negative indexing); from
 *                            the end, the slice is empty.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         reversed dj_array slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_new_slice_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array**      _out
);

// 1.2.12
/**
 * @brief Allocates and initializes a new dj_array as a slice within the
 *        specified range.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_new_slice_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
);

// 1.2.13
/**
 * @brief Allocates and initializes a new dj_array as a reversed slice within
 *        the specified range.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         reversed dj_array slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_new_slice_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
);

// 1.3    The dj_array_s creation functions
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Allocates and initializes a new dj_array_s with specified element size
 *        and capacity.
 *
 * @param[in]  _element_size  size in bytes of each element to be stored in the
 *                            array.
 * @param[in]  _initial_size  initial capacity to allocate for the array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_array_s_new(
    size_t              _element_size,
    size_t              _initial_size,
    struct dj_array_s** _out
);

// 1.3.2
/**
 * @brief Allocates and initializes a new dj_array_s with default capacity.
 *
 * @param[in]  _element_size  size in bytes of each element to be stored in the
 *                            array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_array_s_new_default_size(
    size_t              _element_size,
    struct dj_array_s** _out
);

// 1.3.3
/**
 * @brief Allocates and initializes a new dj_array_s by copying data from an
 *        existing array.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _source        pointer to the source array data to copy from.
 * @param[in]  _source_count  number of elements in the source array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_array_s_new_from_arr(
    size_t              _element_size,
    const void*         _source,
    size_t              _source_count,
    struct dj_array_s** _out
);

// 1.3.4
/**
 * @brief Allocates and initializes a new dj_array_s from variadic arguments.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _arg_count     number of variadic arguments to process.
 * @param[out] _out           receives the result; must not be NULL.
 * @param[in]  ...            variadic arguments containing the element data.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_array_s_new_from_args(
    size_t              _element_size,
    size_t              _arg_count,
    struct dj_array_s** _out,
    ...
);

// 1.3.5
/**
 * @brief Allocates and initializes a new dj_array_s by copying from a dj_array.
 *
 * @param[in]  _source        pointer to the dj_array to copy from.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s copy; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_array_s_new_copy(
    const struct dj_array* _source,
    size_t                 _element_size,
    struct dj_array_s**    _out
);

// 1.3.6
/**
 * @brief Allocates and initializes a new `dj_array_s` by copying a range from
 *        another `dj_array`.
 *
 * @param[in]  _source        pointer to the dj_array to copy from.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s copy; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_s_new_copy_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
);

// 1.3.7
/**
 * @brief Allocates and initializes a new dj_array_s by copying a range from
 *        another dj_array in reverse order.
 *
 * @param[in]  _source        pointer to the dj_array to copy from.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         reversed dj_array_s copy; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_s_new_copy_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
);

// 1.3.8
/**
 * @brief Allocates and initializes a new `dj_array_s` filled with copies of a
 *        given value.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _initial_size  initial capacity and number of elements.
 * @param[in]  _value         pointer to the value to fill the array with.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         filled dj_array_s; NULL_ARGUMENT if _value or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_array_s_new_fill(
    size_t              _element_size,
    size_t              _initial_size,
    const void*         _value,
    struct dj_array_s** _out
);

// 1.3.9
/**
 * @brief Allocates and initializes a new dj_array_s by merging multiple
 *        dj_array_s structures. All source arrays must have the same
 *        element_size as the target.
 *
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _count         number of arrays to merge.
 * @param[out] _out           receives the result; must not be NULL.
 * @param[in]  ...            variadic arguments containing pointers to
 *                            dj_array_s structures.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         merged dj_array_s; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0 or the element sizes differ; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_array_s_new_merge(
    size_t              _element_size,
    size_t              _count,
    struct dj_array_s** _out,
    ...
);

// 1.3.10
/**
 * @brief Allocates and initializes a new `dj_array_s` as a slice starting from
 *        the specified index.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the position the slice starts at, from 0 to the
 *                            source's count (supports negative indexing); from
 *                            the end, the slice is empty.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_s_new_slice(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array_s**    _out
);

// 1.3.11
/**
 * @brief Allocates and initializes a new dj_array_s as a reversed slice
 *        starting from the specified index.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the position the slice starts at, from 0 to the
 *                            source's count (supports negative indexing); from
 *                            the end, the slice is empty.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         reversed dj_array_s slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_s_new_slice_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array_s**    _out
);

// 1.3.12
/**
 * @brief Allocates and initializes a new dj_array_s as a slice within the
 *        specified range.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_array_s slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_s_new_slice_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
);

// 1.3.13
/**
 * @brief Allocates and initializes a new dj_array_s as a reversed slice within
 *        the specified range.
 *
 * @param[in]  _source        pointer to the source dj_array.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _start         the first index of the range; a negative index
 *                            counts from the end.
 * @param[in]  _end           the last index of the range, which is included; a
 *                            negative index counts from the end.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         reversed dj_array_s slice; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
 *         range is past the end; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_s_new_slice_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
);

// 1.4    The dj_array manipulation functions
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Appends a single element to the end of the array.
 *
 * @param[in,out] _array         pointer to the dj_array to modify.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _element       pointer to the element to append.
 * @return D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if
 *         _array or _element is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_array_append_element(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _element
);

// 1.4.2
/**
 * @brief Appends multiple elements to the end of the array.
 *
 * @param[in,out] _array         pointer to the dj_array to modify.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _elements      pointer to the elements to append.
 * @param[in]     _count         number of elements to append.
 * @return D_CONTAINER_STATUS_OK if the elements were appended; NULL_ARGUMENT if
 *         _array or _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_array_append_elements(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _elements,
    size_t           _count
);

// 1.4.3
/**
 * @brief Appends all elements from another array.
 *
 * @param[in,out] _array         pointer to the destination dj_array.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        pointer to the source array elements.
 * @param[in]     _count         number of elements in the source array.
 * @param[in]     _index         index where to insert the source array (unused
 *                               in append).
 * @return D_CONTAINER_STATUS_OK if the array was appended; NULL_ARGUMENT if
 *         _array or _source is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_array_append_array(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _source,
    size_t           _count,
    dj_index         _index
);

// 1.4.4
/**
 * @brief Checks if the given `dj_array` contains a specific value. Uses
 *        byte-by-byte comparison (memcmp) to find the value.
 *
 * @param[in] _array         pointer to the `dj_array` to search.
 * @param[in] _element_size  the size, in bytes, of each individual element.
 * @param[in] _value         pointer to the value to search for.
 * @return D_CONTAINER_STATUS_OK if the value was found in the array; NO if not;
 *         NULL_ARGUMENT if _array or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0.
 */
dj_container_status_t
d_array_contains(
    const struct dj_array* _array,
    size_t                 _element_size,
    const void*            _value
);

// 1.4.5
/**
 * @brief Fills the entire `dj_array` with copies of the specified element.
 *
 * @param[in,out] _array         pointer to the dj_array to fill.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _fill_element  pointer to the element to fill the array with.
 * @return D_CONTAINER_STATUS_OK if the array was filled; NULL_ARGUMENT if
 *         _array or _fill_element is NULL; INVALID_ARGUMENT if _element_size is
 *         0.
 */
dj_container_status_t
d_array_fill(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _fill_element
);

// 1.4.6
/**
 * @brief Finds the index of the first occurrence of a specific value. Uses
 *        byte-by-byte comparison (memcmp) to find the value.
 *
 * @param[in,out] _array         pointer to the dj_array to search.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to the value to search for.
 * @param[out]    _out           receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence
 *         of the value; NO if not found; NULL_ARGUMENT if _array, _value or
 *         _out is NULL; INVALID_ARGUMENT if _element_size is 0. On a failure or
 *         NO, *_out is 0.
 */
dj_container_status_t
d_array_find(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _value,
    size_t*          _out
);

// 1.4.7
/**
 * @brief Inserts a single element at the specified index.
 *
 * @param[in,out] _array         pointer to the dj_array to modify.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _element       pointer to the element to insert.
 * @param[in]     _index         index where to insert the element (supports
 *                               negative indexing).
 * @return D_CONTAINER_STATUS_OK if the element was inserted; NULL_ARGUMENT if
 *         _array or _element is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit.
 */
dj_container_status_t
d_array_insert_element(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _element,
    dj_index         _index
);

// 1.4.8
/**
 * @brief Inserts multiple elements at the specified index.
 *
 * @param[in,out] _array         pointer to the dj_array to modify.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _elements      pointer to the elements to insert.
 * @param[in]     _count         number of elements to insert.
 * @param[in]     _index         index where to insert the elements (supports
 *                               negative indexing).
 * @return D_CONTAINER_STATUS_OK if the elements were inserted; NULL_ARGUMENT if
 *         _array or _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit.
 */
dj_container_status_t
d_array_insert_elements(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _elements,
    size_t           _count,
    dj_index         _index
);

// 1.4.9
/**
 * @brief Inserts all elements from another array at the specified index.
 *
 * @param[in,out] _destination   pointer to the destination dj_array.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        pointer to the source dj_array to insert from.
 * @param[in]     _index         index where to insert the source array
 *                               (supports negative indexing).
 * @return D_CONTAINER_STATUS_OK if the array was inserted; NULL_ARGUMENT if
 *         _destination or _source is NULL; INVALID_ARGUMENT if _element_size is
 *         0; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_insert_array(
    struct dj_array*       _destination,
    size_t                 _element_size,
    const struct dj_array* _source,
    dj_index               _index
);

// 1.4.10
/**
 * @brief Checks if the array is empty.
 *
 * @param[in] _array  pointer to the dj_array to check.
 * @return D_CONTAINER_STATUS_OK if the array is empty (count is 0); NO if not;
 *         NULL_ARGUMENT if _array is NULL.
 */
dj_container_status_t
d_array_is_empty(
    const struct dj_array* _array
);

// 1.4.11
/**
 * @brief Prepends a single element to the beginning of the array.
 *
 * @param[in,out] _array         pointer to the dj_array to modify.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _element       pointer to the element to prepend.
 * @return D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if
 *         _array or _element is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit.
 */
dj_container_status_t
d_array_prepend_element(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _element
);

// 1.4.12
/**
 * @brief Prepends multiple elements to the beginning of the array.
 *
 * @param[in,out] _array         pointer to the dj_array to modify.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _elements      pointer to the elements to prepend.
 * @param[in]     _count         number of elements to prepend.
 * @return D_CONTAINER_STATUS_OK if the elements were prepended; NULL_ARGUMENT
 *         if _array or _elements is NULL; INVALID_ARGUMENT if _element_size is
 *         0; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_prepend_elements(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _elements,
    size_t           _count
);

// 1.4.13
/**
 * @brief Prepends all elements from another array to the beginning.
 *
 * @param[in,out] _destination   pointer to the destination dj_array.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        pointer to the source dj_array to prepend from.
 * @return D_CONTAINER_STATUS_OK if the array was prepended; NULL_ARGUMENT if
 *         _destination or _source is NULL; INVALID_ARGUMENT if _element_size is
 *         0; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_prepend_array(
    struct dj_array*       _destination,
    size_t                 _element_size,
    const struct dj_array* _source
);

// 1.4.14
/**
 * @brief Resizes the array by a specific amount (positive to grow, negative to
 *        shrink). Its storage is resized with it, and new elements are zeros.
 *
 * @param[in,out] _array         pointer to the dj_array to resize.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        amount to resize by (positive to grow, negative
 *                               to shrink).
 * @return D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if
 *         _array is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE
 *         if an index or a range is past the end; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_array_resize_amount(
    struct dj_array* _array,
    size_t           _element_size,
    ssize_t          _amount
);

// 1.4.15
/**
 * @brief Resizes the array by a multiplicative factor. Its storage is resized
 *        with it, and new elements are zeros.
 *
 * @param[in,out] _array         pointer to the dj_array to resize.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _factor        multiplicative factor to resize by.
 * @return D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if
 *         _array is NULL; INVALID_ARGUMENT if _element_size is 0 or _factor is
 *         not above 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit.
 */
dj_container_status_t
d_array_resize_factor(
    struct dj_array* _array,
    size_t           _element_size,
    double           _factor
);

// 1.4.16
/**
 * @brief Reverses the order of elements in the array.
 *
 * @param[in,out] _array         pointer to the dj_array to reverse.
 * @param[in]     _element_size  size in bytes of each element.
 * @return D_CONTAINER_STATUS_OK if the array was reversed; NULL_ARGUMENT if
 *         _array is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_array_reverse(
    struct dj_array* _array,
    size_t           _element_size
);

// 1.4.17
/**
 * @brief Shifts elements in the dj_array to the left (lossy operation).
 *
 * @param[in,out] _array         pointer to the dj_array to shift.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift left.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _array is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE
 *         if an index or a range is past the end.
 */
dj_container_status_t
d_array_shift_left(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
);

// 1.4.18
/**
 * @brief Shifts elements in the dj_array to the left in a circular fashion.
 *
 * @param[in,out] _array         pointer to the dj_array to shift.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift left.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _array is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_shift_left_circular(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
);

// 1.4.19
/**
 * @brief Shifts elements in the dj_array to the right (lossy operation).
 *
 * @param[in,out] _array         pointer to the dj_array to shift.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift right.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _array is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE
 *         if an index or a range is past the end.
 */
dj_container_status_t
d_array_shift_right(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
);

// 1.4.20
/**
 * @brief Shifts elements in the dj_array to the right in a circular fashion.
 *
 * @param[in,out] _array         pointer to the dj_array to shift.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift right.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _array is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_shift_right_circular(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
);

// 1.4.21
/**
 * @brief Creates a copy of the elements from a position to the end of the
 *        array.
 *
 * @param[in,out] _source        pointer to the source array elements; may be
 *                               NULL when _length is 0.
 * @param[in]     _length        length of the source array.
 * @param[in]     _index         the position the slice starts at, from 0 to
 *                               _length; a negative position counts back from
 *                               the end.
 * @param[in]     _element_size  size in bytes of each element.
 * @param[out]    _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the sliced elements, or
 *         NULL for an empty slice (_index at the end); NULL_ARGUMENT if _out is
 *         NULL, or _source is NULL and _length is not 0; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if _index is past either end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_array_slice(
    void*    _source,
    size_t   _length,
    dj_index _index,
    size_t   _element_size,
    void**   _out
);

// 1.4.22
/**
 * @brief Creates a copy of the elements between two positions, from _start up
 *        to, but not including, _end.
 *
 * @param[in,out] _source        pointer to the source array elements; may be
 *                               NULL when _length is 0.
 * @param[in]     _length        length of the source array.
 * @param[in]     _start         the position the slice starts at, from 0 to
 *                               _length; a negative position counts back from
 *                               the end.
 * @param[in]     _end           the position the slice ends at, from _start to
 *                               _length; a negative position counts back from
 *                               the end.
 * @param[in]     _element_size  size in bytes of each element.
 * @param[out]    _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the sliced elements, or
 *         NULL for an empty slice (_start at _end); NULL_ARGUMENT if _out is
 *         NULL, or _source is NULL and _length is not 0; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if _start or _end is past either end,
 *         or _end is before _start; NO_MEMORY if an allocation fails; OVERFLOW
 *         if a size computed from a count does not fit. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_array_slice_range(
    void*    _source,
    size_t   _length,
    dj_index _start,
    dj_index _end,
    size_t   _element_size,
    void**   _out
);

// 1.4.23
/**
 * @brief Sorts the elements in the array using the provided comparator
 *        function.
 *
 * @param[in,out] _array         pointer to the dj_array to sort.
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _comparator    function to compare two elements.
 */
void
d_array_sort(
    struct dj_array* _array,
    size_t           _element_size,
    fn_comparator    _comparator
);

// 1.5    Memory management
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Frees the memory associated with this dj_array. Note that this will
 *        free all memory held by this dj_array, but may not free the memory
 *        associated with the array's elements themselves if they contain
 *        pointers; the caller is responsible for avoiding memory leaks by
 *        freeing such elements first if applicable.
 *
 * @param[in,out] _array  the dj_array being freed.
 */
void
d_array_free(
    struct dj_array* _array
);

// 1.5.2
/**
 * @brief Frees the memory associated with this dj_array_s. Note that this will
 *        free all memory held by this dj_array_s, but may not free the memory
 *        associated with the array's elements themselves if they contain
 *        pointers; the caller is responsible for avoiding memory leaks by
 *        freeing such elements first if applicable.
 *
 * @param[in,out] _array  the dj_array_s being freed.
 */
void
d_array_s_free(
    struct dj_array_s* _array
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_ARRAY_H
