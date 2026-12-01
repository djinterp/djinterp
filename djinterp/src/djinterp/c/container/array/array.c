/*******************************************************************************
* djinterp [c][container]                                                array.c
*
*   The dj_array functions array.h declares: constructors from arguments,
* buffers, copies, fills, merges and slices (each with a d_array_s_ form),
* append, insert and prepend, search, fill, reverse, resizing and the shifts.
* The element work is array_common.c's; this file adds the dj_array that owns
* the elements and their count.
*
*
* path:      /src/djinterp/c/container/array/array.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.30
*                                                            revised: 2026.11.04
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/array.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul

// std


/*
d_array_new
  Allocate and initialize a new `dj_array` with specified element size and
capacity.

Parameter(s):
  _element_size: size, in bytes, of each individual element to be stored in the
                 `dj_array`.
  _initial_size: initial capacity to allocate for the array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new(
    size_t _element_size,
    size_t _initial_size,
    struct dj_array** _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_sized(&(arr->elements), &(arr->count), _element_size, _initial_size);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_default_size
  Allocate and initialize a new `dj_array` with default capacity.

Parameter(s):
  _element_size: size in bytes of each element to be stored in the array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_default_size(
    size_t _element_size,
    struct dj_array** _out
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

    return d_array_new(_element_size, D_ARRAY_DEFAULT_CAPACITY, _out);
}

/*
d_array_new_from_arr
  Allocate and initialize a new `dj_array` by copying data from an existing
array.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to the source array data to copy from.
  _source_count: number of elements in the source array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array;
  NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_from_arr(
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    struct dj_array** _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ((!_source) && (_source_count > 0))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_from_array(&(arr->elements), &(arr->count), _element_size, _source, _source_count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_from_args
  Allocate and initialize a new dj_array from variadic arguments.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _arg_count:    number of variadic arguments to process. ...: variadic
                 arguments containing the element data.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_from_args(
    size_t _element_size,
    size_t _arg_count,
    struct dj_array** _out,
    ...
)
{
    void* out_ptr;
    dj_container_status_t status;
    va_list         args;
    struct dj_array* arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    va_start(args, _out);

    status = d_array_common_init_from_args(&(arr->elements),
                                           &(arr->count),
                                           _element_size,
                                           _arg_count,
                                           args);
    va_end(args);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_copy
  Allocate and initialize a new dj_array by copying another dj_array.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array
  copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_copy(
    const struct dj_array* _source,
    size_t                 _element_size,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_copy_reverse
  Allocate and initialize a new dj_array by copying another dj_array in reverse
  order within the specified range.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT
  if _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_copy_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_reverse(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_copy_range
  Allocate and initialize a new dj_array by copying a range from another
  dj_array.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array
  copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_copy_range(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocationw was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_range(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_copy_range_reverse
  Allocate and initialize a new dj_array by copying a range from another
  dj_array in reverse order.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT
  if _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_copy_range_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocationw was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_range_reverse(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_fill
  Allocate and initialize a new dj_array filled with copies of a given value.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _initial_size: initial capacity and number of elements.
  _value:        pointer to the value to fill the array with.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created filled
  dj_array; NULL_ARGUMENT if _value or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_fill(
    size_t      _element_size,
    size_t      _initial_size,
    const void* _value,
    struct dj_array** _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ((!_value) && (_initial_size > 0))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocationw was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_fill(&(arr->elements), &(arr->count), _element_size, _initial_size, _value);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_merge
  Allocate and initialize a new dj_array by merging multiple arrays.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _count:        number of arrays to merge. ...: variadic arguments containing
                 pointers to dj_array structures.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created merged
  dj_array; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_merge(
    size_t _element_size,
    size_t _count,
    struct dj_array** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_array* result;
    struct dj_array* current;
    va_list         args;
    size_t          total_size;
    size_t          current_offset;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // a merge of no arrays is an empty array
    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // calculate total size needed
    total_size = 0;

    va_start(args, _out);

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_array*);

        // a total that does not fit is refused
        if ( (current) &&
             (d_ckd_add(&total_size, total_size, current->count)) )
        {
            va_end(args);

            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }
    }

    va_end(args);

    status = d_array_new(_element_size, total_size, &result);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // merge all arrays
    current_offset = 0;
    va_start(args, _out);

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_array*);

        if ( (current) &&
             (current->count > 0) )
        {
            d_memcpy((char*)result->elements + (current_offset * _element_size),
                     current->elements,
                     current->count * _element_size);

            current_offset += current->count;
        }
    }

    va_end(args);

    result->count = total_size;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_slice
  Allocate and initialize a new dj_array as a slice starting from the specified
index.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        the position the slice starts at, from 0 to the source's
                 count (supports negative indexing); from the end, the slice
                 is empty.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array
  slice; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_slice(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice(&(arr->elements), &(arr->count), _element_size, (const void**)&_source->elements, _source->count, _start);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_slice_reverse
  Allocate and initialize a new dj_array as a reversed slice starting from the
  specified index.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        the position the slice starts at, from 0 to the source's
                 count (supports negative indexing); from the end, the slice
                 is empty.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array slice; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT
  if _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_slice_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // the tail from _start, reversed; from the end position, it is empty
    if ( (_start >= 0) &&
         ((size_t)_start == _source->count) )
    {
        arr->elements = NULL;
        arr->count    = 0;
        status        = d_container_status_of(D_CONTAINER_STATUS_OK);
    }
    else
    {
        status = d_array_common_init_copy_reverse(
                     &(arr->elements),
                     &(arr->count),
                     _element_size,
                     _source->elements,
                     _source->count,
                     _start,
                     (dj_index)(_source->count - 1));
    }

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_slice_range
  Allocate and initialize a new dj_array as a slice within the specified range.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array
  slice; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_slice_range(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_range(&(arr->elements), &(arr->count), _element_size, (const void**)&_source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_slice_range_reverse
  Allocate and initialize a new dj_array as a reversed slice within the
  specified range.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array slice; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT
  if _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_new_slice_range_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array*      arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_range_reverse(&(arr->elements), &(arr->count), _element_size, (const void**)&_source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new
  Allocate and initialize a new dj_array_s with specified element size and
  capacity.

Parameter(s):
  _element_size: size in bytes of each element to be stored in the array.
  _initial_size: initial capacity to allocate for the array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new(
    size_t _element_size,
    size_t _initial_size,
    struct dj_array_s** _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_sized(&(arr->elements), &(arr->count), _element_size, _initial_size);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_default_size
  Allocate and initialize a new dj_array_s with default capacity.

Parameter(s):
  _element_size: size in bytes of each element to be stored in the array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_default_size(
    size_t _element_size,
    struct dj_array_s** _out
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

    return d_array_s_new(_element_size, D_ARRAY_DEFAULT_CAPACITY, _out);
}

/*
d_array_s_new_from_arr
  Allocate and initialize a new dj_array_s by copying data from an existing
  array.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to the source array data to copy from.
  _source_count: number of elements in the source array.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s;
  NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_from_arr(
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    struct dj_array_s** _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ((!_source) && (_source_count > 0))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_from_array(&(arr->elements), &(arr->count), _element_size, _source, _source_count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_from_args
  Allocate and initialize a new dj_array_s from variadic arguments.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _arg_count:    number of variadic arguments to process. ...: variadic
                 arguments containing the element data.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_from_args(
    size_t _element_size,
    size_t _arg_count,
    struct dj_array_s** _out,
    ...
)
{
    dj_container_status_t status;
    void* out_ptr;
    struct dj_array_s* arr;
    va_list           args;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    va_start(args, _out);

    status = d_array_common_init_from_args(&(arr->elements),
                                           &(arr->count),
                                           _element_size,
                                           _arg_count,
                                           args);

    va_end(args);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_copy
  Allocate and initialize a new dj_array_s by copying from a dj_array.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s
  copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_copy(
    const struct dj_array* _source,
    size_t                 _element_size,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_copy_reverse
  Allocate and initialize a new dj_array_s by copying another dj_array in reverse
  order within the specified range.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array_s copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT
  if _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_copy_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_reverse(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_copy_range
  Allocate and initialize a new `dj_array_s` by copying a range from another
`dj_array`.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s
  copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_copy_range(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_range(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_copy_range_reverse
  Allocate and initialize a new dj_array_s by copying a range from another
  dj_array in reverse order.

Parameter(s):
  _source:       pointer to the dj_array to copy from.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array_s copy; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT
  if _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_copy_range_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_range_reverse(&(arr->elements), &(arr->count), _element_size, _source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_fill
  Allocate and initialize a new `dj_array_s` filled with copies of a given value.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _initial_size: initial capacity and number of elements.
  _value:        pointer to the value to fill the array with.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created filled
  dj_array_s; NULL_ARGUMENT if _value or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_fill(
    size_t      _element_size,
    size_t      _initial_size,
    const void* _value,
    struct dj_array_s** _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a fill of no elements needs no value
    if ( (!_value) &&
         (_initial_size > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_fill(&(arr->elements), &(arr->count), _element_size, _initial_size, _value);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_merge
  Allocate and initialize a new dj_array_s by merging multiple dj_array_s
  structures. All source arrays must have the same element_size as the target.

Parameter(s):
  _element_size: the size, in bytes, of each individual element.
  _count:        number of arrays to merge. ...: variadic arguments containing
                 pointers to dj_array_s structures.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created merged
  dj_array_s; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
  _element_size is 0 or the element sizes differ; NO_MEMORY if an allocation
  fails; OVERFLOW if a size computed from a count does not fit. On a failure,
  *_out is NULL.
*/
dj_container_status_t d_array_s_new_merge(
    size_t _element_size,
    size_t _count,
    struct dj_array_s** _out,
    ...
)
{
    dj_container_status_t status;
    struct dj_array_s* result;
    struct dj_array_s* current;
    va_list           args;
    size_t            total_size;
    size_t            current_offset;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // a merge of no arrays is an empty array
    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // first pass: validate element sizes and calculate total size
    total_size = 0;
    va_start(args, _out);

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_array_s*);

        if (current)
        {
            // validate element size match - this is the key validation
            if (current->element_size != _element_size)
            {
                va_end(args);

                return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
            }

            // a total that does not fit is refused
            if (d_ckd_add(&total_size, total_size, current->count))
            {
                va_end(args);

                return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
            }
        }
    }

    va_end(args);

    status = d_array_s_new(_element_size, total_size, &result);

    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: merge all arrays
    current_offset = 0;
    va_start(args, _out);

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args, struct dj_array_s*);

        if ( (current) &&
             (current->count > 0) )
        {
            d_memcpy((char*)result->elements + (current_offset * _element_size),
                     current->elements,
                     current->count * _element_size);

            current_offset += current->count;
        }
    }

    va_end(args);

    result->count = total_size;

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_slice
  Allocate and initialize a new `dj_array_s` as a slice starting from the
  specified index.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        the position the slice starts at, from 0 to the source's
                 count (supports negative indexing); from the end, the slice
                 is empty.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s
  slice; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_slice(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice(&(arr->elements), &(arr->count), _element_size, (const void**)&_source->elements, _source->count, _start);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_slice_reverse
  Allocate and initialize a new dj_array_s as a reversed slice starting from
the specified index.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        the position the slice starts at, from 0 to the source's
                 count (supports negative indexing); from the end, the slice
                 is empty.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array_s slice; NULL_ARGUMENT if _source or _out is NULL;
  INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a range
  is past the end; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_slice_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // the tail from _start, reversed; from the end position, it is empty
    if ( (_start >= 0) &&
         ((size_t)_start == _source->count) )
    {
        arr->elements = NULL;
        arr->count    = 0;
        status        = d_container_status_of(D_CONTAINER_STATUS_OK);
    }
    else
    {
        status = d_array_common_init_copy_reverse(
                     &(arr->elements),
                     &(arr->count),
                     _element_size,
                     _source->elements,
                     _source->count,
                     _start,
                     (dj_index)(_source->count - 1));
    }

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_slice_range
  Allocate and initialize a new dj_array_s as a slice within the specified
range.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created dj_array_s
  slice; NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_slice_range(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_range(&(arr->elements), &(arr->count), _element_size, (const void**)&_source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_s_new_slice_range_reverse
  Allocate and initialize a new dj_array_s as a reversed slice within the
specified range.

Parameter(s):
  _source:       pointer to the source dj_array.
  _element_size: the size, in bytes, of each individual element.
  _start:        starting index for the range (supports negative indexing).
  _end:          ending index for the range (supports negative indexing).
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly created reversed
  dj_array_s slice; NULL_ARGUMENT if _source or _out is NULL;
  INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a range
  is past the end; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_s_new_slice_range_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
    void*                 out_ptr;
    dj_container_status_t status;
    struct dj_array_s*    arr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_alloc(sizeof(struct dj_array_s), &out_ptr);
    arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_range_reverse(&(arr->elements), &(arr->count), _element_size, (const void**)&_source->elements, _source->count, _start, _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->element_size = _element_size;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_append_element
  Append a single element to the end of the array.

Parameter(s):
  _array:        pointer to the dj_array to modify.
  _element_size: the size, in bytes, of each individual element.
  _element:      pointer to the element to append.
Return:
  D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if _array
  or _element is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_append_element(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _element
)
{
    if ( (!_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_append_element(&(_array->elements),
                                         &(_array->count),
                                         _element_size,
                                         _element);
}

/*
d_array_append_elements
  Append multiple elements to the end of the array.

Parameter(s):
  _array:        pointer to the dj_array to modify.
  _element_size: the size, in bytes, of each individual element.
  _elements:     pointer to the elements to append.
  _count:        number of elements to append.
Return:
  D_CONTAINER_STATUS_OK if the elements were appended; NULL_ARGUMENT if
  _array or _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_array_append_elements(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _elements,
    size_t           _count
)
{
    if ( (!_array) ||
         ( (!_elements) &&
         (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_append_elements(&(_array->elements),
                                          &(_array->count),
                                          _element_size,
                                          _elements,
                                          _count);
}

/*
d_array_append_array
  Append all elements from another array.

Parameter(s):
  _array:        pointer to the destination dj_array.
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to the source array elements.
  _count:        number of elements in the source array.
  _index:        index where to insert the source array (unused in append).
Return:
  D_CONTAINER_STATUS_OK if the array was appended; NULL_ARGUMENT if _array or
  _source is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_append_array(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _source,
    size_t           _count,
    dj_index         _index
)
{
    if ( (!_array) ||
         ( (!_source) &&
           (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // for append, ignore the index parameter and append at the end
    return d_array_append_elements(_array,
                                   _element_size,
                                   _source,
                                   _count);
}

/*
d_array_contains
  Check if the given `dj_array` contains a specific value.
  Uses byte-by-byte comparison (memcmp) to find the value.

Parameter(s):
  _array:        pointer to the `dj_array` to search.
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to the value to search for.
Return:
  D_CONTAINER_STATUS_OK if the value was found in the array; NO if not;
  NULL_ARGUMENT if _array or _value is NULL; INVALID_ARGUMENT if
  _element_size is 0.
*/
dj_container_status_t d_array_contains(
    const struct dj_array* _array,
    size_t                 _element_size,
    const void*            _value
)
{
    size_t      i;
    const char* elem_ptr;

    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_array->elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elem_ptr = (const char*)_array->elements;

    for (i = 0; i < _array->count; i++)
    {
        if (memcmp(elem_ptr + (i * _element_size), _value, _element_size) == 0)
        {
            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_array_fill
  Fill the entire `dj_array` with copies of the specified element.

Parameter(s):
  _array:        pointer to the dj_array to fill.
  _element_size: the size, in bytes, of each individual element.
  _fill_element: pointer to the element to fill the array with.
Return:
  D_CONTAINER_STATUS_OK if the array was filled; NULL_ARGUMENT if _array or
  _fill_element is NULL; INVALID_ARGUMENT if _element_size is 0.
*/
dj_container_status_t d_array_fill(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _fill_element
)
{
    if ( (!_array) ||
         (!_fill_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_container_status_of(
        (d_array_common_fill(_array->elements,
                             _array->count,
                             _element_size,
                             _fill_element) < 0)
            ? D_CONTAINER_STATUS_INVALID_ARGUMENT
            : D_CONTAINER_STATUS_OK);
}

/*
d_array_find
  Find the index of the first occurrence of a specific value.
  Uses byte-by-byte comparison (memcmp) to find the value.

Parameter(s):
  _array:        pointer to the dj_array to search.
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to the value to search for.
  _out:          receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence of the
  value; NO if not found; NULL_ARGUMENT if _array, _value or _out is NULL;
  INVALID_ARGUMENT if _element_size is 0. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_array_find(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _value,
    size_t*          _out
)
{
    size_t      i;
    const char* elem_ptr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_array->elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elem_ptr = (const char*)_array->elements;

    for (i = 0; i < _array->count; i++)
    {
        if (memcmp(elem_ptr + (i * _element_size), _value, _element_size) == 0)
        {
            *_out = (size_t)i;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_array_insert_element
  Insert a single element at the specified index.

Parameter(s):
  _array:        pointer to the dj_array to modify.
  _element_size: the size, in bytes, of each individual element.
  _element:      pointer to the element to insert.
  _index:        index where to insert the element (supports negative indexing).
Return:
  D_CONTAINER_STATUS_OK if the element was inserted; NULL_ARGUMENT if _array
  or _element is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if
  an index or a range is past the end; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_insert_element(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _element,
    dj_index         _index
)
{
    if ( (!_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_insert_element(&(_array->elements),
                                         &(_array->count),
                                         _element_size,
                                         _element,
                                         _index);
}

/*
d_array_insert_elements
  Insert multiple elements at the specified index.

Parameter(s):
  _array:        pointer to the dj_array to modify.
  _element_size: the size, in bytes, of each individual element.
  _elements:     pointer to the elements to insert.
  _count:        number of elements to insert.
  _index:        index where to insert the elements (supports negative
                 indexing).
Return:
  D_CONTAINER_STATUS_OK if the elements were inserted; NULL_ARGUMENT if
  _array or _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_insert_elements(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _elements,
    size_t           _count,
    dj_index         _index
)
{
    if ( (!_array) ||
         ( (!_elements) &&
         (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_insert_elements(&(_array->elements),
                                          &(_array->count),
                                          _element_size,
                                          _elements,
                                          _count,
                                          _index);
}

/*
d_array_insert_array
  Insert all elements from another array at the specified index.

Parameter(s):
  _destination:  pointer to the destination dj_array.
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to the source dj_array to insert from.
  _index:        index where to insert the source array (supports negative
                 indexing).
Return:
  D_CONTAINER_STATUS_OK if the array was inserted; NULL_ARGUMENT if
  _destination or _source is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_insert_array(
    struct dj_array*       _destination,
    size_t                 _element_size,
    const struct dj_array* _source,
    dj_index               _index
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_insert_elements(_destination,
                                   _element_size,
                                   _source->elements,
                                   _source->count,
                                   _index);
}

/*
d_array_is_empty
  Check if the array is empty.

Parameter(s):
  _array: pointer to the dj_array to check.
Return:
  D_CONTAINER_STATUS_OK if the array is empty (count is 0); NO if not;
  NULL_ARGUMENT if _array is NULL.
*/
dj_container_status_t d_array_is_empty(
    const struct dj_array* _array
)
{
    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_array->count == 0)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

/*
d_array_prepend_element
  Prepend a single element to the beginning of the array.

Parameter(s):
  _array:        pointer to the dj_array to modify.
  _element_size: the size, in bytes, of each individual element.
  _element:      pointer to the element to prepend.
Return:
  D_CONTAINER_STATUS_OK if the element was prepended; NULL_ARGUMENT if _array
  or _element is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if
  an index or a range is past the end; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_prepend_element(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _element
)
{
    if ( (!_array) ||
         (!_element) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_prepend_element(&_array->elements,
                                          &_array->count,
                                          _element_size,
                                          _element);
}

/*
d_array_prepend_elements
  Prepend multiple elements to the beginning of the array.

Parameter(s):
  _array:        pointer to the dj_array to modify.
  _element_size: the size, in bytes, of each individual element.
  _elements:     pointer to the elements to prepend.
  _count:        number of elements to prepend.
Return:
  D_CONTAINER_STATUS_OK if the elements were prepended; NULL_ARGUMENT if
  _array or _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_prepend_elements(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _elements,
    size_t           _count
)
{
    if ( (!_array) ||
         ( (!_elements) &&
         (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_prepend_elements(&_array->elements,
                                           &_array->count,
                                           _element_size,
                                           _elements,
                                           _count);
}

/*
d_array_prepend_array
  Prepend all elements from another array to the beginning.

Parameter(s):
  _destination:  pointer to the destination dj_array.
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to the source dj_array to prepend from.
Return:
  D_CONTAINER_STATUS_OK if the array was prepended; NULL_ARGUMENT if
  _destination or _source is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_prepend_array(
    struct dj_array*       _destination,
    size_t                 _element_size,
    const struct dj_array* _source
)
{
    if ( (!_destination) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_prepend_elements(_destination,
                                    _element_size,
                                    _source->elements,
                                    _source->count);
}

/*
d_array_resize_amount
  Resize the array by a specific amount (positive to grow, negative to shrink).

Parameter(s):
  _array:        pointer to the dj_array to resize.
  _element_size: the size, in bytes, of each individual element.
  _amount:       amount to resize by (positive to grow, negative to shrink).
Return:
  D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if _array is
  NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
  range is past the end; OVERFLOW if a size computed from a count does not
  fit.
*/
dj_container_status_t d_array_resize_amount(
    struct dj_array* _array,
    size_t           _element_size,
    ssize_t          _amount
)
{
    dj_container_status_t status;
    size_t                new_count;

    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_amount)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    status = d_array_common_resize_amount(_array->elements,
                                      _array->count,
                                      _element_size,
                                      _amount,
                                      &new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    _array->count = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_resize_factor
  Resize the array by a multiplicative factor.

Parameter(s):
  _array:        pointer to the dj_array to resize.
  _element_size: the size, in bytes, of each individual element.
  _factor:       multiplicative factor to resize by.
Return:
  D_CONTAINER_STATUS_OK if the array was resized; NULL_ARGUMENT if _array is
  NULL; INVALID_ARGUMENT if _element_size is 0 or _factor is negative or not
  a number; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_resize_factor(
    struct dj_array* _array,
    size_t           _element_size,
    double           _factor
)
{
    dj_container_status_t status;
    size_t                new_count;

    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (!_element_size) ||
         (_factor <= 0.0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_resize_factor(_array->elements,
                                      _array->count,
                                      _element_size,
                                      _factor,
                                      &new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    _array->count = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_reverse
  Reverses the order of elements in the array.

Parameter(s):
  _array:        pointer to the dj_array to reverse
  _element_size: size in bytes of each element
Return:
  D_CONTAINER_STATUS_OK if the array was reversed; NULL_ARGUMENT if _array is
  NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
  fails.
*/
dj_container_status_t d_array_reverse(
    struct dj_array* _array,
    size_t           _element_size
)
{
    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_reverse(_array->elements,
                                  _array->count,
                                  _element_size);
}

/*
d_array_shift_left
  Shift elements in the dj_array to the left (lossy operation).

Parameter(s):
  _array:        pointer to the dj_array to shift.
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift left.
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _array is
  NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
  range is past the end.
*/
dj_container_status_t d_array_shift_left(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
)
{
    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_shift_left(_array->elements,
                                     _array->count,
                                     _element_size,
                                     _amount);
}

/*
d_array_shift_left_circular
  Shift elements in the dj_array to the left in a circular fashion.

Parameter(s):
  _array:        pointer to the dj_array to shift.
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift left.
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _array is
  NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
  fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_shift_left_circular(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
)
{
    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_shift_left_circular(_array->elements,
                                              _array->count,
                                              _element_size,
                                              _amount);
}

/*
d_array_shift_right
  Shift elements in the dj_array to the right (lossy operation).

Parameter(s):
  _array:        pointer to the dj_array to shift.
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift right.
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _array is
  NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
  range is past the end.
*/
dj_container_status_t d_array_shift_right(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
)
{
    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_shift_right(_array->elements,
                                      _array->count,
                                      _element_size,
                                      _amount);
}

/*
d_array_shift_right_circular
  Shift elements in the dj_array to the right in a circular fashion.

Parameter(s):
  _array:        pointer to the dj_array to shift.
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift right.
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _array is
  NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
  fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_shift_right_circular(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _amount
)
{
    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_array_common_shift_right_circular(_array->elements,
                                               _array->count,
                                               _element_size,
                                               _amount);
}

/*
d_array_internal_position
  Converts a position, a place between elements, to an offset. The positions
of _length elements run from 0, before the first, to _length, after the last;
a negative position counts back from the end, so -1 is before the last
element, as an index of it would be.

Parameter(s):
  _position: the position to convert.
  _length:   the number of elements.
  _out:      receives the offset, from 0 to _length.
Return:
  A boolean value corresponding to either:
  - true, if _position is one of the positions of _length elements, or
  - false, if it is past either end.
*/
static bool
d_array_internal_position(
    dj_index _position,
    size_t   _length,
    size_t*  _out
)
{
    // the end position, after the last element
    if ( (_position >= 0) &&
         ((size_t)_position == _length) )
    {
        *_out = _length;

        return true;
    }

    return d_index_convert_safe(_position, _length, _out);
}

/*
d_array_slice
  Creates a copy of the elements from a position to the end of the array.

Parameter(s):
  _source:       pointer to the source array elements; may be NULL when
                 _length is 0.
  _length:       length of the source array.
  _index:        the position the slice starts at, from 0 to _length; a
                 negative position counts back from the end.
  _element_size: size in bytes of each element
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the sliced elements, or NULL
  for an empty slice (_index at the end); NULL_ARGUMENT if _out is NULL, or
  _source is NULL and _length is not 0; INVALID_ARGUMENT if _element_size is
  0; INDEX_RANGE if _index is past either end; NO_MEMORY if an allocation
  fails; OVERFLOW if a size computed from a count does not fit. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_array_slice(
    void*    _source,
    size_t   _length,
    dj_index _index,
    size_t   _element_size,
    void**   _out
)
{
    void*  result;
    size_t start_index;
    size_t slice_length;
    size_t copy_size;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // a source may be NULL only when it has no elements
    if ( (!_source) &&
         (_length) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!d_array_internal_position(_index, _length, &start_index))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length (from start_index to end of array)
    slice_length = (_length - start_index);

    // an empty slice is NULL
    if (slice_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a slice whose size wraps would copy past a short allocation
    if (d_ckd_mul(&copy_size, slice_length, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate memory for slice
    result = malloc(copy_size);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // copy the sliced data
    d_memcpy(result,
             (char*)_source + (start_index * _element_size),
             copy_size);

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_slice_range
  Creates a copy of the elements between two positions, from _start up to,
but not including, _end.

Parameter(s):
  _source:       pointer to the source array elements; may be NULL when
                 _length is 0.
  _length:       length of the source array.
  _start:        the position the slice starts at, from 0 to _length; a
                 negative position counts back from the end.
  _end:          the position the slice ends at, from _start to _length; a
                 negative position counts back from the end.
  _element_size: size in bytes of each element
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the sliced elements, or NULL
  for an empty slice (_start at _end); NULL_ARGUMENT if _out is NULL, or
  _source is NULL and _length is not 0; INVALID_ARGUMENT if _element_size is
  0; INDEX_RANGE if _start or _end is past either end, or _end is before
  _start; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
  a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_slice_range(
    void*    _source,
    size_t   _length,
    dj_index _start,
    dj_index _end,
    size_t   _element_size,
    void**   _out
)
{
    void*  result;
    size_t start_index;
    size_t end_index;
    size_t slice_length;
    size_t copy_size;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // a source may be NULL only when it has no elements
    if ( (!_source) &&
         (_length) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ( (!d_array_internal_position(_start, _length, &start_index)) ||
         (!d_array_internal_position(_end, _length, &end_index)) ||
         (start_index > end_index) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length
    slice_length = (end_index - start_index);

    // an empty slice is NULL
    if (slice_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a slice whose size wraps would copy past a short allocation
    if (d_ckd_mul(&copy_size, slice_length, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate memory for slice
    result = malloc(copy_size);

    // ensure that memory allocation was successful
    if (!result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // copy the sliced data
    d_memcpy(result,
             (char*)_source + (start_index * _element_size),
             copy_size);

    *_out = result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_sort
  Sorts the elements in the array using the provided comparator function.

Parameter(s):
  _array:        pointer to the dj_array to sort
  _element_size: size in bytes of each element
  _comparator:   function to compare two elements
Return:
  none
*/
void d_array_sort(
    struct dj_array* _array,
    size_t           _element_size,
    fn_comparator    _comparator
)
{
    if ( (!_array)        ||
         (!_element_size) ||
         (!_comparator) )
    {
        return;
    }

    d_array_common_sort(_array->elements,
                        _array->count,
                        _element_size,
                        _comparator);
    return;
}

/*
d_array_free
  Free the memory associated with this dj_array.
  Note that this will free all memory held by this dj_array, but may not
  free the memory associated with the array's elements themselves if they
  contain pointers; the caller is responsible for avoiding memory leaks
  by freeing such elements first if applicable.

Parameter(s):
  _array: the dj_array being freed.
Return:
  none.
*/
void d_array_free(
    struct dj_array* _array
)
{
    if (_array)
    {
        d_array_common_free_elements_arr(_array->elements);

        free(_array);
    }

    return;
}

/*
d_array_s_free
  Free the memory associated with this dj_array_s.
  Note that this will free all memory held by this dj_array_s, but may not
  free the memory associated with the array's elements themselves if they
  contain pointers; the caller is responsible for avoiding memory leaks
  by freeing such elements first if applicable.

Parameter(s):
  _array: the dj_array_s being freed.
Return:
  none.
*/
void d_array_s_free(
    struct dj_array_s* _array
)
{
    if (_array)
    {
        d_array_common_free_elements_arr(_array->elements);

        free(_array);
    }

    return;
}
