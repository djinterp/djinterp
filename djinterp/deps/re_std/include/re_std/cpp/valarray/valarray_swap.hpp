/*******************************************************************************
* re_std [valarray]                                            valarray_swap.hpp
*
* swap of two valarrays:
*   Their elements change hands and none is copied, so the arrays may differ in
* length.
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap of two re_std::valarray, part of
* re_std's <valarray>.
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
* path:      /include/re_std/cpp/valarray/valarray_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_VALARRAY_SWAP_HPP
#define RE_STD_VALARRAY_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./valarray.hpp"    // valarray


namespace re_std
{

/**
 * @brief Exchanges two arrays' elements.
 *
 * @param[in,out] _left   one array.
 * @param[in,out] _right  the other.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP20
void
swap(
    valarray<Type>& _left,
    valarray<Type>& _right
) RE_STD_NOEXCEPT
{
    _left.swap(_right);

    return;
}

}  // re_std


#endif  // RE_STD_VALARRAY_SWAP_HPP
