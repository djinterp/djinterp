/*******************************************************************************
* djinterp [c][container]                                       circular_array.c
*
*   Implementation of the circular array (ring buffer) data structure.
*
*
* path:      /src/djinterp/c/container/array/circular_array.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.08
*                                                            revised: 2026.11.05
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/circular_array.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul

// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


// =============================================================================
// internal helper functions
// =============================================================================

/*
d_circular_array_internal_get_physical_index
  Converts a logical index (0 = oldest element) to physical index in buffer.

Parameter(s):
  _circular_array: pointer to circular array
  _logical_index:  logical index (0-based from head)
Return:
  Physical index in the elements buffer
*/
D_STATIC_INLINE
size_t d_circular_array_internal_get_physical_index(
    const struct dj_circular_array* _circular_array,
    size_t                          _logical_index
)
{
    return (_circular_array->head + _logical_index) % _circular_array->capacity;
}


// =============================================================================
// constructor functions
// =============================================================================

/*
d_circular_array_new
  Creates and initializes a new empty circular array with memory allocated
for the specified capacity and element size.

Parameter(s):
  _capacity:     maximum number of elements the circular array can contain. Must
                 be greater than 0.
  _element_size: size in bytes of each element. Must be > 0.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _capacity is 0 or
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_new(
    size_t _capacity,
    size_t _element_size,
    struct dj_circular_array** _out
)
{
    struct dj_circular_array* result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // validate input parameters
    if ( (_capacity == 0)     ||
         (_element_size == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t bytes = 0;

    //   a total allocation size that does not fit is refused; calloc
    // checks it too, but the struct is not allocated for nothing
    if (d_ckd_mul(&bytes, _capacity, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate memory for the circular array structure
    result = malloc(sizeof(struct dj_circular_array));

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // allocate memory for the buffer data
    result->elements = calloc(_capacity, _element_size);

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

Parameter(s):
  _element_size: size in bytes of each element. Must be > 0.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
  from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_new_default_capacity(
    size_t _element_size,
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
  Creates and initializes a new circular array from an existing array.
The array will have the specified capacity and will be pre-populated with
elements from the source array up to the minimum of capacity and source count.

Parameter(s):
  _capacity:     maximum number of elements the buffer can contain. Must be > 0.
  _element_size: size in bytes of each element. Must be > 0.
  _source:       source array to copy elements from; may be NULL when
                 _source_count is 0.
  _source_count: number of elements in the source array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array
  pre-populated with array data (empty for a _source_count of 0);
  NULL_ARGUMENT if _out is NULL, or _source is NULL and _source_count is not
  0; INVALID_ARGUMENT if _capacity is 0 or _element_size is 0; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
  On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_new_from_arr(
    size_t      _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    struct dj_circular_array** _out
)
{
    dj_container_status_t status;
    struct dj_circular_array* result;
    size_t                   elements_to_copy;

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

    // create the buffer structure
    status = d_circular_array_new(_capacity, _element_size, &result);

    if (d_container_failed(status))
    {
        return status;
    }

    // determine how many elements to copy
    elements_to_copy = (_source_count < _capacity) ? _source_count : _capacity;

    // copy elements from source array
    if (elements_to_copy)
    {
        d_memcpy(result->elements, _source, elements_to_copy * _element_size);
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

Parameter(s):
  _capacity:     maximum number of elements the buffer can contain. Must be > 0.
  _element_size: size in bytes of each element. Must be > 0.
  _arg_count:    number of variadic arguments to process. ...: variadic
                 arguments containing the element data.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _capacity is 0 or
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_new_from_args(
    size_t _capacity,
    size_t _element_size,
    size_t _arg_count,
    struct dj_circular_array** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_circular_array* result;
    va_list                  args;
    size_t                   elements_to_copy;
    size_t                   i;
    char*                    elem_ptr;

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

    status = d_circular_array_new(_capacity, _element_size, &result);

    if (d_container_failed(status))
    {
        return status;
    }

    elements_to_copy = (_arg_count < _capacity) ? _arg_count : _capacity;
    elem_ptr = (char*)result->elements;

    va_start(args, _out);

    for (i = 0; i < elements_to_copy; i++)
    {
        if (_element_size <= sizeof(int))
        {
            int value = va_arg(args, int);

            d_memcpy(elem_ptr + (i * _element_size), &value, _element_size);
        }
        else if (_element_size <= sizeof(void*))
        {
            void* value = va_arg(args, void*);

            d_memcpy(elem_ptr + (i * _element_size), &value, _element_size);
        }
        else
        {
            void* value_ptr = va_arg(args, void*);

            if (value_ptr)
            {
                d_memcpy(elem_ptr + (i * _element_size),
                         value_ptr,
                         _element_size);
            }
            else
            {
                d_memset(elem_ptr + (i * _element_size), 0, _element_size);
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

Parameter(s):
  _other: pointer to the circular array to copy. Must not be NULL.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array that is
  a copy of the source; NULL_ARGUMENT if _other or _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit. On
  a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_new_copy(
    const struct dj_circular_array* _other,
    struct dj_circular_array**      _out
)
{
    dj_container_status_t status;
    struct dj_circular_array* result;
    size_t                   i;
    size_t                   src_index;
    const char*              src_data;
    char*                    dest_data;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_circular_array_new(_other->capacity, _other->element_size, &result);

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
    src_data  = (const char*)_other->elements;
    dest_data = (char*)result->elements;

    for (i = 0; i < _other->count; i++)
    {
        src_index = d_circular_array_internal_get_physical_index(_other, i);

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

Parameter(s):
  _other:        pointer to the circular array to copy. Must not be NULL.
  _new_capacity: new capacity for the copy. Must be >= _other->count.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array with
  the new capacity; NULL_ARGUMENT if _other or _out is NULL; INVALID_ARGUMENT
  if an argument is outside its domain; INDEX_RANGE if an index or a range is
  past the end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
  from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_new_copy_resized(
    const struct dj_circular_array* _other,
    size_t                          _new_capacity,
    struct dj_circular_array**      _out
)
{
    dj_container_status_t status;
    struct dj_circular_array* result;
    size_t                   i;
    size_t                   src_index;
    const char*              src_data;
    char*                    dest_data;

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

    status = d_circular_array_new(_new_capacity, _other->element_size, &result);

    if (d_container_failed(status))
    {
        return status;
    }

    if (_other->count == 0)
    {
        *_out = result;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    src_data  = (const char*)_other->elements;
    dest_data = (char*)result->elements;

    for (i = 0; i < _other->count; i++)
    {
        src_index = d_circular_array_internal_get_physical_index(_other, i);

        d_memcpy(dest_data + (i * _other->element_size),
                 src_data + (src_index * _other->element_size),
                 _other->element_size);
    }

    result->count = _other->count;
    result->head  = 0;
    result->tail  = _other->count;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_new_fill
  Creates a new circular array filled with a specified value.

Parameter(s):
  _capacity:     capacity of the new circular array
  _element_size: size of each element
  _fill_value:   pointer to the value to fill with
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to new dj_circular_array filled
  with the value; NULL_ARGUMENT if _fill_value or _out is NULL;
  INVALID_ARGUMENT if _capacity is 0 or _element_size is 0; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit. On
  a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_new_fill(
    size_t      _capacity,
    size_t      _element_size,
    const void* _fill_value,
    struct dj_circular_array** _out
)
{
    dj_container_status_t status;
    struct dj_circular_array* result;
    size_t                   i;
    char*                    elem_ptr;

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

    status = d_circular_array_new(_capacity, _element_size, &result);

    if (d_container_failed(status))
    {
        return status;
    }

    elem_ptr = (char*)result->elements;

    for (i = 0; i < _capacity; i++)
    {
        d_memcpy(elem_ptr + (i * _element_size), _fill_value, _element_size);
    }

    result->count = _capacity;
    result->tail  = 0;  // full buffer wraps tail to 0

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// element access functions
// =============================================================================

/*
d_circular_array_get
  Returns a pointer to the element at the specified logical index.

Parameter(s):
  _circular_array: pointer to circular array
  _index:          logical index (supports negative indexing)
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to element at the specified
  index; NULL_ARGUMENT if _circular_array or _out is NULL; INDEX_RANGE if an
  index or a range is past the end. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_get(
    const struct dj_circular_array* _circular_array,
    dj_index                        _index,
    void**                          _out
)
{
    size_t logical_index;
    size_t physical_index;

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

    if (!d_index_convert_safe(_index, _circular_array->count, &logical_index))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    physical_index = d_circular_array_internal_get_physical_index(_circular_array,
                                                                   logical_index);

    *_out = (char*)_circular_array->elements +
           (physical_index * _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_set
  Sets the value at the specified logical index.

Parameter(s):
  _circular_array: pointer to circular array
  _index:          logical index (supports negative indexing)
  _value:          pointer to value to set
Return:
  D_CONTAINER_STATUS_OK if value was set; NULL_ARGUMENT if _circular_array or
  _value is NULL; INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_circular_array_set(
    struct dj_circular_array* _circular_array,
    dj_index                  _index,
    const void*               _value
)
{
    size_t logical_index;
    size_t physical_index;
    char*  dest;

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

    if (!d_index_convert_safe(_index, _circular_array->count, &logical_index))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    physical_index = d_circular_array_internal_get_physical_index(_circular_array,
                                                                   logical_index);
    dest = (char*)_circular_array->elements +
           (physical_index * _circular_array->element_size);

    d_memcpy(dest, _value, _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_front
  Returns a pointer to the front (oldest) element.

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to front element; NULL_ARGUMENT
  if _circular_array or _out is NULL; EMPTY if there is no element to give
  back. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_front(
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

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to back element; NULL_ARGUMENT
  if _circular_array or _out is NULL; EMPTY if there is no element to give
  back. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_back(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    size_t back_index;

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
    back_index = (_circular_array->tail == 0)
                 ? _circular_array->capacity - 1
                 : _circular_array->tail - 1;

    *_out = (char*)_circular_array->elements +
           (back_index * _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_peek
  Returns a pointer to the front element without removing it.
Alias for d_circular_array_front.

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to front element; NULL_ARGUMENT
  if _out is NULL; EMPTY if there is no element to give back. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_circular_array_peek(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_front(_circular_array, _out);
}

/*
d_circular_array_peek_back
  Returns a pointer to the back element without removing it.
Alias for d_circular_array_back.

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to back element; NULL_ARGUMENT
  if _out is NULL; EMPTY if there is no element to give back. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_circular_array_peek_back(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_back(_circular_array, _out);
}


// =============================================================================
// modification functions - push/pop operations
// =============================================================================

/*
d_circular_array_push
  Adds an element to the back of the circular array.
Alias for d_circular_array_push_back.

Parameter(s):
  _circular_array: pointer to circular array
  _element:        pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if a required
  pointer is NULL; FULL if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_push(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{
    return d_circular_array_push_back(_circular_array, _element);
}

/*
d_circular_array_push_front
  Adds an element to the front of the circular array.

Parameter(s):
  _circular_array: pointer to circular array
  _element:        pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if
  _circular_array or _element is NULL; FULL if there is no room, and the
  capacity is fixed.
*/
dj_container_status_t d_circular_array_push_front(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{
    size_t new_head;
    char*  dest;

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
    new_head = (_circular_array->head == 0)
               ? _circular_array->capacity - 1
               : _circular_array->head - 1;

    dest = (char*)_circular_array->elements +
           (new_head * _circular_array->element_size);

    d_memcpy(dest, _element, _circular_array->element_size);

    _circular_array->head = new_head;
    _circular_array->count++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_push_back
  Adds an element to the back of the circular array.

Parameter(s):
  _circular_array: pointer to circular array
  _element:        pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if element was added; NULL_ARGUMENT if
  _circular_array or _element is NULL; FULL if there is no room, and the
  capacity is fixed.
*/
dj_container_status_t d_circular_array_push_back(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{
    char* dest;

    if ( (!_circular_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_container_yes(d_circular_array_is_full(_circular_array)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    dest = (char*)_circular_array->elements +
           (_circular_array->tail * _circular_array->element_size);

    d_memcpy(dest, _element, _circular_array->element_size);

    _circular_array->tail = (_circular_array->tail + 1) %
                            _circular_array->capacity;
    _circular_array->count++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_push_all
  Pushes multiple elements to the back of the circular array.
Atomic operation - either all elements are pushed or none.

Parameter(s):
  _circular_array: pointer to circular array
  _elements:       pointer to elements to add
  _count:          number of elements to add
Return:
  D_CONTAINER_STATUS_OK if all elements were added successfully; NULL_ARGUMENT
  if _circular_array is NULL, or _elements is NULL with a nonzero _count; FULL
  if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_push_all(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
)
{
    size_t       available;
    size_t       current_tail;
    size_t       dest_pos;
    size_t       i;
    const char*  src;
    char*        dest;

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

    available = d_circular_array_available_space(_circular_array);

    // no room for all of them, and the capacity is fixed
    if (_count > available)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    src          = (const char*)_elements;
    dest         = (char*)_circular_array->elements;
    current_tail = _circular_array->tail;

    for (i = 0; i < _count; i++)
    {
        dest_pos = (current_tail + i) % _circular_array->capacity;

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
  Pushes multiple elements to the front of the circular array.
Atomic operation - either all elements are pushed or none.
Elements are added in order, so first element becomes the new front.

Parameter(s):
  _circular_array: pointer to circular array
  _elements:       pointer to elements to add
  _count:          number of elements to add
Return:
  D_CONTAINER_STATUS_OK if all elements were added successfully; NULL_ARGUMENT
  if _circular_array is NULL, or _elements is NULL with a nonzero _count; FULL
  if there is no room, and the capacity is fixed.
*/
dj_container_status_t d_circular_array_push_all_front(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
)
{
    size_t       available;
    size_t       new_head;
    size_t       dest_pos;
    size_t       i;
    const char*  src;
    char*        dest;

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

    available = d_circular_array_available_space(_circular_array);

    // no room for all of them, and the capacity is fixed
    if (_count > available)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    src  = (const char*)_elements;
    dest = (char*)_circular_array->elements;

    // calculate new head position
    new_head = (_circular_array->head >= _count)
               ? _circular_array->head - _count
               : _circular_array->capacity - (_count - _circular_array->head);

    // copy elements
    for (i = 0; i < _count; i++)
    {
        dest_pos = (new_head + i) % _circular_array->capacity;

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
  Removes and returns a pointer to the front element.
Alias for d_circular_array_pop_front.

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the removed element (valid
  until next push); NULL_ARGUMENT if _out is NULL; EMPTY if there is no
  element to give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_pop(
    struct dj_circular_array* _circular_array,
    void**                    _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_circular_array_pop_front(_circular_array, _out);
}

/*
d_circular_array_pop_front
  Removes and returns a pointer to the front element.

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the removed element (valid
  until next push); NULL_ARGUMENT if _circular_array or _out is NULL; EMPTY
  if there is no element to give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_pop_front(
    struct dj_circular_array* _circular_array,
    void**                    _out
)
{
    void* item;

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

    item = (char*)_circular_array->elements +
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

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the removed element (valid
  until next push); NULL_ARGUMENT if _circular_array or _out is NULL; EMPTY
  if there is no element to give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_pop_back(
    struct dj_circular_array* _circular_array,
    void**                    _out
)
{
    size_t back_index;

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

    back_index = _circular_array->tail;

    *_out = (char*)_circular_array->elements +
           (back_index * _circular_array->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_pop_to
  Removes the front element and copies it to the output buffer.

Parameter(s):
  _circular_array: pointer to circular array
  _out_value:      pointer to buffer to receive the element
Return:
  D_CONTAINER_STATUS_OK if element was removed and copied; NULL_ARGUMENT if a
  required pointer is NULL; EMPTY if there is no element to give back.
*/
dj_container_status_t d_circular_array_pop_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
)
{
    return d_circular_array_pop_front_to(_circular_array, _out_value);
}

/*
d_circular_array_pop_front_to
  Removes the front element and copies it to the output buffer.

Parameter(s):
  _circular_array: pointer to circular array
  _out_value:      pointer to buffer to receive the element
Return:
  D_CONTAINER_STATUS_OK if element was removed and copied; NULL_ARGUMENT if
  _circular_array or _out_value is NULL; EMPTY if there is no element to give
  back.
*/
dj_container_status_t d_circular_array_pop_front_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
)
{
    void* item;

    if ( (!_circular_array) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    item = (char*)_circular_array->elements +
           (_circular_array->head * _circular_array->element_size);

    d_memcpy(_out_value, item, _circular_array->element_size);

    _circular_array->head = (_circular_array->head + 1) %
                            _circular_array->capacity;
    _circular_array->count--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_pop_back_to
  Removes the back element and copies it to the output buffer.

Parameter(s):
  _circular_array: pointer to circular array
  _out_value:      pointer to buffer to receive the element
Return:
  D_CONTAINER_STATUS_OK if element was removed and copied; NULL_ARGUMENT if
  _circular_array or _out_value is NULL; EMPTY if there is no element to give
  back.
*/
dj_container_status_t d_circular_array_pop_back_to(
    struct dj_circular_array* _circular_array,
    void*                     _out_value
)
{
    size_t back_index;
    void*  item;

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

    back_index = _circular_array->tail;
    item       = (char*)_circular_array->elements +
                 (back_index * _circular_array->element_size);

    d_memcpy(_out_value, item, _circular_array->element_size);

    _circular_array->count--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// modification functions - overwriting operations
// =============================================================================

/*
d_circular_array_push_overwrite
  Pushes an element to the back, overwriting the oldest if full.

Parameter(s):
  _circular_array: pointer to circular array
  _element:        pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if the element was added; OVERWRITTEN if the array
  was full and its oldest element was dropped to make room; NULL_ARGUMENT if
  _circular_array or _element is NULL.
*/
dj_container_status_t d_circular_array_push_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{
    char* dest;

    if ( (!_circular_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    dest = (char*)_circular_array->elements +
           (_circular_array->tail * _circular_array->element_size);

    d_memcpy(dest, _element, _circular_array->element_size);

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

Parameter(s):
  _circular_array: pointer to circular array
  _element:        pointer to element to add
Return:
  D_CONTAINER_STATUS_OK if the element was added; OVERWRITTEN if the array
  was full and its newest element was dropped to make room; NULL_ARGUMENT
  if _circular_array or _element is NULL.
*/
dj_container_status_t d_circular_array_push_front_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _element
)
{
    size_t new_head;
    char*  dest;

    if ( (!_circular_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    new_head = (_circular_array->head == 0)
               ? _circular_array->capacity - 1
               : _circular_array->head - 1;

    dest = (char*)_circular_array->elements +
           (new_head * _circular_array->element_size);

    d_memcpy(dest, _element, _circular_array->element_size);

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

Parameter(s):
  _circular_array: pointer to circular array
  _elements:       pointer to elements to add
  _count:          number of elements to add
Return:
  D_CONTAINER_STATUS_OK if the elements were added; OVERWRITTEN if there was
  room for fewer than _count of them and the oldest elements were dropped (of
  more than the capacity, only the last ones are kept); NULL_ARGUMENT if
  _circular_array is NULL, or _elements is NULL with a nonzero _count.
*/
dj_container_status_t d_circular_array_push_all_overwrite(
    struct dj_circular_array* _circular_array,
    const void*               _elements,
    size_t                    _count
)
{
    const char* src;
    size_t      i;
    bool        dropped;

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

    src = (const char*)_elements;

    // more than there is room for: the oldest are dropped
    dropped = (_count > (_circular_array->capacity - _circular_array->count));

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
    for (i = 0; i < _count; i++)
    {
        (void)d_circular_array_push_overwrite(
            _circular_array,
            src + (i * _circular_array->element_size));
    }

    return d_container_status_of(dropped
                                 ? D_CONTAINER_STATUS_OVERWRITTEN
                                 : D_CONTAINER_STATUS_OK);
}


// =============================================================================
// modification functions - bulk operations
// =============================================================================

/*
d_circular_array_clear
  Resets the circular array to empty state without deallocating memory.

Parameter(s):
  _circular_array: pointer to circular array
Return:
  D_CONTAINER_STATUS_OK if cleared successfully; NULL_ARGUMENT if
  _circular_array is NULL.
*/
dj_container_status_t d_circular_array_clear(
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

Parameter(s):
  _circular_array: pointer to circular array
  _fill_value:     pointer to value to fill with
Return:
  D_CONTAINER_STATUS_OK if filled successfully; NULL_ARGUMENT if
  _circular_array or _fill_value is NULL.
*/
dj_container_status_t d_circular_array_fill(
    struct dj_circular_array* _circular_array,
    const void*               _fill_value
)
{
    size_t i;
    char*  dest;

    if ( (!_circular_array) ||
         (!_fill_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    dest = (char*)_circular_array->elements;

    for (i = 0; i < _circular_array->capacity; i++)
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

Parameter(s):
  _circular_array: pointer to circular array
  _amount:         number of positions to rotate
Return:
  D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if
  _circular_array is NULL.
*/
dj_container_status_t d_circular_array_rotate_left(
    struct dj_circular_array* _circular_array,
    size_t                    _amount
)
{
    size_t effective_amount;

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

    effective_amount = _amount % _circular_array->count;

    if (effective_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // rotating left just moves the head forward
    _circular_array->head = (_circular_array->head + effective_amount) %
                            _circular_array->capacity;
    _circular_array->tail = (_circular_array->tail + effective_amount) %
                            _circular_array->capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_rotate_right
  Rotates elements right by the specified amount.

Parameter(s):
  _circular_array: pointer to circular array
  _amount:         number of positions to rotate
Return:
  D_CONTAINER_STATUS_OK if rotated successfully; NULL_ARGUMENT if
  _circular_array is NULL.
*/
dj_container_status_t d_circular_array_rotate_right(
    struct dj_circular_array* _circular_array,
    size_t                    _amount
)
{
    size_t effective_amount;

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

    effective_amount = _amount % _circular_array->count;

    if (effective_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // rotating right moves head backward
    _circular_array->head = (_circular_array->head >= effective_amount)
                            ? _circular_array->head - effective_amount
                            : _circular_array->capacity -
                              (effective_amount - _circular_array->head);
    _circular_array->tail = (_circular_array->tail >= effective_amount)
                            ? _circular_array->tail - effective_amount
                            : _circular_array->capacity -
                              (effective_amount - _circular_array->tail);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_reverse
  Reverses the order of elements in the circular array.

Parameter(s):
  _circular_array: pointer to circular array
Return:
  D_CONTAINER_STATUS_OK if reversed successfully; NULL_ARGUMENT if
  _circular_array is NULL; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_circular_array_reverse(
    struct dj_circular_array* _circular_array
)
{
    size_t i;
    size_t left_idx;
    size_t right_idx;
    char*  left_ptr;
    char*  right_ptr;
    char*  temp;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_circular_array->count <= 1)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    temp = malloc(_circular_array->element_size);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (i = 0; i < _circular_array->count / 2; i++)
    {
        left_idx = d_circular_array_internal_get_physical_index(_circular_array,
                                                                 i);
        right_idx = d_circular_array_internal_get_physical_index(
                        _circular_array,
                        _circular_array->count - 1 - i);

        left_ptr  = (char*)_circular_array->elements +
                    (left_idx * _circular_array->element_size);
        right_ptr = (char*)_circular_array->elements +
                    (right_idx * _circular_array->element_size);

        d_memcpy(temp, left_ptr, _circular_array->element_size);
        d_memcpy(left_ptr, right_ptr, _circular_array->element_size);
        d_memcpy(right_ptr, temp, _circular_array->element_size);
    }

    free(temp);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_circular_array_swap
  Swaps two elements at the specified indices.

Parameter(s):
  _circular_array: pointer to circular array
  _index_a:        first index (supports negative indexing)
  _index_b:        second index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if swapped successfully; NULL_ARGUMENT if
  _circular_array is NULL; INDEX_RANGE if an index or a range is past the
  end; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_circular_array_swap(
    struct dj_circular_array* _circular_array,
    dj_index                  _index_a,
    dj_index                  _index_b
)
{
    size_t logical_a;
    size_t logical_b;
    size_t physical_a;
    size_t physical_b;
    char*  ptr_a;
    char*  ptr_b;
    char*  temp;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_circular_array->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if ( (!d_index_convert_safe(_index_a, _circular_array->count, &logical_a)) ||
         (!d_index_convert_safe(_index_b, _circular_array->count, &logical_b)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (logical_a == logical_b)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    physical_a = d_circular_array_internal_get_physical_index(_circular_array,
                                                               logical_a);
    physical_b = d_circular_array_internal_get_physical_index(_circular_array,
                                                               logical_b);

    ptr_a = (char*)_circular_array->elements +
            (physical_a * _circular_array->element_size);
    ptr_b = (char*)_circular_array->elements +
            (physical_b * _circular_array->element_size);

    temp = malloc(_circular_array->element_size);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    d_memcpy(temp, ptr_a, _circular_array->element_size);
    d_memcpy(ptr_a, ptr_b, _circular_array->element_size);
    d_memcpy(ptr_b, temp, _circular_array->element_size);

    free(temp);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// query functions
// =============================================================================

/*
d_circular_array_is_empty
  Checks if the circular array contains no elements.

Parameter(s):
  _circular_array: pointer to circular array
Return:
  D_CONTAINER_STATUS_OK if empty; NO if not; NULL_ARGUMENT if _circular_array
  is NULL.
*/
dj_container_status_t d_circular_array_is_empty(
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

Parameter(s):
  _circular_array: pointer to circular array
Return:
  D_CONTAINER_STATUS_OK if full; NO if not; NULL_ARGUMENT if _circular_array
  is NULL.
*/
dj_container_status_t d_circular_array_is_full(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_circular_array->count == _circular_array->capacity)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_circular_array_count
  Returns the number of elements in the circular array.

Parameter(s):
  _circular_array: pointer to circular array
Return:
  Number of elements, or 0 if NULL
*/
size_t d_circular_array_count(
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

Parameter(s):
  _circular_array: pointer to circular array
Return:
  Capacity, or 0 if NULL
*/
size_t d_circular_array_capacity(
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

Parameter(s):
  _circular_array: pointer to circular array
Return:
  Available slots, or 0 if NULL
*/
size_t d_circular_array_available_space(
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

Parameter(s):
  _circular_array: pointer to circular array
Return:
  Element size in bytes, or 0 if NULL
*/
size_t d_circular_array_element_size(
    const struct dj_circular_array* _circular_array
)
{
    if (!_circular_array)
    {
        return 0;
    }

    return _circular_array->element_size;
}


// =============================================================================
// search functions
// =============================================================================

/*
d_circular_array_contains
  Checks if the circular array contains the specified value.

Parameter(s):
  _circular_array: pointer to circular array
  _value:          pointer to value to search for
  _comparator:     comparison function
Return:
  D_CONTAINER_STATUS_OK if value is found; NO if not; NULL_ARGUMENT if a
  required pointer is NULL.
*/
dj_container_status_t d_circular_array_contains(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator
)
{
    size_t found_index;

    return d_circular_array_find(_circular_array, _value, _comparator, &found_index);
}

/*
d_circular_array_find
  Finds the first occurrence of the specified value.

Parameter(s):
  _circular_array: pointer to circular array
  _value:          pointer to value to search for
  _comparator:     comparison function
  _out:            receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _circular_array, _value, _comparator or _out is
  NULL. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_circular_array_find(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator,
    size_t*                         _out
)
{
    size_t      i;
    size_t      physical_idx;
    const char* elem_ptr;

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

    for (i = 0; i < _circular_array->count; i++)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i);
        elem_ptr = (const char*)_circular_array->elements +
                   (physical_idx * _circular_array->element_size);

        if (_comparator(elem_ptr, _value) == 0)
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

Parameter(s):
  _circular_array: pointer to circular array
  _value:          pointer to value to search for
  _comparator:     comparison function
  _out:            receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence; NO if
  not found; NULL_ARGUMENT if _circular_array, _value, _comparator or _out is
  NULL. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_circular_array_find_last(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator,
    size_t*                         _out
)
{
    size_t      i;
    size_t      physical_idx;
    const char* elem_ptr;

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

    for (i = _circular_array->count; i > 0; i--)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i - 1);
        elem_ptr = (const char*)_circular_array->elements +
                   (physical_idx * _circular_array->element_size);

        if (_comparator(elem_ptr, _value) == 0)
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

Parameter(s):
  _circular_array: pointer to circular array
  _value:          pointer to value to count
  _comparator:     comparison function
Return:
  Number of occurrences, or 0 if not found or parameters invalid
*/
size_t d_circular_array_count_value(
    const struct dj_circular_array* _circular_array,
    const void*                     _value,
    fn_comparator                   _comparator
)
{
    size_t      i;
    size_t      physical_idx;
    size_t      count;
    const char* elem_ptr;

    if ( (!_circular_array) ||
         (!_value)          ||
         (!_comparator) )
    {
        return 0;
    }

    count = 0;

    for (i = 0; i < _circular_array->count; i++)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i);
        elem_ptr = (const char*)_circular_array->elements +
                   (physical_idx * _circular_array->element_size);

        if (_comparator(elem_ptr, _value) == 0)
        {
            count++;
        }
    }

    return count;
}


// =============================================================================
// conversion functions
// =============================================================================

/*
d_circular_array_to_linear_array
  Creates a new linear array containing copies of all elements.

Parameter(s):
  _circular_array: pointer to circular array
  _out:            receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to newly allocated array, or
  NULL for an empty ring; NULL_ARGUMENT if _circular_array or _out is NULL;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_circular_array_to_linear_array(
    const struct dj_circular_array* _circular_array,
    void**                          _out
)
{
    void*       result;
    size_t      i;
    size_t      physical_idx;
    const char* src;
    char*       dest;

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

    result = malloc(bytes);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    dest = (char*)result;
    src  = (const char*)_circular_array->elements;

    for (i = 0; i < _circular_array->count; i++)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i);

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

Parameter(s):
  _circular_array: pointer to circular array
  _destination:    pointer to destination buffer
  _dest_capacity:  capacity of destination in elements
Return:
  D_CONTAINER_STATUS_OK if copied successfully; NULL_ARGUMENT if
  _circular_array or _destination is NULL; INDEX_RANGE if an index or a range
  is past the end.
*/
dj_container_status_t d_circular_array_copy_to(
    const struct dj_circular_array* _circular_array,
    void*                           _destination,
    size_t                          _dest_capacity
)
{
    size_t      i;
    size_t      physical_idx;
    const char* src;
    char*       dest;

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

    dest = (char*)_destination;
    src  = (const char*)_circular_array->elements;

    for (i = 0; i < _circular_array->count; i++)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i);

        d_memcpy(dest + (i * _circular_array->element_size),
                 src + (physical_idx * _circular_array->element_size),
                 _circular_array->element_size);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// iteration helpers
// =============================================================================

/*
d_circular_array_foreach
  Applies a function to each element in order (front to back).

Parameter(s):
  _circular_array: pointer to circular array
  _apply_fn:       function to apply to each element
Return:
  none.
*/
void d_circular_array_foreach(
    struct dj_circular_array* _circular_array,
    fn_apply                  _apply_fn
)
{
    size_t i;
    size_t physical_idx;
    void*  elem_ptr;

    if ( (!_circular_array) ||
         (!_apply_fn) )
    {
        return;
    }

    for (i = 0; i < _circular_array->count; i++)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i);
        elem_ptr = (char*)_circular_array->elements +
                   (physical_idx * _circular_array->element_size);

        _apply_fn(elem_ptr);
    }

    return;
}

/*
d_circular_array_foreach_reverse
  Applies a function to each element in reverse order (back to front).

Parameter(s):
  _circular_array: pointer to circular array
  _apply_fn:       function to apply to each element
Return:
  none.
*/
void d_circular_array_foreach_reverse(
    struct dj_circular_array* _circular_array,
    fn_apply                  _apply_fn
)
{
    size_t i;
    size_t physical_idx;
    void*  elem_ptr;

    if ( (!_circular_array) ||
         (!_apply_fn) )
    {
        return;
    }

    for (i = _circular_array->count; i > 0; i--)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i - 1);
        elem_ptr = (char*)_circular_array->elements +
                   (physical_idx * _circular_array->element_size);

        _apply_fn(elem_ptr);
    }

    return;
}

// =============================================================================
// utility functions
// =============================================================================

/*
d_circular_array_sort
  Sorts the elements using the provided comparator.
Note: This linearizes the buffer as a side effect.

Parameter(s):
  _circular_array: pointer to circular array
  _comparator:     comparison function
Return:
  none.
*/
void d_circular_array_sort(
    struct dj_circular_array* _circular_array,
    fn_comparator             _comparator
)
{
    if ( (!_circular_array) ||
         (!_comparator)     ||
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

Parameter(s):
  _circular_array: pointer to circular array
Return:
  D_CONTAINER_STATUS_OK if linearized successfully; NULL_ARGUMENT if
  _circular_array is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a
  size computed from a count does not fit.
*/
dj_container_status_t d_circular_array_linearize(
    struct dj_circular_array* _circular_array
)
{
    void*       temp;
    size_t      i;
    size_t      physical_idx;
    const char* src;
    char*       dest;

    if (!_circular_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // already linearized
    if ( (_circular_array->head == 0)         ||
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
    temp = malloc(bytes);

    // ensure that memory allocation was successful
    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    src  = (const char*)_circular_array->elements;
    dest = (char*)temp;

    // copy elements in logical order to temp
    for (i = 0; i < _circular_array->count; i++)
    {
        physical_idx = d_circular_array_internal_get_physical_index(
                           _circular_array, i);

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
    _circular_array->tail = (_circular_array->count == _circular_array->capacity)
                            ? 0
                            : _circular_array->count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// memory management
// =============================================================================

/*
d_circular_array_free
  Deallocates all memory associated with the circular array.

Parameter(s):
  _circular_array: pointer to circular array to free. May be NULL.
Return:
  none.
*/
void d_circular_array_free(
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

Parameter(s):
  _circular_array: pointer to circular array to free. May be NULL.
  _free_fn:        function to call for each element. May be NULL.
Return:
  none.
*/
void d_circular_array_free_deep(
    struct dj_circular_array* _circular_array,
    fn_free                   _free_fn
)
{
    size_t i;
    size_t physical_idx;
    void*  elem_ptr;

    if (_circular_array)
    {
        if ( (_free_fn)                       &&
             (_circular_array->elements)      &&
             (_circular_array->count > 0) )
        {
            for (i = 0; i < _circular_array->count; i++)
            {
                physical_idx = d_circular_array_internal_get_physical_index(
                                   _circular_array, i);
                elem_ptr = (char*)_circular_array->elements +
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
