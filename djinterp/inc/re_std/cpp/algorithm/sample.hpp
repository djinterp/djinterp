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
*   - std::sample is C++17; re_std back-ports to C++98, where the URBG has
*     to be a named object: a temporary is taken from C++11 on.
*   - constexpr from C++14, for a generator that is, as shuffle.
*   - UNBIASED random integer generation: shuffle's draws (see
*     shuffle.hpp), with a generator of few numbers too.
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
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SAMPLE - FORWARD ITERATOR (ALGORITHM S)
    ---------------------------------------
2.  SAMPLE - INPUT ITERATOR (ALGORITHM R)
    -------------------------------------
3.  SAMPLE - PUBLIC ENTRY
    ---------------------
*/

#ifndef RE_STD_ALGORITHM_SAMPLE_HPP
#define RE_STD_ALGORITHM_SAMPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/distance.hpp"              // distance
#include "../iterator/forward_iterator_tag.hpp"  // forward_iterator_tag
#include "../iterator/input_iterator_tag.hpp"    // input_iterator_tag
#include "../iterator/iterator_traits.hpp"       // iterator_traits
#include "../random/random_internal.hpp"         // random_below


namespace re_std
{


//==============================================================================
// 1.  SAMPLE - FORWARD ITERATOR (ALGORITHM S)
//==============================================================================

/**
 * @brief Samples by selection, Knuth's Algorithm S, for a forward population:
 *        each element is taken with the chance that is left for it, in input
 *        order.
 *
 * @param[in]     _first  the first element.
 * @param[in]     _last   one past the last element.
 * @param[in]     _out    where the first goes.
 * @param[in]     _n      how many to take.
 * @param[in,out] _g      where the random numbers come from.
 * @return one past the last that was written.
 */
template<typename PopIt,
         typename SampleIt,
         typename Distance,
         typename URBG>
RE_STD_CONSTEXPR_CPP14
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
    typedef typename iterator_traits<PopIt>::difference_type difference_type;

    difference_type left = re_std::distance(_first, _last);

    for (; ( (left > 0) && (_n > 0) ); --left)
    {
        if (internal::random_below(
                _g, static_cast<internal::random_word>(left - 1)) <
            static_cast<internal::random_word>(_n))
        {
            *_out = *_first;
            ++_out;
            --_n;
        }
        ++_first;
    }

    return _out;
}


//==============================================================================
// 2.  SAMPLE - INPUT ITERATOR (ALGORITHM R)
//==============================================================================

/**
 * @brief Samples by reservoir, Vitter's Algorithm R, for an input population:
 *        the first _n copied, then the i-th element, counting from 1, takes the
 *        place of one of them with the chance _n / i.
 *
 * @param[in]     _first  the first element.
 * @param[in]     _last   one past the last element.
 * @param[in]     _out    where the first goes: a random access iterator.
 * @param[in]     _n      how many to take.
 * @param[in,out] _g      where the random numbers come from.
 * @return one past the last that was written.
 */
template<typename PopIt,
         typename SampleIt,
         typename Distance,
         typename URBG>
RE_STD_CONSTEXPR_CPP14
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
    typedef typename iterator_traits<SampleIt>::difference_type difference_type;

    internal::random_word seen = 0;
    const internal::random_word count =
        (_n > 0) ? static_cast<internal::random_word>(_n) : 0u;

    for (; ( (_first != _last) && (seen < count) ); ++_first)
    {
        _out[static_cast<difference_type>(seen)] = *_first;
        ++seen;
    }
    if (seen < count)
    {
        return _out + static_cast<difference_type>(seen);
    }

    for (; ( (count > 0) && (_first != _last) ); ++_first)
    {
        const internal::random_word place = internal::random_below(_g, seen);

        if (place < count)
        {
            _out[static_cast<difference_type>(place)] = *_first;
        }
        ++seen;
    }

    return _out + static_cast<difference_type>(count);
}


//==============================================================================
// 3.  SAMPLE - PUBLIC ENTRY
//==============================================================================

/**
 * @brief Writes min(_n, N) elements of the range, any with the same chance, to
 *        _out.
 *
 * @note  It picks its algorithm by the population's iterator category; the
 *        header says which and why.
 * @param[in]     _first  the first element.
 * @param[in]     _last   one past the last element.
 * @param[in]     _out    where the first goes.
 * @param[in]     _n      how many to take.
 * @param[in,out] _g      where the random numbers come from.
 * @return one past the last that was written.
 */
template<typename PopIt,
         typename SampleIt,
         typename Distance,
         typename URBG>
RE_STD_CONSTEXPR_CPP14
SampleIt
sample(
    PopIt    _first,
    PopIt    _last,
    SampleIt _out,
    Distance _n,
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    URBG&&   _g
#else
    URBG&    _g
#endif
)
{
    typedef typename iterator_traits<PopIt>::iterator_category category;

    return _sample_impl_(_first, _last, _out, _n, _g, category());
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SAMPLE_HPP
