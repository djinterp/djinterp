/*******************************************************************************
* djinterp [re_std]                                               concatable.hpp
*
* What ranges have to share to be given as one:
*   A type that what each gives becomes, for its elements, for those that are
* moved from and for its values: asked by join_with_view and by concat_view.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <ranges> instead.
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
* path:      /inc/re_std/cpp/ranges/concatable.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CONCATABLE_HPP
#define RE_STD_RANGES_CONCATABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"  // shares_reference
#include "../iterator/iter_move.hpp"       // ranges::iter_move
#include "../type_traits/common_reference.hpp"  // common_reference
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "./iterator_t.hpp"                // iterator_t
#include "./range_reference_t.hpp"         // range_reference_t
#include "./range_rvalue_reference_t.hpp"  // range_rvalue_reference_t
#include "./range_value_t.hpp"             // range_value_t


namespace re_std
{

namespace internal
{

    // concat_types
    //   trait: what the elements, the values, and the elements to be moved from
    // of some ranges are given as together: nothing, where they share none.
    template<typename    Void,
             typename... Ranges>
    struct concat_types
        : false_type
    {};

    // concat_types<void_t<...>, Ranges...>
    //   trait: has the three.
    template<typename... Ranges>
    struct concat_types<
        void_t<typename common_reference<
                   ranges::range_reference_t<Ranges>...>::type,
               typename common_type<
                   ranges::range_value_t<Ranges>...>::type,
               typename common_reference<
                   ranges::range_rvalue_reference_t<Ranges>...>::type>,
        Ranges...>
        : true_type
    {
        // reference, value_type, rvalue_reference
        //   type: that of an element, of a value, and of one to be moved from.
        typedef typename common_reference<
            ranges::range_reference_t<Ranges>...>::type reference;
        typedef typename common_type<
            ranges::range_value_t<Ranges>...>::type value_type;
        typedef typename common_reference<
            ranges::range_rvalue_reference_t<Ranges>...>::type
            rvalue_reference;
    };

    // concat_is_read
    //   trait: whether an iterator that gives such types is read as one.
    template<typename Types>
    struct concat_is_read
        : conjunction<
              shares_reference<typename Types::reference&&,
                               typename Types::value_type&>,
              shares_reference<typename Types::reference&&,
                               typename Types::rvalue_reference&&>,
              shares_reference<typename Types::rvalue_reference&&,
                               const typename Types::value_type&> >
    {};

    // are_concatable
    //   trait: whether some ranges are given as one.
    template<bool        HaveTypes,
             typename... Ranges>
    struct are_concatable
        : false_type
    {};

    // are_concatable<true, Ranges...>
    //   trait: asks whether what each gives becomes what they share.
    template<typename... Ranges>
    struct are_concatable<true, Ranges...>
        : conjunction<
              concat_is_read<concat_types<void, Ranges...> >,
              is_convertible<
                  ranges::range_reference_t<Ranges>,
                  typename concat_types<void, Ranges...>::reference>...,
              is_convertible<
                  ranges::range_rvalue_reference_t<Ranges>,
                  typename concat_types<void, Ranges...>::rvalue_reference>...>
    {};

    // is_concatable
    //   trait: the same, false where they share no types.
    template<typename... Ranges>
    struct is_concatable
        : are_concatable<concat_types<void, Ranges...>::value, Ranges...>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CONCATABLE_HPP
