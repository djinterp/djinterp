/*******************************************************************************
* re_std [string]                                             string_compare.hpp
*
* Strings compared:
*   the operators ==, !=, <, <=, > and >= of two strings and of a string and a
* null-terminated one, character by character as the traits order them. A string
* and a view are compared by the view's operators.
*
*   ON C++20 AND LATER there are == and <=>, and the language makes the rest of
* them.
*
* HOW TO USE
* ----------
*   Include this header for the operators ==, !=, <, <=, >, >= and, on C++20,
* <=> of re_std::basic_string, part of re_std's <string>.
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
* path:      /include/re_std/cpp/string/string_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_STRING_COMPARE_HPP
#define RE_STD_STRING_COMPARE_HPP 1

// re_std
#include "../../config.hpp"                        // RE_STD_* configuration
#include "./basic_string.hpp"                      // basic_string
#include "../string_view/string_view_compare.hpp"  // the views' operators


namespace re_std
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests whether one string is equal to another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
constexpr
bool
operator==(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) noexcept
{
    return basic_string_view<CharT, Traits>(_lhs) ==
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a string is equal to a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
constexpr
bool
operator==(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) ==
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Orders two strings.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return the order, of the traits' comparison_category.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
constexpr
typename internal::sv_order<Traits>::type
operator<=>(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) noexcept
{
    return basic_string_view<CharT, Traits>(_lhs) <=>
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Orders a string and a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return the order, of the traits' comparison_category.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
constexpr
typename internal::sv_order<Traits>::type
operator<=>(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) <=>
           basic_string_view<CharT, Traits>(_rhs);
}

#else

/**
 * @brief Tests whether one string is equal to another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator==(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) RE_STD_NOEXCEPT
{
    return basic_string_view<CharT, Traits>(_lhs) ==
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a string is equal to a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator==(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) ==
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a null-terminated string is equal to one.
 *
 * @param[in] _lhs  the first, null-terminated.
 * @param[in] _rhs  the second.
 * @return true when _lhs is equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator==(
    const CharT*                                  _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) ==
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether one string is not equal to another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when _lhs is not equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator!=(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) RE_STD_NOEXCEPT
{
    return basic_string_view<CharT, Traits>(_lhs) !=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a string is not equal to a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return true when _lhs is not equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator!=(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) !=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a null-terminated string is not equal to one.
 *
 * @param[in] _lhs  the first, null-terminated.
 * @param[in] _rhs  the second.
 * @return true when _lhs is not equal to _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator!=(
    const CharT*                                  _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) !=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether one string is less than another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when _lhs is less than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator<(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) RE_STD_NOEXCEPT
{
    return basic_string_view<CharT, Traits>(_lhs) <
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a string is less than a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return true when _lhs is less than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator<(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) <
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a null-terminated string is less than one.
 *
 * @param[in] _lhs  the first, null-terminated.
 * @param[in] _rhs  the second.
 * @return true when _lhs is less than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator<(
    const CharT*                                  _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) <
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether one string is not greater than another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when _lhs is not greater than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator<=(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) RE_STD_NOEXCEPT
{
    return basic_string_view<CharT, Traits>(_lhs) <=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a string is not greater than a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return true when _lhs is not greater than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator<=(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) <=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a null-terminated string is not greater than one.
 *
 * @param[in] _lhs  the first, null-terminated.
 * @param[in] _rhs  the second.
 * @return true when _lhs is not greater than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator<=(
    const CharT*                                  _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) <=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether one string is greater than another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when _lhs is greater than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator>(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) RE_STD_NOEXCEPT
{
    return basic_string_view<CharT, Traits>(_lhs) >
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a string is greater than a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return true when _lhs is greater than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator>(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) >
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a null-terminated string is greater than one.
 *
 * @param[in] _lhs  the first, null-terminated.
 * @param[in] _rhs  the second.
 * @return true when _lhs is greater than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator>(
    const CharT*                                  _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) >
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether one string is not less than another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when _lhs is not less than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator>=(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
) RE_STD_NOEXCEPT
{
    return basic_string_view<CharT, Traits>(_lhs) >=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a string is not less than a null-terminated one.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second, null-terminated.
 * @return true when _lhs is not less than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator>=(
    const basic_string<CharT, Traits, Allocator>& _lhs,
    const CharT*                                  _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) >=
           basic_string_view<CharT, Traits>(_rhs);
}

/**
 * @brief Tests whether a null-terminated string is not less than one.
 *
 * @param[in] _lhs  the first, null-terminated.
 * @param[in] _rhs  the second.
 * @return true when _lhs is not less than _rhs.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
inline
bool
operator>=(
    const CharT*                                  _lhs,
    const basic_string<CharT, Traits, Allocator>& _rhs
)
{
    return basic_string_view<CharT, Traits>(_lhs) >=
           basic_string_view<CharT, Traits>(_rhs);
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_COMPARE_HPP
