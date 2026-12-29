/*******************************************************************************
* djinterp [container]                                              ptr_vector.h
*
*   A dynamic array (vector) optimized for storing pointers. This
* implementation maintains both capacity and count, allowing for efficient
* growth operations without requiring element size to be stored (since all
* elements are pointers).
*   For vectors of arbitrary element types, see `vector.h`.
*
* HOW TO USE
* ----------
*   Include ptr_vector.h for a growable array of pointers: d_ptr_vector_new (or
* _from_args, _merge) makes one; push_back, pop_back, insert_range and remove
* change it; front, get and the other accessors read it; its free calls release
* it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/vector/ptr_vector.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.14
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PTR VECTOR
    ----------
    1.  Macros
         1.  D_PTR_VECTOR_INIT
         2.  dj_ptr_vector
    2.  Creation and initialization
         1.  d_ptr_vector_new
         2.  d_ptr_vector_new_default
         3.  d_ptr_vector_new_from_array
         4.  d_ptr_vector_new_from_args
         5.  d_ptr_vector_new_copy
         6.  d_ptr_vector_new_fill
         7.  d_ptr_vector_new_merge
    3.  Element access
         1.  d_ptr_vector_push_back
         2.  d_ptr_vector_push_front
         3.  d_ptr_vector_pop_back
         4.  d_ptr_vector_pop_front
         5.  d_ptr_vector_at
         6.  d_ptr_vector_front
         7.  d_ptr_vector_back
         8.  d_ptr_vector_data
         9.  d_ptr_vector_get
         10. d_ptr_vector_set
    4.  Insertion and removal
         1.  d_ptr_vector_insert
         2.  d_ptr_vector_insert_range
         3.  d_ptr_vector_erase
         4.  d_ptr_vector_erase_through
         5.  d_ptr_vector_remove
         6.  d_ptr_vector_append
         7.  d_ptr_vector_append_vector
         8.  d_ptr_vector_prepend
         9.  d_ptr_vector_prepend_vector
    5.  Search
         1.  d_ptr_vector_find
         2.  d_ptr_vector_find_last
         3.  d_ptr_vector_find_ptr
         4.  d_ptr_vector_contains
         5.  d_ptr_vector_contains_ptr
         6.  d_ptr_vector_count_value
    6.  Capacity and state queries
         1.  d_ptr_vector_ensure_capacity
         2.  d_ptr_vector_is_empty
         3.  d_ptr_vector_is_full
         4.  d_ptr_vector_size
         5.  d_ptr_vector_capacity
    7.  Iteration
         1.  d_ptr_vector_foreach
    8.  Mutation and reordering
         1.  d_ptr_vector_reserve
         2.  d_ptr_vector_clear
         3.  d_ptr_vector_resize
         4.  d_ptr_vector_resize_fill
         5.  d_ptr_vector_swap
         6.  d_ptr_vector_reverse
         7.  d_ptr_vector_sort
         8.  d_ptr_vector_clear_deep
    9.  Conversion and reporting
         1.  d_ptr_vector_shrink_to_fit
         2.  d_ptr_vector_copy_to
    10. Operations
         1.  d_ptr_vector_available
    11. Destruction
         1.  d_ptr_vector_free
         2.  d_ptr_vector_free_deep
*/

#ifndef DJINTERP_C_CONTAINER_VECTOR_PTR_VECTOR_H
#define DJINTERP_C_CONTAINER_VECTOR_PTR_VECTOR_H 1

// std
#include <stdarg.h>   // va_list, va_start, va_end (the source's)
#include <stdbool.h>  // bool, true
#include <stddef.h>   // size_t
#include <stdlib.h>   // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../dmacro.h"          // D_VARG_COUNT, D_FOR_EACH_DATA_COMMA
#include "../../memory/dmemory.h"  // d_memcpy_s, d_memdup
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "./vector_common.h"       // _Static_assert, d_vector_common_init
#include "../container_codes.h"    // dj_container_status_t


D_EXTERN_C_BEGIN

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN


//==============================================================================
// 1.  PTR VECTOR
//==============================================================================

// 1.1    Macros
//------------------------------------------------------------------------------
// 1.1.1
// D_PTR_VECTOR_INIT
//   macro: brace initializer for a stack-allocated `dj_ptr_vector`. Sets both
// `count` and `capacity` to the number of variadic arguments, so the vector
// starts full; growing it requires storage the macro did not allocate.
//   Usage: struct dj_ptr_vector vec = D_PTR_VECTOR_INIT(Item, {"a",1},
// {"b",2});
#define D_PTR_VECTOR_INIT(element_type, ...)                                   \
    {                                                                          \
        .count = D_VARG_COUNT(__VA_ARGS__),                                    \
        .elements = (void*[]){ D_FOR_EACH_DATA_COMMA(D_INTERNAL_PTR_ELEM,      \
                                                     element_type,             \
                                                     __VA_ARGS__) },           \
        .capacity = D_VARG_COUNT(__VA_ARGS__)                                  \
    }

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 1.1.2
// dj_ptr_vector
//   struct: a dynamic array optimized for storing pointers. Does not require
// element_size since all elements are sizeof(void*).
struct dj_ptr_vector
{
    size_t count;
    void** elements;
    size_t capacity;
};

// constructor functions

// 1.2    Creation and initialization
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Creates a new pointer vector with the specified initial capacity.
 *
 * @param[in]  _initial_capacity  the initial capacity in number of pointer
 *                                elements.
 * @param[out] _out               receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_new(
    size_t                 _initial_capacity,
    struct dj_ptr_vector** _out
);

// 1.2.2
/**
 * @brief Creates a new pointer vector with the default initial capacity.
 *
 * @param[out] _out  receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_new_default(
    struct dj_ptr_vector** _out
);

// 1.2.3
/**
 * @brief Creates a new pointer vector initialized with pointers from a source
 *        array.
 *
 * @param[in]  _source  pointer to array of pointers to copy from.
 * @param[in]  _count   number of pointers in the source array.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_ptr_vector structure containing copies of the source pointers;
 *         NULL_ARGUMENT if _source or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_new_from_array(
    const void**           _source,
    size_t                 _count,
    struct dj_ptr_vector** _out
);

// 1.2.4
/**
 * @brief Creates a new pointer vector initialized with variadic pointer
 *        arguments.
 *
 * @param[in]  _arg_count  number of pointer arguments that follow.
 * @param[out] _out        receives the result; must not be NULL.
 * @param[in]  ...         variadic pointer arguments to initialize the vector
 *                         with
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_new_from_args(
    size_t                 _arg_count,
    struct dj_ptr_vector** _out,
    ...
);

// 1.2.5
/**
 * @brief Creates a new pointer vector as a shallow copy of an existing pointer
 *        vector.
 *
 * @param[in]  _other  pointer to the source `dj_ptr_vector` to copy from.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_ptr_vector structure containing copies of the source pointers;
 *         NULL_ARGUMENT if _other or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_new_copy(
    const struct dj_ptr_vector* _other,
    struct dj_ptr_vector**      _out
);

// 1.2.6
/**
 * @brief Creates a new pointer vector filled with a specified pointer value.
 *
 * @param[in]     _count  number of elements to create.
 * @param[in,out] _value  pointer value to fill the vector with.
 * @param[out]    _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_ptr_vector structure; NULL_ARGUMENT if _out is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; NO_MEMORY if
 *         an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_new_fill(
    size_t                 _count,
    void*                  _value,
    struct dj_ptr_vector** _out
);

// 1.2.7
/**
 * @brief Creates a new pointer vector by merging multiple pointer vectors.
 *
 * @param[in]  _count  number of `dj_ptr_vector` arguments that follow.
 * @param[out] _out    receives the result; must not be NULL.
 * @param[in]  ...     variadic `dj_ptr_vector*` arguments to merge together
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a newly allocated
 *         dj_ptr_vector structure containing all pointers from all input
 *         vectors in order; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         an argument is outside its domain; NO_MEMORY if an allocation fails;
 *         OVERFLOW if a size computed from a count does not fit. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_new_merge(
    size_t                 _count,
    struct dj_ptr_vector** _out,
    ...
);

// 1.3    Element access
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Appends a pointer to the end of the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in,out] _value       pointer value to append.
 * @return D_CONTAINER_STATUS_OK if the pointer was appended; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_push_back(
    struct dj_ptr_vector* _ptr_vector,
    void*                 _value
);

// 1.3.2
/**
 * @brief Prepends a pointer to the beginning of the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in,out] _value       pointer value to prepend.
 * @return D_CONTAINER_STATUS_OK if the pointer was prepended; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_push_front(
    struct dj_ptr_vector* _ptr_vector,
    void*                 _value
);

// 1.3.3
/**
 * @brief Removes and returns the last pointer from the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[out]    _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the removed pointer;
 *         NULL_ARGUMENT if _ptr_vector or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; EMPTY if there is no element to give
 *         back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_pop_back(
    struct dj_ptr_vector* _ptr_vector,
    void**                _out
);

// 1.3.4
/**
 * @brief Removes and returns the first pointer from the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[out]    _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the removed pointer;
 *         NULL_ARGUMENT if _ptr_vector or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; EMPTY if there is no element to give
 *         back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_pop_front(
    struct dj_ptr_vector* _ptr_vector,
    void**                _out
);

// 1.3.5
/**
 * @brief Returns the pointer at the specified index.
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to access.
 * @param[in]  _index       index of pointer to retrieve (supports negative
 *                          indexing).
 * @param[out] _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the pointer at the
 *         specified index; NULL_ARGUMENT if _ptr_vector or _out is NULL;
 *         INDEX_RANGE if an index or a range is past the end. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_at(
    const struct dj_ptr_vector* _ptr_vector,
    dj_index                    _index,
    void**                      _out
);

// 1.3.6
/**
 * @brief Returns the first pointer in the vector.
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to access.
 * @param[out] _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the first pointer;
 *         NULL_ARGUMENT if _ptr_vector or _out is NULL; EMPTY if there is no
 *         element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_front(
    const struct dj_ptr_vector* _ptr_vector,
    void**                      _out
);

// 1.3.7
/**
 * @brief Returns the last pointer in the vector.
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to access.
 * @param[out] _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the last pointer;
 *         NULL_ARGUMENT if _ptr_vector or _out is NULL; EMPTY if there is no
 *         element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_back(
    const struct dj_ptr_vector* _ptr_vector,
    void**                      _out
);

// 1.3.8
/**
 * @brief Returns a pointer to the underlying array of pointers.
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to access.
 * @param[out] _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the underlying void**
 *         array; NULL_ARGUMENT if _ptr_vector or _out is NULL. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_data(
    const struct dj_ptr_vector* _ptr_vector,
    void***                     _out
);

// 1.3.9
/**
 * @brief Returns the pointer at the specified index (alias for
 *        d_ptr_vector_at).
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to access.
 * @param[in]  _index       index of pointer to retrieve (supports negative
 *                          indexing).
 * @param[out] _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the pointer at the
 *         specified index; NULL_ARGUMENT if _out is NULL; INDEX_RANGE if an
 *         index or a range is past the end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_get(
    const struct dj_ptr_vector* _ptr_vector,
    dj_index                    _index,
    void**                      _out
);

// 1.3.10
/**
 * @brief Sets the pointer at the specified index to a new value.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _index       index of pointer to set (supports negative
 *                             indexing).
 * @param[in,out] _value       new pointer value to assign.
 * @return D_CONTAINER_STATUS_OK if the pointer was set; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_ptr_vector_set(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void*                 _value
);

// 1.4    Insertion and removal
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Inserts a pointer at the specified index.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _index       the element the new one goes before; -1 is the
 *                             last element, and the count (the end position)
 *                             appends.
 * @param[in,out] _value       pointer value to insert.
 * @return D_CONTAINER_STATUS_OK if the pointer was inserted; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_ptr_vector_insert(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void*                 _value
);

// 1.4.2
/**
 * @brief Inserts multiple pointers at the specified index.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _index       the element the new one goes before; -1 is the
 *                             last element, and the count (the end position)
 *                             appends.
 * @param[in]     _source      pointer to array of pointers to insert.
 * @param[in]     _count       number of pointers to insert.
 * @return D_CONTAINER_STATUS_OK if the pointers were inserted; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end; NO_MEMORY
 *         if an allocation fails; OVERFLOW if a size computed from a count does
 *         not fit.
 */
dj_container_status_t
d_ptr_vector_insert_range(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    const void**          _source,
    size_t                _count
);

// 1.4.3
/**
 * @brief Removes the pointer at the specified index without returning it.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _index       index of pointer to remove (supports negative
 *                             indexing).
 * @return D_CONTAINER_STATUS_OK if the pointer was removed; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_ptr_vector_erase(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index
);

// 1.4.4
/**
 * @brief Removes pointers in the specified index range [_start, _end].
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _start       the first index of the range; a negative index
 *                             counts from the end.
 * @param[in]     _end         the last index of the range, which is included; a
 *                             negative index counts from the end.
 * @return D_CONTAINER_STATUS_OK if the pointers were removed; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; INDEX_RANGE if an index or a range is past the end.
 */
dj_container_status_t
d_ptr_vector_erase_through(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _start,
    dj_index              _end
);

// 1.4.5
/**
 * @brief Removes and returns the pointer at the specified index.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _index       index of pointer to remove (supports negative
 *                             indexing).
 * @param[out]    _out         receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the removed pointer;
 *         NULL_ARGUMENT if _ptr_vector or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; INDEX_RANGE if an index or a range is
 *         past the end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_ptr_vector_remove(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index,
    void**                _out
);

// 1.4.6
/**
 * @brief Appends multiple pointers to the end of the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _source      pointer to array of pointers to append.
 * @param[in]     _count       number of pointers to append.
 * @return D_CONTAINER_STATUS_OK if the pointers were appended; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_append(
    struct dj_ptr_vector* _ptr_vector,
    const void**          _source,
    size_t                _count
);

// 1.4.7
/**
 * @brief Appends all pointers from a source vector to the destination vector.
 *
 * @param[in,out] _destination  pointer to the destination `dj_ptr_vector`.
 * @param[in]     _source       pointer to the source `dj_ptr_vector` to append
 *                              from.
 * @return D_CONTAINER_STATUS_OK if all pointers were appended; NULL_ARGUMENT if
 *         _destination or _source is NULL; INVALID_ARGUMENT if an argument is
 *         outside its domain; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_append_vector(
    struct dj_ptr_vector*       _destination,
    const struct dj_ptr_vector* _source
);

// 1.4.8
/**
 * @brief Prepends multiple pointers to the beginning of the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _source      pointer to array of pointers to prepend.
 * @param[in]     _count       number of pointers to prepend.
 * @return D_CONTAINER_STATUS_OK if the pointers were prepended; NULL_ARGUMENT
 *         if _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside
 *         its domain; INDEX_RANGE if an index or a range is past the end;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_ptr_vector_prepend(
    struct dj_ptr_vector* _ptr_vector,
    const void**          _source,
    size_t                _count
);

// 1.4.9
/**
 * @brief Prepends all pointers from a source vector to the destination vector.
 *
 * @param[in,out] _destination  pointer to the destination `dj_ptr_vector`.
 * @param[in]     _source       pointer to the source `dj_ptr_vector` to prepend
 *                              from.
 * @return D_CONTAINER_STATUS_OK if all pointers were prepended; NULL_ARGUMENT
 *         if _destination or _source is NULL; INVALID_ARGUMENT if an argument
 *         is outside its domain; INDEX_RANGE if an index or a range is past the
 *         end; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_prepend_vector(
    struct dj_ptr_vector*       _destination,
    const struct dj_ptr_vector* _source
);

// 1.5    Search
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Finds the first occurrence of a value using a comparator function.
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to search.
 * @param[in]  _value       pointer to value to search for.
 * @param[in]  _comparator  function to compare pointed-to values.
 * @param[out] _out         receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _ptr_vector, _comparator or _out is
 *         NULL. On a failure or NO, *_out is 0.
 */
dj_container_status_t
d_ptr_vector_find(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator,
    size_t*                     _out
);

// 1.5.2
/**
 * @brief Finds the last occurrence of a value using a comparator function.
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to search.
 * @param[in]  _value       pointer to value to search for.
 * @param[in]  _comparator  function to compare pointed-to values.
 * @param[out] _out         receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the last occurrence;
 *         NO if not found; NULL_ARGUMENT if _ptr_vector, _comparator or _out is
 *         NULL. On a failure or NO, *_out is 0.
 */
dj_container_status_t
d_ptr_vector_find_last(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator,
    size_t*                     _out
);

// 1.5.3
/**
 * @brief Finds the first occurrence of a specific pointer by identity
 *        (address).
 *
 * @param[in]  _ptr_vector  pointer to the `dj_ptr_vector` to search.
 * @param[in]  _ptr         pointer to search for (by identity).
 * @param[out] _out         receives the position; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the index of the first occurrence;
 *         NO if not found; NULL_ARGUMENT if _ptr_vector or _out is NULL. On a
 *         failure or NO, *_out is 0.
 */
dj_container_status_t
d_ptr_vector_find_ptr(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _ptr,
    size_t*                     _out
);

// 1.5.4
/**
 * @brief Checks if the vector contains a value using a comparator function.
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to search.
 * @param[in] _value       pointer to value to search for.
 * @param[in] _comparator  function to compare pointed-to values.
 * @return D_CONTAINER_STATUS_OK if the value was found; NO if not;
 *         NULL_ARGUMENT if a required pointer is NULL.
 */
dj_container_status_t
d_ptr_vector_contains(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator
);

// 1.5.5
/**
 * @brief Checks if the vector contains a specific pointer by identity
 *        (address).
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to search.
 * @param[in] _ptr         pointer to search for (by identity).
 * @return D_CONTAINER_STATUS_OK if the pointer was found; NO if not;
 *         NULL_ARGUMENT if a required pointer is NULL.
 */
dj_container_status_t
d_ptr_vector_contains_ptr(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _ptr
);

// 1.5.6
/**
 * @brief Counts occurrences of a value using a comparator function.
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to search.
 * @param[in] _value       pointer to value to count.
 * @param[in] _comparator  function to compare pointed-to values.
 * @return Number of occurrences, or 0 if not found or parameters are invalid.
 */
size_t
d_ptr_vector_count_value(
    const struct dj_ptr_vector* _ptr_vector,
    const void*                 _value,
    fn_comparator               _comparator
);

// 1.6    Capacity and state queries
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Ensures the vector has at least the required capacity.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _required    minimum capacity required.
 * @return D_CONTAINER_STATUS_OK if sufficient capacity exists; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_ensure_capacity(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _required
);

// 1.6.2
/**
 * @brief Checks if the vector contains no pointers.
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to query.
 * @return D_CONTAINER_STATUS_OK if the vector is empty; NO if not;
 *         NULL_ARGUMENT if _ptr_vector is NULL.
 */
dj_container_status_t
d_ptr_vector_is_empty(
    const struct dj_ptr_vector* _ptr_vector
);

// 1.6.3
/**
 * @brief Checks if the vector's count equals its capacity.
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to query.
 * @return D_CONTAINER_STATUS_OK if count equals capacity; NO if not;
 *         NULL_ARGUMENT if _ptr_vector is NULL.
 */
dj_container_status_t
d_ptr_vector_is_full(
    const struct dj_ptr_vector* _ptr_vector
);

// 1.6.4
/**
 * @brief Returns the number of pointers in the vector.
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to query.
 * @return The number of pointers, or 0 if _ptr_vector is NULL.
 */
size_t
d_ptr_vector_size(
    const struct dj_ptr_vector* _ptr_vector
);

// 1.6.5
/**
 * @brief Returns the current capacity of the vector.
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to query.
 * @return The current capacity, or 0 if _ptr_vector is NULL.
 */
size_t
d_ptr_vector_capacity(
    const struct dj_ptr_vector* _ptr_vector
);

// 1.7    Iteration
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Applies a function to each pointer in the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to iterate.
 * @param[in]     _apply_fn    function to apply to each pointer.
 */
void
d_ptr_vector_foreach(
    struct dj_ptr_vector* _ptr_vector,
    fn_apply              _apply_fn
);

// 1.8    Mutation and reordering
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Reserves storage for at least the specified number of pointers.
 *
 * @param[in,out] _ptr_vector    pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _new_capacity  minimum capacity to reserve.
 * @return D_CONTAINER_STATUS_OK if reservation was successful; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_reserve(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_capacity
);

// 1.8.2
/**
 * @brief Removes all pointers from the vector without deallocating storage.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to clear.
 */
void
d_ptr_vector_clear(
    struct dj_ptr_vector* _ptr_vector
);

// 1.8.3
/**
 * @brief Resizes the vector to contain exactly _new_count pointers. New
 *        pointers are initialized to NULL.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to resize.
 * @param[in]     _new_count   new number of pointers.
 * @return D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_resize(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_count
);

// 1.8.4
/**
 * @brief Resizes the vector to contain exactly _new_count pointers. New
 *        pointers are initialized to the specified fill value.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to resize.
 * @param[in]     _new_count   new number of pointers.
 * @param[in,out] _fill_value  pointer value to fill new slots with.
 * @return D_CONTAINER_STATUS_OK if resize was successful; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_resize_fill(
    struct dj_ptr_vector* _ptr_vector,
    size_t                _new_count,
    void*                 _fill_value
);

// 1.8.5
/**
 * @brief Swaps two pointers in the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to modify.
 * @param[in]     _index_a     index of first pointer (supports negative
 *                             indexing).
 * @param[in]     _index_b     index of second pointer (supports negative
 *                             indexing).
 * @return D_CONTAINER_STATUS_OK if swap was successful; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_ptr_vector_swap(
    struct dj_ptr_vector* _ptr_vector,
    dj_index              _index_a,
    dj_index              _index_b
);

// 1.8.6
/**
 * @brief Reverses the order of pointers in the vector.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to reverse.
 * @return D_CONTAINER_STATUS_OK if reverse was successful; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails.
 */
dj_container_status_t
d_ptr_vector_reverse(
    struct dj_ptr_vector* _ptr_vector
);

// 1.8.7
/**
 * @brief Sorts the pointers in the vector using the provided comparator.
 *
 * @note The comparator is given pointers to the vector's elements, each a
 *       `void**`, as qsort gives them, and not the elements themselves, which
 *       d_ptr_vector_find and its kin give theirs: one comparator does not
 *       serve both.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to sort.
 * @param[in]     _comparator  function to compare what two elements point to.
 */
void
d_ptr_vector_sort(
    struct dj_ptr_vector* _ptr_vector,
    fn_comparator         _comparator
);

// 1.8.8
/**
 * @brief Clears the vector and frees all pointed-to objects using the provided
 *        free function. The vector itself remains valid and can be reused.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to clear.
 * @param[in]     _free_fn     function to use for freeing each pointed-to
 *                             object.
 */
void
d_ptr_vector_clear_deep(
    struct dj_ptr_vector* _ptr_vector,
    fn_free               _free_fn
);

// 1.9   Conversion and reporting
//------------------------------------------------------------------------------
// 1.9.1
/**
 * @brief Reduces capacity to match the current count.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to shrink.
 * @return D_CONTAINER_STATUS_OK if shrink was successful; NULL_ARGUMENT if
 *         _ptr_vector is NULL; INVALID_ARGUMENT if an argument is outside its
 *         domain; NO_MEMORY if an allocation fails; OVERFLOW if a size computed
 *         from a count does not fit.
 */
dj_container_status_t
d_ptr_vector_shrink_to_fit(
    struct dj_ptr_vector* _ptr_vector
);

// 1.9.2
/**
 * @brief Copies the vector's pointers to a destination buffer.
 *
 * @param[in]  _ptr_vector     pointer to the source `dj_ptr_vector`.
 * @param[out] _destination    pointer to destination buffer.
 * @param[in]  _dest_capacity  capacity of destination buffer (in pointers).
 * @return D_CONTAINER_STATUS_OK if copy was successful; NULL_ARGUMENT if
 *         _ptr_vector or _destination is NULL; INVALID_ARGUMENT if an argument
 *         is outside its domain; INDEX_RANGE if an index or a range is past the
 *         end.
 */
dj_container_status_t
d_ptr_vector_copy_to(
    const struct dj_ptr_vector* _ptr_vector,
    void**                      _destination,
    size_t                      _dest_capacity
);

// 1.10   Operations
//------------------------------------------------------------------------------
// 1.10.1
/**
 * @brief Returns the number of pointers that can be added without reallocation.
 *
 * @param[in] _ptr_vector  pointer to the `dj_ptr_vector` to query.
 * @return The number of available slots, or 0 if _ptr_vector is NULL.
 */
size_t
d_ptr_vector_available(
    const struct dj_ptr_vector* _ptr_vector
);

// 1.11   Destruction
//------------------------------------------------------------------------------
// 1.11.1
/**
 * @brief Deallocates a pointer vector and its internal storage. Does not free
 *        the pointed-to objects.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to deallocate.
 */
void
d_ptr_vector_free(
    struct dj_ptr_vector* _ptr_vector
);

// 1.11.2
/**
 * @brief Deallocates a pointer vector, its internal storage, and all pointed-to
 *        objects using the provided free function.
 *
 * @param[in,out] _ptr_vector  pointer to the `dj_ptr_vector` to deallocate.
 * @param[in]     _free_fn     function to use for freeing each pointed-to
 *                             object.
 */
void
d_ptr_vector_free_deep(
    struct dj_ptr_vector* _ptr_vector,
    fn_free               _free_fn
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_VECTOR_PTR_VECTOR_H
