/*******************************************************************************
* djinterp [re_std]                                            ranges_asking.hpp
*
* How an algorithm of ranges asks a function:
*   By invoke, of what a projection gives, so that a pointer to a member will
* do for either; and with an answer that is a bool, whatever operators its
* type has.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <algorithm> instead.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/algorithm/ranges_asking.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_ASKING_HPP
#define RE_STD_ALGORITHM_RANGES_ASKING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"  // invoke
#include "../utility/as_bool.hpp"    // as_bool


namespace re_std
{

namespace internal
{

    /**
     * @brief Says whether a predicate is true of what a projection gives of an
     *        element.
     *
     * @param[in] _pred  the predicate.
     * @param[in] _proj  the projection.
     * @param[in] _at    an iterator at the element.
     * @return true if it is.
     */
    template<typename Pred,
             typename Proj,
             typename Iter>
    RE_STD_CONSTEXPR
    bool
    holds(
        Pred&       _pred,
        Proj&       _proj,
        const Iter& _at
    )
    {
        return as_bool(
            re_std::invoke(_pred, re_std::invoke(_proj, *_at)));
    }

    /**
     * @brief Says whether a relation is true of what two projections give of
     *        two elements.
     *
     * @param[in] _rel    the relation.
     * @param[in] _proj1  the projection of the first.
     * @param[in] _at1    an iterator at the first.
     * @param[in] _proj2  the projection of the second.
     * @param[in] _at2    an iterator at the second.
     * @return true if it is.
     */
    template<typename Rel,
             typename Proj1,
             typename Iter1,
             typename Proj2,
             typename Iter2>
    RE_STD_CONSTEXPR
    bool
    relates(
        Rel&         _rel,
        Proj1&       _proj1,
        const Iter1& _at1,
        Proj2&       _proj2,
        const Iter2& _at2
    )
    {
        return as_bool(
            re_std::invoke(_rel,
                           re_std::invoke(_proj1, *_at1),
                           re_std::invoke(_proj2, *_at2)));
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_ASKING_HPP
