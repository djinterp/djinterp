/*******************************************************************************
* djinterp [re_std]                                           is_permutation.hpp
*
* is_permutation algorithm header:
*   True iff the second range is a rearrangement of the first.
*
*   Four overloads:
*     is_permutation(f1, l1, f2)                 3-arg, operator==
*     is_permutation(f1, l1, f2, pred)           3-arg, predicate
*     is_permutation(f1, l1, f2, l2)             4-arg, operator==
*     is_permutation(f1, l1, f2, l2, pred)       4-arg, predicate
*
*   STRATEGY:
*   Strip the common matching prefix first - the usual case where the
* ranges are equal then costs O(N) and never reaches the quadratic
* phase. For the remaining suffix, each distinct element is counted in
* both ranges and the counts compared; elements already seen earlier
* in the suffix are skipped so each distinct value is counted once.
* Worst case O(N^2), which is what the standard permits for forward
* iterators.
*
*   PORTABILITY:
*   - std::is_permutation is C++11 (3-arg); the 4-arg forms arrived in
*     C++14. re_std back-ports all four to C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - The 4-arg forms compare lengths up front and return false on a
*     mismatch, so an unequal-length pair costs only the distance walk.
*
*   The predicate must be an EQUIVALENCE relation, not an ordering.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_permutation, part of re_std's
* <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/is_permutation.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_PERMUTATION (3-ARG, PREDICATE)
    ---------------------------------
2.  IS_PERMUTATION (3-ARG, operator==)
    ----------------------------------
3.  IS_PERMUTATION (4-ARG, PREDICATE)
    ---------------------------------
4.  IS_PERMUTATION (4-ARG, operator==)
    ----------------------------------
*/

#ifndef RE_STD_ALGORITHM_IS_PERMUTATION_HPP
#define RE_STD_ALGORITHM_IS_PERMUTATION_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./equal.hpp"       // lengths_differ, is_random_access_pair


namespace re_std
{

namespace internal
{

    /**
     * @brief Tests, by counting, whether two equal-length ranges are
     *        rearrangements of each other; the common prefix is already
     *        stripped.
     *
     * @param[in] _first1  the first range's first element.
     * @param[in] _last1   one past its last.
     * @param[in] _first2  the second range's first element.
     * @param[in] _last2   one past its last.
     * @param[in] _pred    the equality predicate.
     * @pre    _pred is an equivalence.
     * @return true when they are.
     */
    template<typename ForwardIt1,
             typename ForwardIt2,
             typename Pred>
    RE_STD_CONSTEXPR_CPP14
    bool
    is_permutation_tail(
        ForwardIt1 _first1,
        ForwardIt1 _last1,
        ForwardIt2 _first2,
        ForwardIt2 _last2,
        Pred       _pred
    )
    {
        for (ForwardIt1 i = _first1; i != _last1; ++i)
        {
            // skip a value already accounted for by an earlier pass
            bool seen = false;
            for (ForwardIt1 j = _first1; j != i; ++j)
            {
                if (_pred(*j, *i))
                {
                    seen = true;
                    break;
                }
            }
            if (seen)
            {
                continue;
            }

            std::size_t count2 = 0;
            for (ForwardIt2 k = _first2; k != _last2; ++k)
            {
                if (_pred(*k, *i))
                {
                    ++count2;
                }
            }
            if (count2 == 0)
            {
                return false;
            }

            std::size_t count1 = 0;
            for (ForwardIt1 j = i; j != _last1; ++j)
            {
                if (_pred(*j, *i))
                {
                    ++count1;
                }
            }
            if (count1 != count2)
            {
                return false;
            }
        }

        return true;
    }

    // is_permutation_eq
    //   trait: the default equivalence, operator==. A named functor
    // rather than a lambda so the C++98 tier can use it too.
    struct is_permutation_eq
    {
        /**
         * @brief Compares two values with ==: is_permutation's default
         *        predicate.
         *
         * @param[in] _a  the first value.
         * @param[in] _b  the second value.
         * @return _a == _b.
         */
        template<typename A,
                 typename B>
        RE_STD_CONSTEXPR
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return _a == _b;
        }
    };

}  // internal


//==============================================================================
// 1.  IS_PERMUTATION (3-ARG, PREDICATE)
//==============================================================================

/**
 * @brief Tests whether the range at _first2, as long as [_first1, _last1), is a
 *        rearrangement of it, by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _pred    the equality predicate.
 * @pre    _pred is an equivalence, and the second range is long enough.
 * @return true when it is.
 */
template<typename ForwardIt1,
         typename ForwardIt2,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
bool
is_permutation(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2,
    Pred       _pred
)
{
    // strip the common prefix
    for (; _first1 != _last1; ++_first1, (void)++_first2)
    {
        if (!_pred(*_first1, *_first2))
        {
            break;
        }
    }
    if (_first1 == _last1)
    {
        return true;
    }

    // walk out the second range's end, which it has to have
    ForwardIt2 last2 = _first2;
    for (ForwardIt1 walk = _first1; walk != _last1; ++walk)
    {
        ++last2;
    }

    return internal::is_permutation_tail(_first1, _last1,
                                         _first2, last2, _pred);
}


//==============================================================================
// 2.  IS_PERMUTATION (3-ARG, operator==)
//==============================================================================

/**
 * @brief Tests whether the range at _first2, as long as [_first1, _last1), is a
 *        rearrangement of it, by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @pre    The second range is long enough.
 * @return true when it is.
 */
template<typename ForwardIt1,
         typename ForwardIt2>
RE_STD_CONSTEXPR_CPP14
bool
is_permutation(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2
)
{
    return re_std::is_permutation(_first1, _last1, _first2,
                                 internal::is_permutation_eq());
}


//==============================================================================
// 3.  IS_PERMUTATION (4-ARG, PREDICATE)
//==============================================================================

/**
 * @brief Tests whether two bounded ranges are rearrangements of each other, by
 *        _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _pred    the equality predicate.
 * @pre    _pred is an equivalence.
 * @return true when they are; false for unequal lengths.
 */
template<typename ForwardIt1,
         typename ForwardIt2,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
bool
is_permutation(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2,
    ForwardIt2 _last2,
    Pred       _pred
)
{
    // two lengths that can be compared in one step are, before any element
    if (internal::lengths_differ(
            _first1,
            _last1,
            _first2,
            _last2,
            integral_constant<
                bool,
                internal::is_random_access_pair<ForwardIt1,
                                                ForwardIt2>::value>()))
    {
        return false;
    }

    // strip the common prefix
    for (; (_first1 != _last1) && (_first2 != _last2);
         ++_first1, (void)++_first2)
    {
        if (!_pred(*_first1, *_first2))
        {
            break;
        }
    }
    if ( (_first1 == _last1) || (_first2 == _last2) )
    {
        return ( (_first1 == _last1) && (_first2 == _last2) );
    }

    // as many of the one have to be left as of the other
    {
        ForwardIt1 rest1 = _first1;
        ForwardIt2 rest2 = _first2;
        for (; (rest1 != _last1) && (rest2 != _last2); ++rest1, (void)++rest2)
        {
            // empty
        }
        if ( (rest1 != _last1) || (rest2 != _last2) )
        {
            return false;
        }
    }

    return internal::is_permutation_tail(_first1, _last1,
                                         _first2, _last2, _pred);
}


//==============================================================================
// 4.  IS_PERMUTATION (4-ARG, operator==)
//==============================================================================

/**
 * @brief Tests whether two bounded ranges are rearrangements of each other, by
 *        operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return true when they are; false for unequal lengths.
 */
template<typename ForwardIt1,
         typename ForwardIt2>
RE_STD_CONSTEXPR_CPP14
bool
is_permutation(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2,
    ForwardIt2 _last2
)
{
    return re_std::is_permutation(_first1, _last1, _first2, _last2,
                                 internal::is_permutation_eq());
}

}  // re_std


#endif  // RE_STD_ALGORITHM_IS_PERMUTATION_HPP
