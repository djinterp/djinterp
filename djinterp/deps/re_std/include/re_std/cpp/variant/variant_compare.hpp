/*******************************************************************************
* re_std [variant]                                           variant_compare.hpp
*
* variant comparison operators header:
*   The six legacy relational operators for two same-type variants
* (==, !=, <, <=, >, >=).
*
*   SEMANTICS (per [variant.relops]):
*     - If lhs.index() != rhs.index(), op<  -> lhs.index() < rhs.index().
*                                      op== -> false.
*     - If both valueless,             op== -> true; op< -> false.
*     - If one valueless,              op== -> false.
*                                      op<  -> rhs is non-valueless
*                                              (valueless < everything).
*     - Else (same index, both valued): defer to the held alternative's
*                                      own op== / op<.
*
*   Operator!= is synthesised from op== by C++20; re_std ships it
* explicitly on every tier and gates it out on C++20+ to avoid
* ambiguity with the compiler-synthesised version.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <variant> at once: it
* includes each header of its folder, variant/.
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
* path:      /include/re_std/cpp/variant/variant_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL — index-dispatched element-wise op== and op<
    -----------------------------------------------------
1.  OPERATOR==
    ----------
2.  OPERATOR<
    ---------
3.  REFLECTED OPERATORS
    -------------------
*/

#ifndef RE_STD_VARIANT_COMPARE_HPP
#define RE_STD_VARIANT_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include <cstddef>             // size_t
#include "./variant.hpp"       // variant
#include "./variant_npos.hpp"  // variant_npos


namespace re_std
{


//==============================================================================
// 0.  INTERNAL — index-dispatched element-wise op== and op<
//==============================================================================

namespace internal
{

    // compare_at_impl
    //   struct: compares the alternatives at index I, else steps to I + 1.
    template<std::size_t I,
             std::size_t N>
    struct compare_at_impl
    {
        /**
         * @brief Compares the alternatives at index I for equality when _a
         *        holds I, else steps to I + 1.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right variant, holding the same index.
         * @return true when the alternatives held compare equal.
         */
        template<typename Variant>
        static
        bool eq(
            Variant const& _a,
            Variant const& _b
        )
        {
            if (_a.index() == I)
            {
                return _a.template _ref<I>() == _b.template _ref<I>();
            }

            return compare_at_impl<I + 1, N>::eq(_a,
                                                 _b);
        }

        /**
         * @brief Compares the alternatives at index I with < when _a holds I,
         *        else steps to I + 1.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right variant, holding the same index.
         * @return true when _a's alternative is less than _b's.
         */
        template<typename Variant>
        static
        bool lt(
            Variant const& _a,
            Variant const& _b
        )
        {
            if (_a.index() == I)
            {
                return _a.template _ref<I>() < _b.template _ref<I>();
            }

            return compare_at_impl<I + 1, N>::lt(_a,
                                                 _b);
        }
    };

    // compare_at_impl<N, N>
    //   struct: the end of the dispatch: no index matched.
    template<std::size_t N>
    struct compare_at_impl<N, N>
    {
        /**
         * @brief Ends the dispatch: no index matched.
         *
         * @return false.
         */
        template<typename Variant>
        static
        bool eq(
            Variant const&,
            Variant const&
        )
        {
            return false;
        }

        /**
         * @brief Ends the dispatch: no index matched.
         *
         * @return false.
         */
        template<typename Variant>
        static
        bool lt(
            Variant const&,
            Variant const&
        )
        {
            return false;
        }
    };

}  // internal


//==============================================================================
// 1.  OPERATOR==
//==============================================================================

/**
 * @brief Tests two variants for equality: the same index, and equal
 *        alternatives there.
 *
 * @param[in] _lhs  the left variant.
 * @param[in] _rhs  the right variant.
 * @return true when both hold the same index and its alternatives are equal, or
 *         both are valueless.
 */
template<typename... Types>
bool
operator==(
    variant<Types...> const& _lhs,
    variant<Types...> const& _rhs
)
{
    if (_lhs.index() != _rhs.index())
    {
        return false;
    }

    if (_lhs.valueless_by_exception())
    {
        return true;

    }  // both valueless
    return internal::compare_at_impl<0, sizeof...(Types)>::eq(_lhs,
                                                              _rhs);
}


//==============================================================================
// 2.  OPERATOR<
//==============================================================================

/**
 * @brief Orders two variants: by index first, a valueless one lowest
 *        ([variant.relops]), then by the alternatives.
 *
 * @param[in] _lhs  the left variant.
 * @param[in] _rhs  the right variant.
 * @return true when _lhs orders before _rhs.
 */
template<typename... Types>
bool
operator<(
    variant<Types...> const& _lhs,
    variant<Types...> const& _rhs
)
{
    // valueless rules per [variant.relops]: valueless < non-valueless.
    if (_rhs.valueless_by_exception())
    {
        return false;
    }

    if (_lhs.valueless_by_exception())
    {
        return true;
    }

    if (_lhs.index() != _rhs.index())
    {
        return _lhs.index() < _rhs.index();
    }

    return internal::compare_at_impl<0, sizeof...(Types)>::lt(_lhs,
                                                              _rhs);
}


//==============================================================================
// 3.  REFLECTED OPERATORS
//==============================================================================

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Compares two variants with !=, by == and <.
 *
 * @param[in] _lhs  the left variant.
 * @param[in] _rhs  the right variant.
 * @return !(_lhs == _rhs).
 */
template<typename... Types>
bool
operator!=(
    variant<Types...> const& _lhs,
    variant<Types...> const& _rhs
)
{
    return !(_lhs == _rhs);
}

#endif  // !C++20

/**
 * @brief Compares two variants with <=, by == and <.
 *
 * @param[in] _lhs  the left variant.
 * @param[in] _rhs  the right variant.
 * @return !(_rhs < _lhs).
 */
template<typename... Types>
bool
operator<=(
    variant<Types...> const& _lhs,
    variant<Types...> const& _rhs
)
{
    return !(_rhs < _lhs);
}

/**
 * @brief Compares two variants with >, by == and <.
 *
 * @param[in] _lhs  the left variant.
 * @param[in] _rhs  the right variant.
 * @return _rhs < _lhs.
 */
template<typename... Types>
bool
operator>(
    variant<Types...> const& _lhs,
    variant<Types...> const& _rhs
)
{
    return _rhs < _lhs;
}

/**
 * @brief Compares two variants with >=, by == and <.
 *
 * @param[in] _lhs  the left variant.
 * @param[in] _rhs  the right variant.
 * @return !(_lhs < _rhs).
 */
template<typename... Types>
bool
operator>=(
    variant<Types...> const& _lhs,
    variant<Types...> const& _rhs
)
{
    return !(_lhs < _rhs);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_COMPARE_HPP
