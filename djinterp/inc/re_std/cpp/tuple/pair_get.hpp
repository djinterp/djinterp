/*******************************************************************************
* djinterp [re_std]                                                 pair_get.hpp
*
* pair get<> overloads:
*   Index-based and type-based element access for re_std::pair, mirroring
* the tuple_get surface. With this header in scope, pair fully
* participates in the tuple protocol — structured bindings work
* (auto [a, b] = somepair), apply/make_from_tuple accept pair, and
* generic algorithms written against tuple_size/tuple_element/get can
* consume pair transparently.
*
*   INDEX-BASED (C++11+):
*     get<0>(p)        -> reference to p.first
*     get<1>(p)        -> reference to p.second
*   Returns the appropriate reference category (T1&, const T1&, T1&&,
*   const T1&&) for the pair's value category.
*
*   TYPE-BASED (C++14+):
*     get<T>(p)        -> reference to the (unique) element of type T.
*   Ill-formed when T1 == T2 (the element is not unique) — caught by
*   enable_if on is_same<T1, T2>::value == false.
*
*   PORTABILITY:
*   Requires C++11+ for index-based form (pair itself is C++98+ but
* the rvalue-reference categories are C++11+); the type-based form
* additionally requires C++14+ alias-template machinery. On C++98/03
* this header expands to nothing — pair is still usable directly via
* its .first / .second members.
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
* path:      /inc/re_std/cpp/tuple/pair_get.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GET BY INDEX
    ------------
2.  GET BY TYPE  (C++14+)
    ---------------------
*/

#ifndef RE_STD_TUPLE_PAIR_GET_HPP
#define RE_STD_TUPLE_PAIR_GET_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


// gate: rvalue-ref forms below need C++11+. The whole header guards
// on rvalue-refs; pair pre-existed in C++98 but the get<I>(p&&) forms
// returning T&& are inherently C++11+.
#if RE_STD_LANG_HAS_RVALUE_REFERENCES

// std
#include <cstddef>  // size_t
// re_std
#include "../utility/pair.hpp"           // pair
#include "../type_traits/enable_if.hpp"  // enable_if
#include "../type_traits/is_same.hpp"    // is_same

namespace re_std
{


//==============================================================================
// 1.  GET BY INDEX
//==============================================================================
// the index-based form uses ordinary function overloading on the
// non-type template parameter via tag-dispatch through internal
// helpers. The dispatch picks first vs. second based on I.

namespace internal
{

    // pair_get_helper
    //   trait: tag-dispatched accessor for pair. Specialised on
    // I in {0, 1}; out-of-range I has no specialisation and is
    // SFINAE-rejected at the call site.
    template<std::size_t I>
    struct pair_get_helper;

    // pair_get_helper<0>
    //   struct: reaches a pair's first.
    template<>
    struct pair_get_helper<0>
    {
        /**
         * @brief Returns a pair's first.
         *
         * @param[in,out] _p  the pair.
         * @return a reference to _p.first.
         */
        template<typename T1,
                 typename T2>
        static RE_STD_CONSTEXPR
        T1& lref(
            pair<T1, T2>& _p
        ) RE_STD_NOEXCEPT
        {
            return _p.first;
        }

        /**
         * @brief Returns a const pair's first.
         *
         * @param[in] _p  the pair.
         * @return a const reference to _p.first.
         */
        template<typename T1,
                 typename T2>
        static RE_STD_CONSTEXPR
        const T1& clref(
            const pair<T1, T2>& _p
        ) RE_STD_NOEXCEPT
        {
            return _p.first;
        }
    };

    // pair_get_helper<1>
    //   struct: reaches a pair's second.
    template<>
    struct pair_get_helper<1>
    {
        /**
         * @brief Returns a pair's second.
         *
         * @param[in,out] _p  the pair.
         * @return a reference to _p.second.
         */
        template<typename T1,
                 typename T2>
        static RE_STD_CONSTEXPR
        T2& lref(
            pair<T1, T2>& _p
        ) RE_STD_NOEXCEPT
        {
            return _p.second;
        }

        /**
         * @brief Returns a const pair's second.
         *
         * @param[in] _p  the pair.
         * @return a const reference to _p.second.
         */
        template<typename T1,
                 typename T2>
        static RE_STD_CONSTEXPR
        const T2& clref(
            const pair<T1, T2>& _p
        ) RE_STD_NOEXCEPT
        {
            return _p.second;
        }
    };

    // pair_element_for_index
    //   trait: element type at index I (0 or 1). Mirrors the
    // tuple_element<I, pair<T1,T2>> specialisation in
    // pair_tuple_element.hpp but is a small internal trait to avoid
    // a hard #include dependency on tuple_element here (get can be
    // used independently of tuple_element).
    template<std::size_t I,
             typename T1,
             typename T2>
    struct pair_element_for_index;

    // pair_element_for_index<0, T1, T2>
    //   trait: element 0 of a pair: T1.
    template<typename T1,
             typename T2>
    struct pair_element_for_index<0, T1, T2>
    {
        // type
        //   type: T1.
        typedef T1 type;
    };

    // pair_element_for_index<1, T1, T2>
    //   trait: element 1 of a pair: T2.
    template<typename T1,
             typename T2>
    struct pair_element_for_index<1, T1, T2>
    {
        // type
        //   type: T2.
        typedef T2 type;
    };

}  // internal

/**
 * @brief Returns element I of pair: first for 0, second for 1.
 *
 * @param[in,out] _p  the pair.
 * @return a reference to element I.
 */
template<std::size_t I,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename internal::pair_element_for_index<I, T1, T2>::type&
get(
    pair<T1, T2>& _p
) RE_STD_NOEXCEPT
{
    return internal::pair_get_helper<I>::lref(_p);
}

/**
 * @brief Returns element I of a const pair: first for 0, second for 1.
 *
 * @param[in] _p  the pair.
 * @return a const reference to element I.
 */
template<std::size_t I,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
const typename internal::pair_element_for_index<I, T1, T2>::type&
get(
    const pair<T1, T2>& _p
) RE_STD_NOEXCEPT
{
    return internal::pair_get_helper<I>::clref(_p);
}

/**
 * @brief Returns element I of an rvalue pair: first for 0, second for 1.
 *
 * @param[in] _p  the pair.
 * @return an rvalue reference to element I.
 */
template<std::size_t I,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename internal::pair_element_for_index<I, T1, T2>::type&&
get(
    pair<T1, T2>&& _p
) RE_STD_NOEXCEPT
{
    typedef typename internal::pair_element_for_index<
        I, T1, T2>::type element_type;

    return static_cast<element_type&&>(internal::pair_get_helper<I>::lref(_p));
}

/**
 * @brief Returns element I of a const rvalue pair: first for 0, second for 1.
 *
 * @param[in] _p  the pair.
 * @return a const rvalue reference to element I.
 */
template<std::size_t I,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
const typename internal::pair_element_for_index<I, T1, T2>::type&&
get(
    const pair<T1, T2>&& _p
) RE_STD_NOEXCEPT
{
    typedef typename internal::pair_element_for_index<
        I, T1, T2>::type element_type;

    return static_cast<const element_type&&>(
               internal::pair_get_helper<I>::clref(_p));
}


//==============================================================================
// 2.  GET BY TYPE  (C++14+)
//==============================================================================
// SFINAE-rejected when T1 == T2 (the requested type is not unique).
// For each value category, two overloads dispatch on which member
// matches T.

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

/**
 * @brief Returns the member of pair whose type is T, where T is T1.
 *
 * @param[in,out] _p  the pair.
 * @return a reference to first.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T1>::value && !is_same<T1, T2>::value,
    T&
>::type
get(
    pair<T1, T2>& _p
) RE_STD_NOEXCEPT
{
    return _p.first;
}

/**
 * @brief Returns the member of pair whose type is T, where T is T2.
 *
 * @param[in,out] _p  the pair.
 * @return a reference to second.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T2>::value && !is_same<T1, T2>::value,
    T&
>::type
get(
    pair<T1, T2>& _p
) RE_STD_NOEXCEPT
{
    return _p.second;
}

/**
 * @brief Returns the member of a const pair whose type is T, where T is T1.
 *
 * @param[in] _p  the pair.
 * @return a const reference to first.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T1>::value && !is_same<T1, T2>::value,
    const T&
>::type
get(
    const pair<T1, T2>& _p
) RE_STD_NOEXCEPT
{
    return _p.first;
}

/**
 * @brief Returns the member of a const pair whose type is T, where T is T2.
 *
 * @param[in] _p  the pair.
 * @return a const reference to second.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T2>::value && !is_same<T1, T2>::value,
    const T&
>::type
get(
    const pair<T1, T2>& _p
) RE_STD_NOEXCEPT
{
    return _p.second;
}

/**
 * @brief Returns the member of an rvalue pair whose type is T, where T is T1.
 *
 * @param[in] _p  the pair.
 * @return an rvalue reference to first.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T1>::value && !is_same<T1, T2>::value,
    T&&
>::type
get(
    pair<T1, T2>&& _p
) RE_STD_NOEXCEPT
{
    return static_cast<T&&>(_p.first);
}

/**
 * @brief Returns the member of an rvalue pair whose type is T, where T is T2.
 *
 * @param[in] _p  the pair.
 * @return an rvalue reference to second.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T2>::value && !is_same<T1, T2>::value,
    T&&
>::type
get(
    pair<T1, T2>&& _p
) RE_STD_NOEXCEPT
{
    return static_cast<T&&>(_p.second);
}

/**
 * @brief Returns the member of a const rvalue pair whose type is T, where T is
 *        T1.
 *
 * @param[in] _p  the pair.
 * @return a const rvalue reference to first.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T1>::value && !is_same<T1, T2>::value,
    const T&&
>::type
get(
    const pair<T1, T2>&& _p
) RE_STD_NOEXCEPT
{
    return static_cast<const T&&>(_p.first);
}

/**
 * @brief Returns the member of a const rvalue pair whose type is T, where T is
 *        T2.
 *
 * @param[in] _p  the pair.
 * @return a const rvalue reference to second.
 */
template<typename T,
         typename T1,
         typename T2>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<T, T2>::value && !is_same<T1, T2>::value,
    const T&&
>::type
get(
    const pair<T1, T2>&& _p
) RE_STD_NOEXCEPT
{
    return static_cast<const T&&>(_p.second);
}

#endif  // RE_STD_LANG_IS_CPP14_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_TUPLE_PAIR_GET_HPP
