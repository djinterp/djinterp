/*******************************************************************************
* djinterp [re_std]                                              type_traits.hpp
*
* type_traits umbrella header:
*   Aggregates the granular per-symbol headers under
* /inc/re_std/cpp/type_traits/. Mirrors the standard <type_traits>
* convenience header.
*
*   GRANULARITY:
*   Every public symbol lives in its own .hpp file under this directory.
* This umbrella adds no symbols of its own.
*
*   PORTABILITY:
*   Each granular header gates its own contents based on the active C++
* standard tier and feature macros.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <type_traits> at once: it
* includes each header of its folder, type_traits/.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/type_traits/type_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    HELPER CLASSES
      --------------

II.   SFINAE / CONTROL PRIMITIVES
      ---------------------------

III.  CV / POINTER / REFERENCE MODIFICATION
      -------------------------------------

IV.   ARRAY MODIFICATION
      ------------------

V.    SIGN MODIFICATION
      -----------------

VI.   PRIMARY TYPE CATEGORIES
      -----------------------

VII.  COMPOSITE TYPE CATEGORIES
      -------------------------

VIII. TYPE PROPERTIES
      ---------------

IX.   TYPE-PROPERTY QUERIES (intrinsic-backed)
      ----------------------------------------

X.    SUPPORTED OPERATIONS (constructible / assignable / destructible)
      ----------------------------------------------------------------

XI.   TYPE RELATIONSHIPS
      ------------------

XII.  ENUM SUPPORT
      ------------

XIII. TRANSFORMATIONS
      ---------------

XIV.  LOGICAL OPERATORS
      -----------------
*/

#ifndef RE_STD_TYPE_TRAITS_HPP
#define RE_STD_TYPE_TRAITS_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"           // integral_constant
#include "./true_type.hpp"                   // true_type
#include "./false_type.hpp"                  // false_type
#include "./bool_constant.hpp"               // bool_constant
#include "./enable_if.hpp"                   // enable_if
#include "./conditional.hpp"                 // conditional
#include "./type_identity.hpp"               // type_identity
#include "./void_t.hpp"                      // void_t
#include "./remove_const.hpp"                // remove_const
#include "./remove_volatile.hpp"             // remove_volatile
#include "./remove_cv.hpp"                   // remove_cv
#include "./remove_pointer.hpp"              // remove_pointer
#include "./remove_reference.hpp"            // remove_reference
#include "./remove_cvref.hpp"                // remove_cvref
#include "./add_const.hpp"                   // add_const
#include "./add_volatile.hpp"                // add_volatile
#include "./add_cv.hpp"                      // add_cv
#include "./add_pointer.hpp"                 // add_pointer
#include "./add_lvalue_reference.hpp"        // add_lvalue_reference
#include "./add_rvalue_reference.hpp"        // add_rvalue_reference
#include "./remove_extent.hpp"               // remove_extent
#include "./remove_all_extents.hpp"          // remove_all_extents
#include "./make_signed.hpp"                 // make_signed
#include "./make_unsigned.hpp"               // make_unsigned
#include "./is_void.hpp"                     // is_void
#include "./is_null_pointer.hpp"             // is_null_pointer
#include "./is_integral.hpp"                 // is_integral
#include "./is_floating_point.hpp"           // is_floating_point
#include "./is_array.hpp"                    // is_array
#include "./is_bounded_array.hpp"            // is_bounded_array
#include "./is_unbounded_array.hpp"          // is_unbounded_array
#include "./is_enum.hpp"                     // is_enum
#include "./is_scoped_enum.hpp"              // is_scoped_enum
#include "./is_union.hpp"                    // is_union
#include "./is_class.hpp"                    // is_class
#include "./is_pointer.hpp"                  // is_pointer
#include "./is_lvalue_reference.hpp"         // is_lvalue_reference
#include "./is_rvalue_reference.hpp"         // is_rvalue_reference
#include "./is_function.hpp"                 // is_function
#include "./is_member_pointer.hpp"           // is_member_pointer
#include "./is_member_object_pointer.hpp"    // is_member_object_pointer
#include "./is_member_function_pointer.hpp"  // is_member_function_pointer
#include "./is_reference.hpp"                // is_reference
#include "./is_arithmetic.hpp"               // is_arithmetic
#include "./is_fundamental.hpp"              // is_fundamental
#include "./is_scalar.hpp"                   // is_scalar
#include "./is_object.hpp"                   // is_object
#include "./is_compound.hpp"                 // is_compound
#include "./is_const.hpp"                    // is_const
#include "./is_volatile.hpp"                 // is_volatile
#include "./is_signed.hpp"                   // is_signed
#include "./is_unsigned.hpp"                 // is_unsigned
#include "./is_trivial.hpp"                  // is_trivial
#include "./is_trivially_copyable.hpp"       // is_trivially_copyable
#include "./is_standard_layout.hpp"          // is_standard_layout
#include "./is_empty.hpp"                    // is_empty
#include "./is_polymorphic.hpp"              // is_polymorphic
#include "./is_abstract.hpp"                 // is_abstract
#include "./is_final.hpp"                    // is_final
#include "./is_aggregate.hpp"                // is_aggregate
#include "./has_virtual_destructor.hpp"      // has_virtual_destructor
#include "./has_unique_object_representations.hpp"  // has_unique_object_representations
// constructible
#include "./is_constructible.hpp"            // is_constructible
#include "./is_trivially_constructible.hpp"  // is_trivially_constructible
#include "./is_nothrow_constructible.hpp"    // is_nothrow_constructible
// default-constructible
#include "./is_default_constructible.hpp"  // is_default_constructible
#include "./is_trivially_default_constructible.hpp"  // is_trivially_default_constructible
#include "./is_nothrow_default_constructible.hpp"  // is_nothrow_default_constructible
// copy-constructible
#include "./is_copy_constructible.hpp"          // is_copy_constructible
#include "./is_trivially_copy_constructible.hpp"  // is_trivially_copy_constructible
#include "./is_nothrow_copy_constructible.hpp"  // is_nothrow_copy_constructible
// move-constructible
#include "./is_move_constructible.hpp"          // is_move_constructible
#include "./is_trivially_move_constructible.hpp"  // is_trivially_move_constructible
#include "./is_nothrow_move_constructible.hpp"  // is_nothrow_move_constructible
// assignable
#include "./is_assignable.hpp"            // is_assignable
#include "./is_trivially_assignable.hpp"  // is_trivially_assignable
#include "./is_nothrow_assignable.hpp"    // is_nothrow_assignable
// copy-assignable
#include "./is_copy_assignable.hpp"            // is_copy_assignable
#include "./is_trivially_copy_assignable.hpp"  // is_trivially_copy_assignable
#include "./is_nothrow_copy_assignable.hpp"    // is_nothrow_copy_assignable
// move-assignable
#include "./is_move_assignable.hpp"            // is_move_assignable
#include "./is_trivially_move_assignable.hpp"  // is_trivially_move_assignable
#include "./is_nothrow_move_assignable.hpp"    // is_nothrow_move_assignable
// destructible
#include "./is_destructible.hpp"            // is_destructible
#include "./is_trivially_destructible.hpp"  // is_trivially_destructible
#include "./is_nothrow_destructible.hpp"    // is_nothrow_destructible
#include "./is_same.hpp"                    // is_same
#include "./is_base_of.hpp"                 // is_base_of
#include "./is_convertible.hpp"             // is_convertible
#include "./underlying_type.hpp"            // underlying_type
#include "./alignment_of.hpp"               // alignment_of
#include "./rank.hpp"                       // rank
#include "./extent.hpp"                     // extent
#include "./decay.hpp"                      // decay
#include "./common_type.hpp"                // common_type
#include "./conjunction.hpp"                // conjunction
#include "./disjunction.hpp"                // disjunction
#include "./negation.hpp"                   // negation
// - swappable --------------------------------------------------------------
#include "./is_swappable.hpp"               // is_swappable
#include "./is_swappable_with.hpp"          // is_swappable_with
#include "./is_nothrow_swappable.hpp"       // is_nothrow_swappable
#include "./is_nothrow_swappable_with.hpp"  // is_nothrow_swappable_with
// - invocable --------------------------------------------------------------
#include "./invoke_result.hpp"           // invoke_result
#include "./is_invocable.hpp"            // is_invocable
#include "./is_invocable_r.hpp"          // is_invocable_r
#include "./is_nothrow_invocable.hpp"    // is_nothrow_invocable
#include "./is_nothrow_invocable_r.hpp"  // is_nothrow_invocable_r
#include "./result_of.hpp"               // result_of
// - conversion -------------------------------------------------------------
#include "./is_nothrow_convertible.hpp"  // is_nothrow_convertible
// - common reference -------------------------------------------------------
#include "./basic_common_reference.hpp"  // basic_common_reference
#include "./common_reference.hpp"        // common_reference
// - layout and interconvertibility -----------------------------------------
#include "./is_layout_compatible.hpp"     // is_layout_compatible
#include "./is_corresponding_member.hpp"  // is_corresponding_member
#include "./is_pointer_interconvertible_base_of.hpp"  // is_pointer_interconvertible_base_of
#include "./is_pointer_interconvertible_with_class.hpp"  // is_pointer_interconvertible_with_class
// - reference binding ------------------------------------------------------
#include "./reference_constructs_from_temporary.hpp"  // reference_constructs_from_temporary
#include "./reference_converts_from_temporary.hpp"  // reference_converts_from_temporary
// - storage (both deprecated in C++23; surfaced for existing callers) -------
#include "./aligned_storage.hpp"  // aligned_storage
#include "./aligned_union.hpp"    // aligned_union

#endif  // floor, for now


#endif  // RE_STD_TYPE_TRAITS_HPP
