/*******************************************************************************
* djinterp [c][container]                                               vector.c
*
* TBA
*
*
* path:      /src/djinterp/c/container/vector/vector.c
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.09.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/vector/vector.h"


// =============================================================================
// constructor functions
// =============================================================================

/*
d_vector_new
  Creates a new generic `dj_vector` with the specified element size and initial
capacity.

Parameter(s):
  _element_size:     the size, in bytes, of each individual element.
  _initial_capacity: the initial capacity in number of elements.
  _out:              receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated dj_vector
  structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_new(
    size_t _element_size,
    size_t _initial_capacity,
    struct dj_vector** _out
)
{
    dj_container_status_t status;
    struct dj_vector* result;
    void*            elements;
    size_t           count;
    size_t           capacity;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    result = malloc(sizeof(struct dj_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init(&elements, &count, &capacity, _element_size, _initial_capacity);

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

Parameter(s):
  _element_size: size in bytes of each element
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated dj_vector
  structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an argument
  is outside its domain; NO_MEMORY if an allocation fails. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_vector_new_default(
    size_t _element_size,
    struct dj_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_vector_new(_element_size, D_VECTOR_DEFAULT_CAPACITY, _out);
}

/*
d_vector_new_from_array
  Creates a new generic vector initialized with elements from a source array.

Parameter(s):
  _element_size: size in bytes of each element
  _source:       pointer to array of elements to copy from
  _count:        number of elements in the source array
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated dj_vector
  structure containing copies of the source elements; NULL_ARGUMENT if
  _source or _out is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
  if an allocation fails; OVERFLOW if a size computed from a count does not
  fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_new_from_array(
    size_t      _element_size,
    const void* _source,
    size_t      _count,
    struct dj_vector** _out
)
{
    dj_container_status_t status;
    struct dj_vector* result;
    void*            elements;
    size_t           count;
    size_t           capacity;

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

    result = malloc(sizeof(struct dj_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init_from_array(&elements, &count, &capacity, _element_size, _source, _count);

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

Parameter(s):
  _element_size: size in bytes of each element
  _arg_count:    number of arguments that follow ...: variadic arguments to
                 initialize the vector with
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated dj_vector
  structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_new_from_args(
    size_t _element_size,
    size_t _arg_count,
    struct dj_vector** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_vector* result;
    void*            elements;
    size_t           count;
    size_t           capacity;
    va_list          args;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    result = malloc(sizeof(struct dj_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    va_start(args, _out);

    status = d_vector_common_init_from_args(&elements, &count, &capacity, _element_size, _arg_count, args);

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

Parameter(s):
  _other: pointer to the source `dj_vector` to copy from
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated dj_vector
  structure containing copies of the source elements; NULL_ARGUMENT if _other
  or _out is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_new_copy(
    const struct dj_vector* _other,
    struct dj_vector**      _out
)
{
    dj_container_status_t status;
    struct dj_vector* result;
    void*            elements;
    size_t           count;
    size_t           capacity;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    result = malloc(sizeof(struct dj_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init_copy(&elements, &count, &capacity, _other->element_size, _other->elements, _other->count, _other->capacity);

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

Parameter(s):
  _element_size: size in bytes of each element
  _count:        number of elements to create
  _value:        pointer to value to fill the vector with
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated dj_vector
  structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_new_fill(
    size_t      _element_size,
    size_t      _count,
    const void* _value,
    struct dj_vector** _out
)
{
    dj_container_status_t status;
    struct dj_vector* result;
    void*            elements;
    size_t           count;
    size_t           capacity;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    result = malloc(sizeof(struct dj_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init_fill(&elements, &count, &capacity, _element_size, _count, _value);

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


// =============================================================================
// capacity management functions
// =============================================================================

/*
d_vector_reserve
  Reserves storage for at least the specified number of elements.

Parameter(s):
  _vector:       pointer to the `dj_vector` to modify
  _new_capacity: minimum capacity to reserve
Return:
  D_CONTAINER_STATUS_OK if reservation was successful; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_reserve(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to shrink
Return:
  D_CONTAINER_STATUS_OK if shrink was successful; NULL_ARGUMENT if _vector is
  NULL; INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_shrink_to_fit(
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

Parameter(s):
  _vector:   pointer to the `dj_vector` to modify
  _required: minimum capacity required
Return:
  D_CONTAINER_STATUS_OK if sufficient capacity exists; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_ensure_capacity(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to grow
Return:
  D_CONTAINER_STATUS_OK if growth was successful; NULL_ARGUMENT if _vector is
  NULL; INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_grow(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to potentially shrink
Return:
  D_CONTAINER_STATUS_OK if operation completed (shrink may; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain.
*/
dj_container_status_t d_vector_maybe_shrink(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to query
Return:
  The number of available slots, or 0 if _vector is NULL.
*/
size_t d_vector_available(
    const struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return 0;
    }

    return d_vector_common_available(_vector->count, _vector->capacity);
}


// =============================================================================
// element manipulation functions
// =============================================================================

/*
d_vector_push_back
  Appends an element to the end of the vector.

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _value:  pointer to element value to append
Return:
  D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if _vector
  or _value is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_push_back(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _value:  pointer to element value to prepend
Return:
  D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if
  _vector or _value is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
  a count does not fit.
*/
dj_container_status_t d_vector_push_front(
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

Parameter(s):
  _vector:    pointer to the `dj_vector` to modify
  _out_value: optional pointer to receive the removed element (may be NULL)
Return:
  D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if _vector
  is NULL; INVALID_ARGUMENT if an argument is outside its domain; EMPTY if
  there is no element to give back.
*/
dj_container_status_t d_vector_pop_back(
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

Parameter(s):
  _vector:    pointer to the `dj_vector` to modify
  _out_value: optional pointer to receive the removed element (may be NULL)
Return:
  D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if _vector
  is NULL; INVALID_ARGUMENT if an argument is outside its domain; EMPTY if
  there is no element to give back.
*/
dj_container_status_t d_vector_pop_front(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _index:  the element the new one goes before; -1 is the last
           element, and the count (the end position) appends
  _value:  pointer to element value to insert
Return:
  D_CONTAINER_STATUS_OK if the element was inserted; NULL_ARGUMENT if _vector
  or _value is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_insert_element(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _index:  the element the new one goes before; -1 is the last
           element, and the count (the end position) appends
  _source: pointer to array of elements to insert
  _count:  number of elements to insert
Return:
  D_CONTAINER_STATUS_OK if the elements were inserted; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_insert_elements(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _index:  index of element to remove (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if the element was removed; NULL_ARGUMENT if _vector
  is NULL; INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE
  if an index or a range is past the end.
*/
dj_container_status_t d_vector_erase(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _start:  the first index of the range; a negative index counts from the end
  _end:    the last index of the range, which is included; a negative index
           counts from the end
Return:
  D_CONTAINER_STATUS_OK if the elements were removed; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_vector_erase_through(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to clear
Return:
  none
*/
void d_vector_clear(
    struct dj_vector* _vector
)
{
    if (_vector)
    {
        _vector->count = 0;
    }

    return;
}


// =============================================================================
// append/prepend functions
// =============================================================================

/*
d_vector_append_element
  Appends a single element to the end of the vector.

Parameter(s):
  _vector:  pointer to the `dj_vector` to modify
  _element: pointer to element to append
Return:
  D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if _vector
  is NULL; INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY
  if an allocation fails; OVERFLOW if a size computed from a count does not
  fit.
*/
dj_container_status_t d_vector_append_element(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _source: pointer to array of elements to append
  _count:  number of elements to append
Return:
  D_CONTAINER_STATUS_OK if the elements were appended; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_append_elements(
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

Parameter(s):
  _destination: pointer to the destination `dj_vector`
  _source:      pointer to the source `dj_vector` to append from
Return:
  D_CONTAINER_STATUS_OK if all elements were appended; NULL_ARGUMENT if
  _destination or _source is NULL; INVALID_ARGUMENT if the element sizes
  differ; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
  a count does not fit.
*/
dj_container_status_t d_vector_append_vector(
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

Parameter(s):
  _vector:  pointer to the `dj_vector` to modify
  _element: pointer to element to prepend
Return:
  D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_prepend_element(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _source: pointer to array of elements to prepend
  _count:  number of elements to prepend
Return:
  D_CONTAINER_STATUS_OK if the elements were prepended; NULL_ARGUMENT if
  _vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_prepend_elements(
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

Parameter(s):
  _destination: pointer to the destination `dj_vector`
  _source:      pointer to the source `dj_vector` to prepend from
Return:
  D_CONTAINER_STATUS_OK if all elements were prepended; NULL_ARGUMENT if
  _destination or _source is NULL; INVALID_ARGUMENT if the element sizes
  differ; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_prepend_vector(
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


// =============================================================================
// resize functions
// =============================================================================

/*
d_vector_resize
  Resizes the vector to contain exactly _new_count elements. New elements are
zero-initialized.

Parameter(s):
  _vector:    pointer to the `dj_vector` to resize
  _new_count: new number of elements
Return:
  D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if _vector is
  NULL; INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_resize(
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

Parameter(s):
  _vector:     pointer to the `dj_vector` to resize
  _new_count:  new number of elements
  _fill_value: pointer to value to fill new elements with
Return:
  D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if _vector is
  NULL; INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_resize_fill(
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


// =============================================================================
// access functions
// =============================================================================

/*
d_vector_at
  Returns a pointer to the element at the specified index.

Parameter(s):
  _vector: pointer to the `dj_vector` to access
  _index:  index of element to retrieve (supports negative indexing)
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the element; NULL_ARGUMENT if
  _vector or _out is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_vector_at(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to access
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the first element;
  NULL_ARGUMENT if _vector or _out is NULL; EMPTY if there is no element to
  give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_front(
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

    return d_vector_common_front(_vector->elements, _vector->count, _out);
}

/*
d_vector_back
  Returns a pointer to the last element in the vector.

Parameter(s):
  _vector: pointer to the `dj_vector` to access
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the last element;
  NULL_ARGUMENT if _vector or _out is NULL; INVALID_ARGUMENT if an argument
  is outside its domain; EMPTY if there is no element to give back. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_vector_back(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to access
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the underlying array;
  NULL_ARGUMENT if _vector or _out is NULL. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_data(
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

    return d_vector_common_data(_vector->elements, _out);
}

/*
d_vector_get
  Copies the element at the specified index to the output buffer.

Parameter(s):
  _vector:    pointer to the `dj_vector` to access
  _index:     index of element to retrieve (supports negative indexing)
  _out_value: pointer to buffer to receive the element
Return:
  D_CONTAINER_STATUS_OK if the element was copied; NULL_ARGUMENT if _vector
  or _out_value is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_vector_get(
    const struct dj_vector* _vector,
    dj_index                _index,
    void*                   _out_value
)
{
    dj_container_status_t status;
    void*                 elem_ptr;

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

    status = d_vector_common_at(_vector->elements,
                                  _vector->count,
                                  _vector->element_size,
                                  _index, &elem_ptr);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(_out_value, elem_ptr, _vector->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_set
  Sets the element at the specified index to a new value.

Parameter(s):
  _vector: pointer to the `dj_vector` to modify
  _index:  index of element to set (supports negative indexing)
  _value:  pointer to new value to assign
Return:
  D_CONTAINER_STATUS_OK if the element was set; NULL_ARGUMENT if _vector or
  _value is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_vector_set(
    struct dj_vector* _vector,
    dj_index          _index,
    const void*       _value
)
{
    dj_container_status_t status;
    void*                 elem_ptr;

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

    status = d_vector_common_at(_vector->elements,
                                  _vector->count,
                                  _vector->element_size,
                                  _index, &elem_ptr);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy(elem_ptr, _value, _vector->element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// query functions
// =============================================================================

/*
d_vector_is_empty
  Checks if the vector contains no elements.

Parameter(s):
  _vector: pointer to the `dj_vector` to query
Return:
  D_CONTAINER_STATUS_OK if the vector is empty; NO if not; NULL_ARGUMENT if
  _vector is NULL.
*/
dj_container_status_t d_vector_is_empty(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to query
Return:
  D_CONTAINER_STATUS_OK if count equals capacity; NO if not; NULL_ARGUMENT if
  _vector is NULL.
*/
dj_container_status_t d_vector_is_full(
    const struct dj_vector* _vector
)
{
    if (!_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_is_full(_vector->count, _vector->capacity);
}

/*
d_vector_size
  Returns the number of elements in the vector.

Parameter(s):
  _vector: pointer to the `dj_vector` to query
Return:
  The number of elements, or 0 if _vector is NULL.
*/
size_t d_vector_size(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to query
Return:
  The current capacity, or 0 if _vector is NULL.
*/
size_t d_vector_capacity(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to query
Return:
  The element size, or 0 if _vector is NULL.
*/
size_t d_vector_element_size(
    const struct dj_vector* _vector
)
{
    return (_vector)
        ? _vector->element_size
        : 0;
}


// =============================================================================
// search functions
// =============================================================================

/*
d_vector_find
  Finds the first occurrence of a value using a comparator function.

Parameter(s):
  _vector:     pointer to the `dj_vector` to search
  _value:      pointer to value to search for
  _comparator: function to compare elements
  _out:        receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _vector, _comparator or _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain. On a failure or NO,
  *_out is 0.
*/
dj_container_status_t d_vector_find(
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

Parameter(s):
  _vector:     pointer to the `dj_vector` to search
  _value:      pointer to value to search for
  _comparator: function to compare elements
  _out:        receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence; NO if
  not found; NULL_ARGUMENT if _vector, _comparator or _out is NULL. On a
  failure or NO, *_out is 0.
*/
dj_container_status_t d_vector_find_last(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator,
    size_t*                 _out
)
{
    size_t      i;
    const char* elem_ptr;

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

    elem_ptr = (const char*)_vector->elements;

    for (i = _vector->count; i > 0; i--)
    {
        if (_comparator(elem_ptr + ((i - 1) * _vector->element_size), _value) == 0)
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

Parameter(s):
  _vector:     pointer to the `dj_vector` to search
  _value:      pointer to value to search for
  _comparator: function to compare elements
Return:
  D_CONTAINER_STATUS_OK if the value was found; NO if not; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain.
*/
dj_container_status_t d_vector_contains(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator
)
{
    size_t found_index;

    return d_vector_find(_vector, _value, _comparator, &found_index);
}

/*
d_vector_count_value
  Counts occurrences of a value using a comparator function.

Parameter(s):
  _vector:     pointer to the `dj_vector` to search
  _value:      pointer to value to count
  _comparator: function to compare elements
Return:
  Number of occurrences, or 0 if not found or parameters are invalid.
*/
size_t d_vector_count_value(
    const struct dj_vector* _vector,
    const void*             _value,
    fn_comparator           _comparator
)
{
    size_t      i;
    size_t      count;
    const char* elem_ptr;

    if ( (!_vector)     ||
         (!_comparator) )
    {
        return 0;
    }

    count    = 0;
    elem_ptr = (const char*)_vector->elements;

    for (i = 0; i < _vector->count; i++)
    {
        if (_comparator(elem_ptr + (i * _vector->element_size), _value) == 0)
        {
            count++;
        }
    }

    return count;
}


// =============================================================================
// utility functions
// =============================================================================

/*
d_vector_swap
  Swaps two elements in the vector.

Parameter(s):
  _vector:  pointer to the `dj_vector` to modify
  _index_a: index of first element (supports negative indexing)
  _index_b: index of second element (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if swap was successful; NULL_ARGUMENT if _vector is
  NULL; INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if
  an index or a range is past the end; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_vector_swap(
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

Parameter(s):
  _vector: pointer to the `dj_vector` to reverse
Return:
  D_CONTAINER_STATUS_OK if reverse was successful; NULL_ARGUMENT if _vector
  is NULL; INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY
  if an allocation fails.
*/
dj_container_status_t d_vector_reverse(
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

Parameter(s):
  _vector:     pointer to the `dj_vector` to sort
  _comparator: function to compare elements
Return:
  none
*/
void d_vector_sort(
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

Parameter(s):
  _vector:        pointer to the source `dj_vector`
  _destination:   pointer to destination buffer
  _dest_capacity: capacity of destination buffer (in elements)
Return:
  D_CONTAINER_STATUS_OK if copy was successful; NULL_ARGUMENT if _vector is
  NULL; INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if
  an index or a range is past the end.
*/
dj_container_status_t d_vector_copy_to(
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


// =============================================================================
// destructor functions
// =============================================================================

/*
d_vector_free
  Deallocates a vector and its internal storage.

Parameter(s):
  _vector: pointer to the `dj_vector` to deallocate
Return:
  none.
*/
void d_vector_free(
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
  Deallocates a vector, its internal storage, and all pointed-to objects.
This function treats each element as a pointer and frees what it points to.

Parameter(s):
  _vector:  pointer to the `dj_vector` to deallocate
  _free_fn: function to use for freeing each pointed-to object
Return:
  none.
*/
void d_vector_free_deep(
    struct dj_vector* _vector,
    fn_free           _free_fn
)
{
    size_t i;
    void** elements;

    if ( (_vector) &&
         (_free_fn) )
    {
        // only valid for pointer-sized elements
        if ( (_vector->elements)                       &&
             (_vector->element_size == sizeof(void*)) )
        {
            elements = (void**)_vector->elements;

            for (i = 0; i < _vector->count; i++)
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
