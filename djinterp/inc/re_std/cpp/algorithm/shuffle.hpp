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
*   - std::shuffle is C++11. re_std back-ports to C++98, where the URBG has
*     to be a named object: a temporary is taken from C++11 on.
*   - constexpr from C++14, for a generator that is; std lifts it in C++26.
*   - Requires RandomAccessIterator (uses indexed access via subtraction
*     and operator+).
*   - UNBIASED INDEX GENERATION: the draws are uniform_int_distribution's
*     (random_internal.hpp), which draws again rather than favour a number,
*     and several times where a generator's numbers are fewer than the
*     elements: a coin that gives 0 or 1 does. Until 2026-12-27 such a one
*     was asked for once, and most orders were never given.
*   - URBG::min() may be any number.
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
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_SHUFFLE_HPP
#define RE_STD_ALGORITHM_SHUFFLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../random/random_internal.hpp"    // random_below


namespace re_std
{

/**
 * @brief Puts the elements in an order that is any with the same chance: each
 *        is exchanged with one of those up to it.
 *
 * @param[in]     _first  the first element.
 * @param[in]     _last   one past the last element.
 * @param[in,out] _g      where the random numbers come from.
 */
template<typename RandomIt,
         typename URBG>
RE_STD_CONSTEXPR_CPP14
void
shuffle(
    RandomIt _first,
    RandomIt _last,
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    URBG&&   _g
#else
    URBG&    _g
#endif
)
{
    typedef typename iterator_traits<RandomIt>::difference_type difference_type;

    const difference_type length = _last - _first;
    for (difference_type i = 1; i < length; ++i)
    {
        const difference_type j = static_cast<difference_type>(
            internal::random_below(_g, static_cast<internal::random_word>(i)));

        if (j != i)
        {
            re_std::iter_swap(_first + i, _first + j);
        }
    }

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SHUFFLE_HPP
