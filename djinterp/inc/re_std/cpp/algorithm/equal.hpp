/*******************************************************************************
* djinterp [re_std]                                                    equal.hpp
*
* equal algorithm header:
*   Whether two ranges hold equal elements in the same order. Four overloads:
*   - 3-arg, default operator==        (C++98)
*   - 3-arg, custom binary predicate   (C++98)
*   - 4-arg, default operator==        (C++14 in std; back-ported)
*   - 4-arg, custom binary predicate   (C++14 in std; back-ported)
*
*   PORTABILITY:
*   - The 4-arg forms (with a second end iterator) were added in C++14, and also
*     find ranges of two lengths unequal. re_std back-ports them to C++98 (no
*     language blocker).
*   - The 4-arg forms compare two random-access ranges' lengths first, and no
*     element where they differ.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::equal, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/equal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: LENGTHS THAT DIFFER
    ------------------------------
2.  EQUAL (3-ARG, DEFAULT ==)
    -------------------------
3.  EQUAL (3-ARG + CUSTOM PRED)
    ---------------------------
4.  EQUAL (4-ARG, DEFAULT ==)
    -------------------------
5.  EQUAL (4-ARG + CUSTOM PRED)
    ---------------------------
*/

#ifndef RE_STD_ALGORITHM_EQUAL_HPP
#define RE_STD_ALGORITHM_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"             // iterator_traits
#include "../iterator/random_access_iterator_tag.hpp"  // the tag
#include "../type_traits/integral_constant.hpp"        // true_type, false_type
#include "../type_traits/is_base_of.hpp"               // is_base_of


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: LENGTHS THAT DIFFER
//==============================================================================

namespace internal
{

    // is_random_access_pair
    //   trait: whether the lengths of two ranges can be compared in one step.
    template<typename IterA,
             typename IterB>
    struct is_random_access_pair
        : integral_constant<
              bool,
              ( (is_base_of<
                     random_access_iterator_tag,
                     typename iterator_traits<IterA>::iterator_category>
                     ::value) &&
                (is_base_of<
                     random_access_iterator_tag,
                     typename iterator_traits<IterB>::iterator_category>
                     ::value) )>
    {};

    /**
     * @brief Whether two ranges are known to be of two lengths, before a look
     *        at an element.
     *
     * @param[in] _first1  the first range's first element.
     * @param[in] _last1   one past its last.
     * @param[in] _first2  the second range's first element.
     * @param[in] _last2   one past its last.
     * @return true if they are.
     */
    template<typename IterA,
             typename IterB>
    RE_STD_CONSTEXPR_CPP14
    bool
    lengths_differ(
        IterA _first1,
        IterA _last1,
        IterB _first2,
        IterB _last2,
        true_type
    )
    {
        return (_last1 - _first1) != (_last2 - _first2);
    }

    /**
     * @brief Says so where they would have to be gone through.
     *
     * @return false.
     */
    template<typename IterA,
             typename IterB>
    RE_STD_CONSTEXPR_CPP14
    bool
    lengths_differ(
        const IterA&,
        const IterA&,
        const IterB&,
        const IterB&,
        false_type
    )
    {
        return false;
    }

}  // internal


//==============================================================================
// 2.  EQUAL (3-ARG, DEFAULT ==)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and the range at _first2 are equal, element
 *        by element, by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @pre    The second range is at least as long.
 * @return true when no element differs.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2
)
{
    while (_first1 != _last1)
    {
        if (!(*_first1 == *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    return true;
}


//==============================================================================
// 3.  EQUAL (3-ARG + CUSTOM PRED)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and the range at _first2 are equal, element
 *        by element, by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _pred    the equality predicate.
 * @pre    The second range is at least as long.
 * @return true when no element differs.
 */
template<typename InputIt1,
         typename InputIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1   _first1,
    InputIt1   _last1,
    InputIt2   _first2,
    BinaryPred _pred
)
{
    while (_first1 != _last1)
    {
        if (!_pred(*_first1, *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    return true;
}


//==============================================================================
// 4.  EQUAL (4-ARG, DEFAULT ==)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and [_first2, _last2) are equal, element by
 *        element, by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return true when no element differs and the lengths do not.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2
)
{
    if (internal::lengths_differ(
            _first1,
            _last1,
            _first2,
            _last2,
            integral_constant<
                bool,
                internal::is_random_access_pair<InputIt1, InputIt2>::value>()))
    {
        return false;
    }

    while ( (_first1 != _last1) &&
            (_first2 != _last2) )
    {
        if (!(*_first1 == *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    // equal only where both end
    return ( (_first1 == _last1) &&
             (_first2 == _last2) );
}


//==============================================================================
// 5.  EQUAL (4-ARG + CUSTOM PRED)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and [_first2, _last2) are equal, element by
 *        element, by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _pred    the equality predicate.
 * @return true when no element differs and the lengths do not.
 */
template<typename InputIt1,
         typename InputIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1   _first1,
    InputIt1   _last1,
    InputIt2   _first2,
    InputIt2   _last2,
    BinaryPred _pred
)
{
    if (internal::lengths_differ(
            _first1,
            _last1,
            _first2,
            _last2,
            integral_constant<
                bool,
                internal::is_random_access_pair<InputIt1, InputIt2>::value>()))
    {
        return false;
    }

    while ( (_first1 != _last1) &&
            (_first2 != _last2) )
    {
        if (!_pred(*_first1, *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    // equal only where both end
    return ( (_first1 == _last1) &&
             (_first2 == _last2) );
}

}  // re_std


#endif  // RE_STD_ALGORITHM_EQUAL_HPP
