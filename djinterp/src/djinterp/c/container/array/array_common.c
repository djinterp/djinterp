/*******************************************************************************
* djinterp [c][container]                                         array_common.c
*
*   The raw-pointer building blocks that array.c, ptr_array.c and their kin
* share: initialisers (sized, from an array or arguments, copies, ranges,
* slices and fills), append, insert and prepend, the shifts, search, sort,
* reverse, resizing, and freeing the elements. Each takes the elements, their
* count and the element size, and holds no state of its own; every size
* computed from a count is checked with d_ckd_* (c/dckdint.h).
*
*
* path:      /src/djinterp/c/container/array/array_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.10.13
*                                                            revised: 2026.11.09
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/array_common.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul


/*
d_array_common_init_sized
  Allocates and initializes elements array with specified size.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _size:         initial size to allocate
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NO_MEMORY if an
  allocation fails.
*/
dj_container_status_t d_array_common_init_sized(
    void**  _destination,
    size_t* _count,
    size_t  _element_size,
    size_t  _size
)
{
    if (_size == 0)
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    *(_destination) = calloc(_size, _element_size);

    if (!*(_destination))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_count) = 0;  // no elements initially, just allocated space

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_from_array
  Initialize elements array from existing array data.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to the source array data to copy from
  _source_count: number of elements in the source array
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; INVALID_ARGUMENT if
  an argument is outside its domain; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_from_array(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
)
{
    if ( (!_source) ||
         (!_source_count) )
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a count whose size wraps would copy past a short allocation
    if (d_ckd_mul(&bytes, _source_count, _element_size))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);

    if (!*(_destination))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    if (!d_memcpy(*(_destination), _source, bytes))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *(_count) = _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_from_args
  Initialize elements array from variadic arguments.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _arg_count:    number of variadic arguments to process
  _args:         va_list containing the variadic arguments
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_from_args(
    void**  _destination,
    size_t* _count,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
)
{
    size_t i;

    if (_arg_count == 0)
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a count whose size wraps would write past a short allocation
    if (d_ckd_mul(&bytes, _arg_count, _element_size))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);

    // ensure that memory allocation was successful
    if (!*(_destination))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    char* elem_ptr = (char*)*(_destination);

    for (i = 0; i < _arg_count; i++)
    {
        // WARNING: this assumes all arguments fit in element_size bytes
        // and are passed by value. For complex types, you may need
        // to pass pointers and dereference them.
        if (_element_size <= sizeof(int))
        {
            int value = va_arg(_args, int);

            d_memcpy(elem_ptr + (i * _element_size), &value, _element_size);
        }
        else if (_element_size <= sizeof(void*))
        {
            void* value = va_arg(_args, void*);

            d_memcpy(elem_ptr + (i * _element_size), &value, _element_size);
        }
        else
        {
            // for larger types, expect pointer to the data
            void* value_ptr = va_arg(_args, void*);

            if (value_ptr)
            {
                d_memcpy(elem_ptr + (i * _element_size), value_ptr, _element_size);
            }
            else
            {
                d_memset(elem_ptr + (i * _element_size), 0, _element_size);
            }
        }
    }

    *(_count) = _arg_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_copy
  Copy initialization from another container's elements.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to the source elements to copy from
  _source_count: number of elements in the source
Return:
  D_CONTAINER_STATUS_OK if copy initialization was successful;
  INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_copy(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
)
{
    return d_array_common_init_from_array(_destination,
                                          _count,
                                          _element_size,
                                          _source,
                                          _source_count);
}

/*
d_array_common_init_copy_reverse
  Initialize a new array by copying elements from source array in reverse order.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to source array
  _source_count: total number of elements in the source array
  _start:        starting index (supports negative indexing)
  _end:          ending index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_copy_reverse(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    dj_index    _start,
    dj_index    _end
)
{
    size_t start_idx, end_idx, copy_count, i;
    const char* src_ptr;
    char* dest_ptr;

    if ( (!_destination) ||
         (!_count) )
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a source may be NULL only when it has no elements; a range of an
    // empty source names no element, so it is past the end
    if ( (!_source) &&
         (_source_count) )
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_start, _source_count, &start_idx)) ||
         (!d_index_convert_safe(_end, _source_count, &end_idx)) )
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (start_idx > end_idx)
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    copy_count = end_idx - start_idx + 1;

    size_t bytes = 0;

    // a range whose size wraps would write past a short allocation
    if (d_ckd_mul(&bytes, copy_count, _element_size))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);

    if (!*(_destination))
    {
        *(_count) = 0;
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    dest_ptr = (char*)*(_destination);

    // copy elements in reverse order
    for (i = 0; i < copy_count; i++)
    {
        src_ptr = (const char*)_source + ((end_idx - i) * _element_size);
        d_memcpy(dest_ptr + (i * _element_size), src_ptr, _element_size);
    }

    *(_count) = copy_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_copy_range
  Initialize a new array by copying a range of elements from source array.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to source array
  _source_count: total number of elements in the source array
  _start:        starting index (supports negative indexing)
  _end:          ending index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_copy_range(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    dj_index    _start,
    dj_index    _end
)
{
    size_t start_idx,
           end_idx,
           copy_count;
    const char* src_ptr;

    if ( (!_destination) ||
         (!_count) )
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a source may be NULL only when it has no elements; a range of an
    // empty source names no element, so it is past the end
    if ( (!_source) &&
         (_source_count) )
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_start, _source_count, &start_idx)) ||
         (!d_index_convert_safe(_end, _source_count, &end_idx)) )
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (start_idx > end_idx)
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    copy_count = end_idx - start_idx + 1;

    size_t bytes = 0;

    // a range whose size wraps would copy past a short allocation
    if (d_ckd_mul(&bytes, copy_count, _element_size))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);
    if (!*(_destination))
    {
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    src_ptr = (const char*)_source + (start_idx * _element_size);
    d_memcpy(*(_destination), src_ptr, bytes);

    *(_count) = copy_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_copy_range_reverse
  Initialize a new array by copying a range from source array in reverse order.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       pointer to source array
  _source_count: total number of elements in the source array
  _start:        starting index (supports negative indexing)
  _end:          ending index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_copy_range_reverse(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    dj_index    _start,
    dj_index    _end
)
{
    return d_array_common_init_copy_reverse(_destination,
                                            _count,
                                            _element_size,
                                            _source,
                                            _source_count,
                                            _start,
                                            _end);
}

/*
d_array_common_init_fill
  Initialize an array with a specified value repeated.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _size:         number of elements to create
  _value:        pointer to value to fill with
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if
  _value is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_fill(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    size_t      _size,
    const void* _value
)
{
    size_t i;
    size_t bytes;
    char*  elem_ptr;

    if (_size == 0)
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_value)
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a size that wraps would allocate less than the loop below writes
    if (d_ckd_mul(&bytes, _size, _element_size))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);
    if (!*(_destination))
    {
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    elem_ptr = (char*)*(_destination);

    for (i = 0; i < _size; i++)
    {
        d_memcpy(elem_ptr + (i * _element_size), _value, _element_size);
    }

    *(_count) = _size;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_slice
  Initialize an array by slicing from a source starting at a given index.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       the address of the source's elements pointer
                 (&array->elements); the elements are read through it
  _source_count: total number of elements in the source array
  _start:        starting index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_slice(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start
)
{
    size_t start_idx,
           copy_count;
    const char* src_ptr;

    if ( (!_destination) ||
         (!_count) ||
         (!_source) )
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the elements may be missing only when there are none
    if ( (!_element_size) ||
         ( (!*(_source)) &&
           (_source_count) ) )
    {
        if (_destination)
        {
            *(_destination) = NULL;
        }

        if (_count)
        {
            *(_count) = 0;
        }

        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a position from 0 to _source_count; at the end, the slice is empty
    if ( (_start >= 0) &&
         ((size_t)_start == _source_count) )
    {
        start_idx = _source_count;
    }
    else if (!d_index_convert_safe(_start, _source_count, &start_idx))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    copy_count = _source_count - start_idx;

    // an empty slice is NULL
    if (copy_count == 0)
    {
        *(_destination) = NULL;
        *(_count)       = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a range whose size wraps would copy past a short allocation
    if (d_ckd_mul(&bytes, copy_count, _element_size))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);
    if (!*(_destination))
    {
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    //   _source points at the source's elements pointer, as every caller
    // passes it (&array->elements); the elements are behind it, not at it
    src_ptr = (const char*)*(_source) + (start_idx * _element_size);
    d_memcpy(*(_destination), src_ptr, bytes);

    *(_count) = copy_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_slice_reverse
  Initialize an array by slicing from source in reverse order.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       the address of the source's elements pointer
                 (&array->elements); the elements are read through it
  _source_count: total number of elements in the source array
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_slice_reverse(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count
)
{
    // the reverse of no elements is an empty array
    if ( (_destination) &&
         (_count) &&
         (_element_size) &&
         (!_source_count) )
    {
        *(_destination) = NULL;
        *(_count)       = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_array_common_init_copy_reverse(_destination,
                                            _count,
                                            _element_size,
                                            (_source) ? *(_source) : NULL,
                                            _source_count,
                                            0,
                                            (dj_index)(_source_count - 1));
}

/*
d_array_common_init_slice_range
  Initialize an array by slicing a range from source.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       the address of the source's elements pointer
                 (&array->elements); the elements are read through it
  _source_count: total number of elements in the source array
  _start:        starting index (supports negative indexing)
  _end:          ending index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_slice_range(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start,
    dj_index     _end
)
{
    return d_array_common_init_copy_range(_destination,
                                          _count,
                                          _element_size,
                                          (_source) ? *(_source) : NULL,
                                          _source_count,
                                          _start,
                                          _end);
}

/*
d_array_common_init_slice_range_reverse
  Initialize an array by slicing a range from source in reverse order.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _element_size: the size, in bytes, of each individual element.
  _source:       the address of the source's elements pointer
                 (&array->elements); the elements are read through it
  _source_count: total number of elements in the source array
  _start:        starting index (supports negative indexing)
  _end:          ending index (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_init_slice_range_reverse(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start,
    dj_index     _end
)
{
    return d_array_common_init_copy_range_reverse(_destination,
                                                  _count,
                                                  _element_size,
                                                  (_source) ? *(_source) : NULL,
                                                  _source_count,
                                                  _start,
                                                  _end);
}

/*
d_array_common_alloc
  Allocate memory for a container structure.

Parameter(s):
  _element_size: the size, in bytes, of a single element.
  _struct_size:  size in bytes of each individual array element.
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to allocated memory;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_array_common_alloc(
    size_t _element_size,
    void** _out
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

    *_out = calloc(1, _element_size);

    return d_container_status_of((*_out)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO_MEMORY);
}

/*
d_array_common_append_element
  Append a single element to the end of the array.

Parameter(s):
  _elements:     pointer to pointer to elements array
  _count:        pointer to current number of elements in array
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to value to append
Return:
  D_CONTAINER_STATUS_OK if element was appended; NULL_ARGUMENT if _elements,
  _count or _value is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY
  if an allocation fails; OVERFLOW if a size computed from a count does not
  fit.
*/
dj_container_status_t d_array_common_append_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value
)
{
    char* elem_ptr;
    void* new_elements;

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an array without storage is empty; storage missing under elements
    // means a broken array
    if ( (!*(_elements)) &&
         (*(_count) > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t new_count = 0;
    size_t bytes     = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count, *(_count), 1)) ||
         (d_ckd_mul(&bytes, new_count, _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate to hold one more element
    new_elements = realloc(*(_elements), bytes);

    // ensure that memory allocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;

    elem_ptr = (char*)(*_elements) + (*_count * _element_size);

    d_memcpy(elem_ptr, _value, _element_size);

    (*_count)++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_append_elements
  Append multiple elements to the end of the array.

Parameter(s):
  _elements:     pointer to pointer to elements array
  _count:        pointer to current number of elements in array
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to source array to append
  _source_count: number of elements to append
Return:
  D_CONTAINER_STATUS_OK if elements were appended; NULL_ARGUMENT if
  _elements, _count or _value is NULL; INVALID_ARGUMENT if _element_size is
  0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit.
*/
dj_container_status_t d_array_common_append_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count
)
{
    char* elem_ptr;
    void* new_elements;

    if (!_source_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an array without storage is empty; storage missing under elements
    // means a broken array
    if ( (!*(_elements)) &&
         (*(_count) > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t new_count = 0;
    size_t bytes     = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count, *(_count), _source_count)) ||
         (d_ckd_mul(&bytes, new_count, _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate to hold additional elements
    new_elements = realloc(*(_elements), bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;

    // the appended run fits: it is part of the size checked above
    elem_ptr = (char*)(*_elements) + (*(_count) * _element_size);
    d_memcpy(elem_ptr, _value, (_source_count * _element_size) );

    *(_count) += _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_calc_capacity
  Calculate appropriate capacity for a requested size.

Parameter(s):
  _requested_size: the minimum size needed
Return:
  Calculated capacity (typically larger than requested size for efficiency).
*/
size_t d_array_common_calc_capacity(
    size_t _requested_size
)
{
    // Use a simple growth strategy: next power of 2 greater than requested size
    size_t capacity = 1;

    if (_requested_size == 0)
    {
        return 1;
    }

    while (capacity < _requested_size)
    {
        // a doubling that does not fit saturates
        if (d_ckd_mul(&capacity, capacity, 2))
        {
            return SIZE_MAX;
        }
    }

    return capacity;
}

/*
d_array_common_contains
  Check if array contains a specific value.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to value to search for
  _comparator:   function to compare elements
Return:
  D_CONTAINER_STATUS_OK if the value was found in the array; NO if not;
  NULL_ARGUMENT if a required pointer is NULL; INVALID_ARGUMENT if an
  argument is outside its domain.
*/
dj_container_status_t d_array_common_contains(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator
)
{
    size_t found_index;

    return d_array_common_find(_elements, _count, _element_size, _value, _comparator, &found_index);
}

/*
d_array_common_fill
  Fill array with a specified value.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: the size, in bytes, of each individual element.
  _fill_value:   pointer to value to fill with
Return:
  Number of elements filled, or -1 if parameters are invalid.
*/
int d_array_common_fill(
    void*       _elements,
    size_t      _count,
    size_t      _element_size,
    const void* _fill_value
)
{
    size_t i;
    char* elem_ptr;

    // an array without storage is empty: nothing to fill
    if ( ( (!_elements) &&
           (_count > 0) ) ||
         (!_element_size) ||
         (!_fill_value) )
    {
        return -1;
    }

    elem_ptr = (char*)_elements;

    for (i = 0; i < _count; i++)
    {
        d_memcpy(elem_ptr + (i * _element_size), _fill_value, _element_size);
    }

    return (int)_count;
}

/*
d_array_common_find
  Find first occurrence of a value in the array.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to value to search for
  _comparator:   function to compare elements
  _out:          receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence; NO if
  not found; NULL_ARGUMENT if _elements, _value, _comparator or _out is NULL;
  INVALID_ARGUMENT if _element_size is 0. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_array_common_find(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
    size_t i;
    const char* elem_ptr;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    // an array without storage is empty
    if ( (!_elements) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    elem_ptr = (const char*)_elements;

    for (i = 0; i < _count; i++)
    {
        if (_comparator(elem_ptr + (i * _element_size), _value) == 0)
        {
            *_out = (size_t)i;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_array_common_find_closest
  Find the closest matching value in a sorted array.

Parameter(s):
  _elements:     pointer to elements array (must be sorted)
  _count:        number of elements
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to value to search for
  _comparator:   function to compare elements
  _out:          receives the position; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out the index of the closest match; NO if not
  found; NULL_ARGUMENT if _elements, _value, _comparator or _out is NULL;
  INVALID_ARGUMENT if _element_size is 0. On a failure or NO, *_out is 0.
*/
dj_container_status_t d_array_common_find_closest(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
    size_t left, right, mid;
    const char* elem_ptr;
    int cmp_result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    // an array without storage is empty
    if ( (!_elements) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_comparator)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    elem_ptr = (const char*)_elements;
    left = 0;
    right = _count - 1;

    while (left <= right)
    {
        mid = left + (right - left) / 2;
        cmp_result = _comparator(elem_ptr + (mid * _element_size), _value);

        if (cmp_result == 0)
        {
            *_out = (size_t)mid;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
        else if (cmp_result < 0)
        {
            left = mid + 1;
        }
        else
        {
            if (mid == 0)
            {
                break;
            }

            right = mid - 1;
        }
    }

    // Return the closest index
    *_out = (size_t)((left < _count) ? left : _count - 1);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_insert_element
  Insert a single element at the specified index.

Parameter(s):
  _elements:     pointer to pointer to elements array
  _count:        pointer to current number of elements
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to value to insert
  _index:        index where to insert (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if element was inserted; NULL_ARGUMENT if _elements,
  _count or _value is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_insert_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    dj_index    _index
)
{
    size_t insert_idx;
    char*  elem_ptr;
    void*  new_elements;

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an array without storage is empty; storage missing under elements
    // means a broken array
    if ( (!*(_elements)) &&
         (*(_count) > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the end position, after the last element, appends; otherwise the
    // index names the element the new one goes before
    if ( (_index >= 0) &&
         ((size_t)_index == *(_count)) )
    {
        insert_idx = *(_count);
    }
    else if (!d_index_convert_safe(_index, *(_count), &insert_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t new_count = 0;
    size_t bytes     = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count, *(_count), 1)) ||
         (d_ckd_mul(&bytes, new_count, _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // reallocate to hold one more element
    new_elements = realloc(*_elements, bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;
    elem_ptr = (char*)(*_elements);

    // Shift elements to the right to make space
    if (insert_idx < *_count)
    {
        memmove(elem_ptr + ((insert_idx + 1) * _element_size),
                elem_ptr + (insert_idx * _element_size),
                (*_count - insert_idx) * _element_size);
    }

    // Insert the new element
    d_memcpy(elem_ptr + (insert_idx * _element_size), _value, _element_size);

    (*_count)++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_insert_elements
  Insert multiple elements at the specified index.

Parameter(s):
  _elements:     pointer to pointer to elements array
  _count:        pointer to current number of elements
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to source array to insert
  _source_count: number of elements to insert
  _index:        index where to insert (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if elements were inserted; NULL_ARGUMENT if
  _elements, _count or _value is NULL; INVALID_ARGUMENT if _element_size is
  0; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_insert_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count,
    dj_index    _index
)
{
    size_t insert_idx;
    char*  elem_ptr;
    void*  new_elements;

    if (!_source_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an array without storage is empty; storage missing under elements
    // means a broken array
    if ( (!*(_elements)) &&
         (*(_count) > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t new_count = 0;
    size_t bytes     = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count, *(_count), _source_count)) ||
         (d_ckd_mul(&bytes, new_count, _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // the end position, after the last element, appends; otherwise the
    // index names the element the new ones go before (an index read against
    // the grown count could name a place past the old end, and the copy
    // would run past the buffer)
    if ( (_index >= 0) &&
         ((size_t)_index == *(_count)) )
    {
        insert_idx = *(_count);
    }
    else if (!d_index_convert_safe(_index, *(_count), &insert_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // reallocate to hold additional elements
    new_elements = realloc(*_elements, bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;
    elem_ptr = (char*)(*_elements);

    // Shift elements to the right to make space
    if (insert_idx < *_count)
    {
        memmove(elem_ptr + ((insert_idx + _source_count) * _element_size),
                elem_ptr + (insert_idx * _element_size),
                (*(_count) - insert_idx) * _element_size);
    }

    // Insert the new elements
    d_memcpy(elem_ptr + (insert_idx * _element_size),
             _value,
             (_source_count * _element_size));

    *(_count) += _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_is_valid_resize_amount
  Check if a resize amount is valid and calculate the result.

Parameter(s):
  _count:  current count
  _amount: amount to resize by (can be negative)
  _result: pointer to store the calculated result
Return:
  D_CONTAINER_STATUS_OK, with *_result the new size; NULL_ARGUMENT if
  _result is NULL; INDEX_RANGE if the new size would be negative; OVERFLOW
  if it does not fit in a size_t.
*/
dj_container_status_t d_array_common_is_valid_resize_amount(
    size_t  _count,
    ssize_t _amount,
    size_t* _result
)
{
    size_t abs_amount;

    if (!_result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_amount >= 0)
    {
        size_t total = 0;

        // growing: a total that does not fit is refused, and *_result kept
        if (d_ckd_add(&total, _count, (size_t)_amount))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        *(_result) = total;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }
    else
    {
        // shrinking: check for underflow; negated in size_t, since
        // -_amount overflows for the most negative ssize_t
        abs_amount = (size_t)0 - (size_t)_amount;

        if (_count < abs_amount)
        {
            return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
        }

        *(_result) = _count - abs_amount;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }
}

/*
d_array_common_is_valid_resize_factor
  Check if a resize factor is valid and calculate the result.

Parameter(s):
  _count:      current count
  _factor:     multiplication factor
  _result:     pointer to store the calculated result
  _round_down: whether to round down fractional results
Return:
  D_CONTAINER_STATUS_OK, with *_result the new size; NULL_ARGUMENT if
  _result is NULL; INVALID_ARGUMENT if _factor is negative or not a number;
  OVERFLOW if the new size does not fit in a size_t.
*/
dj_container_status_t d_array_common_is_valid_resize_factor(
    size_t  _count,
    double  _factor,
    double* _result,
    bool    _round_down
)
{
    double calculated_size;

    if (!_result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // negative, or not a number (every comparison with NaN is false)
    if (!(_factor >= 0.0))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    calculated_size = (double)_count * _factor;

    // (double)SIZE_MAX rounds up to 2^64 where size_t has 64 bits, which
    // already does not fit
    if (calculated_size >= (double)SIZE_MAX)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    if (_round_down)
    {
        *(_result) = floor(calculated_size);
    }
    else
    {
        *(_result) = calculated_size;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}
/*
d_array_common_prepend_element
  Prepend a single element to the beginning of the array.

Parameter(s):
  _elements:     pointer to pointer to elements array
  _count:        pointer to current number of elements
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to value to prepend
Return:
  D_CONTAINER_STATUS_OK if element was prepended; NULL_ARGUMENT if a required
  pointer is NULL; INVALID_ARGUMENT if an argument is outside its domain;
  INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_prepend_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value
)
{
    return d_array_common_insert_element(_elements,
                                         _count,
                                         _element_size,
                                         _value,
                                         0);
}

/*
d_array_common_prepend_elements
  Prepend multiple elements to the beginning of the array.

Parameter(s):
  _elements:     pointer to pointer to elements array
  _count:        pointer to current number of elements
  _element_size: the size, in bytes, of each individual element.
  _value:        pointer to source array to prepend
  _source_count: number of elements to prepend
Return:
  D_CONTAINER_STATUS_OK if elements were prepended; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_prepend_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count
)
{
    return d_array_common_insert_elements(_elements,
                                          _count,
                                          _element_size,
                                          _value,
                                          _source_count,
                                          0);
}

/*
d_array_common_resize_amount
  Resize array by a specified amount.

Parameter(s):
  _elements:     pointer to elements array
  _count:        current number of elements
  _element_size: the size, in bytes, of each individual element.
  _amount:       amount to resize by (can be negative)
  _out:          receives the new size.
Return:
  D_CONTAINER_STATUS_OK, with *_out the new size; NULL_ARGUMENT if
  _elements or _out is NULL; INVALID_ARGUMENT if _element_size is 0; or the
  size check's failure: INDEX_RANGE if the new size would be negative,
  OVERFLOW if it does not fit. *_out is 0 unless the status is OK.
*/
dj_container_status_t d_array_common_resize_amount(
    void*   _elements,
    size_t  _count,
    size_t  _element_size,
    ssize_t _amount,
    size_t* _out
)
{
    dj_container_status_t status;
    size_t                result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    // an array without storage is empty
    if ( (!_elements) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_is_valid_resize_amount(_count, _amount, &result);

    // the check's code says why the new size is refused
    if (d_container_failed(status))
    {
        return status;
    }

    *_out = (size_t)result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_resize_factor
  Resize array by a multiplication factor.

Parameter(s):
  _elements:     pointer to elements array
  _count:        current number of elements
  _element_size: the size, in bytes, of each individual element.
  _factor:       multiplication factor
  _out:          receives the new size.
Return:
  D_CONTAINER_STATUS_OK, with *_out the new size; NULL_ARGUMENT if
  _elements or _out is NULL; INVALID_ARGUMENT if _element_size is 0; or the
  size check's failure: INVALID_ARGUMENT for a factor that is negative or
  not a number, OVERFLOW if the new size does not fit. *_out is 0 unless
  the status is OK.
*/
dj_container_status_t d_array_common_resize_factor(
    void*   _elements,
    size_t  _count,
    size_t  _element_size,
    double  _factor,
    size_t* _out
)
{
    dj_container_status_t status;
    double                result;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    // an array without storage is empty
    if ( (!_elements) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_array_common_is_valid_resize_factor(_count,
                                                   _factor,
                                                   &result,
                                                   true);

    // the check's code says why the new size is refused
    if (d_container_failed(status))
    {
        return status;
    }

    *_out = (size_t)result;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_reverse
  Reverse the order of elements in the array.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: the size, in bytes, of each individual element.
Return:
  D_CONTAINER_STATUS_OK if reverse was successful; NULL_ARGUMENT if _elements
  is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
  fails.
*/
dj_container_status_t d_array_common_reverse(
    void*  _elements,
    size_t _count,
    size_t _element_size
)
{
    size_t i;
    char*  left_ptr;
    char*  right_ptr;
    char*  temp_buffer;

    if (_count <= 1)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    temp_buffer = malloc(_element_size);

    if (!temp_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    left_ptr  = (char*)_elements;
    right_ptr = (char*)_elements + ((_count - 1) * _element_size);

    for (i = 0; i < _count / 2; i++)
    {
        // swap elements
        if ( d_memcpy(temp_buffer, left_ptr, _element_size) &&
             d_memcpy(left_ptr, right_ptr, _element_size)   &&
             d_memcpy(right_ptr, temp_buffer, _element_size) )
        {
            left_ptr  += _element_size;
            right_ptr -= _element_size;
        }
        else
        {
            free(temp_buffer);

            return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
        }
    }

    free(temp_buffer);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_shift_left
  Shift elements left within existing array (lossy).

Parameter(s):
  _elements:     pointer to elements array
  _count:        current number of elements
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _elements
  is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or
  a range is past the end.
*/
dj_container_status_t d_array_common_shift_left(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
)
{
    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // an array without storage is empty
    if ( (!_elements) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }
    else if (_amount >= _count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);  // would shift all elements out
    }

    memmove(_elements,
            (char*)_elements + (_amount * _element_size),
            (_count - _amount) * _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_array_common_shift_left_circular
  Circularly shift elements left by the specified amount. Elements that would
  be shifted out of the left end wrap around to the right end.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements in the array
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift left
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _elements
  is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
  fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_shift_left_circular(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
)
{
    size_t effective_shift;
    char* temp_buffer;
    char* elem_ptr;

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // reduce amount to within array bounds using modulo
    effective_shift = _amount % _count;

    if (effective_shift == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);  // no actual shift needed
    }

    size_t bytes = 0;

    // the run is shorter than the array, so this fails only for an array
    // whose own size cannot exist
    if (d_ckd_mul(&bytes, effective_shift, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate temporary buffer for the elements that will wrap around
    temp_buffer = malloc(bytes);

    if (!temp_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    elem_ptr = (char*)_elements;

    // save the elements that will wrap around (first 'effective_shift'
    // elements)
    d_memcpy(temp_buffer, elem_ptr, bytes);

    // shift remaining elements left
    memmove(elem_ptr,
            elem_ptr + (effective_shift * _element_size),
            (_count - effective_shift) * _element_size);

    // place wrapped elements at the end
    d_memcpy(elem_ptr + ((_count - effective_shift) * _element_size),
             temp_buffer,
             effective_shift * _element_size);

    free(temp_buffer);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_shift_right
  Shift elements right within existing array (lossy).

Parameter(s):
  _elements:     pointer to elements array
  _count:        current number of elements
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _elements
  is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or
  a range is past the end.
*/
dj_container_status_t d_array_common_shift_right(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
)
{
    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // an array without storage is empty
    if ( (!_elements) &&
         (_count > 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (_amount >= _count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);  // would shift all elements out
    }

    memmove((char*)_elements + (_amount * _element_size),
            _elements,
            (_count - _amount) * _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/*
d_array_common_shift_right_circular
  Circularly shift elements right by the specified amount. Elements that would
  be shifted out of the right end wrap around to the left end.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements in the array
  _element_size: the size, in bytes, of each individual element.
  _amount:       number of positions to shift right
Return:
  D_CONTAINER_STATUS_OK if shift was successful; NULL_ARGUMENT if _elements
  is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
  fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_array_common_shift_right_circular(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
)
{
    size_t effective_shift;
    char* temp_buffer;
    char* elem_ptr;

    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (_amount == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // Reduce amount to within array bounds using modulo
    effective_shift = _amount % _count;

    if (effective_shift == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);  // no actual shift needed
    }

    size_t bytes = 0;

    // the run is shorter than the array, so this fails only for an array
    // whose own size cannot exist
    if (d_ckd_mul(&bytes, effective_shift, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // Allocate temporary buffer for the elements that will wrap around
    temp_buffer = malloc(bytes);
    if (!temp_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    elem_ptr = (char*)_elements;

    // Save the elements that will wrap around (last 'effective_shift' elements)
    d_memcpy(temp_buffer,
             elem_ptr + ((_count - effective_shift) * _element_size),
             bytes);

    // Shift remaining elements right
    memmove(elem_ptr + (effective_shift * _element_size),
            elem_ptr,
            (_count - effective_shift) * _element_size);

    // Place wrapped elements at the beginning
    d_memcpy(elem_ptr, temp_buffer, effective_shift * _element_size);

    free(temp_buffer);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_sort
  Sort elements in the array using provided comparator.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: the size, in bytes, of each individual element.
  _comparator:   function to compare elements
Return:
  none
*/
void d_array_common_sort(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    fn_comparator _comparator
)
{
    if ( (!_elements)     ||
         (!_element_size) ||
         (!_comparator)   ||
         (_count <= 1) )
    {
        return;
    }

    qsort(_elements, _count, _element_size, _comparator);

    return;
}

/*
d_array_common_free_elements_arr
  Free container elements safely.

Parameter(s):
  _elements: pointer to the elements to be freed
Return:
  none
*/
void d_array_common_free_elements_arr(
    void* _elements
)
{
    if (_elements)
    {
        free(_elements);

        return;
    }

    return;
}

/*
d_array_common_free_elements_deep
  Free container elements safely using a custom free function.

Parameter(s):
  _count:    number of elements to free
  _elements: pointer to elements array to be freed
  _free_fn:  function to free each element
Return:
  none.
*/
void d_array_common_free_elements_deep(
    size_t  _count,
    void**  _elements,
    fn_free _free_fn
)
{
    size_t i;

    if ( (!_count)    ||
         (!_elements) ||
         (!_free_fn) )
    {
        return;
    }

    // Free each element
    for (i = 0; i < _count; i++)
    {
        if (_elements[i])
        {
            _free_fn(_elements[i]);

            _elements[i] = NULL;  // Optional: set to NULL after freeing
        }
    }

    // free the array itself
    free(_elements);

    return;
}
