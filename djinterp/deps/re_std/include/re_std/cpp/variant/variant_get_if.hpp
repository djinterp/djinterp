/*******************************************************************************
* re_std [variant]                                            variant_get_if.hpp
*
* variant get_if<I>/get_if<T> header:
*   Non-throwing access: returns a pointer to the active alternative
* if the index/type matches, nullptr otherwise. Useful in code paths
* that prefer pointer-checks to exception-handling.
*
*     variant<int, string> v(42);
*     if (auto* p = get_if<int>(&v)) { ... use *p ... }
*
*   Two-overloads each (mutable / const). No rvalue overload — the
* standard intentionally doesn't provide one (you'd be left with a
* dangling pointer).
*
* HOW TO USE
* ----------
*   Include this header for re_std::get_if, part of re_std's <variant>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/variant/variant_get_if.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GET_IF<I> — BY INDEX
    --------------------
2.  GET_IF<T> — BY TYPE
    -------------------
*/

#ifndef RE_STD_VARIANT_GET_IF_HPP
#define RE_STD_VARIANT_GET_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include <cstddef>        // size_t
#include "./variant.hpp"  // variant, va_type_at, T, index_of


namespace re_std
{


//==============================================================================
// 1.  GET_IF<I> — BY INDEX
//==============================================================================

/**
 * @brief Returns a pointer to alternative I of *_v when it holds it.
 *
 * @param[in] _v  the variant, or null.
 * @return a pointer to alternative I; null when _v is null or holds another.
 */
template<std::size_t I,
         typename... Types>
typename internal::va_type_at<I, Types...>::type*
get_if(
    variant<Types...>* _v
) RE_STD_NOEXCEPT
{
    if (!_v || _v->index() != I)
    {
        return RE_STD_NULLPTR;
    }

    return &(_v->template _ref<I>());
}

/**
 * @brief Returns a const pointer to alternative I of *_v when it holds it.
 *
 * @param[in] _v  the variant, or null.
 * @return a const pointer to alternative I; null when _v is null or holds
 *         another.
 */
template<std::size_t I,
         typename... Types>
typename internal::va_type_at<I, Types...>::type const*
get_if(
    variant<Types...> const* _v
) RE_STD_NOEXCEPT
{
    if (!_v || _v->index() != I)
    {
        return RE_STD_NULLPTR;
    }

    return &(_v->template _ref<I>());
}


//==============================================================================
// 2.  GET_IF<T> — BY TYPE
//==============================================================================

/**
 * @brief Returns a pointer to the alternative T of *_v when it holds it; T must
 *        appear once.
 *
 * @param[in] _v  the variant, or null.
 * @return a pointer to the T; null when _v is null or holds another.
 */
template<typename T,
         typename... Types>
T*
get_if(
    variant<Types...>* _v
) RE_STD_NOEXCEPT
{
    return get_if<internal::index_of<T, Types...>::value>(_v);
}

/**
 * @brief Returns a const pointer to the alternative T of *_v when it holds it;
 *        T must appear once.
 *
 * @param[in] _v  the variant, or null.
 * @return a const pointer to the T; null when _v is null or holds another.
 */
template<typename T,
         typename... Types>
T const*
get_if(
    variant<Types...> const* _v
) RE_STD_NOEXCEPT
{
    return get_if<internal::index_of<T, Types...>::value>(_v);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_GET_IF_HPP
