/*******************************************************************************
* djinterp [container]                                          circular_array.c
*
*   Implementation of the circular array (ring buffer) data structure.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/array/circular_array.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.08
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/circular_array.h"  // corresponding header
// std
#include <stdarg.h>  // va_list, va_start, va_arg, va_end
#include <stdlib.h>  // malloc, calloc, free, qsort
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"         // d_ckd_mul
#include "../container_internal.h"  // d_internal_container_put_int
#include "../../../../../inc/djinterp/c/memory/dmemory.h"  // d_memcpy, d_memset


//==============================================================================
// 1.  INTERNAL HELPER FUNCTIONS
//==============================================================================

/**
 * @brief Converts a logical index (0 = oldest element) to physical index in
 *        buffer.
 *
 * @param[in] _circular_array  pointer to circular array
 * @param[in] _logical_index   logical index (0-based from head)
 * @return Physical index in the elements buffer
 */
D_STATIC_INLINE
size_t
d_internal_circular_array_get_physical_index(
    const struct dj_circular_array* _circular_array,
    size_t                          _logical_index
)
{
    return (_circular_array->head + _logical_index) % _circular_array->capacity;
}


//==============================================================================
// 2.  CONSTRUCTOR FUNCTIONS
//==============================================================================

/*
d_circular_array_new
  Creates and initializes a new empty circular array with memory allocated for
the specified capacity and element size.
*/
dj_container_status_t
d_circular_array_new(
    size_t                     _capacity,
    size_t                     _element_size,
    struct dj_circular_array** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate input parameters
    if ( (_capacity == 0) ||
         (_element_size == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t bytes = 0;

    //   a total allocation size that does not fit is refused; calloc
    // checks it too, but the struct is not allocated for nothing
    if (d_ckd_mul(&bytes,
                  _capacity,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate memory for the circular array structure
    struct dj_circular_array* result = malloc(sizeof(struct dj_circular_array));

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // allocate memory for the buffer data
    result->elements = calloc(_capacity,
                              _element_size);

    if (!result->elements)
    {
        free(result);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // initialize the circular buffer fields
    result->capacity     = _capacity;
    result->element_size = _element_size;
    result->head         = 0;
    result->tail         = 0;
    result->count        = 0;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_new_default_capacity
  Creates a new circular array with the default capacity.
*/
dj_container_status_t
d_circular_array_new_default_capacity(
    size_t                     _element_size,
    struct dj_circular_array** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_new(D_CIRCULAR_ARRAY_DEFAULT_CAPACITY,
                                _element_size,
                                _out);
}

/*
d_circular_array_new_from_arr
  Creates and initializes a new circular array from an existing array. The array
will have the specified capacity and will be pre-populated with elements from
the source array up to the minimum of capacity and source count.
*/
dj_container_status_t
d_circular_array_new_from_arr(
    size_t                     _capacity,
    size_t                     _element_size,
    const void*                _source,
    size_t                     _source_count,
    struct dj_circular_array** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate input parameters
    if ( (_capacity == 0) ||
         (_element_size == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a source may be NULL only when it has no elements; from none, the
    // ring is empty
    if ( (!_source) &&
         (_source_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_circular_array* result = NULL;

    // create the buffer structure
    dj_container_status_t status = d_circular_array_new(_capacity,
                                                        _element_size,
                                                        &result);

    if (d_container_failed(status))
    {
        return status;
    }

    // determine how many elements to copy
    size_t elements_to_copy = (_source_count < _capacity)
                                  ? _source_count
                                  : _capacity;

    // copy elements from source array
    if (elements_to_copy)
    {
        d_memcpy(result->elements,
                 _source,
                 elements_to_copy * _element_size);
    }

    // update buffer state
    result->count = elements_to_copy;
    result->head  = 0;
    result->tail  = (elements_to_copy == _capacity) ? 0 : elements_to_copy;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_new_from_args
  Creates a new circular array from variadic arguments.
*/
dj_container_status_t
d_circular_array_new_from_args(
    size_t                     _capacity,
    size_t                     _element_size,
    size_t                     _arg_count,
    struct dj_circular_array** _out,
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

    struct dj_circular_array* result = NULL;

    dj_container_status_t status = d_circular_array_new(_capacity,
                                                        _element_size,
                                                        &result);

    if (d_container_failed(status))
    {
        return status;
    }

    size_t elements_to_copy = (_arg_count < _capacity) ? _arg_count : _capacity;
    char*  elem_ptr         = (char*)result->elements;

    va_list args;

    va_start(args,
             _out);

    for (size_t i = 0; i < elements_to_copy; i++)
    {
        if (_element_size <= sizeof(int))
        {
            int value = va_arg(args,
                               int);

            d_internal_container_put_int(elem_ptr + (i * _element_size),
                                         value,
                                         _element_size);
        }
        else if (_element_size <= sizeof(void*))
        {
            void* value = va_arg(args,
                                 void*);

            d_memcpy(elem_ptr + (i * _element_size),
                     &value,
                     _element_size);
        }
        else
        {
            void* value_ptr = va_arg(args,
                                     void*);

            if (value_ptr)
            {
                d_memcpy(elem_ptr + (i * _element_size),
                         value_ptr,
                         _element_size);
            }
            else
            {
                d_memset(elem_ptr + (i * _element_size),
                         0,
                         _element_size);
            }
        }
    }

    va_end(args);

    result->count = elements_to_copy;
    result->tail  = (elements_to_copy == _capacity) ? 0 : elements_to_copy;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_new_copy
  Creates a complete copy of an existing circular array.
*/
dj_container_status_t
d_circular_array_new_copy(
    const struct dj_circular_array* _other,
    struct dj_circular_array**      _out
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

    struct dj_circular_array* result = NULL;

    dj_container_status_t status = d_circular_array_new(_other->capacity,
                                                        _other->element_size,
                                                        &result);

    if (d_container_failed(status))
    {
        return status;
    }

    // if source is empty, return empty copy
    if (_other->count == 0)
    {
        *_out = result;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // copy elements maintaining logical order
    const char* src_data  = (const char*)_other->elements;
    char*       dest_data = (char*)result->elements;

    for (size_t i = 0; i < _other->count; i++)
    {
        size_t src_index = d_internal_circular_array_get_physical_index(_other,
                                                                        i);

        d_memcpy(dest_data + (i * _other->element_size),
                 src_data + (src_index * _other->element_size),
                 _other->element_size);
    }

    // update new buffer state (linearized layout)
    result->count = _other->count;
    result->head  = 0;
    result->tail  = (_other->count == _other->capacity) ? 0 : _other->count;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_new_copy_resized
  Creates a copy of an existing circular array with a different capacity.
*/
dj_container_status_t
d_circular_array_new_copy_resized(
    const struct dj_circular_array* _other,
    size_t                          _new_capacity,
    struct dj_circular_array**      _out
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

    if (_new_capacity < _other->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    struct dj_circular_array* result = NULL;

    dj_container_status_t status = d_circular_array_new(_new_capacity,
                                                        _other->element_size,
                                                        &result);

    if (d_container_failed(status))
    {
        return status;
    }

    if (_other->count == 0)
    {
        *_out = result;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    const char* src_data  = (const char*)_other->elements;
    char*       dest_data = (char*)result->elements;

    for (size_t i = 0; i < _other->count; i++)
    {
        size_t src_index = d_internal_circular_array_get_physical_index(_other,
                                                                        i);

        d_memcpy(dest_data + (i * _other->element_size),
                 src_data + (src_index * _other->element_size),
                 _other->element_size);
    }

    result->count = _other->count;
    result->head  = 0;
    result->tail  = (_other->count == _new_capacity) ? 0 : _other->count;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_new_fill
  Creates a new circular array filled with a specified value.
*/
dj_container_status_t
d_circular_array_new_fill(
    size_t                     _capacity,
    size_t                     _element_size,
    const void*                _fill_value,
    struct dj_circular_array** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (_capacity == 0) ||
         (_element_size == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_fill_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_circular_array* result = NULL;

    dj_container_status_t status = d_circular_array_new(_capacity,
                                                        _element_size,
                                                        &result);

    if (d_container_failed(status))
    {
        return status;
    }

    char* elem_ptr = (char*)result->elements;

    for (size_t i = 0; i < _capacity; i++)
    {
        d_memcpy(elem_ptr + (i * _element_size),
                 _fill_value,
                 _element_size);
    }

    result->count = _capacity;
    result->tail  = 0;  // full buffer wraps tail to 0

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 3.  ELEMENT ACCESS FUNCTIONS
//==============================================================================

/*
d_circular_array_get
  Returns a pointer to the element at the specified logical index.
*/
dj_container_status_t
d_circular_array_get(
    const struct dj_circular_array* _circular_array,
    dj_index                        _index,
    void**                          _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t logical_index = 0;

    if (!d_index_convert_safe(_index,
                              _circular_array->count,
                              &logical_index))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t physical_index =
        d_internal_circular_array_get_physical_index(_circular_array,
                                                     logical_index);

    *_out = (char*)_circular_array->elements +
           (physical_index * _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_set
  Sets the value at the specified logical index.
*/
dj_container_status_t
d_circular_array_set(
    struct dj_circular_array* _circular_array,
    dj_index                  _index,
    const void*               _value
)
{
    if ( (!_circular_array) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t logical_index = 0;

    if (!d_index_convert_safe(_index,
                              _circular_array->count,
                              &logical_index))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t physical_index =
        d_internal_circular_array_get_physical_index(_circular_array,
                                                     logical_index);
    char* dest = (char*)_circular_array->elements +
                 (physical_index * _circular_array->element_size);

    d_memcpy(dest,
             _value,
             _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_front
  Returns a pointer to the front (oldest) element.
*/
dj_container_status_t
d_circular_array_front(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = (char*)_circular_array->elements +
           (_circular_array->head * _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_back
  Returns a pointer to the back (newest) element.
*/
dj_container_status_t
d_circular_array_back(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    // tail points to next write position, so back is one before
    size_t back_index = (_circular_array->tail == 0)
                        ? _circular_array->capacity - 1
                        : _circular_array->tail - 1;

    *_out = (char*)_circular_array->elements +
           (back_index * _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_peek
  Returns a pointer to the front element without removing it. Alias for
d_circular_array_front.
*/
dj_container_status_t
d_circular_array_peek(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_front(_circular_array,
                                  _out);
}

/*
d_circular_array_peek_back
  Returns a pointer to the back element without removing it. Alias for
d_circular_array_back.
*/
dj_container_status_t
d_circular_array_peek_back(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_back(_circular_array,
                                 _out);
}


//==============================================================================
// 4.  MODIFICATION FUNCTIONS - PUSH/POP OPERATIONS
//==============================================================================

/*
d_circular_array_push
  Adds an element to the back of the circular array. Alias for
d_circular_array_push_back.
*/
dj_container_status_t
d_circular_array_push(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{
    return d_circular_array_push_back(_circular_array,
                                      _element);
}

/*
d_circular_array_push_front
  Adds an element to the front of the circular array.
*/
dj_container_status_t
d_circular_array_push_front(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{

    if ( (!_circular_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_container_yes(d_circular_array_is_full(_circular_array)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    // move head back one position (with wrap)
    size_t new_head = (_circular_array->head == 0)
                      ? _circular_array->capacity - 1
                      : _circular_array->head - 1;

    char* dest = (char*)_circular_array->elements +
                 (new_head * _circular_array->element_size);

    d_memcpy(dest,
             _element,
             _circular_array->element_size);

    _circular_array->head = new_head;
    _circular_array->count++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_push_back
  Adds an element to the back of the circular array.
*/
dj_container_status_t
d_circular_array_push_back(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{

    if ( (!_circular_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_container_yes(d_circular_array_is_full(_circular_array)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    char* dest = (char*)_circular_array->elements +
                 (_circular_array->tail * _circular_array->element_size);

    d_memcpy(dest,
             _element,
             _circular_array->element_size);

    _circular_array->tail = (_circular_array->tail + 1) %
                            _circular_array->capacity;
    _circular_array->count++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_push_all
  Pushes multiple elements to the back of the circular array. Atomic operation -
either all elements are pushed or none.
*/
dj_container_status_t
d_circular_array_push_all(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to push
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t available = d_circular_array_available_space(_circular_array);

    // no room for all of them, and the capacity is fixed
    if (_count > available)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    const char* src          = (const char*)_elements;
    char*       dest         = (char*)_circular_array->elements;
    size_t      current_tail = _circular_array->tail;

    for (size_t i = 0; i < _count; i++)
    {
        size_t dest_pos = (current_tail + i) % _circular_array->capacity;

        d_memcpy(dest + (dest_pos * _circular_array->element_size),
                 src + (i * _circular_array->element_size),
                 _circular_array->element_size);
    }

    _circular_array->tail = (current_tail + _count) % _circular_array->capacity;
    _circular_array->count += _count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_push_all_front
  Pushes multiple elements to the front of the circular array. Atomic operation
- either all elements are pushed or none. Elements are added in order, so first
element becomes the new front.
*/
dj_container_status_t
d_circular_array_push_all_front(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // pushing none changes nothing
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t available = d_circular_array_available_space(_circular_array);

    // no room for all of them, and the capacity is fixed
    if (_count > available)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    const char* src  = (const char*)_elements;
    char*       dest = (char*)_circular_array->elements;

    // calculate new head position
    size_t new_head = (_circular_array->head >= _count)
                          ? _circular_array->head - _count
                          : _circular_array->capacity -
                            (_count - _circular_array->head);

    // copy elements
    for (size_t i = 0; i < _count; i++)
    {
        size_t dest_pos = (new_head + i) % _circular_array->capacity;

        d_memcpy(dest + (dest_pos * _circular_array->element_size),
                 src + (i * _circular_array->element_size),
                 _circular_array->element_size);
    }

    _circular_array->head = new_head;
    _circular_array->count += _count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_pop
  Removes and returns a pointer to the front element. Alias for
d_circular_array_pop_front.
*/
dj_container_status_t
d_circular_array_pop(
    struct dj_circular_array* _circular_array,
    void**                    _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_pop_front(_circular_array,
                                      _out);
}

/*
d_circular_array_pop_front
  Removes and returns a pointer to the front element.
*/
dj_container_status_t
d_circular_array_pop_front(
    struct dj_circular_array* _circular_array,
    void**                    _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    void* item = (char*)_circular_array->elements +
                 (_circular_array->head * _circular_array->element_size);

    _circular_array->head = (_circular_array->head + 1) %
                            _circular_array->capacity;
    _circular_array->count--;

    *_out = item;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_pop_back
  Removes and returns a pointer to the back element.
*/
dj_container_status_t
d_circular_array_pop_back(
    struct dj_circular_array* _circular_array,
    void**                    _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    _circular_array->tail = (_circular_array->tail == 0)
                            ? _circular_array->capacity - 1
                            : _circular_array->tail - 1;
    _circular_array->count--;

    size_t back_index = _circular_array->tail;

    *_out = (char*)_circular_array->elements +
           (back_index * _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_pop_to
  Removes the front element and copies it to the output buffer.
*/
dj_container_status_t
d_circular_array_pop_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
)
{
    return d_circular_array_pop_front_to(_circular_array,
                                         _out_value);
}

/*
d_circular_array_pop_front_to
  Removes the front element and copies it to the output buffer.
*/
dj_container_status_t
d_circular_array_pop_front_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
)
{

    if ( (!_circular_array) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    void* item = (char*)_circular_array->elements +
                 (_circular_array->head * _circular_array->element_size);

    d_memcpy(_out_value,
             item,
             _circular_array->element_size);

    _circular_array->head = (_circular_array->head + 1) %
                            _circular_array->capacity;
    _circular_array->count--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_pop_back_to
  Removes the back element and copies it to the output buffer.
*/
dj_container_status_t
d_circular_array_pop_back_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
)
{
    if ( (!_circular_array) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    _circular_array->tail = (_circular_array->tail == 0)
                            ? _circular_array->capacity - 1
                            : _circular_array->tail - 1;

    size_t back_index = _circular_array->tail;
    void* item = (char*)_circular_array->elements +
                 (back_index * _circular_array->element_size);

    d_memcpy(_out_value,
             item,
             _circular_array->element_size);

    _circular_array->count--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 5.  MODIFICATION FUNCTIONS - OVERWRITING OPERATIONS
//==============================================================================

/*
d_circular_array_push_overwrite
  Pushes an element to the back, overwriting the oldest if full.
*/
dj_container_status_t
d_circular_array_push_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{

    if ( (!_circular_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    char* dest = (char*)_circular_array->elements +
                 (_circular_array->tail * _circular_array->element_size);

    d_memcpy(dest,
             _element,
             _circular_array->element_size);

    _circular_array->tail = (_circular_array->tail + 1) %
                            _circular_array->capacity;

    if (_circular_array->count < _circular_array->capacity)
    {
        _circular_array->count++;
    }
    else
    {
        // overwriting oldest element, move head forward
        _circular_array->head = _circular_array->tail;

        return d_container_status_of(D_CONTAINER_STATUS_OVERWRITTEN);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_push_front_overwrite
  Pushes an element to the front, overwriting the newest if full.
*/
dj_container_status_t
d_circular_array_push_front_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{

    if ( (!_circular_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t new_head = (_circular_array->head == 0)
                      ? _circular_array->capacity - 1
                      : _circular_array->head - 1;

    char* dest = (char*)_circular_array->elements +
                 (new_head * _circular_array->element_size);

    d_memcpy(dest,
             _element,
             _circular_array->element_size);

    _circular_array->head = new_head;

    if (_circular_array->count < _circular_array->capacity)
    {
        _circular_array->count++;
    }
    else
    {
        // overwriting newest element, move tail back
        _circular_array->tail = new_head;

        return d_container_status_of(D_CONTAINER_STATUS_OVERWRITTEN);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_push_all_overwrite
  Pushes multiple elements, overwriting oldest elements if necessary.
*/
dj_container_status_t
d_circular_array_push_all_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to push
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    const char* src = (const char*)_elements;

    // more than there is room for: the oldest are dropped
    bool dropped = (_count >
                    (_circular_array->capacity - _circular_array->count));

    // if pushing more than capacity, only keep the last 'capacity' elements
    if (_count >= _circular_array->capacity)
    {
        size_t skip = _count - _circular_array->capacity;

        d_memcpy(_circular_array->elements,
                 src + (skip * _circular_array->element_size),
                 _circular_array->capacity * _circular_array->element_size);

        _circular_array->head  = 0;
        _circular_array->tail  = 0;
        _circular_array->count = _circular_array->capacity;

        return d_container_status_of(dropped
                                     ? D_CONTAINER_STATUS_OVERWRITTEN
                                     : D_CONTAINER_STATUS_OK);
    }

    // push each element with overwrite
    for (size_t i = 0; i < _count; i++)
    {
        (void)d_circular_array_push_overwrite(
                  _circular_array,
                  src + (i * _circular_array->element_size));
    }

    return d_container_status_of(dropped
                                 ? D_CONTAINER_STATUS_OVERWRITTEN
                                 : D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 6.  MODIFICATION FUNCTIONS - BULK OPERATIONS
//==============================================================================

/*
d_circular_array_clear
  Resets the circular array to empty state without deallocating memory.
*/
dj_container_status_t
d_circular_array_clear(
    struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    _circular_array->head  = 0;
    _circular_array->tail  = 0;
    _circular_array->count = 0;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_fill
  Fills all capacity with the specified value.
*/
dj_container_status_t
d_circular_array_fill(
    struct dj_circular_array* _circular_array,
    const void*               _fill_value
)
{
    if ( (!_circular_array) ||
         (!_fill_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    char* dest = (char*)_circular_array->elements;

    for (size_t i = 0; i < _circular_array->capacity; i++)
    {
        d_memcpy(dest + (i * _circular_array->element_size),
                 _fill_value,
                 _circular_array->element_size);
    }

    _circular_array->head  = 0;
    _circular_array->tail  = 0;
    _circular_array->count = _circular_array->capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_rotate_left
  Rotates elements left by the specified amount.
*/
dj_container_status_t
d_circular_array_rotate_left(
    struct dj_circular_array* _circular_array,
    size_t                    _amount
)
{

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to rotate
    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t effective_amount = _amount % _circular_array->count;

    if (effective_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // the elements leave places free before the head and after the tail, and
    // what goes round has to cross them; a full ring has none
    if (_circular_array->count < _circular_array->capacity)
    {
        char* const  elements = (char*)_circular_array->elements;
        const size_t width    = _circular_array->element_size;

        for (size_t i = 0; i < effective_amount; ++i)
        {
            const size_t from = (_circular_array->head + i) %
                                _circular_array->capacity;
            const size_t to   = (_circular_array->tail + i) %
                                _circular_array->capacity;

            d_memcpy(elements + (to * width),
                     elements + (from * width),
                     width);
        }
    }

    // then rotating left just moves the head forward
    _circular_array->head = (_circular_array->head + effective_amount) %
                            _circular_array->capacity;
    _circular_array->tail = (_circular_array->tail + effective_amount) %
                            _circular_array->capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_rotate_right
  Rotates elements right by the specified amount.
*/
dj_container_status_t
d_circular_array_rotate_right(
    struct dj_circular_array* _circular_array,
    size_t                    _amount
)
{

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // nothing to rotate
    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t effective_amount = _amount % _circular_array->count;

    if (effective_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // as far right as the rest of the way round to the left
    return d_circular_array_rotate_left(_circular_array,
                                        _circular_array->count -
                                        effective_amount);
}

/*
d_circular_array_reverse
  Reverses the order of elements in the circular array.
*/
dj_container_status_t
d_circular_array_reverse(
    struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count <= 1)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    char* temp = malloc(_circular_array->element_size);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (size_t i = 0; i < _circular_array->count / 2; i++)
    {
        size_t left_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i);
        size_t right_idx = d_internal_circular_array_get_physical_index(
                               _circular_array,
                               _circular_array->count - 1 - i);

        char* left_ptr = (char*)_circular_array->elements +
                         (left_idx * _circular_array->element_size);
        char* right_ptr = (char*)_circular_array->elements +
                          (right_idx * _circular_array->element_size);

        d_memcpy(temp,
                 left_ptr,
                 _circular_array->element_size);
        d_memcpy(left_ptr,
                 right_ptr,
                 _circular_array->element_size);
        d_memcpy(right_ptr,
                 temp,
                 _circular_array->element_size);
    }

    free(temp);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_swap
  Swaps two elements at the specified indices.
*/
dj_container_status_t
d_circular_array_swap(
    struct dj_circular_array* _circular_array,
    dj_index                  _index_a,
    dj_index                  _index_b
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t logical_a = 0;
    size_t logical_b = 0;

    if ( (!d_index_convert_safe(_index_a,
                                _circular_array->count,
                                &logical_a)) ||
         (!d_index_convert_safe(_index_b,
                                _circular_array->count,
                                &logical_b)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (logical_a == logical_b)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t physical_a =
        d_internal_circular_array_get_physical_index(_circular_array,
                                                     logical_a);
    size_t physical_b =
        d_internal_circular_array_get_physical_index(_circular_array,
                                                     logical_b);

    char* ptr_a = (char*)_circular_array->elements +
                  (physical_a * _circular_array->element_size);
    char* ptr_b = (char*)_circular_array->elements +
                  (physical_b * _circular_array->element_size);

    char* temp = malloc(_circular_array->element_size);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    d_memcpy(temp,
             ptr_a,
             _circular_array->element_size);
    d_memcpy(ptr_a,
             ptr_b,
             _circular_array->element_size);
    d_memcpy(ptr_b,
             temp,
             _circular_array->element_size);

    free(temp);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 7.  QUERY FUNCTIONS
//==============================================================================

/*
d_circular_array_is_empty
  Checks if the circular array contains no elements.
*/
dj_container_status_t
d_circular_array_is_empty(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_circular_array->count == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_circular_array_is_full
  Checks if the circular array has reached capacity.
*/
dj_container_status_t
d_circular_array_is_full(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_circular_array->count ==
                                  _circular_array->capacity)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

/*
d_circular_array_count
  Returns the number of elements in the circular array.
*/
size_t
d_circular_array_count(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return 0;
    }

    return _circular_array->count;
}

/*
d_circular_array_capacity
  Returns the capacity of the circular array.
*/
size_t
d_circular_array_capacity(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return 0;
    }

    return _circular_array->capacity;
}

/*
d_circular_array_available_space
  Returns the number of available slots in the circular array.
*/
size_t
d_circular_array_available_space(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return 0;
    }

    return _circular_array->capacity - _circular_array->count;
}

/*
d_circular_array_element_size
  Returns the element size of the circular array.
*/
size_t
d_circular_array_element_size(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return 0;
    }

    return _circular_array->element_size;
}


//==============================================================================
// 8.  SEARCH FUNCTIONS
//==============================================================================

/*
d_circular_array_contains
  Checks if the circular array contains the specified value.
*/
dj_container_status_t
d_circular_array_contains(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator
)
{
    size_t found_index = 0;

    return d_circular_array_find(_circular_array,
                                 _value,
                                 _comparator,
                                 &found_index);
}

/*
d_circular_array_find
  Finds the first occurrence of the specified value.
*/
dj_container_status_t
d_circular_array_find(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator,
    size_t*                         _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if ( (!_circular_array) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    for (size_t i = 0; i < _circular_array->count; i++)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i);
        const char* elem_ptr = (const char*)_circular_array->elements +
                               (physical_idx * _circular_array->element_size);

        if (_comparator(elem_ptr,
                        _value) == 0)
        {
            *_out = (size_t)i;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_circular_array_find_last
  Finds the last occurrence of the specified value.
*/
dj_container_status_t
d_circular_array_find_last(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator,
    size_t*                         _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if ( (!_circular_array) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    for (size_t i = _circular_array->count; i > 0; i--)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i - 1);
        const char* elem_ptr = (const char*)_circular_array->elements +
                               (physical_idx * _circular_array->element_size);

        if (_comparator(elem_ptr,
                        _value) == 0)
        {
            *_out = (size_t)(i - 1);

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_circular_array_count_value
  Counts occurrences of the specified value.
*/
size_t
d_circular_array_count_value(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator
)
{
    if ( (!_circular_array)  ||
         (!_value)           ||
         (!_comparator) )
    {
        return 0;
    }

    size_t count = 0;

    for (size_t i = 0; i < _circular_array->count; i++)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i);
        const char* elem_ptr = (const char*)_circular_array->elements +
                               (physical_idx * _circular_array->element_size);

        if (_comparator(elem_ptr,
                        _value) == 0)
        {
            count++;
        }
    }

    return count;
}


//==============================================================================
// 9.  CONVERSION FUNCTIONS
//==============================================================================

/*
d_circular_array_to_linear_array
  Creates a new linear array containing copies of all elements.
*/
dj_container_status_t
d_circular_array_to_linear_array(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the copy of no elements is empty: NULL
    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // the array holds this many bytes already; a size that wraps means a
    // corrupt count
    if (d_ckd_mul(&bytes,
                  _circular_array->count,
                  _circular_array->element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    void* result = malloc(bytes);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    char*       dest = (char*)result;
    const char* src  = (const char*)_circular_array->elements;

    for (size_t i = 0; i < _circular_array->count; i++)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i);

        d_memcpy(dest + (i * _circular_array->element_size),
                 src + (physical_idx * _circular_array->element_size),
                 _circular_array->element_size);
    }

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_copy_to
  Copies elements to an existing buffer.
*/
dj_container_status_t
d_circular_array_copy_to(
    const struct dj_circular_array* _circular_array,
    void*                           _destination,
    size_t                          _dest_capacity
)
{
    if ( (!_circular_array) ||
         (!_destination) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_dest_capacity < _circular_array->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    char*       dest = (char*)_destination;
    const char* src  = (const char*)_circular_array->elements;

    for (size_t i = 0; i < _circular_array->count; i++)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i);

        d_memcpy(dest + (i * _circular_array->element_size),
                 src + (physical_idx * _circular_array->element_size),
                 _circular_array->element_size);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 10. ITERATION HELPERS
//==============================================================================

/*
d_circular_array_foreach
  Applies a function to each element in order (front to back).
*/
void
d_circular_array_foreach(
    struct dj_circular_array* _circular_array,
    fn_apply                  _apply_fn
)
{
    if ( (!_circular_array) ||
         (!_apply_fn) )
    {
        return;
    }

    for (size_t i = 0; i < _circular_array->count; i++)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i);
        void* elem_ptr = (char*)_circular_array->elements +
                         (physical_idx * _circular_array->element_size);

        _apply_fn(elem_ptr);
    }

    return;
}

/*
d_circular_array_foreach_reverse
  Applies a function to each element in reverse order (back to front).
*/
void
d_circular_array_foreach_reverse(
    struct dj_circular_array* _circular_array,
    fn_apply                  _apply_fn
)
{
    if ( (!_circular_array) ||
         (!_apply_fn) )
    {
        return;
    }

    for (size_t i = _circular_array->count; i > 0; i--)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i - 1);
        void* elem_ptr = (char*)_circular_array->elements +
                         (physical_idx * _circular_array->element_size);

        _apply_fn(elem_ptr);
    }

    return;
}


//==============================================================================
// 11. UTILITY FUNCTIONS
//==============================================================================

/*
d_circular_array_sort
  Sorts the elements using the provided comparator. Note: This linearizes the
buffer as a side effect.
*/
void
d_circular_array_sort(
    struct dj_circular_array* _circular_array,
    fn_comparator             _comparator
)
{
    if ( (!_circular_array)  ||
         (!_comparator)      ||
         (_circular_array->count <= 1) )
    {
        return;
    }

    // first linearize, then sort
    if (d_container_failed(d_circular_array_linearize(_circular_array)))
    {
        return;
    }

    qsort(_circular_array->elements,
          _circular_array->count,
          _circular_array->element_size,
          _comparator);

    return;
}

/*
d_circular_array_linearize
  Rearranges internal storage so head is at index 0.
*/
dj_container_status_t
d_circular_array_linearize(
    struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // already linearized
    if ( (_circular_array->head == 0) ||
         (_circular_array->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // the array holds this many bytes already; a size that wraps means a
    // corrupt count
    if (d_ckd_mul(&bytes,
                  _circular_array->count,
                  _circular_array->element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate temporary buffer
    void* temp = malloc(bytes);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    const char* src  = (const char*)_circular_array->elements;
    char*       dest = (char*)temp;

    // copy elements in logical order to temp
    for (size_t i = 0; i < _circular_array->count; i++)
    {
        size_t physical_idx =
            d_internal_circular_array_get_physical_index(_circular_array,
                                                         i);

        d_memcpy(dest + (i * _circular_array->element_size),
                 src + (physical_idx * _circular_array->element_size),
                 _circular_array->element_size);
    }

    // copy back to elements
    d_memcpy(_circular_array->elements,
             temp,
             _circular_array->count * _circular_array->element_size);

    free(temp);

    // update indices
    _circular_array->head = 0;
    _circular_array->tail = (_circular_array->count ==
                             _circular_array->capacity)
                                ? 0
                                : _circular_array->count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 12. MEMORY MANAGEMENT
//==============================================================================

/*
d_circular_array_free
  Deallocates all memory associated with the circular array.
*/
void
d_circular_array_free(
    struct dj_circular_array* _circular_array
)
{
    if (_circular_array)
    {
        if (_circular_array->elements)
        {
            free(_circular_array->elements);
        }

        free(_circular_array);
    }

    return;
}

/*
d_circular_array_free_deep
  Deallocates circular array using a custom function to free each element.
*/
void
d_circular_array_free_deep(
    struct dj_circular_array* _circular_array,
    fn_free                   _free_fn
)
{
    if (_circular_array)
    {
        if ( (_free_fn)                   &&
             (_circular_array->elements)  &&
             (_circular_array->count > 0) )
        {
            for (size_t i = 0; i < _circular_array->count; i++)
            {
                size_t physical_idx =
                    d_internal_circular_array_get_physical_index(
                        _circular_array,
                        i);
                void* elem_ptr = (char*)_circular_array->elements +
                                 (physical_idx * _circular_array->element_size);

                _free_fn(elem_ptr);
            }
        }

        if (_circular_array->elements)
        {
            free(_circular_array->elements);
        }

        free(_circular_array);
    }

    return;
}
