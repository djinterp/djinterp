/*******************************************************************************
* re_std [queue]                                               queue_compare.hpp
*
* The comparisons of queues:
*   those of their containers, from the front to the back. All six ask the
* container for the same operator, and from C++20 there is <=> as well, where
* the container has one.
*
* HOW TO USE
* ----------
*   Include this header for the operators of re_std::queue, part of re_std's
* <queue>.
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
* path:      /include/re_std/cpp/queue/queue_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_QUEUE_COMPARE_HPP
#define RE_STD_QUEUE_COMPARE_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "./queue.hpp"                      // queue
#include "../deque/deque_compare.hpp"       // those of a deque
#include "../memory/container_adaptor.hpp"  // adaptor_key

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/compare_three_way_result.hpp"  // the trait
    #include "../compare/three_way_comparable.hpp"      // the concept
#endif


namespace re_std
{

/**
 * @brief Tests whether two queues have equal containers.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when they have.
 */
template<typename Type,
         typename Container>
RE_STD_CONSTEXPR_CPP14
bool
operator==(
    const queue<Type, Container>& _lhs,
    const queue<Type, Container>& _rhs
)
{
    return (internal::adaptor_key::of(_lhs) ==
            internal::adaptor_key::of(_rhs));
}

/**
 * @brief Tests whether two queues have containers that differ.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when they do.
 */
template<typename Type,
         typename Container>
RE_STD_CONSTEXPR_CPP14
bool
operator!=(
    const queue<Type, Container>& _lhs,
    const queue<Type, Container>& _rhs
)
{
    return (internal::adaptor_key::of(_lhs) !=
            internal::adaptor_key::of(_rhs));
}

/**
 * @brief Tests whether a queue's container is before another's.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Container>
RE_STD_CONSTEXPR_CPP14
bool
operator<(
    const queue<Type, Container>& _lhs,
    const queue<Type, Container>& _rhs
)
{
    return (internal::adaptor_key::of(_lhs) <
            internal::adaptor_key::of(_rhs));
}

/**
 * @brief Tests whether a queue's container is after another's.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Container>
RE_STD_CONSTEXPR_CPP14
bool
operator>(
    const queue<Type, Container>& _lhs,
    const queue<Type, Container>& _rhs
)
{
    return (internal::adaptor_key::of(_lhs) >
            internal::adaptor_key::of(_rhs));
}

/**
 * @brief Tests whether a queue's container is not after another's.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Container>
RE_STD_CONSTEXPR_CPP14
bool
operator<=(
    const queue<Type, Container>& _lhs,
    const queue<Type, Container>& _rhs
)
{
    return (internal::adaptor_key::of(_lhs) <=
            internal::adaptor_key::of(_rhs));
}

/**
 * @brief Tests whether a queue's container is not before another's.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Container>
RE_STD_CONSTEXPR_CPP14
bool
operator>=(
    const queue<Type, Container>& _lhs,
    const queue<Type, Container>& _rhs
)
{
    return (internal::adaptor_key::of(_lhs) >=
            internal::adaptor_key::of(_rhs));
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders two queues as their containers are.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return the order, of the category that the containers have.
 */
template<typename Type,
         three_way_comparable Container>
constexpr
typename compare_three_way_result<Container>::type
operator<=>(
    const queue<Type, Container>& _lhs,
    const queue<Type, Container>& _rhs
)
{
    return (internal::adaptor_key::of(_lhs) <=>
            internal::adaptor_key::of(_rhs));
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_QUEUE_COMPARE_HPP
