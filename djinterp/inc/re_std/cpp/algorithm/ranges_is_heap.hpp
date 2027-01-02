/*******************************************************************************
* djinterp [re_std]                                           ranges_is_heap.hpp
*
* ranges::is_heap:
*   Says whether the elements are a heap.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::is_heap, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_is_heap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_IS_HEAP_HPP
#define RE_STD_ALGORITHM_RANGES_IS_HEAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_asking.hpp"               // holds, relates
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_is_heap_fn
    //   struct: ranges::is_heap.
    struct ranges_is_heap_fn
    {
        /**
         * @brief Says whether the elements are a heap.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _comp   whether one element comes before another, called
         *                    by invoke: < where none is given.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return true if they are.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_random_access_run<Iter, Sent>,
                         is_ordered_by<Comp, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        bool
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
         * @return true if they are.
         */
        template<typename Range,
                 typename Comp = ranges::less,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_random_access_range<Range>,
                         is_ordered_by<Comp,
                                       ranges::iterator_t<Range>,
                                       Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        bool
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
         * @return true if they are.
         */
        template<typename Iter,
                 typename Sent,
                 typename Comp,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        bool
        run(
            Iter  _first,
            Sent  _last,
            Comp& _comp,
            Proj& _proj
        )
        {
            const iter_difference_t<Iter> count =
                ranges::distance(_first, _last);

            for (iter_difference_t<Iter> i = 1; i < count; ++i)
            {
                if (relates(_comp,
                            _proj,
                            _first + ((i - 1) / 2),
                            _proj,
                            _first + i))
                {
                    return false;
                }
            }

            return true;
        }
    };

}  // internal

namespace ranges
{

// is_heap
//   object: says whether the elements are a heap.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_is_heap_fn is_heap{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_IS_HEAP_HPP
