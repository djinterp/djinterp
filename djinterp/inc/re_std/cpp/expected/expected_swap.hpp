/*******************************************************************************
* djinterp [re_std]                                            expected_swap.hpp
*
* swap for two expecteds, and for two unexpecteds:
*   By the member swap; there where that is.
*
* HOW TO USE
* ----------
*   Include this header for re_std::expected's swap, part of re_std's
* <expected>.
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
* path:      /inc/re_std/cpp/expected/expected_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXPECTED_SWAP_HPP
#define RE_STD_EXPECTED_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "./expected.hpp"    // expected
#include "./unexpected.hpp"  // unexpected


namespace re_std
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Exchanges what two expecteds hold.
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename Type,
         typename Error>
RE_STD_CONSTEXPR_CPP20
auto
swap(
    expected<Type, Error>& _a,
    expected<Type, Error>& _b
) noexcept(noexcept(_a.swap(_b)))
    -> decltype(_a.swap(_b))
{
    _a.swap(_b);

    return;
}

/**
 * @brief Exchanges the errors of two unexpecteds.
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename Error>
RE_STD_CONSTEXPR_CPP14
typename enable_if<is_swappable<Error>::value>::type
swap(
    unexpected<Error>& _a,
    unexpected<Error>& _b
) noexcept(noexcept(_a.swap(_b)))
{
    _a.swap(_b);

    return;
}

#else

/**
 * @brief Exchanges what two expecteds hold (C++98/03).
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename Type,
         typename Error>
void
swap(
    expected<Type, Error>& _a,
    expected<Type, Error>& _b
)
{
    _a.swap(_b);

    return;
}

/**
 * @brief Exchanges the errors of two unexpecteds (C++98/03).
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename Error>
void
swap(
    unexpected<Error>& _a,
    unexpected<Error>& _b
)
{
    _a.swap(_b);

    return;
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_EXPECTED_SWAP_HPP
