/*******************************************************************************
* djinterp [c][container]                                               vector.c
*
* TBA
*
*
* path:      /src/djinterp/c/container/vector/vector.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/vector/vector.h"  // corresponding header


//==============================================================================
// 1.  CONSTRUCTOR FUNCTIONS
//==============================================================================

/*
d_vector_new
  Creates a new generic `dj_vector` with the specified element size and initial
capacity.
*/
dj_container_status_t
d_vector_new(
    size_t             _element_size,
    size_t             _initial_capacity,
    struct dj_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    struct dj_vector* result = malloc(sizeof(struct dj_vector));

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
                                                        _element_size,
                                                        _initial_capacity);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements     = elements;
    result->element_size = _element_size;
    result->count        = count;
    result->capacity     = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_new_default
  Creates a new generic vector with the specified element size and default
initial capacity.
*/
dj_container_status_t
d_vector_new_default(
    size_t             _element_size,
    struct dj_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_vector_new(_element_size,
                        D_VECTOR_DEFAULT_CAPACITY,
                        _out);
}

/*
d_vector_new_from_array
  Creates a new generic vector initialized with elements from a source array.
*/
dj_container_status_t
d_vector_new_from_array(
    size_t             _element_size,
    const void*        _source,
    size_t             _count,
    struct dj_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ( (!_source) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_vector* result = malloc(sizeof(struct dj_vector));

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
                                       _element_size,
                                       _source,
                                       _count);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements     = elements;
    result->element_size = _element_size;
    result->count        = count;
    result->capacity     = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_new_from_args
  Creates a new generic vector initialized with variadic arguments.
*/
dj_container_status_t
d_vector_new_from_args(
    size_t             _element_size,
    size_t             _arg_count,
    struct dj_vector** _out,
    ...
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    struct dj_vector* result = malloc(sizeof(struct dj_vector));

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
                                                                  _element_size,
                                                                  _arg_count,
                                                                  args);

    if (d_container_failed(status))
    {
        va_end(args);
        free(result);

        return status;
    }

    va_end(args);

    result->elements     = elements;
    result->element_size = _element_size;
    result->count        = count;
    result->capacity     = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_new_copy
  Creates a new generic vector as a copy of an existing vector.
*/
dj_container_status_t
d_vector_new_copy(
    const struct dj_vector* _other,
    struct dj_vector**      _out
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

    struct dj_vector* result = malloc(sizeof(struct dj_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    dj_container_status_t status = d_vector_common_init_copy(
                                       &elements,
                                       &count,
                                       &capacity,
                                       _other->element_size,
                                       _other->elements,
                                       _other->count,
                                       _other->capacity);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements     = elements;
    result->element_size = _other->element_size;
    result->count        = count;
    result->capacity     = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_new_fill
  Creates a new generic vector filled with a specified value.
*/
dj_container_status_t
d_vector_new_fill(
    size_t             _element_size,
    size_t             _count,
    const void*        _value,
    struct dj_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    struct dj_vector* result = malloc(sizeof(struct dj_vector));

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
                                                             _element_size,
                                                             _count,
                                                             _value);

    if (d_container_failed(status))
    {
        free(result);

        return status;
    }

    result->elements     = elements;
    result->element_size = _element_size;
    result->count        = count;
    result->capacity     = capacity;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 2.  CAPACITY MANAGEMENT FUNCTIONS
//==============================================================================

/*
d_vector_reserve
  Reserves storage for at least the specified number of elements.
*/
dj_container_status_t
d_vector_reserve(
    struct dj_vector* _vector,
    size_t            _new_capacity
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_reserve(&_vector->elements,
                                   _vector->count,
                                   &_vector->capacity,
                                   _vector->element_size,
                                   _new_capacity);
}

/*
d_vector_shrink_to_fit
  Reduces capacity to match the current count.
*/
dj_container_status_t
d_vector_shrink_to_fit(
    struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_shrink_to_fit(&_vector->elements,
                                         _vector->count,
                                         &_vector->capacity,
                                         _vector->element_size);
}

/*
d_vector_ensure_capacity
  Ensures the vector has at least the required capacity.
*/
dj_container_status_t
d_vector_ensure_capacity(
    struct dj_vector* _vector,
    size_t            _required
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_ensure_capacity(&_vector->elements,
                                           _vector->count,
                                           &_vector->capacity,
                                           _vector->element_size,
                                           _required);
}

/*
d_vector_grow
  Grows the vector's capacity using the default growth factor.
*/
dj_container_status_t
d_vector_grow(
    struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_grow(&_vector->elements,
                                _vector->count,
                                &_vector->capacity,
                                _vector->element_size);
}

/*
d_vector_maybe_shrink
  Shrinks the vector's capacity if usage is below the shrink threshold.
*/
dj_container_status_t
d_vector_maybe_shrink(
    struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_maybe_shrink(&_vector->elements,
                                        _vector->count,
                                        &_vector->capacity,
                                        _vector->element_size);
}

/*
d_vector_available
  Returns the number of elements that can be added without reallocation.
*/
size_t
d_vector_available(
    const struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return 0;
    }

    return d_vector_common_available(_vector->count,
                                     _vector->capacity);
}


//==============================================================================
// 3.  ELEMENT MANIPULATION FUNCTIONS
//==============================================================================

/*
d_vector_push_back
  Appends an element to the end of the vector.
*/
dj_container_status_t
d_vector_push_back(
    struct dj_vector* _vector,
    const void*       _value
)
{
    if ( (!_vector) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_push_back(&_vector->elements,
                                     &_vector->count,
                                     &_vector->capacity,
                                     _vector->element_size,
                                     _value);
}

/*
d_vector_push_front
  Prepends an element to the beginning of the vector.
*/
dj_container_status_t
d_vector_push_front(
    struct dj_vector* _vector,
    const void*       _value
)
{
    if ( (!_vector) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_push_front(&_vector->elements,
                                      &_vector->count,
                                      &_vector->capacity,
                                      _vector->element_size,
                                      _value);
}

/*
d_vector_pop_back
  Removes and optionally returns the last element from the vector.
*/
dj_container_status_t
d_vector_pop_back(
    struct dj_vector* _vector,
    void*             _out_value
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    return d_vector_common_pop_back(_vector->elements,
                                    &_vector->count,
                                    _vector->element_size,
                                    _out_value);
}

/*
d_vector_pop_front
  Removes and optionally returns the first element from the vector.
*/
dj_container_status_t
d_vector_pop_front(
    struct dj_vector* _vector,
    void*             _out_value
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    return d_vector_common_pop_front(_vector->elements,
                                     &_vector->count,
                                     _vector->element_size,
                                     _out_value);
}

/*
d_vector_insert_element
  Inserts an element at the specified index.
*/
dj_container_status_t
d_vector_insert_element(
    struct dj_vector* _vector,
    dj_index          _index,
    const void*       _value
)
{
    if ( (!_vector) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_insert_element(&_vector->elements,
                                          &_vector->count,
                                          &_vector->capacity,
                                          _vector->element_size,
                                          _index,
                                          _value);
}

/*
d_vector_insert_elements
  Inserts multiple elements at the specified index.
*/
dj_container_status_t
d_vector_insert_elements(
    struct dj_vector* _vector,
    dj_index          _index,
    const void*       _source,
    size_t            _count
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_insert_elements(&(_vector->elements),
                                           &(_vector->count),
                                           &(_vector->capacity),
                                           _vector->element_size,
                                           _index,
                                           _source,
                                           _count);
}

/*
d_vector_erase
  Removes the element at the specified index.
*/
dj_container_status_t
d_vector_erase(
    struct dj_vector* _vector,
    dj_index          _index
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_erase(_vector->elements,
                                 &_vector->count,
                                 _vector->element_size,
                                 _index);
}

/*
d_vector_erase_through
  Removes elements in the specified index range [_start, _end].
*/
dj_container_status_t
d_vector_erase_through(
    struct dj_vector* _vector,
    dj_index          _start,
    dj_index          _end
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_erase_through(_vector->elements,
                                         &_vector->count,
                                         _vector->element_size,
                                         _start,
                                         _end);
}

/*
d_vector_clear
  Removes all elements from the vector without deallocating storage.
*/
void
d_vector_clear(
    struct dj_vector* _vector
)
{
    if (_vector)
    {
        _vector->count = 0;
    }

    return;
}


//==============================================================================
// 4.  APPEND/PREPEND FUNCTIONS
//==============================================================================

/*
d_vector_append_element
  Appends a single element to the end of the vector.
*/
dj_container_status_t
d_vector_append_element(
    struct dj_vector* _vector,
    const void*       _element
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_append_element(&_vector->elements,
                                          &_vector->count,
                                          &_vector->capacity,
                                          _vector->element_size,
                                          _element);
}

/*
d_vector_append_elements
  Appends multiple elements to the end of the vector.
*/
dj_container_status_t
d_vector_append_elements(
    struct dj_vector* _vector,
    const void*       _source,
    size_t            _count
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_append_elements(&(_vector->elements),
                                           &(_vector->count),
                                           &(_vector->capacity),
                                           _vector->element_size,
                                           _source,
                                           _count);
}

/*
d_vector_append_vector
  Appends all elements from a source vector to the destination vector.
*/
dj_container_status_t
d_vector_append_vector(
    struct dj_vector*       _destination,
    const struct dj_vector* _source
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // elements of different sizes cannot be mixed
    if (_destination->element_size != _source->element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_vector_append_elements(_destination,
                                    _source->elements,
                                    _source->count);
}

/*
d_vector_prepend_element
  Prepends a single element to the beginning of the vector.
*/
dj_container_status_t
d_vector_prepend_element(
    struct dj_vector* _vector,
    const void*       _element
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_prepend_element(&(_vector->elements),
                                           &(_vector->count),
                                           &(_vector->capacity),
                                           _vector->element_size,
                                           _element);
}

/*
d_vector_prepend_elements
  Prepends multiple elements to the beginning of the vector.
*/
dj_container_status_t
d_vector_prepend_elements(
    struct dj_vector* _vector,
    const void*       _source,
    size_t            _count
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_prepend_elements(&(_vector->elements),
                                            &(_vector->count),
                                            &(_vector->capacity),
                                            _vector->element_size,
                                            _source,
                                            _count);
}

/*
d_vector_prepend_vector
  Prepends all elements from a source vector to the destination vector.
*/
dj_container_status_t
d_vector_prepend_vector(
    struct dj_vector*       _destination,
    const struct dj_vector* _source
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // elements of different sizes cannot be mixed
    if (_destination->element_size != _source->element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_vector_prepend_elements(_destination,
                                     _source->elements,
                                     _source->count);
}


//==============================================================================
// 5.  RESIZE FUNCTIONS
//==============================================================================

/*
d_vector_resize
  Resizes the vector to contain exactly _new_count elements. New elements are
zero-initialized.
*/
dj_container_status_t
d_vector_resize(
    struct dj_vector* _vector,
    size_t            _new_count
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_resize(&_vector->elements,
                                  &_vector->count,
                                  &_vector->capacity,
                                  _vector->element_size,
                                  _new_count);
}

/*
d_vector_resize_fill
  Resizes the vector to contain exactly _new_count elements. New elements are
initialized to the specified fill value.
*/
dj_container_status_t
d_vector_resize_fill(
    struct dj_vector* _vector,
    size_t            _new_count,
    const void*       _fill_value
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_resize_fill(&_vector->elements,
                                       &_vector->count,
                                       &_vector->capacity,
                                       _vector->element_size,
                                       _new_count,
                                       _fill_value);
}


//==============================================================================
// 6.  ACCESS FUNCTIONS
//==============================================================================

/*
d_vector_at
  Returns a pointer to the element at the specified index.
*/
dj_container_status_t
d_vector_at(
    const struct dj_vector* _vector,
    dj_index                _index,
    void**                  _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    return d_vector_common_at(_vector->elements,
                              _vector->count,
                              _vector->element_size,
                              _index,
                              _out);
}

/*
d_vector_front
  Returns a pointer to the first element in the vector.
*/
dj_container_status_t
d_vector_front(
    const struct dj_vector* _vector,
    void**                  _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    return d_vector_common_front(_vector->elements,
                                 _vector->count,
                                 _out);
}

/*
d_vector_back
  Returns a pointer to the last element in the vector.
*/
dj_container_status_t
d_vector_back(
    const struct dj_vector* _vector,
    void**                  _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    return d_vector_common_back(_vector->elements,
                                _vector->count,
                                _vector->element_size,
                                _out);
}

/*
d_vector_data
  Returns a pointer to the underlying array data.
*/
dj_container_status_t
d_vector_data(
    const struct dj_vector* _vector,
    void**                  _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_data(_vector->elements,
                                _out);
}

/*
d_vector_get
  Copies the element at the specified index to the output buffer.
*/
dj_container_status_t
d_vector_get(
    const struct dj_vector* _vector,
    dj_index                _index,
    void*                   _out_value
)
{
    if ( (!_vector) ||
         (!_out_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    void* elem_ptr = NULL;

    dj_container_status_t status = d_vector_common_at(_vector->elements,
                                                      _vector->count,
                                                      _vector->element_size,
                                                      _index,
                                                      &elem_ptr);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_out_value,
             elem_ptr,
             _vector->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_set
  Sets the element at the specified index to a new value.
*/
dj_container_status_t
d_vector_set(
    struct dj_vector* _vector,
    dj_index          _index,
    const void*       _value
)
{
    if ( (!_vector) ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    void* elem_ptr = NULL;

    dj_container_status_t status = d_vector_common_at(_vector->elements,
                                                      _vector->count,
                                                      _vector->element_size,
                                                      _index,
                                                      &elem_ptr);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(elem_ptr,
             _value,
             _vector->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 7.  QUERY FUNCTIONS
//==============================================================================

/*
d_vector_is_empty
  Checks if the vector contains no elements.
*/
dj_container_status_t
d_vector_is_empty(
    const struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_is_empty(_vector->count);
}

/*
d_vector_is_full
  Checks if the vector's count equals its capacity.
*/
dj_container_status_t
d_vector_is_full(
    const struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_is_full(_vector->count,
                                   _vector->capacity);
}

/*
d_vector_size
  Returns the number of elements in the vector.
*/
size_t
d_vector_size(
    const struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return 0;
    }

    return d_vector_common_size(_vector->count);
}

/*
d_vector_capacity
  Returns the current capacity of the vector.
*/
size_t
d_vector_capacity(
    const struct dj_vector* _vector
)
{
    return (_vector)
        ? d_vector_common_capacity(_vector->capacity)
        : 0;
}

/*
d_vector_element_size
  Returns the size in bytes of each element.
*/
size_t
d_vector_element_size(
    const struct dj_vector* _vector
)
{
    return (_vector)
        ? _vector->element_size
        : 0;
}


//==============================================================================
// 8.  SEARCH FUNCTIONS
//==============================================================================

/*
d_vector_find
  Finds the first occurrence of a value using a comparator function.
*/
dj_container_status_t
d_vector_find(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator,
    size_t*                 _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if ( (!_vector) ||
         (!_comparator) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_array_common_find(_vector->elements,
                               _vector->count,
                               _vector->element_size,
                               _value,
                               _comparator,
                               _out);
}

/*
d_vector_find_last
  Finds the last occurrence of a value using a comparator function.
*/
dj_container_status_t
d_vector_find_last(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator,
    size_t*                 _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const char* elem_ptr = (const char*)_vector->elements;

    for (size_t i = _vector->count; i > 0; i--)
    {
        if (_comparator(elem_ptr + ((i - 1) * _vector->element_size),
                        _value) == 0)
        {
            *_out = (size_t)(i - 1);

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_vector_contains
  Checks if the vector contains a value using a comparator function.
*/
dj_container_status_t
d_vector_contains(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator
)
{
    size_t found_index = 0;

    return d_vector_find(_vector,
                         _value,
                         _comparator,
                         &found_index);
}

/*
d_vector_count_value
  Counts occurrences of a value using a comparator function.
*/
size_t
d_vector_count_value(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator
)
{
    if ( (!_vector)     ||
         (!_comparator) )
    {
        return 0;
    }

    const char* elem_ptr = (const char*)_vector->elements;

    size_t count = 0;

    for (size_t i = 0; i < _vector->count; i++)
    {
        if (_comparator(elem_ptr + (i * _vector->element_size),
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
d_vector_swap
  Swaps two elements in the vector.
*/
dj_container_status_t
d_vector_swap(
    struct dj_vector* _vector,
    dj_index          _index_a,
    dj_index          _index_b
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an empty vector has no index to swap
    if (!_vector->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    return d_vector_common_swap(_vector->elements,
                                _vector->count,
                                _vector->element_size,
                                _index_a,
                                _index_b);
}

/*
d_vector_reverse
  Reverses the order of elements in the vector.
*/
dj_container_status_t
d_vector_reverse(
    struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_array_common_reverse(_vector->elements,
                                  _vector->count,
                                  _vector->element_size);
}

/*
d_vector_sort
  Sorts the elements in the vector using the provided comparator.
*/
void
d_vector_sort(
    struct dj_vector* _vector,
    fn_comparator     _comparator
)
{
    if ( (!_vector)     ||
         (!_comparator) )
    {
        return;
    }

    d_array_common_sort(_vector->elements,
                        _vector->count,
                        _vector->element_size,
                        _comparator);

    return;
}

/*
d_vector_copy_to
  Copies the vector's elements to a destination buffer.
*/
dj_container_status_t
d_vector_copy_to(
    const struct dj_vector* _vector,
    void*                   _destination,
    size_t                  _dest_capacity
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an empty vector copies nothing
    if (!_vector->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_vector_common_copy_to(_vector->elements,
                                   _vector->count,
                                   _vector->element_size,
                                   _destination,
                                   _dest_capacity);
}


//==============================================================================
// 10.  DESTRUCTOR FUNCTIONS
//==============================================================================

/*
d_vector_free
  Deallocates a vector and its internal storage.
*/
void
d_vector_free(
    struct dj_vector* _vector
)
{
    if (_vector)
    {
        d_vector_common_free_elements(_vector->elements);

        free(_vector);
    }

    return;
}

/*
d_vector_free_deep
  Deallocates a vector, its internal storage, and all pointed-to objects. This
function treats each element as a pointer and frees what it points to.
*/
void
d_vector_free_deep(
    struct dj_vector* _vector,
    fn_free           _free_fn
)
{
    if ( (_vector) &&
         (_free_fn) )
    {
        // only valid for pointer-sized elements
        if ( (_vector->elements)                       &&
             (_vector->element_size == sizeof(void*)) )
        {
            void** elements = (void**)_vector->elements;

            for (size_t i = 0; i < _vector->count; i++)
            {
                if (elements[i])
                {
                    _free_fn(elements[i]);
                }
            }
        }

        d_vector_common_free_elements(_vector->elements);

        free(_vector);
    }

    return;
}
