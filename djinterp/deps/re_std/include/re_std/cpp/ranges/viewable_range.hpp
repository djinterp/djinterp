/*******************************************************************************
* re_std [ranges]                                             viewable_range.hpp
*
* viewable_range header:
*   Provides the C++20 viewable_range concept as a SFINAE trait.
* The C++20 definition is:
*
*       viewable_range<T> =
*           range<T> AND
*           ((view<remove_cvref<T>> AND constructible_from<remove_cvref<T>, T>)
*            OR (NOT view<remove_cvref<T>>
*                AND (is_lvalue_reference<T>
*                     OR (movable<remove_reference<T>>
*                         AND NOT is_initializer_list<remove_cvref<T>>))))
*
*   The disjunction captures "types that views::all knows how to
* turn into a view": already-a-view (pass through), lvalue range
* (ref_view), or movable non-initializer-list rvalue (owning_view).
*
*   SCOPE LIMITATION:
*   - movable is approximated with is_move_constructible (consistent
*     with the simplification already used in re_std::ranges::view).
*   - constructible_from is approximated with is_constructible.
*
*   PORTABILITY:
*   - C++11+; depends on range<R>, view<R>,
*     std::initializer_list (always available C++11+).
*   - viewable_range_v variable template on C++14+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::viewable_range and re_std::viewable_range_v,
* part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/viewable_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_INITIALIZER_LIST (INTERNAL)
    ------------------------------
2.  VIEWABLE_RANGE
    --------------
*/

#ifndef RE_STD_RANGES_VIEWABLE_RANGE_HPP
#define RE_STD_RANGES_VIEWABLE_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list

#include "../type_traits/type_traits.hpp"  // false_type, U, true_type,
                                           // remove_cv
#include "./range.hpp"                     // range
#include "./view.hpp"                      // view


namespace re_std
{
//==============================================================================
// 1.  IS_INITIALIZER_LIST (INTERNAL)
//==============================================================================

namespace internal
{

// is_initializer_list_raw
//   trait: false: T is not a std::initializer_list.
template<typename T>
struct is_initializer_list_raw : false_type
{};

// is_initializer_list_raw<std::initializer_list<U> >
//   trait: true: T is a std::initializer_list.
template<typename U>
struct is_initializer_list_raw<std::initializer_list<U> > : true_type
{};

// is_initializer_list
//   trait: true iff T (after cv-stripping) is a specialisation of
// std::initializer_list.
template<typename T>
struct is_initializer_list
    : is_initializer_list_raw<
          typename remove_cv<T>::type
      >
{};

}  // internal


//==============================================================================
// 2.  VIEWABLE_RANGE
//==============================================================================

namespace internal
{

    // viewable_range_compute
    //   trait: encodes the disjunction in a single value.
    template<typename T>
    struct viewable_range_compute
    {
    private:
        // cvref_stripped
        //   type: T without its reference and cv-qualifiers.
        typedef typename remove_cv<
                              typename remove_reference<T>::type
                          >::type                                cvref_stripped;

        // ref_stripped
        //   type: T without its reference.
        typedef typename remove_reference<T>::type ref_stripped;

    public:
        static const bool value =
            ( (range<T>::value) &&
              ( ( (view<cvref_stripped>::value) &&
                  (is_constructible<cvref_stripped, T>::value) ) ||
                ( (!view<cvref_stripped>::value) &&
                  ( (is_lvalue_reference<T>::value) ||
                    ( (is_move_constructible<ref_stripped>::value) &&
                      (!is_initializer_list<cvref_stripped>::value) ) ) ) ) );
    };
}  // internal
// viewable_range<T>
//   trait: true iff views::all(T) is well-formed.
template<typename T>
struct viewable_range
    : public integral_constant<
                 bool,
                 internal::viewable_range_compute<T>::value
             >
{};

#if RE_STD_LANG_IS_CPP14_OR_HIGHER
template<typename T>
RE_STD_CONSTEXPR bool viewable_range_v = viewable_range<T>::value;
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_VIEWABLE_RANGE_HPP
