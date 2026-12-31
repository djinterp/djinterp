/*******************************************************************************
* re_std [numeric]                                                      iota.hpp
*
* iota algorithm header:
* iota(_first, _last, _value) fills [_first, _last) with values
* _value, _value+1, _value+2, .... Each subsequent element is the
* result of ++_value (pre-increment), so any value type with
* operator++ is acceptable, not only integers.
*
* added in std C++11; constexpr in C++20. re_std back-ports the
* function to C++98+ tier and the constexpr to C++14+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iota, part of re_std's <numeric>.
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
* path:      /include/re_std/cpp/numeric/iota.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_IOTA_HPP
#define RE_STD_NUMERIC_IOTA_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

/**
 * @brief Fills [_first, _last) with _value, then _value + 1, and so on, by ++.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the first value.
 */
template<typename ForwardIt,
         typename T>
RE_STD_CONSTEXPR_CPP14
void
iota(
    ForwardIt _first,
    ForwardIt _last,
    T         _value
)
{
    for (; _first != _last; ++_first, (void)++_value)
    {
        *_first = _value;
    }

    return;
}

}  // re_std


#endif  // RE_STD_NUMERIC_IOTA_HPP
