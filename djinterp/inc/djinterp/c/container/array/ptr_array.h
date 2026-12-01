/*******************************************************************************
* djinterp [c][container]                                            ptr_array.h
*
* A `dj_array` is a dynamically-resizable array.
* Does not allow NULL-elements.
*
*
* path:      /inc/djinterp/c/container/array/ptr_array.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.29
*                                                            revised: 2026.11.25
*******************************************************************************/

#ifndef DJINTERP_C_CONTAINER_ARRAY_PTR_ARRAY_H
#define DJINTERP_C_CONTAINER_ARRAY_PTR_ARRAY_H 1

// std
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
// djinterp
#include "../../djinterp.h"
#include "../../dmacro.h"  // D_VARG_COUNT, D_FOR_EACH_DATA_COMMA
#include "../../memory/dmemory.h"
#include "../container.h"
#include "./array_common.h"
#include "../container_codes.h"  // dj_container_status_t


#ifndef D_PTR_ARRAY_DEFAULT_CAPACITY
    // D_PTR_ARRAY_DEFAULT_CAPACITY
    //   constant: element count a `dj_ptr_array` is given when it is created
    // without an explicit capacity. Overridable before this header is
    // included.
    #define D_PTR_ARRAY_DEFAULT_CAPACITY 32
#endif  // D_PTR_ARRAY_DEFAULT_CAPACITY

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_PTR_ARRAY_INIT
//   macro: brace initializer for a stack-allocated `dj_ptr_array`. Each
// variadic argument is an `element_type` initializer; the elements are laid
// down as compound literals and the array holds their addresses, so it must
// not outlive the enclosing scope.
//   Usage: struct dj_ptr_array arr = D_PTR_ARRAY_INIT(Item, {"a",1}, {"b",2});
#define D_PTR_ARRAY_INIT(element_type, ...)            \
    {                                                  \
        .count    = D_VARG_COUNT(__VA_ARGS__),         \
        .elements = (void*[])                          \
        {                                              \
            D_FOR_EACH_DATA_COMMA(D_INTERNAL_PTR_ELEM, \
                                  element_type,        \
                                  __VA_ARGS__)         \
        }                                              \
    }

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS


// dj_ptr_array
//   struct: a fixed-size array of pointers. No `element_size` member is needed
// because every element is `sizeof(void*)`; the pointed-to objects are not
// owned unless a free function is supplied at destruction.
struct dj_ptr_array
{
    size_t count;
    void** elements;
};

//
// I.    creation and initialization
// I.    creation and initialization
dj_container_status_t d_ptr_array_new(
    size_t _initial_size,
    struct dj_ptr_array** _out
);
dj_container_status_t d_ptr_array_new_default_size(
    struct dj_ptr_array** _out
);
dj_container_status_t d_ptr_array_new_from_arr(
    const void** _source,
    size_t       _count,
    struct dj_ptr_array** _out
);
dj_container_status_t d_ptr_array_new_from_args(
    size_t _arg_count,
    struct dj_ptr_array** _out,
    ...
);
dj_container_status_t d_ptr_array_new_copy(
    const struct dj_ptr_array* _other,
    struct dj_ptr_array**      _out
);
dj_container_status_t d_ptr_array_new_merge(
    size_t _count,
    struct dj_ptr_array** _out,
    ...
);
dj_container_status_t d_ptr_array_new_slice(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    struct dj_ptr_array**      _out
);
dj_container_status_t d_ptr_array_new_slice_through(
    const struct dj_ptr_array* _ptr_array,
    dj_index                   _start,
    dj_index                   _end,
    struct dj_ptr_array**      _out
);

// II.   insertion and removal
dj_container_status_t d_ptr_array_append_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
);
dj_container_status_t d_ptr_array_append_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
);
dj_container_status_t d_ptr_array_append_array(
    struct dj_ptr_array*       _ptr_array,
    const struct dj_ptr_array* _source
);
dj_container_status_t d_ptr_array_insert_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element,
    dj_index             _index
);
dj_container_status_t d_ptr_array_insert_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count,
    dj_index             _index
);
dj_container_status_t d_ptr_array_insert_array(
    struct dj_ptr_array*       _destination,
    const struct dj_ptr_array* _source,
    dj_index                   _index
);
dj_container_status_t d_ptr_array_prepend_element(
    struct dj_ptr_array* _ptr_array,
    const void*          _element
);
dj_container_status_t d_ptr_array_prepend_elements(
    struct dj_ptr_array* _ptr_array,
    const void**         _elements,
    size_t               _count
);
dj_container_status_t d_ptr_array_prepend_array(
    struct dj_ptr_array*       _destination,
    const struct dj_ptr_array* _source
);

// III.  search
dj_container_status_t d_ptr_array_contains(
    const struct dj_ptr_array* _ptr_array,
    const void*                _value
);
dj_container_status_t d_ptr_array_find(
    struct dj_ptr_array* _ptr_array,
    const void*          _value,
    size_t*              _out
);

// IV.   capacity and state queries
dj_container_status_t d_ptr_array_is_empty(
    const struct dj_ptr_array* _ptr_array
);

// V.    mutation and reordering
dj_container_status_t d_ptr_array_fill(
    struct dj_ptr_array* _ptr_array,
    const void*          _fill_element
);
dj_container_status_t d_ptr_array_reverse(
    struct dj_ptr_array* _ptr_array
);
dj_container_status_t d_ptr_array_resize_amount(
    struct dj_ptr_array* _ptr_array,
    ssize_t              _amount
);
dj_container_status_t d_ptr_array_resize_factor(
    struct dj_ptr_array* _ptr_array,
    double               _factor
);
void d_ptr_array_sort(
    struct dj_ptr_array* _ptr_array,
    fn_comparator        _comparator
);

// VI.   destruction
void d_ptr_array_free(
    struct dj_ptr_array* _ptr_array
);
void d_ptr_array_deep_free(
    struct dj_ptr_array* _ptr_array,
    fn_free              _free_fn
);

#endif  // DJINTERP_C_CONTAINER_ARRAY_PTR_ARRAY_H
