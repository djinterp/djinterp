/*******************************************************************************
* re_std [deque]                                               deque_compare.hpp
*
* The comparisons of deques:
*   two are equal when they have as many elements, each equal to its fellow, and
* otherwise the first that differs says which one is before the other, as words
* are in a dictionary.
*
*   FROM C++20 there are == and <=>, and the language makes the others of them;
* an element without a <=> is ordered by its <. Below that there are all six.
*
* HOW TO USE
* ----------
*   Include this header for the operators of re_std::deque, part of re_std's
* <deque>.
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
* path:      /include/re_std/cpp/deque/deque_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_DEQUE_COMPARE_HPP
#define RE_STD_DEQUE_COMPARE_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./deque.hpp"             // deque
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
 * @brief Tests whether two deques have equal elements.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when they have.
 */
template<typename Type,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    const deque<Type, Allocator>& _lhs,
    const deque<Type, Allocator>& _rhs
)
{
    return ( (_lhs.size() == _rhs.size()) &&
             (re_std::equal(_lhs.begin(),
                            _lhs.end(),
                            _rhs.begin())) );
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders two deques by the first elements that differ, or by their
 *        sizes.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return the order, of the category that the elements have.
 */
template<typename Type,
         typename Allocator>
constexpr
internal::synth_three_way_result<Type>
operator<=>(
    const deque<Type, Allocator>& _lhs,
    const deque<Type, Allocator>& _rhs
)
{
    return re_std::lexicographical_compare_three_way(
        _lhs.begin(),
        _lhs.end(),
        _rhs.begin(),
        _rhs.end(),
        [](const Type& _left, const Type& _right)
        {
            return internal::synth_three_way(_left,
                                             _right);
        });
}

#else

/**
 * @brief Tests whether two deques differ.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when they do.
 */
template<typename Type,
         typename Allocator>
bool
operator!=(
    const deque<Type, Allocator>& _lhs,
    const deque<Type, Allocator>& _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests whether a deque is before another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator<(
    const deque<Type, Allocator>& _lhs,
    const deque<Type, Allocator>& _rhs
)
{
    return re_std::lexicographical_compare(_lhs.begin(),
                                           _lhs.end(),
                                           _rhs.begin(),
                                           _rhs.end());
}

/**
 * @brief Tests whether a deque is after another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator>(
    const deque<Type, Allocator>& _lhs,
    const deque<Type, Allocator>& _rhs
)
{
    return (_rhs < _lhs);
}

/**
 * @brief Tests whether a deque is not after another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator<=(
    const deque<Type, Allocator>& _lhs,
    const deque<Type, Allocator>& _rhs
)
{
    return !(_rhs < _lhs);
}

/**
 * @brief Tests whether a deque is not before another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator>=(
    const deque<Type, Allocator>& _lhs,
    const deque<Type, Allocator>& _rhs
)
{
    return !(_lhs < _rhs);
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_DEQUE_COMPARE_HPP
