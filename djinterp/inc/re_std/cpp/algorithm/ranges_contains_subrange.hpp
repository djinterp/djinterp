/*******************************************************************************
* djinterp [re_std]                                 ranges_contains_subrange.hpp
*
* ranges::contains_subrange:
*   Says whether a range has the elements of another, one after another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::contains_subrange, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_contains_subrange.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_CONTAINS_SUBRANGE_HPP
#define RE_STD_ALGORITHM_RANGES_CONTAINS_SUBRANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../functional/ref.hpp"           // ref
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./ranges_requirements.hpp"       // is_input_run and its kin
#include "./ranges_search.hpp"             // ranges::search


namespace re_std
{

namespace internal
{

    // ranges_contains_subrange_fn
    //   struct: ranges::contains_subrange.
    struct ranges_contains_subrange_fn
    {
        /**
         * @brief Says whether a range has the elements of another, one after
         *        another.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _last1   its end.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @param[in] _rel     whether two elements are the same, called by
         *                     invoke: == where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return true if it has, and where the other one has none.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Rel = ranges::equal_to,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter1, Sent1>,
                         is_forward_run<Iter2, Sent2>,
                         is_related_by<Rel, Iter1, Proj1, Iter2, Proj2>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        bool
        operator()(
            Iter1 _first1,
            Sent1 _last1,
            Iter2 _first2,
            Sent2 _last2,
            Rel   _rel   = Rel(),
            Proj1 _proj1 = Proj1(),
            Proj2 _proj2 = Proj2()
        ) const
        {
            return run(
                re_std::move(_first1),
                re_std::move(_last1),
                re_std::move(_first2),
                re_std::move(_last2),
                _rel,
                _proj1,
                _proj2);
        }

        /**
         * @brief The same of two ranges.
         *
         * @param[in] _range1  the first range.
         * @param[in] _range2  the second range.
         * @param[in] _rel     whether two elements are the same, called by
         *                     invoke: == where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return true if it has, and where the other one has none.
         */
        template<typename Range1,
                 typename Range2,
                 typename Rel = ranges::equal_to,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range1>,
                         is_forward_range<Range2>,
                         is_related_by<Rel,
                                       ranges::iterator_t<Range1>,
                                       Proj1,
                                       ranges::iterator_t<Range2>,
                                       Proj2>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        bool
        operator()(
            Range1&& _range1,
            Range2&& _range2,
            Rel      _rel   = Rel(),
            Proj1    _proj1 = Proj1(),
            Proj2    _proj2 = Proj2()
        ) const
        {
            return run(
                ranges::begin(_range1),
                ranges::end(_range1),
                ranges::begin(_range2),
                ranges::end(_range2),
                _rel,
                _proj1,
                _proj2);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _last1   its end.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @param[in] _rel     whether two elements are the same, called by
         *                     invoke: == where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return true if it has, and where the other one has none.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Rel,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        bool
        run(
            Iter1  _first1,
            Sent1  _last1,
            Iter2  _first2,
            Sent2  _last2,
            Rel&   _rel,
            Proj1& _proj1,
            Proj2& _proj2
        )
        {
            return ( (as_bool(_first2 == _last2)) ||
                     (!ranges::search(re_std::move(_first1),
                                      re_std::move(_last1),
                                      re_std::move(_first2),
                                      re_std::move(_last2),
                                      re_std::ref(_rel),
                                      re_std::ref(_proj1),
                                      re_std::ref(_proj2)).empty()) );
        }
    };

}  // internal

namespace ranges
{

// contains_subrange
//   object: says whether a range has the elements of another, one after
// another.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_contains_subrange_fn
    contains_subrange{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_CONTAINS_SUBRANGE_HPP
