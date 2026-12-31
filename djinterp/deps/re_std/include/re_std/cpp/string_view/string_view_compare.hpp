/*******************************************************************************
* re_std [string_view]                                   string_view_compare.hpp
*
* string_view comparison operators header:
*   The operators ==, !=, <, <=, > and >= of basic_string_view, each by its
* member compare(). One operand may be anything that converts to a view: a
* null-terminated string, a re_std::string or a std::string.
*
*   ON C++20 AND LATER there are two, == and <=>, and the language makes the
* rest of them. <=> gives the comparison_category of the view's traits, which is
* strong_ordering for re_std's char_traits of the standard's characters, and
* weak_ordering where the traits have none.
*
*   BELOW C++20 each operator has three overloads, for two views and for what
* converts to a view on either side. The second and third have a template
* parameter that means nothing, from C++11: Microsoft's compiler gives the three
* one name without it.
*
* HOW TO USE
* ----------
*   Include this header for the operators ==, !=, <, <=, >, >= and, on C++20,
* <=> of re_std::basic_string_view, part of re_std's <string_view>.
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
* path:      /include/re_std/cpp/string_view/string_view_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: NON-DEDUCED OPERAND, ORDER
    ------------------------------------
2.  EQUALITY
    --------
3.  ORDER
    -----
*/

#ifndef RE_STD_STRING_VIEW_COMPARE_HPP
#define RE_STD_STRING_VIEW_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./basic_string_view.hpp"  // basic_string_view

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // weak_ordering
    // re_std
    #include "../type_traits/void_t.hpp"  // void_t
#endif


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: NON-DEDUCED OPERAND, ORDER
//==============================================================================

namespace internal
{

    // sv_identity
    //   trait: its argument, in a place no argument is deduced from, so that
    // the operand is converted to a view.
    template<typename Type>
    struct sv_identity
    {
        // type
        //   type: Type unchanged.
        typedef Type type;
    };

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // sv_order
    //   trait: what comparing two views gives: weak_ordering, where the traits
    // do not say.
    template<typename Traits,
             typename = void>
    struct sv_order
    {
        // type
        //   type: weak_ordering.
        typedef std::weak_ordering type;
    };

    // sv_order<Traits, ...>
    //   trait: the traits' own comparison_category.
    template<typename Traits>
    struct sv_order<Traits, void_t<typename Traits::comparison_category> >
    {
        // type
        //   type: Traits::comparison_category.
        typedef typename Traits::comparison_category type;
    };

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal


//==============================================================================
// 2.  EQUALITY
//==============================================================================

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests whether a view equals another, or what converts to one; the
 *        language adds != and the operands turned round.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return true when both have one size and compare equal.
 */
template<typename CharT,
         typename Traits>
constexpr
bool
operator==(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) noexcept
{
    return ( (_lhs.size() == _rhs.size()) &&
             (_lhs.compare(_rhs) == 0) );
}

#else

/**
 * @brief Tests whether one view is equal to another.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits>
RE_STD_CONSTEXPR_CPP14
bool
operator==(
    basic_string_view<CharT, Traits> _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return ( (_lhs.size() == _rhs.size()) &&
             (_lhs.compare(_rhs) == 0) );
}

/**
 * @brief Tests whether a view is equal to what converts to one.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 1
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator==(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) RE_STD_NOEXCEPT
{
    return ( (_lhs.size() == _rhs.size()) &&
             (_lhs.compare(_rhs) == 0) );
}

/**
 * @brief Tests whether what converts to a view is equal to one.
 *
 * @param[in] _lhs  the left view, or what converts to one.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 2
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator==(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return ( (_lhs.size() == _rhs.size()) &&
             (_lhs.compare(_rhs) == 0) );
}

/**
 * @brief Tests whether one view is not equal to another.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is not equal to _rhs.
 */
template<typename CharT,
         typename Traits>
RE_STD_CONSTEXPR_CPP14
bool
operator!=(
    basic_string_view<CharT, Traits> _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests whether a view is not equal to what converts to one.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return true when _lhs is not equal to _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 1
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator!=(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) RE_STD_NOEXCEPT
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests whether what converts to a view is not equal to one.
 *
 * @param[in] _lhs  the left view, or what converts to one.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is not equal to _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 2
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator!=(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return !(_lhs == _rhs);
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


//==============================================================================
// 3.  ORDER
//==============================================================================

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders a view and another, or what converts to one.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return the order, of the traits' comparison_category, or weak_ordering where
 *         they have none.
 */
template<typename CharT,
         typename Traits>
constexpr
typename internal::sv_order<Traits>::type
operator<=>(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) noexcept
{
    typedef typename internal::sv_order<Traits>::type order;

    return static_cast<order>(_lhs.compare(_rhs) <=> 0);
}

#else

/**
 * @brief Tests whether one view is less than another.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is less than _rhs.
 */
template<typename CharT,
         typename Traits>
RE_STD_CONSTEXPR_CPP14
bool
operator<(
    basic_string_view<CharT, Traits> _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) < 0;
}

/**
 * @brief Tests whether a view is less than what converts to one.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return true when _lhs is less than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 1
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator<(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) < 0;
}

/**
 * @brief Tests whether what converts to a view is less than one.
 *
 * @param[in] _lhs  the left view, or what converts to one.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is less than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 2
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator<(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) < 0;
}

/**
 * @brief Tests whether one view is not greater than another.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is not greater than _rhs.
 */
template<typename CharT,
         typename Traits>
RE_STD_CONSTEXPR_CPP14
bool
operator<=(
    basic_string_view<CharT, Traits> _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) <= 0;
}

/**
 * @brief Tests whether a view is not greater than what converts to one.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return true when _lhs is not greater than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 1
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator<=(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) <= 0;
}

/**
 * @brief Tests whether what converts to a view is not greater than one.
 *
 * @param[in] _lhs  the left view, or what converts to one.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is not greater than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 2
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator<=(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) <= 0;
}

/**
 * @brief Tests whether one view is greater than another.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is greater than _rhs.
 */
template<typename CharT,
         typename Traits>
RE_STD_CONSTEXPR_CPP14
bool
operator>(
    basic_string_view<CharT, Traits> _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) > 0;
}

/**
 * @brief Tests whether a view is greater than what converts to one.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return true when _lhs is greater than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 1
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator>(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) > 0;
}

/**
 * @brief Tests whether what converts to a view is greater than one.
 *
 * @param[in] _lhs  the left view, or what converts to one.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is greater than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 2
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator>(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) > 0;
}

/**
 * @brief Tests whether one view is not less than another.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is not less than _rhs.
 */
template<typename CharT,
         typename Traits>
RE_STD_CONSTEXPR_CPP14
bool
operator>=(
    basic_string_view<CharT, Traits> _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) >= 0;
}

/**
 * @brief Tests whether a view is not less than what converts to one.
 *
 * @param[in] _lhs  the left view.
 * @param[in] _rhs  the right view, or what converts to one.
 * @return true when _lhs is not less than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 1
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator>=(
    basic_string_view<CharT, Traits> _lhs,
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) >= 0;
}

/**
 * @brief Tests whether what converts to a view is not less than one.
 *
 * @param[in] _lhs  the left view, or what converts to one.
 * @param[in] _rhs  the right view.
 * @return true when _lhs is not less than _rhs.
 */
template<typename CharT,
         typename Traits
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
         , int = 2
#endif
        >
RE_STD_CONSTEXPR_CPP14
bool
operator>=(
    typename internal::sv_identity<
        basic_string_view<CharT, Traits> >::type _lhs,
    basic_string_view<CharT, Traits> _rhs
) RE_STD_NOEXCEPT
{
    return _lhs.compare(_rhs) >= 0;
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_VIEW_COMPARE_HPP
