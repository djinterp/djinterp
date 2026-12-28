/*******************************************************************************
* djinterp [re_std]                                    ranges_is_permutation.hpp
*
* ranges::is_permutation:
*   Says whether two ranges have the same elements, in whatever order.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::is_permutation, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_is_permutation.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_IS_PERMUTATION_HPP
#define RE_STD_ALGORITHM_RANGES_IS_PERMUTATION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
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

    // ranges_is_permutation_fn
    //   struct: ranges::is_permutation.
    struct ranges_is_permutation_fn
    {
        /**
         * @brief Says whether two ranges have the same elements, in whatever
         *        order.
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
         * @return true if they have.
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
                         is_same_by<Rel, Iter1, Proj1, Iter2, Proj2>>::value,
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
                _proj2,
                false);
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
         * @return true if they have.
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
                         is_same_by<Rel,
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
            // are_sized
            //   type: whether both know how many elements they have.
            typedef integral_constant<
                bool,
                ( (is_sized_range<Range1>::value) &&
                  (is_sized_range<Range2>::value) )> are_sized;

            return run(ranges::begin(_range1),
                       ranges::end(_range1),
                       ranges::begin(_range2),
                       ranges::end(_range2),
                       _rel,
                       _proj1,
                       _proj2,
                       sizes_differ(_range1, _range2, are_sized()));
        }

    private:
        /**
         * @brief Says whether two ranges that know their sizes have not the
         *        same.
         *
         * @param[in] _range1  the first range.
         * @param[in] _range2  the second range.
         * @return true if they have not.
         */
        template<typename Range1,
                 typename Range2>
        static RE_STD_CONSTEXPR_CPP14
        bool
        sizes_differ(
            Range1& _range1,
            Range2& _range2,
            true_type
        )
        {
            return (ranges::distance(_range1) != ranges::distance(_range2));
        }

        /**
         * @brief Says nothing of ranges that do not.
         *
         * @return false.
         */
        template<typename Range1,
                 typename Range2>
        static RE_STD_CONSTEXPR
        bool
        sizes_differ(
            Range1&,
            Range2&,
            false_type
        )
        {
            return false;
        }

        /**
         * @brief Says whether two distances differ.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _last1   its end.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @return true if they do.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2>
        static RE_STD_CONSTEXPR
        bool
        are_unlike(
            const Iter1& _first1,
            const Sent1& _last1,
            const Iter2& _first2,
            const Sent2& _last2,
            true_type
        )
        {
            return ((_last1 - _first1) != (_last2 - _first2));
        }

        /**
         * @brief Says nothing where they are not known.
         *
         * @return false.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2>
        static RE_STD_CONSTEXPR
        bool
        are_unlike(
            const Iter1&,
            const Sent1&,
            const Iter2&,
            const Sent2&,
            false_type
        )
        {
            return false;
        }

        /**
         * @brief Leaves out what both begin with, and counts each of the others
         *        in both.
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
         * @param[in] _differ  whether it is known already that they have not as
         *                     many.
         * @return true if they have the same.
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
            Proj2& _proj2,
            bool   _differ
        )
        {
            // are_sized
            //   type: whether both know how far it is to the end.
            typedef integral_constant<
                bool,
                ( (is_sized_sentinel_for<Sent1, Iter1>::value) &&
                  (is_sized_sentinel_for<Sent2, Iter2>::value) )> are_sized;

            if ( (_differ) ||
                 (are_unlike(_first1, _last1, _first2, _last2, are_sized())) )
            {
                return false;
            }

            while ( (_first1 != _last1) &&
                    (_first2 != _last2) )
            {
                if (!relates(_rel, _proj1, _first1, _proj2, _first2))
                {
                    break;
                }
                ++_first1;
                ++_first2;
            }
            if (_first1 == _last1)
            {
                return as_bool(_first2 == _last2);
            }
            if (_first2 == _last2)
            {
                return false;
            }
            if (ranges::distance(_first1, _last1) !=
                ranges::distance(_first2, _last2))
            {
                return false;
            }

            for (Iter1 one = _first1; one != _last1; ++one)
            {
                // one that was there before is counted already
                Iter1 before = _first1;
                while ( (before != one) &&
                        (!relates(_rel, _proj1, before, _proj1, one)) )
                {
                    ++before;
                }
                if (before != one)
                {
                    continue;
                }

                iter_difference_t<Iter2> there = 0;
                for (Iter2 at = _first2; at != _last2; ++at)
                {
                    if (relates(_rel, _proj1, one, _proj2, at))
                    {
                        ++there;
                    }
                }
                if (there == 0)
                {
                    return false;
                }

                iter_difference_t<Iter1> here = 1;
                for (Iter1 at = ranges::next(one); at != _last1; ++at)
                {
                    if (relates(_rel, _proj1, one, _proj1, at))
                    {
                        ++here;
                    }
                }
                if (static_cast<iter_difference_t<Iter2> >(here) != there)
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

// is_permutation
//   object: says whether two ranges have the same elements, in whatever order.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_is_permutation_fn is_permutation{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_IS_PERMUTATION_HPP
