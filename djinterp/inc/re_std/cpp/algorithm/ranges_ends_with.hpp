/*******************************************************************************
* djinterp [re_std]                                         ranges_ends_with.hpp
*
* ranges::ends_with:
*   Says whether a range ends with the elements of another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::ends_with, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_ends_with.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_ENDS_WITH_HPP
#define RE_STD_ALGORITHM_RANGES_ENDS_WITH_HPP 1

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

    // ranges_ends_with_fn
    //   struct: ranges::ends_with.
    struct ranges_ends_with_fn
    {
        /**
         * @brief Says whether a range ends with the elements of another.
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
         * @return true if it does, and where the other one has none.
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
                         is_input_run<Iter1, Sent1>,
                         is_input_run<Iter2, Sent2>,
                         disjunction<
                             is_forward_iterator<Iter1>,
                             is_sized_sentinel_for<Sent1, Iter1>>,
                         disjunction<
                             is_forward_iterator<Iter2>,
                             is_sized_sentinel_for<Sent2, Iter2>>,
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
            const iter_difference_t<Iter1> size1 =
                ranges::distance(_first1, _last1);
            const iter_difference_t<Iter2> size2 =
                ranges::distance(_first2, _last2);

            return run(re_std::move(_first1),
                       size1,
                       re_std::move(_first2),
                       re_std::move(_last2),
                       size2,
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
         * @return true if it does, and where the other one has none.
         */
        template<typename Range1,
                 typename Range2,
                 typename Rel = ranges::equal_to,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range1>,
                         is_input_range<Range2>,
                         disjunction<
                             is_forward_range<Range1>,
                             is_sized_range<Range1>>,
                         disjunction<
                             is_forward_range<Range2>,
                             is_sized_range<Range2>>,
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
            const iter_difference_t<ranges::iterator_t<Range1> > size1 =
                ranges::distance(_range1);
            const iter_difference_t<ranges::iterator_t<Range2> > size2 =
                ranges::distance(_range2);

            return run(ranges::begin(_range1),
                       size1,
                       ranges::begin(_range2),
                       ranges::end(_range2),
                       size2,
                       _rel,
                       _proj1,
                       _proj2);
        }

    private:
        /**
         * @brief Looks at the last elements, as many as the other one has.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _size1   how many elements it has.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @param[in] _size2   how many elements it has.
         * @param[in] _rel     whether two elements are the same, called by
         *                     invoke: == where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return true if they are the same.
         */
        template<typename Iter1,
                 typename Iter2,
                 typename Sent2,
                 typename Rel,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        bool
        run(
            Iter1                    _first1,
            iter_difference_t<Iter1> _size1,
            Iter2                    _first2,
            Sent2                    _last2,
            iter_difference_t<Iter2> _size2,
            Rel&                     _rel,
            Proj1&                   _proj1,
            Proj2&                   _proj2
        )
        {
            if (_size1 < _size2)
            {
                return false;
            }

            ranges::advance(_first1,
                            static_cast<iter_difference_t<Iter1> >(_size1 -
                                                                   _size2));
            for (; _first2 != _last2; ++_first2)
            {
                if (!relates(_rel, _proj1, _first1, _proj2, _first2))
                {
                    return false;
                }
                ++_first1;
            }

            return true;
        }
    };

}  // internal

namespace ranges
{

// ends_with
//   object: says whether a range ends with the elements of another.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_ends_with_fn ends_with{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_ENDS_WITH_HPP
