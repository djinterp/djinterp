/*******************************************************************************
* djinterp [container]                                               ptr_array.c
*
*   The dj_ptr_array functions ptr_array.h declares, for an array of pointers:
* constructors (arguments, copies, merges, slices), append, insert and
* prepend, search, fill, reverse, sort, resizing, and a free that can also
* free each element (d_ptr_array_deep_free).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/array/ptr_array.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.29
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/ptr_array.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul


//==============================================================================
// 1.  CONSTRUCTOR FUNCTIONS
//==============================================================================

/*
d_ptr_array_new
  Allocate and initialize a new `dj_ptr_array` with specified initial capacity.
*/
dj_container_status_t
d_ptr_array_new(
    size_t                _initial_size,
    struct dj_ptr_array** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_ptr_array),
                             &out_ptr);
    struct dj_ptr_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    void* elements = NULL;

    // the helper stores a `void*` through its first argument, so it must be
    // given the address of a `void*` object rather than of the `void**`
    // member; the member is set from this local afterwards
    status = d_array_common_init_sized(&elements,
                                       &(arr->count),
                                       sizeof(void*),
                                       _initial_size);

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
*/
dj_container_status_t
d_ptr_array_new_default_size(
    struct dj_ptr_array** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_ptr_array_new(D_PTR_ARRAY_DEFAULT_CAPACITY,
                           _out);
}

/*
d_ptr_array_new_from_arr
  Allocate and initialize a new `dj_ptr_array` by copying pointers from an
existing array.
*/
dj_container_status_t
d_ptr_array_new_from_arr(
    const void**          _source,
    size_t                _count,
    struct dj_ptr_array** _out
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_ptr_array),
                             &out_ptr);
    struct dj_ptr_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    void* elements = NULL;

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_from_array(&elements,
                                            &(arr->count),
                                            sizeof(void*),
                                            _source,
                                            _count);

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
*/
dj_container_status_t
d_ptr_array_new_from_args(
    size_t                _arg_count,
    struct dj_ptr_array** _out,
    ...
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_ptr_array),
                             &out_ptr);
    struct dj_ptr_array* arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    va_list args;

    va_start(args,
             _out);

    void* elements = NULL;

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
  Allocate and initialize a new `dj_ptr_array` by copying another
`dj_ptr_array`. This is a shallow copy - the pointers are copied, not the
pointed-to data.
*/
dj_container_status_t
d_ptr_array_new_copy(
    const struct dj_ptr_array* _other,
    struct dj_ptr_array**      _out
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

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_ptr_array),
                             &out_ptr);
    struct dj_ptr_array* arr = out_ptr;

    if (d_container_failed(status))
    {
        return status;
    }

    void* elements = NULL;

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_copy(&elements,
                                      &(arr->count),
                                      sizeof(void*),
                                      _other->elements,
                                      _other->count);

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
*/
dj_container_status_t
d_ptr_array_new_merge(
    size_t                _count,
    struct dj_ptr_array** _out,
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
        return d_ptr_array_new_default_size(_out);
    }

    // first pass: calculate total size needed
    va_list args;

    va_start(args,
             _out);

    struct dj_ptr_array* current    = NULL;
    size_t               total_size = 0;

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_ptr_array*);

        if (current)
        {
            total_size += current->count;
        }
    }

    va_end(args);

    struct dj_ptr_array* result = NULL;

    dj_container_status_t status = d_ptr_array_new(total_size,
                                                   &result);

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // second pass: copy all elements

    va_start(args,
             _out);

    size_t current_offset = 0;

    for (i = 0; i < _count; i++)
    {
        current = va_arg(args,
                         struct dj_ptr_array*);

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
*/
dj_container_status_t
d_ptr_array_new_slice(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    struct dj_ptr_array**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t start_idx = 0;

    // convert negative index to positive
    if (!d_index_convert_safe(_start,
                              _ptr_array->count,
                              &start_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length
    size_t slice_count = (_ptr_array->count - start_idx);

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_ptr_array),
                             &out_ptr);
    struct dj_ptr_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    void* elements = NULL;

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_from_array(&elements,
                                            &(arr->count),
                                            sizeof(void*),
                                            (const void*)(_ptr_array->elements +
                                                          start_idx),
                                            slice_count);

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
*/
dj_container_status_t
d_ptr_array_new_slice_through(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    dj_index                   _end,
    struct dj_ptr_array**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t start_idx = 0;
    size_t end_idx   = 0;

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_start,
                                _ptr_array->count,
                                &start_idx)) ||
         (!d_index_convert_safe(_end,
                                _ptr_array->count,
                                &end_idx)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // validate range (end must be >= start)
    if (end_idx < start_idx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // calculate slice length (inclusive of end)
    size_t slice_count = (end_idx - start_idx + 1);

    void* out_ptr = NULL;

    dj_container_status_t status =
        d_array_common_alloc(sizeof(struct dj_ptr_array),
                             &out_ptr);
    struct dj_ptr_array* arr = out_ptr;

    // ensure that memory allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    void* elements = NULL;

    // relayed through a `void*` local; see d_ptr_array_new
    status = d_array_common_init_from_array(&elements,
                                            &(arr->count),
                                            sizeof(void*),
                                            (const void*)(_ptr_array->elements +
                                                          start_idx),
                                            slice_count);

    if (d_container_failed(status))
    {
        free(arr);

        return status;
    }

    arr->elements = elements;

    *_out = arr;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 2.  ELEMENT MANIPULATION FUNCTIONS
//==============================================================================

/*
d_ptr_array_append_element
  Append a single pointer to the end of the array.
*/
dj_container_status_t
d_ptr_array_append_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local, and written back whatever the result,
    // since the helper may have moved the storage; see d_ptr_array_new
    void* elements = _ptr_array->elements;
    dj_container_status_t status =
        d_array_common_append_element(&elements,
                                      &(_ptr_array->count),
                                      sizeof(void*),
                                      &_element);

    _ptr_array->elements = elements;

    return status;
}

/*
d_ptr_array_append_elements
  Append multiple pointers to the end of the array.
*/
dj_container_status_t
d_ptr_array_append_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
)
{
    if ( (!_ptr_array) ||
         ( (!_elements) &&
           (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local; see d_ptr_array_append_element
    void* elements = _ptr_array->elements;
    dj_container_status_t status =
        d_array_common_append_elements(&elements,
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
*/
dj_container_status_t
d_ptr_array_append_array(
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
*/
dj_container_status_t
d_ptr_array_contains(
    const struct dj_ptr_array* _ptr_array,
    const void*                _value
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_ptr_array->elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    for (size_t i = 0; i < _ptr_array->count; i++)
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
*/
dj_container_status_t
d_ptr_array_fill(
    struct dj_ptr_array* _ptr_array,
    const void*          _fill_element
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    for (size_t i = 0; i < _ptr_array->count; i++)
    {
        _ptr_array->elements[i] = (void*)_fill_element;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_array_find
  Find the index of the first occurrence of a pointer (by identity).
*/
dj_container_status_t
d_ptr_array_find(
    struct dj_ptr_array* _ptr_array,
    const void*          _value,
    size_t*              _out
)
{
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

    for (size_t i = 0; i < _ptr_array->count; i++)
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
*/
dj_container_status_t
d_ptr_array_insert_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element,
    dj_index             _index
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local; see d_ptr_array_append_element
    void* elements = _ptr_array->elements;
    dj_container_status_t status =
        d_array_common_insert_element(&elements,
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
*/
dj_container_status_t
d_ptr_array_insert_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count,
    dj_index             _index
)
{
    if ( (!_ptr_array) ||
         ( (!_elements) &&
           (_count > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // relayed through a `void*` local; see d_ptr_array_append_element
    void* elements = _ptr_array->elements;
    dj_container_status_t status =
        d_array_common_insert_elements(&elements,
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
*/
dj_container_status_t
d_ptr_array_insert_array(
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
*/
dj_container_status_t
d_ptr_array_is_empty(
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
*/
dj_container_status_t
d_ptr_array_prepend_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t bytes     = 0;
    size_t new_count = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count,
                    _ptr_array->count,
                    1)) ||
         (d_ckd_mul(&bytes,
                    new_count,
                    sizeof(void*))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate the array with space for one more element
    void** new_elements = (void**)realloc(_ptr_array->elements,
                                          bytes);

    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // shift existing elements to the right
    for (size_t i = _ptr_array->count; i > 0; i--)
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
*/
dj_container_status_t
d_ptr_array_prepend_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
)
{
    size_t i = 0;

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

    size_t bytes     = 0;
    size_t new_count = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count,
                    _ptr_array->count,
                    _count)) ||
         (d_ckd_mul(&bytes,
                    new_count,
                    sizeof(void*))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate the array
    void** new_elements = (void**)realloc(_ptr_array->elements,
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
*/
dj_container_status_t
d_ptr_array_prepend_array(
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
*/
dj_container_status_t
d_ptr_array_reverse(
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
*/
dj_container_status_t
d_ptr_array_resize_amount(
    struct dj_ptr_array* _ptr_array,
    ssize_t              _amount
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t new_count = 0;

    // calculate new count
    dj_container_status_t status =
        d_array_common_is_valid_resize_amount(_ptr_array->count,
                                              _amount,
                                              &new_count);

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
    if (d_ckd_mul(&bytes,
                  new_count,
                  sizeof(void*)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    void* new_elements = NULL;

    // an array of no pointers has no storage
    if (new_count == 0)
    {
        free(_ptr_array->elements);
    }
    else
    {
        new_elements = realloc(_ptr_array->elements,
                               bytes);

        if (!new_elements)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }
    }

    _ptr_array->elements = (void**)new_elements;

    // those there are more are NULL
    for (size_t i = _ptr_array->count; i < new_count; ++i)
    {
        _ptr_array->elements[i] = NULL;
    }

    _ptr_array->count = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_array_resize_factor
  Resize the array by a multiplication factor.
*/
dj_container_status_t
d_ptr_array_resize_factor(
    struct dj_ptr_array* _ptr_array,
    double               _factor
)
{
    if (!_ptr_array)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_factor < 0.0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    double new_count_d = 0;

    // calculate new count
    dj_container_status_t status =
        d_array_common_is_valid_resize_factor(_ptr_array->count,
                                              _factor,
                                              &new_count_d,
                                              true);

    if (d_container_failed(status))
    {
        return status;
    }

    size_t new_count = (size_t)new_count_d;

    // if no change, return success
    if (new_count == _ptr_array->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a valid count may still have a size that wraps
    if (d_ckd_mul(&bytes,
                  new_count,
                  sizeof(void*)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    void* new_elements = NULL;

    // an array of no pointers has no storage
    if (new_count == 0)
    {
        free(_ptr_array->elements);
    }
    else
    {
        new_elements = realloc(_ptr_array->elements,
                               bytes);

        if (!new_elements)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }
    }

    _ptr_array->elements = (void**)new_elements;

    // those there are more are NULL
    for (size_t i = _ptr_array->count; i < new_count; ++i)
    {
        _ptr_array->elements[i] = NULL;
    }

    _ptr_array->count = new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_ptr_array_sort
  Sort the pointers in the array using the provided comparator function. The
comparator receives pointers to the array elements (i.e., void**).
*/
void
d_ptr_array_sort(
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


//==============================================================================
// 3.  DESTRUCTOR FUNCTIONS
//==============================================================================

/*
d_ptr_array_free
  Free the memory associated with this `dj_ptr_array`. Note: This performs a
shallow free - the pointed-to objects are NOT freed. The caller is responsible
for freeing those if necessary.
*/
void
d_ptr_array_free(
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
objects. Uses the provided free function to free each element.
*/
void
d_ptr_array_deep_free(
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
