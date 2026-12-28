/*******************************************************************************
* djinterp [re_std]                                       ranges_nth_element.hpp
*
* ranges::nth_element:
*   Puts the element in a place that a sort would put there, and none that
* comes before it after it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::nth_element, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_nth_element.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_NTH_ELEMENT_HPP
#define RE_STD_ALGORITHM_RANGES_NTH_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_heap.hpp"                 // the steps of a heap
#include "./ranges_requirements.hpp"         // is_input_run and its kin
#include "./ranges_sorting.hpp"              // the steps of a sort


namespace re_std
{

namespace internal
{

    // ranges_nth_element_fn
    //   struct: ranges::nth_element.
    struct ranges_nth_element_fn
    {
        /**
         * @brief Puts the element in a place that a sort would put there, and
         *        none that comes before it after it.
         *
         * @param[in] _first  the first element.
         * @param[in] _nth    the place.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_random_access_run<Iter, Sent>,
                         is_sortable<Iter, Comp, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Iter
        operator()(
            Iter _first,
            Iter _nth,
            Sent _last,
            Comp _comp = Comp(),
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_nth),
                re_std::move(_last),
                _comp,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _nth    the place.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Range,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_random_access_range<Range>,
                         is_sortable<ranges::iterator_t<Range>,
                                     Comp,
                                     Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&                   _range,
            ranges::iterator_t<Range> _nth,
            Comp                      _comp = Comp(),
            Proj                      _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                re_std::move(_nth),
                ranges::end(_range),
                _comp,
                _proj);
        }

    private:
        /**
         * @brief Divides, and goes on with the part that has the place.
         *
         * @param[in] _first  the first element.
         * @param[in] _nth    the place.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter  _first,
            Iter  _nth,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            const Iter end = ranges::next(_first, re_std::move(_last));

            Iter                    last  = end;
            iter_difference_t<Iter> depth = sort_depth<Iter>(end - _first);

            if (_nth == end)
            {
                return end;
            }
            while ((last - _first) > 16)
            {
                if (depth == 0)
                {
                    heap_made(_first, last - _first, _comp, _proj);
                    heap_sorted(_first, last - _first, _comp, _proj);

                    return end;
                }
                --depth;

                const Iter cut = sort_cut(_first, last, _comp, _proj);
                if (_nth < cut)
                {
                    last = cut;
                }
                else
                {
                    _first = cut;
                }
            }
            sort_by_insertion(_first, last, _comp, _proj);

            return end;
        }
    };

}  // internal

namespace ranges
{

// nth_element
//   object: puts the element in a place that a sort would put there, and none
// that comes before it after it.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_nth_element_fn nth_element{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_NTH_ELEMENT_HPP
