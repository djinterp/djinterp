/*******************************************************************************
* re_std [string]                                                string_swap.hpp
*
* Two strings swapped:
*   swap exchanges what two strings hold, without copying a character that is
* not in the string itself.
*
* HOW TO USE
* ----------
*   Include this header for the swap of re_std::basic_string, part of re_std's
* <string>.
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
* path:      /include/re_std/cpp/string/string_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_STRING_SWAP_HPP
#define RE_STD_STRING_SWAP_HPP 1

// re_std
#include "../../config.hpp"    // RE_STD_* configuration
#include "./basic_string.hpp"  // basic_string


namespace re_std
{

/**
 * @brief Swaps two strings, by exchanging what they hold.
 *
 * @param[in,out] _first   one.
 * @param[in,out] _second  the other.
 */
template<typename CharT,
         typename Traits,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
void
swap(
    basic_string<CharT, Traits, Allocator>& _first,
    basic_string<CharT, Traits, Allocator>& _second
) RE_STD_NOEXCEPT_IF(
    noexcept(_first.swap(_second)))
{
    _first.swap(_second);

    return;
}

}  // re_std


#endif  // RE_STD_STRING_SWAP_HPP
