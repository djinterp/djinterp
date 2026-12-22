/*******************************************************************************
* djinterp [re_std]                                                  shuffle.hpp
*
* shuffle algorithm header:
*   Permutes the elements of [_first, _last) uniformly at random using
* the Fisher-Yates (Durstenfeld) algorithm and a caller-supplied
* Uniform Random Bit Generator (URBG).
*
*   URBG REQUIREMENTS (per C++11 [rand.req.urng]):
*   - g.result_type      - unsigned integral typedef
*   - URBG::min()        - static, returns smallest possible output
*   - URBG::max()        - static, returns largest possible output
*   - g()                - returns a value in [URBG::min(), URBG::max()]
*   Any callable satisfying this contract is accepted; re_std does NOT
*   require <random>. For C++11+ users the standard engines
*   (std::mt19937 et al.) work out of the box.
*
*   PORTABILITY:
*   - std::shuffle is C++11. re_std back-ports to C++98 by relaxing the
*     URBG parameter from forwarding reference to lvalue reference;
*     callers on C++98 supply a named URBG object (no temporaries).
*   - constexpr in std from C++26; re_std does NOT add constexpr (URBG
*     state mutation is the canonical constexpr-hostile operation).
*   - Requires RandomAccessIterator (uses indexed access via subtraction
*     and operator+).
*   - UNBIASED INDEX GENERATION: rejection sampling against the largest
*     multiple of the desired bound that fits in the URBG range. The
*     modulo-bias trap (g() % bound) is avoided.
*   - Assumes URBG::min() == 0 (true for every C++11 standard engine
*     and the overwhelming majority of custom URBGs); a non-zero min is
*     subtracted from each draw to normalise.
*
* HOW TO USE
* ----------
*   Include this header for re_std::shuffle, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/shuffle.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: UNIFORM INTEGER IN [0, BOUND)
    ---------------------------------------
2.  SHUFFLE
    -------
*/

#ifndef RE_STD_ALGORITHM_SHUFFLE_HPP
#define RE_STD_ALGORITHM_SHUFFLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "../iterator/iterator_traits.hpp"  // iterator_traits


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: UNIFORM INTEGER IN [0, BOUND)
//==============================================================================

// _shuffle_uniform_index_
//   function: internal helper: returns an integer uniformly distributed in
// [0, _bound) using rejection sampling against _g. Assumes
// URBG::min() == 0 (see header note); a non-zero min is folded out
// at the call site by subtraction.
// note: bound must be > 0. Caller is responsible for guarding _bound == 0.
template<typename URBG>
typename URBG::result_type
_shuffle_uniform_index_(
    URBG&                      _g,
    typename URBG::result_type _bound
)
{
    typedef typename URBG::result_type result_type;

    const result_type u_min = URBG::min();
    const result_type u_max = URBG::max();

    // shift the URBG range to [0, span]
    const result_type span = u_max - u_min;  // M = size - 1

    // residue of (span + 1) modulo bound, computed without overflow:
    // (span + 1) mod B = (span mod B + 1) mod B
    const result_type residue = (span % _bound + 1) % _bound;

    // accept x iff x <= span - residue (no rejection when residue == 0)
    const result_type max_accept = span - residue;

    result_type x;
    do
    {
        x = _g() - u_min;
    }
    while (x > max_accept);

    return x % _bound;
}


//==============================================================================
// 2.  SHUFFLE
//==============================================================================

// shuffle
//   function: permutes the elements of [_first, _last) uniformly at
// random using _g as the source of randomness. O(N) draws from _g.
template<typename RandomIt,
         typename URBG>
void
shuffle(
    RandomIt _first,
    RandomIt _last,
    URBG&    _g
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;
    typedef typename URBG::result_type                          result_type;

    difference_type n = _last - _first;
    if (n <= 1)
    {
        return;
    }

    // Fisher-Yates: from the back, swap each element with a uniformly
    // random earlier (or self) position
    for (difference_type i = n - 1; i > 0; --i)
    {
        // _bound = _i + 1 in URBG result_type
        const result_type bound = static_cast<result_type>(i) +
                                  static_cast<result_type>(1);
        const result_type j     = _shuffle_uniform_index_(_g,
                                                          bound);
        re_std::iter_swap(_first + i,
                          _first + static_cast<difference_type>(j));
    }

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SHUFFLE_HPP
