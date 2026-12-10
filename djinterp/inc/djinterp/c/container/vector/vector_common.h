/*******************************************************************************
* djinterp [c][container]                                        vector_common.h
*
*   This module provides common building blocks for vector data structures.
* Vectors are dynamic arrays that maintain both a capacity (allocated storage)
* and a count (number of active elements), allowing for efficient growth and
* shrinkage operations.
*   Functions in this module operate on raw pointers and size values, enabling
* reuse across different vector implementations such as `dj_vector` and
* `d_vector_s`.
*
* HOW TO USE
* ----------
*   Included by the vector headers rather than by callers: the d_vector_common_
* functions initialise, grow, push, erase and read a vector's buffer, so
* dj_vector and dj_ptr_vector share one implementation.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it.
*
*
* path:      /inc/djinterp/c/container/vector/vector_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.14
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VECTOR COMMON
    -------------
    1.  Creation and initialization
    2.  Creation and initialization
         1.  d_vector_common_init
         2.  d_vector_common_init_from_array
         3.  d_vector_common_init_from_args
         4.  d_vector_common_init_copy
         5.  d_vector_common_init_fill
    3.  Element access
         1.  d_vector_common_push_back
         2.  d_vector_common_push_front
         3.  d_vector_common_pop_back
         4.  d_vector_common_pop_front
         5.  d_vector_common_at
         6.  d_vector_common_front
         7.  d_vector_common_back
         8.  d_vector_common_data
    4.  Insertion and removal
         1.  d_vector_common_insert_element
         2.  d_vector_common_insert_elements
         3.  d_vector_common_erase
         4.  d_vector_common_erase_through
         5.  d_vector_common_append_element
         6.  d_vector_common_append_elements
         7.  d_vector_common_prepend_element
         8.  d_vector_common_prepend_elements
    5.  Capacity and state queries
         1.  d_vector_common_ensure_capacity
         2.  d_vector_common_is_empty
         3.  d_vector_common_is_full
         4.  d_vector_common_size
         5.  d_vector_common_capacity
    6.  Mutation and reordering
         1.  d_vector_common_reserve
         2.  d_vector_common_next_capacity
         3.  d_vector_common_grow
         4.  d_vector_common_maybe_shrink
         5.  d_vector_common_resize
         6.  d_vector_common_resize_fill
         7.  d_vector_common_swap
    7.  Conversion and reporting
         1.  d_vector_common_shrink_to_fit
         2.  d_vector_common_copy_to
    8.  Operations
         1.  d_vector_common_available
    9.  Destruction
         1.  d_vector_common_free_elements
*/

#ifndef DJINTERP_C_CONTAINER_VECTOR_COMMON_H
#define DJINTERP_C_CONTAINER_VECTOR_COMMON_H 1

// std
#include <math.h>    // fabs, sqrt
#include <stdarg.h>  // va_list
#include <stdlib.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
#include "../../memory/dmemory.h"  // d_memset (the source's)
#include "../container.h"  // dj_merge_conflict_flag, dj_container_batch
#include "../array/array_common.h"  // d_array_common_init_sized
#include "../container_codes.h"  // dj_container_status_t


#ifndef D_VECTOR_DEFAULT_CAPACITY
    // D_VECTOR_DEFAULT_CAPACITY
    //   definition: the default size, in number of elements, that a new vector
    // has by default.
    #define D_VECTOR_DEFAULT_CAPACITY D_ARRAY_DEFAULT_CAPACITY
#endif  // D_VECTOR_DEFAULT_CAPACITY

// the growth ratio. A vector's capacity grows to
// capacity * D_VECTOR_GROWTH_NUM / D_VECTOR_GROWTH_DEN, in checked integer
// arithmetic. Set the ratio either as those two integers, or as the double
// D_VECTOR_GROWTH_FACTOR, from which they are derived; not both.
#if ( defined(D_VECTOR_GROWTH_FACTOR) &&                                     \
      ( defined(D_VECTOR_GROWTH_NUM) ||                                      \
        defined(D_VECTOR_GROWTH_DEN) ) )
    #error "Set D_VECTOR_GROWTH_FACTOR or D_VECTOR_GROWTH_NUM/_DEN, not both."
#endif

#ifdef D_VECTOR_GROWTH_FACTOR
    // D_INTERNAL_VECTOR_GROWTH_FACTOR_OK
    //   constant (internal): true when D_VECTOR_GROWTH_FACTOR exceeds 1 and
    // its 1024ths, rounded, fit a size_t. It is false for a NaN.
    #define D_INTERNAL_VECTOR_GROWTH_FACTOR_OK                                 \
        ( ((double)(D_VECTOR_GROWTH_FACTOR) > 1.0) &&                          \
          ((((double)(D_VECTOR_GROWTH_FACTOR) * 1024.0) + 0.5) <               \
           (double)((size_t)-1)) )

    // D_VECTOR_GROWTH_DEN
    //   constant: the denominator of the growth ratio, 1024: the ratio moves in
    // steps of 1/1024.
    #define D_VECTOR_GROWTH_DEN 1024

    // D_VECTOR_GROWTH_NUM
    //   constant: the numerator of the growth ratio, derived from
    // D_VECTOR_GROWTH_FACTOR: 2.0 is 2048/1024, 1.5 is 1536/1024. The value is
    // folded at compile time, so no floating point runs in an allocation path.
    // The derivation is defined for every factor, so that a compiler which
    // can't refuse a bad one (below) still builds a working vector: a factor
    // of 1 or less grows as 1025/1024, plus the one element every growth adds,
    // and one too large saturates rather than overflowing.
    #define D_VECTOR_GROWTH_NUM                                                \
        ( (!((double)(D_VECTOR_GROWTH_FACTOR) > 1.0))                          \
              ? (size_t)1025                                                   \
              : ( (D_INTERNAL_VECTOR_GROWTH_FACTOR_OK)                         \
                      ? (size_t)(((double)(D_VECTOR_GROWTH_FACTOR) *           \
                                  1024.0) + 0.5)                               \
                      : (size_t)-1 ) )

    // the preprocessor can't compare doubles, so a bad factor is refused by
    // an assertion, where the compiler can fold a floating comparison in one:
    // every C++11 compiler, and GCC and Clang in C, where __extension__ keeps
    // -pedantic from calling the condition non-integral. Elsewhere the
    // derivation above applies.
    #if ( defined(D_ENV_LANG_DETECTED_CPP) && D_ENV_LANG_IS_CPP11_OR_HIGHER )
        static_assert(
            D_INTERNAL_VECTOR_GROWTH_FACTOR_OK,
            "D_VECTOR_GROWTH_FACTOR must be over 1 and under SIZE_MAX/1024.");
    #elif ( (!defined(D_ENV_LANG_DETECTED_CPP))                &&            \
            ( (defined(__clang__))                             ||            \
              ( (defined(__GNUC__))                            &&            \
                ( (__GNUC__ > 4) ||                                          \
                  ( (__GNUC__ == 4) && (__GNUC_MINOR__ >= 6) ) ) ) ) )
        __extension__
        _Static_assert(
             D_INTERNAL_VECTOR_GROWTH_FACTOR_OK,
            "D_VECTOR_GROWTH_FACTOR must be over 1 and under SIZE_MAX/1024."
        );
    #endif
#else
    #ifndef D_VECTOR_GROWTH_NUM
        // D_VECTOR_GROWTH_NUM
        //   constant: the growth ratio's numerator: 2/1 doubles a capacity,
        // 3/2 adds half.
        #define D_VECTOR_GROWTH_NUM 2
    #endif  // D_VECTOR_GROWTH_NUM

    #ifndef D_VECTOR_GROWTH_DEN
        // D_VECTOR_GROWTH_DEN
        //   constant: the growth ratio's denominator.
        #define D_VECTOR_GROWTH_DEN 1
    #endif  // D_VECTOR_GROWTH_DEN

    #if ( ((D_VECTOR_GROWTH_DEN) < 1) ||                                     \
          ((D_VECTOR_GROWTH_NUM) <= (D_VECTOR_GROWTH_DEN)) )
        #error "D_VECTOR_GROWTH_NUM / D_VECTOR_GROWTH_DEN must exceed 1."
    #endif

    // D_VECTOR_GROWTH_FACTOR
    //   constant: the growth ratio as a double, for reading only.
    #define D_VECTOR_GROWTH_FACTOR                                             \
        ((double)(D_VECTOR_GROWTH_NUM) / (double)(D_VECTOR_GROWTH_DEN))
#endif  // D_VECTOR_GROWTH_FACTOR

#ifndef D_VECTOR_SHRINK_THRESHOLD
    // D_VECTOR_SHRINK_THRESHOLD
    //   constant: the ratio of count to capacity below which a vector may be
    // considered for shrinking. A value of 0.25 means shrink when less than
    // 25% of capacity is in use.
    #define D_VECTOR_SHRINK_THRESHOLD 0.25
#endif  // D_VECTOR_SHRINK_THRESHOLD

#ifndef D_VECTOR_MIN_CAPACITY
    // D_VECTOR_MIN_CAPACITY
    //   constant: the minimum capacity a vector will shrink to. Prevents
    // excessive reallocation for small vectors.
    #define D_VECTOR_MIN_CAPACITY 4
#endif  // D_VECTOR_MIN_CAPACITY

// initialization functions


//==============================================================================
// 1.  VECTOR COMMON
//==============================================================================


// 1.1    Creation and initialization
//------------------------------------------------------------------------------

// 1.2    Creation and initialization
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Initializes a vector with the specified initial capacity.
 *
 * @param[out]    _elements          pointer to elements pointer to be
 *                                   initialized.
 * @param[in,out] _count             pointer to count variable to be set.
 * @param[in,out] _capacity          pointer to capacity variable to be set.
 * @param[in]     _element_size      size in bytes of each element.
 * @param[in]     _initial_capacity  initial capacity to allocate.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if _elements, _count or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_vector_common_init(
    void**  _elements,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _initial_capacity
);

// 1.2.2
/**
 * @brief Initializes a vector by copying elements from an existing array.
 *
 * @param[out]    _destination   pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in,out] _capacity      pointer to capacity variable to be set.
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _source        pointer to source array to copy from.
 * @param[in]     _source_count  number of elements in the source array.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_init_from_array(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
);

// 1.2.3
/**
 * @brief Initializes a vector from variadic arguments.
 *
 * @param[out]    _elements      pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in,out] _capacity      pointer to capacity variable to be set.
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _arg_count     number of variadic arguments.
 * @param[in]     _args          va_list containing the variadic arguments.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if _elements, _count or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_init_from_args(
    void**  _elements,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _arg_count,
    va_list _args
);

// 1.2.4
/**
 * @brief Initializes a vector as a copy of another vector's data.
 *
 * @param[out]    _elements         pointer to elements pointer to be
 *                                  initialized.
 * @param[in,out] _count            pointer to count variable to be set.
 * @param[in,out] _capacity         pointer to capacity variable to be set.
 * @param[in]     _element_size     size in bytes of each element.
 * @param[in]     _source           pointer to source elements to copy.
 * @param[in]     _source_count     number of elements in the source.
 * @param[in]     _source_capacity  capacity of the source (preserved in copy).
 * @return D_CONTAINER_STATUS_OK if copy initialization was successful;
 *         NULL_ARGUMENT if _elements, _count or _capacity is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_init_copy(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count,
    size_t      _source_capacity
);

// 1.2.5
/**
 * @brief Initializes a vector filled with a specified value.
 *
 * @param[out]    _elements      pointer to elements pointer to be initialized.
 * @param[in,out] _count         pointer to count variable to be set.
 * @param[in,out] _capacity      pointer to capacity variable to be set.
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _size          number of elements to create.
 * @param[in]     _value         pointer to value to fill with.
 * @return D_CONTAINER_STATUS_OK if initialization was successful; NULL_ARGUMENT
 *         if _elements, _count, _capacity or _value is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_init_fill(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    size_t      _size,
    const void* _value
);

// 1.3    Element access
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Appends an element to the end of the vector, growing capacity if
 *        needed.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (incremented on
 *                               success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _value         pointer to value to append.
 * @return D_CONTAINER_STATUS_OK if element was appended; NULL_ARGUMENT if
 *         _elements, _count, _capacity or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_push_back(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _value
);

// 1.3.2
/**
 * @brief Prepends an element to the beginning of the vector, growing capacity
 *        if needed.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (incremented on
 *                               success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _value         pointer to value to prepend.
 * @return D_CONTAINER_STATUS_OK if element was prepended; NULL_ARGUMENT if
 *         _elements, _count, _capacity or _value is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_push_front(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _value
);

// 1.3.3
/**
 * @brief Removes and optionally returns the last element of the vector.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in,out] _count         pointer to count variable (decremented on
 *                               success).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[out]    _out_value     optional pointer to receive the removed element
 *                               (may be NULL).
 * @return D_CONTAINER_STATUS_OK if element was removed; NULL_ARGUMENT if
 *         _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         EMPTY if there is no element to give back.
 */
dj_container_status_t
d_vector_common_pop_back(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    void*   _out_value
);

// 1.3.4
/**
 * @brief Removes and optionally returns the first element of the vector.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in,out] _count         pointer to count variable (decremented on
 *                               success).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[out]    _out_value     optional pointer to receive the removed element
 *                               (may be NULL).
 * @return D_CONTAINER_STATUS_OK if element was removed; NULL_ARGUMENT if
 *         _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         EMPTY if there is no element to give back.
 */
dj_container_status_t
d_vector_common_pop_front(
    void*   _elements,
    size_t* _count,
    size_t  _element_size,
    void*   _out_value
);

// 1.3.5
/**
 * @brief Returns a pointer to the element at the specified index.
 *
 * @param[in]  _elements      pointer to elements array.
 * @param[in]  _count         number of elements.
 * @param[in]  _element_size  size in bytes of each element.
 * @param[in]  _index         index of element to access (supports negative
 *                            indexing).
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the element;
 *         NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_common_at(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    dj_index    _index,
    void**      _out
);

// 1.3.6
/**
 * @brief Returns a pointer to the first element of the vector.
 *
 * @param[in]  _elements  pointer to elements array.
 * @param[in]  _count     number of elements.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the first element;
 *         NULL_ARGUMENT if _elements or _out is NULL; EMPTY if there is no
 *         element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_common_front(
    const void* _elements,
    size_t      _count,
    void**      _out
);

// 1.3.7
/**
 * @brief Returns a pointer to the last element of the vector.
 *
 * @param[in]  _elements      pointer to elements array.
 * @param[in]  _count         number of elements.
 * @param[in]  _element_size  size in bytes of each element.
 * @param[out] _out           receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the last element;
 *         NULL_ARGUMENT if _elements or _out is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; EMPTY if there is no element to give back. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_vector_common_back(
    const void* _elements,
    size_t      _count,
    size_t      _element_size,
    void**      _out
);

// 1.3.8
/**
 * @brief Returns a pointer to the underlying array data.
 *
 * @param[in]  _elements  pointer to elements array.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the underlying array;
 *         NULL_ARGUMENT if _out is NULL. On a failure, *_out is NULL.
 */
dj_container_status_t
d_vector_common_data(
    const void* _elements,
    void**      _out
);

// 1.4    Insertion and removal
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Inserts one element at the specified index, growing capacity if
 *        needed.
 *
 * @param[in,out] _destination   pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _index         the element the new one goes before; -1 is the
 *                               last element, and the count (the end position)
 *                               appends.
 * @param[in]     _value         pointer to the element to copy in.
 * @return D_CONTAINER_STATUS_OK if the element was inserted; NULL_ARGUMENT if
 *         _destination, _count, _capacity or _value is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; INDEX_RANGE if _index is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_vector_common_insert_element(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    dj_index    _index,
    const void* _value
);

// 1.4.2
/**
 * @brief Inserts multiple elements at the specified index, growing capacity if
 *        needed.
 *
 * @param[out]    _destination   pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _index         the element the new one goes before; -1 is the
 *                               last element, and the count (the end position)
 *                               appends.
 * @param[in]     _source        pointer to source array to insert.
 * @param[in]     _source_count  number of elements to insert.
 * @return D_CONTAINER_STATUS_OK if elements were inserted; NULL_ARGUMENT if
 *         _destination, _count, _capacity or _source is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_vector_common_insert_elements(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    dj_index    _index,
    const void* _source,
    size_t      _source_count
);

// 1.4.3
/**
 * @brief Removes an element at the specified index.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in,out] _count         pointer to count variable (decremented on
 *                               success).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _index         index of element to remove (supports negative
 *                               indexing).
 * @return D_CONTAINER_STATUS_OK if element was removed; NULL_ARGUMENT if
 *         _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_vector_common_erase(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _index
);

// 1.4.4
/**
 * @brief Removes elements in the specified index range [_start, _end].
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _start         the first index of the range; a negative index
 *                               counts from the end.
 * @param[in]     _end           the last index of the range, which is included;
 *                               a negative index counts from the end.
 * @return D_CONTAINER_STATUS_OK if elements were removed; NULL_ARGUMENT if
 *         _elements or _count is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_vector_common_erase_through(
    void*    _elements,
    size_t*  _count,
    size_t   _element_size,
    dj_index _start,
    dj_index _end
);

// 1.4.5
/**
 * @brief Appends one element at the end, growing capacity if needed.
 *
 * @param[in,out] _destination   pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _element       pointer to the element to copy in.
 * @return D_CONTAINER_STATUS_OK if the element was appended; NULL_ARGUMENT if
 *         _destination, _count or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0 or _element is NULL; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_append_element(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _element
);

// 1.4.6
/**
 * @brief Appends a one or more elements to the end of the `dj_vector` provided.
 *
 * @param[out]    _destination   pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _source        pointer to source array to append.
 * @param[in]     _source_count  number of elements to append.
 * @return D_CONTAINER_STATUS_OK if elements were appended; NULL_ARGUMENT if
 *         _destination, _count, _capacity or _source is NULL; INVALID_ARGUMENT
 *         if _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if
 *         a size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_append_elements(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
);

// 1.4.7
/**
 * @brief Inserts one element at the front, growing capacity if needed.
 *
 * @param[in,out] _destination   pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _element       pointer to the element to copy in.
 * @return as d_vector_common_insert_element at index 0.
 */
dj_container_status_t
d_vector_common_prepend_element(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _element
);

// 1.4.8
/**
 * @brief Prepends multiple elements to the beginning of the vector.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _source        pointer to source array to prepend.
 * @param[in]     _source_count  number of elements to prepend.
 * @return D_CONTAINER_STATUS_OK if elements were prepended; NULL_ARGUMENT if a
 *         required pointer is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; INDEX_RANGE if an index or a range is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_vector_common_prepend_elements(
    void**      _elements,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    const void* _source,
    size_t      _source_count
);

// 1.5    Capacity and state queries
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Ensures the vector has at least the required capacity, growing if
 *        necessary.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in]     _count         current number of elements.
 * @param[in,out] _capacity      pointer to capacity variable (updated if
 *                               reallocated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _required      minimum capacity required.
 * @return D_CONTAINER_STATUS_OK if sufficient capacity exists; NULL_ARGUMENT if
 *         _elements or _capacity is NULL; INVALID_ARGUMENT if _element_size is
 *         0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
 *         a count does not fit.
 */
dj_container_status_t
d_vector_common_ensure_capacity(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _required
);

// 1.5.2
/**
 * @brief Checks if the vector contains no elements.
 *
 * @param[in] _count  number of elements.
 * @return D_CONTAINER_STATUS_OK if the vector is empty (count == 0); NO if not.
 */
dj_container_status_t
d_vector_common_is_empty(
    size_t _count
);

// 1.5.3
/**
 * @brief Checks if the vector's count equals its capacity.
 *
 * @param[in] _count     number of elements.
 * @param[in] _capacity  current capacity.
 * @return D_CONTAINER_STATUS_OK if count equals capacity; NO if not.
 */
dj_container_status_t
d_vector_common_is_full(
    size_t _count,
    size_t _capacity
);

// 1.5.4
/**
 * @brief Returns the number of elements in the vector.
 *
 * @param[in] _count  number of elements.
 * @return The number of elements.
 */
size_t
d_vector_common_size(
    size_t _count
);

// 1.5.5
/**
 * @brief Returns the current capacity of the vector.
 *
 * @param[in] _capacity  current capacity.
 * @return The current capacity.
 */
size_t
d_vector_common_capacity(
    size_t _capacity
);

// 1.6    Mutation and reordering
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Reserves storage capacity for at least the specified number of
 *        elements. Reallocation only occurs if _new_capacity exceeds the
 *        current capacity.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in]     _count         current number of elements.
 * @param[in,out] _capacity      pointer to capacity variable (updated if
 *                               reallocated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _new_capacity  minimum capacity to reserve.
 * @return D_CONTAINER_STATUS_OK if reservation was successful (or already
 *         sufficient); NULL_ARGUMENT if _elements or _capacity is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_reserve(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _new_capacity
);

// 1.6.2
/**
 * @brief The capacity a vector grows to from _current: _current *
 *        D_VECTOR_GROWTH_NUM / D_VECTOR_GROWTH_DEN in checked integer
 *        arithmetic, at least one more than _current, and at most the largest
 *        capacity whose size in bytes fits a size_t.
 *
 * @param[in] _current       the capacity now; 0 grows to
 *                           D_VECTOR_DEFAULT_CAPACITY.
 * @param[in] _element_size  size in bytes of each element.
 * @return The grown capacity, or _current if no larger capacity fits or
 *         _element_size is 0.
 */
size_t
d_vector_common_next_capacity(
    size_t _current,
    size_t _element_size
);

// 1.6.3
/**
 * @brief Increases the vector's capacity by the growth ratio (see
 *        d_vector_common_next_capacity).
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in]     _count         current number of elements.
 * @param[in,out] _capacity      pointer to capacity variable (updated if
 *                               reallocated).
 * @param[in]     _element_size  size in bytes of each element.
 * @return D_CONTAINER_STATUS_OK if growth was successful; NULL_ARGUMENT if
 *         _elements or _capacity is NULL; INVALID_ARGUMENT if _element_size is
 *         0; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from
 *         a count does not fit.
 */
dj_container_status_t
d_vector_common_grow(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size
);

// 1.6.4
/**
 * @brief Shrinks the vector's capacity if usage falls below the shrink
 *        threshold.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in]     _count         current number of elements.
 * @param[in,out] _capacity      pointer to capacity variable (updated if
 *                               reallocated).
 * @param[in]     _element_size  size in bytes of each element.
 * @return D_CONTAINER_STATUS_OK if no shrink was needed, the shrink succeeded;
 *         NULL_ARGUMENT if _elements or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0.
 */
dj_container_status_t
d_vector_common_maybe_shrink(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size
);

// 1.6.5
/**
 * @brief Resizes the vector to contain exactly _new_count elements. If growing,
 *        new elements are zero-initialized.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _new_count     new number of elements.
 * @return D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
 *         _elements, _count or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_resize(
    void**  _elements,
    size_t* _count,
    size_t* _capacity,
    size_t  _element_size,
    size_t  _new_count
);

// 1.6.6
/**
 * @brief Resizes the vector to contain exactly _new_count elements. If growing,
 *        new elements are initialized with the specified fill value.
 *
 * @param[out]    _destination   pointer to elements pointer (may be
 *                               reallocated).
 * @param[in,out] _count         pointer to count variable (updated on success).
 * @param[in,out] _capacity      pointer to capacity variable (may be updated).
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _new_count     new number of elements.
 * @param[in]     _fill_value    pointer to value to fill new elements with.
 * @return D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
 *         _destination, _count, _capacity or _fill_value is NULL;
 *         INVALID_ARGUMENT if _element_size is 0; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_resize_fill(
    void**      _destination,
    size_t*     _count,
    size_t*     _capacity,
    size_t      _element_size,
    size_t      _new_count,
    const void* _fill_value
);

// 1.6.7
/**
 * @brief Swaps two elements in the vector.
 *
 * @param[in,out] _elements      pointer to elements array.
 * @param[in]     _count         number of elements.
 * @param[in]     _element_size  size in bytes of each element.
 * @param[in]     _index_a       index of first element (supports negative
 *                               indexing).
 * @param[in]     _index_b       index of second element (supports negative
 *                               indexing).
 * @return D_CONTAINER_STATUS_OK if swap was successful; NULL_ARGUMENT if
 *         _elements is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end; NO_MEMORY if an
 *         allocation fails.
 */
dj_container_status_t
d_vector_common_swap(
    void*    _elements,
    size_t   _count,
    size_t   _element_size,
    dj_index _index_a,
    dj_index _index_b
);

// 1.7    Conversion and reporting
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Reduces capacity to match the current count, freeing unused memory.
 *
 * @param[out]    _elements      pointer to elements pointer (may be
 *                               reallocated).
 * @param[in]     _count         current number of elements.
 * @param[in,out] _capacity      pointer to capacity variable (updated if
 *                               reallocated).
 * @param[in]     _element_size  size in bytes of each element.
 * @return D_CONTAINER_STATUS_OK if shrink was successful (or no change needed);
 *         NULL_ARGUMENT if _elements or _capacity is NULL; INVALID_ARGUMENT if
 *         _element_size is 0; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_vector_common_shrink_to_fit(
    void**  _elements,
    size_t  _count,
    size_t* _capacity,
    size_t  _element_size
);

// 1.7.2
/**
 * @brief Copies the vector's elements to a destination buffer.
 *
 * @param[in]     _source         pointer to source elements.
 * @param[in]     _count          number of elements to copy.
 * @param[in]     _element_size   size in bytes of each element.
 * @param[in,out] _destination    pointer to destination buffer.
 * @param[in]     _dest_capacity  capacity of destination buffer (in elements).
 * @return D_CONTAINER_STATUS_OK if copy was successful; NULL_ARGUMENT if
 *         _destination is NULL; INVALID_ARGUMENT if _element_size is 0;
 *         INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_vector_common_copy_to(
    const void* _source,
    size_t      _count,
    size_t      _element_size,
    void*       _destination,
    size_t      _dest_capacity
);

// 1.8    Operations
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Returns the number of elements that can be added without reallocation.
 *
 * @param[in] _count     current number of elements.
 * @param[in] _capacity  current capacity.
 * @return The number of available slots (capacity - count).
 */
size_t
d_vector_common_available(
    size_t _count,
    size_t _capacity
);

// 1.9    Destruction
//------------------------------------------------------------------------------
// 1.9.1
/**
 * @brief Frees the elements array.
 *
 * @param[in,out] _elements  pointer to elements array to free.
 */
void
d_vector_common_free_elements(
    void* _elements
);

#endif  // DJINTERP_C_CONTAINER_VECTOR_COMMON_H
