/*******************************************************************************
* djinterp [container]                                                   array.c
*
*   The dj_array functions array.h declares: constructors from arguments,
* buffers, copies, fills, merges and slices (each with a d_array_s_ form),
* append, insert and prepend, search, fill, reverse, resizing and the shifts.
* The element work is array_common.c's; this file adds the dj_array that owns
* the elements and their count.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/array/array.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.30
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/array.h"  // corresponding header
// std
#include <stdarg.h>  // va_list, va_start, va_end, va_arg
#include <stdlib.h>  // free, realloc, malloc
#include <string.h>  // memcmp
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul


/*
d_array_new
  Allocate and initialize a new `dj_array` with specified element size and
capacity.
*/
dj_container_status_t
d_array_new(
    size_t            _element_size,
    size_t            _initial_size,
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_sized(&(arr->elements),
                                       &(arr->count),
                                       _element_size,
                                       _initial_size);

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
*/
dj_container_status_t
d_array_new_default_size(
    size_t            _element_size,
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

    return d_array_new(_element_size,
                       D_ARRAY_DEFAULT_CAPACITY,
                       _out);
}

/*
d_array_new_from_arr
  Allocate and initialize a new `dj_array` by copying data from an existing
array.
*/
dj_container_status_t
d_array_new_from_arr(
    size_t            _element_size,
    const void*       _source,
    size_t            _source_count,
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

    if ( (!_source) &&
         (_source_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_from_array(&(arr->elements),
                                            &(arr->count),
                                            _element_size,
                                            _source,
                                            _source_count);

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
*/
dj_container_status_t
d_array_new_from_args(
    size_t            _element_size,
    size_t            _arg_count,
    struct dj_array** _out,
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    va_list args;

    va_start(args,
             _out);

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
*/
dj_container_status_t
d_array_new_copy(
    const struct dj_array* _source,
    size_t                 _element_size,
    struct dj_array**      _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy(&(arr->elements),
                                      &(arr->count),
                                      _element_size,
                                      _source->elements,
                                      _source->count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_copy_through
  Allocate and initialize a new dj_array by copying a range from another
dj_array.
*/
dj_container_status_t
d_array_new_copy_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocationw was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_through(&(arr->elements),
                                              &(arr->count),
                                              _element_size,
                                              _source->elements,
                                              _source->count,
                                              _start,
                                              _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_copy_through_reverse
  Allocate and initialize a new dj_array by copying a range from another
dj_array in reverse order.
*/
dj_container_status_t
d_array_new_copy_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocationw was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_through_reverse(&(arr->elements),
                                                      &(arr->count),
                                                      _element_size,
                                                      _source->elements,
                                                      _source->count,
                                                      _start,
                                                      _end);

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
*/
dj_container_status_t
d_array_new_fill(
    size_t            _element_size,
    size_t            _initial_size,
    const void*       _value,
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

    if ( (!_value) &&
         (_initial_size > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocationw was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_fill(&(arr->elements),
                                      &(arr->count),
                                      _element_size,
                                      _initial_size,
                                      _value);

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
*/
dj_container_status_t
d_array_new_merge(
    size_t            _element_size,
    size_t            _count,
    struct dj_array** _out,
    ...
)
{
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
    va_list args;

    va_start(args,
             _out);

    struct dj_array* current    = NULL;
    size_t           total_size = 0;

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_array*);

        // a total that does not fit is refused
        if ( (current) &&
             (d_ckd_add(&total_size,
                        total_size,
                        current->count)) )
        {
            va_end(args);

            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }
    }

    va_end(args);

    struct dj_array* result = NULL;

    dj_container_status_t status = d_array_new(_element_size,
                                               total_size,
                                               &result);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // merge all arrays
    va_start(args,
             _out);

    size_t current_offset = 0;

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_array*);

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
*/
dj_container_status_t
d_array_new_slice(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array**      _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice(&(arr->elements),
                                       &(arr->count),
                                       _element_size,
                                       (const void**)&_source->elements,
                                       _source->count,
                                       _start);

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
*/
dj_container_status_t
d_array_new_slice_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array**      _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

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
        status = d_array_common_init_copy_through_reverse(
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
d_array_new_slice_through
  Allocate and initialize a new dj_array as a slice within the specified range.
*/
dj_container_status_t
d_array_new_slice_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_through(&(arr->elements),
                                               &(arr->count),
                                               _element_size,
                                               (const void**)&_source->elements,
                                               _source->count,
                                               _start,
                                               _end);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_new_slice_through_reverse
  Allocate and initialize a new dj_array as a reversed slice within the
specified range.
*/
dj_container_status_t
d_array_new_slice_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array**      _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status = d_array_common_alloc(sizeof(struct dj_array),
                                                        &out_ptr);
    struct dj_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_through_reverse(
                 &(arr->elements),
                 &(arr->count),
                 _element_size,
                 (const void**)&_source->elements,
                 _source->count,
                 _start,
                 _end);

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
*/
dj_container_status_t
d_array_s_new(
    size_t              _element_size,
    size_t              _initial_size,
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_sized(&(arr->elements),
                                       &(arr->count),
                                       _element_size,
                                       _initial_size);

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
*/
dj_container_status_t
d_array_s_new_default_size(
    size_t              _element_size,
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

    return d_array_s_new(_element_size,
                         D_ARRAY_DEFAULT_CAPACITY,
                         _out);
}

/*
d_array_s_new_from_arr
  Allocate and initialize a new dj_array_s by copying data from an existing
array.
*/
dj_container_status_t
d_array_s_new_from_arr(
    size_t              _element_size,
    const void*         _source,
    size_t              _source_count,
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

    if ( (!_source) &&
         (_source_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_from_array(&(arr->elements),
                                            &(arr->count),
                                            _element_size,
                                            _source,
                                            _source_count);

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
*/
dj_container_status_t
d_array_s_new_from_args(
    size_t              _element_size,
    size_t              _arg_count,
    struct dj_array_s** _out,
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    va_list args;

    va_start(args,
             _out);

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
*/
dj_container_status_t
d_array_s_new_copy(
    const struct dj_array* _source,
    size_t                 _element_size,
    struct dj_array_s**    _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy(&(arr->elements),
                                      &(arr->count),
                                      _element_size,
                                      _source->elements,
                                      _source->count);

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
d_array_s_new_copy_through
  Allocate and initialize a new `dj_array_s` by copying a range from another
`dj_array`.
*/
dj_container_status_t
d_array_s_new_copy_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_through(&(arr->elements),
                                              &(arr->count),
                                              _element_size,
                                              _source->elements,
                                              _source->count,
                                              _start,
                                              _end);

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
d_array_s_new_copy_through_reverse
  Allocate and initialize a new dj_array_s by copying a range from another
dj_array in reverse order.
*/
dj_container_status_t
d_array_s_new_copy_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_copy_through_reverse(&(arr->elements),
                                                      &(arr->count),
                                                      _element_size,
                                                      _source->elements,
                                                      _source->count,
                                                      _start,
                                                      _end);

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
  Allocate and initialize a new `dj_array_s` filled with copies of a given
value.
*/
dj_container_status_t
d_array_s_new_fill(
    size_t              _element_size,
    size_t              _initial_size,
    const void*         _value,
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

    // a fill of no elements needs no value
    if ( (!_value) &&
         (_initial_size > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_fill(&(arr->elements),
                                      &(arr->count),
                                      _element_size,
                                      _initial_size,
                                      _value);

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
*/
dj_container_status_t
d_array_s_new_merge(
    size_t              _element_size,
    size_t              _count,
    struct dj_array_s** _out,
    ...
)
{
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

    va_list args;

    va_start(args,
             _out);

    struct dj_array_s* current    = NULL;
    size_t             total_size = 0;

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_array_s*);

        if (current)
        {
            // validate element size match - this is the key validation
            if (current->element_size != _element_size)
            {
                va_end(args);

                return d_container_status_of(
                           D_CONTAINER_STATUS_INVALID_ARGUMENT);
            }

            // a total that does not fit is refused
            if (d_ckd_add(&total_size,
                          total_size,
                          current->count))
            {
                va_end(args);

                return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
            }
        }
    }

    va_end(args);

    struct dj_array_s* result = NULL;

    dj_container_status_t status = d_array_s_new(_element_size,
                                                 total_size,
                                                 &result);

    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: merge all arrays
    va_start(args,
             _out);

    size_t current_offset = 0;

    for (size_t i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_array_s*);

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
*/
dj_container_status_t
d_array_s_new_slice(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array_s**    _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice(&(arr->elements),
                                       &(arr->count),
                                       _element_size,
                                       (const void**)&_source->elements,
                                       _source->count,
                                       _start);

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
  Allocate and initialize a new dj_array_s as a reversed slice starting from the
specified index.
*/
dj_container_status_t
d_array_s_new_slice_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    struct dj_array_s**    _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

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
        status = d_array_common_init_copy_through_reverse(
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
d_array_s_new_slice_through
  Allocate and initialize a new dj_array_s as a slice within the specified
range.
*/
dj_container_status_t
d_array_s_new_slice_through(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_through(&(arr->elements),
                                               &(arr->count),
                                               _element_size,
                                               (const void**)&_source->elements,
                                               _source->count,
                                               _start,
                                               _end);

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
d_array_s_new_slice_through_reverse
  Allocate and initialize a new dj_array_s as a reversed slice within the
specified range.
*/
dj_container_status_t
d_array_s_new_slice_through_reverse(
    const struct dj_array* _source,
    size_t                 _element_size,
    dj_index               _start,
    dj_index               _end,
    struct dj_array_s**    _out
)
{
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_array_s),
                             &out_ptr);
    struct dj_array_s* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_array_common_init_slice_through_reverse(
                 &(arr->elements),
                 &(arr->count),
                 _element_size,
                 (const void**)&_source->elements,
                 _source->count,
                 _start,
                 _end);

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
*/
dj_container_status_t
d_array_append_element(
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
*/
dj_container_status_t
d_array_append_elements(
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
*/
dj_container_status_t
d_array_append_array(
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

    // an append goes at the end: the index, which the family's signature
    // carries, is not read
    (void)_index;

    return d_array_append_elements(_array,
                                   _element_size,
                                   _source,
                                   _count);
}

/*
d_array_contains
  Check if the given `dj_array` contains a specific value. Uses byte-by-byte
comparison (memcmp) to find the value.
*/
dj_container_status_t
d_array_contains(
    const struct dj_array* _array,
    size_t                 _element_size,
    const void*            _value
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

    if (!_array->elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    const char* elem_ptr = (const char*)_array->elements;

    for (size_t i = 0; i < _array->count; i++)
    {
        if (memcmp(elem_ptr + (i * _element_size),
                   _value,
                   _element_size) == 0)
        {
            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_array_fill
  Fill the entire `dj_array` with copies of the specified element.
*/
dj_container_status_t
d_array_fill(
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

    return d_container_status_of((d_array_common_fill(_array->elements,
                                                      _array->count,
                                                      _element_size,
                                                      _fill_element) < 0)
                                     ? D_CONTAINER_STATUS_INVALID_ARGUMENT
                                     : D_CONTAINER_STATUS_OK);
}

/*
d_array_find
  Find the index of the first occurrence of a specific value. Uses byte-by-byte
comparison (memcmp) to find the value.
*/
dj_container_status_t
d_array_find(
    struct dj_array* _array,
    size_t           _element_size,
    const void*      _value,
    size_t*          _out
)
{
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

    const char* elem_ptr = (const char*)_array->elements;

    for (size_t i = 0; i < _array->count; i++)
    {
        if (memcmp(elem_ptr + (i * _element_size),
                   _value,
                   _element_size) == 0)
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
*/
dj_container_status_t
d_array_insert_element(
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
*/
dj_container_status_t
d_array_insert_elements(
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
*/
dj_container_status_t
d_array_insert_array(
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
*/
dj_container_status_t
d_array_is_empty(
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
*/
dj_container_status_t
d_array_prepend_element(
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
*/
dj_container_status_t
d_array_prepend_elements(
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
*/
dj_container_status_t
d_array_prepend_array(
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

/**
 * @brief Gives an array another number of elements, and the storage for them.
 *
 * @param[in,out] _array         the array.
 * @param[in]     _element_size  the size, in bytes, of each element; not 0.
 * @param[in]     _new_count     how many elements it is to have. Those there
 *                               are more are zeros.
 * @return D_CONTAINER_STATUS_OK; or, with the array as it was, OVERFLOW if
 *         their size does not fit, or NO_MEMORY if it is not to be had.
 */
static
dj_container_status_t
d_internal_array_resize(
    struct dj_array* _array,
    size_t           _element_size,
    size_t           _new_count
)
{
    size_t bytes = 0;

    if (d_ckd_mul(&bytes,
                  _new_count,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    if (_new_count == _array->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    void* new_elements = NULL;

    // an array of no elements has no storage
    if (bytes == 0)
    {
        free(_array->elements);
    }
    else
    {
        new_elements = realloc(_array->elements,
                               bytes);

        if (!new_elements)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }
    }

    if (_new_count > _array->count)
    {
        d_memset((char*)new_elements + (_array->count * _element_size),
                 0,
                 (_new_count - _array->count) * _element_size);
    }

    _array->elements = new_elements;
    _array->count    = _new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_resize_amount
  Resize the array by a specific amount (positive to grow, negative to shrink).
*/
dj_container_status_t
d_array_resize_amount(
    struct dj_array* _array,
    size_t           _element_size,
    ssize_t          _amount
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

    if (!_amount)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t new_count = 0;

    dj_container_status_t status =
        d_array_common_resize_amount(_array->elements,
                                     _array->count,
                                     _element_size,
                                     _amount,
                                     &new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_array_resize(_array,
                                   _element_size,
                                   new_count);
}

/*
d_array_resize_factor
  Resize the array by a multiplicative factor.
*/
dj_container_status_t
d_array_resize_factor(
    struct dj_array* _array,
    size_t           _element_size,
    double           _factor
)
{
    if (!_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (!_element_size) ||
         (_factor <= 0.0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t new_count = 0;

    dj_container_status_t status =
        d_array_common_resize_factor(_array->elements,
                                     _array->count,
                                     _element_size,
                                     _factor,
                                     &new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    return d_internal_array_resize(_array,
                                   _element_size,
                                   new_count);
}

/*
d_array_reverse
  Reverses the order of elements in the array.
*/
dj_container_status_t
d_array_reverse(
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
*/
dj_container_status_t
d_array_shift_left(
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
*/
dj_container_status_t
d_array_shift_left_circular(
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
*/
dj_container_status_t
d_array_shift_right(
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
*/
dj_container_status_t
d_array_shift_right_circular(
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

/**
 * @brief Converts a position, a place between elements, to an offset. The
 *        positions of _length elements run from 0, before the first, to
 *        _length, after the last; a negative position counts back from the end,
 *        so -1 is before the last element, as an index of it would be.
 *
 * @param[in]  _position  the position to convert.
 * @param[in]  _length    the number of elements.
 * @param[out] _out       receives the offset, from 0 to _length.
 * @return `true` if _position is one of the positions of _length elements;
 *         `false` if it is past either end.
 */
static
bool
d_internal_array_position(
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

    return d_index_convert_safe(_position,
                                _length,
                                _out);
}

/*
d_array_slice
  Creates a copy of the elements from a position to the end of the array.
*/
dj_container_status_t
d_array_slice(
    void*    _source,
    size_t   _length,
    dj_index _index,
    size_t   _element_size,
    void**   _out
)
{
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

    size_t start_index = 0;

    if (!d_internal_array_position(_index,
                                   _length,
                                   &start_index))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length (from start_index to end of array)
    size_t slice_length = (_length - start_index);

    // an empty slice is NULL
    if (slice_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t copy_size = 0;

    // a slice whose size wraps would copy past a short allocation
    if (d_ckd_mul(&copy_size,
                  slice_length,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate memory for slice
    void* result = malloc(copy_size);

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
  Creates a copy of the elements between two positions, from _start up to, but
not including, _end.
*/
dj_container_status_t
d_array_slice_range(
    void*    _source,
    size_t   _length,
    dj_index _start,
    dj_index _end,
    size_t   _element_size,
    void**   _out
)
{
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

    size_t start_index = 0;
    size_t end_index   = 0;

    if ( (!d_internal_array_position(_start,
                                     _length,
                                     &start_index))  ||
         (!d_internal_array_position(_end,
                                     _length,
                                     &end_index))    ||
         (start_index > end_index) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length
    size_t slice_length = (end_index - start_index);

    // an empty slice is NULL
    if (slice_length == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t copy_size = 0;

    // a slice whose size wraps would copy past a short allocation
    if (d_ckd_mul(&copy_size,
                  slice_length,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate memory for slice
    void* result = malloc(copy_size);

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
*/
void
d_array_sort(
    struct dj_array* _array,
    size_t           _element_size,
    fn_comparator    _comparator
)
{
    if ( (!_array)         ||
         (!_element_size)  ||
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
  Free the memory associated with this dj_array. Note that this will free all
memory held by this dj_array, but may not free the memory associated with the
array's elements themselves if they contain pointers; the caller is responsible
for avoiding memory leaks by freeing such elements first if applicable.
*/
void
d_array_free(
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
  Free the memory associated with this dj_array_s. Note that this will free all
memory held by this dj_array_s, but may not free the memory associated with the
array's elements themselves if they contain pointers; the caller is responsible
for avoiding memory leaks by freeing such elements first if applicable.
*/
void
d_array_s_free(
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
