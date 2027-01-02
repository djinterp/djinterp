/*******************************************************************************
* djinterp [re_std]                                    ranges_minmax_element.hpp
*
* ranges::minmax_element:
*   Finds the first of the least elements, and the last of the greatest.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::minmax_element, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_minmax_element.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_MINMAX_ELEMENT_HPP
#define RE_STD_ALGORITHM_RANGES_MINMAX_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./min_max_result.hpp"            // min_max_result
#include "./ranges_asking.hpp"             // holds, relates
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_minmax_element_fn
    //   struct: ranges::minmax_element.
    struct ranges_minmax_element_fn
    {
        /**
         * @brief Finds the first of the least elements, and the last of the
         *        greatest.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return an iterator at either, or the end twice if there is no
         *         element.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_ordered_by<Comp, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<Iter>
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
         * @return an iterator at either, or the end twice if there is no
         *         element.
         */
        template<typename Range,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_ordered_by<Comp,
                                       ranges::iterator_t<Range>,
                                       Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<ranges::borrowed_iterator_t<Range> >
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
         * @return an iterator at either, or the end twice if there is no
         *         element.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::min_max_result<Iter>
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            ranges::min_max_result<Iter> found = { _first, _first };

            if ( (_first == _last) ||
                 (++_first == _last) )
            {
                return found;
            }
            if (relates(_comp, _proj, _first, _proj, found.min))
            {
                found.min = _first;
            }
            else
            {
                found.max = _first;
            }

            // two at a time, of which only the lesser can be the least
            while (++_first != _last)
            {
                Iter one = _first;

                if (++_first == _last)
                {
                    if (relates(_comp, _proj, one, _proj, found.min))
                    {
                        found.min = one;
                    }
                    else if (!relates(_comp, _proj, one, _proj, found.max))
                    {
                        found.max = one;
                    }
                    break;
                }

                const bool falls   = relates(_comp, _proj, _first, _proj, one);
                const Iter lesser  = falls ? _first : one;
                const Iter greater = falls ? one : _first;
                if (relates(_comp, _proj, lesser, _proj, found.min))
                {
                    found.min = lesser;
                }
                if (!relates(_comp, _proj, greater, _proj, found.max))
                {
                    found.max = greater;
                }
            }

            return found;
        }
    };

}  // internal

namespace ranges
{

// minmax_element_result
//   type: what ranges::minmax_element gives.
template<typename Iter>
using minmax_element_result = min_max_result<Iter>;

// minmax_element
//   object: finds the first of the least elements, and the last of the
// greatest.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_minmax_element_fn minmax_element{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_MINMAX_ELEMENT_HPP
