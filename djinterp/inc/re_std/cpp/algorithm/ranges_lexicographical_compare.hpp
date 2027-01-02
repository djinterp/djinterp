/*******************************************************************************
* djinterp [re_std]                           ranges_lexicographical_compare.hpp
*
* ranges::lexicographical_compare:
*   Says whether a range comes before another as words do in a dictionary: by
* the first elements that differ, or as the shorter one.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::lexicographical_compare, part of
* re_std's <algorithm>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/algorithm/ranges_lexicographical_compare.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_LEXICOGRAPHICAL_COMPARE_HPP
#define RE_STD_ALGORITHM_RANGES_LEXICOGRAPHICAL_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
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

    // ranges_lexicographical_compare_fn
    //   struct: ranges::lexicographical_compare.
    struct ranges_lexicographical_compare_fn
    {
        /**
         * @brief Says whether a range comes before another as words do in a
         *        dictionary.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _last1   its end.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return true if it does.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Comp = ranges::less,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter1, Sent1>,
                         is_input_run<Iter2, Sent2>,
                         is_ordered_by<Comp,
                                       Iter1,
                                       Proj1,
                                       Iter2,
                                       Proj2>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        bool
        operator()(
            Iter1 _first1,
            Sent1 _last1,
            Iter2 _first2,
            Sent2 _last2,
            Comp  _comp  = Comp(),
            Proj1 _proj1 = Proj1(),
            Proj2 _proj2 = Proj2()
        ) const
        {
            return run(
                re_std::move(_first1),
                re_std::move(_last1),
                re_std::move(_first2),
                re_std::move(_last2),
                _comp,
                _proj1,
                _proj2);
        }

        /**
         * @brief The same of two ranges.
         *
         * @param[in] _range1  the first range.
         * @param[in] _range2  the second range.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return true if it does.
         */
        template<typename Range1,
                 typename Range2,
                 typename Comp = ranges::less,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range1>,
                         is_input_range<Range2>,
                         is_ordered_by<Comp,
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
            Comp     _comp  = Comp(),
            Proj1    _proj1 = Proj1(),
            Proj2    _proj2 = Proj2()
        ) const
        {
            return run(
                ranges::begin(_range1),
                ranges::end(_range1),
                ranges::begin(_range2),
                ranges::end(_range2),
                _comp,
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
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return true if it does.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Comp,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        bool
        run(
            Iter1  _first1,
            Sent1  _last1,
            Iter2  _first2,
            Sent2  _last2,
            Comp&  _comp,
            Proj1& _proj1,
            Proj2& _proj2
        )
        {
            while ( (_first1 != _last1) &&
                    (_first2 != _last2) )
            {
                if (relates(_comp, _proj1, _first1, _proj2, _first2))
                {
                    return true;
                }
                if (relates(_comp, _proj2, _first2, _proj1, _first1))
                {
                    return false;
                }
                ++_first1;
                ++_first2;
            }

            return ( (as_bool(_first1 == _last1)) &&
                     (as_bool(_first2 != _last2)) );
        }
    };

}  // internal

namespace ranges
{

// lexicographical_compare
//   object: says whether a range comes before another as words do in a
// dictionary: by the first elements that differ, or as the shorter one.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_lexicographical_compare_fn
    lexicographical_compare{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_LEXICOGRAPHICAL_COMPARE_HPP
