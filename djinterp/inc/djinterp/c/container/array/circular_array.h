/*******************************************************************************
* djinterp [c][container]                                       circular_array.h
*
*   A circular array (ring buffer) is a fixed-capacity array data structure
* that wraps around when elements are added or removed. It supports efficient
* FIFO operations with O(1) push and pop at both ends.
*   This structure is ideal for streaming data, queues, and bounded buffers
* where the capacity is known ahead of time.
*
* HOW TO USE
* ----------
*   Include circular_array.h for a fixed-capacity ring buffer:
* d_circular_array_new (or _from_args, _fill) makes one; push_back, push_front,
* pop_front, pop_back and their _to and _all forms add and remove; front, back
* and the peek calls read; push_overwrite replaces the oldest element when full.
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
* path:      /inc/djinterp/c/container/array/circular_array.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.08
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEFINITIONS
    -----------
    1.  Types
         1.  dj_circular_array
2.  CONSTRUCTOR FUNCTIONS
    ---------------------
    1.  Creation and initialization
    2.  Creation and initialization
         1.  d_circular_array_new
         2.  d_circular_array_new_default_capacity
         3.  d_circular_array_new_from_arr
         4.  d_circular_array_new_from_args
         5.  d_circular_array_new_copy
         6.  d_circular_array_new_copy_resized
         7.  d_circular_array_new_fill
    3.  Element access
         1.  d_circular_array_get
         2.  d_circular_array_set
         3.  d_circular_array_front
         4.  d_circular_array_back
         5.  d_circular_array_peek
         6.  d_circular_array_peek_back
         7.  d_circular_array_push_front
         8.  d_circular_array_push_back
         9.  d_circular_array_push_all_front
         10. d_circular_array_pop_front
         11. d_circular_array_pop_back
         12. d_circular_array_pop_front_to
         13. d_circular_array_pop_back_to
         14. d_circular_array_push_front_overwrite
    4.  Insertion and removal
         1.  d_circular_array_push
         2.  d_circular_array_push_all
         3.  d_circular_array_pop
         4.  d_circular_array_pop_to
         5.  d_circular_array_push_overwrite
         6.  d_circular_array_push_all_overwrite
    5.  Search
         1.  d_circular_array_contains
         2.  d_circular_array_find
         3.  d_circular_array_find_last
         4.  d_circular_array_count_value
    6.  Capacity and state queries
         1.  d_circular_array_is_empty
         2.  d_circular_array_is_full
         3.  d_circular_array_count
         4.  d_circular_array_capacity
         5.  d_circular_array_available_space
         6.  d_circular_array_element_size
    7.  Iteration
         1.  d_circular_array_foreach
         2.  d_circular_array_foreach_reverse
    8.  Mutation and reordering
         1.  d_circular_array_clear
         2.  d_circular_array_fill
         3.  d_circular_array_rotate_left
         4.  d_circular_array_rotate_right
         5.  d_circular_array_reverse
         6.  d_circular_array_swap
         7.  d_circular_array_sort
         8.  d_circular_array_linearize
    9.  Conversion and reporting
         1.  d_circular_array_to_linear_array
         2.  d_circular_array_copy_to
    10. Destruction
         1.  d_circular_array_free
         2.  d_circular_array_free_deep
*/

#ifndef DJINTERP_C_CONTAINER_ARRAY_CIRCULAR_ARRAY_H
#define DJINTERP_C_CONTAINER_ARRAY_CIRCULAR_ARRAY_H 1

// std
#include <stdarg.h>  // va_list, va_start, va_arg (the source's)
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../memory/dmemory.h"  // d_memset (the source's)
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "./array_common.h"        // d_array_common_init_sized
#include "../container_codes.h"    // dj_container_status_t


#ifndef D_CIRCULAR_ARRAY_DEFAULT_CAPACITY
    // D_CIRCULAR_ARRAY_DEFAULT_CAPACITY
    //   constant: the default capacity, in number of elements, that a new
    // `dj_circular_array` has by default.
    #define D_CIRCULAR_ARRAY_DEFAULT_CAPACITY 32
#endif  // D_CIRCULAR_ARRAY_DEFAULT_CAPACITY

D_ENV_PP_VARIADIC_QUIET_BEGIN

#ifndef D_CIRCULAR_ARRAY_COUNT_T
    #if D_ENV_PP_HAS_VARIADIC_MACROS
    // D_CIRCULAR_ARRAY_COUNT_T
    //   macro: computes the number of variadic arguments of a given type.
    #define D_CIRCULAR_ARRAY_COUNT_T(element_type, ...)                        \
        (sizeof((element_type[]){ __VA_ARGS__ }) / sizeof(element_type))
    #endif  // D_ENV_PP_HAS_VARIADIC_MACROS
#endif  // D_CIRCULAR_ARRAY_COUNT_T

#if D_ENV_PP_HAS_VARIADIC_MACROS
// D_CIRCULAR_ARRAY_INIT
//   macro: macro-based initializer; assigns a `dj_circular_array` with the
// elements specified. Example: struct dj_circular_array arr =
// D_CIRCULAR_ARRAY_INIT(int, 8, 1, 2, 3, 4, 5); Note: first parameter after
// type is capacity
#define D_CIRCULAR_ARRAY_INIT(element_type, capacity, ...)                     \
    {                                                                          \
        .count        = D_CIRCULAR_ARRAY_COUNT_T(element_type, __VA_ARGS__),   \
        .elements     = (element_type[]){ __VA_ARGS__ },                       \
        .element_size = sizeof(element_type),                                  \
        .capacity     = (capacity),                                            \
        .head         = 0,                                                     \
        .tail         = D_CIRCULAR_ARRAY_COUNT_T(element_type, __VA_ARGS__)    \
    }
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

D_ENV_PP_VARIADIC_QUIET_END


//==============================================================================
// 1.  DEFINITIONS
//==============================================================================


// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_circular_array
//   struct: a circular buffer data structure with fixed capacity. Supports
// wrap-around element access and efficient FIFO/LIFO operations.
struct dj_circular_array
{
    size_t count;
    void*  elements;
    size_t element_size;
    size_t capacity;
    size_t head;
    size_t tail;
};


//==============================================================================
// 2.  CONSTRUCTOR FUNCTIONS
//==============================================================================


// 2.1    Creation and initialization
//------------------------------------------------------------------------------

// 2.2    Creation and initialization
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Creates and initializes a new empty circular array with memory
 *        allocated for the specified capacity and element size.
 *
 * @param[in]  _capacity      maximum number of elements the circular array can
 *                            contain. Must be greater than 0.
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array;
 *         NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _capacity is 0 or
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_new(
    size_t                     _capacity,
    size_t                     _element_size,
    struct dj_circular_array** _out
);

// 2.2.2
/**
 * @brief Creates a new circular array with the default capacity.
 *
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array;
 *         NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_new_default_capacity(
    size_t                     _element_size,
    struct dj_circular_array** _out
);

// 2.2.3
/**
 * @brief Creates and initializes a new circular array from an existing array.
 *        The array will have the specified capacity and will be pre-populated
 *        with elements from the source array up to the minimum of capacity and
 *        source count.
 *
 * @param[in]  _capacity      maximum number of elements the buffer can contain.
 *                            Must be > 0.
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[in]  _source        source array to copy elements from; may be NULL
 *                            when _source_count is 0.
 * @param[in]  _source_count  number of elements in the source array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array
 *         pre-populated with array data (empty for a _source_count of 0);
 *         NULL_ARGUMENT if _out is NULL, or _source is NULL and _source_count
 *         is not 0; INVALID_ARGUMENT if _capacity is 0 or _element_size is 0;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_new_from_arr(
    size_t                     _capacity,
    size_t                     _element_size,
    const void*                _source,
    size_t                     _source_count,
    struct dj_circular_array** _out
);

// 2.2.4
/**
 * @brief Creates a new circular array from variadic arguments.
 *
 * @param[in]  _capacity      maximum number of elements the buffer can contain.
 *                            Must be > 0.
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[in]  _arg_count     number of variadic arguments to process.
 * @param[out] _out           receives the result; must not be NULL.
 * @param[in]  ...            variadic arguments containing the element data.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array;
 *         NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _capacity is 0 or
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_new_from_args(
    size_t                     _capacity,
    size_t                     _element_size,
    size_t                     _arg_count,
    struct dj_circular_array** _out,
    ...
);

// 2.2.5
/**
 * @brief Creates a complete copy of an existing circular array.
 *
 * @param[in]  _other  pointer to the circular array to copy. Must not be NULL.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array
 *         that is a copy of the source; NULL_ARGUMENT if _other or _out is
 *         NULL; INVALID_ARGUMENT if an argument is outside its domain;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_new_copy(
    const struct dj_circular_array* _other,
    struct dj_circular_array**      _out
);

// 2.2.6
/**
 * @brief Creates a copy of an existing circular array with a different
 *        capacity.
 *
 * @param[in]  _other         pointer to the circular array to copy. Must not be
 *                            NULL.
 * @param[in]  _new_capacity  new capacity for the copy. Must be >=
 *                            _other->count.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array
 *         with the new capacity; NULL_ARGUMENT if _other or _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if
 *         an index or a range is past the end; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_new_copy_resized(
    const struct dj_circular_array* _other,
    size_t                          _new_capacity,
    struct dj_circular_array**      _out
);

// 2.2.7
/**
 * @brief Creates a new circular array filled with a specified value.
 *
 * @param[in]  _capacity      capacity of the new circular array.
 * @param[in]  _element_size  size of each element.
 * @param[in]  _fill_value    pointer to the value to fill with.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array
 *         filled with the value; NULL_ARGUMENT if _fill_value or _out is NULL;
 *         INVALID_ARGUMENT if _capacity is 0 or _element_size is 0; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_new_fill(
    size_t                     _capacity,
    size_t                     _element_size,
    const void*                _fill_value,
    struct dj_circular_array** _out
);

// 2.3    Element access
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Returns a pointer to the element at the specified logical index.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[in]  _index           logical index (supports negative indexing).
 * @param[out] _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to element at the
 *         specified index; NULL_ARGUMENT if _circular_array or _out is NULL;
 *         INDEX_RANGE if an index or a range is past the end. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_circular_array_get(
    const struct dj_circular_array* _circular_array,
    dj_index                        _index,
    void**                          _out
);

// 2.3.2
/**
 * @brief Sets the value at the specified logical index.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _index           logical index (supports negative indexing).
 * @param[in]     _value           pointer to value to set.
 * @return D_CONTAINER_STATUS_OK if value was set; NULL_ARGUMENT if
 *         _circular_array or _value is NULL; INDEX_RANGE if an index or a range
 *         is past the end.
 */
dj_container_status_t
d_circular_array_set(
    struct dj_circular_array* _circular_array,
    dj_index                  _index,
    const void*               _value
);

// 2.3.3
/**
 * @brief Returns a pointer to the front (oldest) element.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[out] _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to front element;
 *         NULL_ARGUMENT if _circular_array or _out is NULL; EMPTY if there is
 *         no element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_front(
    const struct dj_circular_array* _circular_array,
    void**                          _out
);

// 2.3.4
/**
 * @brief Returns a pointer to the back (newest) element.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[out] _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to back element;
 *         NULL_ARGUMENT if _circular_array or _out is NULL; EMPTY if there is
 *         no element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_back(
    const struct dj_circular_array* _circular_array,
    void**                          _out
);

// 2.3.5
/**
 * @brief Returns a pointer to the front element without removing it. Alias for
 *        d_circular_array_front.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[out] _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to front element;
 *         NULL_ARGUMENT if _out is NULL; EMPTY if there is no element to give
 *         back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_peek(
    const struct dj_circular_array* _circular_array,
    void**                          _out
);

// 2.3.6
/**
 * @brief Returns a pointer to the back element without removing it. Alias for
 *        d_circular_array_back.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[out] _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to back element;
 *         NULL_ARGUMENT if _out is NULL; EMPTY if there is no element to give
 *         back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_peek_back(
    const struct dj_circular_array* _circular_array,
    void**                          _out
);

// 2.3.7
/**
 * @brief Adds an element to the front of the circular array.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _element         pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if
 *         _circular_array or _element is NULL; FULL if there is no room, and
 *         the capacity is fixed.
 */
dj_container_status_t
d_circular_array_push_front(
    struct dj_circular_array* _circular_array,
    const void*               _element
);

// 2.3.8
/**
 * @brief Adds an element to the back of the circular array.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _element         pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if
 *         _circular_array or _element is NULL; FULL if there is no room, and
 *         the capacity is fixed.
 */
dj_container_status_t
d_circular_array_push_back(
    struct dj_circular_array* _circular_array,
    const void*               _element
);

// 2.3.9
/**
 * @brief Pushes multiple elements to the front of the circular array. Atomic
 *        operation - either all elements are pushed or none. Elements are added
 *        in order, so first element becomes the new front.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _elements        pointer to elements to add.
 * @param[in]     _count           number of elements to add.
 * @return D_CONTAINER_STATUS_OK if all elements were added successfully;
 *         NULL_ARGUMENT if _circular_array is NULL, or _elements is NULL with a
 *         nonzero _count; FULL if there is no room, and the capacity is fixed.
 */
dj_container_status_t
d_circular_array_push_all_front(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
);

// 2.3.10
/**
 * @brief Removes and returns a pointer to the front element.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[out]    _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the removed element
 *         (valid until next push); NULL_ARGUMENT if _circular_array or _out is
 *         NULL; EMPTY if there is no element to give back. On a failure, *_out
 *         is NULL.
 */
dj_container_status_t
d_circular_array_pop_front(
    struct dj_circular_array* _circular_array,
    void**                    _out
);

// 2.3.11
/**
 * @brief Removes and returns a pointer to the back element.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[out]    _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the removed element
 *         (valid until next push); NULL_ARGUMENT if _circular_array or _out is
 *         NULL; EMPTY if there is no element to give back. On a failure, *_out
 *         is NULL.
 */
dj_container_status_t
d_circular_array_pop_back(
    struct dj_circular_array* _circular_array,
    void**                    _out
);

// 2.3.12
/**
 * @brief Removes the front element and copies it to the output buffer.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[out]    _out_value       pointer to buffer to receive the element.
 * @return D_CONTAINER_STATUS_OK if element was removed and copied;
 *         NULL_ARGUMENT if _circular_array or _out_value is NULL; EMPTY if
 *         there is no element to give back.
 */
dj_container_status_t
d_circular_array_pop_front_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
);

// 2.3.13
/**
 * @brief Removes the back element and copies it to the output buffer.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[out]    _out_value       pointer to buffer to receive the element.
 * @return D_CONTAINER_STATUS_OK if element was removed and copied;
 *         NULL_ARGUMENT if _circular_array or _out_value is NULL; EMPTY if
 *         there is no element to give back.
 */
dj_container_status_t
d_circular_array_pop_back_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
);

// 2.3.14
/**
 * @brief Pushes an element to the front, overwriting the newest if full.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _element         pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if the element was added; OVERWRITTEN if the
 *         array was full and its newest element was dropped to make room;
 *         NULL_ARGUMENT if _circular_array or _element is NULL.
 */
dj_container_status_t
d_circular_array_push_front_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _element
);

// 2.4    Insertion and removal
//------------------------------------------------------------------------------
// 2.4.1
/**
 * @brief Adds an element to the back of the circular array. Alias for
 *        d_circular_array_push_back.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _element         pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if a
 *         required pointer is NULL; FULL if there is no room, and the capacity
 *         is fixed.
 */
dj_container_status_t
d_circular_array_push(
    struct dj_circular_array* _circular_array,
    const void*               _element
);

// 2.4.2
/**
 * @brief Pushes multiple elements to the back of the circular array. Atomic
 *        operation - either all elements are pushed or none.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _elements        pointer to elements to add.
 * @param[in]     _count           number of elements to add.
 * @return D_CONTAINER_STATUS_OK if all elements were added successfully;
 *         NULL_ARGUMENT if _circular_array is NULL, or _elements is NULL with a
 *         nonzero _count; FULL if there is no room, and the capacity is fixed.
 */
dj_container_status_t
d_circular_array_push_all(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
);

// 2.4.3
/**
 * @brief Removes and returns a pointer to the front element. Alias for
 *        d_circular_array_pop_front.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[out]    _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the removed element
 *         (valid until next push); NULL_ARGUMENT if _out is NULL; EMPTY if
 *         there is no element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_pop(
    struct dj_circular_array* _circular_array,
    void**                    _out
);

// 2.4.4
/**
 * @brief Removes the front element and copies it to the output buffer.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[out]    _out_value       pointer to buffer to receive the element.
 * @return D_CONTAINER_STATUS_OK if element was removed and copied;
 *         NULL_ARGUMENT if a required pointer is NULL; EMPTY if there is no
 *         element to give back.
 */
dj_container_status_t
d_circular_array_pop_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
);

// 2.4.5
/**
 * @brief Pushes an element to the back, overwriting the oldest if full.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _element         pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if the element was added; OVERWRITTEN if the
 *         array was full and its oldest element was dropped to make room;
 *         NULL_ARGUMENT if _circular_array or _element is NULL.
 */
dj_container_status_t
d_circular_array_push_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _element
);

// 2.4.6
/**
 * @brief Pushes multiple elements, overwriting oldest elements if necessary.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _elements        pointer to elements to add.
 * @param[in]     _count           number of elements to add.
 * @return D_CONTAINER_STATUS_OK if the elements were added; OVERWRITTEN if
 *         there was room for fewer than _count of them and the oldest elements
 *         were dropped (of more than the capacity, only the last ones are
 *         kept); NULL_ARGUMENT if _circular_array is NULL, or _elements is NULL
 *         with a nonzero _count.
 */
dj_container_status_t
d_circular_array_push_all_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
);

// 2.5    Search
//------------------------------------------------------------------------------
// 2.5.1
/**
 * @brief Checks if the circular array contains the specified value.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @param[in] _value           pointer to value to search for.
 * @param[in] _comparator      comparison function.
 * @return D_CONTAINER_STATUS_OK if value is found; NO if not; NULL_ARGUMENT if
 *         a required pointer is NULL.
 */
dj_container_status_t
d_circular_array_contains(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator
);

// 2.5.2
/**
 * @brief Finds the first occurrence of the specified value.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[in]  _value           pointer to value to search for.
 * @param[in]  _comparator      comparison function.
 * @param[out] _out             receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _circular_array, _value,
 *         _comparator or _out is NULL. On a failure or NO, *_out is 0.
 */
dj_container_status_t
d_circular_array_find(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator,
    size_t*                         _out
);

// 2.5.3
/**
 * @brief Finds the last occurrence of the specified value.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[in]  _value           pointer to value to search for.
 * @param[in]  _comparator      comparison function.
 * @param[out] _out             receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence;
 *         NO if not found; NULL_ARGUMENT if _circular_array, _value,
 *         _comparator or _out is NULL. On a failure or NO, *_out is 0.
 */
dj_container_status_t
d_circular_array_find_last(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator,
    size_t*                         _out
);

// 2.5.4
/**
 * @brief Counts occurrences of the specified value.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @param[in] _value           pointer to value to count.
 * @param[in] _comparator      comparison function.
 * @return Number of occurrences, or 0 if not found or parameters invalid.
 */
size_t
d_circular_array_count_value(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator
);

// 2.6    Capacity and state queries
//------------------------------------------------------------------------------
// 2.6.1
/**
 * @brief Checks if the circular array contains no elements.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @return D_CONTAINER_STATUS_OK if empty; NO if not; NULL_ARGUMENT if
 *         _circular_array is NULL.
 */
dj_container_status_t
d_circular_array_is_empty(
    const struct dj_circular_array* _circular_array
);

// 2.6.2
/**
 * @brief Checks if the circular array has reached capacity.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @return D_CONTAINER_STATUS_OK if full; NO if not; NULL_ARGUMENT if
 *         _circular_array is NULL.
 */
dj_container_status_t
d_circular_array_is_full(
    const struct dj_circular_array* _circular_array
);

// 2.6.3
/**
 * @brief Returns the number of elements in the circular array.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @return Number of elements, or 0 if NULL.
 */
size_t
d_circular_array_count(
    const struct dj_circular_array* _circular_array
);

// 2.6.4
/**
 * @brief Returns the capacity of the circular array.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @return Capacity, or 0 if NULL.
 */
size_t
d_circular_array_capacity(
    const struct dj_circular_array* _circular_array
);

// 2.6.5
/**
 * @brief Returns the number of available slots in the circular array.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @return Available slots, or 0 if NULL.
 */
size_t
d_circular_array_available_space(
    const struct dj_circular_array* _circular_array
);

// 2.6.6
/**
 * @brief Returns the element size of the circular array.
 *
 * @param[in] _circular_array  pointer to circular array.
 * @return Element size in bytes, or 0 if NULL.
 */
size_t
d_circular_array_element_size(
    const struct dj_circular_array* _circular_array
);

// 2.7    Iteration
//------------------------------------------------------------------------------
// 2.7.1
/**
 * @brief Applies a function to each element in order (front to back).
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _apply_fn        function to apply to each element.
 */
void
d_circular_array_foreach(
    struct dj_circular_array* _circular_array,
    fn_apply                  _apply_fn
);

// 2.7.2
/**
 * @brief Applies a function to each element in reverse order (back to front).
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _apply_fn        function to apply to each element.
 */
void
d_circular_array_foreach_reverse(
    struct dj_circular_array* _circular_array,
    fn_apply                  _apply_fn
);

// 2.8    Mutation and reordering
//------------------------------------------------------------------------------
// 2.8.1
/**
 * @brief Resets the circular array to empty state without deallocating memory.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @return D_CONTAINER_STATUS_OK if cleared successfully; NULL_ARGUMENT if
 *         _circular_array is NULL.
 */
dj_container_status_t
d_circular_array_clear(
    struct dj_circular_array* _circular_array
);

// 2.8.2
/**
 * @brief Fills all capacity with the specified value.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _fill_value      pointer to value to fill with.
 * @return D_CONTAINER_STATUS_OK if filled successfully; NULL_ARGUMENT if
 *         _circular_array or _fill_value is NULL.
 */
dj_container_status_t
d_circular_array_fill(
    struct dj_circular_array* _circular_array,
    const void*               _fill_value
);

// 2.8.3
/**
 * @brief Rotates elements left by the specified amount.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _amount          number of positions to rotate.
 * @return D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if
 *         _circular_array is NULL.
 */
dj_container_status_t
d_circular_array_rotate_left(
    struct dj_circular_array* _circular_array,
    size_t                    _amount
);

// 2.8.4
/**
 * @brief Rotates elements right by the specified amount.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _amount          number of positions to rotate.
 * @return D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if
 *         _circular_array is NULL.
 */
dj_container_status_t
d_circular_array_rotate_right(
    struct dj_circular_array* _circular_array,
    size_t                    _amount
);

// 2.8.5
/**
 * @brief Reverses the order of elements in the circular array.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @return D_CONTAINER_STATUS_OK if reversed successfully; NULL_ARGUMENT if
 *         _circular_array is NULL; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_circular_array_reverse(
    struct dj_circular_array* _circular_array
);

// 2.8.6
/**
 * @brief Swaps two elements at the specified indices.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _index_a         first index (supports negative indexing).
 * @param[in]     _index_b         second index (supports negative indexing).
 * @return D_CONTAINER_STATUS_OK if swapped successfully; NULL_ARGUMENT if
 *         _circular_array is NULL; INDEX_RANGE if an index or a range is past
 *         the end; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_circular_array_swap(
    struct dj_circular_array* _circular_array,
    dj_index                  _index_a,
    dj_index                  _index_b
);

// 2.8.7
/**
 * @brief Sorts the elements using the provided comparator. Note: This
 *        linearizes the buffer as a side effect.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @param[in]     _comparator      comparison function.
 */
void
d_circular_array_sort(
    struct dj_circular_array* _circular_array,
    fn_comparator             _comparator
);

// 2.8.8
/**
 * @brief Rearranges internal storage so head is at index 0.
 *
 * @param[in,out] _circular_array  pointer to circular array.
 * @return D_CONTAINER_STATUS_OK if linearized successfully; NULL_ARGUMENT if
 *         _circular_array is NULL; NO_MEMORY if an allocation fails; OVERFLOW
 *         if a size computed from a count does not fit.
 */
dj_container_status_t
d_circular_array_linearize(
    struct dj_circular_array* _circular_array
);

// 2.9    Conversion and reporting
//------------------------------------------------------------------------------
// 2.9.1
/**
 * @brief Creates a new linear array containing copies of all elements.
 *
 * @param[in]  _circular_array  pointer to circular array.
 * @param[out] _out             receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to newly allocated array,
 *         or NULL for an empty ring; NULL_ARGUMENT if _circular_array or _out
 *         is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_to_linear_array(
    const struct dj_circular_array* _circular_array,
    void**                          _out
);

// 2.9.2
/**
 * @brief Copies elements to an existing buffer.
 *
 * @param[in]     _circular_array  pointer to circular array.
 * @param[in,out] _destination     pointer to destination buffer.
 * @param[in]     _dest_capacity   capacity of destination in elements.
 * @return D_CONTAINER_STATUS_OK if copied successfully; NULL_ARGUMENT if
 *         _circular_array or _destination is NULL; INDEX_RANGE if an index or a
 *         range is past the end.
 */
dj_container_status_t
d_circular_array_copy_to(
    const struct dj_circular_array* _circular_array,
    void*                           _destination,
    size_t                          _dest_capacity
);

// 2.10   Destruction
//------------------------------------------------------------------------------
// 2.10.1
/**
 * @brief Deallocates all memory associated with the circular array.
 *
 * @param[in,out] _circular_array  pointer to circular array to free. May be
 *                                 NULL.
 */
void
d_circular_array_free(
    struct dj_circular_array* _circular_array
);

// 2.10.2
/**
 * @brief Deallocates circular array using a custom function to free each
 *        element.
 *
 * @param[in,out] _circular_array  pointer to circular array to free. May be
 *                                 NULL.
 * @param[in]     _free_fn         function to call for each element. May be
 *                                 NULL.
 */
void
d_circular_array_free_deep(
    struct dj_circular_array* _circular_array,
    fn_free                   _free_fn
);

#endif  // DJINTERP_C_CONTAINER_ARRAY_CIRCULAR_ARRAY_H
