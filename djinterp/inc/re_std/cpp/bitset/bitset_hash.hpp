/*******************************************************************************
* djinterp [re_std]                                              bitset_hash.hpp
*
* bitset hash support header:
*   re_std::hash specialisation for bitset.
*
*   Folds every storage word through the usual golden-ratio mix. This
* is well-defined precisely BECAUSE bitset maintains the trimming
* invariant - the unused high bits of the last word are always zero,
* so two bitsets that compare equal always hash equal. Without that
* invariant, hashing the raw words would be wrong.
*
*   PORTABILITY:
*   std has had hash<bitset> since C++11; re_std matches.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash, part of re_std's <bitset>; it needs
* C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no RE_STD_CFG_ knob changes it; the language level config.hpp finds
* chooses what it declares.
*
*
* path:      /inc/re_std/cpp/bitset/bitset_hash.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HASH<BITSET>
    ------------
*/

#ifndef RE_STD_BITSET_HASH_HPP
#define RE_STD_BITSET_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t

// re_std
#include "./bitset.hpp"            // bitset
#include "../functional/hash.hpp"  // hash


namespace re_std
{


//==============================================================================
// 1.  HASH<BITSET>
//==============================================================================

// hash<bitset<N>>
//   class: mixes the set bits. Relies on bitset's trimming invariant -
// see the header note.
template<std::size_t N>
struct hash< bitset<N> >
{
    std::size_t
    operator()(
        const bitset<N>& _b
    ) const
    {
        std::size_t _seed = N;
        for (std::size_t _i = 0; _i < N; ++_i)
        {
            if (_b[_i])
            {
                _seed ^= _i + static_cast<std::size_t>(0x9E3779B9u)
                            + (_seed << 6) + (_seed >> 2);
            }
        }
        return _seed;
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_BITSET_HASH_HPP
