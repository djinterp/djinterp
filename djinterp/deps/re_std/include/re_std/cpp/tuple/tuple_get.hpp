/*******************************************************************************
* re_std [tuple]                                                   tuple_get.hpp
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
*   TYPE-BASED (C++11+, std's from C++14):
*     get<T>(tup)      -> reference to the (unique) element of type T.
*   Ill-formed if T appears zero times or more than once in the
*   tuple's element types: the element's number is deduced, and then
*   cannot be.
*
*   PORTABILITY:
*   Requires C++11+ (tuple itself requires C++11+).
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
* path:      /include/re_std/cpp/tuple/tuple_get.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GET BY INDEX
    ------------
2.  GET BY TYPE
    -----------
3.  WHAT HAS A SIZE AND A GET OF ITS OWN
    ------------------------------------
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
#include "./tuple_storage.hpp"                   // internal::tuple_access
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../utility/forward.hpp"                // forward
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence


namespace re_std
{


//==============================================================================
// 1.  GET BY INDEX
//==============================================================================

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
    return internal::tuple_access::element<I>(_t);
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
    return internal::tuple_access::element<I>(_t);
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
               internal::tuple_access::element<I>(_t));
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
               internal::tuple_access::element<I>(_t));
}


//==============================================================================
// 2.  GET BY TYPE
//==============================================================================
// std has it from C++14. The element's number is deduced from the numbered
// types that tuple_element.hpp has. Where no element is a T, or more than one
// is, there is none, and so no get.

namespace internal
{

    /**
     * @brief Declared only, for decltype: the number under which a list has a
     *        type once.
     *
     * @return the number, as a type.
     */
    template<typename    Type,
             std::size_t At>
    integral_constant<std::size_t, At>
    tuple_number_of(
        const tuple_numbered<At, Type>*
    );

    // tuple_number
    //   type: that number, for the elements of a tuple.
    template<typename    Type,
             typename... Types>
    using tuple_number = decltype(internal::tuple_number_of<Type>(
        static_cast<
            const tuple_numbers<make_index_sequence<sizeof...(Types)>,
                                Types...>*>(nullptr)));

}  // internal

/**
 * @brief Returns the element of tuple whose type is T.
 *
 * @param[in,out] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return a reference to that element.
 */
template<typename    T,
         typename... Types,
         std::size_t At = internal::tuple_number<T, Types...>::value>
RE_STD_CONSTEXPR
T&
get(
    tuple<Types...>& _t
) RE_STD_NOEXCEPT
{
    return internal::tuple_access::element<At>(_t);
}

/**
 * @brief Returns the element of a const tuple whose type is T.
 *
 * @param[in] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return a const reference to that element.
 */
template<typename    T,
         typename... Types,
         std::size_t At = internal::tuple_number<T, Types...>::value>
RE_STD_CONSTEXPR
const T&
get(
    const tuple<Types...>& _t
) RE_STD_NOEXCEPT
{
    return internal::tuple_access::element<At>(_t);
}

/**
 * @brief Returns the element of an rvalue tuple whose type is T.
 *
 * @param[in] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return an rvalue reference to that element.
 */
template<typename    T,
         typename... Types,
         std::size_t At = internal::tuple_number<T, Types...>::value>
RE_STD_CONSTEXPR
T&&
get(
    tuple<Types...>&& _t
) RE_STD_NOEXCEPT
{
    return static_cast<T&&>(internal::tuple_access::element<At>(_t));
}

/**
 * @brief Returns the element of a const rvalue tuple whose type is T.
 *
 * @param[in] _t  the tuple.
 * @pre    T appears exactly once among the element types, checked at compile
 *         time.
 * @return a const rvalue reference to that element.
 */
template<typename    T,
         typename... Types,
         std::size_t At = internal::tuple_number<T, Types...>::value>
RE_STD_CONSTEXPR
const T&&
get(
    const tuple<Types...>&& _t
) RE_STD_NOEXCEPT
{
    return static_cast<const T&&>(internal::tuple_access::element<At>(_t));
}


//==============================================================================
// 3.  WHAT HAS A SIZE AND A GET OF ITS OWN
//==============================================================================

namespace internal
{

    // is_tuple
    //   trait: whether a Type is a tuple, whose parts are known already.
    template<typename Type>
    struct is_tuple
    {
        // value
        //   constant: whether it is.
        static const bool value = false;
    };

    template<typename... Types>
    struct is_tuple<tuple<Types...> >
    {
        // value
        //   constant: it is.
        static const bool value = true;
    };

    // tuple_parts_by_get
    //   trait: the parts of a Type that has tuple_size, tuple_element and a get
    // which argument-dependent lookup finds.
    template<typename Type,
             typename Indices = make_index_sequence<tuple_size<Type>::value> >
    struct tuple_parts_by_get;

    template<typename       Type,
             std::size_t... Numbers>
    struct tuple_parts_by_get<Type, index_sequence<Numbers...> >
    {
        // value, types, size
        //   constant, type: it has parts, of these types.
        static const bool value = true;

        typedef tuple_types<typename tuple_element<Numbers, Type>::type...>
            types;

        static const std::size_t size = sizeof...(Numbers);

        /**
         * @brief Gives one of them.
         *
         * @param[in,out] _like  the object, forwarded.
         * @return the part, as its get gives it.
         */
        template<std::size_t At,
                 typename    Like>
        static RE_STD_CONSTEXPR
        auto
        part(
            Like&& _like
        ) -> decltype(get<At>(re_std::forward<Like>(_like)))
        {
            return get<At>(re_std::forward<Like>(_like));
        }
    };

    // tuple_pieces<Type, a size and nothing here for it>
    //   trait: those.
    template<typename Type>
    struct tuple_pieces
    <
        Type,
        typename enable_if<
            ( (!tuple_like<Type>::value)  &&
              (!is_tuple<Type>::value)    &&
              (tuple_size<Type>::value + 1 > 0) )>::type
    >
        : tuple_parts_by_get<Type>
    {};

}  // internal

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_GET_HPP
