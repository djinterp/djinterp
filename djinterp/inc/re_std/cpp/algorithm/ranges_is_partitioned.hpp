/*******************************************************************************
* djinterp [re_std]                                    ranges_is_partitioned.hpp
*
* ranges::is_partitioned:
*   Says whether the elements for which a predicate is true come before all
* others.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::is_partitioned, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_is_partitioned.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_IS_PARTITIONED_HPP
#define RE_STD_ALGORITHM_RANGES_IS_PARTITIONED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./ranges_asking.hpp"             // holds, relates
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_is_partitioned_fn
    //   struct: ranges::is_partitioned.
    struct ranges_is_partitioned_fn
    {
        /**
         * @brief Says whether the elements for which a predicate is true come
         *        before all others.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return true if they do.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_tested_by<Pred, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        bool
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
         * @return true if they do.
         */
        template<typename Range,
                 typename Pred,
                 typename Proj = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_tested_by<Pred,
                                      ranges::iterator_t<Range>,
                                      Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        bool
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
         * @return true if they do.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj>
        static RE_STD_CONSTEXPR_CPP14
        bool
        run(
            Iter  _first,
            Sent  _last,
            Pred& _pred,
            Proj& _proj
        )
        {
            while ( (_first != _last) &&
                    (holds(_pred, _proj, _first)) )
            {
                ++_first;
            }
            while ( (_first != _last) &&
                    (!holds(_pred, _proj, _first)) )
            {
                ++_first;
            }

            return as_bool(_first == _last);
        }
    };

}  // internal

namespace ranges
{

// is_partitioned
//   object: says whether the elements for which a predicate is true come before
// all others.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_is_partitioned_fn is_partitioned{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_IS_PARTITIONED_HPP
