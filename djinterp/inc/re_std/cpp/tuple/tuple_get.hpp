/*******************************************************************************
* djinterp [re_std]                                                tuple_get.hpp
*
* tuple get<> overloads:
*   Index-based and type-based element access for re_std::tuple.
*
*   INDEX-BASED (C++11+):
*     get<0>(tup)      -> reference to the first element.
*     get<I>(tup)      -> reference to the I-th element.
*   Returns the appropriate reference category for the tuple's value
*   category (tup&, const tup&, tup&&, const tup&&).
*
*   TYPE-BASED (C++14+):
*     get<T>(tup)      -> reference to the (unique) element of type T.
*   Ill-formed if T appears zero times or more than once in the
*   tuple's element types. Detection is via SFINAE on a count-of-T
*   metafunction.
*
*   PORTABILITY:
*   Requires C++11+ (tuple itself requires C++11+). The type-based
* form additionally requires C++14+ alias-template machinery for
* sane SFINAE expression on the count.
*
* HOW TO USE
* ----------
*   Include this header for re_std::get, part of re_std's <tuple>.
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
* path:      /inc/re_std/cpp/tuple/tuple_get.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GET BY INDEX
    ------------
2.  GET BY TYPE  (C++14+)
    ---------------------
*/

#ifndef RE_STD_TUPLE_GET_HPP
#define RE_STD_TUPLE_GET_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: requires variadic templates + rvalue refs (same as tuple)
#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t
// re_std
#include "./tuple.hpp"                           // tuple
#include "./tuple_element.hpp"                   // tuple_element
#include "./tuple_size.hpp"                      // tuple_size
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_same.hpp"            // is_same
#include "../type_traits/enable_if.hpp"          // enable_if


namespace re_std
{


//==============================================================================
// 1.  GET BY INDEX
//==============================================================================

namespace internal
{

    // tuple_get_impl
    //   trait: recursively descends through the tail of a tuple to
    // locate the I-th element. The base case (I == 0) returns the
    // current head.

    // tuple_get_impl
    //   struct: reaches element I, one tail at a time.
    template<std::size_t I>
    struct tuple_get_impl
    {
        /**
         * @brief Returns element I of a tuple, one tail at a time.
         *
         * @param[in,out] _t  the tuple.
         * @return a reference to element I.
         */
        template<typename Head,
                 typename... Tail>
        static RE_STD_CONSTEXPR
        typename tuple_element<I, tuple<Head, Tail...> >::type& get_lref(
            tuple<Head, Tail...>& _t
        ) RE_STD_NOEXCEPT
        {
            return tuple_get_impl<I - 1>::get_lref(_t.tail_ref());
        }

        /**
         * @brief Returns element I of a const tuple, one tail at a time.
         *
         * @param[in] _t  the tuple.
         * @return a const reference to element I.
         */
        template<typename Head,
                 typename... Tail>
        static RE_STD_CONSTEXPR
        const typename tuple_element<I, tuple<Head, Tail...> >::type& get_clref(
            const tuple<Head, Tail...>& _t
        ) RE_STD_NOEXCEPT
        {
            return tuple_get_impl<I - 1>::get_clref(_t.tail_ref());
        }
    };

    // tuple_get_impl<0>
    //   struct: reaches element 0: the head.
    template<>
    struct tuple_get_impl<0>
    {
        /**
         * @brief Returns element 0 of a tuple: its head.
         *
         * @param[in,out] _t  the tuple.
         * @return a reference to the head.
         */
        template<typename Head,
                 typename... Tail>
        static RE_STD_CONSTEXPR
        Head& get_lref(
            tuple<Head, Tail...>& _t
        ) RE_STD_NOEXCEPT
        {
            return _t.head_ref();
        }

        /**
         * @brief Returns element 0 of a const tuple: its head.
         *
         * @param[in] _t  the tuple.
         * @return a const reference to the head.
         */
        template<typename Head,
                 typename... Tail>
        static RE_STD_CONSTEXPR
        const Head& get_clref(
            const tuple<Head, Tail...>& _t
        ) RE_STD_NOEXCEPT
        {
            return _t.head_ref();
        }
    };

}  // internal

/**
 * @brief Returns element I of tuple.
 *
 * @param[in,out] _t  the tuple.
 * @pre    I < the arity, checked at compile time.
 * @return a reference to element I.
 */
template<std::size_t I,
         typename... Types>
RE_STD_CONSTEXPR
typename tuple_element<I, tuple<Types...> >::type&
get(
    tuple<Types...>& _t
) RE_STD_NOEXCEPT
{
    return internal::tuple_get_impl<I>::get_lref(_t);
}

/**
 * @brief Returns element I of a const tuple.
 *
 * @param[in] _t  the tuple.
 * @pre    I < the arity, checked at compile time.
 * @return a const reference to element I.
 */
template<std::size_t I,
         typename... Types>
RE_STD_CONSTEXPR
const typename tuple_element<I, tuple<Types...> >::type&
get(
    const tuple<Types...>& _t
) RE_STD_NOEXCEPT
{
    return internal::tuple_get_impl<I>::get_clref(_t);
}

/**
 * @brief Returns element I of an rvalue tuple.
 *
 * @param[in] _t  the tuple.
 * @pre    I < the arity, checked at compile time.
 * @return an rvalue reference to element I.
 */
template<std::size_t I,
         typename... Types>
RE_STD_CONSTEXPR
typename tuple_element<I, tuple<Types...> >::type&&
get(
    tuple<Types...>&& _t
) RE_STD_NOEXCEPT
{
    typedef typename tuple_element<I, tuple<Types...> >::type element_type;

    return static_cast<element_type&&>(
               internal::tuple_get_impl<I>::get_lref(_t));
}

/**
 * @brief Returns element I of a const rvalue tuple.
 *
 * @param[in] _t  the tuple.
 * @pre    I < the arity, checked at compile time.
 * @return a const rvalue reference to element I.
 */
template<std::size_t I,
         typename... Types>
RE_STD_CONSTEXPR
const typename tuple_element<I, tuple<Types...> >::type&&
get(
    const tuple<Types...>&& _t
) RE_STD_NOEXCEPT
{
    typedef typename tuple_element<I, tuple<Types...> >::type element_type;

    return static_cast<const element_type&&>(
               internal::tuple_get_impl<I>::get_clref(_t));
}


//==============================================================================
// 2.  GET BY TYPE  (C++14+)
//==============================================================================
// locate the unique element whose type is T, then dispatch to the
// index-based get. Ambiguous (>1 match) or missing (0 matches) cases
// are SFINAE-rejected by enable_if on count == 1.

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

namespace internal
{

    // count_of
    //   trait: number of times T appears in Pack.
    template<typename T,
             typename... Pack>
    struct count_of;

    // count_of<T>
    //   trait: an empty pack holds T no times.
    template<typename T>
    struct count_of<T>
        : integral_constant<std::size_t, 0>
    {};

    // count_of<T, Head, Tail...>
    //   trait: the times T appears in Head and Tail....
    template<typename T,
             typename Head,
             typename... Tail>
    struct count_of<T, Head, Tail...>
        : integral_constant<std::size_t,
              ( is_same<T, Head>::value ? 1 : 0 ) +
              count_of<T, Tail...>::value>
    {};

    // first_index_of
    //   trait: zero-based index of the first occurrence of T in
    // Pack. Caller must ensure T appears.
    template<typename T,
             typename... Pack>
    struct first_index_of;

    // first_index_of<T, T, Tail...>
    //   trait: 0, where T is first.
    template<typename T,
             typename... Tail>
    struct first_index_of<T, T, Tail...>
        : integral_constant<std::size_t, 0>
    {};

    // first_index_of<T, Head, Tail...>
    //   trait: one more than the index of T in Tail..., where T is not first.
    // The two are apart because an expression would ask for that index in both
    // cases, and in an empty Tail... there is none.
    template<typename T,
             typename Head,
             typename... Tail>
    struct first_index_of<T, Head, Tail...>
        : integral_constant<std::size_t,
              1 + first_index_of<T, Tail...>::value>
    {};

}  // internal

/**
 * @brief Returns the element of tuple whose type is T.
 *
 * @param[in,out] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return a reference to that element.
 */
template<typename T,
         typename... Types>
RE_STD_CONSTEXPR
typename enable_if<
    internal::count_of<T, Types...>::value == 1,
    T&
>::type
get(
    tuple<Types...>& _t
) RE_STD_NOEXCEPT
{
    return get<internal::first_index_of<T, Types...>::value>(_t);
}

/**
 * @brief Returns the element of a const tuple whose type is T.
 *
 * @param[in] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return a const reference to that element.
 */
template<typename T,
         typename... Types>
RE_STD_CONSTEXPR
typename enable_if<
    internal::count_of<T, Types...>::value == 1,
    const T&
>::type
get(
    const tuple<Types...>& _t
) RE_STD_NOEXCEPT
{
    return get<internal::first_index_of<T, Types...>::value>(_t);
}

/**
 * @brief Returns the element of an rvalue tuple whose type is T.
 *
 * @param[in] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return an rvalue reference to that element.
 */
template<typename T,
         typename... Types>
RE_STD_CONSTEXPR
typename enable_if<
    internal::count_of<T, Types...>::value == 1,
    T&&
>::type
get(
    tuple<Types...>&& _t
) RE_STD_NOEXCEPT
{
    return get<internal::first_index_of<T, Types...>::value>(
        static_cast<tuple<Types...>&&>(_t));
}

/**
 * @brief Returns the element of a const rvalue tuple whose type is T.
 *
 * @param[in] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return a const rvalue reference to that element.
 */
template<typename T,
         typename... Types>
RE_STD_CONSTEXPR
typename enable_if<
    internal::count_of<T, Types...>::value == 1,
    const T&&
>::type
get(
    const tuple<Types...>&& _t
) RE_STD_NOEXCEPT
{
    return get<internal::first_index_of<T, Types...>::value>(
        static_cast<const tuple<Types...>&&>(_t));
}

#endif  // RE_STD_LANG_IS_CPP14_OR_HIGHER

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_GET_HPP
