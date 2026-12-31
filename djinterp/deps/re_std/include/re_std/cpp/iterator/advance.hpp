/*******************************************************************************
* re_std [iterator]                                                  advance.hpp
*
* advance function header:
* advance(_it, _n) moves _it forward (or backward, if _n is negative
* and the iterator is bidirectional or stronger) by _n steps.
*
* complexity:
*   O(1) for random-access iterators (uses += directly).
*   O(|_n|) otherwise (loop with ++, or - for bidirectional).
*
* selected by tag dispatch on iterator_traits<It>::iterator_category.
*
* preconditions:
*   _n must be reachable from _it. For input/forward iterators _n must
*   be non-negative — the standard does not define negative advance
*   for these. We don't enforce this at compile time.
*
* added in std C++98; constexpr in C++17. re_std back-ports the
* constexpr to C++14 via RE_STD_CONSTEXPR_CPP14: these are void functions with
* loops, which C++11's constexpr rules cannot hold.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <iterator> at once: it
* includes each header of its folder, iterator/.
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
* path:      /include/re_std/cpp/iterator/advance.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_ADVANCE_HPP
#define RE_STD_ITERATOR_ADVANCE_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./iterator_traits.hpp"             // iterator_traits
#include "./input_iterator_tag.hpp"          // input_iterator_tag
#include "./bidirectional_iterator_tag.hpp"  // bidirectional_iterator_tag
#include "./random_access_iterator_tag.hpp"  // random_access_iterator_tag


namespace re_std
{
namespace internal
{

    // ---- tag-dispatched implementations ----
    //
    // Most-specific tag first by overload viability:
    //   * random_access overload accepts random_access_iterator_tag and
    //     anything derived from it (e.g. contiguous_iterator_tag).
    //   * bidirectional accepts bidirectional and weaker.
    //   * input is the catch-all.

    /**
     * @brief Moves a random-access iterator by _n in one step.
     *
     * @param[in,out] _it  the iterator.
     * @param[in]     _n   the distance; negative moves back.
     */
    template<typename It,
             typename Distance>
    RE_STD_CONSTEXPR_CPP14
    void
    advance_impl(
        It&      _it,
        Distance _n,
        random_access_iterator_tag
    )
    {
        _it += _n;

        return;
    }

    /**
     * @brief Moves a bidirectional iterator by _n, one step at a time, either
     *        way.
     *
     * @param[in,out] _it  the iterator.
     * @param[in]     _n   the distance; negative moves back.
     */
    template<typename It,
             typename Distance>
    RE_STD_CONSTEXPR_CPP14
    void
    advance_impl(
        It&      _it,
        Distance _n,
        bidirectional_iterator_tag
    )
    {
        if (_n >= 0)
        {
            for (; _n > 0; --_n)
            {
                ++_it;
            }
        }
        else
        {
            for (; _n < 0; ++_n)
            {
                --_it;
            }
        }

        return;
    }

    /**
     * @brief Moves an input or forward iterator forward by _n, one step at a
     *        time.
     *
     * @param[in,out] _it  the iterator.
     * @param[in]     _n   the distance.
     * @pre    _n is not negative; it is assumed, not checked.
     */
    template<typename It,
             typename Distance>
    RE_STD_CONSTEXPR_CPP14
    void
    advance_impl(
        It&      _it,
        Distance _n,
        input_iterator_tag
    )
    {
        // _n is required to be non-negative for input/forward iterators;
        // we don't enforce, just assume.
        for (; _n > 0; --_n)
        {
            ++_it;
        }

        return;
    }

}  // internal
/**
 * @brief Moves _it by _n, in one step for a random-access iterator, else one at
 *        a time.
 *
 * @param[in,out] _it  the iterator.
 * @param[in]     _n   the distance.
 * @pre    _n is not negative unless _it is bidirectional.
 */
template<typename It,
         typename Distance>
RE_STD_CONSTEXPR_CPP14
void
advance(
    It&      _it,
    Distance _n
)
{
    internal::advance_impl
    (
        _it,
        typename iterator_traits<It>::difference_type(_n),
        typename iterator_traits<It>::iterator_category()
    );

    return;
}

}  // re_std


#endif  // RE_STD_ITERATOR_ADVANCE_HPP
