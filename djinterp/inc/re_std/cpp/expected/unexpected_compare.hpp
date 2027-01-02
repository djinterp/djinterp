/*******************************************************************************
* djinterp [re_std]                                       unexpected_compare.hpp
*
* == and != for unexpected:
*   By the errors.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unexpected's comparisons, part of re_std's
* <expected>. != is written out below C++20 alone: from there the compiler makes
* it of ==.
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
* path:      /inc/re_std/cpp/expected/unexpected_compare.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXPECTED_UNEXPECTED_COMPARE_HPP
#define RE_STD_EXPECTED_UNEXPECTED_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "../utility/as_bool.hpp"  // as_bool
#include "./unexpected.hpp"        // unexpected


namespace re_std
{

/**
 * @brief Compares two unexpecteds.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return true if their errors are equal.
 */
template<typename Error1,
         typename Error2>
RE_STD_CONSTEXPR
bool
operator==(
    const unexpected<Error1>& _a,
    const unexpected<Error2>& _b
)
{
    return internal::as_bool(_a.error() == _b.error());
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Compares two unexpecteds.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return true if their errors are not equal.
 */
template<typename Error1,
         typename Error2>
RE_STD_CONSTEXPR
bool
operator!=(
    const unexpected<Error1>& _a,
    const unexpected<Error2>& _b
)
{
    return !(_a == _b);
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_EXPECTED_UNEXPECTED_COMPARE_HPP
