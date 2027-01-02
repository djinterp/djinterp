/*******************************************************************************
* re_std [charconv]                                          to_chars_result.hpp
*
* The struct to_chars_result:
*   What to_chars gives: where the text ends, and what went wrong if anything
* did. It is an aggregate of the two, as std has it.
*
*   A RESULT IS A CONDITION from C++11: it is true if nothing went wrong,
* C++26's rule: if (re_std::to_chars_result result = ...). Below, compare ec
* with errc().
*
* HOW TO USE
* ----------
*   Include this header for re_std::to_chars_result alone, part of re_std's
* <charconv>.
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
* path:      /include/re_std/cpp/charconv/to_chars_result.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_CHARCONV_TO_CHARS_RESULT_HPP
#define RE_STD_CHARCONV_TO_CHARS_RESULT_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "../system_error/errc.hpp"  // errc


namespace re_std
{

// to_chars_result
//   struct: where the characters written end, and the error.
struct to_chars_result
{
    // ptr
    //   where the text ends; the end of the room if there was too little.
    char* ptr;

    // ec
    //   what went wrong; errc() if nothing did.
    errc  ec;

    /**
     * @brief Compares two results.
     *
     * @param[in] _left   one.
     * @param[in] _right  the other.
     * @return true if both parts are the same.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const to_chars_result& _left,
        const to_chars_result& _right
    ) RE_STD_NOEXCEPT
    {
        return ( (_left.ptr == _right.ptr) &&
                 (_left.ec == _right.ec) );
    }

    /**
     * @brief Compares two results.
     *
     * @param[in] _left   one.
     * @param[in] _right  the other.
     * @return true if a part differs.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const to_chars_result& _left,
        const to_chars_result& _right
    ) RE_STD_NOEXCEPT
    {
        return !(_left == _right);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Tells whether nothing went wrong.
     *
     * @return true if so.
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return ec == errc();
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
};

}  // re_std


#endif  // RE_STD_CHARCONV_TO_CHARS_RESULT_HPP
