/*******************************************************************************
* djinterp [container]                                            array_common.c
*
*   The raw-pointer building blocks that array.c, ptr_array.c and their kin
* share: initialisers (sized, from an array or arguments, copies, ranges,
* slices and fills), append, insert and prepend, the shifts, search, sort,
* reverse, resizing, and freeing the elements. Each takes the elements, their
* count and the element size, and holds no state of its own; every size
* computed from a count is checked with d_ckd_* (c/dckdint.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/array/array_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.10.13
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/array/array_common.h"  // corresponding header
// std
#include <math.h>    // floor
#include <stdarg.h>  // va_list, va_arg
#include <stdlib.h>  // calloc, free, malloc, qsort, realloc
#include <string.h>  // memmove
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul
#include "../container_internal.h"  // d_internal_container_put
#include "../../../../../inc/djinterp/c/memory/dmemory.h"  // d_memcpy, d_memset
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


/*
d_array_common_init_sized
  Allocates and initializes elements array with specified size.
*/
dj_container_status_t
d_array_common_init_sized(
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

    *(_destination) = calloc(_size,
                             _element_size);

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
*/
dj_container_status_t
d_array_common_init_from_array(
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
    if (d_ckd_mul(&bytes,
                  _source_count,
                  _element_size))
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

    if (!d_memcpy(*(_destination),
                  _source,
                  bytes))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *(_count) = _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_from_args
  Initialize elements array from variadic arguments.
*/
dj_container_status_t
d_array_common_init_from_args(
    void**  _destination,
    size_t* _count,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
)
{
    if (_arg_count == 0)
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a count whose size wraps would write past a short allocation
    if (d_ckd_mul(&bytes,
                  _arg_count,
                  _element_size))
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

    for (size_t i = 0; i < _arg_count; i++)
    {
        // WARNING: this assumes all arguments fit in element_size bytes
        // and are passed by value. For complex types, you may need
        // to pass pointers and dereference them.
        if (_element_size <= sizeof(int))
        {
            int value = va_arg(_args,
                               int);

            d_internal_container_put_int(elem_ptr + (i * _element_size),
                                         value,
                                         _element_size);
        }
        else if (_element_size <= sizeof(void*))
        {
            void* value = va_arg(_args,
                                 void*);

            d_memcpy(elem_ptr + (i * _element_size),
                     &value,
                     _element_size);
        }
        else
        {
            // for larger types, expect pointer to the data
            void* value_ptr = va_arg(_args,
                                     void*);

            if (value_ptr)
            {
                d_memcpy(elem_ptr + (i * _element_size),
                         value_ptr,
                         _element_size);
            }
            else
            {
                d_memset(elem_ptr + (i * _element_size),
                         0,
                         _element_size);
            }
        }
    }

    *(_count) = _arg_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_copy
  Copy initialization from another container's elements.
*/
dj_container_status_t
d_array_common_init_copy(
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

/**
 * @brief Clears a copy's outputs and gives the status it failed with.
 *
 * @param[out] _destination  receives NULL; may be NULL.
 * @param[out] _count        receives 0; may be NULL.
 * @param[in]  _code         the failure's code.
 * @return the status that carries _code.
 */
static
dj_container_status_t
d_internal_array_common_clear_out(
    void**                   _destination,
    size_t*                  _count,
    enum dj_container_status _code
)
{
    if (_destination)
    {
        *(_destination) = NULL;
    }

    if (_count)
    {
        *(_count) = 0;
    }

    return d_container_status_of(_code);
}

/*
d_array_common_init_copy_through_reverse
  Initialize a new array with the elements from _start through _end, both
included, in reverse order.
*/
dj_container_status_t
d_array_common_init_copy_through_reverse(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    dj_index    _start,
    dj_index    _end
)
{
    if ( (!_destination) ||
         (!_count) )
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a source may be NULL only when it has no elements; a range of an
    // empty source names no element, so it is past the end
    if ( (!_source) &&
         (_source_count) )
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t start_idx = 0;
    size_t end_idx   = 0;

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_start,
                                _source_count,
                                &start_idx)) ||
         (!d_index_convert_safe(_end,
                                _source_count,
                                &end_idx)) )
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (start_idx > end_idx)
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t copy_count = end_idx - start_idx + 1;

    size_t bytes = 0;

    // a range whose size wraps would write past a short allocation
    if (d_ckd_mul(&bytes,
                  copy_count,
                  _element_size))
    {
        return d_internal_array_common_clear_out(_destination,
                                                 _count,
                                                 D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);

    if (!*(_destination))
    {
        return d_internal_array_common_clear_out(_destination,
                                                 _count,
                                                 D_CONTAINER_STATUS_NO_MEMORY);
    }

    char* dest_ptr = (char*)*(_destination);

    // copy elements in reverse order
    for (size_t i = 0; i < copy_count; i++)
    {
        const char* src_ptr = (const char*)_source +
                              ((end_idx - i) * _element_size);
        d_memcpy(dest_ptr + (i * _element_size),
                 src_ptr,
                 _element_size);
    }

    *(_count) = copy_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_copy_through
  Initialize a new array by copying a range of elements from source array.
*/
dj_container_status_t
d_array_common_init_copy_through(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    dj_index    _start,
    dj_index    _end
)
{
    if ( (!_destination) ||
         (!_count) )
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a source may be NULL only when it has no elements; a range of an
    // empty source names no element, so it is past the end
    if ( (!_source) &&
         (_source_count) )
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    size_t start_idx = 0;
    size_t end_idx   = 0;

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_start,
                                _source_count,
                                &start_idx)) ||
         (!d_index_convert_safe(_end,
                                _source_count,
                                &end_idx)) )
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_INDEX_RANGE);
    }

    if (start_idx > end_idx)
    {
        return d_internal_array_common_clear_out(
                   _destination,
                   _count,
                   D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t copy_count = end_idx - start_idx + 1;

    size_t bytes = 0;

    // a range whose size wraps would copy past a short allocation
    if (d_ckd_mul(&bytes,
                  copy_count,
                  _element_size))
    {
        return d_internal_array_common_clear_out(_destination,
                                                 _count,
                                                 D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);
    if (!*(_destination))
    {
        return d_internal_array_common_clear_out(_destination,
                                                 _count,
                                                 D_CONTAINER_STATUS_NO_MEMORY);
    }

    const char* src_ptr = (const char*)_source + (start_idx * _element_size);
    d_memcpy(*(_destination),
             src_ptr,
             bytes);

    *(_count) = copy_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_fill
  Initialize an array with a specified value repeated.
*/
dj_container_status_t
d_array_common_init_fill(
    void**      _destination,
    size_t*     _count,
    size_t      _element_size,
    size_t      _size,
    const void* _value
)
{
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

    size_t bytes = 0;

    // a size that wraps would allocate less than the loop below writes
    if (d_ckd_mul(&bytes,
                  _size,
                  _element_size))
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

    char* elem_ptr = (char*)*(_destination);

    for (size_t i = 0; i < _size; i++)
    {
        d_memcpy(elem_ptr + (i * _element_size),
                 _value,
                 _element_size);
    }

    *(_count) = _size;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_slice
  Initialize an array by slicing from a source starting at a given index.
*/
dj_container_status_t
d_array_common_init_slice(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start
)
{
    if ( (!_destination)  ||
         (!_count)        ||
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

    size_t start_idx = 0;

    // a position from 0 to _source_count; at the end, the slice is empty
    if ( (_start >= 0) &&
         ((size_t)_start == _source_count) )
    {
        start_idx = _source_count;
    }
    else if (!d_index_convert_safe(_start,
                                   _source_count,
                                   &start_idx))
    {
        *(_destination) = NULL;
        *(_count) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t copy_count = _source_count - start_idx;

    // an empty slice is NULL
    if (copy_count == 0)
    {
        *(_destination) = NULL;
        *(_count)       = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a range whose size wraps would copy past a short allocation
    if (d_ckd_mul(&bytes,
                  copy_count,
                  _element_size))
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
    const char* src_ptr = (const char*)*(_source) + (start_idx * _element_size);
    d_memcpy(*(_destination),
             src_ptr,
             bytes);

    *(_count) = copy_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_init_slice_reverse
  Initialize an array by slicing from source in reverse order.
*/
dj_container_status_t
d_array_common_init_slice_reverse(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count
)
{
    // the reverse of no elements is an empty array
    if ( (_destination)   &&
         (_count)         &&
         (_element_size)  &&
         (!_source_count) )
    {
        *(_destination) = NULL;
        *(_count)       = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_array_common_init_copy_through_reverse(
               _destination,
               _count,
               _element_size,
               (_source) ? *(_source) : NULL,
               _source_count,
               0,
               (dj_index)(_source_count - 1));
}

/*
d_array_common_init_slice_through
  Initialize an array by slicing a range from source.
*/
dj_container_status_t
d_array_common_init_slice_through(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start,
    dj_index     _end
)
{
    return d_array_common_init_copy_through(_destination,
                                            _count,
                                            _element_size,
                                            (_source) ? *(_source) : NULL,
                                            _source_count,
                                            _start,
                                            _end);
}

/*
d_array_common_init_slice_through_reverse
  Initialize an array by slicing a range from source in reverse order.
*/
dj_container_status_t
d_array_common_init_slice_through_reverse(
    void**       _destination,
    size_t*      _count,
    size_t       _element_size,
    const void** _source,
    size_t       _source_count,
    dj_index     _start,
    dj_index     _end
)
{
    return d_array_common_init_copy_through_reverse(
               _destination,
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
dj_container_status_t
d_array_common_alloc(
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

    *_out = calloc(1,
                   _element_size);

    return d_container_status_of((*_out)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO_MEMORY);
}

/*
d_array_common_append_element
  Append a single element to the end of the array.
*/
dj_container_status_t
d_array_common_append_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value
)
{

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
    if ( (d_ckd_add(&new_count,
                    *(_count),
                    1)) ||
         (d_ckd_mul(&bytes,
                    new_count,
                    _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // of elements of its own, where they are before the storage moves
    const size_t own = d_internal_container_own_offset(*(_elements),
                                                       *(_count) *
                                                       _element_size,
                                                       _value);

    // reallocate to hold one more element
    void* new_elements = realloc(*(_elements),
                                 bytes);

    // ensure that memory allocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;

    d_internal_container_put(*(_elements),
                             *(_count) * _element_size,
                             _value,
                             own,
                             _element_size);

    (*_count)++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_append_elements
  Append multiple elements to the end of the array.
*/
dj_container_status_t
d_array_common_append_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count
)
{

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
    if ( (d_ckd_add(&new_count,
                    *(_count),
                    _source_count)) ||
         (d_ckd_mul(&bytes,
                    new_count,
                    _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // of elements of its own, where they are before the storage moves
    const size_t own = d_internal_container_own_offset(*(_elements),
                                                       *(_count) *
                                                       _element_size,
                                                       _value);

    // reallocate to hold additional elements
    void* new_elements = realloc(*(_elements),
                                 bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;

    // the appended run fits: it is part of the size checked above
    d_internal_container_put(*(_elements),
                             *(_count) * _element_size,
                             _value,
                             own,
                             _source_count * _element_size);

    *(_count) += _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_calc_capacity
  Calculate appropriate capacity for a requested size.
*/
size_t
d_array_common_calc_capacity(
    size_t _requested_size
)
{
    // use a simple growth strategy: next power of 2 greater than requested size
    size_t capacity = 1;

    if (_requested_size == 0)
    {
        return 1;
    }

    while (capacity < _requested_size)
    {
        // a doubling that does not fit saturates
        if (d_ckd_mul(&capacity,
                      capacity,
                      2))
        {
            return SIZE_MAX;
        }
    }

    return capacity;
}

/*
d_array_common_contains
  Check if array contains a specific value.
*/
dj_container_status_t
d_array_common_contains(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator
)
{
    size_t found_index = 0;

    return d_array_common_find(_elements,
                               _count,
                               _element_size,
                               _value,
                               _comparator,
                               &found_index);
}

/*
d_array_common_fill
  Fill array with a specified value.
*/
int
d_array_common_fill(
    void*       _elements,
    size_t      _count,
    size_t      _element_size,
    const void* _fill_value
)
{
    // an array without storage is empty: nothing to fill
    if ( ( (!_elements) &&
           (_count > 0) )  ||
         (!_element_size)  ||
         (!_fill_value) )
    {
        return -1;
    }

    char* elem_ptr = (char*)_elements;

    for (size_t i = 0; i < _count; i++)
    {
        d_memcpy(elem_ptr + (i * _element_size),
                 _fill_value,
                 _element_size);
    }

    return (int)_count;
}

/*
d_array_common_find
  Find first occurrence of a value in the array.
*/
dj_container_status_t
d_array_common_find(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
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

    const char* elem_ptr = (const char*)_elements;

    for (size_t i = 0; i < _count; i++)
    {
        if (_comparator(elem_ptr + (i * _element_size),
                        _value) == 0)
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
*/
dj_container_status_t
d_array_common_find_closest(
    const void*   _elements,
    size_t        _count,
    size_t        _element_size,
    const void*   _value,
    fn_comparator _comparator,
    size_t*       _out
)
{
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

    const char* elem_ptr = (const char*)_elements;
    size_t      right    = _count - 1;

    size_t left = 0;

    while (left <= right)
    {
        size_t mid = left + (right - left) / 2;
        int cmp_result = _comparator(elem_ptr + (mid * _element_size),
                                     _value);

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

    // return the closest index
    *_out = (size_t)((left < _count) ? left : _count - 1);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_insert_element
  Insert a single element at the specified index.
*/
dj_container_status_t
d_array_common_insert_element(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    dj_index    _index
)
{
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

    size_t insert_idx = 0;

    // the end position, after the last element, appends; otherwise the
    // index names the element the new one goes before
    if ( (_index >= 0) &&
         ((size_t)_index == *(_count)) )
    {
        insert_idx = *(_count);
    }
    else if (!d_index_convert_safe(_index,
                                   *(_count),
                                   &insert_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    size_t new_count = 0;
    size_t bytes     = 0;

    // a count or a size that wraps would shrink the buffer it grows
    if ( (d_ckd_add(&new_count,
                    *(_count),
                    1)) ||
         (d_ckd_mul(&bytes,
                    new_count,
                    _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // of elements of its own, where they are before the storage moves
    const size_t own = d_internal_container_own_offset(*(_elements),
                                                       *(_count) *
                                                       _element_size,
                                                       _value);

    // reallocate to hold one more element
    void* new_elements = realloc(*_elements,
                                 bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;
    char* elem_ptr = (char*)(*_elements);

    // shift elements to the right to make space
    if (insert_idx < *_count)
    {
        memmove(elem_ptr + ((insert_idx + 1) * _element_size),
                elem_ptr + (insert_idx * _element_size),
                (*_count - insert_idx) * _element_size);
    }

    // insert the new element
    d_internal_container_put(elem_ptr,
                             insert_idx * _element_size,
                             _value,
                             own,
                             _element_size);

    (*_count)++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_insert_elements
  Insert multiple elements at the specified index.
*/
dj_container_status_t
d_array_common_insert_elements(
    void**      _elements,
    size_t*     _count,
    size_t      _element_size,
    const void* _value,
    size_t      _source_count,
    dj_index    _index
)
{
    if (!_source_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if ( (!_elements) ||
         (!_count) )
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
    if ( (d_ckd_add(&new_count,
                    *(_count),
                    _source_count)) ||
         (d_ckd_mul(&bytes,
                    new_count,
                    _element_size)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    size_t insert_idx = 0;

    // the end position, after the last element, appends; otherwise the
    // index names the element the new ones go before (an index read against
    // the grown count could name a place past the old end, and the copy
    // would run past the buffer)
    if ( (_index >= 0) &&
         ((size_t)_index == *(_count)) )
    {
        insert_idx = *(_count);
    }
    else if (!d_index_convert_safe(_index,
                                   *(_count),
                                   &insert_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // of elements of its own, where they are before the storage moves
    const size_t own = d_internal_container_own_offset(*(_elements),
                                                       *(_count) *
                                                       _element_size,
                                                       _value);

    // reallocate to hold additional elements
    void* new_elements = realloc(*_elements,
                                 bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;
    char* elem_ptr = (char*)(*_elements);

    // shift elements to the right to make space
    if (insert_idx < *_count)
    {
        memmove(elem_ptr + ((insert_idx + _source_count) * _element_size),
                elem_ptr + (insert_idx * _element_size),
                (*(_count) - insert_idx) * _element_size);
    }

    // insert the new elements
    d_internal_container_put(elem_ptr,
                             insert_idx * _element_size,
                             _value,
                             own,
                             _source_count * _element_size);

    *(_count) += _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_is_valid_resize_amount
  Check if a resize amount is valid and calculate the result.
*/
dj_container_status_t
d_array_common_is_valid_resize_amount(
    size_t  _count,
    ssize_t _amount,
    size_t* _result
)
{
    if (!_result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_amount >= 0)
    {
        size_t total = 0;

        // growing: a total that does not fit is refused, and *_result kept
        if (d_ckd_add(&total,
                      _count,
                      (size_t)_amount))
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
        size_t abs_amount = (size_t)0 - (size_t)_amount;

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
*/
dj_container_status_t
d_array_common_is_valid_resize_factor(
    size_t  _count,
    double  _factor,
    double* _result,
    bool    _round_down
)
{

    if (!_result)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // negative, or not a number (every comparison with NaN is false)
    if (!(_factor >= 0.0))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    double calculated_size = (double)_count * _factor;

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
*/
dj_container_status_t
d_array_common_prepend_element(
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
*/
dj_container_status_t
d_array_common_prepend_elements(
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
*/
dj_container_status_t
d_array_common_resize_amount(
    void*   _elements,
    size_t  _count,
    size_t  _element_size,
    ssize_t _amount,
    size_t* _out
)
{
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

    size_t result = 0;

    dj_container_status_t status =
        d_array_common_is_valid_resize_amount(_count,
                                              _amount,
                                              &result);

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
*/
dj_container_status_t
d_array_common_resize_factor(
    void*   _elements,
    size_t  _count,
    size_t  _element_size,
    double  _factor,
    size_t* _out
)
{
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

    double result = 0;

    dj_container_status_t status =
        d_array_common_is_valid_resize_factor(_count,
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
*/
dj_container_status_t
d_array_common_reverse(
    void*  _elements,
    size_t _count,
    size_t _element_size
)
{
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

    char* temp_buffer = malloc(_element_size);

    if (!temp_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    char* left_ptr  = (char*)_elements;
    char* right_ptr = (char*)_elements + ((_count - 1) * _element_size);

    for (size_t i = 0; i < _count / 2; i++)
    {
        // swap elements
        if ( (d_memcpy(temp_buffer,
                       left_ptr,
                       _element_size))  &&
             (d_memcpy(left_ptr,
                       right_ptr,
                       _element_size))  &&
             (d_memcpy(right_ptr,
                       temp_buffer,
                       _element_size)) )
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
*/
dj_container_status_t
d_array_common_shift_left(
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
        // would shift all elements out
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    memmove(_elements,
            (char*)_elements + (_amount * _element_size),
            (_count - _amount) * _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_shift_left_circular
  Circularly shift elements left by the specified amount. Elements that would be
shifted out of the left end wrap around to the right end.
*/
dj_container_status_t
d_array_common_shift_left_circular(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
)
{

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
    size_t effective_shift = _amount % _count;

    if (effective_shift == 0)
    {
        // no actual shift needed
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // the run is shorter than the array, so this fails only for an array
    // whose own size cannot exist
    if (d_ckd_mul(&bytes,
                  effective_shift,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate temporary buffer for the elements that will wrap around
    char* temp_buffer = malloc(bytes);

    if (!temp_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    char* elem_ptr = (char*)_elements;

    // save the elements that will wrap around (first 'effective_shift'
    // elements)
    d_memcpy(temp_buffer,
             elem_ptr,
             bytes);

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
*/
dj_container_status_t
d_array_common_shift_right(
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
        // would shift all elements out
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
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
*/
dj_container_status_t
d_array_common_shift_right_circular(
    void*  _elements,
    size_t _count,
    size_t _element_size,
    size_t _amount
)
{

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

    // reduce amount to within array bounds using modulo
    size_t effective_shift = _amount % _count;

    if (effective_shift == 0)
    {
        // no actual shift needed
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // the run is shorter than the array, so this fails only for an array
    // whose own size cannot exist
    if (d_ckd_mul(&bytes,
                  effective_shift,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    // allocate temporary buffer for the elements that will wrap around
    char* temp_buffer = malloc(bytes);
    if (!temp_buffer)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    char* elem_ptr = (char*)_elements;

    // save the elements that will wrap around (last 'effective_shift' elements)
    d_memcpy(temp_buffer,
             elem_ptr + ((_count - effective_shift) * _element_size),
             bytes);

    // shift remaining elements right
    memmove(elem_ptr + (effective_shift * _element_size),
            elem_ptr,
            (_count - effective_shift) * _element_size);

    // place wrapped elements at the beginning
    d_memcpy(elem_ptr,
             temp_buffer,
             effective_shift * _element_size);

    free(temp_buffer);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_array_common_sort
  Sort elements in the array using provided comparator.
*/
void
d_array_common_sort(
    void*         _elements,
    size_t        _count,
    size_t        _element_size,
    fn_comparator _comparator
)
{
    if ( (!_elements)      ||
         (!_element_size)  ||
         (!_comparator)    ||
         (_count <= 1) )
    {
        return;
    }

    qsort(_elements,
          _count,
          _element_size,
          _comparator);

    return;
}

/*
d_array_common_free_elements_arr
  Free container elements safely.
*/
void
d_array_common_free_elements_arr(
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
*/
void
d_array_common_free_elements_deep(
    size_t  _count,
    void**  _elements,
    fn_free _free_fn
)
{
    if ( (!_count)     ||
         (!_elements)  ||
         (!_free_fn) )
    {
        return;
    }

    // free each element
    for (size_t i = 0; i < _count; i++)
    {
        if (_elements[i])
        {
            _free_fn(_elements[i]);

            _elements[i] = NULL;  // optional: set to NULL after freeing
        }
    }

    // free the array itself
    free(_elements);

    return;
}
