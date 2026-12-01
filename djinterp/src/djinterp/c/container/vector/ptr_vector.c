/*******************************************************************************
* djinterp [c][container]                                           ptr_vector.c
*
* TBA
*
*
* path:      /src/djinterp/c/container/vector/ptr_vector.c
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.09.20
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"


// =============================================================================
// constructor functions
// =============================================================================

/*
d_ptr_vector_new
  Creates a new pointer vector with the specified initial capacity.

Parameter(s):
  _initial_capacity: the initial capacity in number of pointer elements
  _out:              receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
  dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
  an argument is outside its domain; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_new(
    size_t _initial_capacity,
    struct dj_ptr_vector** _out
)
{
    dj_container_status_t status;
    struct dj_ptr_vector* result;
    void*                elements;
    size_t               count;
    size_t               capacity;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    result = (struct dj_ptr_vector*)malloc(sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init(&elements, &count, &capacity, sizeof(void*), _initial_capacity);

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

Parameter(s):
  none
  _out: receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
  dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
  an argument is outside its domain; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_new_default(
    struct dj_ptr_vector** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_ptr_vector_new(D_VECTOR_DEFAULT_CAPACITY, _out);
}

/*
d_ptr_vector_new_from_array
  Creates a new pointer vector initialized with pointers from a source array.

Parameter(s):
  _source: pointer to array of pointers to copy from
  _count:  number of pointers in the source array
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
  dj_ptr_vector structure containing copies of the source pointers;
  NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if an argument
  is outside its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_new_from_array(
    const void** _source,
    size_t       _count,
    struct dj_ptr_vector** _out
)
{
    dj_container_status_t status;
    struct dj_ptr_vector* result;
    void*                elements;
    size_t               count;
    size_t               capacity;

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

    result = (struct dj_ptr_vector*)malloc(sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init_from_array(&elements, &count, &capacity, sizeof(void*), _source, _count);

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

Parameter(s):
  _arg_count: number of pointer arguments that follow ...: variadic pointer
              arguments to initialize the vector with
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
  dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
  an argument is outside its domain; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit. On a failure, *_out
  is NULL.
*/
dj_container_status_t d_ptr_vector_new_from_args(
    size_t _arg_count,
    struct dj_ptr_vector** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_ptr_vector* result;
    void*                elements;
    size_t               count;
    size_t               capacity;
    va_list              args;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    result = (struct dj_ptr_vector*)malloc(sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    va_start(args, _out);

    status = d_vector_common_init_from_args(&elements, &count, &capacity, sizeof(void*), _arg_count, args);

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

Parameter(s):
  _other: pointer to the source `dj_ptr_vector` to copy from
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
  dj_ptr_vector structure containing copies of the source pointers;
  NULL_ARGUMENT if _other or _out is NULL; INVALID_ARGUMENT if an argument is
  outside its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_new_copy(
    const struct dj_ptr_vector* _other,
    struct dj_ptr_vector**      _out
)
{
    dj_container_status_t status;
    struct dj_ptr_vector* result;
    void*                elements;
    size_t               count;
    size_t               capacity;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    result = (struct dj_ptr_vector*)malloc(sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init_copy(&elements, &count, &capacity, sizeof(void*), _other->elements, _other->count, _other->capacity);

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

Parameter(s):
  _count: number of elements to create
  _value: pointer value to fill the vector with
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
  dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
  an argument is outside its domain; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit. On a failure, *_out
  is NULL.
*/
dj_container_status_t d_ptr_vector_new_fill(
    size_t _count,
    void*  _value,
    struct dj_ptr_vector** _out
)
{
    dj_container_status_t status;
    struct dj_ptr_vector* result;
    void*                elements;
    size_t               count;
    size_t               capacity;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    result = (struct dj_ptr_vector*)malloc(sizeof(struct dj_ptr_vector));

    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    status = d_vector_common_init_fill(&elements, &count, &capacity, sizeof(void*), _count, &_value);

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

Parameter(s):
  _count: number of `dj_ptr_vector` arguments that follow ...: variadic
          `dj_ptr_vector*` arguments to merge together
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
  dj_ptr_vector structure containing all pointers from all input vectors in
  order; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an argument is
  outside its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_new_merge(
    size_t _count,
    struct dj_ptr_vector** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_ptr_vector* result;
    struct dj_ptr_vector* current;
    va_list              args;
    size_t               total_count;
    size_t               i;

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
    total_count = 0;

    va_start(args, _out);

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_ptr_vector*);

        if (current)
        {
            total_count += current->count;
        }
    }

    va_end(args);

    status = d_ptr_vector_new(total_count, &result);

    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: copy all elements
    va_start(args, _out);

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_ptr_vector*);

        if ( (current)              &&
             (current->count > 0)   &&
             (current->elements) )
        {
            status = d_ptr_vector_append(result, (const void**)current->elements, current->count);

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


// =============================================================================
// capacity management functions
// =============================================================================

/*
d_ptr_vector_reserve
  Reserves storage for at least the specified number of pointers.

Parameter(s):
  _ptr_vector:   pointer to the `dj_ptr_vector` to modify
  _new_capacity: minimum capacity to reserve
Return:
  D_CONTAINER_STATUS_OK if reservation was successful; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_reserve(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_capacity
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_reserve(&elements, _ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _new_capacity);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to shrink
Return:
  D_CONTAINER_STATUS_OK if shrink was successful; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_shrink_to_fit(
    struct dj_ptr_vector* _ptr_vector
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_shrink_to_fit(&elements, _ptr_vector->count, &_ptr_vector->capacity, sizeof(void*));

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _required:   minimum capacity required
Return:
  D_CONTAINER_STATUS_OK if sufficient capacity exists; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_ensure_capacity(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _required
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_ensure_capacity(&elements, _ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _required);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to query
Return:
  The number of available slots, or 0 if _ptr_vector is NULL.
*/
size_t d_ptr_vector_available(
    const struct dj_ptr_vector* _ptr_vector
)
{
    if (!_ptr_vector)
    {
        return 0;
    }

    return d_vector_common_available(_ptr_vector->count, _ptr_vector->capacity);
}


// =============================================================================
// element manipulation functions
// =============================================================================

/*
d_ptr_vector_push_back
  Appends a pointer to the end of the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _value:      pointer value to append
Return:
  D_CONTAINER_STATUS_OK if the pointer was appended; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_push_back(
    struct dj_ptr_vector* _ptr_vector,
    void*                 _value
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_push_back(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), &_value);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _value:      pointer value to prepend
Return:
  D_CONTAINER_STATUS_OK if the pointer was prepended; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_push_front(
    struct dj_ptr_vector* _ptr_vector,
    void*                 _value
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_push_front(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), &_value);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the removed pointer;
  NULL_ARGUMENT if _ptr_vector or _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; EMPTY if there is no element to give back.
  On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_pop_back(
    struct dj_ptr_vector* _ptr_vector,
    void**                _out
)
{
    dj_container_status_t status;
    void*                 result;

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

    result = NULL;

    status = d_vector_common_pop_back(_ptr_vector->elements, &_ptr_vector->count, sizeof(void*), &result);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the removed pointer;
  NULL_ARGUMENT if _ptr_vector or _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; EMPTY if there is no element to give back.
  On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_pop_front(
    struct dj_ptr_vector* _ptr_vector,
    void**                _out
)
{
    dj_container_status_t status;
    void*                 result;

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

    result = NULL;

    status = d_vector_common_pop_front(_ptr_vector->elements, &_ptr_vector->count, sizeof(void*), &result);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _index:      the element the new one goes before; -1 is the last
               element, and the count (the end position) appends
  _value:      pointer value to insert
Return:
  D_CONTAINER_STATUS_OK if the pointer was inserted; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_ptr_vector_insert(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void*                 _value
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_insert_element(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _index, &_value);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _index:      the element the new one goes before; -1 is the last
               element, and the count (the end position) appends
  _source:     pointer to array of pointers to insert
  _count:      number of pointers to insert
Return:
  D_CONTAINER_STATUS_OK if the pointers were inserted; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_ptr_vector_insert_range(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    const void**          _source,
    size_t                _count
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_insert_elements(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _index, _source, _count);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _index:      index of pointer to remove (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if the pointer was removed; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_ptr_vector_erase(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _start:      the first index of the range; a negative index counts from the
               end
  _end:        the last index of the range, which is included; a negative
               index counts from the end
Return:
  D_CONTAINER_STATUS_OK if the pointers were removed; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_ptr_vector_erase_through(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _index:      index of pointer to remove (supports negative indexing)
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the removed pointer;
  NULL_ARGUMENT if _ptr_vector or _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; INDEX_RANGE if an index or a range is past
  the end. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_remove(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void**                _out
)
{
    dj_container_status_t status;
    size_t                actual_idx;
    void*                 result;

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

    // convert negative index to positive
    if (!d_index_convert_safe(_index, _ptr_vector->count, &actual_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // save the pointer before erasing
    result = _ptr_vector->elements[actual_idx];

    // erase the element
    status = d_vector_common_erase(_ptr_vector->elements, &_ptr_vector->count, sizeof(void*), (dj_index)actual_idx);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to clear
Return:
  none.
*/
void d_ptr_vector_clear(
    struct dj_ptr_vector* _ptr_vector
)
{
    if (_ptr_vector)
    {
        _ptr_vector->count = 0;
    }

    return;
}


// =============================================================================
// append/extend functions
// =============================================================================

/*
d_ptr_vector_append
  Appends multiple pointers to the end of the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _source:     pointer to array of pointers to append
  _count:      number of pointers to append
Return:
  D_CONTAINER_STATUS_OK if the pointers were appended; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_append(
    struct dj_ptr_vector* _ptr_vector,
    const void**          _source,
    size_t                _count
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_append_elements(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _source, _count);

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

Parameter(s):
  _destination: pointer to the destination `dj_ptr_vector`
  _source:      pointer to the source `dj_ptr_vector` to append from
Return:
  D_CONTAINER_STATUS_OK if all pointers were appended; NULL_ARGUMENT if
  _destination or _source is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
  from a count does not fit.
*/
dj_container_status_t d_ptr_vector_append_vector(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _source:     pointer to array of pointers to prepend
  _count:      number of pointers to prepend
Return:
  D_CONTAINER_STATUS_OK if the pointers were prepended; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_ptr_vector_prepend(
    struct dj_ptr_vector* _ptr_vector,
    const void**          _source,
    size_t                _count
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_prepend_elements(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _source, _count);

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

Parameter(s):
  _destination: pointer to the destination `dj_ptr_vector`
  _source:      pointer to the source `dj_ptr_vector` to prepend from
Return:
  D_CONTAINER_STATUS_OK if all pointers were prepended; NULL_ARGUMENT if
  _destination or _source is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
  if an allocation fails; OVERFLOW if a size computed from a count does not
  fit.
*/
dj_container_status_t d_ptr_vector_prepend_vector(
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


// =============================================================================
// resize functions
// =============================================================================

/*
d_ptr_vector_resize
  Resizes the vector to contain exactly _new_count pointers. New pointers are
initialized to NULL.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to resize
  _new_count:  new number of pointers
Return:
  D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_resize(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_count
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_resize(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _new_count);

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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to resize
  _new_count:  new number of pointers
  _fill_value: pointer value to fill new slots with
Return:
  D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_vector_resize_fill(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_count,
    void*                 _fill_value
)
{
    dj_container_status_t status;
    void*                 elements;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elements = (void*)_ptr_vector->elements;

    status = d_vector_common_resize_fill(&elements, &_ptr_vector->count, &_ptr_vector->capacity, sizeof(void*), _new_count, &_fill_value);

    if (d_container_failed(status))
    {
        return status;
    }

    _ptr_vector->elements = (void**)elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// access functions
// =============================================================================

/*
d_ptr_vector_at
  Returns the pointer at the specified index.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to access
  _index:      index of pointer to retrieve (supports negative indexing)
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the pointer at the specified
  index; NULL_ARGUMENT if _ptr_vector or _out is NULL; INDEX_RANGE if an
  index or a range is past the end. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_at(
    const struct dj_ptr_vector* _ptr_vector,
    dj_index                    _index,
    void**                      _out
)
{
    size_t actual_idx;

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

    if (!d_index_convert_safe(_index, _ptr_vector->count, &actual_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_out = _ptr_vector->elements[actual_idx];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_front
  Returns the first pointer in the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to access
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the first pointer;
  NULL_ARGUMENT if _ptr_vector or _out is NULL; EMPTY if there is no element
  to give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_front(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to access
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the last pointer;
  NULL_ARGUMENT if _ptr_vector or _out is NULL; EMPTY if there is no element
  to give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_back(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to access
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the underlying void** array;
  NULL_ARGUMENT if _ptr_vector or _out is NULL. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_data(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to access
  _index:      index of pointer to retrieve (supports negative indexing)
  _out:        receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the pointer at the specified
  index; NULL_ARGUMENT if _out is NULL; INDEX_RANGE if an index or a range is
  past the end. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_vector_get(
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

    return d_ptr_vector_at(_ptr_vector, _index, _out);
}

/*
d_ptr_vector_set
  Sets the pointer at the specified index to a new value.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _index:      index of pointer to set (supports negative indexing)
  _value:      new pointer value to assign
Return:
  D_CONTAINER_STATUS_OK if the pointer was set; NULL_ARGUMENT if _ptr_vector
  is NULL; INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_ptr_vector_set(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void*                 _value
)
{
    size_t actual_idx;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (!d_index_convert_safe(_index, _ptr_vector->count, &actual_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    _ptr_vector->elements[actual_idx] = _value;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// query functions
// =============================================================================

/*
d_ptr_vector_is_empty
  Checks if the vector contains no pointers.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to query
Return:
  D_CONTAINER_STATUS_OK if the vector is empty; NO if not; NULL_ARGUMENT if
  _ptr_vector is NULL.
*/
dj_container_status_t d_ptr_vector_is_empty(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to query
Return:
  D_CONTAINER_STATUS_OK if count equals capacity; NO if not; NULL_ARGUMENT if
  _ptr_vector is NULL.
*/
dj_container_status_t d_ptr_vector_is_full(
    const struct dj_ptr_vector* _ptr_vector
)
{
    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_vector_common_is_full(_ptr_vector->count, _ptr_vector->capacity);
}

/*
d_ptr_vector_size
  Returns the number of pointers in the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to query
Return:
  The number of pointers, or 0 if _ptr_vector is NULL.
*/
size_t d_ptr_vector_size(
    const struct dj_ptr_vector* _ptr_vector
)
{
    return _ptr_vector ? _ptr_vector->count : 0;
}

/*
d_ptr_vector_capacity
  Returns the current capacity of the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to query
Return:
  The current capacity, or 0 if _ptr_vector is NULL.
*/
size_t d_ptr_vector_capacity(
    const struct dj_ptr_vector* _ptr_vector
)
{
    return _ptr_vector ? _ptr_vector->capacity : 0;
}


// =============================================================================
// search functions
// =============================================================================

/*
d_ptr_vector_find
  Finds the first occurrence of a value using a comparator function.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to search
  _value:      pointer to value to search for
  _comparator: function to compare pointed-to values
  _out:        receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _ptr_vector, _comparator or _out is NULL. On a
  failure or NO, *_out is 0.
*/
dj_container_status_t d_ptr_vector_find(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator,
    size_t*                     _out
)
{
    size_t i;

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

    for (i = 0; i < _ptr_vector->count; i++)
    {
        if (_comparator(_ptr_vector->elements[i], _value) == 0)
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to search
  _value:      pointer to value to search for
  _comparator: function to compare pointed-to values
  _out:        receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence; NO if
  not found; NULL_ARGUMENT if _ptr_vector, _comparator or _out is NULL. On a
  failure or NO, *_out is 0.
*/
dj_container_status_t d_ptr_vector_find_last(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator,
    size_t*                     _out
)
{
    size_t i;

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

    for (i = _ptr_vector->count; i > 0; i--)
    {
        if (_comparator(_ptr_vector->elements[i - 1], _value) == 0)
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to search
  _ptr:        pointer to search for (by identity)
  _out:        receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _ptr_vector or _out is NULL. On a failure or
  NO, *_out is 0.
*/
dj_container_status_t d_ptr_vector_find_ptr(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _ptr,
    size_t*                     _out
)
{
    size_t i;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    for (i = 0; i < _ptr_vector->count; i++)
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to search
  _value:      pointer to value to search for
  _comparator: function to compare pointed-to values
Return:
  D_CONTAINER_STATUS_OK if the value was found; NO if not; NULL_ARGUMENT if a
  required pointer is NULL.
*/
dj_container_status_t d_ptr_vector_contains(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator
)
{
    size_t found_index;

    return d_ptr_vector_find(_ptr_vector, _value, _comparator, &found_index);
}

/*
d_ptr_vector_contains_ptr
  Checks if the vector contains a specific pointer by identity (address).

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to search
  _ptr:        pointer to search for (by identity)
Return:
  D_CONTAINER_STATUS_OK if the pointer was found; NO if not; NULL_ARGUMENT if
  a required pointer is NULL.
*/
dj_container_status_t d_ptr_vector_contains_ptr(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _ptr
)
{
    size_t found_index;

    return d_ptr_vector_find_ptr(_ptr_vector, _ptr, &found_index);
}

/*
d_ptr_vector_count_value
  Counts occurrences of a value using a comparator function.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to search
  _value:      pointer to value to count
  _comparator: function to compare pointed-to values
Return:
  Number of occurrences, or 0 if not found or parameters are invalid.
*/
size_t d_ptr_vector_count_value(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator
)
{
    size_t i;
    size_t count;

    if ( (!_ptr_vector) ||
         (!_comparator) )
    {
        return 0;
    }

    count = 0;

    for (i = 0; i < _ptr_vector->count; i++)
    {
        if (_comparator(_ptr_vector->elements[i], _value) == 0)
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
d_ptr_vector_swap
  Swaps two pointers in the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to modify
  _index_a:    index of first pointer (supports negative indexing)
  _index_b:    index of second pointer (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if swap was successful; NULL_ARGUMENT if _ptr_vector
  is NULL; INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_ptr_vector_swap(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index_a,
    dj_index              _index_b
)
{
    size_t idx_a;
    size_t idx_b;
    void*  temp;

    if (!_ptr_vector)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no elements: no index is in range
    if (_ptr_vector->count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if ( (!d_index_convert_safe(_index_a, _ptr_vector->count, &idx_a)) ||
         (!d_index_convert_safe(_index_b, _ptr_vector->count, &idx_b)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // same index: no swap needed
    if (idx_a == idx_b)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    temp = _ptr_vector->elements[idx_a];
    _ptr_vector->elements[idx_a] = _ptr_vector->elements[idx_b];
    _ptr_vector->elements[idx_b] = temp;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_vector_reverse
  Reverses the order of pointers in the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to reverse
Return:
  D_CONTAINER_STATUS_OK if reverse was successful; NULL_ARGUMENT if
  _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_ptr_vector_reverse(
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to sort
  _comparator: function to compare pointed-to values
Return:
  none.
*/
void d_ptr_vector_sort(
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

Parameter(s):
  _ptr_vector:    pointer to the source `dj_ptr_vector`
  _destination:   pointer to destination buffer
  _dest_capacity: capacity of destination buffer (in pointers)
Return:
  D_CONTAINER_STATUS_OK if copy was successful; NULL_ARGUMENT if _ptr_vector
  or _destination is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end.
*/
dj_container_status_t d_ptr_vector_copy_to(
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


// =============================================================================
// iteration helpers
// =============================================================================

/*
d_ptr_vector_foreach
  Applies a function to each pointer in the vector.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to iterate
  _apply_fn:   function to apply to each pointer
Return:
  none.
*/
void d_ptr_vector_foreach(
    struct dj_ptr_vector* _ptr_vector,
    fn_apply              _apply_fn
)
{
    size_t i;

    if ( (!_ptr_vector) ||
         (!_apply_fn) )
    {
        return;
    }

    for (i = 0; i < _ptr_vector->count; i++)
    {
        _apply_fn(_ptr_vector->elements[i]);
    }

    return;
}


// =============================================================================
// destructor functions
// =============================================================================

/*
d_ptr_vector_free
  Deallocates a pointer vector and its internal storage. Does not free the
pointed-to objects.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to deallocate
Return:
  none.
*/
void d_ptr_vector_free(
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
  Deallocates a pointer vector, its internal storage, and all pointed-to
objects using the provided free function.

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to deallocate
  _free_fn:    function to use for freeing each pointed-to object
Return:
  none.
*/
void d_ptr_vector_free_deep(
    struct dj_ptr_vector* _ptr_vector,
    fn_free               _free_fn
)
{
    size_t i;

    if ( (_ptr_vector) &&
         (_free_fn) )
    {
        if (_ptr_vector->elements)
        {
            for (i = 0; i < _ptr_vector->count; i++)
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

Parameter(s):
  _ptr_vector: pointer to the `dj_ptr_vector` to clear
  _free_fn:    function to use for freeing each pointed-to object
Return:
  none.
*/
void d_ptr_vector_clear_deep(
    struct dj_ptr_vector* _ptr_vector,
    fn_free               _free_fn
)
{
    size_t i;

    if ( (_ptr_vector) &&
         (_free_fn) )
    {
        if (_ptr_vector->elements)
        {
            for (i = 0; i < _ptr_vector->count; i++)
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
