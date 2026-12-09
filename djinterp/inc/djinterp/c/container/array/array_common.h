/*******************************************************************************
* djinterp [c][container]                                         array_common.h
*
* Common utilities and helper functions for array implementations.
*
* HOW TO USE
* ----------
*   Included by the array headers rather than by callers: the d_array_common_
* functions initialise, copy, fill, slice, append, insert and search an element
* buffer that a container owns, so dj_array, dj_ptr_array and the others share
* one implementation.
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
* path:      /inc/djinterp/c/container/array/array_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.10.13
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ARRAY COMMON
    ------------
    1.  Creation and initialization
    2.  Creation and initialization
         1.  d_array_common_init_sized
         2.  d_array_common_init_from_array
         3.  d_array_common_init_from_args
         4.  d_array_common_init_copy
         5.  d_array_common_init_copy_through_reverse
         6.  d_array_common_init_copy_through
         7.  d_array_common_init_fill
         8.  d_array_common_init_slice
         9.  d_array_common_init_slice_reverse
         10. d_array_common_init_slice_through
         11. d_array_common_init_slice_through_reverse
         12. d_array_common_alloc
    3.  Insertion and removal
         1.  d_array_common_append_element
         2.  d_array_common_append_elements
         3.  d_array_common_insert_element
         4.  d_array_common_insert_elements
         5.  d_array_common_prepend_element
         6.  d_array_common_prepend_elements
    4.  Search
         1.  d_array_common_contains
         2.  d_array_common_find
         3.  d_array_common_find_closest
    5.  Capacity and state queries
         1.  d_array_common_calc_capacity
         2.  d_array_common_is_valid_resize_amount
         3.  d_array_common_is_valid_resize_factor
    6.  Mutation and reordering
         1.  d_array_common_fill
         2.  d_array_common_resize_amount
         3.  d_array_common_resize_factor
         4.  d_array_common_reverse
         5.  d_array_common_shift_left
         6.  d_array_common_shift_left_circular
         7.  d_array_common_shift_right
         8.  d_array_common_shift_right_circular
         9.  d_array_common_sort
    7.  Destruction
         1.  d_array_common_free_elements_arr
         2.  d_array_common_free_elements_deep
*/

#ifndef DJINTERP_C_CONTAINER_ARRAY_COMMON_H
#define DJINTERP_C_CONTAINER_ARRAY_COMMON_H 1

// std
#include <limits.h>  // SIZE_MAX (the source's)
#include <math.h>    // floor (the source's)
#include <stdarg.h>  // va_list
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../memory/dmemory.h"  // d_memset (the source's)
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "../container_codes.h"    // dj_container_status_t


#ifndef D_ARRAY_DEFAULT_CAPACITY
    // D_ARRAY_DEFAULT_CAPACITY
    //   constant: element count a `dj_array` is given when it is created
    // without an explicit capacity. Overridable before this header is
    // included.
    #define D_ARRAY_DEFAULT_CAPACITY 32
#endif  // D_ARRAY_DEFAULT_CAPACITY


//==============================================================================
// 1.  ARRAY COMMON
//==============================================================================


// 1.1    Creation and initialization
//------------------------------------------------------------------------------

// 1.2    Creation and initialization
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Allocates and initializes elements array with specified size.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _size          initial size to allocate.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NO_MEMORY if
 *         an allocation fails.
 */
dj_container_status_t
d_array_common_init_sized(
    void**  _destination,
    size_t* _count,
    size_t  _element_size,
    size_t  _size
);

// 1.2.2
/**
 * @brief Initializes elements array from existing array data.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        pointer to the source array data to copy from.
 * @param[in]     _source_count  number of elements in the source array.
 * @return D_CONTAINER_STATUS_OK if initialization was successful;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_common_init_from_array(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
);

// 1.2.3
/**
 * @brief Initializes elements array from variadic arguments.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _arg_count     number of variadic arguments to process.
 * @param[in]     _args          va_list containing the variadic arguments.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_common_init_from_args(
    void**  _destination,
    size_t* _count,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
);

// 1.2.4
/**
 * @brief Copies initialization from another container's elements.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        pointer to the source elements to copy from.
 * @param[in]     _source_count  number of elements in the source.
 * @return D_CONTAINER_STATUS_OK if copy initialization was successful;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_common_init_copy(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
);

// 1.2.5
/**
 * @brief Initializes a new array with the elements from _start through _end,
 *        both included, in reverse order.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        pointer to source array.
 * @param[in]     _source_count  total number of elements in the source array.
 * @param[in]     _start         the first index of the range; a negative index
 *                               counts from the end.
 * @param[in]     _end           the last index of the range, which is included;
 *                               a negative index counts from the end.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if a required pointer is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_init_copy_through_reverse(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    dj_index    _start,
    dj_index    _end
);

// 1.2.6
/**
 * @brief Initializes a new array by copying a range of elements from source
 *        array.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        pointer to source array.
 * @param[in]     _source_count  total number of elements in the source array.
 * @param[in]     _start         the first index of the range; a negative index
 *                               counts from the end.
 * @param[in]     _end           the last index of the range, which is included;
 *                               a negative index counts from the end.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if a required pointer is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_init_copy_through(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    dj_index    _start,
    dj_index    _end
);

// 1.2.7
/**
 * @brief Initializes an array with a specified value repeated.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _size          number of elements to create.
 * @param[in]     _value         pointer to value to fill with.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if _value is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_array_common_init_fill(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    size_t      _size,
    const void* _value
);

// 1.2.8
/**
 * @brief Initializes an array by slicing from a source starting at a given
 *        index.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        the address of the source's elements pointer
 *                               (&array->elements); the elements are read
 *                               through it.
 * @param[in]     _source_count  total number of elements in the source array.
 * @param[in]     _start         starting index (supports negative indexing).
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if a required pointer is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_init_slice(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start
);

// 1.2.9
/**
 * @brief Initializes an array by slicing from source in reverse order.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        the address of the source's elements pointer
 *                               (&array->elements); the elements are read
 *                               through it.
 * @param[in]     _source_count  total number of elements in the source array.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if a required pointer is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_init_slice_reverse(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count
);

// 1.2.10
/**
 * @brief Initializes an array by slicing a range from source.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        the address of the source's elements pointer
 *                               (&array->elements); the elements are read
 *                               through it.
 * @param[in]     _source_count  total number of elements in the source array.
 * @param[in]     _start         the first index of the range; a negative index
 *                               counts from the end.
 * @param[in]     _end           the last index of the range, which is included;
 *                               a negative index counts from the end.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if a required pointer is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_init_slice_through(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start,
    dj_index     _end
);

// 1.2.11
/**
 * @brief Initializes an array by slicing a range from source in reverse order.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _source        the address of the source's elements pointer
 *                               (&array->elements); the elements are read
 *                               through it.
 * @param[in]     _source_count  total number of elements in the source array.
 * @param[in]     _start         the first index of the range; a negative index
 *                               counts from the end.
 * @param[in]     _end           the last index of the range, which is included;
 *                               a negative index counts from the end.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if a required pointer is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_init_slice_through_reverse(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start,
    dj_index     _end
);

// 1.2.12
/**
 * @brief Allocates one zeroed element of _element_size bytes.
 *
 * @param[in]  _element_size  size in bytes of the element.
 * @param[out] _out           receives the element, to release with free(), or
 *                            NULL on failure.
 * @return D_CONTAINER_STATUS_OK if the element was allocated; NULL_ARGUMENT if
 *         _out is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if
 *         the allocation fails.
 */
dj_container_status_t
d_array_common_alloc(
    size_t _element_size,
    void** _out
);

// 1.3    Insertion and removal
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Appends a single element to the end of the array.
 *
 * @param[out]    _elements      pointer to pointer to elements array.
 * @param[in,out] _count         pointer to current number of elements in array.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to value to append.
 * @return D_CONTAINER_STATUS_OK if element was appended; NULL_ARGUMENT if
 *         _elements, _count or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_array_common_append_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value
);

// 1.3.2
/**
 * @brief Appends multiple elements to the end of the array.
 *
 * @param[out]    _elements      pointer to pointer to elements array.
 * @param[in,out] _count         pointer to current number of elements in array.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to source array to append.
 * @param[in]     _source_count  number of elements to append.
 * @return D_CONTAINER_STATUS_OK if elements were appended; NULL_ARGUMENT if
 *         _elements, _count or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_array_common_append_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count
);

// 1.3.3
/**
 * @brief Inserts a single element at the specified index.
 *
 * @param[out]    _elements      pointer to pointer to elements array.
 * @param[in,out] _count         pointer to current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to value to insert.
 * @param[in]     _index         the element the new one goes before; -1 is the
 *                               last element, and the count (the end position)
 *                               appends.
 * @return D_CONTAINER_STATUS_OK if element was inserted; NULL_ARGUMENT if
 *         _elements, _count or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_insert_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    dj_index    _index
);

// 1.3.4
/**
 * @brief Inserts multiple elements at the specified index.
 *
 * @param[out]    _elements      pointer to pointer to elements array.
 * @param[in,out] _count         pointer to current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to source array to insert.
 * @param[in]     _source_count  number of elements to insert.
 * @param[in]     _index         the element the new one goes before; -1 is the
 *                               last element, and the count (the end position)
 *                               appends.
 * @return D_CONTAINER_STATUS_OK if elements were inserted; NULL_ARGUMENT if
 *         _elements, _count or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_array_common_insert_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count,
    dj_index    _index
);

// 1.3.5
/**
 * @brief Prepends a single element to the beginning of the array.
 *
 * @param[out]    _elements      pointer to pointer to elements array.
 * @param[in,out] _count         pointer to current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to value to prepend.
 * @return D_CONTAINER_STATUS_OK if element was prepended; NULL_ARGUMENT if a
 *         required pointer is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; INDEX_RANGE if an index or a range is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_array_common_prepend_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value
);

// 1.3.6
/**
 * @brief Prepends multiple elements to the beginning of the array.
 *
 * @param[out]    _elements      pointer to pointer to elements array.
 * @param[in,out] _count         pointer to current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to source array to prepend.
 * @param[in]     _source_count  number of elements to prepend.
 * @return D_CONTAINER_STATUS_OK if elements were prepended; NULL_ARGUMENT if a
 *         required pointer is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; INDEX_RANGE if an index or a range is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_array_common_prepend_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count
);

// 1.4    Search
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Checks if array contains a specific value.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _value         pointer to value to search for.
 * @param[in]     _comparator    function to compare elements.
 * @return D_CONTAINER_STATUS_OK if the value was found in the array; NO if not;
 *         NULL_ARGUMENT if a required pointer is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain.
 */
dj_container_status_t
d_array_common_contains(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator
);

// 1.4.2
/**
 * @brief Finds first occurrence of a value in the array.
 *
 * @param[in]  _elements      pointer to elements array.
 * @param[in]  _count         number of elements.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _value         pointer to value to search for.
 * @param[in]  _comparator    function to compare elements.
 * @param[out] _out           receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _elements, _value, _comparator or
 *         _out is NULL; INVALID_ARGUMENT if _element_size is 0. On a failure or
 *         NO, *_out is 0.
 */
dj_container_status_t
d_array_common_find(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
);

// 1.4.3
/**
 * @brief Finds the closest matching value in a sorted array.
 *
 * @param[in]  _elements      pointer to elements array (must be sorted).
 * @param[in]  _count         number of elements.
 * @param[in]  _element_size  the size, in bytes, of each individual element.
 * @param[in]  _value         pointer to value to search for.
 * @param[in]  _comparator    function to compare elements.
 * @param[out] _out           receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the closest match; NO
 *         if not found; NULL_ARGUMENT if _elements, _value, _comparator or _out
 *         is NULL; INVALID_ARGUMENT if _element_size is 0. On a failure or NO,
 *         *_out is 0.
 */
dj_container_status_t
d_array_common_find_closest(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
);

// 1.5    Capacity and state queries
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Calculate appropriate capacity for a requested size.
 *
 * @param[in] _requested_size  the minimum size needed.
 * @return Calculated capacity (typically larger than requested size for
 *         efficiency).
 */
size_t
d_array_common_calc_capacity(
    size_t _requested_size
);

// 1.5.2
/**
 * @brief Checks if a resize amount is valid and calculate the result.
 *
 * @param[in]     _count   current count.
 * @param[in]     _amount  amount to resize by (can be negative).
 * @param[in,out] _result  pointer to store the calculated result.
 * @return D_CONTAINER_STATUS_OK, with *_result the new size; NULL_ARGUMENT if
 *         _result is NULL; INDEX_RANGE if the new size would be negative;
 *         OVERFLOW if it does not fit in a size_t.
 */
dj_container_status_t
d_array_common_is_valid_resize_amount(
    size_t  _count,
    ssize_t _amount,
    size_t* _result
);

// 1.5.3
/**
 * @brief Checks if a resize factor is valid and calculate the result.
 *
 * @param[in]     _count       current count.
 * @param[in]     _factor      multiplication factor.
 * @param[in,out] _result      pointer to store the calculated result.
 * @param[in]     _round_down  whether to round down fractional results.
 * @return D_CONTAINER_STATUS_OK, with *_result the new size; NULL_ARGUMENT if
 *         _result is NULL; INVALID_ARGUMENT if _factor is negative or not a
 *         number; OVERFLOW if the new size does not fit in a size_t.
 */
dj_container_status_t
d_array_common_is_valid_resize_factor(
    size_t  _count,
    double  _factor,
    double* _result,
    bool    _round_down
);

// 1.6    Mutation and reordering
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Fills array with a specified value.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _fill_value    pointer to value to fill with.
 * @return Number of elements filled, or -1 if parameters are invalid.
 */
int
d_array_common_fill(
    void*       _elements,
    size_t      _count,
    size_t      _element_size,
    const void* _fill_value
);

// 1.6.2
/**
 * @brief Resizes array by a specified amount.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        amount to resize by (can be negative).
 * @param[out]    _out           receives the new size.
 * @return D_CONTAINER_STATUS_OK, with *_out the new size; NULL_ARGUMENT if
 *         _elements or _out is NULL; INVALID_ARGUMENT if _element_size is 0; or
 *         the size check's failure: INDEX_RANGE if the new size would be
 *         negative, OVERFLOW if it does not fit. *_out is 0 unless the status
 *         is OK.
 */
dj_container_status_t
d_array_common_resize_amount(
    void*   _elements,
    size_t  _count,
    size_t  _element_size,
    ssize_t _amount,
    size_t* _out
);

// 1.6.3
/**
 * @brief Resizes array by a multiplication factor.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _factor        multiplication factor.
 * @param[out]    _out           receives the new size.
 * @return D_CONTAINER_STATUS_OK, with *_out the new size; NULL_ARGUMENT if
 *         _elements or _out is NULL; INVALID_ARGUMENT if _element_size is 0; or
 *         the size check's failure: INVALID_ARGUMENT for a factor that is
 *         negative or not a number, OVERFLOW if the new size does not fit.
 *         *_out is 0 unless the status is OK.
 */
dj_container_status_t
d_array_common_resize_factor(
    void*   _elements,
    size_t  _count,
    size_t  _element_size,
    double  _factor,
    size_t* _out
);

// 1.6.4
/**
 * @brief Reverses the order of elements in the array.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @return D_CONTAINER_STATUS_OK if reverse was successful; NULL_ARGUMENT if
 *         _elements is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
 *         if an allocation fails.
 */
dj_container_status_t
d_array_common_reverse(
    void*  _elements,
    size_t _count,
    size_t _element_size
);

// 1.6.5
/**
 * @brief Shifts elements left within existing array (lossy).
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_array_common_shift_left(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
);

// 1.6.6
/**
 * @brief Circularly shift elements left by the specified amount. Elements that
 *        would be shifted out of the left end wrap around to the right end.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         number of elements in the array.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift left.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _elements is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_common_shift_left_circular(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
);

// 1.6.7
/**
 * @brief Shifts elements right within existing array (lossy).
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         current number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_array_common_shift_right(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
);

// 1.6.8
/**
 * @brief Circularly shift elements right by the specified amount. Elements that
 *        would be shifted out of the right end wrap around to the left end.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         number of elements in the array.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _amount        number of positions to shift right.
 * @return D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if
 *         _elements is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_array_common_shift_right_circular(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
);

// 1.6.9
/**
 * @brief Sorts elements in the array using provided comparator.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  the size, in bytes, of each individual element.
 * @param[in]     _comparator    function to compare elements.
 */
void
d_array_common_sort(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    fn_comparator _comparator
);

// 1.7    Destruction
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Frees container elements safely.
 *
 * @param[in,out] _elements  pointer to the elements to be freed.
 */
void
d_array_common_free_elements_arr(
    void* _elements
);

// 1.7.2
/**
 * @brief Frees container elements safely using a custom free function.
 *
 * @param[in]  _count     number of elements to free.
 * @param[out] _elements  pointer to elements array to be freed.
 * @param[in]  _free_fn   function to free each element.
 */
void
d_array_common_free_elements_deep(
    size_t  _count,
    void**  _elements,
    fn_free _free_fn
);

#endif  // DJINTERP_C_CONTAINER_ARRAY_COMMON_H
