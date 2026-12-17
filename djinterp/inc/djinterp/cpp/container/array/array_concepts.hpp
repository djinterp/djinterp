/*******************************************************************************
* djinterp [container]                                        array_concepts.hpp
*
* C++20 concepts for array-like containers.
*   C++20 concepts layered on top of array_traits.hpp. These concepts provide
* readable `requires` constraints for array-like container classification,
* including capacity model, contiguity, circular and chunked layout, element
* properties, shift/rotation capability, growth policy, lifetime, iterability,
* and preferred bulk-operation strategy.
*   This header is intentionally thin: it does not re-implement detection.
* Instead, each concept forwards to the corresponding public trait or variable
* template from the array trait layer.
*   Most concepts pass clean_t<Type>. The lifetime concepts and shiftable_array
* pass Type itself: clean_t strips a C array's element const (`const int[4]`
* becomes `int[4]`), and their traits tell the two apart, cleaning the rest
* themselves.
*   Portability. The whole header is a no-op when concepts are unavailable. On
* C++17 and earlier, callers should constrain templates with the underlying
* SFINAE traits directly (e.g. via std::enable_if on
* is_contiguous_array<Type>::value).
*
* HOW TO USE
* ----------
*   Include it and constrain a template with array_like, static_extent_array,
* contiguous_array, circular_buffer_array and the rest; each forwards to its
* trait in array_traits.hpp.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++20 it is empty.
*
*
* path:      /inc/djinterp/cpp/container/array/array_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.01
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FEATURE GATE
    ------------
2.  BASELINE ARRAY CONCEPTS
    -----------------------
3.  CAPACITY MODEL CONCEPTS
    -----------------------
4.  CONTIGUITY CONCEPTS
    -------------------
5.  CIRCULAR BUFFER CONCEPTS
    ------------------------
6.  CHUNKED ARRAY CONCEPTS
    ----------------------
7.  ELEMENT CONCEPTS
    ----------------
8.  SHIFT AND ROTATION CONCEPTS
    ---------------------------
9.  GROWTH POLICY CONCEPTS
    ----------------------
10. LIFETIME CONCEPTS
    -----------------
11. ITERABILITY CONCEPTS
    --------------------
12. STRATEGY CONCEPTS
    -----------------
*/

#ifndef DJINTERP_CONTAINER_ARRAY_CONCEPTS_HPP
#define DJINTERP_CONTAINER_ARRAY_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::is_void
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./array_traits.hpp"  // DArrayOperationsStrategy, DCapacityModel


//==============================================================================
// 1.  FEATURE GATE
//==============================================================================

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_DJINTERP


//==============================================================================
// 2.  BASELINE ARRAY CONCEPTS
//==============================================================================

// array_like
//   concept: constrains types recognized by the array trait layer along any of
// the structural axes.
template<typename Type>
concept array_like =
    ( ( capacity_model_of_v<clean_t<Type>> !=
        DCapacityModel::none )                                     ||
      is_contiguous_array_v<clean_t<Type>>                        ||
      is_circular_buffer_v<clean_t<Type>>                         ||
      is_chunked_array_v<clean_t<Type>> );

// c_array_like
//   concept: constrains raw C array types.
template<typename Type>
concept c_array_like = is_c_array_v<clean_t<Type>>;

// std_array_like
//   concept: constrains std::array fixed-size array types.
template<typename Type>
concept std_array_like = is_std_array_v<clean_t<Type>>;

// static_extent_array
//   concept: constrains arrays with compile-time extent information.
template<typename Type>
concept static_extent_array =
    has_static_extent_v<clean_t<Type>>;


//==============================================================================
// 3.  CAPACITY MODEL CONCEPTS
//==============================================================================

// fixed_capacity_array
//   concept: constrains arrays with fixed extent and no reserve().
template<typename Type>
concept fixed_capacity_array =
    is_fixed_capacity_v<clean_t<Type>>;

// dynamic_capacity_array
//   concept: constrains arrays with dynamically growable capacity.
template<typename Type>
concept dynamic_capacity_array =
    is_dynamic_capacity_v<clean_t<Type>>;

// small_buffer_array
//   concept: constrains arrays advertising inline small- buffer capacity.
template<typename Type>
concept small_buffer_array =
    is_small_buffer_optimized_v<clean_t<Type>>;

// external_storage_array
//   concept: constrains arrays whose storage is externally owned.
template<typename Type>
concept external_storage_array =
    ( capacity_model_of_v<clean_t<Type>> ==
      DCapacityModel::external );

// classified_array
//   concept: constrains arrays with any recognized capacity model.
template<typename Type>
concept classified_array =
    ( capacity_model_of_v<clean_t<Type>> !=
      DCapacityModel::none );


//==============================================================================
// 4.  CONTIGUITY CONCEPTS
//==============================================================================

// contiguous_array
//   concept: constrains arrays storing elements contiguously.
template<typename Type>
concept contiguous_array =
    is_contiguous_array_v<clean_t<Type>>;

// non_contiguous_array
//   concept: constrains array-like types without contiguous storage.
template<typename Type>
concept non_contiguous_array =
    ( array_like<Type>                                                    &&
      !contiguous_array<Type> );


//==============================================================================
// 5.  CIRCULAR BUFFER CONCEPTS
//==============================================================================

// circular_buffer_array
//   concept: constrains arrays exposing ring-buffer cursor semantics.
template<typename Type>
concept circular_buffer_array =
    is_circular_buffer_v<clean_t<Type>>;

// push_front_array
//   concept: constrains arrays exposing push_front(value_type).
template<typename Type>
concept push_front_array =
    has_push_front_method_v<clean_t<Type>>;

// pop_front_array
//   concept: constrains arrays exposing pop_front().
template<typename Type>
concept pop_front_array =
    has_pop_front_method_v<clean_t<Type>>;


//==============================================================================
// 6.  CHUNKED ARRAY CONCEPTS
//==============================================================================

// chunked_array
//   concept: constrains arrays organized as fixed-size chunks.
template<typename Type>
concept chunked_array =
    is_chunked_array_v<clean_t<Type>>;

// chunk_addressable_array
//   concept: constrains arrays exposing chunk_at(size_t).
template<typename Type>
concept chunk_addressable_array =
    has_chunk_at_method_v<clean_t<Type>>;


//==============================================================================
// 7.  ELEMENT CONCEPTS
//==============================================================================

// typed_array
//   concept: constrains arrays with an identifiable element type.
template<typename Type>
concept typed_array =
    ( !std::is_void_v<typename
          array_element_type_of<clean_t<Type>>::type> );

// complete_element_array
//   concept: constrains arrays whose element size is known.
template<typename Type>
concept complete_element_array =
    ( element_size_of_v<clean_t<Type>> > 0 );

// aligned_element_array
//   concept: constrains arrays whose element alignment is known.
template<typename Type>
concept aligned_element_array =
    ( element_alignment_of_v<clean_t<Type>> > 0 );

// strided_array
//   concept: constrains arrays with a non-zero logical element stride.
template<typename Type>
concept strided_array =
    ( element_stride_of_v<clean_t<Type>> > 0 );

// trivially_relocatable_array
//   concept: constrains arrays whose elements may be bulk- moved safely.
template<typename Type>
concept trivially_relocatable_array =
    is_trivially_relocatable_array_v<clean_t<Type>>;


//==============================================================================
// 8.  SHIFT AND ROTATION CONCEPTS
//==============================================================================

// shiftable_array
//   concept: constrains arrays that are contiguous, sized and not immutable.
template<typename Type>
concept shiftable_array =
    is_shiftable_array_v<Type>;

// shift_left_array
//   concept: constrains arrays exposing shift_left(size_t).
template<typename Type>
concept shift_left_array =
    has_shift_left_method_v<clean_t<Type>>;

// shift_right_array
//   concept: constrains arrays exposing shift_right(size_t).
template<typename Type>
concept shift_right_array =
    has_shift_right_method_v<clean_t<Type>>;

// rotatable_array
//   concept: constrains arrays exposing rotate(size_t).
template<typename Type>
concept rotatable_array =
    has_rotate_method_v<clean_t<Type>>;


//==============================================================================
// 9.  GROWTH POLICY CONCEPTS
//==============================================================================

// sized_array
//   concept: constrains arrays exposing size().
template<typename Type>
concept sized_array =
    has_size_accessor_v<clean_t<Type>>;

// capacity_array
//   concept: constrains arrays exposing capacity().
template<typename Type>
concept capacity_array =
    has_capacity_method_v<clean_t<Type>>;

// reservable_array
//   concept: constrains arrays exposing reserve(size_t).
template<typename Type>
concept reservable_array =
    has_reserve_method_v<clean_t<Type>>;

// resizable_array
//   concept: constrains arrays exposing resize(size_t).
template<typename Type>
concept resizable_array =
    has_resize_method_v<clean_t<Type>>;

// shrinkable_array
//   concept: constrains arrays exposing shrink_to_fit().
template<typename Type>
concept shrinkable_array =
    has_shrink_to_fit_method_v<clean_t<Type>>;

// growth_factor_array
//   concept: constrains arrays exposing growth-factor metadata.
template<typename Type>
concept growth_factor_array =
    ( has_growth_factor_field_v<clean_t<Type>>                    ||
      has_growth_factor_method_v<clean_t<Type>> );


//==============================================================================
// 10.  LIFETIME CONCEPTS
//==============================================================================

// constexpr_array
//   concept: constrains arrays whose data is reachable at compile time (per
// has_constexpr_iteration).
template<typename Type>
concept constexpr_array =
    is_constexpr_array_v<Type>;

// immutable_array
//   concept: constrains arrays that are read-only at runtime (no mutation
// entry points, no constexpr iteration).
template<typename Type>
concept immutable_array =
    is_immutable_array_v<Type>;

// mutable_array
//   concept: constrains arrays that expose mutation entry points.
template<typename Type>
concept mutable_array =
    is_mutable_array_v<Type>;


//==============================================================================
// 11.  ITERABILITY CONCEPTS
//==============================================================================

// iterable_array
//   concept: constrains arrays with begin/end iteration.
template<typename Type>
concept iterable_array =
    is_iterable_array_v<clean_t<Type>>;

// non_iterable_array
//   concept: constrains arrays with data()/size() but no iteration.
template<typename Type>
concept non_iterable_array =
    is_non_iterable_array_v<clean_t<Type>>;


//==============================================================================
// 12.  STRATEGY CONCEPTS
//==============================================================================

// bulk_memcpy_array
//   concept: constrains arrays preferring bulk memcpy/memmove operations.
template<typename Type>
concept bulk_memcpy_array =
    ( array_strategy_v<clean_t<Type>> ==
      DArrayOperationsStrategy::bulk_memcpy );

// element_move_array
//   concept: constrains arrays preferring element-wise move operations.
template<typename Type>
concept element_move_array =
    ( array_strategy_v<clean_t<Type>> ==
      DArrayOperationsStrategy::element_move );

// circular_strategy_array
//   concept: constrains arrays preferring circular cursor operations.
template<typename Type>
concept circular_strategy_array =
    ( array_strategy_v<clean_t<Type>> ==
      DArrayOperationsStrategy::circular );

// chunked_strategy_array
//   concept: constrains arrays preferring per-chunk operations.
template<typename Type>
concept chunked_strategy_array =
    ( array_strategy_v<clean_t<Type>> ==
      DArrayOperationsStrategy::chunked );

// generic_strategy_array
//   concept: constrains arrays using the generic fallback strategy.
template<typename Type>
concept generic_strategy_array =
    ( array_strategy_v<clean_t<Type>> ==
      DArrayOperationsStrategy::generic );

NS_END  // djinterp

#endif  // C++20 + concepts

#endif  // floor, for now

#endif  // DJINTERP_CONTAINER_ARRAY_CONCEPTS_HPP
