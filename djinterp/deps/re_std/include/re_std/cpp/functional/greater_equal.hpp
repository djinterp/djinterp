/*******************************************************************************
* re_std [functional]                                          greater_equal.hpp
*
* greater_equal class header:
* function object: greater-or-equal test (>=).
*
* HOW TO USE
* ----------
*   Include this header for re_std::greater_equal, part of re_std's
* <functional>.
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
* path:      /include/re_std/cpp/functional/greater_equal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_GREATER_EQUAL_HPP
#define RE_STD_FUNCTIONAL_GREATER_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "../utility/forward.hpp"  // forward
#endif


namespace re_std
{

// greater_equal
//   class: function object performing greater-or-equal test (>=).
template<typename Type
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
                     = void
#endif
        >
struct greater_equal
{
#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
    // first_argument_type
    //   type: the type of the first argument (deprecated in C++17, removed in
    // C++20 for std).
    typedef Type first_argument_type;

    // second_argument_type
    //   type: the type of the second argument (deprecated in C++17, removed in
    // C++20 for std).
    typedef Type second_argument_type;

    // result_type
    //   type: the type of the result (deprecated in C++17, removed in C++20 for
    // std).
    typedef bool result_type;
#endif

    /**
     * @brief Returns _x >= _y.
     *
     * @param[in] _x  the left operand.
     * @param[in] _y  the right operand.
     * @return _x >= _y.
     */
    RE_STD_CONSTEXPR
    bool operator()(
        const Type& _x,
        const Type& _y
    ) const
    {
        return _x >= _y;
    }
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// greater_equal<void>
//   class: transparent specialization, from C++11 (std's is C++14;
// it needs only decltype and forwarding); deduces operand types and
// forwards them through the operation.
template<>
struct greater_equal<void>
{
    // is_transparent
    //   type: marks the object transparent: lookup may pass it arguments of any
    // types.
    typedef int is_transparent;

    /**
     * @brief Returns _x >= _y for any operand types, forwarded:
     *        greater_equal<void>, the transparent form (C++14).
     *
     * @param[in] _x  the left operand, forwarded.
     * @param[in] _y  the right operand, forwarded.
     * @return _x >= _y, its type deduced.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR
    auto operator()(
        T&& _x,
        U&& _y
    ) const -> decltype(re_std::forward<T>(_x) >= re_std::forward<U>(_y))
    {
        return re_std::forward<T>(_x) >= re_std::forward<U>(_y);
    }
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_FUNCTIONAL_GREATER_EQUAL_HPP
