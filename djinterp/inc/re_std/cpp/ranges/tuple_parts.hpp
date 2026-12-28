/*******************************************************************************
* djinterp [re_std]                                              tuple_parts.hpp
*
* The parts of a pair, a tuple, an array or a subrange:
*   Whether a type has an N-th part, of what type that is, and how it is got: by
* re_std's tuple_size, tuple_element and get, and by std's for what std has them
* of, as its own pair.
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
* path:      /inc/re_std/cpp/ranges/tuple_parts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_TUPLE_PARTS_HPP
#define RE_STD_RANGES_TUPLE_PARTS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
#include <utility>  // tuple_size, tuple_element
// re_std
#include "../tuple/pair_get.hpp"            // get
#include "../tuple/pair_tuple_element.hpp"  // tuple_element
#include "../tuple/pair_tuple_size.hpp"     // tuple_size
#include "../tuple/tuple_get.hpp"           // get
#include "../type_traits/type_traits.hpp"   // conditional, enable_if, is_...
#include "../utility/declval.hpp"           // declval
#include "../utility/forward.hpp"           // forward


namespace re_std
{

namespace internal
{

    // parts_by
    //   trait: whose tuple_size a type has: 1 re_std's, 2 only std's, 0 none.
    template<typename Type,
             typename = void>
    struct parts_by_std
        : integral_constant<int, 0>
    {};

    // parts_by_std<Type, void_t<...>>
    //   trait: 2, for std has one.
    template<typename Type>
    struct parts_by_std<Type, void_t<decltype(std::tuple_size<Type>::value)> >
        : integral_constant<int, 2>
    {};

    // parts_by
    //   trait: whose tuple_size a type has: 1 re_std's, 2 only std's, 0 none.
    template<typename Type,
             typename = void>
    struct parts_by
        : parts_by_std<Type>
    {};

    // parts_by<Type, void_t<...>>
    //   trait: 1, for re_std has one.
    template<typename Type>
    struct parts_by<Type, void_t<decltype(tuple_size<Type>::value)> >
        : integral_constant<int, 1>
    {};

    // part_count
    //   trait: how many parts a type has: none.
    template<typename Type,
             int      By = parts_by<Type>::value>
    struct part_count
        : integral_constant<std::size_t, 0>
    {};

    // part_count<Type, 1>
    //   trait: by re_std's tuple_size.
    template<typename Type>
    struct part_count<Type, 1>
        : integral_constant<std::size_t, tuple_size<Type>::value>
    {};

    // part_count<Type, 2>
    //   trait: by std's.
    template<typename Type>
    struct part_count<Type, 2>
        : integral_constant<std::size_t, std::tuple_size<Type>::value>
    {};

    // part_type
    //   trait: the type of the part at Index: by re_std's tuple_element.
    template<std::size_t Index,
             typename    Type,
             int         By = parts_by<Type>::value>
    struct part_type
        : tuple_element<Index, Type>
    {};

    // part_type<Index, Type, 2>
    //   trait: by std's.
    template<std::size_t Index,
             typename    Type>
    struct part_type<Index, Type, 2>
        : std::tuple_element<Index, Type>
    {};

    // has_part
    //   trait: whether a type has a part at Index that is got.
    template<typename    Type,
             std::size_t Index,
             typename    = void>
    struct has_part
        : false_type
    {};

    /**
     * @brief Gives the part of an object at Index, by the get that its type
     *        brings.
     *
     * @param[in] _tuple  the object, forwarded.
     * @return what get gives.
     */
    template<std::size_t Index,
             typename    Tuple>
    RE_STD_CONSTEXPR_INLINE
    decltype(get<Index>(re_std::declval<Tuple>()))
    part_of(
        Tuple&& _tuple
    )
    {
        return get<Index>(re_std::forward<Tuple>(_tuple));
    }

    // has_part<Type, Index, void_t<...>>
    //   trait: asks.
    template<typename    Type,
             std::size_t Index>
    struct has_part<
        Type,
        Index,
        void_t<typename enable_if<
                   (Index < part_count<Type>::value)>::type,
               decltype(internal::part_of<Index>(
                   re_std::declval<Type&>()))> >
        : is_convertible<
              decltype(internal::part_of<Index>(re_std::declval<Type&>())),
              const typename part_type<Index, Type>::type&>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_TUPLE_PARTS_HPP
