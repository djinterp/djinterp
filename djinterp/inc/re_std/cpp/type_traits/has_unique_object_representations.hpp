/*******************************************************************************
* djinterp [re_std]                        has_unique_object_representations.hpp
*
* has_unique_object_representations trait header:
*   has_unique_object_representations<T>::value is true iff T is trivially
* copyable AND any two objects with the same value have the same object
* representation - no padding bytes, no redundant encodings.
*
*   THE PRACTICAL MEANING IS: MAY I HASH THIS BY ITS BYTES? If the answer
* is true, hashing the object representation is sound. If it is false -
* because of padding, or because the type is a float with a negative zero
* - then two equal values can hash differently, which breaks every
* hash-based container quietly and non-reproducibly.
*
*   BACK-PORT: std added this in C++17; re_std surfaces it from C++11 -
* a six-year lead.
*
*   PORTABILITY:
*   C++11 baseline. The _v spelling is C++14+, as elsewhere.
*
* HOW TO USE
* ----------
*   Include this header for re_std::has_unique_object_representations and
* re_std::has_unique_object_representations_v, part of re_std's <type_traits>.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/type_traits/has_unique_object_representations.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS  (intrinsic detection)
    -------------------------------------------------------------------
1.  HAS_UNIQUE_OBJECT_REPRESENTATIONS
    ---------------------------------
2.  HAS_UNIQUE_OBJECT_REPRESENTATIONS_V (C++14+ variable)
    -----------------------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_HAS_UNIQUE_OBJECT_REPRESENTATIONS_HPP
#define RE_STD_TYPE_TRAITS_HAS_UNIQUE_OBJECT_REPRESENTATIONS_HPP 1

// re_std
#include "../../config.hpp"          // RE_STD_* configuration
#include "./false_type.hpp"          // false_type
#include "./integral_constant.hpp"   // integral_constant
#include "./remove_all_extents.hpp"  // remove_all_extents
#include "./remove_cv.hpp"           // remove_cv


//==============================================================================
// 0.  RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS  (intrinsic detection)
//==============================================================================

#ifndef RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS
    #if defined(__has_builtin)
        #if __has_builtin(__has_unique_object_representations)
            #define RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS  1
        #else
            #define RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS  0
        #endif
    #elif ( defined(RE_STD_COMPILER_GCC)    ||                                 \
            defined(RE_STD_COMPILER_CLANG)  ||                                 \
            defined(RE_STD_COMPILER_MSVC)   ||                                 \
            defined(RE_STD_COMPILER_INTEL) )
        #define RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS      1
    #else
        #define RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS      0
    #endif
#endif  // RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS

namespace re_std
{


//==============================================================================
// 1.  HAS_UNIQUE_OBJECT_REPRESENTATIONS
//==============================================================================

#if RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS

// has_unique_object_representations
//   trait: intrinsic-backed - every distinct value has exactly one object
// representation; of an array, its innermost element answers.
template<typename Type>
struct has_unique_object_representations
    : integral_constant<bool,
          __has_unique_object_representations(
              typename remove_cv<
                  typename remove_all_extents<Type>::type>::type)>
{};

#else

// has_unique_object_representations
//   trait: degraded fallback (always false) when the intrinsic is absent.
// False is emphatically the safe direction: a wrong true would authorise
// byte-wise hashing of a type with padding, producing different hashes
// for equal values - a bug that appears only under specific padding
// contents and is close to unreproducible.
template<typename Type>
struct has_unique_object_representations : false_type
{};

#endif  // RE_STD_HAS_HAS_UNIQUE_OBJECT_REPRESENTATIONS


//==============================================================================
// 2.  HAS_UNIQUE_OBJECT_REPRESENTATIONS_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Type>
RE_STD_CONSTEXPR bool has_unique_object_representations_v =
    has_unique_object_representations<Type>::value;

#endif

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_HAS_UNIQUE_OBJECT_REPRESENTATIONS_HPP
