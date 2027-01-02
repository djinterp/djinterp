/*******************************************************************************
* djinterp [re_std]                                  ranges_prev_permutation.hpp
*
* ranges::prev_permutation:
*   Puts the elements in the order that precedes this one, or in the last of
* all where this is the first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::prev_permutation, part of re_std's
* <algorithm>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/algorithm/ranges_prev_permutation.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_PREV_PERMUTATION_HPP
#define RE_STD_ALGORITHM_RANGES_PREV_PERMUTATION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_swap.hpp"         // ranges::iter_swap
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./in_found_result.hpp"             // in_found_result
#include "./ranges_asking.hpp"               // holds, relates
#include "./ranges_requirements.hpp"         // is_input_run and its kin
#include "./ranges_reverse.hpp"              // ranges::reverse


namespace re_std
{

namespace internal
{

    // ranges_prev_permutation_fn
    //   struct: ranges::prev_permutation.
    struct ranges_prev_permutation_fn
    {
        /**
         * @brief Puts the elements in the order that precedes this one, or in
         *        the last of all where this is the first.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and whether there was one that precedes.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_run<Iter, Sent>,
                         is_sortable<Iter, Comp, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_found_result<Iter>
        operator()(
            Iter _first,
            Sent _last,
            Comp _comp = Comp(),
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _comp,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and whether there was one that precedes.
         */
        template<typename Range,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_bidirectional_range<Range>,
                         is_sortable<ranges::iterator_t<Range>,
                                     Comp,
                                     Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_found_result<ranges::borrowed_iterator_t<Range> >
        operator()(
            Range&& _range,
            Comp    _comp = Comp(),
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _comp,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end, and whether there was one that precedes.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_found_result<Iter>
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            const Iter end = ranges::next(_first, re_std::move(_last));
            Iter       at  = end;

            if ( (_first == end) ||
                 (_first == --at) )
            {
                return { end, false };
            }

            while (true)
            {
                const Iter after = at;

                --at;
                if (relates(_comp, _proj, after, _proj, at))
                {
                    Iter other = end;

                    do
                    {
                        --other;
                    }
                    while (!relates(_comp, _proj, other, _proj, at));
                    ranges::iter_swap(at, other);
                    ranges::reverse(after, end);

                    return { end, true };
                }
                if (at == _first)
                {
                    ranges::reverse(_first, end);

                    return { end, false };
                }
            }
        }
    };

}  // internal

namespace ranges
{

// prev_permutation_result
//   type: what ranges::prev_permutation gives.
template<typename Iter>
using prev_permutation_result = in_found_result<Iter>;

// prev_permutation
//   object: puts the elements in the order that precedes this one, or in the
// last of all where this is the first.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_prev_permutation_fn
    prev_permutation{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_PREV_PERMUTATION_HPP
