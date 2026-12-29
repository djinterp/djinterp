/*******************************************************************************
* djinterp [container]                                           buffer_common.c
*
*   The building blocks buffer_common.h declares for the buffer types:
* initialisation, capacity, element access, insertion in RESIZE mode
* (reallocation) and APPEND mode (linked chunks), removal, state queries,
* search, filter, copy, ordering, validation and destruction.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/buffer/buffer_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.29
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/buffer/buffer_common.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul
#include "../container_internal.h"                  // d_internal_container_put


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Return a pointer to the element at _index in a contiguous array
 *        starting at _base with the given _element_size.
 *
 * @param[in] _base          the start of the element storage.
 * @param[in] _index         the element index to address.
 * @param[in] _element_size  the size, in bytes, of a single element.
 * @return A pointer to the addressed element. No bounds check is performed; the
 *         caller has already established the index is in range.
 */
D_STATIC_INLINE
void*
d_internal_buffer_common_element_at(
    const void* _base,
    size_t      _index,
    size_t      _element_size
)
{
    return (char*)_base + (_index * _element_size);
}

/**
 * @brief Shift a range of elements within a contiguous buffer. Handles
 *        overlapping regions via memmove.
 *
 * @param[in,out] _base          the start of the element storage.
 * @param[in]     _element_size  the size, in bytes, of a single element.
 * @param[in]     _from          index of the first element to move.
 * @param[in]     _to            index the range is moved to.
 * @param[in]     _n             the number of elements to move.
 */
D_STATIC_INLINE
void
d_internal_buffer_common_move_elements(
    void*  _base,
    size_t _element_size,
    size_t _from,
    size_t _to,
    size_t _n
)
{
    memmove(d_internal_buffer_common_element_at(_base,
                                                _to,
                                                _element_size),
            d_internal_buffer_common_element_at(_base,
                                                _from,
                                                _element_size),
            (_n * _element_size));

    return;
}

/**
 * @brief Link a new chunk onto the tail of _list.
 *
 * @param[in,out] _list   the chunk list to append to.
 * @param[in,out] _chunk  the chunk to append; becomes the new tail.
 */
D_STATIC_INLINE
void
d_internal_buffer_common_chunk_list_push(
    struct dj_buffer_chunk_list* _list,
    struct dj_buffer_chunk*      _chunk
)
{
    // add to tail
    if (_list->tail)
    {
        _list->tail->next = _chunk;
    }
    else
    {
        _list->head = _chunk;
    }

    _list->tail = _chunk;
    ++_list->chunk_count;

    return;
}


//==============================================================================
// 2.  INITIALIZATION
//==============================================================================

/*
d_buffer_common_init_sized
  Initializes a buffer with a specified capacity.
*/
dj_container_status_t
d_buffer_common_init_sized(
    void**  _destination,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _initial_capacity
)
{

    // validate parameters
    if ( (!_destination)  ||
         (!_count)        ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // default capacity
    size_t cap = _initial_capacity;

    if (cap == 0)
    {
        cap = D_BUFFER_DEFAULT_CAPACITY;
    }

    // allocate
    dj_container_status_t status = d_buffer_common_alloc(_element_size,
                                                         cap,
                                                         _destination);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    *(_count)    = 0;
    *(_capacity) = cap;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_init_from_data
  Initializes a buffer by copying data from a source array.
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
)
{

    // validate parameters
    if ( (!_destination)  ||
         (!_count)        ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // validate source
    if ( (!_source) &&
         (_source_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t total = 0;

    // a sum that wraps would allocate less than the copy below writes
    if (d_ckd_add(&total,
                  _source_count,
                  _extra_capacity))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    if (total < D_BUFFER_DEFAULT_CAPACITY)
    {
        total = D_BUFFER_DEFAULT_CAPACITY;
    }

    // allocate
    dj_container_status_t status = d_buffer_common_alloc(_element_size,
                                                         total,
                                                         _destination);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // copy source data
    if (_source_count > 0)
    {
        d_memcpy(*(_destination),
                 _source,
                 _source_count * _element_size);
    }

    *(_count)    = _source_count;
    *(_capacity) = total;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_init_from_args
  Initializes a buffer from a va_list of element pointers.
*/
dj_container_status_t
d_buffer_common_init_from_args(
    void**  _destination,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
)
{
    // validate parameters
    if ( (!_destination)  ||
         (!_count)        ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // calculate capacity
    size_t cap = (_arg_count > D_BUFFER_DEFAULT_CAPACITY)
                     ? _arg_count
                     : D_BUFFER_DEFAULT_CAPACITY;

    // allocate
    dj_container_status_t status = d_buffer_common_alloc(_element_size,
                                                         cap,
                                                         _destination);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // copy each argument
    for (size_t i = 0; i < _arg_count; ++i)
    {
        void* arg = va_arg(_args,
                           void*);

        d_memcpy(d_internal_buffer_common_element_at(*(_destination),
                                                     i,
                                                     _element_size),
                 arg,
                 _element_size);
    }

    *(_count)    = _arg_count;
    *(_capacity) = cap;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_init_copy
  Initializes a buffer as an exact copy of source data.
*/
dj_container_status_t
d_buffer_common_init_copy(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
)
{
    return d_buffer_common_init_from_data(_destination,
                                          _count,
                                          _capacity,
                                          _element_size,
                                          _source,
                                          _source_count,
                                          0);
}

/*
d_buffer_common_init_fill
  Initializes a buffer filled with copies of a single value.
*/
dj_container_status_t
d_buffer_common_init_fill(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    size_t      _size,
    const void* _value
)
{
    // validate parameters
    if ( (!_destination)  ||
         (!_count)        ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_element_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // calculate capacity
    size_t cap = _size > D_BUFFER_DEFAULT_CAPACITY
                     ? _size
                     : D_BUFFER_DEFAULT_CAPACITY;

    // allocate
    dj_container_status_t status = d_buffer_common_alloc(_element_size,
                                                         cap,
                                                         _destination);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // fill with copies of _value
    for (size_t i = 0; i < _size; ++i)
    {
        d_memcpy(d_internal_buffer_common_element_at(*(_destination),
                                                     i,
                                                     _element_size),
                 _value,
                 _element_size);
    }

    *(_count)    = _size;
    *(_capacity) = cap;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 3.  CAPACITY MANAGEMENT
//==============================================================================

/*
d_buffer_common_alloc
  Allocates and zero-initializes memory for a buffer.
*/
dj_container_status_t
d_buffer_common_alloc(
    size_t _element_size,
    size_t _capacity,
    void** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate parameters
    if ( (_element_size == 0) ||
         (_capacity == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t bytes = 0;

    // a size that wraps would allocate less than the capacity promises
    if (d_ckd_mul(&bytes,
                  _capacity,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate
    void* mem = malloc(bytes);

    // ensure that memory allocation was successful
    if (!mem)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // zero-initialize
    d_memset(mem,
             0,
             bytes);

    *_out = mem;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_calc_growth
  Calculates the new capacity when growing a buffer.
*/
size_t
d_buffer_common_calc_growth(
    size_t _current_capacity,
    size_t _required_capacity
)
{

    // handle zero capacity
    if (_current_capacity == 0)
    {
        _current_capacity = D_BUFFER_DEFAULT_CAPACITY;
    }

    // grow by growth factor
    size_t grown = (size_t)((double)_current_capacity * D_BUFFER_GROWTH_FACTOR);

    // ensure we actually grew
    if (grown <= _current_capacity)
    {
        grown = _current_capacity + 1;
    }

    // return the larger of grown or required
    return (grown > _required_capacity)
        ? grown
        : _required_capacity;
}

/*
d_buffer_common_ensure_capacity
  Ensures a buffer has at least the required capacity.
*/
dj_container_status_t
d_buffer_common_ensure_capacity(
    void**  _elements,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _required_capacity
)
{

    // validate parameters
    if ( (!_elements) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // already have enough capacity
    if (*(_capacity) >= _required_capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // calculate new capacity
    size_t new_cap = d_buffer_common_calc_growth(*(_capacity),
                                                 _required_capacity);

    size_t bytes = 0;

    // a size that wraps would shrink the buffer it grows
    if (d_ckd_mul(&bytes,
                  new_cap,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate
    void* new_mem = realloc(*(_elements),
                            bytes);

    // ensure that memory reallocation was successful
    if (!new_mem)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // zero-initialize new space
    d_memset((char*)new_mem + (*(_capacity) * _element_size),
             0,
             ( (new_cap - *(_capacity)) * _element_size ));

    *(_elements) = new_mem;
    *(_capacity) = new_cap;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_resize_to_fit
  Resizes a buffer to exactly fit its current element count.
*/
dj_container_status_t
d_buffer_common_resize_to_fit(
    void**  _elements,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _count
)
{

    // validate parameters
    if ( (!_elements) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // handle empty buffer
    if (_count == 0)
    {
        free(*(_elements));

        *(_elements) = NULL;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // already the right size
    if (*(_capacity) == _count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // fewer elements than the capacity fit; a size that wraps means a
    // corrupt count
    if (d_ckd_mul(&bytes,
                  _count,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate
    void* new_mem = realloc(*(_elements),
                            bytes);

    // ensure that memory reallocation was successful
    if (!new_mem)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_mem;
    *(_capacity) = _count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 4.  ELEMENT ACCESS
//==============================================================================

/*
d_buffer_common_get_element
  Returns a pointer to the element at the specified index.
*/
dj_container_status_t
d_buffer_common_get_element(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    dj_index    _index,
    void**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate parameters
    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_element_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ((size_t)_index >= _count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_out = d_internal_buffer_common_element_at(_elements,
                                                (size_t)_index,
                                                _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_set_element
  Sets the value of an element at the specified index.
*/
dj_container_status_t
d_buffer_common_set_element(
    void*       _elements,
    size_t      _count,
    size_t      _element_size,
    dj_index    _index,
    const void* _value
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_element_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ((size_t)_index >= _count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    d_memcpy(d_internal_buffer_common_element_at(_elements,
                                                 (size_t)_index,
                                                 _element_size),
             _value,
             _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_peek_front
  Returns a pointer to the first element.
*/
dj_container_status_t
d_buffer_common_peek_front(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate parameters
    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *_out = (void*)_elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_peek_back
  Returns a pointer to the last element.
*/
dj_container_status_t
d_buffer_common_peek_back(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate parameters
    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *_out = d_internal_buffer_common_element_at(_elements,
                                                (_count - 1),
                                                _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 5.  INSERTION (RESIZE MODE)
//==============================================================================

/*
d_buffer_common_append_element
  Appends a single element to the end of the buffer.
*/
dj_container_status_t
d_buffer_common_append_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value
)
{
    // validate parameters
    if ( (!_elements)  ||
         (!_count)     ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // check capacity
    if (*(_count) >= _capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    // copy element
    d_memcpy(d_internal_buffer_common_element_at(_elements,
                                                 *(_count),
                                                 _element_size),
             _value,
             _element_size);

    ++(*(_count));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_append_data
  Appends multiple elements to the end of the buffer.
*/
dj_container_status_t
d_buffer_common_append_data(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _data,
    size_t      _data_count
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // no data adds nothing, and its pointer may then be NULL
    if (!_data_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a NULL pointer to data that is there is an error
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // check capacity, without a sum that could wrap
    if ( (*(_count) > _capacity) ||
         (_data_count > (_capacity - *(_count))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    // copy data
    d_memcpy(d_internal_buffer_common_element_at(_elements,
                                                 *(_count),
                                                 _element_size),
             _data,
             (_data_count * _element_size));

    *(_count) += _data_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_prepend_element
  Prepends a single element to the beginning of the buffer.
*/
dj_container_status_t
d_buffer_common_prepend_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value
)
{
    // validate parameters
    if ( (!_elements)  ||
         (!_count)     ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // check capacity
    if (*(_count) >= _capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    // of elements of its own, where they are before the others move
    const size_t own = d_internal_container_own_offset(_elements,
                                                       *(_count) *
                                                       _element_size,
                                                       _value);

    // shift existing elements
    d_internal_buffer_common_move_elements(_elements,
                                           _element_size,
                                           0,
                                           1,
                                           *(_count));

    // copy new element
    d_internal_container_put(_elements,
                             0,
                             _value,
                             own,
                             _element_size);

    ++(*(_count));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_prepend_data
  Prepends multiple elements to the beginning of the buffer.
*/
dj_container_status_t
d_buffer_common_prepend_data(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _data,
    size_t      _data_count
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // no data adds nothing, and its pointer may then be NULL
    if (!_data_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a NULL pointer to data that is there is an error
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // check capacity, without a sum that could wrap
    if ( (*(_count) > _capacity) ||
         (_data_count > (_capacity - *(_count))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    // of elements of its own, where they are before the others move
    const size_t own = d_internal_container_own_offset(_elements,
                                                       *(_count) *
                                                       _element_size,
                                                       _data);

    // shift existing elements
    d_internal_buffer_common_move_elements(_elements,
                                           _element_size,
                                           0,
                                           _data_count,
                                           *(_count));

    // copy new data
    d_internal_container_put(_elements,
                             0,
                             _data,
                             own,
                             _data_count * _element_size);

    *(_count) += _data_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_insert_element
  Inserts a single element at the specified index.
*/
dj_container_status_t
d_buffer_common_insert_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value,
    dj_index    _index
)
{

    // validate parameters
    if ( (!_elements)  ||
         (!_count)     ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t idx = (size_t)_index;

    // validate index and capacity
    if (idx > *(_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (*(_count) >= _capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    // of elements of its own, where they are before the others move
    const size_t own = d_internal_container_own_offset(_elements,
                                                       *(_count) *
                                                       _element_size,
                                                       _value);

    // shift elements if inserting before end
    if (idx < *(_count))
    {
        d_internal_buffer_common_move_elements(_elements,
                                               _element_size,
                                               idx,
                                               idx + 1,
                                               *(_count)-idx);
    }

    // copy new element
    d_internal_container_put(_elements,
                             idx * _element_size,
                             _value,
                             own,
                             _element_size);

    ++(*(_count));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_insert_data
  Inserts multiple elements at the specified index.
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
)
{

    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t idx = (size_t)_index;

    // validate index
    if (idx > *(_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // no data adds nothing, and its pointer may then be NULL
    if (!_data_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a NULL pointer to data that is there is an error
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // check capacity, without a sum that could wrap
    if ( (*(_count) > _capacity) ||
         (_data_count > (_capacity - *(_count))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    // of elements of its own, where they are before the others move
    const size_t own = d_internal_container_own_offset(_elements,
                                                       *(_count) *
                                                       _element_size,
                                                       _data);

    // shift elements if inserting before end
    if (idx < *(_count))
    {
        d_internal_buffer_common_move_elements(_elements,
                                               _element_size,
                                               idx,
                                               idx + _data_count,
                                               *(_count)-idx);
    }

    // copy new data
    d_internal_container_put(_elements,
                             idx * _element_size,
                             _data,
                             own,
                             _data_count * _element_size);

    *(_count) += _data_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 6.  INSERTION (APPEND MODE)
//==============================================================================

/*
d_buffer_common_chunk_new
  Allocates a new chunk with the specified capacity.
*/
dj_container_status_t
d_buffer_common_chunk_new(
    size_t                   _element_size,
    size_t                   _capacity,
    struct dj_buffer_chunk** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate parameters
    if ( (!_element_size) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // allocate chunk structure
    struct dj_buffer_chunk* chunk = malloc(sizeof(struct dj_buffer_chunk));

    // ensure that memory allocation was successful
    if (!chunk)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // allocate chunk payload
    dj_container_status_t status = d_buffer_common_alloc(_element_size,
                                                         _capacity,
                                                         &chunk->elements);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        free(chunk);

        return status;
    }

    chunk->count    = 0;
    chunk->capacity = _capacity;
    chunk->next     = NULL;

    *_out = chunk;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_chunk_free
  Frees a chunk and its payload.
*/
void
d_buffer_common_chunk_free(
    struct dj_buffer_chunk* _chunk
)
{
    // validate parameter
    if (!_chunk)
    {
        return;
    }

    free(_chunk->elements);
    free(_chunk);

    return;
}

/*
d_buffer_common_chunk_list_init
  Initializes a chunk list to empty state.
*/
void
d_buffer_common_chunk_list_init(
    struct dj_buffer_chunk_list* _list
)
{
    // validate parameter
    if (!_list)
    {
        return;
    }

    _list->head        = NULL;
    _list->tail        = NULL;
    _list->chunk_count = 0;
    _list->total_count = 0;

    return;
}

/*
d_buffer_common_chunk_list_free
  Frees all chunks in a list and resets it.
*/
void
d_buffer_common_chunk_list_free(
    struct dj_buffer_chunk_list* _list
)
{
    // validate parameter
    if (!_list)
    {
        return;
    }

    struct dj_buffer_chunk* cur = _list->head;

    // free each chunk
    while (cur)
    {
        struct dj_buffer_chunk* next = cur->next;

        d_buffer_common_chunk_free(cur);

        cur = next;
    }

    d_buffer_common_chunk_list_init(_list);

    return;
}

/*
d_buffer_common_append_element_chunked
  Appends a single element using chunked storage.
*/
dj_container_status_t
d_buffer_common_append_element_chunked(
    struct dj_buffer_chunk_list* _list,
    size_t                       _element_size,
    const void*                  _value,
    size_t                       _chunk_capacity
)
{
    // validate parameters
    if ( (!_list) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // use existing tail if it has space
    if ( (_list->tail) &&
         (_list->tail->count < _list->tail->capacity) )
    {
        d_memcpy(d_internal_buffer_common_element_at(_list->tail->elements,
                                                     _list->tail->count,
                                                     _element_size),
                 _value,
                 _element_size);

        ++_list->tail->count;
        ++_list->total_count;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // allocate a new chunk: at least 1, at least _chunk_capacity
    size_t cap = (_chunk_capacity > 1)
                 ? _chunk_capacity
                 : 1;

    struct dj_buffer_chunk* chunk = NULL;

    dj_container_status_t status = d_buffer_common_chunk_new(_element_size,
                                                             cap,
                                                             &chunk);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // copy element
    d_memcpy(chunk->elements,
             _value,
             _element_size);

    chunk->count = 1;

    // add chunk to list
    d_internal_buffer_common_chunk_list_push(_list,
                                             chunk);

    _list->total_count += 1;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_append_data_chunked
  Appends multiple elements using chunked storage.
*/
dj_container_status_t
d_buffer_common_append_data_chunked(
    struct dj_buffer_chunk_list* _list,
    size_t                       _element_size,
    const void*                  _data,
    size_t                       _data_count,
    size_t                       _chunk_capacity
)
{
    // validate parameters
    if (!_list)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to append
    if (_data_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_data)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_element_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    const char* src       = (const char*)_data;
    size_t      remaining = _data_count;

    size_t batch = 0;

    // fill existing tail space first
    if ( (_list->tail) &&
         (_list->tail->count < _list->tail->capacity) )
    {
        size_t space = (_list->tail->capacity - _list->tail->count);
        batch = remaining < space
            ? remaining
            : space;

        d_memcpy(d_internal_buffer_common_element_at(_list->tail->elements,
                                                     _list->tail->count,
                                                     _element_size),
                 src,
                 (batch * _element_size) );

        _list->tail->count += batch;
        _list->total_count += batch;

        src       += (batch * _element_size);
        remaining -= batch;
    }

    struct dj_buffer_chunk* chunk = NULL;

    // allocate new chunks for the rest
    while (remaining > 0)
    {
        // chunk capacity: at least _remaining, at least _chunk_capacity
        size_t cap = _chunk_capacity > remaining
                         ? _chunk_capacity
                         : remaining;

        dj_container_status_t status = d_buffer_common_chunk_new(_element_size,
                                                                 cap,
                                                                 &chunk);

        // ensure that memory allocation was successful
        if (d_container_failed(status))
        {
            return status;
        }

        batch = (remaining < cap)
            ? remaining
            : cap;

        d_memcpy(chunk->elements,
                 src,
                 batch * _element_size);

        chunk->count = batch;

        // add chunk to list
        d_internal_buffer_common_chunk_list_push(_list,
                                                 chunk);

        _list->total_count += batch;

        src       += (batch * _element_size);
        remaining -= batch;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_consolidate
  Flattens all chunks into the primary allocation.
*/
dj_container_status_t
d_buffer_common_consolidate(
    void**                       _elements,
    size_t*                      _count,
    size_t*                      _capacity,
    size_t                       _element_size,
    struct dj_buffer_chunk_list* _list
)
{
    // validate parameters
    if ( (!_elements)  ||
         (!_count)     ||
         (!_capacity)  ||
         (!_list) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // no chunks to consolidate
    if (_list->chunk_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t total = 0;

    // a total that wraps would shrink the buffer the chunks are copied into
    if (d_ckd_add(&total,
                  *(_count),
                  _list->total_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // grow if necessary
    if (total > *(_capacity))
    {
        size_t bytes = 0;

        // a size that wraps would shrink the buffer it grows
        if (d_ckd_mul(&bytes,
                      total,
                      _element_size))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        void* new_mem = realloc(*(_elements),
                                bytes);

        // ensure that memory reallocation was successful
        if (!new_mem)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        *(_elements) = new_mem;
        *(_capacity) = total;
    }

    // copy chunks into primary allocation
    char*                   dst =
        (char*)(*(_elements)) + (*(_count) * _element_size);
    struct dj_buffer_chunk* cur = _list->head;

    while (cur)
    {
        if (cur->count > 0)
        {
            d_memcpy(dst,
                     cur->elements,
                     (cur->count * _element_size));

            dst += (cur->count * _element_size);
        }

        cur = cur->next;
    }

    *(_count) = total;

    d_buffer_common_chunk_list_free(_list);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_total_count
  Returns the total element count across primary and chunks.
*/
size_t
d_buffer_common_total_count(
    size_t                             _primary_count,
    const struct dj_buffer_chunk_list* _list
)
{

    size_t total = _primary_count;

    if (_list)
    {
        total += _list->total_count;
    }

    return total;
}

/*
d_buffer_common_get_element_chunked
  Returns a pointer to an element across primary + chunks.
*/
dj_container_status_t
d_buffer_common_get_element_chunked(
    const void*                        _primary_elements,
    size_t                             _primary_count,
    size_t                             _element_size,
    const struct dj_buffer_chunk_list* _list,
    dj_index                           _index,
    void**                             _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    size_t idx = (size_t)_index;

    // check primary buffer
    if (idx < _primary_count)
    {
        *_out = d_internal_buffer_common_element_at(_primary_elements,
                                                    idx,
                                                    _element_size);

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    idx -= _primary_count;

    // check chunk list
    if (!_list)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    const struct dj_buffer_chunk* cur = _list->head;

    while (cur)
    {
        if (idx < cur->count)
        {
            *_out = d_internal_buffer_common_element_at(cur->elements,
                                                        idx,
                                                        _element_size);

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }

        idx -= cur->count;
        cur  = cur->next;
    }

    // past the last chunk's last element
    return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
}


//==============================================================================
// 7.  REMOVAL
//==============================================================================

/*
d_buffer_common_remove_element
  Removes the element at the specified index.
*/
dj_container_status_t
d_buffer_common_remove_element(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _index
)
{

    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t idx = (size_t)_index;

    // validate index
    if (idx >= *(_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // shift elements if not removing last
    if (idx < (*(_count) - 1) )
    {
        d_internal_buffer_common_move_elements(_elements,
                                               _element_size,
                                               (idx + 1),
                                               idx,
                                               (*(_count) - idx) - 1);
    }

    --(*(_count));

    // zero the now-unused slot
    d_memset(d_internal_buffer_common_element_at(_elements,
                                                 *(_count),
                                                 _element_size),
             0,
             _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_remove_range
  Removes a range of elements.
*/
dj_container_status_t
d_buffer_common_remove_range(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _start,
    dj_index _end
)
{

    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t s = (size_t)_start;
    size_t e = (size_t)_end;

    // validate range
    if ( (s > e) ||
         (e > *(_count)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t removed = e - s;

    // no-op if removing zero elements
    if (removed == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // shift elements if not removing from end
    if (e < *(_count))
    {
        d_internal_buffer_common_move_elements(_elements,
                                               _element_size,
                                               e,
                                               s,
                                               (*(_count) - e));
    }

    *(_count) -= removed;

    // zero the now-unused slots
    d_memset(d_internal_buffer_common_element_at(_elements,
                                                 *(_count),
                                                 _element_size),
             0,
             (removed * _element_size));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_consume_front
  Removes elements from the front of the buffer.
*/
dj_container_status_t
d_buffer_common_consume_front(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    size_t  _amount
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // validate amount
    if (_amount > *(_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // no-op if removing zero elements
    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // shift remaining elements
    d_internal_buffer_common_move_elements(_elements,
                                           _element_size,
                                           _amount,
                                           0,
                                           *(_count)-_amount);

    *(_count) -= _amount;

    // zero the now-unused slots
    d_memset(d_internal_buffer_common_element_at(_elements,
                                                 *(_count),
                                                 _element_size),
             0,
             (_amount * _element_size));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_consume_back
  Removes elements from the back of the buffer.
*/
dj_container_status_t
d_buffer_common_consume_back(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    size_t  _amount
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // validate amount
    if (_amount > *(_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *(_count) -= _amount;

    // zero the now-unused slots
    d_memset(d_internal_buffer_common_element_at(_elements,
                                                 *(_count),
                                                 _element_size),
             0,
             (_amount * _element_size));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 8.  STATE QUERIES
//==============================================================================

/*
d_buffer_common_clear
  Clears the buffer by setting count to zero.
*/
void
d_buffer_common_clear(
    size_t* _count
)
{
    // validate parameter
    if (_count)
    {
        *(_count) = 0;
    }

    return;
}

/*
d_buffer_common_is_empty
  Checks if the buffer is empty.
*/
dj_container_status_t
d_buffer_common_is_empty(
    size_t _count
)
{
    return d_container_status_of((_count == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_buffer_common_is_full
  Checks if the buffer is full.
*/
dj_container_status_t
d_buffer_common_is_full(
    size_t _count,
    size_t _capacity
)
{
    return d_container_status_of((_count >= _capacity)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_buffer_common_utilization
  Calculates the buffer utilization ratio.
*/
double
d_buffer_common_utilization(
    size_t _count,
    size_t _capacity
)
{
    // handle zero capacity
    return (_capacity)
        ? ( (double)_count / (double)_capacity )
        : 0.0;
}


//==============================================================================
// 9.  SEARCH
//==============================================================================

/*
d_buffer_common_contains
  Checks if the buffer contains a value.
*/
dj_container_status_t
d_buffer_common_contains(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator
)
{
    size_t found_index = 0;

    return d_buffer_common_find(_elements,
                                _count,
                                _element_size,
                                _value,
                                _comparator,
                                &found_index);
}

/*
d_buffer_common_find
  Finds the first occurrence of a value.
*/
dj_container_status_t
d_buffer_common_find(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    // validate parameters
    if ( (!_elements) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // search for value
    for (size_t i = 0; i < _count; ++i)
    {
        if (_comparator(d_internal_buffer_common_element_at(_elements,
                                                            i,
                                                            _element_size),
                        _value) == 0)
        {
            *_out = (size_t)i;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_buffer_common_find_last
  Finds the last occurrence of a value.
*/
dj_container_status_t
d_buffer_common_find_last(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    // validate parameters
    if ( (!_elements) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_element_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // search backwards for value
    for (size_t i = _count; i > 0; --i)
    {
        if (_comparator(d_internal_buffer_common_element_at(_elements,
                                                            (i - 1),
                                                            _element_size),
                        _value) == 0)
        {
            *_out = (size_t)(i - 1);

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}


//==============================================================================
// 10. FILTER
//==============================================================================

/*
d_buffer_common_filter
  Filters elements that satisfy a filter chain.
*/
dj_container_status_t
d_buffer_common_filter(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    void**                        _out_elements,
    size_t*                       _out_count
)
{
    size_t i = 0;

    // validate output pointers
    if ( (!_out_elements) ||
         (!_out_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *(_out_elements) = NULL;
    *(_out_count)    = 0;

    // nothing to filter; nothing matches
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if ( (!_elements) ||
         (!_chain) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // first pass: count matches
    size_t matches = 0;

    for (i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(_chain,
                                           d_internal_buffer_common_element_at(
                                               _elements,
                                               i,
                                               _element_size),
                                           _element_size))
        {
            ++matches;
        }
    }

    // no matches
    if (matches == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // the matches are among the elements; a size that wraps means a corrupt
    // count
    if (d_ckd_mul(&bytes,
                  matches,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate result
    void* out = malloc(bytes);

    // ensure that memory allocation was successful
    if (!out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // second pass: copy matching elements
    size_t w = 0;

    for (i = 0; i < _count; ++i)
    {
        const void* elem = d_internal_buffer_common_element_at(_elements,
                                                               i,
                                                               _element_size);

        if (d_filter_chain_matches_element(_chain,
                                           elem,
                                           _element_size))
        {
            d_memcpy(d_internal_buffer_common_element_at(out,
                                                         w,
                                                         _element_size),
                     elem,
                     _element_size);

            ++w;
        }
    }

    *(_out_elements) = out;
    *(_out_count)    = matches;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_filter_in_place
  Filters elements in place, preserving only those that satisfy the filter
chain.
*/
dj_container_status_t
d_buffer_common_filter_in_place(
    void*                         _elements,
    size_t*                       _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_element_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_chain)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t write = 0;

    // compact matching elements
    for (size_t read = 0; read < *(_count); ++read)
    {
        const void* elem = d_internal_buffer_common_element_at(_elements,
                                                               read,
                                                               _element_size);

        if (d_filter_chain_matches_element(_chain,
                                           elem,
                                           _element_size))
        {
            if (write != read)
            {
                d_memcpy(d_internal_buffer_common_element_at(_elements,
                                                             write,
                                                             _element_size),
                         elem,
                         _element_size);
            }

            ++write;
        }
    }

    // zero unused slots
    if (write < *(_count))
    {
        d_memset(d_internal_buffer_common_element_at(_elements,
                                                     write,
                                                     _element_size),
                 0,
                 (*(_count)-write) * _element_size);
    }

    *(_count) = write;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_filter_indices
  Returns the indices of elements that satisfy the filter chain.
*/
dj_container_status_t
d_buffer_common_filter_indices(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    dj_index**                    _out_indices,
    size_t*                       _out_count
)
{
    size_t i = 0;

    // validate output pointers
    if ( (!_out_indices) ||
         (!_out_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *(_out_indices) = NULL;
    *(_out_count) = 0;

    // nothing to filter; nothing matches
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if ( (!_elements) ||
         (!_chain) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // first pass: count matches
    size_t matches = 0;

    for (i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(_chain,
                                           d_internal_buffer_common_element_at(
                                               _elements,
                                               i,
                                               _element_size),
                                           _element_size))
        {
            ++matches;
        }
    }

    // no matches
    if (matches == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // an index is wider than a narrow element, so the matches' indices may
    // not fit where the matches do
    if (d_ckd_mul(&bytes,
                  matches,
                  sizeof(dj_index)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate index array
    dj_index* indices = malloc(bytes);

    // ensure that memory allocation was successful
    if (!indices)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // second pass: record indices
    size_t w = 0;

    for (i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(_chain,
                                           d_internal_buffer_common_element_at(
                                               _elements,
                                               i,
                                               _element_size),
                                           _element_size))
        {
            indices[w++] = (dj_index)i;
        }
    }

    *(_out_indices) = indices;
    *(_out_count)   = matches;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_count_matching
  Returns the number of elements that satisfy the filter chain.
*/
size_t
d_buffer_common_count_matching(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
)
{
    // validate parameters
    if ( (!_elements)   ||
         (_count == 0)  ||
         (!_chain)      ||
         (!_element_size) )
    {
        return 0;
    }

    size_t matches = 0;

    for (size_t i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(_chain,
                                           d_internal_buffer_common_element_at(
                                               _elements,
                                               i,
                                               _element_size),
                                           _element_size))
        {
            ++matches;
        }
    }

    return matches;
}

/**
 * @brief Counts the elements of one contiguous run that _chain accepts and,
 *        where _out is not NULL, copies each, in order, to _out from index _at
 *        on.
 *
 * @param[in]  _elements      the run.
 * @param[in]  _count         the number of elements in it.
 * @param[in]  _element_size  the size in bytes of each element.
 * @param[in]  _chain         the filter chain; not NULL.
 * @param[out] _out           where accepted elements are copied, or NULL to
 *                            count only.
 * @param[in]  _at            the index in _out of the first copy.
 * @return The number of elements the chain accepted.
 */
static
size_t
d_internal_buffer_common_filter_run(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    void*                         _out,
    size_t                        _at
)
{
    size_t kept = 0;

    for (size_t i = 0; i < _count; ++i)
    {
        const void* elem = d_internal_buffer_common_element_at(_elements,
                                                               i,
                                                               _element_size);

        if (!d_filter_chain_matches_element(_chain,
                                            elem,
                                            _element_size))
        {
            continue;
        }

        if (_out)
        {
            d_memcpy(d_internal_buffer_common_element_at(_out,
                                                         _at + kept,
                                                         _element_size),
                     elem,
                     _element_size);
        }

        ++kept;
    }

    return kept;
}

/**
 * @brief D_internal_buffer_common_filter_run over the primary run and then each
 *        chunk of _list, in order, so that one pass counts and the next copies.
 *
 * @param[in]  _primary_elements  the primary run.
 * @param[in]  _primary_count     the number of elements in it.
 * @param[in]  _element_size      the size in bytes of each element.
 * @param[in]  _list              the overflow chunks, or NULL.
 * @param[in]  _chain             the filter chain; not NULL.
 * @param[out] _out               where accepted elements are copied, or NULL to
 *                                count only.
 * @return The number of elements the chain accepted, over every run.
 */
static
size_t
d_internal_buffer_common_filter_all(
    const void*                        _primary_elements,
    size_t                             _primary_count,
    size_t                             _element_size,
    const struct dj_buffer_chunk_list* _list,
    const struct dj_filter_chain*      _chain,
    void*                              _out
)
{
    size_t kept = d_internal_buffer_common_filter_run(_primary_elements,
                                                      _primary_count,
                                                      _element_size,
                                                      _chain,
                                                      _out,
                                                      0);

    // then each chunk of the list, if any
    for (const struct dj_buffer_chunk* cur = (_list) ? _list->head : NULL;
         cur;
         cur = cur->next)
    {
        kept += d_internal_buffer_common_filter_run(cur->elements,
                                                    cur->count,
                                                    _element_size,
                                                    _chain,
                                                    _out,
                                                    kept);
    }

    return kept;
}

/*
d_buffer_common_filter_chunked
  Filters across primary allocation + overflow chunks.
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
)
{

    // validate output pointers
    if ( (!_out_elements) ||
         (!_out_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *(_out_elements) = NULL;
    *(_out_count)    = 0;

    // vacuous success
    if (!_chain)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // empty input
    if (d_buffer_common_total_count(_primary_count,
                                    _list) == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // first pass: count matches across primary + chunks
    size_t matches = d_internal_buffer_common_filter_all(_primary_elements,
                                                         _primary_count,
                                                         _element_size,
                                                         _list,
                                                         _chain,
                                                         NULL);

    // no matches
    if (matches == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // the matches are among the elements; a size that wraps means a corrupt
    // count
    if (d_ckd_mul(&bytes,
                  matches,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate result
    void* out = malloc(bytes);

    // ensure that memory allocation was successful
    if (!out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // second pass: copy matching elements
    (void)d_internal_buffer_common_filter_all(_primary_elements,
                                              _primary_count,
                                              _element_size,
                                              _list,
                                              _chain,
                                              out);

    *(_out_elements) = out;
    *(_out_count)    = matches;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 11. COPY
//==============================================================================

/*
d_buffer_common_copy_to
  Copies elements from source to destination.
*/
dj_container_status_t
d_buffer_common_copy_to(
    const void* _source,
    size_t      _source_count,
    size_t      _element_size,
    void*       _destination,
    size_t      _destination_capacity,
    size_t*     _copied_count
)
{

    // validate parameters
    if ( (!_source) ||
         (!_destination) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t to_copy = (_source_count < _destination_capacity)
                         ? _source_count
                         : _destination_capacity;

    d_memcpy(_destination,
             _source,
             to_copy * _element_size);

    if (_copied_count)
    {
        *(_copied_count) = to_copy;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_copy_range_to
  Copies a range of elements from source to destination.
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
)
{
    // validate parameters
    if ( (!_source) ||
         (!_destination) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t s = (size_t)_start;
    size_t e = (size_t)_end;

    // validate range
    if ( (s > e) ||
         (e > _source_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t range = e - s;
    size_t to_copy = (range < _destination_capacity)
                         ? range
                         : _destination_capacity;

    d_memcpy(_destination,
             d_internal_buffer_common_element_at(_source,
                                                 s,
                                                 _element_size),
             to_copy * _element_size);

    if (_copied_count)
    {
        *(_copied_count) = to_copy;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 12. ORDERING
//==============================================================================

/*
d_buffer_common_reverse
  Reverses the order of elements in the buffer.
*/
dj_container_status_t
d_buffer_common_reverse(
    void*  _elements,
    size_t _count,
    size_t _element_size
)
{
    char stack_buf[256] = {0};

    // validate parameters
    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_element_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // trivial case: one element or none is its own reverse
    if (_count < 2)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // use stack for small elements, heap for large
    char* tmp = (_element_size <= sizeof(stack_buf))
                    ? stack_buf
                    : malloc(_element_size);

    // ensure that memory allocation was successful
    if (!tmp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // swap from ends toward centre
    size_t hi = _count - 1;

    size_t lo = 0;

    while (lo < hi)
    {
        void* a = d_internal_buffer_common_element_at(_elements,
                                                      lo,
                                                      _element_size);
        void* b = d_internal_buffer_common_element_at(_elements,
                                                      hi,
                                                      _element_size);

        d_memcpy(tmp,
                 a,
                 _element_size);
        d_memcpy(a,
                 b,
                 _element_size);
        d_memcpy(b,
                 tmp,
                 _element_size);

        ++lo;
        --hi;
    }

    // free heap buffer if used
    if (tmp != stack_buf)
    {
        free(tmp);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_sort
  Sorts the buffer elements using qsort.
*/
void
d_buffer_common_sort(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    fn_comparator _comparator
)
{
    // validate parameters
    if ( (!_elements)          ||
         (_count < 2)          ||
         (_element_size == 0)  ||
         (!_comparator) )
    {
        return;
    }

    qsort(_elements,
          _count,
          _element_size,
          _comparator);

    return;
}


//==============================================================================
// 13. VALIDATION
//==============================================================================

/*
d_buffer_common_validate_params
  Checks that _element_size is non-zero.
*/
dj_container_status_t
d_buffer_common_validate_params(
    size_t _element_size
)
{
    return d_container_status_of((_element_size > 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_buffer_common_validate_capacity
  Checks that _capacity is non-zero.
*/
dj_container_status_t
d_buffer_common_validate_capacity(
    size_t _capacity
)
{
    return d_container_status_of((_capacity > 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_buffer_common_validate_index
  Checks that _index is within bounds.
*/
dj_container_status_t
d_buffer_common_validate_index(
    dj_index _index,
    size_t   _count
)
{
    return d_container_status_of(((size_t)_index < _count)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}


//==============================================================================
// 14. DESTRUCTION
//==============================================================================

/*
d_buffer_common_free_data
  Frees the buffer data allocation.
*/
void
d_buffer_common_free_data(
    void* _elements
)
{
    free(_elements);

    return;
}

/*
d_buffer_common_free_data_deep
  Frees each pointed-to element and then frees the pointer array.
*/
void
d_buffer_common_free_data_deep(
    size_t  _count,
    void**  _elements,
    fn_free _free_fn
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_free_fn) )
    {
        return;
    }

    // free each element
    for (size_t i = 0; i < _count; ++i)
    {
        if (_elements[i])
        {
            _free_fn(_elements[i]);
        }
    }

    free(_elements);

    return;
}
