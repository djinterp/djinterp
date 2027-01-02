/*******************************************************************************
* re_std [variant]                                               variant_get.hpp
*
* variant get<I>/get<T> header:
*   Type-safe access to a variant's active alternative. Throws
* bad_variant_access if the requested alternative is not active.
*
*   FORMS:
*     get<I>(v)   — by index (I < sizeof...(Types))
*     get<T>(v)   — by type (T must appear exactly once in Types)
*
*   Each form ships in 4 ref-qualified overloads:
*     T&        get<.>(variant<...>&)
*     T const&  get<.>(variant<...> const&)
*     T&&       get<.>(variant<...>&&)
*     T const&& get<.>(variant<...> const&&)
*
*   get<T> simply dispatches to get<I> where I is the index of T in
* the alternative list — same approach std uses.
*
* HOW TO USE
* ----------
*   Include this header for re_std::get and re_std::T, part of re_std's
* <variant>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/variant/variant_get.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GET<I> — BY INDEX
    -----------------
2.  GET<T> — BY TYPE (dispatches to get<I>)
    ---------------------------------------
*/

#ifndef RE_STD_VARIANT_GET_HPP
#define RE_STD_VARIANT_GET_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include <cstddef>                   // size_t
#include "./variant.hpp"             // variant, va_type_at, T, index_of
#include "./bad_variant_access.hpp"  // bad_variant_access


namespace re_std
{


//==============================================================================
// 1.  GET<I> — BY INDEX
//==============================================================================

/**
 * @brief Returns alternative I of variant, checking that it holds it.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in,out] _v  the variant.
 * @return a reference to alternative I; throws bad_variant_access when _v holds
 *         another.
 */
template<std::size_t I,
         typename... Types>
typename internal::va_type_at<I, Types...>::type&
get(
    variant<Types...>& _v
)
{
    if (_v.index() != I)
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_variant_access();
#endif
    }

    return _v.template _ref<I>();
}

/**
 * @brief Returns alternative I of a const variant, checking that it holds it.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in] _v  the variant.
 * @return a const reference to alternative I; throws bad_variant_access when _v
 *         holds another.
 */
template<std::size_t I,
         typename... Types>
typename internal::va_type_at<I, Types...>::type const&
get(
    variant<Types...> const& _v
)
{
    if (_v.index() != I)
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_variant_access();
#endif
    }

    return _v.template _ref<I>();
}

/**
 * @brief Returns alternative I of an rvalue variant, checking that it holds it.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in] _v  the variant.
 * @return an rvalue reference to alternative I; throws bad_variant_access when
 *         _v holds another.
 */
template<std::size_t I,
         typename... Types>
typename internal::va_type_at<I, Types...>::type&&
get(
    variant<Types...>&& _v
)
{
    typedef typename internal::va_type_at<I, Types...>::type T;
    if (_v.index() != I)
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_variant_access();
#endif
    }

    return static_cast<T&&>(_v.template _ref<I>());
}

/**
 * @brief Returns alternative I of a const rvalue variant, checking that it
 *        holds it.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in] _v  the variant.
 * @return a const rvalue reference to alternative I; throws bad_variant_access
 *         when _v holds another.
 */
template<std::size_t I,
         typename... Types>
typename internal::va_type_at<I, Types...>::type const&&
get(
    variant<Types...> const&& _v
)
{
    typedef typename internal::va_type_at<I, Types...>::type T;
    if (_v.index() != I)
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_variant_access();
#endif
    }

    return static_cast<T const&&>(_v.template _ref<I>());
}


//==============================================================================
// 2.  GET<T> — BY TYPE (dispatches to get<I>)
//==============================================================================

/**
 * @brief Returns the alternative T of variant, by its index; T must appear
 *        once.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in,out] _v  the variant.
 * @return a reference to the T; throws bad_variant_access when _v holds
 *         another.
 */
template<typename T,
         typename... Types>
T&
get(
    variant<Types...>& _v
)
{
    return get<internal::index_of<T, Types...>::value>(_v);
}

/**
 * @brief Returns the alternative T of a const variant, by its index; T must
 *        appear once.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in] _v  the variant.
 * @return a const reference to the T; throws bad_variant_access when _v holds
 *         another.
 */
template<typename T,
         typename... Types>
T const&
get(
    variant<Types...> const& _v
)
{
    return get<internal::index_of<T, Types...>::value>(_v);
}

/**
 * @brief Returns the alternative T of an rvalue variant, by its index; T must
 *        appear once.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in] _v  the variant.
 * @return an rvalue reference to the T; throws bad_variant_access when _v holds
 *         another.
 */
template<typename T,
         typename... Types>
T&&
get(
    variant<Types...>&& _v
)
{
    return get<internal::index_of<T, Types...>::value>(
        static_cast<variant<Types...>&&>(_v));
}

/**
 * @brief Returns the alternative T of a const rvalue variant, by its index; T
 *        must appear once.
 *
 * @warning With exceptions off, the access is undefined when the variant holds
 *          another alternative.
 *
 * @param[in] _v  the variant.
 * @return a const rvalue reference to the T; throws bad_variant_access when _v
 *         holds another.
 */
template<typename T,
         typename... Types>
T const&&
get(
    variant<Types...> const&& _v
)
{
    return get<internal::index_of<T, Types...>::value>(
        static_cast<variant<Types...> const&&>(_v));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_GET_HPP
