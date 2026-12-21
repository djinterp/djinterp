/*******************************************************************************
* djinterp [container]                                      circular_array_mtx.h
*
*   A thread-safe circular array (ring buffer) that wraps `dj_circular_array`
* with mutex-based synchronization. All operations acquire a lock before
* delegating to the underlying circular array, ensuring safe concurrent
* access from multiple threads.
*   This structure is ideal for producer-consumer queues, bounded logging
* buffers, and any multithreaded scenario requiring a fixed-capacity ring
* buffer.
*
* HOW TO USE
* ----------
*   Include circular_array_mtx.h for a ring buffer that several threads share:
* every d_circular_array_mtx_ call takes the buffer's mutex around the matching
* d_circular_array_ call, so the two read alike.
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
* path:      /inc/djinterp/c/container/array/circular_array_mtx.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CIRCULAR ARRAY MTX
    ------------------
    1.  Types
         1.  dj_circular_array_mtx
    2.  Construction
         1.  d_circular_array_mtx_new
         2.  d_circular_array_mtx_new_default_capacity
         3.  d_circular_array_mtx_new_from_arr
         4.  d_circular_array_mtx_new_from_args
         5.  d_circular_array_mtx_new_copy
         6.  d_circular_array_mtx_new_copy_resized
         7.  d_circular_array_mtx_new_fill
    3.  Element access
         1.  d_circular_array_mtx_get
         2.  d_circular_array_mtx_set
         3.  d_circular_array_mtx_front
         4.  d_circular_array_mtx_back
         5.  d_circular_array_mtx_peek
         6.  d_circular_array_mtx_peek_back
    4.  IV.1  Push and pop
         1.  d_circular_array_mtx_push
         2.  d_circular_array_mtx_push_front
         3.  d_circular_array_mtx_push_back
         4.  d_circular_array_mtx_push_all
         5.  d_circular_array_mtx_push_all_front
         6.  d_circular_array_mtx_pop_to
         7.  d_circular_array_mtx_pop_front_to
         8.  d_circular_array_mtx_pop_back_to
    5.  IV.2  Overwriting pushes
         1.  d_circular_array_mtx_push_overwrite
         2.  d_circular_array_mtx_push_front_overwrite
         3.  d_circular_array_mtx_push_all_overwrite
    6.  IV.3  Bulk operations
         1.  d_circular_array_mtx_clear
         2.  d_circular_array_mtx_fill
         3.  d_circular_array_mtx_rotate_left
         4.  d_circular_array_mtx_rotate_right
         5.  d_circular_array_mtx_reverse
         6.  d_circular_array_mtx_swap
    7.  Queries
         1.  d_circular_array_mtx_is_empty
         2.  d_circular_array_mtx_is_full
         3.  d_circular_array_mtx_count
         4.  d_circular_array_mtx_capacity
         5.  d_circular_array_mtx_available_space
         6.  d_circular_array_mtx_element_size
    8.  Search
         1.  d_circular_array_mtx_contains
         2.  d_circular_array_mtx_find
         3.  d_circular_array_mtx_find_last
         4.  d_circular_array_mtx_count_value
    9.  Conversion
         1.  d_circular_array_mtx_to_linear_array
         2.  d_circular_array_mtx_copy_to
    10. Iteration
         1.  d_circular_array_mtx_foreach
         2.  d_circular_array_mtx_foreach_reverse
    11. Utilities
         1.  d_circular_array_mtx_sort
         2.  d_circular_array_mtx_linearize
    12. Locking
         1.  d_circular_array_mtx_lock
         2.  d_circular_array_mtx_trylock
         3.  d_circular_array_mtx_unlock
    13. Memory management
         1.  d_circular_array_mtx_free
         2.  d_circular_array_mtx_free_deep
*/

#ifndef DJINTERP_C_CONTAINER_ARRAY_CIRCULAR_ARRAY_MTX_H
#define DJINTERP_C_CONTAINER_ARRAY_CIRCULAR_ARRAY_MTX_H 1

// std
#include <stdarg.h>  // va_list, va_start, va_arg (the source's)
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../memory/dmemory.h"  // d_memset (the source's)
#include "../../sync/dmutex.h"     // dj_mutex_t, mutex
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "./array_common.h"        // size_t, dj_index, fn_comparator
#include "./circular_array.h"      // dj_circular_array
#include "../container_codes.h"    // dj_container_status_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CIRCULAR ARRAY MTX
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_circular_array_mtx
//   type: a thread-safe wrapper around `dj_circular_array`. All operations
// acquire the internal mutex before delegating to the underlying buffer.
//   The mutex is held for the whole of each call, so a caller that needs
// two operations to be atomic together must take the lock itself with
// d_circular_array_mtx_lock.
struct dj_circular_array_mtx
{
    struct dj_circular_array* buffer;
    dj_mutex_t                mutex;
};

// 1.2    Construction
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Creates and initializes a new thread-safe empty circular array with
 *        memory allocated for the specified capacity and element size.
 *
 * @param[in]  _capacity      maximum number of elements the buffer can contain.
 *                            Must be greater than 0.
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new
 *         dj_circular_array_mtx; NULL_ARGUMENT if _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit; LOCK if a lock cannot be taken. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_new(
    size_t                         _capacity,
    size_t                         _element_size,
    struct dj_circular_array_mtx** _out
);

// 1.2.2
/**
 * @brief Creates a new thread-safe circular array with the default capacity.
 *
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new
 *         dj_circular_array_mtx; NULL_ARGUMENT if _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit; LOCK if a lock cannot be taken. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_new_default_capacity(
    size_t                         _element_size,
    struct dj_circular_array_mtx** _out
);

// 1.2.3
/**
 * @brief Creates and initializes a new thread-safe circular array from an
 *        existing array.
 *
 * @param[in]  _capacity      maximum number of elements the buffer can contain.
 *                            Must be > 0.
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[in]  _source        source array to copy elements from. Must not be
 *                            NULL.
 * @param[in]  _source_count  number of elements in the source array.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new
 *         dj_circular_array_mtx pre-populated with array data; NULL_ARGUMENT if
 *         _out is NULL; INVALID_ARGUMENT if an argument is outside its domain;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit; LOCK if a lock cannot be taken. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_new_from_arr(
    size_t                         _capacity,
    size_t                         _element_size,
    const void*                    _source,
    size_t                         _source_count,
    struct dj_circular_array_mtx** _out
);

// 1.2.4
/**
 * @brief Creates a new thread-safe circular array from variadic arguments.
 *        Note: collects variadic arguments into a temporary array, then
 *        delegates to d_circular_array_new_from_arr. For element types larger
 *        than sizeof(void*), each variadic argument should be a pointer to the
 *        element data.
 *
 * @param[in]  _capacity      maximum number of elements the buffer can contain.
 *                            Must be > 0.
 * @param[in]  _element_size  size in bytes of each element. Must be > 0.
 * @param[in]  _arg_count     number of variadic arguments to process.
 * @param[out] _out           receives the result; must not be NULL.
 * @param[in]  ...            variadic arguments containing the element data.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new
 *         dj_circular_array_mtx; NULL_ARGUMENT if _out is NULL;
 *         INVALID_ARGUMENT if _capacity is 0 or _element_size is 0; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit; LOCK if a lock cannot be taken. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_new_from_args(
    size_t                         _capacity,
    size_t                         _element_size,
    size_t                         _arg_count,
    struct dj_circular_array_mtx** _out,
    ...
);

// 1.2.5
/**
 * @brief Creates a complete thread-safe copy of an existing
 *        dj_circular_array_mtx. Note: acquires the source mutex for the
 *        duration of the copy.
 *
 * @param[in]  _other  pointer to the dj_circular_array_mtx to copy. Must not be
 *                     NULL.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new
 *         dj_circular_array_mtx that is a copy of the source; NULL_ARGUMENT if
 *         _other or _out is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit; LOCK if a lock cannot be taken.
 *         On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_new_copy(
    const struct dj_circular_array_mtx* _other,
    struct dj_circular_array_mtx**      _out
);

// 1.2.6
/**
 * @brief Creates a thread-safe copy of an existing dj_circular_array_mtx with a
 *        different capacity. Acquires the source mutex for the duration of the
 *        copy.
 *
 * @param[in]  _other         pointer to the dj_circular_array_mtx to copy. Must
 *                            not be NULL.
 * @param[in]  _new_capacity  new capacity for the copy. Must be >= current
 *                            count.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new
 *         dj_circular_array_mtx with the new capacity; NULL_ARGUMENT if _other
 *         or _out is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit; LOCK if a lock cannot be taken. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_new_copy_resized(
    const struct dj_circular_array_mtx* _other,
    size_t                              _new_capacity,
    struct dj_circular_array_mtx**      _out
);

// 1.2.7
/**
 * @brief Creates a new thread-safe circular array filled with a specified
 *        value.
 *
 * @param[in]  _capacity      capacity of the new circular array.
 * @param[in]  _element_size  size of each element.
 * @param[in]  _fill_value    pointer to the value to fill with.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to new
 *         dj_circular_array_mtx filled with the value; NULL_ARGUMENT if _out is
 *         NULL; INVALID_ARGUMENT if an argument is outside its domain;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit; LOCK if a lock cannot be taken. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_new_fill(
    size_t                         _capacity,
    size_t                         _element_size,
    const void*                    _fill_value,
    struct dj_circular_array_mtx** _out
);

// 1.3    Element access
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Copies the element at the specified logical index into the output
 *        buffer.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[in]     _index      logical index (supports negative indexing).
 * @param[out]    _out_value  pointer to buffer to receive the element copy.
 * @return D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if _mtx or
 *         _out_value is NULL; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_circular_array_mtx_get(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index,
    void*                         _out_value
);

// 1.3.2
/**
 * @brief Sets the value at the specified logical index.
 *
 * @param[in,out] _mtx    pointer to thread-safe circular array.
 * @param[in]     _index  logical index (supports negative indexing).
 * @param[in]     _value  pointer to value to set.
 * @return D_CONTAINER_STATUS_OK if value was set; NULL_ARGUMENT if _mtx is
 *         NULL; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_circular_array_mtx_set(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index,
    const void*                   _value
);

// 1.3.3
/**
 * @brief Copies the front (oldest) element into the output buffer.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[out]    _out_value  pointer to buffer to receive the element copy.
 * @return D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if _mtx or
 *         _out_value is NULL; EMPTY if there is no element to give back.
 */
dj_container_status_t
d_circular_array_mtx_front(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
);

// 1.3.4
/**
 * @brief Copies the back (newest) element into the output buffer.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[out]    _out_value  pointer to buffer to receive the element copy.
 * @return D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if _mtx or
 *         _out_value is NULL; EMPTY if there is no element to give back.
 */
dj_container_status_t
d_circular_array_mtx_back(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
);

// 1.3.5
/**
 * @brief Copies the front element into the output buffer without removing it.
 *        Alias for d_circular_array_mtx_front.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[out]    _out_value  pointer to buffer to receive the element copy.
 * @return D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if a
 *         required pointer is NULL; EMPTY if there is no element to give back.
 */
dj_container_status_t
d_circular_array_mtx_peek(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
);

// 1.3.6
/**
 * @brief Copies the back element into the output buffer without removing it.
 *        Alias for d_circular_array_mtx_back.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[out]    _out_value  pointer to buffer to receive the element copy.
 * @return D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if a
 *         required pointer is NULL; EMPTY if there is no element to give back.
 */
dj_container_status_t
d_circular_array_mtx_peek_back(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
);

// 1.4    IV.1  Push and pop
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Adds an element to the back of the circular array. Alias for
 *        d_circular_array_mtx_push_back.
 *
 * @param[in,out] _mtx      pointer to thread-safe circular array.
 * @param[in]     _element  pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if a
 *         required pointer is NULL; FULL if there is no room, and the capacity
 *         is fixed.
 */
dj_container_status_t
d_circular_array_mtx_push(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
);

// 1.4.2
/**
 * @brief Adds an element to the front of the circular array.
 *
 * @param[in,out] _mtx      pointer to thread-safe circular array.
 * @param[in]     _element  pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if _mtx is
 *         NULL; FULL if there is no room, and the capacity is fixed.
 */
dj_container_status_t
d_circular_array_mtx_push_front(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
);

// 1.4.3
/**
 * @brief Adds an element to the back of the circular array.
 *
 * @param[in,out] _mtx      pointer to thread-safe circular array.
 * @param[in]     _element  pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if _mtx is
 *         NULL; FULL if there is no room, and the capacity is fixed.
 */
dj_container_status_t
d_circular_array_mtx_push_back(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
);

// 1.4.4
/**
 * @brief Pushes multiple elements to the back of the circular array. Atomic
 *        operation - either all elements are pushed or none.
 *
 * @param[in,out] _mtx       pointer to thread-safe circular array.
 * @param[in]     _elements  pointer to elements to add.
 * @param[in]     _count     number of elements to add.
 * @return D_CONTAINER_STATUS_OK if all elements were added successfully;
 *         NULL_ARGUMENT if _mtx is NULL, or _elements is NULL with a nonzero
 *         _count; FULL if there is no room, and the capacity is fixed.
 */
dj_container_status_t
d_circular_array_mtx_push_all(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
);

// 1.4.5
/**
 * @brief Pushes multiple elements to the front of the circular array. Atomic
 *        operation - either all elements are pushed or none. Elements are added
 *        in order, so first element becomes the new front.
 *
 * @param[in,out] _mtx       pointer to thread-safe circular array.
 * @param[in]     _elements  pointer to elements to add.
 * @param[in]     _count     number of elements to add.
 * @return D_CONTAINER_STATUS_OK if all elements were added successfully;
 *         NULL_ARGUMENT if _mtx is NULL, or _elements is NULL with a nonzero
 *         _count; FULL if there is no room, and the capacity is fixed.
 */
dj_container_status_t
d_circular_array_mtx_push_all_front(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
);

// 1.4.6
/**
 * @brief Removes the front element and copies it to the output buffer. Alias
 *        for d_circular_array_mtx_pop_front_to.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[out]    _out_value  pointer to buffer to receive the element.
 * @return D_CONTAINER_STATUS_OK if element was removed and copied;
 *         NULL_ARGUMENT if a required pointer is NULL; EMPTY if there is no
 *         element to give back.
 */
dj_container_status_t
d_circular_array_mtx_pop_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
);

// 1.4.7
/**
 * @brief Removes the front element and copies it to the output buffer.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[out]    _out_value  pointer to buffer to receive the element.
 * @return D_CONTAINER_STATUS_OK if element was removed and copied;
 *         NULL_ARGUMENT if _mtx is NULL; EMPTY if there is no element to give
 *         back.
 */
dj_container_status_t
d_circular_array_mtx_pop_front_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
);

// 1.4.8
/**
 * @brief Removes the back element and copies it to the output buffer.
 *
 * @param[in,out] _mtx        pointer to thread-safe circular array.
 * @param[out]    _out_value  pointer to buffer to receive the element.
 * @return D_CONTAINER_STATUS_OK if element was removed and copied;
 *         NULL_ARGUMENT if _mtx is NULL; EMPTY if there is no element to give
 *         back.
 */
dj_container_status_t
d_circular_array_mtx_pop_back_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
);

// 1.5    IV.2  Overwriting pushes
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Pushes an element to the back, overwriting the oldest if full.
 *
 * @param[in,out] _mtx      pointer to thread-safe circular array.
 * @param[in]     _element  pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; OVERWRITTEN when the
 *         oldest element was dropped to make room; NULL_ARGUMENT if _mtx is
 *         NULL.
 */
dj_container_status_t
d_circular_array_mtx_push_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
);

// 1.5.2
/**
 * @brief Pushes an element to the front, overwriting the newest if full.
 *
 * @param[in,out] _mtx      pointer to thread-safe circular array.
 * @param[in]     _element  pointer to element to add.
 * @return D_CONTAINER_STATUS_OK if element was added; OVERWRITTEN when the
 *         oldest element was dropped to make room; NULL_ARGUMENT if _mtx is
 *         NULL.
 */
dj_container_status_t
d_circular_array_mtx_push_front_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
);

// 1.5.3
/**
 * @brief Pushes multiple elements, overwriting oldest elements if necessary.
 *
 * @param[in,out] _mtx       pointer to thread-safe circular array.
 * @param[in]     _elements  pointer to elements to add.
 * @param[in]     _count     number of elements to add.
 * @return D_CONTAINER_STATUS_OK if elements were added; OVERWRITTEN when the
 *         oldest element was dropped to make room; NULL_ARGUMENT if _mtx is
 *         NULL, or _elements is NULL with a nonzero _count.
 */
dj_container_status_t
d_circular_array_mtx_push_all_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
);

// 1.6    IV.3  Bulk operations
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Resets the circular array to empty state without deallocating memory.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_CONTAINER_STATUS_OK if cleared successfully; NULL_ARGUMENT if _mtx
 *         is NULL.
 */
dj_container_status_t
d_circular_array_mtx_clear(
    struct dj_circular_array_mtx* _mtx
);

// 1.6.2
/**
 * @brief Fills all capacity with the specified value.
 *
 * @param[in,out] _mtx         pointer to thread-safe circular array.
 * @param[in]     _fill_value  pointer to value to fill with.
 * @return D_CONTAINER_STATUS_OK if filled successfully; NULL_ARGUMENT if _mtx
 *         is NULL.
 */
dj_container_status_t
d_circular_array_mtx_fill(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _fill_value
);

// 1.6.3
/**
 * @brief Rotates elements left by the specified amount.
 *
 * @param[in,out] _mtx     pointer to thread-safe circular array.
 * @param[in]     _amount  number of positions to rotate.
 * @return D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if _mtx
 *         is NULL.
 */
dj_container_status_t
d_circular_array_mtx_rotate_left(
    struct dj_circular_array_mtx* _mtx,
    size_t                        _amount
);

// 1.6.4
/**
 * @brief Rotates elements right by the specified amount.
 *
 * @param[in,out] _mtx     pointer to thread-safe circular array.
 * @param[in]     _amount  number of positions to rotate.
 * @return D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if _mtx
 *         is NULL.
 */
dj_container_status_t
d_circular_array_mtx_rotate_right(
    struct dj_circular_array_mtx* _mtx,
    size_t                        _amount
);

// 1.6.5
/**
 * @brief Reverses the order of elements in the circular array.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_CONTAINER_STATUS_OK if reversed successfully; NULL_ARGUMENT if _mtx
 *         is NULL; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_circular_array_mtx_reverse(
    struct dj_circular_array_mtx* _mtx
);

// 1.6.6
/**
 * @brief Swaps two elements at the specified indices.
 *
 * @param[in,out] _mtx      pointer to thread-safe circular array.
 * @param[in]     _index_a  first index (supports negative indexing).
 * @param[in]     _index_b  second index (supports negative indexing).
 * @return D_CONTAINER_STATUS_OK if swapped successfully; NULL_ARGUMENT if _mtx
 *         is NULL; INDEX_RANGE if an index or a range is past the end;
 *         NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_circular_array_mtx_swap(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index_a,
    dj_index                      _index_b
);

// 1.7    Queries
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Checks if the circular array contains no elements.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_CONTAINER_STATUS_OK if empty; NO if not; NULL_ARGUMENT if _mtx is
 *         NULL.
 */
dj_container_status_t
d_circular_array_mtx_is_empty(
    struct dj_circular_array_mtx* _mtx
);

// 1.7.2
/**
 * @brief Checks if the circular array has reached capacity.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_CONTAINER_STATUS_OK if full; NO if not; NULL_ARGUMENT if _mtx is
 *         NULL.
 */
dj_container_status_t
d_circular_array_mtx_is_full(
    struct dj_circular_array_mtx* _mtx
);

// 1.7.3
/**
 * @brief Returns the number of elements in the circular array.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return Number of elements, or 0 if NULL.
 */
size_t
d_circular_array_mtx_count(
    struct dj_circular_array_mtx* _mtx
);

// 1.7.4
/**
 * @brief Returns the capacity of the circular array.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return Capacity, or 0 if NULL.
 */
size_t
d_circular_array_mtx_capacity(
    struct dj_circular_array_mtx* _mtx
);

// 1.7.5
/**
 * @brief Returns the number of available slots in the circular array.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return Available slots, or 0 if NULL.
 */
size_t
d_circular_array_mtx_available_space(
    struct dj_circular_array_mtx* _mtx
);

// 1.7.6
/**
 * @brief Returns the element size of the circular array.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return Element size in bytes, or 0 if NULL.
 */
size_t
d_circular_array_mtx_element_size(
    struct dj_circular_array_mtx* _mtx
);

// 1.8    Search
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Checks if the circular array contains the specified value.
 *
 * @param[in,out] _mtx         pointer to thread-safe circular array.
 * @param[in]     _value       pointer to value to search for.
 * @param[in]     _comparator  comparison function.
 * @return D_CONTAINER_STATUS_OK if value is found; NO if not; NULL_ARGUMENT if
 *         _mtx is NULL.
 */
dj_container_status_t
d_circular_array_mtx_contains(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator
);

// 1.8.2
/**
 * @brief Finds the first occurrence of the specified value.
 *
 * @param[in,out] _mtx         pointer to thread-safe circular array.
 * @param[in]     _value       pointer to value to search for.
 * @param[in]     _comparator  comparison function.
 * @param[out]    _out         receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _mtx or _out is NULL. On a failure
 *         or NO, *_out is 0.
 */
dj_container_status_t
d_circular_array_mtx_find(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator,
    size_t*                       _out
);

// 1.8.3
/**
 * @brief Finds the last occurrence of the specified value.
 *
 * @param[in,out] _mtx         pointer to thread-safe circular array.
 * @param[in]     _value       pointer to value to search for.
 * @param[in]     _comparator  comparison function.
 * @param[out]    _out         receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence;
 *         NO if not found; NULL_ARGUMENT if _mtx or _out is NULL. On a failure
 *         or NO, *_out is 0.
 */
dj_container_status_t
d_circular_array_mtx_find_last(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator,
    size_t*                       _out
);

// 1.8.4
/**
 * @brief Counts occurrences of the specified value.
 *
 * @param[in,out] _mtx         pointer to thread-safe circular array.
 * @param[in]     _value       pointer to value to count.
 * @param[in]     _comparator  comparison function.
 * @return Number of occurrences, or 0 if not found or parameters invalid.
 */
size_t
d_circular_array_mtx_count_value(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator
);

// 1.9    Conversion
//------------------------------------------------------------------------------
// 1.9.1
/**
 * @brief Creates a new linear array containing copies of all elements.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @param[out]    _out  receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to newly allocated array,
 *         or NULL for an empty ring; NULL_ARGUMENT if _mtx or _out is NULL;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_circular_array_mtx_to_linear_array(
    struct dj_circular_array_mtx* _mtx,
    void**                        _out
);

// 1.9.2
/**
 * @brief Copies elements to an existing buffer.
 *
 * @param[in,out] _mtx            pointer to thread-safe circular array.
 * @param[in,out] _destination    pointer to destination buffer.
 * @param[in]     _dest_capacity  capacity of destination in elements.
 * @return D_CONTAINER_STATUS_OK if copied successfully; NULL_ARGUMENT if _mtx
 *         is NULL; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_circular_array_mtx_copy_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _destination,
    size_t                        _dest_capacity
);

// 1.10   Iteration
//------------------------------------------------------------------------------
// 1.10.1
/**
 * @brief Applies a function to each element in order (front to back). Note: the
 *        callback executes while the mutex is held. The callback must not call
 *        any dj_circular_array_mtx functions on the same instance, as this will
 *        deadlock.
 *
 * @param[in,out] _mtx       pointer to thread-safe circular array.
 * @param[in]     _apply_fn  function to apply to each element.
 */
void
d_circular_array_mtx_foreach(
    struct dj_circular_array_mtx* _mtx,
    fn_apply                      _apply_fn
);

// 1.10.2
/**
 * @brief Applies a function to each element in reverse order (back to front).
 *        Note: the callback executes while the mutex is held. The callback must
 *        not call any dj_circular_array_mtx functions on the same instance, as
 *        this will deadlock.
 *
 * @param[in,out] _mtx       pointer to thread-safe circular array.
 * @param[in]     _apply_fn  function to apply to each element.
 */
void
d_circular_array_mtx_foreach_reverse(
    struct dj_circular_array_mtx* _mtx,
    fn_apply                      _apply_fn
);

// 1.11   Utilities
//------------------------------------------------------------------------------
// 1.11.1
/**
 * @brief Sorts the elements using the provided comparator. Note: this
 *        linearizes the buffer as a side effect.
 *
 * @param[in,out] _mtx         pointer to thread-safe circular array.
 * @param[in]     _comparator  comparison function.
 */
void
d_circular_array_mtx_sort(
    struct dj_circular_array_mtx* _mtx,
    fn_comparator                 _comparator
);

// 1.11.2
/**
 * @brief Rearranges internal storage so head is at index 0.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_CONTAINER_STATUS_OK if linearized successfully; NULL_ARGUMENT if
 *         _mtx is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit.
 */
dj_container_status_t
d_circular_array_mtx_linearize(
    struct dj_circular_array_mtx* _mtx
);

// 1.12   Locking
//------------------------------------------------------------------------------
// 1.12.1
/**
 * @brief Manually acquires the mutex. Use for compound operations that require
 *        multiple accesses to remain atomic. Must be paired with a
 *        corresponding call to d_circular_array_mtx_unlock.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_MUTEX_SUCCESS on success, or a negative error code on failure.
 */
int
d_circular_array_mtx_lock(
    struct dj_circular_array_mtx* _mtx
);

// 1.12.2
/**
 * @brief Attempts to acquire the mutex without blocking.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_MUTEX_SUCCESS if the lock was acquired, D_MUTEX_BUSY if the lock is
 *         already held by another thread, or D_MUTEX_ERROR on failure.
 */
int
d_circular_array_mtx_trylock(
    struct dj_circular_array_mtx* _mtx
);

// 1.12.3
/**
 * @brief Releases the mutex previously acquired by d_circular_array_mtx_lock or
 *        d_circular_array_mtx_trylock.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array.
 * @return D_MUTEX_SUCCESS on success, or a negative error code on failure.
 */
int
d_circular_array_mtx_unlock(
    struct dj_circular_array_mtx* _mtx
);

// 1.13   Memory management
//------------------------------------------------------------------------------
// 1.13.1
/**
 * @brief Deallocates all memory associated with the thread-safe circular array,
 *        including the mutex and the underlying buffer.
 *
 * @param[in,out] _mtx  pointer to thread-safe circular array to free. May be
 *                      NULL.
 */
void
d_circular_array_mtx_free(
    struct dj_circular_array_mtx* _mtx
);

// 1.13.2
/**
 * @brief Deallocates the thread-safe circular array using a custom function to
 *        free each element, then destroys the mutex and wrapper.
 *
 * @param[in,out] _mtx      pointer to thread-safe circular array to free. May
 *                          be NULL.
 * @param[in]     _free_fn  function to call for each element. May be NULL.
 */
void
d_circular_array_mtx_free_deep(
    struct dj_circular_array_mtx* _mtx,
    fn_free                       _free_fn
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_ARRAY_CIRCULAR_ARRAY_MTX_H
