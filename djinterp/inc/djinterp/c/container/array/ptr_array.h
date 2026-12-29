/*******************************************************************************
* djinterp [container]                                               ptr_array.h
*
* A `dj_array` is a dynamically-resizable array.
* Does not allow NULL-elements.
*
* HOW TO USE
* ----------
*   Include ptr_array.h for an array of pointers: d_ptr_array_new (or
* _from_args, _slice) makes one, the append, insert and prepend calls add
* pointers, d_ptr_array_find searches, d_ptr_array_reverse reorders, and the
* free calls release the array and, if asked, what it points to.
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
* path:      /inc/djinterp/c/container/array/ptr_array.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.29
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PTR ARRAY
    ---------
    1.  Macros
         1.  D_PTR_ARRAY_INIT
         2.  dj_ptr_array
    2.  Creation and initialization
         1.  d_ptr_array_new
         2.  d_ptr_array_new_default_size
         3.  d_ptr_array_new_from_arr
         4.  d_ptr_array_new_from_args
         5.  d_ptr_array_new_copy
         6.  d_ptr_array_new_merge
         7.  d_ptr_array_new_slice
         8.  d_ptr_array_new_slice_through
    3.  Insertion and removal
         1.  d_ptr_array_append_element
         2.  d_ptr_array_append_elements
         3.  d_ptr_array_append_array
         4.  d_ptr_array_insert_element
         5.  d_ptr_array_insert_elements
         6.  d_ptr_array_insert_array
         7.  d_ptr_array_prepend_element
         8.  d_ptr_array_prepend_elements
         9.  d_ptr_array_prepend_array
    4.  Search
         1.  d_ptr_array_contains
         2.  d_ptr_array_find
    5.  Capacity and state queries
         1.  d_ptr_array_is_empty
    6.  Mutation and reordering
         1.  d_ptr_array_fill
         2.  d_ptr_array_reverse
         3.  d_ptr_array_resize_amount
         4.  d_ptr_array_resize_factor
         5.  d_ptr_array_sort
    7.  Destruction
         1.  d_ptr_array_free
         2.  d_ptr_array_deep_free
*/

#ifndef DJINTERP_C_CONTAINER_ARRAY_PTR_ARRAY_H
#define DJINTERP_C_CONTAINER_ARRAY_PTR_ARRAY_H 1

// std
#include <math.h>    // fabs, sqrt
#include <stdarg.h>  // va_list, va_start, va_end (the source's)
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../dmacro.h"          // D_VARG_COUNT, D_FOR_EACH_DATA_COMMA
#include "../../memory/dmemory.h"  // d_memcpy_s, d_memdup
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "./array_common.h"        // d_array_common_init_sized
#include "../container_codes.h"    // dj_container_status_t


D_EXTERN_C_BEGIN

#ifndef D_PTR_ARRAY_DEFAULT_CAPACITY
    // D_PTR_ARRAY_DEFAULT_CAPACITY
    //   constant: element count a `dj_ptr_array` is given when it is created
    // without an explicit capacity. Overridable before this header is included.
    #define D_PTR_ARRAY_DEFAULT_CAPACITY 32
#endif  // D_PTR_ARRAY_DEFAULT_CAPACITY

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN


//==============================================================================
// 1.  PTR ARRAY
//==============================================================================

// 1.1    Macros
//------------------------------------------------------------------------------
// 1.1.1
// D_PTR_ARRAY_INIT
//   macro: brace initializer for a stack-allocated `dj_ptr_array`. Each
// variadic argument is an `element_type` initializer; the elements are laid
// down as compound literals and the array holds their addresses, so it must
// not outlive the enclosing scope.
//   Usage: struct dj_ptr_array arr = D_PTR_ARRAY_INIT(Item, {"a",1}, {"b",2});
#define D_PTR_ARRAY_INIT(element_type, ...)                                    \
    {                                                                          \
        .count    = D_VARG_COUNT(__VA_ARGS__),                                 \
        .elements = (void*[])                                                  \
        {                                                                      \
            D_FOR_EACH_DATA_COMMA(D_INTERNAL_PTR_ELEM,                         \
                                  element_type,                                \
                                  __VA_ARGS__)                                 \
        }                                                                      \
    }

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 1.1.2
// dj_ptr_array
//   struct: a fixed-size array of pointers. No `element_size` member is needed
// because every element is `sizeof(void*)`; the pointed-to objects are not
// owned unless a free function is supplied at destruction.
struct dj_ptr_array
{
    size_t count;
    void** elements;
};

//

// 1.2    Creation and initialization
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Allocates and initializes a new `dj_ptr_array` with specified initial
 *        capacity.
 *
 * @param[in]  _initial_size  initial capacity to allocate for the array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails. On
 *         a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new(
    size_t                _initial_size,
    struct dj_ptr_array** _out
);

// 1.2.2
/**
 * @brief Allocates and initializes a new `dj_ptr_array` with default capacity.
 *
 * @param[out] _out  receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails. On
 *         a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new_default_size(
    struct dj_ptr_array** _out
);

// 1.2.3
/**
 * @brief Allocates and initializes a new `dj_ptr_array` by copying pointers
 *        from an existing array.
 *
 * @param[in]  _source  pointer to the source array of pointers to copy from.
 * @param[in]  _count   number of pointers in the source array.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_ptr_array; NULL_ARGUMENT if _source or _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new_from_arr(
    const void**          _source,
    size_t                _count,
    struct dj_ptr_array** _out
);

// 1.2.4
/**
 * @brief Allocates and initializes a new `dj_ptr_array` from variadic pointer
 *        arguments.
 *
 * @param[in]  _arg_count  number of variadic pointer arguments to process.
 * @param[out] _out        receives the result; must not be NULL.
 * @param[in]  ...         variadic arguments containing pointers.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new_from_args(
    size_t                _arg_count,
    struct dj_ptr_array** _out,
    ...
);

// 1.2.5
/**
 * @brief Allocates and initializes a new `dj_ptr_array` by copying another
 *        `dj_ptr_array`. This is a shallow copy - the pointers are copied, not
 *        the pointed-to data.
 *
 * @param[in]  _other  pointer to the `dj_ptr_array` to copy from.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_ptr_array copy; NULL_ARGUMENT if _other or _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new_copy(
    const struct dj_ptr_array* _other,
    struct dj_ptr_array**      _out
);

// 1.2.6
/**
 * @brief Allocates and initializes a new `dj_ptr_array` by merging multiple
 *        pointer arrays.
 *
 * @param[in]  _count  number of arrays to merge.
 * @param[out] _out    receives the result; must not be NULL.
 * @param[in]  ...     variadic arguments containing pointers to `dj_ptr_array`
 *                     structures.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         merged dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT
 *         if an argument is outside its domain; NO_MEMORY if an allocation
 *         fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new_merge(
    size_t                _count,
    struct dj_ptr_array** _out,
    ...
);

// 1.2.7
/**
 * @brief Allocates and initializes a new `dj_ptr_array` as a slice starting
 *        from the specified index.
 *
 * @param[in]  _ptr_array  pointer to the source `dj_ptr_array`.
 * @param[in]  _start      starting index for the slice (supports negative
 *                         indexing).
 * @param[out] _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_ptr_array slice; NULL_ARGUMENT if _ptr_array or _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if
 *         an index or a range is past the end; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new_slice(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    struct dj_ptr_array**      _out
);

// 1.2.8
/**
 * @brief Allocates and initializes a new `dj_ptr_array` as a slice within the
 *        specified range.
 *
 * @param[in]  _ptr_array  pointer to the source `dj_ptr_array`.
 * @param[in]  _start      the first index of the range; a negative index counts
 *                         from the end.
 * @param[in]  _end        the last index of the range, which is included; a
 *                         negative index counts from the end.
 * @param[out] _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
 *         dj_ptr_array slice; NULL_ARGUMENT if _ptr_array or _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if
 *         an index or a range is past the end; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_array_new_slice_through(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    dj_index                   _end,
    struct dj_ptr_array**      _out
);

// 1.3    Insertion and removal
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Appends a single pointer to the end of the array.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to modify.
 * @param[in]     _element    pointer to append.
 * @return D_CONTAINER_STATUS_OK if the pointer was appended; NULL_ARGUMENT if
 *         _ptr_array is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_array_append_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
);

// 1.3.2
/**
 * @brief Appends multiple pointers to the end of the array.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to modify.
 * @param[in]     _elements   pointer to the array of pointers to append.
 * @param[in]     _count      number of pointers to append.
 * @return D_CONTAINER_STATUS_OK if the pointers were appended; NULL_ARGUMENT if
 *         _ptr_array or _elements is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_ptr_array_append_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
);

// 1.3.3
/**
 * @brief Appends all pointers from another `dj_ptr_array`.
 *
 * @param[in,out] _ptr_array  pointer to the destination `dj_ptr_array`.
 * @param[in]     _source     pointer to the source `dj_ptr_array` to append
 *                            from.
 * @return D_CONTAINER_STATUS_OK if the pointers were appended; NULL_ARGUMENT if
 *         a required pointer is NULL; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_ptr_array_append_array(
    struct dj_ptr_array*       _ptr_array,
    const struct dj_ptr_array* _source
);

// 1.3.4
/**
 * @brief Inserts a single pointer at the specified index.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to modify.
 * @param[in]     _element    pointer to insert.
 * @param[in]     _index      index where to insert (supports negative
 *                            indexing).
 * @return D_CONTAINER_STATUS_OK if the pointer was inserted; NULL_ARGUMENT if
 *         _ptr_array is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_ptr_array_insert_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element,
    dj_index             _index
);

// 1.3.5
/**
 * @brief Inserts multiple pointers at the specified index.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to modify.
 * @param[in]     _elements   pointer to the array of pointers to insert.
 * @param[in]     _count      number of pointers to insert.
 * @param[in]     _index      index where to insert (supports negative
 *                            indexing).
 * @return D_CONTAINER_STATUS_OK if the pointers were inserted; NULL_ARGUMENT if
 *         _ptr_array or _elements is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_array_insert_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count,
    dj_index             _index
);

// 1.3.6
/**
 * @brief Inserts all pointers from another `dj_ptr_array` at the specified
 *        index.
 *
 * @param[in,out] _destination  pointer to the destination `dj_ptr_array`.
 * @param[in]     _source       pointer to the source `dj_ptr_array` to insert
 *                              from.
 * @param[in]     _index        index where to insert (supports negative
 *                              indexing).
 * @return D_CONTAINER_STATUS_OK if the pointers were inserted; NULL_ARGUMENT if
 *         a required pointer is NULL; INDEX_RANGE if the index is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_ptr_array_insert_array(
    struct dj_ptr_array*       _destination,
    const struct dj_ptr_array* _source,
    dj_index                   _index
);

// 1.3.7
/**
 * @brief Prepends a single pointer to the beginning of the array.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to modify.
 * @param[in]     _element    pointer to prepend.
 * @return D_CONTAINER_STATUS_OK if the pointer was prepended; NULL_ARGUMENT if
 *         _ptr_array is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_ptr_array_prepend_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
);

// 1.3.8
/**
 * @brief Prepends multiple pointers to the beginning of the array.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to modify.
 * @param[in]     _elements   pointer to the array of pointers to prepend.
 * @param[in]     _count      number of pointers to prepend.
 * @return D_CONTAINER_STATUS_OK if the pointers were prepended; NULL_ARGUMENT
 *         if _ptr_array or _elements is NULL; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_ptr_array_prepend_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
);

// 1.3.9
/**
 * @brief Prepends all pointers from another `dj_ptr_array`.
 *
 * @param[in,out] _destination  pointer to the destination `dj_ptr_array`.
 * @param[in]     _source       pointer to the source `dj_ptr_array` to prepend
 *                              from.
 * @return D_CONTAINER_STATUS_OK if the pointers were prepended; NULL_ARGUMENT
 *         if a required pointer is NULL; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_ptr_array_prepend_array(
    struct dj_ptr_array*       _destination,
    const struct dj_ptr_array* _source
);

// 1.4    Search
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Checks if the `dj_ptr_array` contains a specific pointer (by
 *        identity).
 *
 * @param[in] _ptr_array  pointer to the `dj_ptr_array` to search.
 * @param[in] _value      pointer value to search for.
 * @return D_CONTAINER_STATUS_OK if the pointer was found in the array; NO if
 *         not; NULL_ARGUMENT if _ptr_array is NULL.
 */
dj_container_status_t
d_ptr_array_contains(
    const struct dj_ptr_array* _ptr_array,
    const void*                _value
);

// 1.4.2
/**
 * @brief Finds the index of the first occurrence of a pointer (by identity).
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to search.
 * @param[in]     _value      pointer value to search for.
 * @param[out]    _out        receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _ptr_array or _out is NULL. On a
 *         failure or NO, *_out is 0.
 */
dj_container_status_t
d_ptr_array_find(
    struct dj_ptr_array* _ptr_array,
    const void*          _value,
    size_t*              _out
);

// 1.5    Capacity and state queries
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Checks if the `dj_ptr_array` is empty.
 *
 * @param[in] _ptr_array  pointer to the `dj_ptr_array` to check.
 * @return D_CONTAINER_STATUS_OK if the array is empty; NO if not; NULL_ARGUMENT
 *         if _ptr_array is NULL.
 */
dj_container_status_t
d_ptr_array_is_empty(
    const struct dj_ptr_array* _ptr_array
);

// 1.6    Mutation and reordering
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Fills the entire `dj_ptr_array` with the specified pointer value.
 *
 * @param[in,out] _ptr_array     pointer to the `dj_ptr_array` to fill.
 * @param[in]     _fill_element  pointer value to fill the array with.
 * @return D_CONTAINER_STATUS_OK if the array was filled; NULL_ARGUMENT if
 *         _ptr_array is NULL.
 */
dj_container_status_t
d_ptr_array_fill(
    struct dj_ptr_array* _ptr_array,
    const void*          _fill_element
);

// 1.6.2
/**
 * @brief Reverses the order of pointers in the array.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to reverse.
 * @return D_CONTAINER_STATUS_OK if the array was reversed; NULL_ARGUMENT if a
 *         required pointer is NULL; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_ptr_array_reverse(
    struct dj_ptr_array* _ptr_array
);

// 1.6.3
/**
 * @brief Resizes the array by a specified amount. New pointers are NULL.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to resize.
 * @param[in]     _amount     amount to change the size by (positive to grow,
 *                            negative to shrink).
 * @return D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if
 *         _ptr_array is NULL; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_array_resize_amount(
    struct dj_ptr_array* _ptr_array,
    ssize_t              _amount
);

// 1.6.4
/**
 * @brief Resizes the array by a multiplication factor. New pointers are NULL.
 *
 * @param[in,out] _ptr_array  pointer to the `dj_ptr_array` to resize.
 * @param[in]     _factor     multiplication factor (> 1.0 to grow, < 1.0 to
 *                            shrink).
 * @return D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if
 *         _ptr_array is NULL; INVALID_ARGUMENT if _factor is negative or not a
 *         number; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_array_resize_factor(
    struct dj_ptr_array* _ptr_array,
    double               _factor
);

// 1.6.5
/**
 * @brief Sorts the pointers in the array using the provided comparator
 *        function. The comparator receives pointers to the array elements
 *        (i.e., void**).
 *
 * @param[in,out] _ptr_array   pointer to the `dj_ptr_array` to sort.
 * @param[in]     _comparator  function to compare two elements.
 */
void
d_ptr_array_sort(
    struct dj_ptr_array* _ptr_array,
    fn_comparator        _comparator
);

// 1.7    Destruction
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Frees the memory associated with this `dj_ptr_array`. Note: This
 *        performs a shallow free - the pointed-to objects are NOT freed. The
 *        caller is responsible for freeing those if necessary.
 *
 * @param[in,out] _ptr_array  the `dj_ptr_array` being freed.
 */
void
d_ptr_array_free(
    struct dj_ptr_array* _ptr_array
);

// 1.7.2
/**
 * @brief Frees the memory associated with this `dj_ptr_array` and all
 *        pointed-to objects. Uses the provided free function to free each
 *        element.
 *
 * @param[in,out] _ptr_array  the `dj_ptr_array` being freed.
 * @param[in]     _free_fn    function to use for freeing each pointed-to
 *                            object.
 */
void
d_ptr_array_deep_free(
    struct dj_ptr_array* _ptr_array,
    fn_free              _free_fn
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_ARRAY_PTR_ARRAY_H
