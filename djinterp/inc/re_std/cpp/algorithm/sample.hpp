/*******************************************************************************
* djinterp [re_std]                                                   sample.hpp
*
* sample algorithm header:
*   Selects _n elements from [_first, _last) uniformly at random and
* writes them to _out using a caller-supplied Uniform Random Bit
* Generator (URBG). Returns the iterator one past the last element
* written.
*
*   ALGORITHM SELECTION (tag-dispatched on the input iterator category):
*   - ForwardIterator (or stronger): Algorithm S [Knuth, TAOCP 3.4.2].
*     Single-pass selection sampling that consults the population's
*     remaining size; output order is the input order; copies exactly
*     min(n, |population|) elements.
*   - InputIterator only:            Algorithm R [Vitter, ACM TOMS 1985].
*     Single-pass reservoir sampling; output order is NOT the input
*     order (per std::sample's contract). Requires the output to be a
*     RandomAccessIterator to overwrite reservoir slots.
*   The std::sample contract matches this split exactly.
*
*   URBG REQUIREMENTS:
*   Same as shuffle (see shuffle.hpp). Re_std does not require <random>.
*
*   PORTABILITY:
*   - std::sample is C++17; re_std back-ports to C++98 with lvalue-ref
*     URBG (callers supply a named URBG object).
*   - C++11+ uses move when writing into the output for the reservoir
*     variant; C++98 uses copy.
*   - Not constexpr (URBG state is mutated; mirrors shuffle).
*   - UNBIASED random integer generation: same rejection-sampling
*     helper as shuffle (inlined here to avoid coupling the two
*     headers).
*
* HOW TO USE
* ----------
*   Include this header for re_std::sample, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/sample.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: UNIFORM INTEGER IN [0, BOUND)
    ---------------------------------------
2.  SAMPLE - FORWARD ITERATOR (ALGORITHM S)
    ---------------------------------------
3.  SAMPLE - INPUT ITERATOR (ALGORITHM R)
    -------------------------------------
4.  SAMPLE - PUBLIC ENTRY
    ---------------------
*/

#ifndef RE_STD_ALGORITHM_SAMPLE_HPP
#define RE_STD_ALGORITHM_SAMPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"       // iterator_traits
#include "../iterator/input_iterator_tag.hpp"    // input_iterator_tag
#include "../iterator/forward_iterator_tag.hpp"  // forward_iterator_tag


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: UNIFORM INTEGER IN [0, BOUND)
//==============================================================================

// _sample_uniform_index_
//   function: internal helper: unbiased uniform integer in [0, _bound) via
// rejection sampling. Mirrors the helper in shuffle.hpp; inlined here
// to keep the two algorithms independent. See shuffle.hpp for the
// derivation comments.
template<typename URBG>
typename URBG::result_type
_sample_uniform_index_(
    URBG&                      _g,
    typename URBG::result_type _bound
)
{
    typedef typename URBG::result_type result_type;

    const result_type u_min      = URBG::min();
    const result_type span       = URBG::max() - u_min;
    const result_type residue    = (span % _bound + 1) % _bound;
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
// 2.  SAMPLE - FORWARD ITERATOR (ALGORITHM S)
//==============================================================================

// _sample_impl_ (forward) - selection sampling
//   Knuth Algorithm S. Walks the population once and decides for each
// element whether to include it, based on its index and the
// already-selected count. Preserves input order in the output.
template<typename PopIt,
         typename SampleIt,
         typename Distance,
         typename URBG>
SampleIt
_sample_impl_(
    PopIt    _first,
    PopIt    _last,
    SampleIt _out,
    Distance _n,
    URBG&    _g,
    forward_iterator_tag
)
{
    typedef typename URBG::result_type result_type;

    // population size in one pass (forward-iterable, so distance is
    // O(N) but allowed)
    Distance remaining = 0;
    for (PopIt it = _first; it != _last; ++it)
    {
        ++remaining;
    }

    // clamp _n to the population size
    if (_n > remaining)
    {
        _n = remaining;
    }

    if (_n <= 0)
    {
        return _out;
    }

    // include each element with probability _n / _remaining
    while (_n > 0)
    {
        const result_type bound = static_cast<result_type>(remaining);
        const result_type pick  = _sample_uniform_index_(_g,
                                                         bound);
        if (pick < static_cast<result_type>(_n))
        {
            *_out = *_first;
            ++_out;
            --_n;
        }

        ++_first;
        --remaining;
    }

    return _out;
}


//==============================================================================
// 3.  SAMPLE - INPUT ITERATOR (ALGORITHM R)
//==============================================================================

// _sample_impl_ (input) - reservoir sampling
//   Vitter Algorithm R. The output iterator must be a random-access
// iterator since we overwrite reservoir slots in place. The first _n
// elements are copied unconditionally; each subsequent element of
// index i replaces a random reservoir slot with probability _n / i.
template<typename PopIt,
         typename SampleIt,
         typename Distance,
         typename URBG>
SampleIt
_sample_impl_(
    PopIt    _first,
    PopIt    _last,
    SampleIt _out,
    Distance _n,
    URBG&    _g,
    input_iterator_tag
)
{
    typedef typename URBG::result_type result_type;

    if (_n <= 0)
    {
        return _out;
    }

    // fill the reservoir with the first _n elements (or fewer if the
    // population is shorter)
    Distance k = 0;
    while ( (k < _n) &&
            (_first != _last) )
    {
        _out[k] = *_first;
        ++k;
        ++_first;
    }

    // _k = min(_n, population_size); now stream the rest, replacing
    // reservoir slots with diminishing probability
    Distance i = k;
    while (_first != _last)
    {
        ++i;
        const result_type bound = static_cast<result_type>(i);
        const result_type pick  = _sample_uniform_index_(_g,
                                                         bound);
        if (pick < static_cast<result_type>(_n))
        {
            _out[static_cast<Distance>(pick)] = *_first;
        }

        ++_first;
    }

    return _out + k;
}


//==============================================================================
// 4.  SAMPLE - PUBLIC ENTRY
//==============================================================================

// sample
//   function: writes min(_n, |[_first, _last)|) elements selected
// uniformly at random from [_first, _last) to _out, using _g as the
// source of randomness. Returns the iterator one past the last
// written element. Dispatches on the population's iterator category;
// see the file header for the algorithm-selection contract.
template<typename PopIt,
         typename SampleIt,
         typename Distance,
         typename URBG>
SampleIt
sample(
    PopIt    _first,
    PopIt    _last,
    SampleIt _out,
    Distance _n,
    URBG&    _g
)
{
    typedef typename iterator_traits<PopIt>::iterator_category category;

    return _sample_impl_(_first,
                         _last,
                         _out,
                         _n,
                         _g,
                         category());
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SAMPLE_HPP
