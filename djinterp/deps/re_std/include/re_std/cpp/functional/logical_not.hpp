/*******************************************************************************
* re_std [functional]                                            logical_not.hpp
*
* logical_not class header:
* function object: logical negation (!).
*
* HOW TO USE
* ----------
*   Include this header for re_std::logical_not, part of re_std's <functional>.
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
* path:      /include/re_std/cpp/functional/logical_not.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_LOGICAL_NOT_HPP
#define RE_STD_FUNCTIONAL_LOGICAL_NOT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "../utility/forward.hpp"  // forward
#endif


namespace re_std
{

// logical_not
//   class: function object performing logical negation (!).
template<typename Type
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
                     = void
#endif
        >
struct logical_not
{
#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
    // argument_type
    //   type: the type of the argument (deprecated in C++17, removed in C++20
    // for std).
    typedef Type argument_type;

    // result_type
    //   type: the type of the result (deprecated in C++17, removed in C++20 for
    // std).
    typedef bool result_type;
#endif

    /**
     * @brief Returns !_x.
     *
     * @param[in] _x  the operand.
     * @return !_x.
     */
    RE_STD_CONSTEXPR
    bool operator()(
        const Type& _x
    ) const
    {
        return !_x;
    }
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// logical_not<void>
//   class: transparent specialization, from C++11 (std's is C++14;
// it needs only decltype and forwarding); deduces the operand type and
// forwards it through the operation.
template<>
struct logical_not<void>
{
    // is_transparent
    //   type: marks the object transparent: lookup may pass it arguments of any
    // types.
    typedef int is_transparent;

    /**
     * @brief Returns !_x for any operand type, forwarded: logical_not<void>
     *        (C++14).
     *
     * @param[in] _x  the operand, forwarded.
     * @return !_x, its type deduced.
     */
    template<typename T>
    RE_STD_CONSTEXPR
    auto operator()(
        T&& _x
    ) const -> decltype(!re_std::forward<T>(_x))
    {
        return !re_std::forward<T>(_x);
    }
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_FUNCTIONAL_LOGICAL_NOT_HPP
