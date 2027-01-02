/*******************************************************************************
* djinterp [re_std]                                        compare_three_way.hpp
*
* compare_three_way function object header:
*   Per [cmp.object]: a stateless function object whose call operator
* returns `t <=> u`, of the type and as noexcept as that expression is.
*
*     compare_three_way{}(3, 5)     -> strong_ordering::less
*     compare_three_way{}(1.0, NAN) -> partial_ordering::unordered
*
*   The call is a candidate where the two types are three-way comparable with
* each other, == and < included, and no other: so it was not until 2026-12-26,
* when any <=> would do.
*
*   POINTERS ARE ORDERED BY THEIR ADDRESSES. The built-in <=> says nothing of
* two pointers into different objects, and a compiler may count on that; the
* object gives them the one whole order that std promises of it.
*
*   PORTABILITY:
*   The entire class definition is gated on RE_STD_LANG_IS_CPP20_OR_HIGHER
* — the call operator's body requires the operator<=> language
* feature. On C++11-17 the symbol does not exist. Users on lower
* tiers should guard with the same macro before referencing it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::compare_three_way, part of re_std's
* <compare>; it needs C++20 or later.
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
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/compare/compare_three_way.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COMPARE_THREE_WAY
    -----------------
*/

#ifndef RE_STD_COMPARE_THREE_WAY_HPP
#define RE_STD_COMPARE_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../concepts/convertible_to.hpp"            // convertible_to
#include "../cstdint/cstdint.hpp"                    // uintptr_t
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "../utility/declval.hpp"                    // declval
#include "./three_way_comparable_with.hpp"           // the concept


namespace re_std
{


//==============================================================================
// 1.  COMPARE_THREE_WAY
//==============================================================================

namespace internal
{

    // has_own_three_way
    //   concept: whether a <=> of the program's serves a T and a U, a member's
    // or a function's.
    template<typename T,
             typename U>
    concept has_own_three_way
        =  requires(T&& _t,
                    U&& _u)
           {
               static_cast<T&&>(_t).operator<=>(static_cast<U&&>(_u));
           }
        || requires(T&& _t,
                    U&& _u)
           {
               operator<=>(static_cast<T&&>(_t), static_cast<U&&>(_u));
           };

    // compares_addresses
    //   concept: whether t <=> u is the built-in one of two pointers.
    template<typename T,
             typename U>
    concept compares_addresses
        =  requires(T&& _t,
                    U&& _u)
           {
               static_cast<T&&>(_t) <=> static_cast<U&&>(_u);
           }
        && convertible_to<T, const volatile void*>
        && convertible_to<U, const volatile void*>
        && (!has_own_three_way<T, U>)
        && (!has_own_three_way<U, T>);

}  // internal

// compare_three_way
//   class: stateless function object wrapping operator<=>. Its result is
// whatever the underlying <=> yields, one of the three ordering categories.
struct compare_three_way
{
    /**
     * @brief Compares _t and _u with <=>, two pointers by their addresses.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return _t <=> _u, in whatever category it gives.
     */
    template<typename T,
             typename U>
        requires three_way_comparable_with<T, U>
    constexpr
    auto operator()(
        T&& _t,
        U&& _u
    ) const noexcept(noexcept(re_std::declval<T>() <=> re_std::declval<U>()))
    {
        if constexpr (internal::compares_addresses<T, U>)
        {
            const volatile void* const t = static_cast<T&&>(_t);
            const volatile void* const u = static_cast<U&&>(_u);

            if (!re_std::is_constant_evaluated())
            {
                return ( reinterpret_cast<uintptr_t>(t) <=>
                         reinterpret_cast<uintptr_t>(u) );
            }

            return (t <=> u);
        }
        else
        {
            return static_cast<T&&>(_t) <=> static_cast<U&&>(_u);
        }
    }

    // is_transparent
    //   type: marks the object transparent: associative containers may use it
    // as a heterogeneous comparator.
    typedef void is_transparent;
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_COMPARE_THREE_WAY_HPP
