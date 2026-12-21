/*******************************************************************************
* djinterp [re_std]                                            expected_swap.hpp
*
* expected swap specialization header:
*   Provides non-member swap overloads for re_std::expected and
* re_std::unexpected. ADL-friendly; delegate to the member swap on
* each.
*
*   CONSTEXPR:
*   constexpr from C++20 (matches std).
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap, part of re_std's <expected>.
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
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  swap (expected)
    ---------------
2.  swap (unexpected)
    -----------------
*/

#ifndef RE_STD_EXPECTED_SWAP_HPP
#define RE_STD_EXPECTED_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "./expected.hpp"    // expected, swap
#include "./unexpected.hpp"  // unexpected, swap


namespace re_std
{


//==============================================================================
// 1.  swap (expected)
//==============================================================================

// swap (expected<T, E>)
template<typename T,
         typename E>
RE_STD_CONSTEXPR_CPP20
void
swap(
    expected<T, E>& _lhs,
    expected<T, E>& _rhs
)
{
    _lhs.swap(_rhs);

    return;
}

// swap (expected<void, E>)
template<typename E>
RE_STD_CONSTEXPR_CPP20
void
swap(
    expected<void, E>& _lhs,
    expected<void, E>& _rhs
)
{
    _lhs.swap(_rhs);

    return;
}


//==============================================================================
// 2.  swap (unexpected)
//==============================================================================

// swap (unexpected<E>)
template<typename E>
RE_STD_CONSTEXPR_CPP20
void
swap(
    unexpected<E>& _lhs,
    unexpected<E>& _rhs
) RE_STD_NOEXCEPT
{
    _lhs.swap(_rhs);

    return;
}


}  // re_std


#endif  // RE_STD_EXPECTED_SWAP_HPP
