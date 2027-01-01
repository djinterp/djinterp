/*******************************************************************************
* djinterp [container]                                      circular_array_mtx.c
*
*   The thread-safe circular array circular_array_mtx.h declares: each
* function takes the dj_circular_array_mtx's mutex (sync/dmutex.h), calls the
* matching dj_circular_array function and releases the mutex; lock, trylock
* and unlock let a caller hold it across several calls.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/array/circular_array_mtx.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.08
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/circular_array_mtx.h"  // corresponding header
// std
#include <stdarg.h>  // va_list, va_arg, va_start, va_end
#include <stdlib.h>  // malloc, free
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"         // d_ckd_mul
#include "../container_internal.h"  // d_internal_container_put_int
#include "../../../../../inc/djinterp/c/memory/dmemory.h"  // d_memcpy, d_memset


//==============================================================================
// 1.  INTERNAL HELPER FUNCTIONS
//==============================================================================

/**
 * @brief Wraps a circular array in a new thread-safe container with its own
 *        mutex. Ownership of _buffer passes to the wrapper; on failure this
 *        function frees it.
 *
 * @param[in,out] _buffer  the circular array to wrap; must not be NULL.
 * @param[out]    _out     receives the wrapper; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the wrapper; NULL_ARGUMENT if
 *         _buffer or _out is NULL; NO_MEMORY if the wrapper cannot be
 *         allocated; LOCK if its mutex cannot be initialized. On a failure,
 *         *_out is NULL.
 */
D_STATIC
dj_container_status_t
d_internal_circular_array_mtx_wrap(
    struct dj_circular_array*      _buffer,
    struct dj_circular_array_mtx** _out
)
{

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

    struct dj_circular_array_mtx* result =
        malloc(sizeof(struct dj_circular_array_mtx));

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


//==============================================================================
// 2.  CONSTRUCTOR FUNCTIONS
//==============================================================================

/*
d_circular_array_mtx_new
  Creates and initializes a new thread-safe empty circular array with memory
allocated for the specified capacity and element size.
*/
dj_container_status_t
d_circular_array_mtx_new(
    size_t                         _capacity,
    size_t                         _element_size,
    struct dj_circular_array_mtx** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    struct dj_circular_array* buffer = NULL;

    dj_container_status_t status = d_circular_array_new(_capacity,
                                                        _element_size,
                                                        &buffer);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_circular_array_mtx_wrap(buffer,
                                              _out);
}

/*
d_circular_array_mtx_new_default_capacity
  Creates a new thread-safe circular array with the default capacity.
*/
dj_container_status_t
d_circular_array_mtx_new_default_capacity(
    size_t                         _element_size,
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
*/
dj_container_status_t
d_circular_array_mtx_new_from_arr(
    size_t                         _capacity,
    size_t                         _element_size,
    const void*                    _source,
    size_t                         _source_count,
    struct dj_circular_array_mtx** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    struct dj_circular_array* buffer = NULL;

    dj_container_status_t status = d_circular_array_new_from_arr(_capacity,
                                                                 _element_size,
                                                                 _source,
                                                                 _source_count,
                                                                 &buffer);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_circular_array_mtx_wrap(buffer,
                                              _out);
}

/**
 * @brief Reads _count elements from a variadic list into _dest, each as
 *        d_circular_array_mtx_new_from_args takes it.
 *
 * @note An element no wider than an int is passed as an int, one no wider
 *       than a pointer as a pointer, and a wider one as a pointer to its
 *       value; a NULL pointer there gives a zeroed element.
 *
 * @param[out]    _dest          receives the elements; room for _count.
 * @param[in]     _count         the number of elements to read.
 * @param[in]     _element_size  the size of each element, in bytes.
 * @param[in,out] _args          the variadic list, after va_start.
 */
static
void
d_internal_circular_array_mtx_read_args(
    char*    _dest,
    size_t   _count,
    size_t   _element_size,
    va_list* _args
)
{
    for (size_t i = 0; i < _count; i++)
    {
        if (_element_size <= sizeof(int))
        {
            int value = va_arg(*_args,
                               int);

            d_internal_container_put_int(_dest + (i * _element_size),
                                         value,
                                         _element_size);
        }
        else if (_element_size <= sizeof(void*))
        {
            void* value = va_arg(*_args,
                                 void*);

            d_memcpy(_dest + (i * _element_size),
                     &value,
                     _element_size);
        }
        else
        {
            void* value_ptr = va_arg(*_args,
                                     void*);

            if (value_ptr)
            {
                d_memcpy(_dest + (i * _element_size),
                         value_ptr,
                         _element_size);
            }
            else
            {
                d_memset(_dest + (i * _element_size),
                         0,
                         _element_size);
            }
        }
    }

    return;
}

/*
d_circular_array_mtx_new_from_args
  Creates a new thread-safe circular array from variadic arguments. Note:
collects variadic arguments into a temporary array, then delegates to
d_circular_array_new_from_arr. For element types larger than sizeof(void*), each
variadic argument should be a pointer to the element data.
*/
dj_container_status_t
d_circular_array_mtx_new_from_args(
    size_t                         _capacity,
    size_t                         _element_size,
    size_t                         _arg_count,
    struct dj_circular_array_mtx** _out,
    ...
)
{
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

    size_t elements_to_copy = (_arg_count < _capacity) ? _arg_count : _capacity;

    dj_container_status_t     status = {0};
    struct dj_circular_array* buffer = NULL;

    if (elements_to_copy == 0)
    {
        status = d_circular_array_new(_capacity,
                                      _element_size,
                                      &buffer);

        if (d_container_failed(status))
        {
            return status;
        }

        return d_internal_circular_array_mtx_wrap(buffer,
                                                  _out);
    }

    size_t bytes = 0;

    // a size that wraps would write past a short allocation
    if (d_ckd_mul(&bytes,
                  elements_to_copy,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate temporary linear array for collecting variadic arguments
    void* temp_arr = malloc(bytes);

    // ensure that memory allocation was successful
    if (!temp_arr)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    va_list args;

    va_start(args,
             _out);

    d_internal_circular_array_mtx_read_args((char*)temp_arr,
                                            elements_to_copy,
                                            _element_size,
                                            &args);

    va_end(args);

    // delegate to new_from_arr for the inner buffer
    status = d_circular_array_new_from_arr(_capacity,
                                           _element_size,
                                           temp_arr,
                                           elements_to_copy,
                                           &buffer);

    free(temp_arr);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_circular_array_mtx_wrap(buffer,
                                              _out);
}

/*
d_circular_array_mtx_new_copy
  Creates a complete thread-safe copy of an existing dj_circular_array_mtx.
Note: acquires the source mutex for the duration of the copy.
*/
dj_container_status_t
d_circular_array_mtx_new_copy(
    const struct dj_circular_array_mtx* _other,
    struct dj_circular_array_mtx**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_circular_array_mtx* mtx = (struct dj_circular_array_mtx*)_other;

    d_mutex_lock(&mtx->mutex);

    struct dj_circular_array* buffer = NULL;

    dj_container_status_t status = d_circular_array_new_copy(_other->buffer,
                                                             &buffer);

    d_mutex_unlock(&mtx->mutex);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_circular_array_mtx_wrap(buffer,
                                              _out);
}

/*
d_circular_array_mtx_new_copy_resized
  Creates a thread-safe copy of an existing dj_circular_array_mtx with a
different capacity. Acquires the source mutex for the duration of the copy.
*/
dj_container_status_t
d_circular_array_mtx_new_copy_resized(
    const struct dj_circular_array_mtx* _other,
    size_t                              _new_capacity,
    struct dj_circular_array_mtx**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_circular_array_mtx* mt = (struct dj_circular_array_mtx*)_other;

    d_mutex_lock(&mt->mutex);

    struct dj_circular_array* buffer = NULL;

    dj_container_status_t status =
        d_circular_array_new_copy_resized(_other->buffer,
                                          _new_capacity,
                                          &buffer);

    d_mutex_unlock(&mt->mutex);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_circular_array_mtx_wrap(buffer,
                                              _out);
}

/*
d_circular_array_mtx_new_fill
  Creates a new thread-safe circular array filled with a specified value.
*/
dj_container_status_t
d_circular_array_mtx_new_fill(
    size_t                         _capacity,
    size_t                         _element_size,
    const void*                    _fill_value,
    struct dj_circular_array_mtx** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    struct dj_circular_array* buffer = NULL;

    dj_container_status_t status = d_circular_array_new_fill(_capacity,
                                                             _element_size,
                                                             _fill_value,
                                                             &buffer);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_circular_array_mtx_wrap(buffer,
                                              _out);
}


//==============================================================================
// 3.  ELEMENT ACCESS FUNCTIONS
//==============================================================================

/*
d_circular_array_mtx_get
  Copies the element at the specified logical index into the output buffer.
*/
dj_container_status_t
d_circular_array_mtx_get(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index,
    void*                         _out_value
)
{
    if ( (!_mtx) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    void* elem = NULL;

    dj_container_status_t status = d_circular_array_get(_mtx->buffer,
                                                        _index,
                                                        &elem);

    if (d_container_failed(status))
    {
        d_mutex_unlock(&_mtx->mutex);

        return status;
    }

    d_memcpy(_out_value,
             elem,
             _mtx->buffer->element_size);

    d_mutex_unlock(&_mtx->mutex);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_mtx_set
  Sets the value at the specified logical index.
*/
dj_container_status_t
d_circular_array_mtx_set(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index,
    const void*                   _value
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_set(_mtx->buffer,
                                                        _index,
                                                        _value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_front
  Copies the front (oldest) element into the output buffer.
*/
dj_container_status_t
d_circular_array_mtx_front(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    if ( (!_mtx) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    void* elem = NULL;

    dj_container_status_t status = d_circular_array_front(_mtx->buffer,
                                                          &elem);

    if (d_container_failed(status))
    {
        d_mutex_unlock(&_mtx->mutex);

        return status;
    }

    d_memcpy(_out_value,
             elem,
             _mtx->buffer->element_size);

    d_mutex_unlock(&_mtx->mutex);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_mtx_back
  Copies the back (newest) element into the output buffer.
*/
dj_container_status_t
d_circular_array_mtx_back(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    if ( (!_mtx) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    void* elem = NULL;

    dj_container_status_t status = d_circular_array_back(_mtx->buffer,
                                                         &elem);

    if (d_container_failed(status))
    {
        d_mutex_unlock(&_mtx->mutex);

        return status;
    }

    d_memcpy(_out_value,
             elem,
             _mtx->buffer->element_size);

    d_mutex_unlock(&_mtx->mutex);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_mtx_peek
  Copies the front element into the output buffer without removing it. Alias for
d_circular_array_mtx_front.
*/
dj_container_status_t
d_circular_array_mtx_peek(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    return d_circular_array_mtx_front(_mtx,
                                      _out_value);
}

/*
d_circular_array_mtx_peek_back
  Copies the back element into the output buffer without removing it. Alias for
d_circular_array_mtx_back.
*/
dj_container_status_t
d_circular_array_mtx_peek_back(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    return d_circular_array_mtx_back(_mtx,
                                     _out_value);
}


//==============================================================================
// 4.  MODIFICATION FUNCTIONS - PUSH/POP OPERATIONS
//==============================================================================

/*
d_circular_array_mtx_push
  Adds an element to the back of the circular array. Alias for
d_circular_array_mtx_push_back.
*/
dj_container_status_t
d_circular_array_mtx_push(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{
    return d_circular_array_mtx_push_back(_mtx,
                                          _element);
}

/*
d_circular_array_mtx_push_front
  Adds an element to the front of the circular array.
*/
dj_container_status_t
d_circular_array_mtx_push_front(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_push_front(_mtx->buffer,
                                                               _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_back
  Adds an element to the back of the circular array.
*/
dj_container_status_t
d_circular_array_mtx_push_back(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_push_back(_mtx->buffer,
                                                              _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_all
  Pushes multiple elements to the back of the circular array. Atomic operation -
either all elements are pushed or none.
*/
dj_container_status_t
d_circular_array_mtx_push_all(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_push_all(_mtx->buffer,
                                                             _elements,
                                                             _count);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_all_front
  Pushes multiple elements to the front of the circular array. Atomic operation
- either all elements are pushed or none. Elements are added in order, so first
element becomes the new front.
*/
dj_container_status_t
d_circular_array_mtx_push_all_front(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_push_all_front(_mtx->buffer,
                                                                   _elements,
                                                                   _count);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_pop_to
  Removes the front element and copies it to the output buffer. Alias for
d_circular_array_mtx_pop_front_to.
*/
dj_container_status_t
d_circular_array_mtx_pop_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{
    return d_circular_array_mtx_pop_front_to(_mtx,
                                             _out_value);
}

/*
d_circular_array_mtx_pop_front_to
  Removes the front element and copies it to the output buffer.
*/
dj_container_status_t
d_circular_array_mtx_pop_front_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_pop_front_to(_mtx->buffer,
                                                                 _out_value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_pop_back_to
  Removes the back element and copies it to the output buffer.
*/
dj_container_status_t
d_circular_array_mtx_pop_back_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _out_value
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_pop_back_to(_mtx->buffer,
                                                                _out_value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


//==============================================================================
// 5.  MODIFICATION FUNCTIONS - OVERWRITING OPERATIONS
//==============================================================================

/*
d_circular_array_mtx_push_overwrite
  Pushes an element to the back, overwriting the oldest if full.
*/
dj_container_status_t
d_circular_array_mtx_push_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_push_overwrite(_mtx->buffer,
                                                                   _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_front_overwrite
  Pushes an element to the front, overwriting the newest if full.
*/
dj_container_status_t
d_circular_array_mtx_push_front_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _element
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result =
        d_circular_array_push_front_overwrite(_mtx->buffer,
                                              _element);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_push_all_overwrite
  Pushes multiple elements, overwriting oldest elements if necessary.
*/
dj_container_status_t
d_circular_array_mtx_push_all_overwrite(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _elements,
    size_t                        _count
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result =
        d_circular_array_push_all_overwrite(_mtx->buffer,
                                            _elements,
                                            _count);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


//==============================================================================
// 6.  MODIFICATION FUNCTIONS - BULK OPERATIONS
//==============================================================================

/*
d_circular_array_mtx_clear
  Resets the circular array to empty state without deallocating memory.
*/
dj_container_status_t
d_circular_array_mtx_clear(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_clear(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_fill
  Fills all capacity with the specified value.
*/
dj_container_status_t
d_circular_array_mtx_fill(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _fill_value
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_fill(_mtx->buffer,
                                                         _fill_value);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_rotate_left
  Rotates elements left by the specified amount.
*/
dj_container_status_t
d_circular_array_mtx_rotate_left(
    struct dj_circular_array_mtx* _mtx,
    size_t                        _amount
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_rotate_left(_mtx->buffer,
                                                                _amount);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_rotate_right
  Rotates elements right by the specified amount.
*/
dj_container_status_t
d_circular_array_mtx_rotate_right(
    struct dj_circular_array_mtx* _mtx,
    size_t                        _amount
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_rotate_right(_mtx->buffer,
                                                                 _amount);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_reverse
  Reverses the order of elements in the circular array.
*/
dj_container_status_t
d_circular_array_mtx_reverse(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_reverse(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_swap
  Swaps two elements at the specified indices.
*/
dj_container_status_t
d_circular_array_mtx_swap(
    struct dj_circular_array_mtx* _mtx,
    dj_index                      _index_a,
    dj_index                      _index_b
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_swap(_mtx->buffer,
                                                         _index_a,
                                                         _index_b);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


//==============================================================================
// 7.  QUERY FUNCTIONS
//==============================================================================

/*
d_circular_array_mtx_is_empty
  Checks if the circular array contains no elements.
*/
dj_container_status_t
d_circular_array_mtx_is_empty(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t status = d_circular_array_is_empty(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_is_full
  Checks if the circular array has reached capacity.
*/
dj_container_status_t
d_circular_array_mtx_is_full(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t status = d_circular_array_is_full(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_count
  Returns the number of elements in the circular array.
*/
size_t
d_circular_array_mtx_count(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    size_t result = d_circular_array_count(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_capacity
  Returns the capacity of the circular array.
*/
size_t
d_circular_array_mtx_capacity(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    size_t result = d_circular_array_capacity(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_available_space
  Returns the number of available slots in the circular array.
*/
size_t
d_circular_array_mtx_available_space(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    size_t result = d_circular_array_available_space(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}

/*
d_circular_array_mtx_element_size
  Returns the element size of the circular array.
*/
size_t
d_circular_array_mtx_element_size(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    size_t result = d_circular_array_element_size(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


//==============================================================================
// 8.  SEARCH FUNCTIONS
//==============================================================================

/*
d_circular_array_mtx_contains
  Checks if the circular array contains the specified value.
*/
dj_container_status_t
d_circular_array_mtx_contains(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t status = d_circular_array_contains(_mtx->buffer,
                                                             _value,
                                                             _comparator);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_find
  Finds the first occurrence of the specified value.
*/
dj_container_status_t
d_circular_array_mtx_find(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator,
    size_t*                       _out
)
{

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

    dj_container_status_t status = d_circular_array_find(_mtx->buffer,
                                                         _value,
                                                         _comparator,
                                                         _out);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_find_last
  Finds the last occurrence of the specified value.
*/
dj_container_status_t
d_circular_array_mtx_find_last(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator,
    size_t*                       _out
)
{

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

    dj_container_status_t status = d_circular_array_find_last(_mtx->buffer,
                                                              _value,
                                                              _comparator,
                                                              _out);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_count_value
  Counts occurrences of the specified value.
*/
size_t
d_circular_array_mtx_count_value(
    struct dj_circular_array_mtx* _mtx,
    const void*                   _value,
    fn_comparator                 _comparator
)
{

    if (!_mtx)
    {
        return 0;
    }

    d_mutex_lock(&_mtx->mutex);

    size_t result = d_circular_array_count_value(_mtx->buffer,
                                                 _value,
                                                 _comparator);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


//==============================================================================
// 9.  CONVERSION FUNCTIONS
//==============================================================================

/*
d_circular_array_mtx_to_linear_array
  Creates a new linear array containing copies of all elements.
*/
dj_container_status_t
d_circular_array_mtx_to_linear_array(
    struct dj_circular_array_mtx* _mtx,
    void**                        _out
)
{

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

    dj_container_status_t status =
        d_circular_array_to_linear_array(_mtx->buffer,
                                         _out);

    d_mutex_unlock(&_mtx->mutex);

    return status;
}

/*
d_circular_array_mtx_copy_to
  Copies elements to an existing buffer.
*/
dj_container_status_t
d_circular_array_mtx_copy_to(
    struct dj_circular_array_mtx* _mtx,
    void*                         _destination,
    size_t                        _dest_capacity
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_copy_to(_mtx->buffer,
                                                            _destination,
                                                            _dest_capacity);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


//==============================================================================
// 10. ITERATION HELPERS
//==============================================================================

/*
d_circular_array_mtx_foreach
  Applies a function to each element in order (front to back). Note: the
callback executes while the mutex is held. The callback must not call any
dj_circular_array_mtx functions on the same instance, as this will deadlock.
*/
void
d_circular_array_mtx_foreach(
    struct dj_circular_array_mtx* _mtx,
    fn_apply                      _apply_fn
)
{
    if (!_mtx)
    {
        return;
    }

    d_mutex_lock(&_mtx->mutex);

    d_circular_array_foreach(_mtx->buffer,
                             _apply_fn);

    d_mutex_unlock(&_mtx->mutex);

    return;
}

/*
d_circular_array_mtx_foreach_reverse
  Applies a function to each element in reverse order (back to front). Note: the
callback executes while the mutex is held. The callback must not call any
dj_circular_array_mtx functions on the same instance, as this will deadlock.
*/
void
d_circular_array_mtx_foreach_reverse(
    struct dj_circular_array_mtx* _mtx,
    fn_apply                      _apply_fn
)
{
    if (!_mtx)
    {
        return;
    }

    d_mutex_lock(&_mtx->mutex);

    d_circular_array_foreach_reverse(_mtx->buffer,
                                     _apply_fn);

    d_mutex_unlock(&_mtx->mutex);

    return;
}


//==============================================================================
// 11. UTILITY FUNCTIONS
//==============================================================================

/*
d_circular_array_mtx_sort
  Sorts the elements using the provided comparator. Note: this linearizes the
buffer as a side effect.
*/
void
d_circular_array_mtx_sort(
    struct dj_circular_array_mtx* _mtx,
    fn_comparator                 _comparator
)
{
    if (!_mtx)
    {
        return;
    }

    d_mutex_lock(&_mtx->mutex);

    d_circular_array_sort(_mtx->buffer,
                          _comparator);

    d_mutex_unlock(&_mtx->mutex);

    return;
}

/*
d_circular_array_mtx_linearize
  Rearranges internal storage so head is at index 0.
*/
dj_container_status_t
d_circular_array_mtx_linearize(
    struct dj_circular_array_mtx* _mtx
)
{

    if (!_mtx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_mutex_lock(&_mtx->mutex);

    dj_container_status_t result = d_circular_array_linearize(_mtx->buffer);

    d_mutex_unlock(&_mtx->mutex);

    return result;
}


//==============================================================================
// 12. LOCKING FUNCTIONS
//==============================================================================

/*
d_circular_array_mtx_lock
  Manually acquires the mutex. Use for compound operations that require multiple
accesses to remain atomic. Must be paired with a corresponding call to
d_circular_array_mtx_unlock.
*/
int
d_circular_array_mtx_lock(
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
*/
int
d_circular_array_mtx_trylock(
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
*/
int
d_circular_array_mtx_unlock(
    struct dj_circular_array_mtx* _mtx
)
{
    if (!_mtx)
    {
        return D_MUTEX_ERROR;
    }

    return d_mutex_unlock(&_mtx->mutex);
}


//==============================================================================
// 13. MEMORY MANAGEMENT
//==============================================================================

/*
d_circular_array_mtx_free
  Deallocates all memory associated with the thread-safe circular array,
including the mutex and the underlying buffer.
*/
void
d_circular_array_mtx_free(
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
*/
void
d_circular_array_mtx_free_deep(
    struct dj_circular_array_mtx* _mtx,
    fn_free                       _free_fn
)
{
    if (_mtx)
    {
        d_mutex_destroy(&_mtx->mutex);

        if (_mtx->buffer)
        {
            d_circular_array_free_deep(_mtx->buffer,
                                       _free_fn);
        }

        free(_mtx);
    }

    return;
}
