/*******************************************************************************
* djinterp [c][container]                                        buffer_common.c
*
*   The building blocks buffer_common.h declares for the buffer types:
* initialisation, capacity, element access, insertion in RESIZE mode
* (reallocation) and APPEND mode (linked chunks), removal, state queries,
* search, filter, copy, ordering, validation and destruction.
*
*
* path:      /src/djinterp/c/container/buffer/buffer_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.29
*                                                            revised: 2026.11.09
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/buffer/buffer_common.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul



// =============================================================================
// INTERNAL HELPERS
// =============================================================================

/*
d_internal_buffer_common_element_at
  return a pointer to the element at _index in a contiguous array starting at
  _base with the given _element_size.

Parameter(s):
  _base:         the start of the element storage.
  _index:        the element index to address.
  _element_size: the size, in bytes, of a single element.
Return:
  A pointer to the addressed element. No bounds check is performed; the caller
  has already established the index is in range.
*/
D_STATIC_INLINE
void* d_internal_buffer_common_element_at(
    const void* _base,
    size_t      _index,
    size_t      _element_size
)
{
    return (char*)_base + (_index * _element_size);
}

/*
d_internal_buffer_common_move_elements
  shift a range of elements within a contiguous buffer. Handles overlapping
  regions via memmove.

Parameter(s):
  _base:         the start of the element storage.
  _element_size: the size, in bytes, of a single element.
  _from:         index of the first element to move.
  _to:           index the range is moved to.
  _n:            the number of elements to move.
Return:
  none.
*/
D_STATIC_INLINE
void d_internal_buffer_common_move_elements(
    void*  _base,
    size_t _element_size,
    size_t _from,
    size_t _to,
    size_t _n
)
{
    memmove(d_internal_buffer_common_element_at(_base, _to, _element_size),
            d_internal_buffer_common_element_at(_base, _from, _element_size),
            (_n * _element_size));
}

/*
d_internal_buffer_common_chunk_list_push
  link a new chunk onto the tail of _list.

Parameter(s):
  _list:  the chunk list to append to.
  _chunk: the chunk to append; becomes the new tail.
Return:
  none.
*/
D_STATIC_INLINE
void d_internal_buffer_common_chunk_list_push(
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
// 1.  INITIALIZATION
//==============================================================================

/*
d_buffer_common_init_sized
  Initializes a buffer with a specified capacity.

Parameter(s):
  _destination:      out pointer to receive the allocation.
  _count:            out pointer to receive the element count (set to 0).
  _capacity:         out pointer to receive the capacity.
  _element_size:     size of each element in bytes.
  _initial_capacity: desired initial capacity; defaults to
                     D_BUFFER_DEFAULT_CAPACITY if 0.
Return:
  D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
  _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
  _element_size is 0; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_init_sized(
    void**  _destination,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _initial_capacity
)
{
    dj_container_status_t status;
    size_t                cap;

    // validate parameters
    if ( (!_destination) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // default capacity
    cap = _initial_capacity;

    if (cap == 0)
    {
        cap = D_BUFFER_DEFAULT_CAPACITY;
    }

    // allocate
    status = d_buffer_common_alloc(_element_size, cap, _destination);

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

Parameter(s):
  _destination:    out pointer to receive the allocation.
  _count:          out pointer to receive the element count.
  _capacity:       out pointer to receive the capacity.
  _element_size:   size of each element in bytes.
  _source:         pointer to source data.
  _source_count:   number of elements in source.
  _extra_capacity: additional capacity beyond source count.
Return:
  D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
  _destination, _count, _capacity or _source is NULL; INVALID_ARGUMENT if
  _element_size is 0; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_init_from_data(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    size_t      _extra_capacity
)
{
    dj_container_status_t status;
    size_t                total;

    // validate parameters
    if ( (!_destination) ||
         (!_count) ||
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

    // calculate total capacity
    total = _source_count + _extra_capacity;

    if (total < D_BUFFER_DEFAULT_CAPACITY)
    {
        total = D_BUFFER_DEFAULT_CAPACITY;
    }

    // allocate
    status = d_buffer_common_alloc(_element_size, total, _destination);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // copy source data
    if (_source_count > 0)
    {
        d_memcpy(*(_destination), _source, _source_count * _element_size);
    }

    *(_count)    = _source_count;
    *(_capacity) = total;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_init_from_args
  Initializes a buffer from a va_list of element pointers.

Parameter(s):
  _destination:  out pointer to receive the allocation.
  _count:        out pointer to receive the element count.
  _capacity:     out pointer to receive the capacity.
  _element_size: size of each element in bytes.
  _arg_count:    number of variadic arguments.
  _args:         va_list of element pointers.
Return:
  D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
  _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
  _element_size is 0; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_init_from_args(
    void**  _destination,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
)
{
    dj_container_status_t status;
    size_t                cap;
    size_t                i;
    void*                 arg;

    // validate parameters
    if ( (!_destination) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // calculate capacity
    cap = (_arg_count > D_BUFFER_DEFAULT_CAPACITY)
              ? _arg_count
              : D_BUFFER_DEFAULT_CAPACITY;

    // allocate
    status = d_buffer_common_alloc(_element_size, cap, _destination);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // copy each argument
    for (i = 0; i < _arg_count; ++i)
    {
        arg = va_arg(_args, void*);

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

Parameter(s):
  _destination:  out pointer to receive the allocation.
  _count:        out pointer to receive the element count.
  _capacity:     out pointer to receive the capacity.
  _element_size: size of each element in bytes.
  _source:       pointer to source data.
  _source_count: number of elements in source.
Return:
  D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_init_copy(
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

Parameter(s):
  _destination:  out pointer to receive the allocation.
  _count:        out pointer to receive the element count.
  _capacity:     out pointer to receive the capacity.
  _element_size: size of each element in bytes.
  _size:         number of copies to make.
  _value:        pointer to the value to replicate.
Return:
  D_CONTAINER_STATUS_OK if initialization succeeded; NULL_ARGUMENT if
  _destination, _count, _capacity or _value is NULL; INVALID_ARGUMENT if
  _element_size is 0; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_init_fill(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    size_t      _size,
    const void* _value
)
{
    dj_container_status_t status;
    size_t                cap;
    size_t                i;

    // validate parameters
    if ( (!_destination) ||
         (!_count) ||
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
    cap = _size > D_BUFFER_DEFAULT_CAPACITY
              ? _size
              : D_BUFFER_DEFAULT_CAPACITY;

    // allocate
    status = d_buffer_common_alloc(_element_size, cap, _destination);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // fill with copies of _value
    for (i = 0; i < _size; ++i)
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
// 2.  CAPACITY MANAGEMENT
//==============================================================================

/*
d_buffer_common_alloc
  Allocates and zero-initializes memory for a buffer.

Parameter(s):
  _element_size: size of each element in bytes.
  _capacity:     number of elements to allocate.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the allocated memory;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0 or
  _capacity is 0; OVERFLOW if a size computed from a count does not fit. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_buffer_common_alloc(
    size_t _element_size,
    size_t _capacity,
    void** _out
)
{
    void* mem;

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
    if (d_ckd_mul(&bytes, _capacity, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate
    mem = malloc(bytes);

    // ensure that memory allocation was successful
    if (mem)
    {
        // zero-initialize
        d_memset(mem, 0, (_capacity * _element_size));
    }

    *_out = mem;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_calc_growth
  Calculates the new capacity when growing a buffer.

Parameter(s):
  _current_capacity:  current capacity.
  _required_capacity: minimum required capacity.
Return:
  The new capacity, which is at least _required_capacity.
*/
size_t d_buffer_common_calc_growth(
    size_t _current_capacity,
    size_t _required_capacity
)
{
    size_t grown;

    // handle zero capacity
    if (_current_capacity == 0)
    {
        _current_capacity = D_BUFFER_DEFAULT_CAPACITY;
    }

    // grow by growth factor
    grown = (size_t)((double)_current_capacity * D_BUFFER_GROWTH_FACTOR);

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

Parameter(s):
  _elements:          pointer to the buffer data pointer.
  _capacity:          pointer to the capacity.
  _element_size:      size of each element in bytes.
  _required_capacity: minimum required capacity.
Return:
  D_CONTAINER_STATUS_OK if the capacity is sufficient; NULL_ARGUMENT if
  _elements or _capacity is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_buffer_common_ensure_capacity(
    void**  _elements,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _required_capacity
)
{
    size_t new_cap;
    void*  new_mem;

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
    new_cap = d_buffer_common_calc_growth(*(_capacity), _required_capacity);

    size_t bytes = 0;

    // a size that wraps would shrink the buffer it grows
    if (d_ckd_mul(&bytes, new_cap, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate
    new_mem = realloc(*(_elements), bytes);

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

Parameter(s):
  _elements:     pointer to the buffer data pointer.
  _capacity:     pointer to the capacity.
  _element_size: size of each element in bytes.
  _count:        current number of elements.
Return:
  D_CONTAINER_STATUS_OK if the resize succeeded; NULL_ARGUMENT if _elements
  or _capacity is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_resize_to_fit(
    void**  _elements,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _count
)
{
    void* new_mem;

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
    if (d_ckd_mul(&bytes, _count, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate
    new_mem = realloc(*(_elements), bytes);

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
// 3.  ELEMENT ACCESS
//==============================================================================

/*
d_buffer_common_get_element
  Returns a pointer to the element at the specified index.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _index:        index of the desired element.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the element; NULL_ARGUMENT if
  _elements or _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end. On a failure, *_out is
  NULL.
*/
dj_container_status_t d_buffer_common_get_element(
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _index:        index of the element to set.
  _value:        pointer to the new value.
Return:
  D_CONTAINER_STATUS_OK if the element was set successfully; NULL_ARGUMENT if
  _elements or _value is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_buffer_common_set_element(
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the first element;
  NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; EMPTY if there is no element to give back. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_buffer_common_peek_front(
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the last element;
  NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; EMPTY if there is no element to give back. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_buffer_common_peek_back(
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
// 4.  INSERTION (RESIZE MODE)
//==============================================================================

/*
d_buffer_common_append_element
  Appends a single element to the end of the buffer.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _capacity:     current capacity.
  _element_size: size of each element in bytes.
  _value:        pointer to the value to append.
Return:
  D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if
  _elements, _count or _value is NULL; INVALID_ARGUMENT if _element_size is
  0; FULL if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_buffer_common_append_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_count) ||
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _capacity:     current capacity.
  _element_size: size of each element in bytes.
  _data:         pointer to the data to append.
  _data_count:   number of elements to append.
Return:
  D_CONTAINER_STATUS_OK if the data was appended; NULL_ARGUMENT if _elements
  or _count is NULL, or _data is NULL with a nonzero _data_count;
  INVALID_ARGUMENT if _element_size is 0; FULL if there is no room, and the
  capacity is fixed.
*/
dj_container_status_t d_buffer_common_append_data(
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _capacity:     current capacity.
  _element_size: size of each element in bytes.
  _value:        pointer to the value to prepend.
Return:
  D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if
  _elements, _count or _value is NULL; INVALID_ARGUMENT if _element_size is
  0; FULL if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_buffer_common_prepend_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value
)
{
    // validate parameters
    if ( (!_elements) ||
         (!_count) ||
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

    // shift existing elements
    d_internal_buffer_common_move_elements(_elements,
                                           _element_size,
                                           0,
                                           1,
                                           *(_count));

    // copy new element
    d_memcpy(_elements, _value, _element_size);

    ++(*(_count));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_prepend_data
  Prepends multiple elements to the beginning of the buffer.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _capacity:     current capacity.
  _element_size: size of each element in bytes.
  _data:         pointer to the data to prepend.
  _data_count:   number of elements to prepend.
Return:
  D_CONTAINER_STATUS_OK if the data was prepended; NULL_ARGUMENT if _elements
  or _count is NULL, or _data is NULL with a nonzero _data_count;
  INVALID_ARGUMENT if _element_size is 0; FULL if there is no room, and the
  capacity is fixed.
*/
dj_container_status_t d_buffer_common_prepend_data(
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

    // shift existing elements
    d_internal_buffer_common_move_elements(_elements,
                                           _element_size,
                                           0,
                                           _data_count,
                                           *(_count));

    // copy new data
    d_memcpy(_elements, _data, (_data_count * _element_size));

    *(_count) += _data_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_insert_element
  Inserts a single element at the specified index.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _capacity:     current capacity.
  _element_size: size of each element in bytes.
  _value:        pointer to the value to insert.
  _index:        index at which to insert.
Return:
  D_CONTAINER_STATUS_OK if the element was inserted; NULL_ARGUMENT if
  _elements, _count or _value is NULL; INVALID_ARGUMENT if _element_size is
  0; INDEX_RANGE if an index or a range is past the end; FULL if there is no
  room, and the capacity is fixed.
*/
dj_container_status_t d_buffer_common_insert_element(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _value,
    dj_index    _index
)
{
    size_t idx;

    // validate parameters
    if ( (!_elements) ||
         (!_count) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    idx = (size_t)_index;

    // validate index and capacity
    if (idx > *(_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (*(_count) >= _capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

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
    d_memcpy(d_internal_buffer_common_element_at(_elements,
                                                 idx,
                                                 _element_size),
             _value,
             _element_size);

    ++(*(_count));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_insert_data
  Inserts multiple elements at the specified index.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _capacity:     current capacity.
  _element_size: size of each element in bytes.
  _data:         pointer to the data to insert.
  _data_count:   number of elements to insert.
  _index:        index at which to insert.
Return:
  D_CONTAINER_STATUS_OK if the data was inserted; NULL_ARGUMENT if _elements
  or _count is NULL, or _data is NULL with a nonzero _data_count;
  INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a range
  is past the end; FULL if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_buffer_common_insert_data(
    void*       _elements,
    size_t*     _count,
    size_t      _capacity,
    size_t      _element_size,
    const void* _data,
    size_t      _data_count,
    dj_index    _index
)
{
    size_t idx;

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

    idx = (size_t)_index;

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
    d_memcpy(d_internal_buffer_common_element_at(_elements,
                                                 idx,
                                                 _element_size),
             _data,
             _data_count * _element_size);

    *(_count) += _data_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 5.  INSERTION (APPEND MODE)
//==============================================================================

/*
d_buffer_common_chunk_new
  Allocates a new chunk with the specified capacity.

Parameter(s):
  _element_size: size of each element in bytes.
  _capacity:     number of elements the chunk can hold.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new chunk; NULL_ARGUMENT
  if _out is NULL; INVALID_ARGUMENT if _element_size is 0 or _capacity is 0;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_buffer_common_chunk_new(
    size_t _element_size,
    size_t _capacity,
    struct dj_buffer_chunk** _out
)
{
    dj_container_status_t   status;
    struct dj_buffer_chunk* chunk;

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
    chunk = malloc(sizeof(struct dj_buffer_chunk));

    // ensure that memory allocation was successful
    if (!chunk)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // allocate chunk payload
    status = d_buffer_common_alloc(_element_size, _capacity, &chunk->elements);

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

Parameter(s):
  _chunk: pointer to the chunk; may be NULL.
Return:
  none.
*/
void d_buffer_common_chunk_free(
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

Parameter(s):
  _list: pointer to the chunk list.
Return:
  none.
*/
void d_buffer_common_chunk_list_init(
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

Parameter(s):
  _list: pointer to the chunk list; may be NULL.
Return:
  none.
*/
void d_buffer_common_chunk_list_free(
    struct dj_buffer_chunk_list* _list
)
{
    struct dj_buffer_chunk* cur;
    struct dj_buffer_chunk* next;

    // validate parameter
    if (!_list)
    {
        return;
    }

    cur = _list->head;

    // free each chunk
    while (cur)
    {
        next = cur->next;

        d_buffer_common_chunk_free(cur);

        cur = next;
    }

    d_buffer_common_chunk_list_init(_list);

    return;
}

/*
d_buffer_common_append_element_chunked
  Appends a single element using chunked storage.

Parameter(s):
  _list:           pointer to the chunk list.
  _element_size:   size of each element in bytes.
  _value:          pointer to the value to append.
  _chunk_capacity: capacity for new chunks (if needed).
Return:
  D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if _list
  or _value is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_append_element_chunked(
    struct dj_buffer_chunk_list* _list,
    size_t                       _element_size,
    const void*                  _value,
    size_t                       _chunk_capacity
)
{
    dj_container_status_t status;
    size_t                 cap;
    struct dj_buffer_chunk* chunk;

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
    cap = (_chunk_capacity > 1)
          ? _chunk_capacity
          : 1;

    status = d_buffer_common_chunk_new(_element_size, cap, &chunk);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // copy element
    d_memcpy(chunk->elements, _value, _element_size);

    chunk->count = 1;

    // add chunk to list
    d_internal_buffer_common_chunk_list_push(_list, chunk);

    _list->total_count += 1;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_append_data_chunked
  Appends multiple elements using chunked storage.

Parameter(s):
  _list:           pointer to the chunk list.
  _element_size:   size of each element in bytes.
  _data:           pointer to the data to append.
  _data_count:     number of elements to append.
  _chunk_capacity: capacity for new chunks (if needed).
Return:
  D_CONTAINER_STATUS_OK if the data was appended; NULL_ARGUMENT if _list is
  NULL, or _data is NULL with a nonzero _data_count; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_append_data_chunked(
    struct dj_buffer_chunk_list* _list,
    size_t                       _element_size,
    const void*                  _data,
    size_t                       _data_count,
    size_t                       _chunk_capacity
)
{
    dj_container_status_t status;
    const char*            src;
    size_t                 remaining;
    size_t                 space;
    size_t                 batch;
    size_t                 cap;
    struct dj_buffer_chunk* chunk;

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

    src       = (const char*)_data;
    remaining = _data_count;

    // fill existing tail space first
    if ( (_list->tail) &&
         (_list->tail->count < _list->tail->capacity) )
    {
        space = (_list->tail->capacity - _list->tail->count);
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

    // allocate new chunks for the rest
    while (remaining > 0)
    {
        // chunk capacity: at least _remaining, at least _chunk_capacity
        cap = _chunk_capacity > remaining
                  ? _chunk_capacity
                  : remaining;

        status = d_buffer_common_chunk_new(_element_size, cap, &chunk);

        // ensure that memory allocation was successful
        if (d_container_failed(status))
        {
            return status;
        }

        batch = (remaining < cap)
            ? remaining
            : cap;

        d_memcpy(chunk->elements, src, batch * _element_size);

        chunk->count = batch;

        // add chunk to list
        d_internal_buffer_common_chunk_list_push(_list, chunk);

        _list->total_count += batch;

        src       += (batch * _element_size);
        remaining -= batch;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_consolidate
  Flattens all chunks into the primary allocation.

Parameter(s):
  _elements:     pointer to the buffer data pointer.
  _count:        pointer to the element count.
  _capacity:     pointer to the capacity.
  _element_size: size of each element in bytes.
  _list:         pointer to the chunk list.
Return:
  D_CONTAINER_STATUS_OK if consolidation succeeded; NULL_ARGUMENT if
  _elements, _count, _capacity or _list is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_consolidate(
    void**                       _elements,
    size_t*                      _count,
    size_t*                      _capacity,
    size_t                       _element_size,
    struct dj_buffer_chunk_list* _list
)
{
    size_t                 total;
    void*                  new_mem;
    char*                  dst;
    struct dj_buffer_chunk* cur;

    // validate parameters
    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) ||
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

    // a total that wraps would shrink the buffer the chunks are copied into
    if (d_ckd_add(&total, *(_count), _list->total_count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // grow if necessary
    if (total > *(_capacity))
    {
        size_t bytes = 0;

        // a size that wraps would shrink the buffer it grows
        if (d_ckd_mul(&bytes, total, _element_size))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        new_mem = realloc(*(_elements), bytes);

        // ensure that memory reallocation was successful
        if (!new_mem)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        *(_elements) = new_mem;
        *(_capacity) = total;
    }

    // copy chunks into primary allocation
    dst = (char*)(*(_elements)) + (*(_count) * _element_size);
    cur = _list->head;

    while (cur)
    {
        if (cur->count > 0)
        {
            d_memcpy(dst, cur->elements, (cur->count * _element_size));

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

Parameter(s):
  _primary_count: number of elements in primary buffer.
  _list:          pointer to the chunk list; may be NULL.
Return:
  The total element count.
*/
size_t d_buffer_common_total_count(
    size_t                             _primary_count,
    const struct dj_buffer_chunk_list* _list
)
{
    size_t total;

    total = _primary_count;

    if (_list)
    {
        total += _list->total_count;
    }

    return total;
}

/*
d_buffer_common_get_element_chunked
  Returns a pointer to an element across primary + chunks.

Parameter(s):
  _primary_elements: pointer to the primary buffer data.
  _primary_count:    number of elements in primary buffer.
  _element_size:     size of each element in bytes.
  _list:             pointer to the chunk list; may be NULL.
  _index:            index of the desired element.
  _out:              receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the element; NULL_ARGUMENT if
  _list or _out is NULL; INDEX_RANGE if an index or a range is past the end.
  On a failure, *_out is NULL.
*/
dj_container_status_t d_buffer_common_get_element_chunked(
    const void*                        _primary_elements,
    size_t                             _primary_count,
    size_t                             _element_size,
    const struct dj_buffer_chunk_list* _list,
    dj_index                           _index,
    void**                             _out
)
{
    size_t                       idx;
    const struct dj_buffer_chunk* cur;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    idx = (size_t)_index;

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

    cur = _list->head;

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
// 6.  REMOVAL
//==============================================================================

/*
d_buffer_common_remove_element
  Removes the element at the specified index.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _element_size: size of each element in bytes.
  _index:        index of the element to remove.
Return:
  D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if
  _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_buffer_common_remove_element(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _index
)
{
    size_t idx;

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

    idx = (size_t)_index;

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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _element_size: size of each element in bytes.
  _start:        first index to remove.
  _end:          one-past-last index to remove.
Return:
  D_CONTAINER_STATUS_OK if the range was removed; NULL_ARGUMENT if _elements
  or _count is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if
  an index or a range is past the end.
*/
dj_container_status_t d_buffer_common_remove_range(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _start,
    dj_index _end
)
{
    size_t s;
    size_t e;
    size_t removed;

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

    s = (size_t)_start;
    e = (size_t)_end;

    // validate range
    if ( (s > e) ||
         (e > *(_count)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    removed = e - s;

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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _element_size: size of each element in bytes.
  _amount:       number of elements to remove.
Return:
  D_CONTAINER_STATUS_OK if elements were removed successfully; NULL_ARGUMENT
  if _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_buffer_common_consume_front(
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _element_size: size of each element in bytes.
  _amount:       number of elements to remove.
Return:
  D_CONTAINER_STATUS_OK if elements were removed successfully; NULL_ARGUMENT
  if _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_buffer_common_consume_back(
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
// 7.  STATE QUERIES
//==============================================================================

/*
d_buffer_common_clear
  Clears the buffer by setting count to zero.

Parameter(s):
  _count: pointer to the element count.
Return:
  none.
*/
void d_buffer_common_clear(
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

Parameter(s):
  _count: element count.
Return:
  D_CONTAINER_STATUS_OK if _count is zero; NO if not.
*/
dj_container_status_t d_buffer_common_is_empty(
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

Parameter(s):
  _count:    element count.
  _capacity: buffer capacity.
Return:
  D_CONTAINER_STATUS_OK if _count >= _capacity; NO if not.
*/
dj_container_status_t d_buffer_common_is_full(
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

Parameter(s):
  _count:    element count.
  _capacity: buffer capacity.
Return:
  The utilization as a value between 0.0 and 1.0.
*/
double d_buffer_common_utilization(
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
// 8.  SEARCH
//==============================================================================

/*
d_buffer_common_contains
  Checks if the buffer contains a value.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _value:        pointer to the value to search for.
  _comparator:   comparison function.
Return:
  D_CONTAINER_STATUS_OK if the value was found; NO if not; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain.
*/
dj_container_status_t d_buffer_common_contains(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator
)
{
    size_t found_index;

    return d_buffer_common_find(_elements, _count, _element_size, _value, _comparator, &found_index);
}

/*
d_buffer_common_find
  Finds the first occurrence of a value.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _value:        pointer to the value to search for.
  _comparator:   comparison function.
  _out:          receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _elements, _value, _comparator or _out is NULL;
  INVALID_ARGUMENT if _element_size is 0. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_buffer_common_find(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
    size_t i;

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
    for (i = 0; i < _count; ++i)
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _value:        pointer to the value to search for.
  _comparator:   comparison function.
  _out:          receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence; NO if
  not found; NULL_ARGUMENT if _elements, _value, _comparator or _out is NULL;
  INVALID_ARGUMENT if _element_size is 0. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_buffer_common_find_last(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
    size_t i;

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
    for (i = _count; i > 0; --i)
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
// 9.  FILTER
//==============================================================================

/*
d_buffer_common_filter
  Filters elements that satisfy a filter chain.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _chain:        filter chain to evaluate.
  _out_elements: out pointer to receive the result allocation.
  _out_count:    out pointer to receive the match count.
Return:
  D_CONTAINER_STATUS_OK if filtering succeeded (including zero matches);
  NULL_ARGUMENT if _elements, _chain, _out_elements or _out_count is NULL;
  INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_filter(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    void**                        _out_elements,
    size_t*                       _out_count
)
{
    size_t      matches;
    size_t      i;
    size_t      w;
    const void* elem;
    void*       out;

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
    matches = 0;

    for (i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(
                _chain,
                d_internal_buffer_common_element_at(_elements,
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
    if (d_ckd_mul(&bytes, matches, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate result
    out = malloc(bytes);

    // ensure that memory allocation was successful
    if (!out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // second pass: copy matching elements
    w = 0;

    for (i = 0; i < _count; ++i)
    {
        elem = d_internal_buffer_common_element_at(_elements,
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
  Filters elements in place, preserving only those that satisfy the
filter chain.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        pointer to the element count.
  _element_size: size of each element in bytes.
  _chain:        filter chain to evaluate.
Return:
  D_CONTAINER_STATUS_OK if filtering succeeded; NULL_ARGUMENT if _elements,
  _count or _chain is NULL; INVALID_ARGUMENT if _element_size is 0.
*/
dj_container_status_t d_buffer_common_filter_in_place(
    void*                         _elements,
    size_t*                       _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
)
{
    size_t      write;
    size_t      read;
    const void* elem;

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

    write = 0;

    // compact matching elements
    for (read = 0; read < *(_count); ++read)
    {
        elem = d_internal_buffer_common_element_at(_elements,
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _chain:        filter chain to evaluate.
  _out_indices:  out pointer to receive the index array.
  _out_count:    out pointer to receive the match count.
Return:
  D_CONTAINER_STATUS_OK if filtering succeeded (including zero matches);
  NULL_ARGUMENT if _elements, _chain, _out_indices or _out_count is NULL;
  INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_filter_indices(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    dj_index**                    _out_indices,
    size_t*                       _out_count
)
{
    size_t   matches;
    size_t   i;
    size_t   w;
    dj_index* indices;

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
    matches = 0;

    for (i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(
                _chain,
                d_internal_buffer_common_element_at(_elements,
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
    if (d_ckd_mul(&bytes, matches, sizeof(dj_index)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate index array
    indices = malloc(bytes);

    // ensure that memory allocation was successful
    if (!indices)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // second pass: record indices
    w = 0;

    for (i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(
                _chain,
                d_internal_buffer_common_element_at(_elements,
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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _chain:        filter chain to evaluate.
Return:
  The number of matching elements, or 0 if the buffer is empty or
_chain is NULL.
*/
size_t d_buffer_common_count_matching(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain
)
{
    size_t matches;
    size_t i;

    // validate parameters
    if ( (!_elements)  ||
         (_count == 0) ||
         (!_chain)     ||
         (!_element_size) )
    {
        return 0;
    }

    matches = 0;

    for (i = 0; i < _count; ++i)
    {
        if (d_filter_chain_matches_element(
                _chain,
                d_internal_buffer_common_element_at(_elements,
                                                    i,
                                                    _element_size),
                _element_size))
        {
            ++matches;
        }
    }

    return matches;
}

/*
d_internal_buffer_common_filter_run
  Counts the elements of one contiguous run that _chain accepts and, where
_out is not NULL, copies each, in order, to _out from index _at on.

Parameter(s):
  _elements:     the run.
  _count:        the number of elements in it.
  _element_size: the size in bytes of each element.
  _chain:        the filter chain; not NULL.
  _out:          where accepted elements are copied, or NULL to count only.
  _at:           the index in _out of the first copy.
Return:
  The number of elements the chain accepted.
*/
static size_t
d_internal_buffer_common_filter_run(
    const void*                   _elements,
    size_t                        _count,
    size_t                        _element_size,
    const struct dj_filter_chain* _chain,
    void*                         _out,
    size_t                        _at
)
{
    const void* elem;
    size_t      kept;
    size_t      i;

    kept = 0;

    for (i = 0; i < _count; ++i)
    {
        elem = d_internal_buffer_common_element_at(_elements,
                                                   i,
                                                   _element_size);

        if (!d_filter_chain_matches_element(_chain, elem, _element_size))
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

/*
d_internal_buffer_common_filter_all
  d_internal_buffer_common_filter_run over the primary run and then each
chunk of _list, in order, so that one pass counts and the next copies.

Parameter(s):
  _primary_elements: the primary run.
  _primary_count:    the number of elements in it.
  _element_size:     the size in bytes of each element.
  _list:             the overflow chunks, or NULL.
  _chain:            the filter chain; not NULL.
  _out:              where accepted elements are copied, or NULL to count
                     only.
Return:
  The number of elements the chain accepted, over every run.
*/
static size_t
d_internal_buffer_common_filter_all(
    const void*                        _primary_elements,
    size_t                             _primary_count,
    size_t                             _element_size,
    const struct dj_buffer_chunk_list* _list,
    const struct dj_filter_chain*      _chain,
    void*                              _out
)
{
    const struct dj_buffer_chunk* cur;
    size_t                        kept;

    kept = d_internal_buffer_common_filter_run(_primary_elements,
                                               _primary_count,
                                               _element_size,
                                               _chain,
                                               _out,
                                               0);

    for (cur = (_list) ? _list->head : NULL; cur; cur = cur->next)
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

Parameter(s):
  _primary_elements: pointer to the primary buffer data.
  _primary_count:    number of elements in the primary buffer.
  _element_size:     size of each element in bytes.
  _list:             pointer to the chunk list.
  _chain:            filter chain to evaluate.
  _out_elements:     out pointer to receive the result allocation.
  _out_count:        out pointer to receive the match count.
Return:
  D_CONTAINER_STATUS_OK if filtering succeeded (including zero matches);
  NULL_ARGUMENT if _chain, _out_elements or _out_count is NULL;
  INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_buffer_common_filter_chunked(
    const void*                        _primary_elements,
    size_t                             _primary_count,
    size_t                             _element_size,
    const struct dj_buffer_chunk_list* _list,
    const struct dj_filter_chain*      _chain,
    void**                             _out_elements,
    size_t*                            _out_count
)
{
    size_t matches;
    size_t bytes;
    void*  out;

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
    if (d_buffer_common_total_count(_primary_count, _list) == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // first pass: count matches across primary + chunks
    matches = d_internal_buffer_common_filter_all(_primary_elements,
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

    bytes = 0;

    // the matches are among the elements; a size that wraps means a corrupt
    // count
    if (d_ckd_mul(&bytes, matches, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate result
    out = malloc(bytes);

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
// 10. COPY
//==============================================================================

/*
d_buffer_common_copy_to
  Copies elements from source to destination.

Parameter(s):
  _source:               pointer to source data.
  _source_count:         number of elements in source.
  _element_size:         size of each element in bytes.
  _destination:          pointer to destination buffer.
  _destination_capacity: capacity of destination in elements.
  _copied_count:         out pointer to receive the copy count; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the copy succeeded; NULL_ARGUMENT if _source or
  _destination is NULL; INVALID_ARGUMENT if _element_size is 0.
*/
dj_container_status_t d_buffer_common_copy_to(
    const void* _source,
    size_t      _source_count,
    size_t      _element_size,
    void*       _destination,
    size_t      _destination_capacity,
    size_t*     _copied_count
)
{
    size_t to_copy;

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

    to_copy = (_source_count < _destination_capacity)
                  ? _source_count
                  : _destination_capacity;

    d_memcpy(_destination, _source, to_copy * _element_size);

    if (_copied_count)
    {
        *(_copied_count) = to_copy;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_buffer_common_copy_range_to
  Copies a range of elements from source to destination.

Parameter(s):
  _source:               pointer to source data.
  _source_count:         number of elements in source.
  _element_size:         size of each element in bytes.
  _start:                first index to copy.
  _end:                  one-past-last index to copy.
  _destination:          pointer to destination buffer.
  _destination_capacity: capacity of destination in elements.
  _copied_count:         out pointer to receive the copy count; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the copy succeeded; NULL_ARGUMENT if _source or
  _destination is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE
  if an index or a range is past the end.
*/
dj_container_status_t d_buffer_common_copy_range_to(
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
    size_t s;
    size_t e;
    size_t range;
    size_t to_copy;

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

    s = (size_t)_start;
    e = (size_t)_end;

    // validate range
    if ( (s > e) ||
         (e > _source_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    range   = e - s;
    to_copy = (range < _destination_capacity)
                  ? range
                  : _destination_capacity;

    d_memcpy(_destination,
             d_internal_buffer_common_element_at(_source, s, _element_size),
             to_copy * _element_size);

    if (_copied_count)
    {
        *(_copied_count) = to_copy;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 11. ORDERING
//==============================================================================

/*
d_buffer_common_reverse
  Reverses the order of elements in the buffer.

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
Return:
  D_CONTAINER_STATUS_OK if the reversal succeeded; NULL_ARGUMENT if _elements
  is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
  fails.
*/
dj_container_status_t d_buffer_common_reverse(
    void*  _elements,
    size_t _count,
    size_t _element_size
)
{
    char   stack_buf[256];
    char*  tmp;
    size_t lo;
    size_t hi;
    void*  a;
    void*  b;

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
    tmp = (_element_size <= sizeof(stack_buf))
              ? stack_buf
              : malloc(_element_size);

    // ensure that memory allocation was successful
    if (!tmp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // swap from ends toward centre
    lo = 0;
    hi = _count - 1;

    while (lo < hi)
    {
        a = d_internal_buffer_common_element_at(_elements, lo, _element_size);
        b = d_internal_buffer_common_element_at(_elements, hi, _element_size);

        d_memcpy(tmp, a,   _element_size);
        d_memcpy(a,   b,   _element_size);
        d_memcpy(b,   tmp, _element_size);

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

Parameter(s):
  _elements:     pointer to the buffer data.
  _count:        number of occupied elements.
  _element_size: size of each element in bytes.
  _comparator:   comparison function.
Return:
  none.
*/
void d_buffer_common_sort(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    fn_comparator _comparator
)
{
    // validate parameters
    if ( (!_elements)   ||
         (_count < 2)   ||
         (_element_size == 0) ||
         (!_comparator) )
    {
        return;
    }

    qsort(_elements, _count, _element_size, _comparator);

    return;
}


//==============================================================================
// 12. VALIDATION
//==============================================================================

/*
d_buffer_common_validate_params
  Checks that _element_size is non-zero.

Parameter(s):
  _element_size: size of each element in bytes.
Return:
  D_CONTAINER_STATUS_OK if _element_size > 0; NO if not.
*/
dj_container_status_t d_buffer_common_validate_params(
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

Parameter(s):
  _capacity: capacity to validate.
Return:
  D_CONTAINER_STATUS_OK if _capacity > 0; NO if not.
*/
dj_container_status_t d_buffer_common_validate_capacity(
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

Parameter(s):
  _index: index to validate.
  _count: number of occupied elements.
Return:
  D_CONTAINER_STATUS_OK if _index < _count; NO if not.
*/
dj_container_status_t d_buffer_common_validate_index(
    dj_index _index,
    size_t   _count
)
{
    return d_container_status_of(((size_t)_index < _count)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}


//==============================================================================
// 13. DESTRUCTION
//==============================================================================

/*
d_buffer_common_free_data
  Frees the buffer data allocation.

Parameter(s):
  _elements: pointer to the buffer data; may be NULL.
Return:
  none.
*/
void d_buffer_common_free_data(
    void* _elements
)
{
    free(_elements);

    return;
}

/*
d_buffer_common_free_data_deep
  Frees each pointed-to element and then frees the pointer array.

Parameter(s):
  _count:    number of elements.
  _elements: array of pointers to free.
  _free_fn:  function to call on each non-NULL element.
Return:
  none.
*/
void d_buffer_common_free_data_deep(
    size_t  _count,
    void**  _elements,
    fn_free _free_fn
)
{
    size_t i;

    // validate parameters
    if ( (!_elements) ||
         (!_free_fn) )
    {
        return;
    }

    // free each element
    for (i = 0; i < _count; ++i)
    {
        if (_elements[i])
        {
            _free_fn(_elements[i]);
        }
    }

    free(_elements);

    return;
}
