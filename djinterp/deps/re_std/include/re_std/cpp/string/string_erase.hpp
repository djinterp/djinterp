/*******************************************************************************
* re_std [string]                                               string_erase.hpp
*
* Characters taken out of a string:
*   erase takes every one that equals a value, and erase_if every one that a
* test picks. They are C++20's, at every level here.
*
* HOW TO USE
* ----------
*   Include this header for the erase and erase_if of re_std::basic_string, part
* of re_std's <string>.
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
* path:      /include/re_std/cpp/string/string_erase.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_STRING_ERASE_HPP
#define RE_STD_STRING_ERASE_HPP 1

// re_std
#include "../../config.hpp"    // RE_STD_* configuration
#include "./basic_string.hpp"  // basic_string


namespace re_std
{

/**
 * @brief Takes every character that a test picks out of a string.
 *
 * @param[in,out] _text       the string.
 * @param[in]     _predicate  the test: true for a character that goes.
 * @return how many went.
 */
template<typename CharT,
         typename Traits,
         typename Allocator,
         typename Predicate>
RE_STD_CONSTEXPR_CPP20
typename basic_string<CharT, Traits, Allocator>::size_type
erase_if(
    basic_string<CharT, Traits, Allocator>& _text,
    Predicate                               _predicate
)
{
    typedef typename basic_string<CharT, Traits, Allocator>::size_type
        size_type;

    CharT* const    text = _text.data();
    const size_type size = _text.size();
    size_type       kept = 0;

    for (size_type i = 0; i < size; ++i)
    {
        if (!_predicate(text[i]))
        {
            Traits::assign(text[kept],
                           text[i]);
            ++kept;
        }
    }

    _text.erase(kept);

    return size - kept;
}

/**
 * @brief Takes every character equal to a value out of a string.
 *
 * @param[in,out] _text   the string.
 * @param[in]     _value  the value.
 * @return how many went.
 */
template<typename CharT,
         typename Traits,
         typename Allocator,
         typename Value
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
                        = CharT
#endif
        >
RE_STD_CONSTEXPR_CPP20
typename basic_string<CharT, Traits, Allocator>::size_type
erase(
    basic_string<CharT, Traits, Allocator>& _text,
    const Value&                            _value
)
{
    typedef typename basic_string<CharT, Traits, Allocator>::size_type
        size_type;

    CharT* const    text = _text.data();
    const size_type size = _text.size();
    size_type       kept = 0;

    for (size_type i = 0; i < size; ++i)
    {
        if (!(text[i] == _value))
        {
            Traits::assign(text[kept],
                           text[i]);
            ++kept;
        }
    }

    _text.erase(kept);

    return size - kept;
}

}  // re_std


#endif  // RE_STD_STRING_ERASE_HPP
