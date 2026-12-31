/*******************************************************************************
* re_std [vector]                                             vector_compare.hpp
*
* The comparisons of vectors:
*   two are equal when they have as many elements, each equal to its fellow, and
* otherwise the first that differs says which one is before the other, as words
* are in a dictionary.
*
*   FROM C++20 there are == and <=>, and the language makes the others of them;
* an element without a <=> is ordered by its <. Below that there are all six.
*
*   ELEMENTS THAT ARE INTEGERS are compared as bytes for ==, many at once, and
* the bits of a vector<bool> by the word.
*
* HOW TO USE
* ----------
*   Include this header for the operators of re_std::vector, part of re_std's
* <vector>.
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
* path:      /include/re_std/cpp/vector/vector_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW TWO RUNS OF ELEMENTS COMPARE
    --------------------------------
2.  EQUAL OR NOT
    ------------
3.  WHICH ONE IS BEFORE THE OTHER
    -----------------------------
*/

#ifndef RE_STD_VECTOR_COMPARE_HPP
#define RE_STD_VECTOR_COMPARE_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "./vector.hpp"                          // vector
#include "../iterator/pointer_iterator.hpp"      // pointer_iterator
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_integral.hpp"        // is_integral

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/synth_three_way.hpp"            // synth_three_way
    #include "../type_traits/is_constant_evaluated.hpp"  // the function

    // std
    #include <compare>  // strong_ordering
#endif

// std
#include <cstddef>  // size_t, ptrdiff_t
#include <cstring>  // memcmp


namespace re_std
{


//==============================================================================
// 1.  HOW TWO RUNS OF ELEMENTS COMPARE
//==============================================================================

namespace internal
{

    /**
     * @brief Tests whether two runs of integers are equal, as bytes.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many elements each has.
     * @return true when they are.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    bool
    vector_same_bytes(
        const Type* _lhs,
        const Type* _rhs,
        std::size_t _count,
        true_type
    ) RE_STD_NOEXCEPT
    {
        return ( (_count == 0) ||
                 (std::memcmp(_lhs, _rhs, _count * sizeof(Type)) == 0) );
    }

    /**
     * @brief Tests whether two runs of elements are equal, one by one.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many elements each has.
     * @return true when they are.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    bool
    vector_same_bytes(
        const Type* _lhs,
        const Type* _rhs,
        std::size_t _count,
        false_type
    )
    {
        for (std::size_t i = 0; i < _count; ++i)
        {
            if (!(_lhs[i] == _rhs[i]))
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Tests whether two runs of elements are equal.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many elements each has.
     * @return true when they are.
     */
    template<typename Type,
             typename Container>
    RE_STD_CONSTEXPR_CPP20
    bool
    vector_same(
        const pointer_iterator<const Type*, Container>& _lhs,
        const pointer_iterator<const Type*, Container>& _rhs,
        std::size_t                                     _count
    )
    {
        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            if (re_std::is_constant_evaluated())
            {
                return internal::vector_same_bytes(_lhs.base(),
                                                   _rhs.base(),
                                                   _count,
                                                   false_type());
            }
        #endif

        return internal::vector_same_bytes(
            _lhs.base(),
            _rhs.base(),
            _count,
            integral_constant<bool, is_integral<Type>::value>());
    }

    /**
     * @brief Finds the first place where two runs of elements differ in their
     *        order.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many elements are looked at.
     * @return the place, or the count where they do not.
     */
    template<typename Type,
             typename Container>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    vector_differ(
        const pointer_iterator<const Type*, Container>& _lhs,
        const pointer_iterator<const Type*, Container>& _rhs,
        std::size_t                                     _count
    )
    {
        const Type* const lhs = _lhs.base();
        const Type* const rhs = _rhs.base();
        std::size_t       at  = 0;

        while ( (at != _count)          &&
                (!(lhs[at] < rhs[at]))  &&
                (!(rhs[at] < lhs[at])) )
        {
            ++at;
        }

        return at;
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two runs of elements by the first that differ.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many elements are looked at.
     * @return their order; equal, where none do.
     */
    template<typename Type,
             typename Container>
    constexpr
    synth_three_way_result<Type>
    vector_order(
        const pointer_iterator<const Type*, Container>& _lhs,
        const pointer_iterator<const Type*, Container>& _rhs,
        std::size_t                                     _count
    )
    {
        for (std::size_t i = 0; i < _count; ++i)
        {
            const synth_three_way_result<Type> order =
                internal::synth_three_way(_lhs[static_cast<std::ptrdiff_t>(i)],
                                          _rhs[static_cast<std::ptrdiff_t>(i)]);

            if (order != 0)
            {
                return order;
            }
        }

        return std::strong_ordering::equal;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal


//==============================================================================
// 2.  EQUAL OR NOT
//==============================================================================

/**
 * @brief Tests whether two vectors have equal elements.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    const vector<Type, Allocator>& _lhs,
    const vector<Type, Allocator>& _rhs
)
{
    return ( (_lhs.size() == _rhs.size()) &&
             (vector_same(_lhs.begin(),
                          _rhs.begin(),
                          _lhs.size())) );
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests whether two vectors differ.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    const vector<Type, Allocator>& _lhs,
    const vector<Type, Allocator>& _rhs
)
{
    return !(_lhs == _rhs);
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER


//==============================================================================
// 3.  WHICH ONE IS BEFORE THE OTHER
//==============================================================================

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders two vectors by the first elements that differ, or by their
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
    const vector<Type, Allocator>& _lhs,
    const vector<Type, Allocator>& _rhs
)
{
    const std::size_t least = (_lhs.size() < _rhs.size()) ? _lhs.size()
                                                          : _rhs.size();

    const internal::synth_three_way_result<Type> order =
        vector_order(_lhs.begin(),
                     _rhs.begin(),
                     least);

    if (order != 0)
    {
        return order;
    }

    return _lhs.size() <=> _rhs.size();
}

#else

/**
 * @brief Tests whether a vector is before another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator<(
    const vector<Type, Allocator>& _lhs,
    const vector<Type, Allocator>& _rhs
)
{
    const std::size_t least = (_lhs.size() < _rhs.size()) ? _lhs.size()
                                                          : _rhs.size();
    const std::size_t at    = vector_differ(_lhs.begin(),
                                            _rhs.begin(),
                                            least);

    return (at != least) ? static_cast<bool>(_lhs[at] < _rhs[at])
                         : (_lhs.size() < _rhs.size());
}

/**
 * @brief Tests whether a vector is after another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator>(
    const vector<Type, Allocator>& _lhs,
    const vector<Type, Allocator>& _rhs
)
{
    return (_rhs < _lhs);
}

/**
 * @brief Tests whether a vector is not after another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator<=(
    const vector<Type, Allocator>& _lhs,
    const vector<Type, Allocator>& _rhs
)
{
    return !(_rhs < _lhs);
}

/**
 * @brief Tests whether a vector is not before another.
 *
 * @param[in] _lhs  the first.
 * @param[in] _rhs  the second.
 * @return true when it is.
 */
template<typename Type,
         typename Allocator>
bool
operator>=(
    const vector<Type, Allocator>& _lhs,
    const vector<Type, Allocator>& _rhs
)
{
    return !(_lhs < _rhs);
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_VECTOR_COMPARE_HPP
