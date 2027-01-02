/*******************************************************************************
* djinterp [re_std]                                       ranges_lower_bound.hpp
*
* ranges::lower_bound:
*   Finds the first element that does not come before a value.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::lower_bound, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_lower_bound.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_LOWER_BOUND_HPP
#define RE_STD_ALGORITHM_RANGES_LOWER_BOUND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/projected.hpp"         // projected_value_t
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/as_bool.hpp"            // as_bool
#include "../utility/move.hpp"               // move
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_lower_bound_fn
    //   struct: ranges::lower_bound.
    struct ranges_lower_bound_fn
    {
        /**
         * @brief Finds the first element that does not come before a value.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return an iterator at it, or the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Proj = identity,
                 typename Type = projected_value_t<Iter, Proj>,
                 typename Comp = ranges::less,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_ordered_to<Comp, Iter, Proj, Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Iter
        operator()(
            Iter        _first,
            Sent        _last,
            const Type& _value,
            Comp        _comp = Comp(),
            Proj        _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _value,
                _comp,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _value  the value.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return an iterator at it, or the end.
         */
        template<typename Range,
                 typename Proj = identity,
                 typename Type = projected_value_t<
                     ranges::iterator_t<Range>,
                     Proj>,
                 typename Comp = ranges::less,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_ordered_to<Comp,
                                       ranges::iterator_t<Range>,
                                       Proj,
                                       Type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&     _range,
            const Type& _value,
            Comp        _comp = Comp(),
            Proj        _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _value,
                _comp,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _value  the value.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return an iterator at it, or the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Proj,
                 typename Type,
                 typename Comp>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter        _first,
            Sent        _last,
            const Type& _value,
            Comp&       _comp,
            Proj&       _proj
        )
        {
            iter_difference_t<Iter> count = ranges::distance(_first, _last);

            while (count > 0)
            {
                const iter_difference_t<Iter> half = count / 2;
                const Iter                    at   = ranges::next(_first, half);

                if (as_bool(
                    re_std::invoke(_comp, re_std::invoke(_proj, *at), _value)))
                {
                    _first = ranges::next(at);
                    count -= half + 1;
                }
                else
                {
                    count = half;
                }
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// lower_bound
//   object: finds the first element that does not come before a value.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_lower_bound_fn lower_bound{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_LOWER_BOUND_HPP
