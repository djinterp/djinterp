/*******************************************************************************
* djinterp [c][container]                                        vector_common.c
*
*   The raw-pointer building blocks vector_common.h declares for the vector
* types, each working on an elements pointer, a count, a capacity and an
* element size: initialisers, capacity (reserve, grow, shrink), push and pop
* at both ends, insert, erase, append and prepend, resize, access and swap.
* Every size computed from a count is checked with d_ckd_* (c/dckdint.h).
*
*
* path:      /src/djinterp/c/container/vector/vector_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.14
*                                                            revised: 2026.11.04
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/vector/vector_common.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul

// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


// =============================================================================
// initialization functions
// =============================================================================

/*
d_vector_common_init
  Initializes a vector with the specified initial capacity.

Parameter(s):
  _elements:         pointer to elements pointer to be initialized
  _count:            pointer to count variable to be set
  _capacity:         pointer to capacity variable to be set
  _element_size:     size in bytes of each element
  _initial_capacity: initial capacity to allocate
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if
  _elements, _count or _capacity is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_vector_common_init(
    void**  _elements,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _initial_capacity
)
{
    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (_initial_capacity == 0)
    {
        *(_elements) = NULL;
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    *(_elements) = calloc(_initial_capacity, _element_size);

    // ensure that memory allocation was successful
    if (!*(_elements))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_count)    = 0;
    *(_capacity) = _initial_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_init_from_array
  Initializes a vector by copying elements from an existing array.

Parameter(s):
  _destination:  pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _capacity:     pointer to capacity variable to be set
  _element_size: size in bytes of each element
  _source:       pointer to source array to copy from
  _source_count: number of elements in the source array
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if
  _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_vector_common_init_from_array(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
)
{
    size_t alloc_capacity;

    if ( (!_destination) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ( (!_source) ||
         (_source_count == 0) )
    {
        *(_destination) = NULL;
        *(_count)       = 0;
        *(_capacity)    = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // allocate with some extra capacity for future growth
    alloc_capacity = d_array_common_calc_capacity(_source_count);

    size_t bytes = 0;

    // a rounded capacity whose size wraps would write past a short
    // allocation
    if (d_ckd_mul(&bytes, alloc_capacity, _element_size))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_destination) = malloc(bytes);

    // ensure that memory allocation was successful
    if (!*(_destination))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    if (!d_memcpy(*(_destination),
                  _source,
                  (_source_count * _element_size)) )
    {

    }

    *(_count)    = _source_count;
    *(_capacity) = alloc_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_init_from_args
  Initializes a vector from variadic arguments.

Parameter(s):
  _elements:     pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _capacity:     pointer to capacity variable to be set
  _element_size: size in bytes of each element
  _arg_count:    number of variadic arguments
  _args:         va_list containing the variadic arguments
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if
  _elements, _count or _capacity is NULL; INVALID_ARGUMENT if _element_size
  is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit.
*/
dj_container_status_t d_vector_common_init_from_args(
    void**  _elements,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
)
{
    size_t alloc_capacity;
    size_t i;
    char*  elem_ptr;

    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // if arg_count is zero
    if (!_arg_count)
    {
        *(_elements) = NULL;
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // allocate with some extra capacity for future growth
    alloc_capacity = d_array_common_calc_capacity(_arg_count);

    size_t bytes = 0;

    // a rounded capacity whose size wraps would write past a short
    // allocation
    if (d_ckd_mul(&bytes, alloc_capacity, _element_size))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_elements) = malloc(bytes);

    // ensure that memory allocation was successful
    if (!*(_elements))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    elem_ptr = (char*)*(_elements);

    for (i = 0; i < _arg_count; i++)
    {
        // handle different element sizes appropriately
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

    *(_count)    = _arg_count;
    *(_capacity) = alloc_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_init_copy
  Initializes a vector as a copy of another vector's data.

Parameter(s):
  _elements:        pointer to elements pointer to be initialized
  _count:           pointer to count variable to be set
  _capacity:        pointer to capacity variable to be set
  _element_size:    size in bytes of each element
  _source:          pointer to source elements to copy
  _source_count:    number of elements in the source
  _source_capacity: capacity of the source (preserved in copy)
Return:
  D_CONTAINER_STATUS_OK if copy initialization was successful; NULL_ARGUMENT
  if _elements, _count or _capacity is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_vector_common_init_copy(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    size_t      _source_capacity
)
{
    size_t alloc_capacity;

    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if ( (!_source) ||
         (_source_count == 0) )
    {
        *(_elements) = NULL;
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // use source capacity if provided and valid, otherwise calculate
    alloc_capacity = (_source_capacity >= _source_count)
                         ? _source_capacity
                         : d_array_common_calc_capacity(_source_count);

    size_t bytes = 0;

    // a rounded capacity whose size wraps would write past a short
    // allocation
    if (d_ckd_mul(&bytes, alloc_capacity, _element_size))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_elements) = malloc(bytes);

    // ensure that memory allocation was successful
    if (!*(_elements))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    d_memcpy(*(_elements), _source, _source_count * _element_size);

    *(_count)    = _source_count;
    *(_capacity) = alloc_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_init_fill
  Initializes a vector filled with a specified value.

Parameter(s):
  _elements:     pointer to elements pointer to be initialized
  _count:        pointer to count variable to be set
  _capacity:     pointer to capacity variable to be set
  _element_size: size in bytes of each element
  _size:         number of elements to create
  _value:        pointer to value to fill with
Return:
  D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT if
  _elements, _count, _capacity or _value is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_vector_common_init_fill(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    size_t      _size,
    const void* _value
)
{
    size_t alloc_capacity;
    size_t i;
    char*  elem_ptr;

    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (_size == 0)
    {
        *(_elements) = NULL;
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // allocate with some extra capacity for future growth
    alloc_capacity = d_array_common_calc_capacity(_size);

    // ensure that memory allocation was successful
    size_t bytes = 0;

    // a rounded capacity whose size wraps would write past a short
    // allocation
    if (d_ckd_mul(&bytes, alloc_capacity, _element_size))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    *(_elements) = malloc(bytes);

    if (!*(_elements))
    {
        *(_count)    = 0;
        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    elem_ptr = (char*)*(_elements);

    for (i = 0; i < _size; i++)
    {
        d_memcpy(elem_ptr + (i * _element_size),
                 _value,
                 _element_size);
    }

    *(_count)    = _size;
    *(_capacity) = alloc_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// capacity management functions
// =============================================================================

/*
d_vector_common_reserve
  Reserves storage capacity for at least the specified number of elements.
Reallocation only occurs if _new_capacity exceeds the current capacity.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        current number of elements
  _capacity:     pointer to capacity variable (updated if reallocated)
  _element_size: size in bytes of each element
  _new_capacity: minimum capacity to reserve
Return:
  D_CONTAINER_STATUS_OK if reservation was successful (or already
  sufficient); NULL_ARGUMENT if _elements or _capacity is NULL;
  INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_common_reserve(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _new_capacity
)
{
    void*  new_elements;
    size_t bytes;

    // the count is the family's common parameter; reserving does not read it
    (void)_count;

    if ( (!_elements) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // already have sufficient capacity
    if (_new_capacity <= *(_capacity))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a size that wraps would shrink the buffer while the capacity grew
    if (d_ckd_mul(&bytes, _new_capacity, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    new_elements = realloc(*(_elements), bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;
    *(_capacity) = _new_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_shrink_to_fit
  Reduces capacity to match the current count, freeing unused memory.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        current number of elements
  _capacity:     pointer to capacity variable (updated if reallocated)
  _element_size: size in bytes of each element
Return:
  D_CONTAINER_STATUS_OK if shrink was successful (or no change needed);
  NULL_ARGUMENT if _elements or _capacity is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_vector_common_shrink_to_fit(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size
)
{
    void* new_elements;

    if ( (!_elements) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // already at minimum size
    if (*(_capacity) == _count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // handle empty vector case
    if (_count == 0)
    {
        if (*(_elements))
        {
            free(*(_elements));

            *(_elements) = NULL;
        }

        *(_capacity) = 0;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // fewer elements than the capacity fit; a size that wraps means a
    // corrupt count
    if (d_ckd_mul(&bytes, _count, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    new_elements = realloc(*(_elements), bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *(_elements) = new_elements;
    *(_capacity) = _count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_ensure_capacity
  Ensures the vector has at least the required capacity, growing if necessary.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        current number of elements
  _capacity:     pointer to capacity variable (updated if reallocated)
  _element_size: size in bytes of each element
  _required:     minimum capacity required
Return:
  D_CONTAINER_STATUS_OK if sufficient capacity exists; NULL_ARGUMENT if
  _elements or _capacity is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_common_ensure_capacity(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _required
)
{
    size_t new_capacity;

    if ( (!_elements) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // already have sufficient capacity
    if (_required <= *(_capacity))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // grow by the ratio until the requirement fits
    new_capacity = *(_capacity);

    while (new_capacity < _required)
    {
        const size_t next = d_vector_common_next_capacity(new_capacity,
                                                          _element_size);

        // no larger capacity fits: ask for the requirement itself, which
        // reserve refuses if its size in bytes doesn't fit
        if (next == new_capacity)
        {
            new_capacity = _required;

            break;
        }

        new_capacity = next;
    }

    return d_vector_common_reserve(_elements,
                                   _count,
                                   _capacity,
                                   _element_size,
                                   new_capacity);
}

/*
d_vector_common_next_capacity
  The capacity a vector grows to from _current: _current * D_VECTOR_GROWTH_NUM /
D_VECTOR_GROWTH_DEN in checked integer arithmetic, at least one more than
_current, and at most the largest capacity whose size in bytes fits a size_t.

Parameter(s):
  _current:      the capacity now; 0 grows to D_VECTOR_DEFAULT_CAPACITY.
  _element_size: size in bytes of each element.
Return:
  The grown capacity, or _current if no larger capacity fits or
  _element_size is 0.
*/
size_t d_vector_common_next_capacity(
    size_t _current,
    size_t _element_size
)
{
    size_t max_capacity;
    size_t high;
    size_t low;
    size_t grown;

    if (!_element_size)
    {
        return _current;
    }

    // the largest capacity whose size in bytes fits a size_t
    max_capacity = SIZE_MAX / _element_size;

    if (_current >= max_capacity)
    {
        return _current;
    }

    if (_current == 0)
    {
        grown = D_VECTOR_DEFAULT_CAPACITY;
    }
    // _current * NUM / DEN, exact (rounded down), without an intermediate
    // product: the quotient and the remainder by DEN are scaled apart, so
    // only a true result past SIZE_MAX counts as an overflow
    else if ( d_ckd_mul(&high,
                        (_current / (size_t)(D_VECTOR_GROWTH_DEN)),
                        (size_t)(D_VECTOR_GROWTH_NUM)) ||
              d_ckd_mul(&low,
                        (_current % (size_t)(D_VECTOR_GROWTH_DEN)),
                        (size_t)(D_VECTOR_GROWTH_NUM)) ||
              d_ckd_add(&grown,
                        high,
                        (low / (size_t)(D_VECTOR_GROWTH_DEN))) )
    {
        // the result doesn't fit: grow as far as fits
        grown = max_capacity;
    }

    // always grow, even when the ratio rounds back down (1 * 3 / 2 == 1)
    if (grown <= _current)
    {
        grown = (_current + 1);
    }

    if (grown > max_capacity)
    {
        grown = max_capacity;
    }

    return grown;
}

/*
d_vector_common_grow
  Increases the vector's capacity by the growth ratio (see
d_vector_common_next_capacity).

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        current number of elements
  _capacity:     pointer to capacity variable (updated if reallocated)
  _element_size: size in bytes of each element
Return:
  D_CONTAINER_STATUS_OK if growth was successful; NULL_ARGUMENT if _elements
  or _capacity is NULL; INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if
  an allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_common_grow(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size
)
{
    size_t new_capacity;

    if ( (!_elements) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    new_capacity = d_vector_common_next_capacity(*(_capacity), _element_size);

    // no larger capacity fits
    if (new_capacity == *(_capacity))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    return d_vector_common_reserve(_elements,
                                   _count,
                                   _capacity,
                                   _element_size,
                                   new_capacity);
}

/*
d_vector_common_maybe_shrink
  Shrinks the vector's capacity if usage falls below the shrink threshold.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        current number of elements
  _capacity:     pointer to capacity variable (updated if reallocated)
  _element_size: size in bytes of each element
Return:
  D_CONTAINER_STATUS_OK if no shrink was needed, the shrink succeeded;
  NULL_ARGUMENT if _elements or _capacity is NULL; INVALID_ARGUMENT if
  _element_size is 0.
*/
dj_container_status_t d_vector_common_maybe_shrink(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size
)
{
    size_t new_capacity;
    void*  new_elements;
    double usage_ratio;

    if ( (!_elements) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // don't shrink if capacity is already at or below minimum
    if (*(_capacity) <= D_VECTOR_MIN_CAPACITY)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // calculate usage ratio
    usage_ratio = (double)_count / (double)*(_capacity);

    // don't shrink if usage is above threshold
    if (usage_ratio >= D_VECTOR_SHRINK_THRESHOLD)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // calculate new capacity (half of current, but not below minimum or count)
    new_capacity = *(_capacity) / 2;

    if (new_capacity < D_VECTOR_MIN_CAPACITY)
    {
        new_capacity = D_VECTOR_MIN_CAPACITY;
    }

    if (new_capacity < _count)
    {
        new_capacity = _count;
    }

    // no actual change needed
    if (new_capacity >= *(_capacity))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a smaller capacity fits; a size that wraps means a corrupt capacity,
    // and the vector is left as it is
    if (d_ckd_mul(&bytes, new_capacity, _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    new_elements = realloc(*(_elements), bytes);

    // ensure that memory reallocation was successful
    if (!new_elements)
    {
        // shrinking failed, but vector is still valid
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    *(_elements) = new_elements;
    *(_capacity) = new_capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_available
  Returns the number of elements that can be added without reallocation.

Parameter(s):
  _count:    current number of elements
  _capacity: current capacity
Return:
  The number of available slots (capacity - count).
*/
size_t d_vector_common_available(
    size_t _count,
    size_t _capacity
)
{
    return (_capacity > _count)
        ? (_capacity - _count)
        : 0;
}


// =============================================================================
// element manipulation functions
// =============================================================================

/*
d_vector_common_push_back
  Appends an element to the end of the vector, growing capacity if needed.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (incremented on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _value:        pointer to value to append
Return:
  D_CONTAINER_STATUS_OK if element was appended; NULL_ARGUMENT if _elements,
  _count, _capacity or _value is NULL; INVALID_ARGUMENT if _element_size is
  0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit.
*/
dj_container_status_t d_vector_common_push_back(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _value
)
{
    dj_container_status_t status;

    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) )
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

    status = d_vector_common_ensure_capacity(_elements, *(_count), _capacity, _element_size, *(_count) + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    d_memcpy((char*)*(_elements)+(*(_count)*_element_size),
             _value,
             _element_size);

    (*_count)++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_push_front
  Prepends an element to the beginning of the vector, growing capacity if
needed.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (incremented on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _value:        pointer to value to prepend
Return:
  D_CONTAINER_STATUS_OK if element was prepended; NULL_ARGUMENT if _elements,
  _count, _capacity or _value is NULL; INVALID_ARGUMENT if _element_size is
  0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit.
*/
dj_container_status_t d_vector_common_push_front(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _value
)
{
    dj_container_status_t status;
    char*                 elem_ptr;

    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) )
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

    // ensure we have space for one more element
    status = d_vector_common_ensure_capacity(_elements, *(_count), _capacity, _element_size, *(_count) + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    elem_ptr = (char*)*(_elements);

    // shift all existing elements right by one position
    if (*(_count) > 0)
    {
        memmove(elem_ptr + _element_size, elem_ptr, *(_count) * _element_size);
    }

    // copy the new element to the front
    d_memcpy(elem_ptr, _value, _element_size);

    (*_count)++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_pop_back
  Removes and optionally returns the last element of the vector.

Parameter(s):
  _elements:     pointer to elements array
  _count:        pointer to count variable (decremented on success)
  _element_size: size in bytes of each element
  _out_value:    optional pointer to receive the removed element (may be NULL)
Return:
  D_CONTAINER_STATUS_OK if element was removed; NULL_ARGUMENT if _elements or
  _count is NULL; INVALID_ARGUMENT if _element_size is 0; EMPTY if there is
  no element to give back.
*/
dj_container_status_t d_vector_common_pop_back(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    void*   _out_value
)
{
    char* elem_ptr;

    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (*(_count) == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    // copy the last element to output if requested
    if (_out_value)
    {
        elem_ptr = (char*)_elements + ((*(_count) - 1) * _element_size);
        d_memcpy(_out_value, elem_ptr, _element_size);
    }

    (*_count)--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_pop_front
  Removes and optionally returns the first element of the vector.

Parameter(s):
  _elements:     pointer to elements array
  _count:        pointer to count variable (decremented on success)
  _element_size: size in bytes of each element
  _out_value:    optional pointer to receive the removed element (may be NULL)
Return:
  D_CONTAINER_STATUS_OK if element was removed; NULL_ARGUMENT if _elements or
  _count is NULL; INVALID_ARGUMENT if _element_size is 0; EMPTY if there is
  no element to give back.
*/
dj_container_status_t d_vector_common_pop_front(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    void*   _out_value
)
{
    char* elem_ptr;

    if ( (!_elements) ||
         (!_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    if (*(_count) == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    elem_ptr = (char*)_elements;

    // copy the first element to output if requested
    if (_out_value)
    {
        d_memcpy(_out_value, elem_ptr, _element_size);
    }

    // shift all remaining elements left by one position
    if (*(_count) > 1)
    {
        memmove(elem_ptr, elem_ptr + _element_size, (*(_count) - 1) * _element_size);
    }

    (*_count)--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_insert_element
  Inserts an element at the specified index, growing capacity if needed.

Parameter(s):
  _destination:  pointer to the elements pointer to write through.
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (incremented on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _index:        the element the new one goes before; -1 is the last
                 element, and the count (the end position) appends
  _value:        pointer to value to insert
Return:
  D_CONTAINER_STATUS_OK if element was inserted; NULL_ARGUMENT if
  _destination, _count, _capacity or _value is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_common_insert_element(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    dj_index    _index,
    const void* _value
)
{
    dj_container_status_t status;
    size_t                insert_idx;
    char*                 elem_ptr;

    if ( (!_destination) ||
         (!_count)       ||
         (!_capacity)    ||
         (!_value) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // the end position, after the last element, appends; otherwise the
    // index names the element the new one goes before: -1 puts it
    // before the last element, as in the arrays
    if ( (_index >= 0) &&
         ((size_t)_index == *(_count)) )
    {
        insert_idx = *(_count);
    }
    else if (!d_index_convert_safe(_index, *(_count), &insert_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    status = d_vector_common_ensure_capacity(_destination,
                                             *(_count),
                                             _capacity,
                                             _element_size,
                                             *(_count) + 1);

    if (d_container_failed(status))
    {
        return status;
    }

    elem_ptr = (char*)*(_destination);

    // shift elements to the right to make space
    if (insert_idx < *(_count))
    {
        memmove(elem_ptr + ((insert_idx + 1) * _element_size),
                elem_ptr + (insert_idx * _element_size),
                (*(_count) - insert_idx) * _element_size);
    }

    // insert the new element
    if (!d_memcpy(elem_ptr + (insert_idx * _element_size),
                  _value,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    (*_count)++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_insert_elements
  Inserts multiple elements at the specified index, growing capacity if needed.

Parameter(s):
  _destination:  pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (updated on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _index:        the element the new one goes before; -1 is the last
                 element, and the count (the end position) appends
  _source:       pointer to source array to insert
  _source_count: number of elements to insert
Return:
  D_CONTAINER_STATUS_OK if elements were inserted; NULL_ARGUMENT if
  _destination, _count, _capacity or _source is NULL; INVALID_ARGUMENT if
  _element_size is 0; INDEX_RANGE if an index or a range is past the end;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_common_insert_elements(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    dj_index    _index,
    const void* _source,
    size_t      _source_count
)
{
    dj_container_status_t status;
    size_t                insert_idx;
    char*                 elem_ptr;

    if ( (!_destination) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // inserting zero elements is a no-op success
    if (_source_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the end position, after the last element, appends; otherwise the
    // index names the element the new one goes before: -1 puts it
    // before the last element, as in the arrays
    if ( (_index >= 0) &&
         ((size_t)_index == *(_count)) )
    {
        insert_idx = *(_count);
    }
    else if (!d_index_convert_safe(_index, *(_count), &insert_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    status = d_vector_common_ensure_capacity(_destination, *(_count), _capacity, _element_size, *(_count) + _source_count);

    if (d_container_failed(status))
    {
        return status;
    }

    elem_ptr = (char*)*(_destination);

    // shift elements to the right to make space
    if (insert_idx < *(_count))
    {
        memmove(elem_ptr + ((insert_idx + _source_count) * _element_size),
                elem_ptr + (insert_idx * _element_size),
                (*(_count) - insert_idx) * _element_size);
    }

    // insert the new elements
    if (!d_memcpy(elem_ptr + (insert_idx * _element_size),
                  _source,
                  _source_count * _element_size) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *(_count) += _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_erase
  Removes an element at the specified index.

Parameter(s):
  _elements:     pointer to elements array
  _count:        pointer to count variable (decremented on success)
  _element_size: size in bytes of each element
  _index:        index of element to remove (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if element was removed; NULL_ARGUMENT if _elements or
  _count is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an
  index or a range is past the end.
*/
dj_container_status_t d_vector_common_erase(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _index
)
{
    size_t erase_idx;
    char*  elem_ptr;

    // a vector without storage is empty
    if ( (!_count) ||
         ( (!_elements) &&
           (*(_count) > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // no elements: no index is in range
    if (*(_count) == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // convert negative index to positive
    if (!d_index_convert_safe(_index, *(_count), &erase_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    elem_ptr = (char*)_elements;

    // shift elements left to fill the gap
    if (erase_idx < *(_count) - 1)
    {
        memmove(elem_ptr + (erase_idx * _element_size),
                elem_ptr + ((erase_idx + 1) * _element_size),
                (*(_count) - erase_idx - 1) * _element_size);
    }

    (*_count)--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_erase_through
  Removes elements in the specified index range [_start, _end].

Parameter(s):
  _elements:     pointer to elements array
  _count:        pointer to count variable (updated on success)
  _element_size: size in bytes of each element
  _start:        the first index of the range; a negative index counts from
                 the end
  _end:          the last index of the range, which is included; a negative
                 index counts from the end
Return:
  D_CONTAINER_STATUS_OK if elements were removed; NULL_ARGUMENT if _elements
  or _count is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if
  an index or a range is past the end.
*/
dj_container_status_t d_vector_common_erase_through(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _start,
    dj_index _end
)
{
    size_t start_idx;
    size_t end_idx;
    size_t erase_count;
    char*  elem_ptr;

    // a vector without storage is empty
    if ( (!_count) ||
         ( (!_elements) &&
           (*(_count) > 0) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // no elements: no index is in range
    if (*(_count) == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_start, *(_count), &start_idx)) ||
         (!d_index_convert_safe(_end, *(_count), &end_idx)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // validate range
    if (start_idx > end_idx)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    erase_count = end_idx - start_idx + 1;
    elem_ptr    = (char*)_elements;

    // shift elements left to fill the gap
    if (end_idx < *(_count) - 1)
    {
        memmove(elem_ptr + (start_idx * _element_size),
                elem_ptr + ((end_idx + 1) * _element_size),
                (*(_count) - end_idx - 1) * _element_size);
    }

    *(_count) -= erase_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// append/extend functions
// =============================================================================

/*
d_vector_common_append_element
  Appends a single element to the end of the array of elements provided.

Parameter(s):
  _destination:  pointer to the elements pointer to write through.
  _element:      pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (updated on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _source:       pointer to source array to append
Return:
  D_CONTAINER_STATUS_OK if elements were appended; NULL_ARGUMENT if
  _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_vector_common_append_element(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _element
)
{
    dj_container_status_t status;

    // all parameters must be non-NULL or non-zero EXCEPT `_element`, and there
    // must be sufficient space
    if ( (!_destination) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    status = d_vector_common_ensure_capacity(_destination, *(_count), _capacity, _element_size, (*(_count) + 1));

    if (d_container_failed(status))
    {
        return status;
    }

    // ensure that memory copying was successful
    if (!d_memcpy((char*)*(_destination) + (*(_count) * _element_size),
                  _element,
                  _element_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *(_count) += 1;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_append_elements
  Appends a one or more elements to the end of the `dj_vector` provided.

Parameter(s):
  _destination:  pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (updated on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _source:       pointer to source array to append
  _source_count: number of elements to append
Return:
  D_CONTAINER_STATUS_OK if elements were appended; NULL_ARGUMENT if
  _destination, _count, _capacity or _source is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_vector_common_append_elements(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
)
{
    dj_container_status_t status;

    // all parameters must be non-NULL or non-zero
    if ( (!_destination) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // appending zero elements is a no-op success
    if (!_source_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // ensure there is space for the new elements
    status = d_vector_common_ensure_capacity(_destination, *(_count), _capacity, _element_size, (*(_count) + _source_count));

    if (d_container_failed(status))
    {
        return status;
    }

    // ensure that memory copying was successful
    if (!d_memcpy((char*)*(_destination) + (*(_count) * _element_size),
                  _source,
                  (_source_count * _element_size)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // increment count
    *(_count) += _source_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_prepend_element
  Prepends a single element to the beginning of the array of elements provided.

Parameter(s):
  _destination:  pointer to the elements pointer to write through.
  _element:      pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (updated on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _source:       pointer to source array to append
Return:
  D_CONTAINER_STATUS_OK if elements were appended; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_common_prepend_element(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _element
)
{
    return d_vector_common_insert_element(_destination,
                                          _count,
                                          _capacity,
                                          _element_size,
                                          0,
                                          _element);
}

/*
d_vector_common_prepend_elements
  Prepends multiple elements to the beginning of the vector.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (updated on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _source:       pointer to source array to prepend
  _source_count: number of elements to prepend
Return:
  D_CONTAINER_STATUS_OK if elements were prepended; NULL_ARGUMENT if a
  required pointer is NULL; INVALID_ARGUMENT if an argument is outside its
  domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
  allocation fails; OVERFLOW if a size computed from a count does not fit.
*/
dj_container_status_t d_vector_common_prepend_elements(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
)
{
    return d_vector_common_insert_elements(_elements,
                                           _count,
                                           _capacity,
                                           _element_size,
                                           0,
                                           _source,
                                           _source_count);
}


// =============================================================================
// resize functions
// =============================================================================

/*
d_vector_common_resize
  Resizes the vector to contain exactly _new_count elements. If growing, new
elements are zero-initialized.

Parameter(s):
  _elements:     pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (updated on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _new_count:    new number of elements
Return:
  D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if _elements,
  _count or _capacity is NULL; INVALID_ARGUMENT if _element_size is 0;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit.
*/
dj_container_status_t d_vector_common_resize(
    void**  _elements,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _new_count
)
{
    dj_container_status_t status;
    char*                 elem_ptr;

    if ( (!_elements) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // shrinking: just update count
    if (_new_count <= *(_count))
    {
        *(_count) = _new_count;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // growing: ensure capacity and zero-initialize new elements
    status = d_vector_common_ensure_capacity(_elements, *(_count), _capacity, _element_size, _new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    // zero-initialize the new elements
    elem_ptr = (char*)*(_elements) + (*(_count) * _element_size);
    d_memset(elem_ptr, 0, (_new_count - *(_count)) * _element_size);

    *(_count) = _new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_resize_fill
  Resizes the vector to contain exactly _new_count elements. If growing, new
elements are initialized with the specified fill value.

Parameter(s):
  _destination:  pointer to elements pointer (may be reallocated)
  _count:        pointer to count variable (updated on success)
  _capacity:     pointer to capacity variable (may be updated)
  _element_size: size in bytes of each element
  _new_count:    new number of elements
  _fill_value:   pointer to value to fill new elements with
Return:
  D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
  _destination, _count, _capacity or _fill_value is NULL; INVALID_ARGUMENT if
  _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit.
*/
dj_container_status_t d_vector_common_resize_fill(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    size_t      _new_count,
    const void* _fill_value
)
{
    dj_container_status_t status;
    size_t                i;
    char*                 elem_ptr;

    if ( (!_destination) ||
         (!_count) ||
         (!_capacity) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // shrinking: just update count
    if (_new_count <= *(_count))
    {
        *(_count) = _new_count;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // fill value required when growing
    // growing: ensure capacity and fill new elements
    if (!_fill_value)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_vector_common_ensure_capacity(_destination, *(_count), _capacity, _element_size, _new_count);

    if (d_container_failed(status))
    {
        return status;
    }

    // fill the new elements with the specified value
    elem_ptr = (char*)*(_destination);

    for (i = *(_count); i < _new_count; i++)
    {
        if (!d_memcpy(elem_ptr + (i * _element_size),
                      _fill_value,
                      _element_size))
        {
            return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
        }
    }

    *(_count) = _new_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

// =============================================================================
// access functions
// =============================================================================

/*
d_vector_common_at
  Returns a pointer to the element at the specified index.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: size in bytes of each element
  _index:        index of element to access (supports negative indexing)
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the element; NULL_ARGUMENT if
  _elements or _out is NULL; INVALID_ARGUMENT if _element_size is 0;
  INDEX_RANGE if an index or a range is past the end. On a failure, *_out is
  NULL.
*/
dj_container_status_t d_vector_common_at(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    dj_index    _index,
    void**      _out
)
{
    size_t actual_idx;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // no elements: no index is in range
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // convert negative index to positive
    if (!d_index_convert_safe(_index, _count, &actual_idx))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_out = (char*)_elements + (actual_idx * _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_front
  Returns a pointer to the first element of the vector.

Parameter(s):
  _elements: pointer to elements array
  _count:    number of elements
  _out:      receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the first element;
  NULL_ARGUMENT if _elements or _out is NULL; EMPTY if there is no element to
  give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_common_front(
    const void* _elements,
    size_t      _count,
    void**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = (void*)_elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_back
  Returns a pointer to the last element of the vector.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: size in bytes of each element
  _out:          receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the last element;
  NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
  _element_size is 0; EMPTY if there is no element to give back. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_vector_common_back(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *_out = (char*)_elements + ((_count - 1) * _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_data
  Returns a pointer to the underlying array data.

Parameter(s):
  _elements: pointer to elements array
  _out:      receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the underlying array;
  NULL_ARGUMENT if _out is NULL. On a failure, *_out is NULL.
*/
dj_container_status_t d_vector_common_data(
    const void* _elements,
    void**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    *_out = (void*)_elements;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// query functions
// =============================================================================

/*
d_vector_common_is_empty
  Checks if the vector contains no elements.

Parameter(s):
  _count: number of elements
Return:
  D_CONTAINER_STATUS_OK if the vector is empty (count == 0); NO if not.
*/
dj_container_status_t d_vector_common_is_empty(
    size_t _count
)
{
    return d_container_status_of((_count == 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_vector_common_is_full
  Checks if the vector's count equals its capacity.

Parameter(s):
  _count:    number of elements
  _capacity: current capacity
Return:
  D_CONTAINER_STATUS_OK if count equals capacity; NO if not.
*/
dj_container_status_t d_vector_common_is_full(
    size_t _count,
    size_t _capacity
)
{
    return d_container_status_of((_count >= _capacity)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_vector_common_size
  Returns the number of elements in the vector.

Parameter(s):
  _count: number of elements
Return:
  The number of elements.
*/
size_t d_vector_common_size(
    size_t _count
)
{
    return _count;
}

/*
d_vector_common_capacity
  Returns the current capacity of the vector.

Parameter(s):
  _capacity: current capacity
Return:
  The current capacity.
*/
size_t d_vector_common_capacity(
    size_t _capacity
)
{
    return _capacity;
}


// =============================================================================
// utility functions
// =============================================================================

/*
d_vector_common_swap
  Swaps two elements in the vector.

Parameter(s):
  _elements:     pointer to elements array
  _count:        number of elements
  _element_size: size in bytes of each element
  _index_a:      index of first element (supports negative indexing)
  _index_b:      index of second element (supports negative indexing)
Return:
  D_CONTAINER_STATUS_OK if swap was successful; NULL_ARGUMENT if _elements is
  NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or a
  range is past the end; NO_MEMORY if an allocation fails.
*/
dj_container_status_t d_vector_common_swap(
    void*    _elements,
    size_t   _count,
    size_t   _element_size,
    dj_index _index_a,
    dj_index _index_b
)
{
    size_t idx_a;
    size_t idx_b;
    char*  elem_a;
    char*  elem_b;
    char*  temp;

    if (!_elements)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // no elements: no index is in range
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // convert negative indices to positive
    if ( (!d_index_convert_safe(_index_a, _count, &idx_a)) ||
         (!d_index_convert_safe(_index_b, _count, &idx_b)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // same index: no swap needed
    if (idx_a == idx_b)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    temp = malloc(_element_size);

    if (!temp)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    elem_a = (char*)_elements + (idx_a * _element_size);
    elem_b = (char*)_elements + (idx_b * _element_size);

    d_memcpy(temp, elem_a, _element_size);
    d_memcpy(elem_a, elem_b, _element_size);
    d_memcpy(elem_b, temp, _element_size);

    free(temp);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_vector_common_copy_to
  Copies the vector's elements to a destination buffer.

Parameter(s):
  _source:        pointer to source elements
  _count:         number of elements to copy
  _element_size:  size in bytes of each element
  _destination:   pointer to destination buffer
  _dest_capacity: capacity of destination buffer (in elements)
Return:
  D_CONTAINER_STATUS_OK if copy was successful; NULL_ARGUMENT if _destination
  is NULL; INVALID_ARGUMENT if _element_size is 0; INDEX_RANGE if an index or
  a range is past the end.
*/
dj_container_status_t d_vector_common_copy_to(
    const void* _source,
    size_t      _count,
    size_t      _element_size,
    void*       _destination,
    size_t      _dest_capacity
)
{
    if (!_destination)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_element_size)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // nothing to copy
    if ( (_count == 0) ||
         (!_source) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // destination too small
    if (_dest_capacity < _count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    d_memcpy(_destination, _source, _count * _element_size);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


// =============================================================================
// cleanup functions
// =============================================================================

/*
d_vector_common_free_elements
  Frees the elements array.

Parameter(s):
  _elements: pointer to elements array to free
Return:
  none.
*/
void d_vector_common_free_elements(
    void* _elements
)
{
    if (_elements)
    {
        free(_elements);
    }

    return;
}
