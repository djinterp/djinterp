/*******************************************************************************
* re_std [set]                                              multiset_compare.hpp
*
* The comparisons of multisets:
*   two are equal when they have as many elements, each equal to its fellow, and
* otherwise the first that differs says which one is before the other, as words
* are in a dictionary. The elements are compared by their own == and <=>, or <,
* and not by the order of the multisets, as std has it.
*
*   FROM C++20 there are == and <=>, and the language makes the others of them;
* an element without a <=> is ordered by its <. Below that there are all six.
*
* HOW TO USE
* ----------
*   Include this header for the operators of re_std::multiset, part of
* re_std's <set>.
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
* path:      /include/re_std/cpp/set/multiset_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_SET_MULTISET_COMPARE_HPP
#define RE_STD_SET_MULTISET_COMPARE_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./multiset.hpp"          // multiset
#include "../algorithm/equal.hpp"  // equal

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../algorithm/lexicographical_compare_three_way.hpp"  // it
    #include "../compare/synth_three_way.hpp"  // synth_three_way, _result
#else
    // re_std
    #include "../algorithm/lexicographical_compare.hpp"  // the function
#endif


namespace re_std
{

/**
 * @brief Tests whether two multisets have equal elements.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when they have.
 */
template<typename Key,
         typename Compare,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    const multiset<Key, Compare, Allocator>& _lhs,
    const multiset<Key, Compare, Allocator>& _rhs
)
{
    return ( (_lhs.size() == _rhs.size()) &&
             (re_std::equal(_lhs.begin(),
                            _lhs.end(),
                            _rhs.begin())) );
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders two multisets by the first elements that differ, or by their
 *        sizes.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return the order, of the category that the elements have.
 */
template<typename Key,
         typename Compare,
         typename Allocator>
constexpr
internal::synth_three_way_result<Key>
operator<=>(
    const multiset<Key, Compare, Allocator>& _lhs,
    const multiset<Key, Compare, Allocator>& _rhs
)
{
    return re_std::lexicographical_compare_three_way(
        _lhs.begin(),
        _lhs.end(),
        _rhs.begin(),
        _rhs.end(),
        [](const Key& _left, const Key& _right)
        {
            return internal::synth_three_way(_left,
                                             _right);
        });
}

#else

/**
 * @brief Tests whether two multisets differ.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when they do.
 */
template<typename Key,
         typename Compare,
         typename Allocator>
bool
operator!=(
    const multiset<Key, Compare, Allocator>& _lhs,
    const multiset<Key, Compare, Allocator>& _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests whether a multiset is before another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Key,
         typename Compare,
         typename Allocator>
bool
operator<(
    const multiset<Key, Compare, Allocator>& _lhs,
    const multiset<Key, Compare, Allocator>& _rhs
)
{
    return re_std::lexicographical_compare(_lhs.begin(),
                                           _lhs.end(),
                                           _rhs.begin(),
                                           _rhs.end());
}

/**
 * @brief Tests whether a multiset is after another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Key,
         typename Compare,
         typename Allocator>
bool
operator>(
    const multiset<Key, Compare, Allocator>& _lhs,
    const multiset<Key, Compare, Allocator>& _rhs
)
{
    return (_rhs < _lhs);
}

/**
 * @brief Tests whether a multiset is not after another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Key,
         typename Compare,
         typename Allocator>
bool
operator<=(
    const multiset<Key, Compare, Allocator>& _lhs,
    const multiset<Key, Compare, Allocator>& _rhs
)
{
    return !(_rhs < _lhs);
}

/**
 * @brief Tests whether a multiset is not before another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Key,
         typename Compare,
         typename Allocator>
bool
operator>=(
    const multiset<Key, Compare, Allocator>& _lhs,
    const multiset<Key, Compare, Allocator>& _rhs
)
{
    return !(_lhs < _rhs);
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_SET_MULTISET_COMPARE_HPP
