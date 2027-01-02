/*******************************************************************************
* djinterp [re_std]                                         ranges_partition.hpp
*
* ranges::partition:
*   Puts the elements for which a predicate is true before all others.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::partition, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_partition.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_PARTITION_HPP
#define RE_STD_ALGORITHM_RANGES_PARTITION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_swap.hpp"         // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../ranges/borrowed_subrange_t.hpp"  // borrowed_subrange_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../ranges/subrange.hpp"            // subrange
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_asking.hpp"               // holds, relates
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_partition_fn
    //   struct: ranges::partition.
    struct ranges_partition_fn
    {
        /**
         * @brief Puts the elements for which a predicate is true before all
         *        others.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_permutable<Iter>,
                         is_tested_by<Pred, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        operator()(
            Iter _first,
            Sent _last,
            Pred _pred,
            Proj _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _pred,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Range,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>,
                         is_tested_by<Pred,
                                      ranges::iterator_t<Range>,
                                      Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_subrange_t<Range>
        operator()(
            Range&& _range,
            Pred    _pred,
            Proj    _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _pred,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run(
            Iter  _first,
            Sent  _last,
            Pred& _pred,
            Proj& _proj
        )
        {
            return run_by(re_std::move(_first),
                          re_std::move(_last),
                          _pred,
                          _proj,
                          is_bidirectional_iterator<Iter>());
        }

        /**
         * @brief Goes from both ends, and exchanges two that are on the wrong
         *        side.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run_by(
            Iter  _first,
            Sent  _last,
            Pred& _pred,
            Proj& _proj,
            true_type
        )
        {
            const Iter end  = ranges::next(_first, re_std::move(_last));
            Iter       last = end;

            while (true)
            {
                while (true)
                {
                    if (_first == last)
                    {
                        return ranges::subrange<Iter>(_first, end);
                    }
                    if (!holds(_pred, _proj, _first))
                    {
                        break;
                    }
                    ++_first;
                }
                do
                {
                    --last;
                    if (_first == last)
                    {
                        return ranges::subrange<Iter>(_first, end);
                    }
                }
                while (!holds(_pred, _proj, last));
                ranges::iter_swap(_first, last);
                ++_first;
            }
        }

        /**
         * @brief Goes forward, and exchanges each with the first that is on the
         *        wrong side.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the others.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run_by(
            Iter  _first,
            Sent  _last,
            Pred& _pred,
            Proj& _proj,
            false_type
        )
        {
            while ( (_first != _last) &&
                    (holds(_pred, _proj, _first)) )
            {
                ++_first;
            }
            if (_first == _last)
            {
                return ranges::subrange<Iter>(_first, _first);
            }

            Iter at = _first;
            while (++at != _last)
            {
                if (holds(_pred, _proj, at))
                {
                    ranges::iter_swap(_first, at);
                    ++_first;
                }
            }

            return ranges::subrange<Iter>(re_std::move(_first),
                                          re_std::move(at));
        }
    };

}  // internal

namespace ranges
{

// partition
//   object: puts the elements for which a predicate is true before all others.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_partition_fn partition{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_PARTITION_HPP
