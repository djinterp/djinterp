/*******************************************************************************
* djinterp [container]                                           buffer_common.h
*
* Common utilities and helper functions for buffer implementations.
*
*   Supports two write modes that can be combined per-buffer:
*
*   RESIZE mode:
*     The buffer grows by reallocating its backing store in place. This is
*     the traditional contiguous-array model.
*
*   APPEND mode:
*     Additional data is attached as a linked list of chunks rather than
*     reallocating. This avoids large copies at the cost of non-contiguous
*     storage. Chunk capacity is determined per-call: the default is
*     exactly the size needed; callers may request a larger capacity
*     (>= size needed). Use `consolidate` to flatten all chunks into a
*     single contiguous allocation.
*
* HOW TO USE
* ----------
*   Included by the buffer headers rather than by callers: the d_buffer_common_
* functions initialise a buffer, manage its chunks, set, append, insert and
* consume its elements, for dj_text_buffer and the other buffers.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header needs a 64-bit integer type
* and compiles to nothing where the build has none (RE_STD_HAS_INT64).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/buffer/buffer_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.29
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BUFFER COMMON
    -------------
    1.  Macros
         1.  D_BUFFER_DEFAULT_CAPACITY
         2.  D_BUFFER_GROWTH_FACTOR
         3.  dj_buffer_write_mode
         4.  dj_buffer_chunk
         5.  dj_buffer_chunk_list
    2.  Creation and initialization
         1.  d_buffer_common_init_sized
         2.  d_buffer_common_init_from_data
         3.  d_buffer_common_init_from_args
         4.  d_buffer_common_init_copy
         5.  d_buffer_common_init_fill
         6.  d_buffer_common_alloc
         7.  d_buffer_common_chunk_new
         8.  d_buffer_common_chunk_list_init
    3.  Element access
         1.  d_buffer_common_get_element
         2.  d_buffer_common_set_element
         3.  d_buffer_common_peek_front
         4.  d_buffer_common_peek_back
         5.  d_buffer_common_append_data
         6.  d_buffer_common_prepend_data
         7.  d_buffer_common_insert_data
         8.  d_buffer_common_append_data_chunked
         9.  d_buffer_common_get_element_chunked
         10. d_buffer_common_consume_front
         11. d_buffer_common_consume_back
    4.  Insertion and removal
         1.  d_buffer_common_append_element
         2.  d_buffer_common_prepend_element
         3.  d_buffer_common_insert_element
         4.  d_buffer_common_append_element_chunked
         5.  d_buffer_common_remove_element
         6.  d_buffer_common_remove_range
    5.  Search
         1.  d_buffer_common_contains
         2.  d_buffer_common_find
         3.  d_buffer_common_find_last
    6.  Capacity and state queries
         1.  d_buffer_common_ensure_capacity
         2.  d_buffer_common_total_count
         3.  d_buffer_common_is_empty
         4.  d_buffer_common_is_full
         5.  d_buffer_common_count_matching
         6.  d_buffer_common_validate_capacity
    7.  Mutation and reordering
         1.  d_buffer_common_clear
         2.  d_buffer_common_reverse
         3.  d_buffer_common_sort
    8.  Conversion and reporting
         1.  d_buffer_common_resize_to_fit
         2.  d_buffer_common_copy_to
         3.  d_buffer_common_copy_range_to
    9.  Operations
         1.  d_buffer_common_calc_growth
         2.  d_buffer_common_consolidate
         3.  d_buffer_common_utilization
         4.  d_buffer_common_filter
         5.  d_buffer_common_filter_in_place
         6.  d_buffer_common_filter_indices
         7.  d_buffer_common_filter_chunked
         8.  d_buffer_common_validate_params
         9.  d_buffer_common_validate_index
    10. Destruction
         1.  d_buffer_common_chunk_free
         2.  d_buffer_common_chunk_list_free
         3.  d_buffer_common_free_data
         4.  d_buffer_common_free_data_deep
*/

#ifndef DJINTERP_C_CONTAINER_BUFFER_COMMON_H
#define DJINTERP_C_CONTAINER_BUFFER_COMMON_H 1

// std
#include <limits.h>  // INT_MAX, INT_MIN
#include <math.h>    // fabs, sqrt
#include <stdarg.h>  // va_list
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"           // framework root
#include "../../memory/dmemory.h"     // d_memset (the source's)
#include "../../functional/filter.h"  // dj_filter_chain
#include "../container.h"             // dj_merge_conflict_flag,
                                      // dj_container_batch
#include "../container_codes.h"       // dj_container_status_t
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64


D_EXTERN_C_BEGIN

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  BUFFER COMMON
//==============================================================================

// 1.1    Macros
//------------------------------------------------------------------------------
// 1.1.1
// D_BUFFER_DEFAULT_CAPACITY
//   constant: the default capacity, in number of elements, that a new buffer
// has by default.
#ifndef D_BUFFER_DEFAULT_CAPACITY
    #define D_BUFFER_DEFAULT_CAPACITY 256
#endif  // D_BUFFER_DEFAULT_CAPACITY

// 1.1.2
// D_BUFFER_GROWTH_FACTOR
//   constant: the factor by which buffer capacity is multiplied when automatic
// growth occurs (resize mode).
#ifndef D_BUFFER_GROWTH_FACTOR
    #define D_BUFFER_GROWTH_FACTOR 1.5
#endif  // D_BUFFER_GROWTH_FACTOR

// 1.1.3
// dj_buffer_write_mode
//   enum: selects the write strategy when a buffer needs more space.
// D_BUFFER_WRITE_RESIZE - grow the contiguous allocation (realloc).
// D_BUFFER_WRITE_APPEND - attach a new chunk (linked list).
// D_BUFFER_WRITE_DEFAULT - alias for resize mode.
enum dj_buffer_write_mode
{
    D_BUFFER_WRITE_RESIZE  = 0,
    D_BUFFER_WRITE_APPEND  = 1,
    D_BUFFER_WRITE_DEFAULT = 0
};

// 1.1.4
// dj_buffer_chunk
//   struct: a single overflow chunk used by append-mode buffers. Chunks form a
// singly-linked list appended after the primary allocation is full.
struct dj_buffer_chunk
{
    void*                   elements;   // chunk payload
    size_t                  count;      // occupied element count
    size_t                  capacity;   // total element slots
    struct dj_buffer_chunk* next;       // next chunk, or NULL
};

// 1.1.5
// dj_buffer_chunk_list
//   struct: head of the overflow chunk chain. Kept as a separate descriptor so
// that buffers which never enter append mode pay no per-instance cost.
struct dj_buffer_chunk_list
{
    struct dj_buffer_chunk* head;         // first overflow chunk
    struct dj_buffer_chunk* tail;         // last overflow chunk (fast append)
    size_t                  chunk_count;  // number of overflow chunks
    size_t                  total_count;  // total elements across all chunks
};

// 1.2    Creation and initialization
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Initializes a buffer with a specified capacity.
 *
 * @param[out]    _destination       out pointer to receive the allocation.
 * @param[in,out] _count             out pointer to receive the element count
 *                                   (set to 0).
 * @param[in,out] _capacity          out pointer to receive the capacity.
 * @param[in]     _element_size      size of each element in bytes.
 * @param[in]     _initial_capacity  desired initial capacity; defaults to
 *                                   D_BUFFER_DEFAULT_CAPACITY if 0.
 * @return D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
 *         _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_buffer_common_init_sized(
    void**  _destination,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _initial_capacity
);

// 1.2.2
/**
 * @brief Initializes a buffer by copying data from a source array.
 *
 * @param[out]    _destination     out pointer to receive the allocation.
 * @param[in,out] _count           out pointer to receive the element count.
 * @param[in,out] _capacity        out pointer to receive the capacity.
 * @param[in]     _element_size    size of each element in bytes.
 * @param[in]     _source          pointer to source data.
 * @param[in]     _source_count    number of elements in source.
 * @param[in]     _extra_capacity  additional capacity beyond source count.
 * @return D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
 *         _destination, _count, _capacity or _source is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit.
 */
dj_container_status_t
d_buffer_common_init_from_data(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    size_t      _extra_capacity
);

// 1.2.3
/**
 * @brief Initializes a buffer from a va_list of element pointers.
 *
 * @param[out]    _destination   out pointer to receive the allocation.
 * @param[in,out] _count         out pointer to receive the element count.
 * @param[in,out] _capacity      out pointer to receive the capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _arg_count     number of variadic arguments.
 * @param[in]     _args          va_list of element pointers.
 * @return D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
 *         _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_buffer_common_init_from_args(
    void**  _destination,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
);

// 1.2.4
/**
 * @brief Initializes a buffer as an exact copy of source data.
 *
 * @param[out]    _destination   out pointer to receive the allocation.
 * @param[in,out] _count         out pointer to receive the element count.
 * @param[in,out] _capacity      out pointer to receive the capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _source        pointer to source data.
 * @param[in]     _source_count  number of elements in source.
 * @return D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if a
 *         required pointer is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit.
 */
dj_container_status_t
d_buffer_common_init_copy(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
);

// 1.2.5
/**
 * @brief Initializes a buffer filled with copies of a single value.
 *
 * @param[out]    _destination   out pointer to receive the allocation.
 * @param[in,out] _count         out pointer to receive the element count.
 * @param[in,out] _capacity      out pointer to receive the capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _size          number of copies to make.
 * @param[in]     _value         pointer to the value to replicate.
 * @return D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
 *         _destination, _count, _capacity or _value is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit.
 */
dj_container_status_t
d_buffer_common_init_fill(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    size_t      _size,
    const void* _value
);

// 1.2.6
/**
 * @brief Allocates and zero-initializes memory for a buffer.
 *
 * @param[in]  _element_size  size of each element in bytes.
 * @param[in]  _capacity      number of elements to allocate.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the allocated memory;
 *         NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0
 *         or _capacity is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_buffer_common_alloc(
    size_t _element_size,
    size_t _capacity,
    void** _out
);

// 1.2.7
/**
 * @brief Allocates a new chunk with the specified capacity.
 *
 * @param[in]  _element_size  size of each element in bytes.
 * @param[in]  _capacity      number of elements the chunk can hold.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new chunk;
 *         NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0
 *         or _capacity is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_buffer_common_chunk_new(
    size_t                   _element_size,
    size_t                   _capacity,
    struct dj_buffer_chunk** _out
);

// 1.2.8
/**
 * @brief Initializes a chunk list to empty state.
 *
 * @param[in,out] _list  pointer to the chunk list.
 */
void
d_buffer_common_chunk_list_init(
    struct dj_buffer_chunk_list* _list
);

// 1.3    Element access
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Returns a pointer to the element at the specified index.
 *
 * @param[in]  _elements      pointer to the buffer data.
 * @param[in]  _count         number of occupied elements.
 * @param[in]  _element_size  size of each element in bytes.
 * @param[in]  _index         index of the desired element.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the element;
 *         NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_buffer_common_get_element(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    dj_index    _index,
    void**      _out
);

// 1.3.2
/**
 * @brief Sets the value of an element at the specified index.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in]     _count         number of occupied elements.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _index         index of the element to set.
 * @param[in]     _value         pointer to the new value.
 * @return D_CONTAINER_STATUS_OK if the element was set successfully;
 *         NULL_ARGUMENT if _elements or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_buffer_common_set_element(
    void*       _elements,
    size_t      _count,
    size_t      _element_size,
    dj_index    _index,
    const void* _value
);

// 1.3.3
/**
 * @brief Returns a pointer to the first element.
 *
 * @param[in]  _elements      pointer to the buffer data.
 * @param[in]  _count         number of occupied elements.
 * @param[in]  _element_size  size of each element in bytes.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the first element;
 *         NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; EMPTY if there is no element to give back. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_buffer_common_peek_front(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void**      _out
);

// 1.3.4
/**
 * @brief Returns a pointer to the last element.
 *
 * @param[in]  _elements      pointer to the buffer data.
 * @param[in]  _count         number of occupied elements.
 * @param[in]  _element_size  size of each element in bytes.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the last element;
 *         NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; EMPTY if there is no element to give back. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_buffer_common_peek_back(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void**      _out
);

// 1.3.5
/**
 * @brief Appends multiple elements to the end of the buffer.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _capacity      current capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _data          pointer to the data to append.
 * @param[in]     _data_count    number of elements to append.
 * @return D_CONTAINER_STATUS_OK if the data was appended; NULL_ARGUMENT if
 *         _elements or _count is NULL, or _data is NULL with a nonzero
 *         _data_count; INVALID_ARGUMENT if _element_size is 0; FULL if there is
 *         no room, and the capacity is fixed.
 */
dj_container_status_t
d_buffer_common_append_data(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _data,
    size_t      _data_count
);

// 1.3.6
/**
 * @brief Prepends multiple elements to the beginning of the buffer.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _capacity      current capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _data          pointer to the data to prepend.
 * @param[in]     _data_count    number of elements to prepend.
 * @return D_CONTAINER_STATUS_OK if the data was prepended; NULL_ARGUMENT if
 *         _elements or _count is NULL, or _data is NULL with a nonzero
 *         _data_count; INVALID_ARGUMENT if _element_size is 0; FULL if there is
 *         no room, and the capacity is fixed.
 */
dj_container_status_t
d_buffer_common_prepend_data(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _data,
    size_t      _data_count
);

// 1.3.7
/**
 * @brief Inserts multiple elements at the specified index.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _capacity      current capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _data          pointer to the data to insert.
 * @param[in]     _data_count    number of elements to insert.
 * @param[in]     _index         index at which to insert.
 * @return D_CONTAINER_STATUS_OK if the data was inserted; NULL_ARGUMENT if
 *         _elements or _count is NULL, or _data is NULL with a nonzero
 *         _data_count; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if
 *         an index or a range is past the end; FULL if there is no room, and
 *         the capacity is fixed.
 */
dj_container_status_t
d_buffer_common_insert_data(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _data,
    size_t      _data_count,
    dj_index    _index
);

// 1.3.8
/**
 * @brief Appends multiple elements using chunked storage.
 *
 * @param[in,out] _list            pointer to the chunk list.
 * @param[in]     _element_size    size of each element in bytes.
 * @param[in]     _data            pointer to the data to append.
 * @param[in]     _data_count      number of elements to append.
 * @param[in]     _chunk_capacity  capacity for new chunks (if needed).
 * @return D_CONTAINER_STATUS_OK if the data was appended; NULL_ARGUMENT if
 *         _list is NULL, or _data is NULL with a nonzero _data_count;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_buffer_common_append_data_chunked(
    struct dj_buffer_chunk_list* _list,
    size_t                       _element_size,
    const void*                  _data,
    size_t                       _data_count,
    size_t                       _chunk_capacity
);

// 1.3.9
/**
 * @brief Returns a pointer to an element across primary + chunks.
 *
 * @param[in]  _primary_elements  pointer to the primary buffer data.
 * @param[in]  _primary_count     number of elements in primary buffer.
 * @param[in]  _element_size      size of each element in bytes.
 * @param[in]  _list              pointer to the chunk list; may be NULL.
 * @param[in]  _index             index of the desired element.
 * @param[out] _out               receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the element;
 *         NULL_ARGUMENT if _list or _out is NULL; INDEX_RANGE if an index or a
 *         range is past the end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_buffer_common_get_element_chunked(
    const void*                        _primary_elements,
    size_t                             _primary_count,
    size_t                             _element_size,
    const struct dj_buffer_chunk_list* _list,
    dj_index                           _index,
    void**                             _out
);

// 1.3.10
/**
 * @brief Removes elements from the front of the buffer.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _amount        number of elements to remove.
 * @return D_CONTAINER_STATUS_OK if elements were removed successfully;
 *         NULL_ARGUMENT if _elements or _count is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_buffer_common_consume_front(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    size_t  _amount
);

// 1.3.11
/**
 * @brief Removes elements from the back of the buffer.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _amount        number of elements to remove.
 * @return D_CONTAINER_STATUS_OK if elements were removed successfully;
 *         NULL_ARGUMENT if _elements or _count is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_buffer_common_consume_back(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    size_t  _amount
);

// 1.4    Insertion and removal
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Appends a single element to the end of the buffer.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _capacity      current capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _value         pointer to the value to append.
 * @return D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if
 *         _elements, _count or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; FULL if there is no room, and the capacity is
 *         fixed.
 */
dj_container_status_t
d_buffer_common_append_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value
);

// 1.4.2
/**
 * @brief Prepends a single element to the beginning of the buffer.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _capacity      current capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _value         pointer to the value to prepend.
 * @return D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if
 *         _elements, _count or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; FULL if there is no room, and the capacity is
 *         fixed.
 */
dj_container_status_t
d_buffer_common_prepend_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value
);

// 1.4.3
/**
 * @brief Inserts a single element at the specified index.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _capacity      current capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _value         pointer to the value to insert.
 * @param[in]     _index         index at which to insert.
 * @return D_CONTAINER_STATUS_OK if the element was inserted; NULL_ARGUMENT if
 *         _elements, _count or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end; FULL if there is no room, and the capacity is fixed.
 */
dj_container_status_t
d_buffer_common_insert_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value,
    dj_index    _index
);

// 1.4.4
/**
 * @brief Appends a single element using chunked storage.
 *
 * @param[in,out] _list            pointer to the chunk list.
 * @param[in]     _element_size    size of each element in bytes.
 * @param[in]     _value           pointer to the value to append.
 * @param[in]     _chunk_capacity  capacity for new chunks (if needed).
 * @return D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if
 *         _list or _value is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_buffer_common_append_element_chunked(
    struct dj_buffer_chunk_list* _list,
    size_t                       _element_size,
    const void*                  _value,
    size_t                       _chunk_capacity
);

// 1.4.5
/**
 * @brief Removes the element at the specified index.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _index         index of the element to remove.
 * @return D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if
 *         _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_buffer_common_remove_element(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _index
);

// 1.4.6
/**
 * @brief Removes a range of elements.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _start         first index to remove.
 * @param[in]     _end           one-past-last index to remove.
 * @return D_CONTAINER_STATUS_OK if the range was removed; NULL_ARGUMENT if
 *         _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_buffer_common_remove_range(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _start,
    dj_index _end
);

// 1.5    Search
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Checks if the buffer contains a value.
 *
 * @param[in] _elements      pointer to the buffer data.
 * @param[in] _count         number of occupied elements.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _value         pointer to the value to search for.
 * @param[in] _comparator    comparison function.
 * @return D_CONTAINER_STATUS_OK if the value was found; NO if not;
 *         NULL_ARGUMENT if a required pointer is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain.
 */
dj_container_status_t
d_buffer_common_contains(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator
);

// 1.5.2
/**
 * @brief Finds the first occurrence of a value.
 *
 * @param[in]  _elements      pointer to the buffer data.
 * @param[in]  _count         number of occupied elements.
 * @param[in]  _element_size  size of each element in bytes.
 * @param[in]  _value         pointer to the value to search for.
 * @param[in]  _comparator    comparison function.
 * @param[out] _out           receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _elements, _value, _comparator or
 *         _out is NULL; INVALID_ARGUMENT if _element_size is 0. On a failure or
 *         NO, *_out is 0.
 */
dj_container_status_t
d_buffer_common_find(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
);

// 1.5.3
/**
 * @brief Finds the last occurrence of a value.
 *
 * @param[in]  _elements      pointer to the buffer data.
 * @param[in]  _count         number of occupied elements.
 * @param[in]  _element_size  size of each element in bytes.
 * @param[in]  _value         pointer to the value to search for.
 * @param[in]  _comparator    comparison function.
 * @param[out] _out           receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence;
 *         NO if not found; NULL_ARGUMENT if _elements, _value, _comparator or
 *         _out is NULL; INVALID_ARGUMENT if _element_size is 0. On a failure or
 *         NO, *_out is 0.
 */
dj_container_status_t
d_buffer_common_find_last(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
);

// 1.6    Capacity and state queries
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Ensures a buffer has at least the required capacity.
 *
 * @param[out]    _elements           pointer to the buffer data pointer.
 * @param[in,out] _capacity           pointer to the capacity.
 * @param[in]     _element_size       size of each element in bytes.
 * @param[in]     _required_capacity  minimum required capacity.
 * @return D_CONTAINER_STATUS_OK if the capacity is sufficient; NULL_ARGUMENT if
 *         _elements or _capacity is NULL; INVALID_ARGUMENT if _element_size is
 *         0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
 *         a count does not fit.
 */
dj_container_status_t
d_buffer_common_ensure_capacity(
    void**  _elements,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _required_capacity
);

// 1.6.2
/**
 * @brief Returns the total element count across primary and chunks.
 *
 * @param[in] _primary_count  number of elements in primary buffer.
 * @param[in] _list           pointer to the chunk list; may be NULL.
 * @return The total element count.
 */
size_t
d_buffer_common_total_count(
    size_t                             _primary_count,
    const struct dj_buffer_chunk_list* _list
);

// 1.6.3
/**
 * @brief Checks if the buffer is empty.
 *
 * @param[in] _count  element count.
 * @return D_CONTAINER_STATUS_OK if _count is zero; NO if not.
 */
dj_container_status_t
d_buffer_common_is_empty(
    size_t _count
);

// 1.6.4
/**
 * @brief Checks if the buffer is full.
 *
 * @param[in] _count     element count.
 * @param[in] _capacity  buffer capacity.
 * @return D_CONTAINER_STATUS_OK if _count >= _capacity; NO if not.
 */
dj_container_status_t
d_buffer_common_is_full(
    size_t _count,
    size_t _capacity
);

// 1.6.5
/**
 * @brief Returns the number of elements that satisfy the filter chain.
 *
 * @param[in] _elements      pointer to the buffer data.
 * @param[in] _count         number of occupied elements.
 * @param[in] _element_size  size of each element in bytes.
 * @param[in] _chain         filter chain to evaluate.
 * @return The number of matching elements, or 0 if the buffer is empty or
 *         _chain is NULL.
 */
size_t
d_buffer_common_count_matching(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
);

// 1.6.6
/**
 * @brief Checks that _capacity is non-zero.
 *
 * @param[in] _capacity  capacity to validate.
 * @return D_CONTAINER_STATUS_OK if _capacity > 0; NO if not.
 */
dj_container_status_t
d_buffer_common_validate_capacity(
    size_t _capacity
);

// 1.7    Mutation and reordering
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Clears the buffer by setting count to zero.
 *
 * @param[in,out] _count  pointer to the element count.
 */
void
d_buffer_common_clear(
    size_t* _count
);

// 1.7.2
/**
 * @brief Reverses the order of elements in the buffer.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in]     _count         number of occupied elements.
 * @param[in]     _element_size  size of each element in bytes.
 * @return D_CONTAINER_STATUS_OK if the reversal succeeded; NULL_ARGUMENT if
 *         _elements is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
 *         if an allocation fails.
 */
dj_container_status_t
d_buffer_common_reverse(
    void*  _elements,
    size_t _count,
    size_t _element_size
);

// 1.7.3
/**
 * @brief Sorts the buffer elements using qsort.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in]     _count         number of occupied elements.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _comparator    comparison function.
 */
void
d_buffer_common_sort(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    fn_comparator _comparator
);

// 1.8   Conversion and reporting
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Resizes a buffer to exactly fit its current element count.
 *
 * @param[out]    _elements      pointer to the buffer data pointer.
 * @param[in,out] _capacity      pointer to the capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _count         current number of elements.
 * @return D_CONTAINER_STATUS_OK if the resize succeeded; NULL_ARGUMENT if
 *         _elements or _capacity is NULL; INVALID_ARGUMENT if _element_size is
 *         0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
 *         a count does not fit.
 */
dj_container_status_t
d_buffer_common_resize_to_fit(
    void**  _elements,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _count
);

// 1.8.2
/**
 * @brief Copies elements from source to destination.
 *
 * @param[in]     _source                pointer to source data.
 * @param[in]     _source_count          number of elements in source.
 * @param[in]     _element_size          size of each element in bytes.
 * @param[in,out] _destination           pointer to destination buffer.
 * @param[in]     _destination_capacity  capacity of destination in elements.
 * @param[in,out] _copied_count          out pointer to receive the copy count;
 *                                       may be NULL.
 * @return D_CONTAINER_STATUS_OK if the copy succeeded; NULL_ARGUMENT if _source
 *         or _destination is NULL; INVALID_ARGUMENT if _element_size is 0.
 */
dj_container_status_t
d_buffer_common_copy_to(
    const void* _source,
    size_t      _source_count,
    size_t      _element_size,
    void*       _destination,
    size_t      _destination_capacity,
    size_t*     _copied_count
);

// 1.8.3
/**
 * @brief Copies a range of elements from source to destination.
 *
 * @param[in]     _source                pointer to source data.
 * @param[in]     _source_count          number of elements in source.
 * @param[in]     _element_size          size of each element in bytes.
 * @param[in]     _start                 first index to copy.
 * @param[in]     _end                   one-past-last index to copy.
 * @param[in,out] _destination           pointer to destination buffer.
 * @param[in]     _destination_capacity  capacity of destination in elements.
 * @param[in,out] _copied_count          out pointer to receive the copy count;
 *                                       may be NULL.
 * @return D_CONTAINER_STATUS_OK if the copy succeeded; NULL_ARGUMENT if _source
 *         or _destination is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_buffer_common_copy_range_to(
    const void* _source,
    size_t      _source_count,
    size_t      _element_size,
    dj_index    _start,
    dj_index    _end,
    void*       _destination,
    size_t      _destination_capacity,
    size_t*     _copied_count
);

// 1.9   Operations
//------------------------------------------------------------------------------
// 1.9.1
/**
 * @brief Calculates the new capacity when growing a buffer.
 *
 * @param[in] _current_capacity   current capacity.
 * @param[in] _required_capacity  minimum required capacity.
 * @return The new capacity, which is at least _required_capacity.
 */
size_t
d_buffer_common_calc_growth(
    size_t _current_capacity,
    size_t _required_capacity
);

// 1.9.2
/**
 * @brief Flattens all chunks into the primary allocation.
 *
 * @param[out]    _elements      pointer to the buffer data pointer.
 * @param[in,out] _count         pointer to the element count.
 * @param[in,out] _capacity      pointer to the capacity.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in,out] _list          pointer to the chunk list.
 * @return D_CONTAINER_STATUS_OK if consolidation succeeded; NULL_ARGUMENT if
 *         _elements, _count, _capacity or _list is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_buffer_common_consolidate(
    void**                       _elements,
    size_t*                      _count,
    size_t*                      _capacity,
    size_t                       _element_size,
    struct dj_buffer_chunk_list* _list
);

// 1.9.3
/**
 * @brief Calculates the buffer utilization ratio.
 *
 * @param[in] _count     element count.
 * @param[in] _capacity  buffer capacity.
 * @return The utilization as a value between 0.0 and 1.0.
 */
double
d_buffer_common_utilization(
    size_t _count,
    size_t _capacity
);

// 1.9.4
/**
 * @brief Filters elements that satisfy a filter chain.
 *
 * @param[in]  _elements      pointer to the buffer data.
 * @param[in]  _count         number of occupied elements.
 * @param[in]  _element_size  size of each element in bytes.
 * @param[in]  _chain         filter chain to evaluate.
 * @param[out] _out_elements  out pointer to receive the result allocation.
 * @param[out] _out_count     out pointer to receive the match count.
 * @return D_CONTAINER_STATUS_OK if filtering succeeded (including zero
 *         matches); NULL_ARGUMENT if _elements, _chain, _out_elements or
 *         _out_count is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_buffer_common_filter(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    void**                        _out_elements,
    size_t*                       _out_count
);

// 1.9.5
/**
 * @brief Filters elements in place, preserving only those that satisfy the
 *        filter chain.
 *
 * @param[in,out] _elements      pointer to the buffer data.
 * @param[in,out] _count         pointer to the element count.
 * @param[in]     _element_size  size of each element in bytes.
 * @param[in]     _chain         filter chain to evaluate.
 * @return D_CONTAINER_STATUS_OK if filtering succeeded; NULL_ARGUMENT if
 *         _elements, _count or _chain is NULL; INVALID_ARGUMENT if
 *         _element_size is 0.
 */
dj_container_status_t
d_buffer_common_filter_in_place(
    void*                         _elements,
    size_t*                       _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
);

// 1.9.6
/**
 * @brief Returns the indices of elements that satisfy the filter chain.
 *
 * @param[in]  _elements      pointer to the buffer data.
 * @param[in]  _count         number of occupied elements.
 * @param[in]  _element_size  size of each element in bytes.
 * @param[in]  _chain         filter chain to evaluate.
 * @param[out] _out_indices   out pointer to receive the index array.
 * @param[out] _out_count     out pointer to receive the match count.
 * @return D_CONTAINER_STATUS_OK if filtering succeeded (including zero
 *         matches); NULL_ARGUMENT if _elements, _chain, _out_indices or
 *         _out_count is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_buffer_common_filter_indices(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    dj_index**                    _out_indices,
    size_t*                       _out_count
);

// 1.9.7
/**
 * @brief Filters across primary allocation + overflow chunks.
 *
 * @param[in]  _primary_elements  pointer to the primary buffer data.
 * @param[in]  _primary_count     number of elements in the primary buffer.
 * @param[in]  _element_size      size of each element in bytes.
 * @param[in]  _list              pointer to the chunk list.
 * @param[in]  _chain             filter chain to evaluate.
 * @param[out] _out_elements      out pointer to receive the result allocation.
 * @param[out] _out_count         out pointer to receive the match count.
 * @return D_CONTAINER_STATUS_OK if filtering succeeded (including zero
 *         matches); NULL_ARGUMENT if _chain, _out_elements or _out_count is
 *         NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit.
 */
dj_container_status_t
d_buffer_common_filter_chunked(
    const void*                        _primary_elements,
    size_t                             _primary_count,
    size_t                             _element_size,
    const struct dj_buffer_chunk_list* _list,
    const struct dj_filter_chain*      _chain,
    void**                             _out_elements,
    size_t*                            _out_count
);

// 1.9.8
/**
 * @brief Checks that _element_size is non-zero.
 *
 * @param[in] _element_size  size of each element in bytes.
 * @return D_CONTAINER_STATUS_OK if _element_size > 0; NO if not.
 */
dj_container_status_t
d_buffer_common_validate_params(
    size_t _element_size
);

// 1.9.9
/**
 * @brief Checks that _index is within bounds.
 *
 * @param[in] _index  index to validate.
 * @param[in] _count  number of occupied elements.
 * @return D_CONTAINER_STATUS_OK if _index < _count; NO if not.
 */
dj_container_status_t
d_buffer_common_validate_index(
    dj_index _index,
    size_t   _count
);

// 1.10   Destruction
//------------------------------------------------------------------------------
// 1.10.1
/**
 * @brief Frees a chunk and its payload.
 *
 * @param[in,out] _chunk  pointer to the chunk; may be NULL.
 */
void
d_buffer_common_chunk_free(
    struct dj_buffer_chunk* _chunk
);

// 1.10.2
/**
 * @brief Frees all chunks in a list and resets it.
 *
 * @param[in,out] _list  pointer to the chunk list; may be NULL.
 */
void
d_buffer_common_chunk_list_free(
    struct dj_buffer_chunk_list* _list
);

// 1.10.3
/**
 * @brief Frees the buffer data allocation.
 *
 * @param[in,out] _elements  pointer to the buffer data; may be NULL.
 */
void
d_buffer_common_free_data(
    void* _elements
);

// 1.10.4
/**
 * @brief Frees each pointed-to element and then frees the pointer array.
 *
 * @param[in]  _count     number of elements.
 * @param[out] _elements  array of pointers to free.
 * @param[in]  _free_fn   function to call on each non-NULL element.
 */
void
d_buffer_common_free_data_deep(
    size_t  _count,
    void**  _elements,
    fn_free _free_fn
);

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_BUFFER_COMMON_H
