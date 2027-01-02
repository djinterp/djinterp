/*******************************************************************************
* djinterp [re_std]                                  ranges_find_last_if_not.hpp
*
* ranges::find_last_if_not:
*   Finds the last element for which a predicate is false.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::find_last_if_not, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_find_last_if_not.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FIND_LAST_IF_NOT_HPP
#define RE_STD_ALGORITHM_RANGES_FIND_LAST_IF_NOT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../iterator/iterator_checks.hpp"   // is_bidirectional_iterator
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

    // ranges_find_last_if_not_fn
    //   struct: ranges::find_last_if_not.
    struct ranges_find_last_if_not_fn
    {
        /**
         * @brief Finds the last element for which a predicate is false.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the elements from it to the end, or none of them, at the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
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
         * @return the elements from it to the end, or none of them, at the end.
         */
        template<typename Range,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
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
         * @brief Goes backwards from an end that is known, or forward.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the elements from it to the end.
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
            // goes_back
            //   type: whether it can go backwards, from an end that takes no
            // steps.
            typedef integral_constant<
                bool,
                ( (is_bidirectional_iterator<Iter>::value) &&
                  ( (is_same<Iter, Sent>::value) ||
                    ( (is_random_access_iterator<Iter>::value) &&
                      (is_sized_sentinel_for<Sent,
                                             Iter>::value) ) ) )> goes_back;

            return run_by(re_std::move(_first),
                          re_std::move(_last),
                          _pred,
                          _proj,
                          goes_back());
        }

        /**
         * @brief Goes backwards.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the elements from it to the end.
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
            const Iter end = ranges::next(_first, re_std::move(_last));

            for (Iter at = end; at != _first;)
            {
                --at;
                if (!holds(_pred, _proj, at))
                {
                    return ranges::subrange<Iter>(at, end);
                }
            }

            return ranges::subrange<Iter>(end, end);
        }

        /**
         * @brief Goes forward, and remembers.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the elements from it to the end.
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
            Iter found    = _first;
            bool is_found = false;

            for (; _first != _last; ++_first)
            {
                if (!holds(_pred, _proj, _first))
                {
                    found    = _first;
                    is_found = true;
                }
            }
            if (!is_found)
            {
                found = _first;
            }

            return ranges::subrange<Iter>(re_std::move(found),
                                          re_std::move(_first));
        }
    };

}  // internal

namespace ranges
{

// find_last_if_not
//   object: finds the last element for which a predicate is false.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_find_last_if_not_fn
    find_last_if_not{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FIND_LAST_IF_NOT_HPP
