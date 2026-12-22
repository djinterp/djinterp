/*******************************************************************************
* djinterp [re_std]                                                     swap.hpp
*
* generic swap algorithm:
*   Exchanges the values of two objects of the same type. Provides
* both the scalar overload (swap(T&, T&)) and the array overload
* (swap(T(&)[N], T(&)[N])), which performs an element-wise swap.
*
*   Tiered implementation:
*     C++14+   constexpr, move-based, conditional noexcept
*     C++11    move-based, conditional noexcept (not constexpr - move
*              ctor + two assignments would be a multi-statement
*              constexpr body, not permitted before C++14)
*     C++98/03 copy-based, no qualifiers
*
*   This is the GENERIC swap. Type-specific overloads (such as
* re_std::swap(any&, any&) in any/any_swap.hpp) are found via ADL or
* unqualified-name lookup and take precedence per the usual two-step
* swap idiom.
*
*   noexcept on C++11+ matches the standard's
*   noexcept(is_nothrow_move_constructible<T>::value &&
*           is_nothrow_move_assignable<T>::value)
* form. Because is_nothrow_move_constructible requires variadic
* templates, the conditional clause is gated on
* RE_STD_LANG_HAS_VARIADIC_TEMPLATES; on the rare
* rvalue-references-without-variadic-templates compiler, the swap
* function is unqualified rather than falsely noexcept.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <utility> at once: it
* includes each header of its folder, utility/.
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
* path:      /inc/re_std/cpp/utility/swap.hpp
* link(s):   TBA
* author(s): re_std team                                     created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_SWAP_HPP
#define RE_STD_UTILITY_SWAP_HPP 1

// std
#include <cstddef>  // std::size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "move.hpp"  // move
#endif

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES
    #include "../type_traits/is_nothrow_move_constructible.hpp"  // is_nothrow_move_constructible
    #include "../type_traits/is_nothrow_move_assignable.hpp"  // is_nothrow_move_assignable
#endif


namespace re_std
{

// =============================================================================
// SWAP - SCALAR
// =============================================================================

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    #if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

        /**
         * @brief Exchanges _lhs and _rhs by moves: constexpr, noexcept when
         *        Type moves without throwing (C++14).
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type>
        RE_STD_CONSTEXPR
        void
        swap(
            Type& _lhs,
            Type& _rhs
        ) noexcept(
is_nothrow_move_constructible<Type>::value &&
is_nothrow_move_assignable<Type>::value)
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #else  // rvalue references but no variadic templates

        /**
         * @brief Exchanges _lhs and _rhs by moves: constexpr (C++14 without
         *        variadic templates).
         *
         * @note    No noexcept: the traits it needs want variadic templates.
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type>
        RE_STD_CONSTEXPR
        void
        swap(
            Type& _lhs,
            Type& _rhs
        )
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #endif

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    #if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

        /**
         * @brief Exchanges _lhs and _rhs by moves: noexcept when Type moves
         *        without throwing (C++11).
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type>
        void
        swap(
            Type& _lhs,
            Type& _rhs
        ) noexcept(
is_nothrow_move_constructible<Type>::value &&
is_nothrow_move_assignable<Type>::value)
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #else  // rvalue references but no variadic templates

        /**
         * @brief Exchanges _lhs and _rhs by moves (C++11 without variadic
         *        templates).
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type>
        void
        swap(
            Type& _lhs,
            Type& _rhs
        )
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #endif

#else

    /**
     * @brief Exchanges _lhs and _rhs by copies (C++98).
     *
     * @param[in,out] _lhs  the first object.
     * @param[in,out] _rhs  the second object.
     */
    template<typename Type>
    void
    swap(
        Type& _lhs,
        Type& _rhs
    )
    {
        Type tmp(_lhs);
        _lhs = _rhs;
        _rhs = tmp;

        return;
    }

#endif

// =============================================================================
// SWAP - ARRAY
// =============================================================================

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    /**
     * @brief Exchanges two arrays of one extent element by element: constexpr
     *        (C++14).
     *
     * @note    No noexcept: it would need is_nothrow_swappable, which re_std
     *          does not yet have.
     *
     * @param[in,out] _lhs  the first array.
     * @param[in,out] _rhs  the second array.
     */
    template<typename Type,
             std::size_t Size>
    RE_STD_CONSTEXPR
    void
    swap(
        Type (&_lhs)[Size],
        Type (&_rhs)[Size]
    )
    {
        for (std::size_t i = 0; i < Size; ++i)
        {
            swap(_lhs[i],
                 _rhs[i]);
        }

        return;
    }

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Exchanges two arrays of one extent element by element (C++11).
     *
     * @param[in,out] _lhs  the first array.
     * @param[in,out] _rhs  the second array.
     */
    template<typename Type,
             std::size_t Size>
    void
    swap(
        Type (&_lhs)[Size],
        Type (&_rhs)[Size]
    )
    {
        for (std::size_t i = 0; i < Size; ++i)
        {
            swap(_lhs[i],
                 _rhs[i]);
        }

        return;
    }

#else

    /**
     * @brief Exchanges two arrays of one extent element by element (C++98).
     *
     * @param[in,out] _lhs  the first array.
     * @param[in,out] _rhs  the second array.
     */
    template<typename Type,
             std::size_t Size>
    void
    swap(
        Type (&_lhs)[Size],
        Type (&_rhs)[Size]
    )
    {
        for (std::size_t i = 0; i < Size; ++i)
        {
            swap(_lhs[i],
                 _rhs[i]);
        }

        return;
    }

#endif

}  // re_std


#endif  // RE_STD_UTILITY_SWAP_HPP
