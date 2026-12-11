/*******************************************************************************
* djinterp [c][container]                                           ptr_vector.c
*
* TBA
*
*
* path:      /src/djinterp/c/container/vector/ptr_vector.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // corresponding header


//==============================================================================
// 1.  CONSTRUCTOR FUNCTIONS
//==============================================================================

/*
d_ptr_vector_new
  Creates a new pointer vector with the specified initial capacity.
*/
dj_container_status_t
d_ptr_vector_new(
    size_t                 _initial_capacity,
    struct dj_ptr_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    struct dj_ptr_vector* result = (struct dj_ptr_vector*)malloc(
                                       sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    dj_container_status_t status = d_vector_common_init(&elements,
                                                        &count,
                                                        &capacity,
                                                        sizeof(void*),
                                                        _initial_capacity);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements = (void**)elements;
    result->count    = count;
    result->capacity = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_new_default
  Creates a new pointer vector with the default initial capacity.
*/
dj_container_status_t
d_ptr_vector_new_default(
    struct dj_ptr_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_ptr_vector_new(D_VECTOR_DEFAULT_CAPACITY,
                            _out);
}

/*
d_ptr_vector_new_from_array
  Creates a new pointer vector initialized with pointers from a source array.
*/
dj_container_status_t
d_ptr_vector_new_from_array(
    const void**           _source,
    size_t                 _count,
    struct dj_ptr_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_source) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_ptr_vector* result = (struct dj_ptr_vector*)malloc(
                                       sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    dj_container_status_t status = d_vector_common_init_from_array(
                                       &elements,
                                       &count,
                                       &capacity,
                                       sizeof(void*),
                                       _source,
                                       _count);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements = (void**)elements;
    result->count    = count;
    result->capacity = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_new_from_args
  Creates a new pointer vector initialized with variadic pointer arguments.
*/
dj_container_status_t
d_ptr_vector_new_from_args(
    size_t                 _arg_count,
    struct dj_ptr_vector** _out,
    ...
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    struct dj_ptr_vector* result = (struct dj_ptr_vector*)malloc(
                                       sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    va_list args;

    va_start(args,
             _out);

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    dj_container_status_t status = d_vector_common_init_from_args(&elements,
                                                                  &count,
                                                                  &capacity,
                                                                  sizeof(void*),
                                                                  _arg_count,
                                                                  args);

    if (d_container_failed(status))
    {
        va_end(args);
        free(result);

        return status;
    }

    va_end(args);

    result->elements = (void**)elements;
    result->count    = count;
    result->capacity = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_new_copy
  Creates a new pointer vector as a shallow copy of an existing pointer vector.
*/
dj_container_status_t
d_ptr_vector_new_copy(
    const struct dj_ptr_vector* _other,
    struct dj_ptr_vector**      _out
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

    struct dj_ptr_vector* result = (struct dj_ptr_vector*)malloc(
                                       sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    dj_container_status_t status = d_vector_common_init_copy(&elements,
                                                             &count,
                                                             &capacity,
                                                             sizeof(void*),
                                                             _other->elements,
                                                             _other->count,
                                                             _other->capacity);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements = (void**)elements;
    result->count    = count;
    result->capacity = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_new_fill
  Creates a new pointer vector filled with a specified pointer value.
*/
dj_container_status_t
d_ptr_vector_new_fill(
    size_t                 _count,
    void*                  _value,
    struct dj_ptr_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    struct dj_ptr_vector* result = (struct dj_ptr_vector*)malloc(
                                       sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    dj_container_status_t status = d_vector_common_init_fill(&elements,
                                                             &count,
                                                             &capacity,
                                                             sizeof(void*),
                                                             _count,
                                                             &_value);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements = (void**)elements;
    result->count    = count;
    result->capacity = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_new_merge
  Creates a new pointer vector by merging multiple pointer vectors.
*/
dj_container_status_t
d_ptr_vector_new_merge(
    size_t                 _count,
    struct dj_ptr_vector** _out,
    ...
)
{
    size_t i = 0;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_count == 0)
    {
        return d_ptr_vector_new_default(_out);
    }

    // first pass: calculate total size needed
    va_list args;

    va_start(args,
             _out);

    struct dj_ptr_vector* current     = NULL;
    size_t                total_count = 0;

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_ptr_vector*);

        if (current)
        {
            total_count += current->count;
        }
    }

    va_end(args);

    struct dj_ptr_vector* result = NULL;

    dj_container_status_t status = d_ptr_vector_new(total_count,
                                                    &result);

    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: copy all elements
    va_start(args,
             _out);

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_ptr_vector*);

        if ( (current)              &&
             (current->count > 0)   &&
             (current->elements) )
        {
            status = d_ptr_vector_append(result,
                                         (const void**)current->elements,
                                         current->count);

            if (d_container_failed(status))
            {
                va_end(args);
                d_ptr_vector_free(result);

                return status;
            }
        }
    }

    va_end(args);

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 2.  CAPACITY MANAGEMENT FUNCTIONS
//==============================================================================

/*
d_ptr_vector_reserve
  Reserves storage for at least the specified number of pointers.
*/
dj_container_status_t
d_ptr_vector_reserve(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_capacity
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_reserve(
                                       &elements,
                                       _ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _new_capacity);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_shrink_to_fit
  Reduces capacity to match the current count.
*/
dj_container_status_t
d_ptr_vector_shrink_to_fit(
    struct dj_ptr_vector* _ptr_vector
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_shrink_to_fit(
                                       &elements,
                                       _ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*));

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_ensure_capacity
  Ensures the vector has at least the required capacity.
*/
dj_container_status_t
d_ptr_vector_ensure_capacity(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _required
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_ensure_capacity(
                                       &elements,
                                       _ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _required);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_available
  Returns the number of pointers that can be added without reallocation.
*/
size_t
d_ptr_vector_available(
    const struct dj_ptr_vector* _ptr_vector
)
{
    if (!_ptr_vector)
    {
        return 0;
    }

    return d_vector_common_available(_ptr_vector->count,
                                     _ptr_vector->capacity);
}


//==============================================================================
// 3.  ELEMENT MANIPULATION FUNCTIONS
//==============================================================================

/*
d_ptr_vector_push_back
  Appends a pointer to the end of the vector.
*/
dj_container_status_t
d_ptr_vector_push_back(
    struct dj_ptr_vector* _ptr_vector,
    void*                 _value
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_push_back(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       &_value);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_push_front
  Prepends a pointer to the beginning of the vector.
*/
dj_container_status_t
d_ptr_vector_push_front(
    struct dj_ptr_vector* _ptr_vector,
    void*                 _value
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_push_front(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       &_value);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_pop_back
  Removes and returns the last pointer from the vector.
*/
dj_container_status_t
d_ptr_vector_pop_back(
    struct dj_ptr_vector* _ptr_vector,
    void**                _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    void* result = NULL;

    dj_container_status_t status = d_vector_common_pop_back(
                                       _ptr_vector->elements,
                                       &_ptr_vector->count,
                                       sizeof(void*),
                                       &result);

    if (d_container_failed(status))
    {
        return status;
    }

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_pop_front
  Removes and returns the first pointer from the vector.
*/
dj_container_status_t
d_ptr_vector_pop_front(
    struct dj_ptr_vector* _ptr_vector,
    void**                _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    void* result = NULL;

    dj_container_status_t status = d_vector_common_pop_front(
                                       _ptr_vector->elements,
                                       &_ptr_vector->count,
                                       sizeof(void*),
                                       &result);

    if (d_container_failed(status))
    {
        return status;
    }

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_insert
  Inserts a pointer at the specified index.
*/
dj_container_status_t
d_ptr_vector_insert(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void*                 _value
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_insert_element(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _index,
                                       &_value);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_insert_range
  Inserts multiple pointers at the specified index.
*/
dj_container_status_t
d_ptr_vector_insert_range(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    const void**          _source,
    size_t                _count
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_insert_elements(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _index,
                                       _source,
                                       _count);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_erase
  Removes the pointer at the specified index without returning it.
*/
dj_container_status_t
d_ptr_vector_erase(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_erase(_ptr_vector->elements,
                                 &_ptr_vector->count,
                                 sizeof(void*),
                                 _index);
}

/*
d_ptr_vector_erase_through
  Removes pointers in the specified index range [_start, _end].
*/
dj_container_status_t
d_ptr_vector_erase_through(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _start,
    dj_index              _end
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_erase_through(_ptr_vector->elements,
                                         &_ptr_vector->count,
                                         sizeof(void*),
                                         _start,
                                         _end);
}

/*
d_ptr_vector_remove
  Removes and returns the pointer at the specified index.
*/
dj_container_status_t
d_ptr_vector_remove(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void**                _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t actual_idx = 0;

    // convert negative index to positive
    if (!d_index_convert_safe(_index,
                              _ptr_vector->count,
                              &actual_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // save the pointer before erasing
    void* result = _ptr_vector->elements[actual_idx];

    // erase the element
    dj_container_status_t status = d_vector_common_erase(_ptr_vector->elements,
                                                         &_ptr_vector->count,
                                                         sizeof(void*),
                                                         (dj_index)actual_idx);

    if (d_container_failed(status))
    {
        return status;
    }

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_clear
  Removes all pointers from the vector without deallocating storage.
*/
void
d_ptr_vector_clear(
    struct dj_ptr_vector* _ptr_vector
)
{
    if (_ptr_vector)
    {
        _ptr_vector->count = 0;
    }

    return;
}


//==============================================================================
// 4.  APPEND/EXTEND FUNCTIONS
//==============================================================================

/*
d_ptr_vector_append
  Appends multiple pointers to the end of the vector.
*/
dj_container_status_t
d_ptr_vector_append(
    struct dj_ptr_vector* _ptr_vector,
    const void**          _source,
    size_t                _count
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_append_elements(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _source,
                                       _count);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_append_vector
  Appends all pointers from a source vector to the destination vector.
*/
dj_container_status_t
d_ptr_vector_append_vector(
    struct dj_ptr_vector*       _destination,
    const struct dj_ptr_vector* _source
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_ptr_vector_append(_destination,
                               (const void**)_source->elements,
                               _source->count);
}

/*
d_ptr_vector_prepend
  Prepends multiple pointers to the beginning of the vector.
*/
dj_container_status_t
d_ptr_vector_prepend(
    struct dj_ptr_vector* _ptr_vector,
    const void**          _source,
    size_t                _count
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_prepend_elements(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _source,
                                       _count);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_prepend_vector
  Prepends all pointers from a source vector to the destination vector.
*/
dj_container_status_t
d_ptr_vector_prepend_vector(
    struct dj_ptr_vector*       _destination,
    const struct dj_ptr_vector* _source
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_ptr_vector_prepend(_destination,
                                (const void**)_source->elements,
                                _source->count);
}


//==============================================================================
// 5.  RESIZE FUNCTIONS
//==============================================================================

/*
d_ptr_vector_resize
  Resizes the vector to contain exactly _new_count pointers. New pointers are
initialized to NULL.
*/
dj_container_status_t
d_ptr_vector_resize(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_count
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_resize(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_resize_fill
  Resizes the vector to contain exactly _new_count pointers. New pointers are
initialized to the specified fill value.
*/
dj_container_status_t
d_ptr_vector_resize_fill(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_count,
    void*                 _fill_value
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* elements = (void*)_ptr_vector->elements;

    dj_container_status_t status = d_vector_common_resize_fill(
                                       &elements,
                                       &_ptr_vector->count,
                                       &_ptr_vector->capacity,
                                       sizeof(void*),
                                       _new_count,
                                       &_fill_value);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 6.  ACCESS FUNCTIONS
//==============================================================================

/*
d_ptr_vector_at
  Returns the pointer at the specified index.
*/
dj_container_status_t
d_ptr_vector_at(
    const struct dj_ptr_vector* _ptr_vector,
    dj_index                    _index,
    void**                      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t actual_idx = 0;

    if (!d_index_convert_safe(_index,
                              _ptr_vector->count,
                              &actual_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_out = _ptr_vector->elements[actual_idx];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_front
  Returns the first pointer in the vector.
*/
dj_container_status_t
d_ptr_vector_front(
    const struct dj_ptr_vector* _ptr_vector,
    void**                      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = _ptr_vector->elements[0];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_back
  Returns the last pointer in the vector.
*/
dj_container_status_t
d_ptr_vector_back(
    const struct dj_ptr_vector* _ptr_vector,
    void**                      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = _ptr_vector->elements[_ptr_vector->count - 1];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_data
  Returns a pointer to the underlying array of pointers.
*/
dj_container_status_t
d_ptr_vector_data(
    const struct dj_ptr_vector* _ptr_vector,
    void***                     _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = _ptr_vector->elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_get
  Returns the pointer at the specified index (alias for d_ptr_vector_at).
*/
dj_container_status_t
d_ptr_vector_get(
    const struct dj_ptr_vector* _ptr_vector,
    dj_index                    _index,
    void**                      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_ptr_vector_at(_ptr_vector,
                           _index,
                           _out);
}

/*
d_ptr_vector_set
  Sets the pointer at the specified index to a new value.
*/
dj_container_status_t
d_ptr_vector_set(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void*                 _value
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t actual_idx = 0;

    if (!d_index_convert_safe(_index,
                              _ptr_vector->count,
                              &actual_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    _ptr_vector->elements[actual_idx] = _value;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 7.  QUERY FUNCTIONS
//==============================================================================

/*
d_ptr_vector_is_empty
  Checks if the vector contains no pointers.
*/
dj_container_status_t
d_ptr_vector_is_empty(
    const struct dj_ptr_vector* _ptr_vector
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_ptr_vector->count == 0)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

/*
d_ptr_vector_is_full
  Checks if the vector's count equals its capacity.
*/
dj_container_status_t
d_ptr_vector_is_full(
    const struct dj_ptr_vector* _ptr_vector
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_is_full(_ptr_vector->count,
                                   _ptr_vector->capacity);
}

/*
d_ptr_vector_size
  Returns the number of pointers in the vector.
*/
size_t
d_ptr_vector_size(
    const struct dj_ptr_vector* _ptr_vector
)
{
    return _ptr_vector ? _ptr_vector->count : 0;
}

/*
d_ptr_vector_capacity
  Returns the current capacity of the vector.
*/
size_t
d_ptr_vector_capacity(
    const struct dj_ptr_vector* _ptr_vector
)
{
    return _ptr_vector ? _ptr_vector->capacity : 0;
}


//==============================================================================
// 8.  SEARCH FUNCTIONS
//==============================================================================

/*
d_ptr_vector_find
  Finds the first occurrence of a value using a comparator function.
*/
dj_container_status_t
d_ptr_vector_find(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator,
    size_t*                     _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    for (size_t i = 0; i < _ptr_vector->count; i++)
    {
        if (_comparator(_ptr_vector->elements[i],
                        _value) == 0)
        {
            *_out = (size_t)i;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_ptr_vector_find_last
  Finds the last occurrence of a value using a comparator function.
*/
dj_container_status_t
d_ptr_vector_find_last(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator,
    size_t*                     _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    for (size_t i = _ptr_vector->count; i > 0; i--)
    {
        if (_comparator(_ptr_vector->elements[i - 1],
                        _value) == 0)
        {
            *_out = (size_t)(i - 1);

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_ptr_vector_find_ptr
  Finds the first occurrence of a specific pointer by identity (address).
*/
dj_container_status_t
d_ptr_vector_find_ptr(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _ptr,
    size_t*                     _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    for (size_t i = 0; i < _ptr_vector->count; i++)
    {
        if (_ptr_vector->elements[i] == _ptr)
        {
            *_out = (size_t)i;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_ptr_vector_contains
  Checks if the vector contains a value using a comparator function.
*/
dj_container_status_t
d_ptr_vector_contains(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator
)
{
    size_t found_index = 0;

    return d_ptr_vector_find(_ptr_vector,
                             _value,
                             _comparator,
                             &found_index);
}

/*
d_ptr_vector_contains_ptr
  Checks if the vector contains a specific pointer by identity (address).
*/
dj_container_status_t
d_ptr_vector_contains_ptr(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _ptr
)
{
    size_t found_index = 0;

    return d_ptr_vector_find_ptr(_ptr_vector,
                                 _ptr,
                                 &found_index);
}

/*
d_ptr_vector_count_value
  Counts occurrences of a value using a comparator function.
*/
size_t
d_ptr_vector_count_value(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator
)
{
    if ( (!_ptr_vector) ||
         (!_comparator) )
    {
        return 0;
    }

    size_t count = 0;

    for (size_t i = 0; i < _ptr_vector->count; i++)
    {
        if (_comparator(_ptr_vector->elements[i],
                        _value) == 0)
        {
            count++;
        }
    }

    return count;
}


//==============================================================================
// 9.  UTILITY FUNCTIONS
//==============================================================================

/*
d_ptr_vector_swap
  Swaps two pointers in the vector.
*/
dj_container_status_t
d_ptr_vector_swap(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index_a,
    dj_index              _index_b
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t idx_a = 0;
    size_t idx_b = 0;

    if ( (!d_index_convert_safe(_index_a,
                                _ptr_vector->count,
                                &idx_a)) ||
         (!d_index_convert_safe(_index_b,
                                _ptr_vector->count,
                                &idx_b)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // same index: no swap needed
    if (idx_a == idx_b)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    void* temp = _ptr_vector->elements[idx_a];
    _ptr_vector->elements[idx_a] = _ptr_vector->elements[idx_b];
    _ptr_vector->elements[idx_b] = temp;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_reverse
  Reverses the order of pointers in the vector.
*/
dj_container_status_t
d_ptr_vector_reverse(
    struct dj_ptr_vector* _ptr_vector
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_array_common_reverse(_ptr_vector->elements,
                                  _ptr_vector->count,
                                  sizeof(void*));
}

/*
d_ptr_vector_sort
  Sorts the pointers in the vector using the provided comparator.
*/
void
d_ptr_vector_sort(
    struct dj_ptr_vector* _ptr_vector,
    fn_comparator         _comparator
)
{
    if ( (!_ptr_vector) ||
         (!_comparator) )
    {
        return;
    }

    d_array_common_sort(_ptr_vector->elements,
                        _ptr_vector->count,
                        sizeof(void*),
                        _comparator);

    return;
}

/*
d_ptr_vector_copy_to
  Copies the vector's pointers to a destination buffer.
*/
dj_container_status_t
d_ptr_vector_copy_to(
    const struct dj_ptr_vector* _ptr_vector,
    void**                      _destination,
    size_t                      _dest_capacity
)
{
    if ( (!_ptr_vector)  ||
         (!_destination) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_copy_to(_ptr_vector->elements,
                                   _ptr_vector->count,
                                   sizeof(void*),
                                   _destination,
                                   _dest_capacity);
}


//==============================================================================
// 10.  ITERATION HELPERS
//==============================================================================

/*
d_ptr_vector_foreach
  Applies a function to each pointer in the vector.
*/
void
d_ptr_vector_foreach(
    struct dj_ptr_vector* _ptr_vector,
    fn_apply              _apply_fn
)
{
    if ( (!_ptr_vector) ||
         (!_apply_fn) )
    {
        return;
    }

    for (size_t i = 0; i < _ptr_vector->count; i++)
    {
        _apply_fn(_ptr_vector->elements[i]);
    }

    return;
}


//==============================================================================
// 11.  DESTRUCTOR FUNCTIONS
//==============================================================================

/*
d_ptr_vector_free
  Deallocates a pointer vector and its internal storage. Does not free the
pointed-to objects.
*/
void
d_ptr_vector_free(
    struct dj_ptr_vector* _ptr_vector
)
{
    if (_ptr_vector)
    {
        if (_ptr_vector->elements)
        {
            free(_ptr_vector->elements);
        }

        free(_ptr_vector);
    }

    return;
}

/*
d_ptr_vector_free_deep
  Deallocates a pointer vector, its internal storage, and all pointed-to objects
using the provided free function.
*/
void
d_ptr_vector_free_deep(
    struct dj_ptr_vector* _ptr_vector,
    fn_free               _free_fn
)
{
    if ( (_ptr_vector) &&
         (_free_fn) )
    {
        if (_ptr_vector->elements)
        {
            for (size_t i = 0; i < _ptr_vector->count; i++)
            {
                if (_ptr_vector->elements[i])
                {
                    _free_fn(_ptr_vector->elements[i]);
                }
            }

            free(_ptr_vector->elements);
        }

        free(_ptr_vector);
    }

    return;
}

/*
d_ptr_vector_clear_deep
  Clears the vector and frees all pointed-to objects using the provided free
function. The vector itself remains valid and can be reused.
*/
void
d_ptr_vector_clear_deep(
    struct dj_ptr_vector* _ptr_vector,
    fn_free               _free_fn
)
{
    if ( (_ptr_vector) &&
         (_free_fn) )
    {
        if (_ptr_vector->elements)
        {
            for (size_t i = 0; i < _ptr_vector->count; i++)
            {
                if (_ptr_vector->elements[i])
                {
                    _free_fn(_ptr_vector->elements[i]);

                    _ptr_vector->elements[i] = NULL;
                }
            }
        }

        _ptr_vector->count = 0;
    }

    return;
}
