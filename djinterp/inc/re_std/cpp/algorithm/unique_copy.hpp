/*******************************************************************************
* djinterp [re_std]                                              unique_copy.hpp
*
* unique_copy algorithm header:
*   Out-of-place sibling of unique. Copies elements from
* [_first, _last) into the output range starting at _d_first, collapsing
* each run of consecutive duplicates to a single representative.
* Returns the iterator one past the last element written. Two overloads:
*   - default operator==
*   - custom binary predicate
*
*   WHAT IT COMPARES WITH:
*   The element that was copied last: in the input, if its iterators are forward
* ones; if not, in the output, if that can be read and has the same elements;
* and otherwise in a copy of it. Only the last asks that an element can be
* copied for itself, as std does.
*
*   PORTABILITY:
*   - std::unique_copy is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unique_copy, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/unique_copy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL
    --------
2.  UNIQUE_COPY (CUSTOM PRED)
    -------------------------
3.  UNIQUE_COPY (DEFAULT ==)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_UNIQUE_COPY_HPP
#define RE_STD_ALGORITHM_UNIQUE_COPY_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../iterator/forward_iterator_tag.hpp"  // forward_iterator_tag
#include "../iterator/iterator_traits.hpp"       // iterator_traits
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_base_of.hpp"         // is_base_of
#include "../type_traits/is_same.hpp"            // is_same


namespace re_std
{


//==============================================================================
// 1.  INTERNAL
//==============================================================================

namespace internal
{

    // is_gone_through_again
    //   trait: whether an iterator is a forward one, at the least.
    template<typename Iter>
    struct is_gone_through_again
        : is_base_of<forward_iterator_tag,
                     typename iterator_traits<Iter>::iterator_category>
    {};

    // unique_copy_how
    //   trait: with what unique_copy compares: with the input, 0; with the
    // output, 1; with a copy, 2.
    template<typename InputIt,
             typename OutputIt,
             bool     IsForward = is_gone_through_again<InputIt>::value>
    struct unique_copy_how
        : integral_constant<int, 0>
    {};

    // unique_copy_how<InputIt, OutputIt, false>
    //   trait: where the input cannot be read again.
    template<typename InputIt,
             typename OutputIt>
    struct unique_copy_how<InputIt, OutputIt, false>
        : integral_constant<
              int,
              ( ( (is_gone_through_again<OutputIt>::value) &&
                  (is_same<
                      typename iterator_traits<InputIt>::value_type,
                      typename iterator_traits<OutputIt>::value_type>
                      ::value) )
                    ? 1
                    : 2 )>
    {};

    // unique_copy_same
    //   functor: ==, of whatever two elements.
    struct unique_copy_same
    {
        /**
         * @brief Compares two elements.
         *
         * @param[in] _a  the first element.
         * @param[in] _b  the second element.
         * @return _a == _b.
         */
        template<typename A,
                 typename B>
        RE_STD_CONSTEXPR
        bool
        operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return (_a == _b);
        }
    };

    /**
     * @brief unique_copy that looks at the input again.
     *
     * @param[in] _first    the first element.
     * @param[in] _last     one past the last element.
     * @param[in] _d_first  the start of the output.
     * @param[in] _pred     the equality predicate.
     * @return one past the last element written. _d_first for an empty input.
     */
    template<typename InputIt,
             typename OutputIt,
             typename BinaryPred>
    RE_STD_CONSTEXPR_CPP14
    OutputIt
    unique_copy_by(
        InputIt     _first,
        InputIt     _last,
        OutputIt    _d_first,
        BinaryPred& _pred,
        integral_constant<int, 0>
    )
    {
        InputIt kept = _first;

        *_d_first = *_first;
        ++_d_first;
        for (++_first; _first != _last; ++_first)
        {
            if (!_pred(*kept, *_first))
            {
                *_d_first = *_first;
                ++_d_first;
                kept = _first;
            }
        }

        return _d_first;
    }

    /**
     * @brief unique_copy that looks at what it wrote.
     *
     * @param[in] _first    the first element.
     * @param[in] _last     one past the last element.
     * @param[in] _d_first  the start of the output.
     * @param[in] _pred     the equality predicate.
     * @return one past the last element written. _d_first for an empty input.
     */
    template<typename InputIt,
             typename OutputIt,
             typename BinaryPred>
    RE_STD_CONSTEXPR_CPP14
    OutputIt
    unique_copy_by(
        InputIt     _first,
        InputIt     _last,
        OutputIt    _d_first,
        BinaryPred& _pred,
        integral_constant<int, 1>
    )
    {
        *_d_first = *_first;
        for (++_first; _first != _last; ++_first)
        {
            if (!_pred(*_d_first, *_first))
            {
                ++_d_first;
                *_d_first = *_first;
            }
        }
        ++_d_first;

        return _d_first;
    }

    /**
     * @brief unique_copy that keeps a copy of the element it wrote last.
     *
     * @param[in] _first    the first element.
     * @param[in] _last     one past the last element.
     * @param[in] _d_first  the start of the output.
     * @param[in] _pred     the equality predicate.
     * @return one past the last element written. _d_first for an empty input.
     */
    template<typename InputIt,
             typename OutputIt,
             typename BinaryPred>
    RE_STD_CONSTEXPR_CPP14
    OutputIt
    unique_copy_by(
        InputIt     _first,
        InputIt     _last,
        OutputIt    _d_first,
        BinaryPred& _pred,
        integral_constant<int, 2>
    )
    {
        typename iterator_traits<InputIt>::value_type kept = *_first;

        *_d_first = kept;
        ++_d_first;
        for (++_first; _first != _last; ++_first)
        {
            if (!_pred(kept, *_first))
            {
                kept      = *_first;
                *_d_first = kept;
                ++_d_first;
            }
        }

        return _d_first;
    }

}  // internal


//==============================================================================
// 2.  UNIQUE_COPY (CUSTOM PRED)
//==============================================================================

/**
 * @brief Copies the range to _d_first, each run of elements _pred finds equal
 *        as one.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _pred     the equality predicate.
 * @return one past the last element written. _d_first for an empty input.
 */
template<typename InputIt,
         typename OutputIt,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
OutputIt
unique_copy(
    InputIt    _first,
    InputIt    _last,
    OutputIt   _d_first,
    BinaryPred _pred
)
{
    if (_first == _last)
    {
        return _d_first;
    }

    return internal::unique_copy_by(
        _first,
        _last,
        _d_first,
        _pred,
        integral_constant<
            int,
            internal::unique_copy_how<InputIt, OutputIt>::value>());
}


//==============================================================================
// 3.  UNIQUE_COPY (DEFAULT ==)
//==============================================================================

/**
 * @brief Copies the range to _d_first, each run of equal elements as one.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @return one past the last element written. _d_first for an empty input.
 */
template<typename InputIt,
         typename OutputIt>
RE_STD_CONSTEXPR_CPP14
OutputIt
unique_copy(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first
)
{
    return re_std::unique_copy(_first,
                               _last,
                               _d_first,
                               internal::unique_copy_same());
}

}  // re_std


#endif  // RE_STD_ALGORITHM_UNIQUE_COPY_HPP
