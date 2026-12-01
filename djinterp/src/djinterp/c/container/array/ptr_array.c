/*******************************************************************************
* djinterp [c][container]                                            ptr_array.c
*
*   The dj_ptr_array functions ptr_array.h declares, for an array of pointers:
* constructors (arguments, copies, merges, slices), append, insert and
* prepend, search, fill, reverse, sort, resizing, and a free that can also
* free each element (d_ptr_array_deep_free).
*
*
* path:      /src/djinterp/c/container/array/ptr_array.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.29
*                                                            revised: 2026.11.04
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/ptr_array.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul


// =============================================================================
// constructor functions
// =============================================================================

/*
d_ptr_array_new
  Allocate and initialize a new `dj_ptr_array` with specified initial capacity.

Parameter(s):
  _initial_size: initial capacity to allocate for the array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
  dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_ptr_array_new(
    size_t _initial_size,
    struct dj_ptr_array** _out
)
{
    void* out_ptr;
    dj_container_status_t status;
    struct dj_ptr_array* arr;
    void*               elements;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    status = d_array_common_alloc(sizeof(struct dj_ptr_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // the helper stores a `void*` through its first argument, so it must be
    // given the address of a `void*` object rather than of the `void**`
    // member; the member is set from this local afterwards
    status = d_array_common_init_sized(&elements, &(arr->count), sizeof(void*), _initial_size);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->elements = elements;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_new_default_size
  Allocate and initialize a new `dj_ptr_array` with default capacity.

Parameter(s):
  none
  _out: receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
  dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_ptr_array_new_default_size(
    struct dj_ptr_array** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_ptr_array_new(D_PTR_ARRAY_DEFAULT_CAPACITY, _out);
}


/*
d_ptr_array_new_from_arr
  Allocate and initialize a new `dj_ptr_array` by copying pointers from an
existing array.

Parameter(s):
  _source: pointer to the source array of pointers to copy from.
  _count:  number of pointers in the source array.
  _out:    receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
  dj_ptr_array; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  an argument is outside its domain; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit. On a failure, *_out
  is NULL.
*/
dj_container_status_t d_ptr_array_new_from_arr(
    const void** _source,
    size_t       _count,
    struct dj_ptr_array** _out
)
{
    void* out_ptr;
    dj_container_status_t status;
    struct dj_ptr_array* arr;
    void*               elements;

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

    status = d_array_common_alloc(sizeof(struct dj_ptr_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_from_array(&elements, &(arr->count), sizeof(void*), _source, _count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->elements = elements;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_new_from_args
  Allocate and initialize a new `dj_ptr_array` from variadic pointer arguments.

Parameter(s):
  _arg_count: number of variadic pointer arguments to process. ...: variadic
              arguments containing pointers.
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
  dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; NO_MEMORY if an allocation fails; OVERFLOW
  if a size computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_array_new_from_args(
    size_t _arg_count,
    struct dj_ptr_array** _out,
    ...
)
{
    void* out_ptr;
    dj_container_status_t status;
    va_list             args;
    struct dj_ptr_array* arr;
    void*               elements;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    status = d_array_common_alloc(sizeof(struct dj_ptr_array), &out_ptr);
    arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    va_start(args, _out);

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_from_args(&elements,
                                           &(arr->count),
                                           sizeof(void*),
                                           _arg_count,
                                           args);
    va_end(args);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->elements = elements;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_new_copy
  Allocate and initialize a new `dj_ptr_array` by copying another `dj_ptr_array`.
  This is a shallow copy - the pointers are copied, not the pointed-to data.

Parameter(s):
  _other: pointer to the `dj_ptr_array` to copy from.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
  dj_ptr_array copy; NULL_ARGUMENT if _other or _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit. On
  a failure, *_out is NULL.
*/
dj_container_status_t d_ptr_array_new_copy(
    const struct dj_ptr_array* _other,
    struct dj_ptr_array**      _out
)
{
    void* out_ptr;
    dj_container_status_t status;
    struct dj_ptr_array* arr;
    void*               elements;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_ptr_array), &out_ptr);
    arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_copy(&elements, &(arr->count), sizeof(void*), _other->elements, _other->count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->elements = elements;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_new_merge
  Allocate and initialize a new `dj_ptr_array` by merging multiple pointer
arrays.

Parameter(s):
  _count: number of arrays to merge. ...: variadic arguments containing pointers
          to `dj_ptr_array` structures.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created merged
  dj_ptr_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
  argument is outside its domain; NO_MEMORY if an allocation fails. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_ptr_array_new_merge(
    size_t _count,
    struct dj_ptr_array** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_ptr_array* result;
    struct dj_ptr_array* current;
    va_list             args;
    size_t              total_size;
    size_t              current_offset;
    size_t              i;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_count == 0)
    {
        return d_ptr_array_new_default_size(_out);
    }

    // first pass: calculate total size needed
    total_size = 0;

    va_start(args, _out);

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_ptr_array*);

        if (current)
        {
            total_size += current->count;
        }
    }

    va_end(args);

    status = d_ptr_array_new(total_size, &result);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: copy all elements
    current_offset = 0;

    va_start(args, _out);

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_ptr_array*);

        if ( (current) &&
             (current->count > 0) )
        {
            d_memcpy((char*)result->elements + (current_offset * sizeof(void*)),
                     current->elements,
                     current->count * sizeof(void*));

            current_offset += current->count;
        }
    }

    va_end(args);

    result->count = total_size;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_new_slice
  Allocate and initialize a new `dj_ptr_array` as a slice starting from the
specified index.

Parameter(s):
  _ptr_array: pointer to the source `dj_ptr_array`.
  _start:     starting index for the slice (supports negative indexing).
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
  dj_ptr_array slice; NULL_ARGUMENT if _ptr_array or _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if an
  index or a range is past the end; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit. On a failure, *_out
  is NULL.
*/
dj_container_status_t d_ptr_array_new_slice(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    struct dj_ptr_array**      _out
)
{
    void* out_ptr;
    dj_container_status_t status;
    struct dj_ptr_array* arr;
    void*               elements;
    size_t              start_idx;
    size_t              slice_count;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // convert negative index to positive
    if (!d_index_convert_safe(_start, _ptr_array->count, &start_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length
    slice_count = (_ptr_array->count - start_idx);

    status = d_array_common_alloc(sizeof(struct dj_ptr_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_from_array(&elements, &(arr->count), sizeof(void*), (const void*)(_ptr_array->elements + start_idx), slice_count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->elements = elements;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_new_slice_through
  Allocate and initialize a new `dj_ptr_array` as a slice within the specified
range.

Parameter(s):
  _ptr_array: pointer to the source `dj_ptr_array`.
  _start:     the first index of the range; a negative index counts from the
              end
  _end:       the last index of the range, which is included; a negative index
              counts from the end
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created
  dj_ptr_array slice; NULL_ARGUMENT if _ptr_array or _out is NULL;
  INVALID_ARGUMENT if an argument is outside its domain; INDEX_RANGE if an
  index or a range is past the end; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit. On a failure, *_out
  is NULL.
*/
dj_container_status_t d_ptr_array_new_slice_through(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    dj_index                   _end,
    struct dj_ptr_array**      _out
)
{
    void* out_ptr;
    dj_container_status_t status;
    struct dj_ptr_array* arr;
    void*               elements;
    size_t              start_idx;
    size_t              end_idx;
    size_t              slice_count;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_start, _ptr_array->count, &start_idx)) ||
         (!d_index_convert_safe(_end, _ptr_array->count, &end_idx)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // validate range (end must be >= start)
    if (end_idx < start_idx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length (inclusive of end)
    slice_count = (end_idx - start_idx + 1);

    status = d_array_common_alloc(sizeof(struct dj_ptr_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_from_array(&elements, &(arr->count), sizeof(void*), (const void*)(_ptr_array->elements + start_idx), slice_count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->elements = elements;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// element manipulation functions
// =============================================================================

/*
d_ptr_array_append_element
  Append a single pointer to the end of the array.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to modify.
  _element:   pointer to append.
Return:
  D_CONTAINER_STATUS_OK if the pointer was appended; NULL_ARGUMENT if
  _ptr_array is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_ptr_array_append_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
)
{
    void*                 elements;
    dj_container_status_t status;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local, and written back whatever the result,
    // since the helper may have moved the storage; see d_ptr_array_new
    elements = _ptr_array->elements;
    status  = d_array_common_append_element(&elements,
                                             &(_ptr_array->count),
                                             sizeof(void*),
                                             &_element);

    _ptr_array->elements = elements;

    return status;
}


/*
d_ptr_array_append_elements
  Append multiple pointers to the end of the array.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to modify.
  _elements:  pointer to the array of pointers to append.
  _count:     number of pointers to append.
Return:
  D_CONTAINER_STATUS_OK if the pointers were appended; NULL_ARGUMENT if
  _ptr_array or _elements is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
  from a count does not fit.
*/
dj_container_status_t d_ptr_array_append_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
)
{
    void*                 elements;
    dj_container_status_t status;

    if ( (!_ptr_array) ||
         ( (!_elements) &&
           (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local; see d_ptr_array_append_element
    elements = _ptr_array->elements;
    status  = d_array_common_append_elements(&elements,
                                              &(_ptr_array->count),
                                              sizeof(void*),
                                              _elements,
                                              _count);

    _ptr_array->elements = elements;

    return status;
}


/*
d_ptr_array_append_array
  Append all pointers from another `dj_ptr_array`.

Parameter(s):
  _ptr_array: pointer to the destination `dj_ptr_array`.
  _source:    pointer to the source `dj_ptr_array` to append from.
Return:
  D_CONTAINER_STATUS_OK if the pointers were appended; NULL_ARGUMENT if a
  required pointer is NULL.
*/
dj_container_status_t d_ptr_array_append_array(
    struct dj_ptr_array*       _ptr_array,
    const struct dj_ptr_array* _source
)
{
    return ( (!_ptr_array) ||
             (!_source) )
        ? d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT)
        : d_ptr_array_append_elements(_ptr_array,
                                      (const void**)_source->elements,
                                      _source->count);
}


/*
d_ptr_array_contains
  Check if the `dj_ptr_array` contains a specific pointer (by identity).

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to search.
  _value:     pointer value to search for.
Return:
  D_CONTAINER_STATUS_OK if the pointer was found in the array; NO if not;
  NULL_ARGUMENT if _ptr_array is NULL.
*/
dj_container_status_t d_ptr_array_contains(
    const struct dj_ptr_array* _ptr_array,
    const void*                _value
)
{
    size_t i;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_ptr_array->elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    for (i = 0; i < _ptr_array->count; i++)
    {
        if (_ptr_array->elements[i] == _value)
        {
            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}


/*
d_ptr_array_fill
  Fill the entire `dj_ptr_array` with the specified pointer value.

Parameter(s):
  _ptr_array:    pointer to the `dj_ptr_array` to fill.
  _fill_element: pointer value to fill the array with.
Return:
  D_CONTAINER_STATUS_OK if the array was filled; NULL_ARGUMENT if _ptr_array
  is NULL.
*/
dj_container_status_t d_ptr_array_fill(
    struct dj_ptr_array* _ptr_array,
    const void*          _fill_element
)
{
    size_t i;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    for (i = 0; i < _ptr_array->count; i++)
    {
        _ptr_array->elements[i] = (void*)_fill_element;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_find
  Find the index of the first occurrence of a pointer (by identity).

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to search.
  _value:     pointer value to search for.
  _out:       receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _ptr_array or _out is NULL. On a failure or NO,
  *_out is 0.
*/
dj_container_status_t d_ptr_array_find(
    struct dj_ptr_array* _ptr_array,
    const void*          _value,
    size_t*              _out
)
{
    size_t i;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_ptr_array->elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    for (i = 0; i < _ptr_array->count; i++)
    {
        if (_ptr_array->elements[i] == _value)
        {
            *_out = (size_t)i;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}


/*
d_ptr_array_insert_element
  Insert a single pointer at the specified index.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to modify.
  _element:   pointer to insert.
  _index:     index where to insert (supports negative indexing).
Return:
  D_CONTAINER_STATUS_OK if the pointer was inserted; NULL_ARGUMENT if
  _ptr_array is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_ptr_array_insert_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element,
    dj_index             _index
)
{
    void*                 elements;
    dj_container_status_t status;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local; see d_ptr_array_append_element
    elements = _ptr_array->elements;
    status  = d_array_common_insert_element(&elements,
                                             &(_ptr_array->count),
                                             sizeof(void*),
                                             &_element,
                                             _index);

    _ptr_array->elements = elements;

    return status;
}


/*
d_ptr_array_insert_elements
  Insert multiple pointers at the specified index.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to modify.
  _elements:  pointer to the array of pointers to insert.
  _count:     number of pointers to insert.
  _index:     index where to insert (supports negative indexing).
Return:
  D_CONTAINER_STATUS_OK if the pointers were inserted; NULL_ARGUMENT if
  _ptr_array or _elements is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
  if an allocation fails; OVERFLOW if a size computed from a count does not
  fit.
*/
dj_container_status_t d_ptr_array_insert_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count,
    dj_index             _index
)
{
    void*                 elements;
    dj_container_status_t status;

    if ( (!_ptr_array) ||
         ( (!_elements) &&
           (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local; see d_ptr_array_append_element
    elements = _ptr_array->elements;
    status  = d_array_common_insert_elements(&elements,
                                              &(_ptr_array->count),
                                              sizeof(void*),
                                              _elements,
                                              _count,
                                              _index);

    _ptr_array->elements = elements;

    return status;
}


/*
d_ptr_array_insert_array
  Insert all pointers from another `dj_ptr_array` at the specified index.

Parameter(s):
  _destination: pointer to the destination `dj_ptr_array`.
  _source:      pointer to the source `dj_ptr_array` to insert from.
  _index:       index where to insert (supports negative indexing).
Return:
  D_CONTAINER_STATUS_OK if the pointers were inserted; NULL_ARGUMENT if a
  required pointer is NULL.
*/
dj_container_status_t d_ptr_array_insert_array(
    struct dj_ptr_array*       _destination,
    const struct dj_ptr_array* _source,
    dj_index                   _index
)
{
    return ( (!_destination) ||
             (!_source) )
        ? d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT)
        : d_ptr_array_insert_elements(_destination,
                                      (const void**)_source->elements,
                                      _source->count,
                                      _index);
}


/*
d_ptr_array_is_empty
  Check if the `dj_ptr_array` is empty.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to check.
Return:
  D_CONTAINER_STATUS_OK if the array is empty; NO if not; NULL_ARGUMENT if
  _ptr_array is NULL.
*/
dj_container_status_t d_ptr_array_is_empty(
    const struct dj_ptr_array* _ptr_array
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_ptr_array->count == 0)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}


/*
d_ptr_array_prepend_element
  Prepend a single pointer to the beginning of the array.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to modify.
  _element:   pointer to prepend.
Return:
  D_CONTAINER_STATUS_OK if the pointer was prepended; NULL_ARGUMENT if
  _ptr_array is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_ptr_array_prepend_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
)
{
    void** new_elements;
    size_t new_count;
    size_t i;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t bytes = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count, _ptr_array->count, 1)) ||
         (d_ckd_mul(&bytes, new_count, sizeof(void*))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate the array with space for one more element
    new_elements = (void**)realloc(_ptr_array->elements,
                                   bytes);

    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // shift existing elements to the right
    for (i = _ptr_array->count; i > 0; i--)
    {
        new_elements[i] = new_elements[i - 1];
    }

    // insert the new element at the beginning
    new_elements[0] = (void*)_element;

    _ptr_array->elements = new_elements;
    _ptr_array->count    = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_prepend_elements
  Prepend multiple pointers to the beginning of the array.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to modify.
  _elements:  pointer to the array of pointers to prepend.
  _count:     number of pointers to prepend.
Return:
  D_CONTAINER_STATUS_OK if the pointers were prepended; NULL_ARGUMENT if
  _ptr_array or _elements is NULL; NO_MEMORY if an allocation fails; OVERFLOW
  if a size computed from a count does not fit.
*/
dj_container_status_t d_ptr_array_prepend_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
)
{
    void** new_elements;
    size_t new_count;
    size_t i;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // prepending zero elements is a no-op success
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t bytes = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count, _ptr_array->count, _count)) ||
         (d_ckd_mul(&bytes, new_count, sizeof(void*))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate the array
    new_elements = (void**)realloc(_ptr_array->elements,
                                   bytes);

    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // shift existing elements to the right by _count positions
    for (i = _ptr_array->count; i > 0; i--)
    {
        new_elements[i + _count - 1] = new_elements[i - 1];
    }

    // copy the new elements to the beginning
    for (i = 0; i < _count; i++)
    {
        new_elements[i] = (void*)_elements[i];
    }

    _ptr_array->elements = new_elements;
    _ptr_array->count    = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_prepend_array
  Prepend all pointers from another `dj_ptr_array`.

Parameter(s):
  _destination: pointer to the destination `dj_ptr_array`.
  _source:      pointer to the source `dj_ptr_array` to prepend from.
Return:
  D_CONTAINER_STATUS_OK if the pointers were prepended; NULL_ARGUMENT if a
  required pointer is NULL.
*/
dj_container_status_t d_ptr_array_prepend_array(
    struct dj_ptr_array*       _destination,
    const struct dj_ptr_array* _source
)
{
    return ( (!_destination) ||
             (!_source) )
        ? d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT)
        : d_ptr_array_prepend_elements(_destination,
                                       (const void**)_source->elements,
                                       _source->count);
}


/*
d_ptr_array_reverse
  Reverse the order of pointers in the array.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to reverse.
Return:
  D_CONTAINER_STATUS_OK if the array was reversed; NULL_ARGUMENT if a
  required pointer is NULL.
*/
dj_container_status_t d_ptr_array_reverse(
    struct dj_ptr_array* _ptr_array
)
{
    return (!_ptr_array)
        ? d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT)
        : d_array_common_reverse(_ptr_array->elements,
                                 _ptr_array->count,
                                 sizeof(void*));
}


/*
d_ptr_array_resize_amount
  Resize the array by a specified amount.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to resize.
  _amount:    amount to change the size by (positive to grow, negative to
              shrink).
Return:
  D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if _ptr_array
  is NULL; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_ptr_array_resize_amount(
    struct dj_ptr_array* _ptr_array,
    ssize_t              _amount
)
{
    dj_container_status_t status;
    size_t                new_count;
    void*                 new_elements;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // calculate new count
    status = d_array_common_is_valid_resize_amount(_ptr_array->count, _amount, &new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    // if no change, return success
    if (new_count == _ptr_array->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a valid count may still have a size that wraps
    if (d_ckd_mul(&bytes, new_count, sizeof(void*)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate
    new_elements = realloc(_ptr_array->elements, bytes);

    if ( (!new_elements) &&
         (new_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    _ptr_array->elements = (void**)new_elements;
    _ptr_array->count    = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_resize_factor
  Resize the array by a multiplication factor.

Parameter(s):
  _ptr_array: pointer to the `dj_ptr_array` to resize.
  _factor:    multiplication factor (> 1.0 to grow, < 1.0 to shrink).
Return:
  D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if _ptr_array
  is NULL; INVALID_ARGUMENT if _factor is negative or not a number; NO_MEMORY
  if an allocation fails; OVERFLOW if a size computed from a count does not
  fit.
*/
dj_container_status_t d_ptr_array_resize_factor(
    struct dj_ptr_array* _ptr_array,
    double               _factor
)
{
    dj_container_status_t status;
    double                new_count_d;
    size_t                new_count;
    void*                 new_elements;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_factor < 0.0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // calculate new count
    status = d_array_common_is_valid_resize_factor(_ptr_array->count, _factor, &new_count_d, true);

    if (d_container_failed(status))
    {
        return status;
    }

    new_count = (size_t)new_count_d;

    // if no change, return success
    if (new_count == _ptr_array->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a valid count may still have a size that wraps
    if (d_ckd_mul(&bytes, new_count, sizeof(void*)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate
    new_elements = realloc(_ptr_array->elements, bytes);

    if ( (!new_elements) &&
         (new_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    _ptr_array->elements = (void**)new_elements;
    _ptr_array->count    = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_ptr_array_sort
  Sort the pointers in the array using the provided comparator function.
  The comparator receives pointers to the array elements (i.e., void**).

Parameter(s):
  _ptr_array:  pointer to the `dj_ptr_array` to sort.
  _comparator: function to compare two elements.
Return:
  none
*/
void d_ptr_array_sort(
    struct dj_ptr_array* _ptr_array,
    fn_comparator        _comparator
)
{
    if ( (!_ptr_array) ||
         (!_comparator) )
    {
        return;
    }

    d_array_common_sort(_ptr_array->elements,
                        _ptr_array->count,
                        sizeof(void*),
                        _comparator);

    return;
}


// =============================================================================
// destructor functions
// =============================================================================

/*
d_ptr_array_free
  Free the memory associated with this `dj_ptr_array`.
  Note: This performs a shallow free - the pointed-to objects are NOT freed.
  The caller is responsible for freeing those if necessary.

Parameter(s):
  _ptr_array: the `dj_ptr_array` being freed.
Return:
  none.
*/
void d_ptr_array_free(
    struct dj_ptr_array* _ptr_array
)
{
    if (_ptr_array)
    {
        d_array_common_free_elements_arr(_ptr_array->elements);

        free(_ptr_array);
    }

    return;
}


/*
d_ptr_array_deep_free
  Free the memory associated with this `dj_ptr_array` and all pointed-to
objects.
  Uses the provided free function to free each element.

Parameter(s):
  _ptr_array: the `dj_ptr_array` being freed.
  _free_fn:   function to use for freeing each pointed-to object.
Return:
  none.
*/
void d_ptr_array_deep_free(
    struct dj_ptr_array* _ptr_array,
    fn_free              _free_fn
)
{
    if ( (_ptr_array) &&
         (_free_fn) )
    {
        d_array_common_free_elements_deep(_ptr_array->count,
                                          _ptr_array->elements,
                                          _free_fn);

        free(_ptr_array);
    }

    return;
}
