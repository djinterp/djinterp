/*******************************************************************************
* re_std [type_traits]                                           is_function.hpp
*
* is_function trait header:
*   Detects whether a type is a function type (NOT a function pointer,
* NOT a functor, NOT a lambda, NOT a member function). Used by `any`
* to exclude function pointers from the pointer SBO category.
*
*     is_function<void(int)>::value     -> true
*     is_function<int(int, double)>::value -> true
*     is_function<void(*)(int)>::value  -> false  (pointer to function)
*     is_function<void(&)(int)>::value  -> false  (reference to function)
*     is_function<int>::value           -> false
*     struct C {}; is_function<C>::value -> false
*
*   PORTABILITY:
*   - C++11+: two variadic-template partial specializations cover all
*     arities - R(Args...) and R(Args..., ...).
*   - C++98/03: explicit specializations for arities 0 through 10, each
*     with and without C-style ellipsis. Functions with more than 10
*     parameters are not detected on C++98/03. This is sufficient for
*     all current re_std consumers; extend as needed.
*
*   Note: this primary trait does NOT handle ref-qualified or cv-
* qualified function types (e.g. void() const, void() &). Those are
* unusual and only meaningful on member functions; a future is_function
* extension may add them.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_function and re_std::is_function_v, part
* of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_function.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_FUNCTION
    -----------
2.  IS_FUNCTION_V (C++14+ variable)
    -------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_FUNCTION_HPP
#define RE_STD_TYPE_TRAITS_IS_FUNCTION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./true_type.hpp"   // true_type
#include "./false_type.hpp"  // false_type


namespace re_std
{


//==============================================================================
// 1.  IS_FUNCTION
//==============================================================================

// is_function
//   trait: false (primary template).
template<typename Type>
struct is_function : false_type
{};

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// =============================================================================
// I-A. C++11+ variadic path
// =============================================================================

    // is_function<R(Args...)>
    //   trait: true for fixed-arity function types.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...)> : true_type
    {};

    // is_function<R(Args..., ...)>
    //   trait: true for ellipsis-variadic function types.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...)> : true_type
    {};

    // ---------------------------------------------------------------------
    // cv- and ref-qualified function types
    // ---------------------------------------------------------------------
    //   A cv- or ref-qualified function type IS a function type; these are the
    // types that appear as `F` when a pointer-to-member-function is
    // decomposed (`F Class::*`), so INVOKE's member-function bullets depend
    // on them.  Omitting these makes is_function false for every const member
    // function - and therefore makes re_std::invoke reject it.

    // is_function<R(Args...) &>
    //   trait: R(Args...) & is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) &> : true_type
    {};

    // is_function<R(Args..., ...) &>
    //   trait: R(Args..., ...) & is a function type, its C-variadic tail
    // included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) &> : true_type
    {};

    // is_function<R(Args...) &&>
    //   trait: R(Args...) && is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) &&> : true_type
    {};

    // is_function<R(Args..., ...) &&>
    //   trait: R(Args..., ...) && is a function type, its C-variadic tail
    // included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) &&> : true_type
    {};

    // is_function<R(Args...) const>
    //   trait: R(Args...) const is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const> : true_type
    {};

    // is_function<R(Args..., ...) const>
    //   trait: R(Args..., ...) const is a function type, its C-variadic tail
    // included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const> : true_type
    {};

    // is_function<R(Args...) const &>
    //   trait: R(Args...) const & is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const &> : true_type
    {};

    // is_function<R(Args..., ...) const &>
    //   trait: R(Args..., ...) const & is a function type, its C-variadic tail
    // included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const &> : true_type
    {};

    // is_function<R(Args...) const &&>
    //   trait: R(Args...) const && is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const &&> : true_type
    {};

    // is_function<R(Args..., ...) const &&>
    //   trait: R(Args..., ...) const && is a function type, its C-variadic tail
    // included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const &&> : true_type
    {};

    // is_function<R(Args...) volatile>
    //   trait: R(Args...) volatile is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) volatile> : true_type
    {};

    // is_function<R(Args..., ...) volatile>
    //   trait: R(Args..., ...) volatile is a function type, its C-variadic tail
    // included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) volatile> : true_type
    {};

    // is_function<R(Args...) volatile &>
    //   trait: R(Args...) volatile & is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) volatile &> : true_type
    {};

    // is_function<R(Args..., ...) volatile &>
    //   trait: R(Args..., ...) volatile & is a function type, its C-variadic
    // tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) volatile &> : true_type
    {};

    // is_function<R(Args...) volatile &&>
    //   trait: R(Args...) volatile && is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) volatile &&> : true_type
    {};

    // is_function<R(Args..., ...) volatile &&>
    //   trait: R(Args..., ...) volatile && is a function type, its C-variadic
    // tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) volatile &&> : true_type
    {};

    // is_function<R(Args...) const volatile>
    //   trait: R(Args...) const volatile is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const volatile> : true_type
    {};

    // is_function<R(Args..., ...) const volatile>
    //   trait: R(Args..., ...) const volatile is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const volatile> : true_type
    {};

    // is_function<R(Args...) const volatile &>
    //   trait: R(Args...) const volatile & is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const volatile &> : true_type
    {};

    // is_function<R(Args..., ...) const volatile &>
    //   trait: R(Args..., ...) const volatile & is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const volatile &> : true_type
    {};

    // is_function<R(Args...) const volatile &&>
    //   trait: R(Args...) const volatile && is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const volatile &&> : true_type
    {};

    // is_function<R(Args..., ...) const volatile &&>
    //   trait: R(Args..., ...) const volatile && is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const volatile &&> : true_type
    {};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // noexcept became part of the type system in C++17, doubling the set.

    // is_function<R(Args...) noexcept>
    //   trait: R(Args...) noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) noexcept> : true_type
    {};

    // is_function<R(Args..., ...) noexcept>
    //   trait: R(Args..., ...) noexcept is a function type, its C-variadic tail
    // included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) noexcept> : true_type
    {};

    // is_function<R(Args...) & noexcept>
    //   trait: R(Args...) & noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) & noexcept> : true_type
    {};

    // is_function<R(Args..., ...) & noexcept>
    //   trait: R(Args..., ...) & noexcept is a function type, its C-variadic
    // tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) & noexcept> : true_type
    {};

    // is_function<R(Args...) && noexcept>
    //   trait: R(Args...) && noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) && noexcept> : true_type
    {};

    // is_function<R(Args..., ...) && noexcept>
    //   trait: R(Args..., ...) && noexcept is a function type, its C-variadic
    // tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) && noexcept> : true_type
    {};

    // is_function<R(Args...) const noexcept>
    //   trait: R(Args...) const noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const noexcept> : true_type
    {};

    // is_function<R(Args..., ...) const noexcept>
    //   trait: R(Args..., ...) const noexcept is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const noexcept> : true_type
    {};

    // is_function<R(Args...) const & noexcept>
    //   trait: R(Args...) const & noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const & noexcept> : true_type
    {};

    // is_function<R(Args..., ...) const & noexcept>
    //   trait: R(Args..., ...) const & noexcept is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const & noexcept> : true_type
    {};

    // is_function<R(Args...) const && noexcept>
    //   trait: R(Args...) const && noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const && noexcept> : true_type
    {};

    // is_function<R(Args..., ...) const && noexcept>
    //   trait: R(Args..., ...) const && noexcept is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const && noexcept> : true_type
    {};

    // is_function<R(Args...) volatile noexcept>
    //   trait: R(Args...) volatile noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) volatile noexcept> : true_type
    {};

    // is_function<R(Args..., ...) volatile noexcept>
    //   trait: R(Args..., ...) volatile noexcept is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) volatile noexcept> : true_type
    {};

    // is_function<R(Args...) volatile & noexcept>
    //   trait: R(Args...) volatile & noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) volatile & noexcept> : true_type
    {};

    // is_function<R(Args..., ...) volatile & noexcept>
    //   trait: R(Args..., ...) volatile & noexcept is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) volatile & noexcept> : true_type
    {};

    // is_function<R(Args...) volatile && noexcept>
    //   trait: R(Args...) volatile && noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) volatile && noexcept> : true_type
    {};

    // is_function<R(Args..., ...) volatile && noexcept>
    //   trait: R(Args..., ...) volatile && noexcept is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) volatile && noexcept> : true_type
    {};

    // is_function<R(Args...) const volatile noexcept>
    //   trait: R(Args...) const volatile noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const volatile noexcept> : true_type
    {};

    // is_function<R(Args..., ...) const volatile noexcept>
    //   trait: R(Args..., ...) const volatile noexcept is a function type, its
    // C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const volatile noexcept> : true_type
    {};

    // is_function<R(Args...) const volatile & noexcept>
    //   trait: R(Args...) const volatile & noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const volatile & noexcept> : true_type
    {};

    // is_function<R(Args..., ...) const volatile & noexcept>
    //   trait: R(Args..., ...) const volatile & noexcept is a function type,
    // its C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const volatile & noexcept> : true_type
    {};

    // is_function<R(Args...) const volatile && noexcept>
    //   trait: R(Args...) const volatile && noexcept is a function type.
    template<typename R,
             typename... Args>
    struct is_function<R(Args...) const volatile && noexcept> : true_type
    {};

    // is_function<R(Args..., ...) const volatile && noexcept>
    //   trait: R(Args..., ...) const volatile && noexcept is a function type,
    // its C-variadic tail included.
    template<typename R,
             typename... Args>
    struct is_function<R(Args..., ...) const volatile && noexcept> : true_type
    {};

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

#else  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// =============================================================================
// I-B. C++98/03 explicit-arity path (0 through 10)
// =============================================================================

    // is_function<R()>
    //   trait: a function of no parameters is a function type.
    template<typename R>
    struct is_function<R()> : true_type {};

    // is_function<R(...)>
    //   trait: a C-variadic function of no parameters is a function type.
    template<typename R>
    struct is_function<R(...)> : true_type {};

    // is_function<R(A1)>
    //   trait: a function of one parameter is a function type.
    template<typename R,
             typename A1>
    struct is_function<R(A1)> : true_type {};

    // is_function<R(A1, ...)>
    //   trait: a C-variadic function of one parameter is a function type.
    template<typename R,
             typename A1>
    struct is_function<R(A1, ...)> : true_type {};

    // is_function<R(A1, A2)>
    //   trait: a function of two parameters is a function type.
    template<typename R,
             typename A1,
             typename A2>
    struct is_function<R(A1, A2)> : true_type {};

    // is_function<R(A1, A2, ...)>
    //   trait: a C-variadic function of two parameters is a function type.
    template<typename R,
             typename A1,
             typename A2>
    struct is_function<R(A1, A2, ...)> : true_type {};

    // is_function<R(A1, A2, A3)>
    //   trait: a function of three parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3>
    struct is_function<R(A1, A2, A3)> : true_type {};

    // is_function<R(A1, A2, A3, ...)>
    //   trait: a C-variadic function of three parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3>
    struct is_function<R(A1, A2, A3, ...)> : true_type {};

    // is_function<R(A1, A2, A3, A4)>
    //   trait: a function of four parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4>
    struct is_function<R(A1, A2, A3, A4)> : true_type {};

    // is_function<R(A1, A2, A3, A4, ...)>
    //   trait: a C-variadic function of four parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4>
    struct is_function<R(A1, A2, A3, A4, ...)> : true_type {};

    // is_function<R(A1, A2, A3, A4, A5)>
    //   trait: a function of five parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5>
    struct is_function<R(A1, A2, A3, A4, A5)> : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, ...)>
    //   trait: a C-variadic function of five parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5>
    struct is_function<R(A1, A2, A3, A4, A5, ...)> : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6)>
    //   trait: a function of six parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6>
    struct is_function<R(A1, A2, A3, A4, A5, A6)> : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, ...)>
    //   trait: a C-variadic function of six parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6>
    struct is_function<R(A1, A2, A3, A4, A5, A6, ...)> : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7)>
    //   trait: a function of seven parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7)> : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7, ...)>
    //   trait: a C-variadic function of seven parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7, ...)>
        : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7, A8)>
    //   trait: a function of eight parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7,
             typename A8>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7, A8)>
        : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, ...)>
    //   trait: a C-variadic function of eight parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7,
             typename A8>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, ...)>
        : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9)>
    //   trait: a function of nine parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7,
             typename A8,
             typename A9>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9)>
        : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...)>
    //   trait: a C-variadic function of nine parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7,
             typename A8,
             typename A9>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...)>
        : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10)>
    //   trait: a function of ten parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7,
             typename A8,
             typename A9,
             typename A10>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10)>
        : true_type {};

    // is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...)>
    //   trait: a C-variadic function of ten parameters is a function type.
    template<typename R,
             typename A1,
             typename A2,
             typename A3,
             typename A4,
             typename A5,
             typename A6,
             typename A7,
             typename A8,
             typename A9,
             typename A10>
    struct is_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10,
                          ...)>
        : true_type {};

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


//==============================================================================
// 2.  IS_FUNCTION_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_function_v
    //   variable: convenience for is_function<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_function_v = is_function<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_FUNCTION_HPP
