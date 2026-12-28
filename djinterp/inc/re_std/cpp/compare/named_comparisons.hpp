/*******************************************************************************
* djinterp [re_std]                                        named_comparisons.hpp
*
* is_eq, is_neq, is_lt, is_lteq, is_gt and is_gteq:
*   What an ordering says, by name: is_lt(a <=> b) is (a <=> b) < 0. Each takes
* a partial_ordering, which the other two become by themselves.
*
*   FROM C++20 THEY ARE STD'S, as the orderings are (strong_ordering.hpp): with
* a second is_eq for std's class, a call that names neither namespace could
* mean both.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_eq and the five others, part of re_std's
* <compare>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/compare/named_comparisons.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_NAMED_COMPARISONS_HPP
#define RE_STD_COMPARE_NAMED_COMPARISONS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <compare>  // is_eq, is_neq, is_lt, is_lteq, is_gt, is_gteq


namespace re_std
{

    using ::std::is_eq;
    using ::std::is_neq;
    using ::std::is_lt;
    using ::std::is_lteq;
    using ::std::is_gt;
    using ::std::is_gteq;

}  // re_std

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./partial_ordering.hpp"  // partial_ordering

namespace re_std
{

/**
 * @brief Tells whether an ordering says equal or equivalent.
 *
 * @param[in] _order  the ordering.
 * @return _order == 0.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_eq(
    partial_ordering _order
) RE_STD_NOEXCEPT
{
    return (_order == 0);
}

/**
 * @brief Tells whether an ordering says anything but equal.
 *
 * @param[in] _order  the ordering.
 * @return _order != 0.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_neq(
    partial_ordering _order
) RE_STD_NOEXCEPT
{
    return (_order != 0);
}

/**
 * @brief Tells whether an ordering says less.
 *
 * @param[in] _order  the ordering.
 * @return _order < 0.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_lt(
    partial_ordering _order
) RE_STD_NOEXCEPT
{
    return (_order < 0);
}

/**
 * @brief Tells whether an ordering says less or equal.
 *
 * @param[in] _order  the ordering.
 * @return _order <= 0.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_lteq(
    partial_ordering _order
) RE_STD_NOEXCEPT
{
    return (_order <= 0);
}

/**
 * @brief Tells whether an ordering says greater.
 *
 * @param[in] _order  the ordering.
 * @return _order > 0.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_gt(
    partial_ordering _order
) RE_STD_NOEXCEPT
{
    return (_order > 0);
}

/**
 * @brief Tells whether an ordering says greater or equal.
 *
 * @param[in] _order  the ordering.
 * @return _order >= 0.
 */
RE_STD_CONSTEXPR_INLINE
bool
is_gteq(
    partial_ordering _order
) RE_STD_NOEXCEPT
{
    return (_order >= 0);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER, RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_NAMED_COMPARISONS_HPP
