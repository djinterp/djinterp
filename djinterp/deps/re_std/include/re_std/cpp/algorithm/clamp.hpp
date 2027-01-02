/*******************************************************************************
* re_std [algorithm]                                                   clamp.hpp
*
* clamp algorithm header:
*   Returns a reference to _v confined to [_lo, _hi]:
*
*     _v < _lo   -> _lo
*     _hi < _v   -> _hi
*     otherwise  -> _v
*
*   PORTABILITY:
*   - std::clamp is C++17; re_std back-ports it to C++98.
*   - constexpr in std from C++17 (it was constexpr on arrival);
*     re_std matches at C++14.
*   - Two overloads: default operator< and custom comparator.
*
*   PRECONDITION:
*   !(_hi < _lo). As in std, this is the caller s responsibility and
* is NOT checked - an inverted range gives an unspecified result
* rather than a diagnostic.
*
*   The result is a REFERENCE into one of the three arguments, so the
* usual dangling caution applies: binding it to a named reference is
* only safe while all three arguments are alive.
*
* HOW TO USE
* ----------
*   Include this header for re_std::clamp, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/clamp.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  CLAMP (DEFAULT operator<)
    -------------------------
2.  CLAMP (COMPARATOR)
    ------------------
*/

#ifndef RE_STD_ALGORITHM_CLAMP_HPP
#define RE_STD_ALGORITHM_CLAMP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  CLAMP (DEFAULT operator<)
//==============================================================================

/**
 * @brief Clamps _v between _lo and _hi by operator<.
 *
 * @param[in] _v   the value.
 * @param[in] _lo  the lower bound.
 * @param[in] _hi  the upper bound.
 * @pre    _hi is not less than _lo.
 * @return a reference to _v, _lo or _hi, whichever is in range.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP14
const Type&
clamp(
    const Type& _v,
    const Type& _lo,
    const Type& _hi
)
{
    return (_v < _lo)
        ? _lo
        : ( (_hi < _v) ? _hi : _v );
}


//==============================================================================
// 2.  CLAMP (COMPARATOR)
//==============================================================================

/**
 * @brief Clamps _v between _lo and _hi by _comp.
 *
 * @param[in] _v     the value.
 * @param[in] _lo    the lower bound.
 * @param[in] _hi    the upper bound.
 * @param[in] _comp  the ordering, a strict weak order.
 * @pre    _hi is not less than _lo under _comp.
 * @return a reference to _v, _lo or _hi, whichever is in range.
 */
template<typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
const Type&
clamp(
    const Type& _v,
    const Type& _lo,
    const Type& _hi,
    Compare     _comp
)
{
    return _comp(_v, _lo)
        ? _lo
        : ( _comp(_hi, _v) ? _hi : _v );
}

}  // re_std


#endif  // RE_STD_ALGORITHM_CLAMP_HPP
