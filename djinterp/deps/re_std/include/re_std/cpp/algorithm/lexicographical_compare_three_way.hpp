/*******************************************************************************
* re_std [algorithm]                       lexicographical_compare_three_way.hpp
*
* lexicographical_compare_three_way algorithm header:
*   lexicographical_compare_three_way - the ordering counterpart of
* lexicographical_compare, returning a comparison CATEGORY rather than a bool.
*
*   WHY THE BOOL VERSION IS NOT ENOUGH.
*   lexicographical_compare answers "is a < b", so deciding between less,
* equal and greater takes TWO passes: compare(a, b) then compare(b, a). This
* returns the whole answer in one pass, which is what makes it the right
* primitive for a container's operator<=>.
*
*   THE RETURN TYPE COMES FROM THE COMPARATOR, not from the elements, so the
* caller controls the strength. compare_three_way gives the elements' own
* category; passing compare_partial_order_fallback yields partial_ordering even
* for elements that could manage strong. The trailing return type is spelled as
* decltype of the comparator call for exactly that reason.
*
*   THE TAIL CASES ARE WHERE THIS GOES WRONG IF WRITTEN CARELESSLY. Once one
* range is exhausted the answer is decided by LENGTH, not by any element, and
* the result must still be expressible in the comparator's category. The
* strong_ordering values below convert implicitly to weak_ordering and
* partial_ordering, so the same three returns are correct at every strength.
*
*   STD IS C++20; re_std IS C++20 - a hard ceiling, since the return type is a
* comparison category and those do not exist below C++20.
*
* HOW TO USE
* ----------
*   Include this header for re_std::lexicographical_compare_three_way, part of
* re_std's <algorithm>; it needs C++20 or later.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/algorithm/lexicographical_compare_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_LEXICOGRAPHICAL_COMPARE_THREE_WAY_HPP
#define RE_STD_ALGORITHM_LEXICOGRAPHICAL_COMPARE_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

#include "../type_traits/type_traits.hpp"    // is_convertible
#include "../compare/compare"                // compare
#include "../compare/compare_three_way.hpp"  // compare_three_way


namespace re_std
{

/**
 * @brief Orders two ranges in dictionary order by _comp, a three-way comparison
 *        (C++20).
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _comp    the three-way comparison.
 * @return the first unequal pair's ordering, else the lengths' ordering.
 */
template<typename InputIt1,
         typename InputIt2,
         typename Compare>
RE_STD_CONSTEXPR
auto
lexicographical_compare_three_way(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2,
    Compare  _comp
) -> decltype(_comp(*_first1, *_first2))
{
    typedef decltype(_comp(*_first1,
                          *_first2)) category;

    static_assert(is_convertible<category, strong_ordering>::value
                      || is_convertible<category, weak_ordering>::value
                      || is_convertible<category, partial_ordering>::value,
                  "the comparator must return a comparison category type");

    for (; _first1 != _last1 && _first2 != _last2; ++_first1, ++_first2)
    {
        const category result = _comp(*_first1,
                                      *_first2);
        if (result != 0)
        {
            return result;
        }
    }

    //   both ranges agree as far as the shorter one goes, so length decides.
    // These strong_ordering values convert to whatever category is.
    return _first1 != _last1 ? static_cast<category>(strong_ordering::greater)
         : _first2 != _last2 ? static_cast<category>(strong_ordering::less)
                           : static_cast<category>(strong_ordering::equal);
}

/**
 * @brief Orders two ranges in dictionary order by compare_three_way (C++20).
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return the first unequal pair's ordering, else the lengths' ordering.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR
auto
lexicographical_compare_three_way(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2
) -> decltype(compare_three_way()(*_first1, *_first2))
{
    return re_std::lexicographical_compare_three_way(
        _first1, _last1, _first2, _last2, compare_three_way());
}

}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_ALGORITHM_LEXICOGRAPHICAL_COMPARE_THREE_WAY_HPP
