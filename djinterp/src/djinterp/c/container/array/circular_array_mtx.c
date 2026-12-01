/*******************************************************************************
* djinterp [c][container]                                   circular_array_mtx.c
*
*   The thread-safe circular array circular_array_mtx.h declares: each
* function takes the dj_circular_array_mtx's mutex (sync/dmutex.h), calls the
* matching dj_circular_array function and releases the mutex; lock, trylock
* and unlock let a caller hold it across several calls.
*
*
* path:      /src/djinterp/c/container/array/circular_array_mtx.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.08
*                                                            revised: 2026.11.04
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/circular_array_mtx.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul


// =============================================================================
// internal helper functions
// =============================================================================

/*
d_circular_array_mtx_internal_wrap
  Wraps a circular array in a new thread-safe container with its own mutex.
Ownership of _buffer passes to the wrapper; on failure this function frees
it.

Parameter(s):
  _buffer: the circular array to wrap; must not be NULL.
  _out:    receives the wrapper; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the wrapper; NULL_ARGUMENT if _buffer or
  _out is NULL; NO_MEMORY if the wrapper cannot be allocated; LOCK if its
  mutex cannot be initialized. On a failure, *_out is NULL.
*/
D_STATIC
dj_container_status_t d_circular_array_mtx_internal_wrap(
    struct dj_circular_array*      _buffer,
    struct dj_circular_array_mtx** _out
)
{
    struct dj_circular_array_mtx* result;

    if (!_out)
    {
        d_circular_array_free(_buffer);

        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    result = malloc(sizeof(struct dj_circular_array_mtx));

    // ensure that memory allocation was successful
    if (!result)
    {
        d_circular_array_free(_buffer);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // initialize the mutex
    if (d_mutex_init(&result->mutex) != D_MUTEX_SUCCESS)
    {
        d_circular_array_free(_buffer);
        free(result);

        return d_container_status_of(D_CONTAINER_STATUS_LOCK);
    }

    result->buffer = _buffer;
    *_out          = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// constructor functions
// =============================================================================

/*
d_circular_array_mtx_new
  Creates and initializes a new thread-safe empty circular array with memory
allocated for the specified capacity and element size.

Parameter(s):
  _capacity:     maximum number of elements the buffer can contain. Must be
                 greater than 0.
  _element_size: size in bytes of each element. Must be > 0.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array_mtx;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
  from a count does not fit; LOCK if a lock cannot be taken. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_new(
    size_t _capacity,
    size_t _element_size,
    struct dj_circular_array_mtx** _out
)
{
    dj_container_status_t     status;
    struct dj_circular_array* buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    status = d_circular_array_new(_capacity, _element_size, &buffer);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_circular_array_mtx_internal_wrap(buffer, _out);
}

/*
d_circular_array_mtx_new_default_capacity
  Creates a new thread-safe circular array with the default capacity.

Parameter(s):
  _element_size: size in bytes of each element. Must be > 0.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array_mtx;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
  from a count does not fit; LOCK if a lock cannot be taken. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_new_default_capacity(
    size_t _element_size,
    struct dj_circular_array_mtx** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_mtx_new(D_CIRCULAR_ARRAY_DEFAULT_CAPACITY,
                                    _element_size,
                                    _out);
}

/*
d_circular_array_mtx_new_from_arr
  Creates and initializes a new thread-safe circular array from an existing
array.

Parameter(s):
  _capacity:     maximum number of elements the buffer can contain. Must be > 0.
  _element_size: size in bytes of each element. Must be > 0.
  _source:       source array to copy elements from. Must not be NULL.
  _source_count: number of elements in the source array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array_mtx
  pre-populated with array data; NULL_ARGUMENT if _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit;
  LOCK if a lock cannot be taken. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_new_from_arr(
    size_t      _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    struct dj_circular_array_mtx** _out
)
{
    dj_container_status_t     status;
    struct dj_circular_array* buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    status = d_circular_array_new_from_arr(_capacity,
                                           _element_size,
                                           _source,
                                           _source_count, &buffer);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_circular_array_mtx_internal_wrap(buffer, _out);
}

/*
d_circular_array_mtx_new_from_args
  Creates a new thread-safe circular array from variadic arguments.
Note: collects variadic arguments into a temporary array, then delegates to
d_circular_array_new_from_arr. For element types larger than sizeof(void*),
each variadic argument should be a pointer to the element data.

Parameter(s):
  _capacity:     maximum number of elements the buffer can contain. Must be > 0.
  _element_size: size in bytes of each element. Must be > 0.
  _arg_count:    number of variadic arguments to process. ...: variadic
                 arguments containing the element data.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array_mtx;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _capacity is 0 or
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit; LOCK if a lock cannot be taken. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_new_from_args(
    size_t _capacity,
    size_t _element_size,
    size_t _arg_count,
    struct dj_circular_array_mtx** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_circular_array* buffer;
    va_list                  args;
    void*                    temp_arr;
    char*                    dest;
    size_t                   elements_to_copy;
    size_t                   i;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate input parameters; from no arguments, the ring is empty
    if ( (_capacity == 0) ||
         (_element_size == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    elements_to_copy = (_arg_count < _capacity) ? _arg_count : _capacity;

    if (elements_to_copy == 0)
    {
        status = d_circular_array_new(_capacity, _element_size, &buffer);

        if (d_container_failed(status))
        {
            return status;
        }

        return d_circular_array_mtx_internal_wrap(buffer, _out);
    }

    size_t bytes = 0;

    // a size that wraps would write past a short allocation
    if (d_ckd_mul(&bytes, elements_to_copy, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate temporary linear array for collecting variadic arguments
    temp_arr = malloc(bytes);

    // ensure that memory allocation was successful
    if (!temp_arr)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    dest = (char*)temp_arr;

    va_start(args, _out);

    for (i = 0; i < elements_to_copy; i++)
    {
        if (_element_size <= sizeof(int))
        {
            int value = va_arg(args, int);

            d_memcpy(dest + (i * _element_size), &value, _element_size);
        }
        else if (_element_size <= sizeof(void*))
        {
            void* value = va_arg(args, void*);

            d_memcpy(dest + (i * _element_size), &value, _element_size);
        }
        else
        {
            void* value_ptr = va_arg(args, void*);

            if (value_ptr)
            {
                d_memcpy(dest + (i * _element_size),
                         value_ptr,
                         _element_size);
            }
            else
            {
                d_memset(dest + (i * _element_size), 0, _element_size);
            }
        }
    }

    va_end(args);

    // delegate to new_from_arr for the inner buffer
    status = d_circular_array_new_from_arr(_capacity,
                                               _element_size,
                                               temp_arr,
                                               elements_to_copy, &buffer);

    free(temp_arr);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_circular_array_mtx_internal_wrap(buffer, _out);
}

/*
d_circular_array_mtx_new_copy
  Creates a complete thread-safe copy of an existing dj_circular_array_mtx.
Note: acquires the source mutex for the duration of the copy.

Parameter(s):
  _other: pointer to the dj_circular_array_mtx to copy. Must not be NULL.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array_mtx
  that is a copy of the source; NULL_ARGUMENT if _other or _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit;
  LOCK if a lock cannot be taken. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_new_copy(
    const struct dj_circular_array_mtx* _other,
    struct dj_circular_array_mtx**      _out
)
{
    dj_container_status_t         status;
    struct dj_circular_array_mtx* mtx;
    struct dj_circular_array*     buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    mtx = (struct dj_circular_array_mtx*)_other;

    d_mutex_lock(&mtx->mutex);

    status = d_circular_array_new_copy(_other->buffer, &buffer);

    d_mutex_unlock(&mtx->mutex);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_circular_array_mtx_internal_wrap(buffer, _out);
}

/*
d_circular_array_mtx_new_copy_resized
  Creates a thread-safe copy of an existing dj_circular_array_mtx with a
different capacity. Acquires the source mutex for the duration of the copy.

Parameter(s):
  _other:        pointer to the dj_circular_array_mtx to copy. Must not be NULL.
  _new_capacity: new capacity for the copy. Must be >= current count.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array_mtx
  with the new capacity; NULL_ARGUMENT if _other or _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if an
  index or a range is past the end; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit; LOCK if a lock
  cannot be taken. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_new_copy_resized(
    const struct dj_circular_array_mtx* _other,
    size_t                              _new_capacity,
    struct dj_circular_array_mtx**      _out
)
{
    dj_container_status_t status;
    struct dj_circular_array_mtx* mt;
    struct dj_circular_array*    buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    mt = (struct dj_circular_array_mtx*)_other;

    d_mutex_lock(&mt->mutex);

    status = d_circular_array_new_copy_resized(_other->buffer,
                                               _new_capacity,
                                               &buffer);

    d_mutex_unlock(&mt->mutex);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_circular_array_mtx_internal_wrap(buffer, _out);
}

/*
d_circular_array_mtx_new_fill
  Creates a new thread-safe circular array filled with a specified value.

Parameter(s):
  _capacity:     capacity of the new circular array
  _element_size: size of each element
  _fill_value:   pointer to the value to fill with
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array_mtx
  filled with the value; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
  an argument is outside its domain; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit; LOCK if a lock
  cannot be taken. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_new_fill(
    size_t      _capacity,
    size_t      _element_size,
    const void* _fill_value,
    struct dj_circular_array_mtx** _out
)
{
    dj_container_status_t     status;
    struct dj_circular_array* buffer;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    status = d_circular_array_new_fill(_capacity,
                                       _element_size,
                                       _fill_value, &buffer);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_circular_array_mtx_internal_wrap(buffer, _out);
}


// =============================================================================
// element access functions
// =============================================================================

/*
d_circular_array_mtx_get
  Copies the element at the specified logical index into the output buffer.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _index:     logical index (supports negative indexing)
  _out_value: pointer to buffer to receive the element copy
Return:
  D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if _mtx or
  _out_value is NULL; INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_circular_array_mtx_get(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index,
    void*                         _out_value
)
{
    dj_container_status_t status;
    void*                 elem;

    if ( (!_mtx) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_get(_mtx->buffer, _index, &elem);

    if (d_container_failed(status))
    {
        d_mutex_unlock(&_mtx->mutex);

        return status;
    }

    d_memcpy(_out_value, elem, _mtx->buffer->element_size);

    d_mutex_unlock(&_mtx->mutex);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_mtx_set
  Sets the value at the specified logical index.

Parameter(s):
  _mtx:   pointer to thread-safe circular array
  _index: logical index (supports negative indexing)
  _value: pointer to value to set
Return:
  D_CONTAINER_STATUS_OK if value was set; NULL_ARGUMENT if _mtx is NULL;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_circular_array_mtx_set(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index,
    const void*                   _value
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_set(_mtx->buffer, _index, _value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_front
  Copies the front (oldest) element into the output buffer.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _out_value: pointer to buffer to receive the element copy
Return:
  D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if _mtx or
  _out_value is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_mtx_front(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    dj_container_status_t status;
    void*                 elem;

    if ( (!_mtx)        ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_front(_mtx->buffer, &elem);

    if (d_container_failed(status))
    {
        d_mutex_unlock(&_mtx->mutex);

        return status;
    }

    d_memcpy(_out_value, elem, _mtx->buffer->element_size);

    d_mutex_unlock(&_mtx->mutex);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_mtx_back
  Copies the back (newest) element into the output buffer.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _out_value: pointer to buffer to receive the element copy
Return:
  D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if _mtx or
  _out_value is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_mtx_back(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    dj_container_status_t status;
    void*                 elem;

    if ( (!_mtx)        ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_back(_mtx->buffer, &elem);

    if (d_container_failed(status))
    {
        d_mutex_unlock(&_mtx->mutex);

        return status;
    }

    d_memcpy(_out_value, elem, _mtx->buffer->element_size);

    d_mutex_unlock(&_mtx->mutex);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_mtx_peek
  Copies the front element into the output buffer without removing it.
Alias for d_circular_array_mtx_front.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _out_value: pointer to buffer to receive the element copy
Return:
  D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if a required
  pointer is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_mtx_peek(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    return d_circular_array_mtx_front(_mtx, _out_value);
}

/*
d_circular_array_mtx_peek_back
  Copies the back element into the output buffer without removing it.
Alias for d_circular_array_mtx_back.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _out_value: pointer to buffer to receive the element copy
Return:
  D_CONTAINER_STATUS_OK if element was copied; NULL_ARGUMENT if a required
  pointer is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_mtx_peek_back(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    return d_circular_array_mtx_back(_mtx, _out_value);
}


// =============================================================================
// modification functions - push/pop operations
// =============================================================================

/*
d_circular_array_mtx_push
  Adds an element to the back of the circular array.
Alias for d_circular_array_mtx_push_back.

Parameter(s):
  _mtx:     pointer to thread-safe circular array
  _element: pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if a required
  pointer is NULL; FULL if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_mtx_push(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{
    return d_circular_array_mtx_push_back(_mtx, _element);
}

/*
d_circular_array_mtx_push_front
  Adds an element to the front of the circular array.

Parameter(s):
  _mtx:     pointer to thread-safe circular array
  _element: pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if _mtx is NULL;
  FULL if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_mtx_push_front(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_push_front(_mtx->buffer, _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_back
  Adds an element to the back of the circular array.

Parameter(s):
  _mtx:     pointer to thread-safe circular array
  _element: pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if _mtx is NULL;
  FULL if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_mtx_push_back(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_push_back(_mtx->buffer, _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_all
  Pushes multiple elements to the back of the circular array.
Atomic operation - either all elements are pushed or none.

Parameter(s):
  _mtx:      pointer to thread-safe circular array
  _elements: pointer to elements to add
  _count:    number of elements to add
Return:
  D_CONTAINER_STATUS_OK if all elements were added successfully; NULL_ARGUMENT
  if _mtx is NULL, or _elements is NULL with a nonzero _count; FULL if there
  is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_mtx_push_all(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_push_all(_mtx->buffer, _elements, _count);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_all_front
  Pushes multiple elements to the front of the circular array.
Atomic operation - either all elements are pushed or none.
Elements are added in order, so first element becomes the new front.

Parameter(s):
  _mtx:      pointer to thread-safe circular array
  _elements: pointer to elements to add
  _count:    number of elements to add
Return:
  D_CONTAINER_STATUS_OK if all elements were added successfully; NULL_ARGUMENT
  if _mtx is NULL, or _elements is NULL with a nonzero _count; FULL if there
  is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_mtx_push_all_front(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_push_all_front(_mtx->buffer, _elements, _count);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_pop_to
  Removes the front element and copies it to the output buffer.
Alias for d_circular_array_mtx_pop_front_to.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _out_value: pointer to buffer to receive the element
Return:
  D_CONTAINER_STATUS_OK if element was removed and copied; NULL_ARGUMENT if a
  required pointer is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_mtx_pop_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    return d_circular_array_mtx_pop_front_to(_mtx, _out_value);
}

/*
d_circular_array_mtx_pop_front_to
  Removes the front element and copies it to the output buffer.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _out_value: pointer to buffer to receive the element
Return:
  D_CONTAINER_STATUS_OK if element was removed and copied; NULL_ARGUMENT if
  _mtx is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_mtx_pop_front_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_pop_front_to(_mtx->buffer, _out_value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_pop_back_to
  Removes the back element and copies it to the output buffer.

Parameter(s):
  _mtx:       pointer to thread-safe circular array
  _out_value: pointer to buffer to receive the element
Return:
  D_CONTAINER_STATUS_OK if element was removed and copied; NULL_ARGUMENT if
  _mtx is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_mtx_pop_back_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_pop_back_to(_mtx->buffer, _out_value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


// =============================================================================
// modification functions - overwriting operations
// =============================================================================

/*
d_circular_array_mtx_push_overwrite
  Pushes an element to the back, overwriting the oldest if full.

Parameter(s):
  _mtx:     pointer to thread-safe circular array
  _element: pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; OVERWRITTEN when the oldest
  element was dropped to make room; NULL_ARGUMENT if _mtx is NULL.
*/
dj_container_status_t d_circular_array_mtx_push_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_push_overwrite(_mtx->buffer, _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_front_overwrite
  Pushes an element to the front, overwriting the newest if full.

Parameter(s):
  _mtx:     pointer to thread-safe circular array
  _element: pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; OVERWRITTEN when the oldest
  element was dropped to make room; NULL_ARGUMENT if _mtx is NULL.
*/
dj_container_status_t d_circular_array_mtx_push_front_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_push_front_overwrite(_mtx->buffer, _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_all_overwrite
  Pushes multiple elements, overwriting oldest elements if necessary.

Parameter(s):
  _mtx:      pointer to thread-safe circular array
  _elements: pointer to elements to add
  _count:    number of elements to add
Return:
  D_CONTAINER_STATUS_OK if elements were added; OVERWRITTEN when the oldest
  element was dropped to make room; NULL_ARGUMENT if _mtx is NULL, or
  _elements is NULL with a nonzero _count.
*/
dj_container_status_t d_circular_array_mtx_push_all_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_push_all_overwrite(_mtx->buffer,
                                                  _elements,
                                                  _count);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


// =============================================================================
// modification functions - bulk operations
// =============================================================================

/*
d_circular_array_mtx_clear
  Resets the circular array to empty state without deallocating memory.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_CONTAINER_STATUS_OK if cleared successfully; NULL_ARGUMENT if _mtx is
  NULL.
*/
dj_container_status_t d_circular_array_mtx_clear(
    struct dj_circular_array_mtx* _mtx
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_clear(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_fill
  Fills all capacity with the specified value.

Parameter(s):
  _mtx:        pointer to thread-safe circular array
  _fill_value: pointer to value to fill with
Return:
  D_CONTAINER_STATUS_OK if filled successfully; NULL_ARGUMENT if _mtx is
  NULL.
*/
dj_container_status_t d_circular_array_mtx_fill(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _fill_value
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_fill(_mtx->buffer, _fill_value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_rotate_left
  Rotates elements left by the specified amount.

Parameter(s):
  _mtx:    pointer to thread-safe circular array
  _amount: number of positions to rotate
Return:
  D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if _mtx is
  NULL.
*/
dj_container_status_t d_circular_array_mtx_rotate_left(
    struct dj_circular_array_mtx* _mtx,
    size_t                        _amount
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_rotate_left(_mtx->buffer, _amount);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_rotate_right
  Rotates elements right by the specified amount.

Parameter(s):
  _mtx:    pointer to thread-safe circular array
  _amount: number of positions to rotate
Return:
  D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if _mtx is
  NULL.
*/
dj_container_status_t d_circular_array_mtx_rotate_right(
    struct dj_circular_array_mtx* _mtx,
    size_t                        _amount
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_rotate_right(_mtx->buffer, _amount);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_reverse
  Reverses the order of elements in the circular array.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_CONTAINER_STATUS_OK if reversed successfully; NULL_ARGUMENT if _mtx is
  NULL; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_circular_array_mtx_reverse(
    struct dj_circular_array_mtx* _mtx
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_reverse(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_swap
  Swaps two elements at the specified indices.

Parameter(s):
  _mtx:     pointer to thread-safe circular array
  _index_a: first index (supports negative indexing)
  _index_b: second index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if swapped successfully; NULL_ARGUMENT if _mtx is
  NULL; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_circular_array_mtx_swap(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index_a,
    dj_index                      _index_b
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_swap(_mtx->buffer, _index_a, _index_b);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


// =============================================================================
// query functions
// =============================================================================

/*
d_circular_array_mtx_is_empty
  Checks if the circular array contains no elements.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_CONTAINER_STATUS_OK if empty; NO if not; NULL_ARGUMENT if _mtx is NULL.
*/
dj_container_status_t d_circular_array_mtx_is_empty(
    struct dj_circular_array_mtx* _mtx
)
{
    dj_container_status_t status;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_is_empty(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_is_full
  Checks if the circular array has reached capacity.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_CONTAINER_STATUS_OK if full; NO if not; NULL_ARGUMENT if _mtx is NULL.
*/
dj_container_status_t d_circular_array_mtx_is_full(
    struct dj_circular_array_mtx* _mtx
)
{
    dj_container_status_t status;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_is_full(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_count
  Returns the number of elements in the circular array.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  Number of elements, or 0 if NULL
*/
size_t d_circular_array_mtx_count(
    struct dj_circular_array_mtx* _mtx
)
{
    size_t result;

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_count(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_capacity
  Returns the capacity of the circular array.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  Capacity, or 0 if NULL
*/
size_t d_circular_array_mtx_capacity(
    struct dj_circular_array_mtx* _mtx
)
{
    size_t result;

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_capacity(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_available_space
  Returns the number of available slots in the circular array.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  Available slots, or 0 if NULL
*/
size_t d_circular_array_mtx_available_space(
    struct dj_circular_array_mtx* _mtx
)
{
    size_t result;

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_available_space(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_element_size
  Returns the element size of the circular array.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  Element size in bytes, or 0 if NULL
*/
size_t d_circular_array_mtx_element_size(
    struct dj_circular_array_mtx* _mtx
)
{
    size_t result;

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_element_size(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


// =============================================================================
// search functions
// =============================================================================

/*
d_circular_array_mtx_contains
  Checks if the circular array contains the specified value.

Parameter(s):
  _mtx:        pointer to thread-safe circular array
  _value:      pointer to value to search for
  _comparator: comparison function
Return:
  D_CONTAINER_STATUS_OK if value is found; NO if not; NULL_ARGUMENT if _mtx
  is NULL.
*/
dj_container_status_t d_circular_array_mtx_contains(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator
)
{
    dj_container_status_t status;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_contains(_mtx->buffer, _value, _comparator);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_find
  Finds the first occurrence of the specified value.

Parameter(s):
  _mtx:        pointer to thread-safe circular array
  _value:      pointer to value to search for
  _comparator: comparison function
  _out:        receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _mtx or _out is NULL. On a failure or NO, *_out
  is 0.
*/
dj_container_status_t d_circular_array_mtx_find(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator,
    size_t*                       _out
)
{
    dj_container_status_t status;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_find(_mtx->buffer, _value, _comparator, _out);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_find_last
  Finds the last occurrence of the specified value.

Parameter(s):
  _mtx:        pointer to thread-safe circular array
  _value:      pointer to value to search for
  _comparator: comparison function
  _out:        receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence; NO if
  not found; NULL_ARGUMENT if _mtx or _out is NULL. On a failure or NO, *_out
  is 0.
*/
dj_container_status_t d_circular_array_mtx_find_last(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator,
    size_t*                       _out
)
{
    dj_container_status_t status;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_find_last(_mtx->buffer, _value, _comparator, _out);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_count_value
  Counts occurrences of the specified value.

Parameter(s):
  _mtx:        pointer to thread-safe circular array
  _value:      pointer to value to count
  _comparator: comparison function
Return:
  Number of occurrences, or 0 if not found or parameters invalid
*/
size_t d_circular_array_mtx_count_value(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator
)
{
    size_t result;

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_count_value(_mtx->buffer, _value, _comparator);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


// =============================================================================
// conversion functions
// =============================================================================

/*
d_circular_array_mtx_to_linear_array
  Creates a new linear array containing copies of all elements.

Parameter(s):
  _mtx: pointer to thread-safe circular array
  _out: receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to newly allocated array, or
  NULL for an empty ring; NULL_ARGUMENT if _mtx or _out is NULL; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
  On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_mtx_to_linear_array(
    struct dj_circular_array_mtx* _mtx,
    void**                        _out
)
{
    dj_container_status_t status;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    status = d_circular_array_to_linear_array(_mtx->buffer, _out);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_copy_to
  Copies elements to an existing buffer.

Parameter(s):
  _mtx:           pointer to thread-safe circular array
  _destination:   pointer to destination buffer
  _dest_capacity: capacity of destination in elements
Return:
  D_CONTAINER_STATUS_OK if copied successfully; NULL_ARGUMENT if _mtx is
  NULL; INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_circular_array_mtx_copy_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _destination,
    size_t                        _dest_capacity
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_copy_to(_mtx->buffer,
                                       _destination,
                                       _dest_capacity);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


// =============================================================================
// iteration helpers
// =============================================================================

/*
d_circular_array_mtx_foreach
  Applies a function to each element in order (front to back).
Note: the callback executes while the mutex is held. The callback must not
call any dj_circular_array_mtx functions on the same instance, as this will
deadlock.

Parameter(s):
  _mtx:      pointer to thread-safe circular array
  _apply_fn: function to apply to each element
Return:
  none.
*/
void d_circular_array_mtx_foreach(
    struct dj_circular_array_mtx* _mtx,
    fn_apply                      _apply_fn
)
{
    if (!_mtx)
    {
        return;
    }

    d_mutex_lock(&_mtx->mutex);

    d_circular_array_foreach(_mtx->buffer, _apply_fn);

    d_mutex_unlock(&_mtx->mutex);

    return;
}

/*
d_circular_array_mtx_foreach_reverse
  Applies a function to each element in reverse order (back to front).
Note: the callback executes while the mutex is held. The callback must not
call any dj_circular_array_mtx functions on the same instance, as this will
deadlock.

Parameter(s):
  _mtx:      pointer to thread-safe circular array
  _apply_fn: function to apply to each element
Return:
  none.
*/
void d_circular_array_mtx_foreach_reverse(
    struct dj_circular_array_mtx* _mtx,
    fn_apply                      _apply_fn
)
{
    if (!_mtx)
    {
        return;
    }

    d_mutex_lock(&_mtx->mutex);

    d_circular_array_foreach_reverse(_mtx->buffer, _apply_fn);

    d_mutex_unlock(&_mtx->mutex);

    return;
}


// =============================================================================
// utility functions
// =============================================================================

/*
d_circular_array_mtx_sort
  Sorts the elements using the provided comparator.
Note: this linearizes the buffer as a side effect.

Parameter(s):
  _mtx:        pointer to thread-safe circular array
  _comparator: comparison function
Return:
  none.
*/
void d_circular_array_mtx_sort(
    struct dj_circular_array_mtx* _mtx,
    fn_comparator                 _comparator
)
{
    if (!_mtx)
    {
        return;
    }

    d_mutex_lock(&_mtx->mutex);

    d_circular_array_sort(_mtx->buffer, _comparator);

    d_mutex_unlock(&_mtx->mutex);

    return;
}

/*
d_circular_array_mtx_linearize
  Rearranges internal storage so head is at index 0.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_CONTAINER_STATUS_OK if linearized successfully; NULL_ARGUMENT if _mtx is
  NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit.
*/
dj_container_status_t d_circular_array_mtx_linearize(
    struct dj_circular_array_mtx* _mtx
)
{
    dj_container_status_t result;

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    result = d_circular_array_linearize(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


// =============================================================================
// locking functions
// =============================================================================

/*
d_circular_array_mtx_lock
  Manually acquires the mutex. Use for compound operations that require
multiple accesses to remain atomic. Must be paired with a corresponding
call to d_circular_array_mtx_unlock.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_MUTEX_SUCCESS on success, or a negative error code on failure
*/
int d_circular_array_mtx_lock(
    struct dj_circular_array_mtx* _mtx
)
{
    if (!_mtx)
    {
        return D_MUTEX_ERROR;
    }

    return d_mutex_lock(&_mtx->mutex);
}

/*
d_circular_array_mtx_trylock
  Attempts to acquire the mutex without blocking.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_MUTEX_SUCCESS if the lock was acquired, D_MUTEX_BUSY if the lock is
  already held by another thread, or D_MUTEX_ERROR on failure
*/
int d_circular_array_mtx_trylock(
    struct dj_circular_array_mtx* _mtx
)
{
    if (!_mtx)
    {
        return D_MUTEX_ERROR;
    }

    return d_mutex_trylock(&_mtx->mutex);
}

/*
d_circular_array_mtx_unlock
  Releases the mutex previously acquired by d_circular_array_mtx_lock or
d_circular_array_mtx_trylock.

Parameter(s):
  _mtx: pointer to thread-safe circular array
Return:
  D_MUTEX_SUCCESS on success, or a negative error code on failure
*/
int d_circular_array_mtx_unlock(
    struct dj_circular_array_mtx* _mtx
)
{
    if (!_mtx)
    {
        return D_MUTEX_ERROR;
    }

    return d_mutex_unlock(&_mtx->mutex);
}


// =============================================================================
// memory management
// =============================================================================

/*
d_circular_array_mtx_free
  Deallocates all memory associated with the thread-safe circular array,
including the mutex and the underlying buffer.

Parameter(s):
  _mtx: pointer to thread-safe circular array to free. May be NULL.
Return:
  none.
*/
void d_circular_array_mtx_free(
    struct dj_circular_array_mtx* _mtx
)
{
    if (_mtx)
    {
        d_mutex_destroy(&_mtx->mutex);

        if (_mtx->buffer)
        {
            d_circular_array_free(_mtx->buffer);
        }

        free(_mtx);
    }

    return;
}

/*
d_circular_array_mtx_free_deep
  Deallocates the thread-safe circular array using a custom function to free
each element, then destroys the mutex and wrapper.

Parameter(s):
  _mtx:     pointer to thread-safe circular array to free. May be NULL.
  _free_fn: function to call for each element. May be NULL.
Return:
  none.
*/
void d_circular_array_mtx_free_deep(
    struct dj_circular_array_mtx* _mtx,
    fn_free                       _free_fn
)
{
    if (_mtx)
    {
        d_mutex_destroy(&_mtx->mutex);

        if (_mtx->buffer)
        {
            d_circular_array_free_deep(_mtx->buffer, _free_fn);
        }

        free(_mtx);
    }

    return;
}
