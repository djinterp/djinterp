/*******************************************************************************
* djinterp [re_std]                          ranges_set_symmetric_difference.hpp
*
* ranges::set_symmetric_difference:
*   Copies the elements that are in one of two ranges and not in the other to
* another place, in order.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::set_symmetric_difference, part of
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
* path:      /inc/re_std/cpp/algorithm/ranges_set_symmetric_difference.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SET_SYMMETRIC_DIFFERENCE_HPP
#define RE_STD_ALGORITHM_RANGES_SET_SYMMETRIC_DIFFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./in_in_out_result.hpp"          // in_in_out_result
#include "./ranges_asking.hpp"             // holds, relates
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_set_symmetric_difference_fn
    //   struct: ranges::set_symmetric_difference.
    struct ranges_set_symmetric_difference_fn
    {
        /**
         * @brief Copies the elements that are in one of two ranges and not in
         *        the other to another place, in order.
         *
         * @param[in] _first1  the first element of the first range.
         * @param[in] _last1   its end.
         * @param[in] _first2  the first element of the second range.
         * @param[in] _last2   its end.
         * @param[in] _out     where to write.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @pre   The elements of both are in order, and the place is not among
         *        them.
         * @return where it stopped in each, and where the next one would be
         *         written.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Out,
                 typename Comp = ranges::less,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter1, Sent1>,
                         is_input_run<Iter2, Sent2>,
                         is_mergeable<Iter1,
                                      Iter2,
                                      Out,
                                      Comp,
                                      Proj1,
                                      Proj2>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_in_out_result<Iter1, Iter2, Out>
        operator()(
            Iter1 _first1,
            Sent1 _last1,
            Iter2 _first2,
            Sent2 _last2,
            Out   _out,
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
                re_std::move(_out),
                _comp,
                _proj1,
                _proj2);
        }

        /**
         * @brief The same of two ranges.
         *
         * @param[in] _range1  the first range.
         * @param[in] _range2  the second range.
         * @param[in] _out     where to write.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @pre   The elements of both are in order, and the place is not among
         *        them.
         * @return where it stopped in each, and where the next one would be
         *         written.
         */
        template<typename Range1,
                 typename Range2,
                 typename Out,
                 typename Comp = ranges::less,
                 typename Proj1 = identity,
                 typename Proj2 = identity,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range1>,
                         is_input_range<Range2>,
                         is_mergeable<ranges::iterator_t<Range1>,
                                      ranges::iterator_t<Range2>,
                                      Out,
                                      Comp,
                                      Proj1,
                                      Proj2>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::in_in_out_result<
            ranges::borrowed_iterator_t<Range1>,
            ranges::borrowed_iterator_t<Range2>,
            Out>
        operator()(
            Range1&& _range1,
            Range2&& _range2,
            Out      _out,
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
                re_std::move(_out),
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
         * @param[in] _out     where to write.
         * @param[in] _comp    whether one element comes before another, called
         *                     by invoke: < where none is given.
         * @param[in] _proj1   what is asked of each element of the first range,
         *                     by invoke.
         * @param[in] _proj2   the same of the second.
         * @return where it stopped in each, and where the next one would be
         *         written.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Out,
                 typename Comp,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        ranges::in_in_out_result<Iter1, Iter2, Out>
        run(
            Iter1  _first1,
            Sent1  _last1,
            Iter2  _first2,
            Sent2  _last2,
            Out    _out,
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
                    *_out = *_first1;
                    ++_out;
                    ++_first1;
                }
                else if (relates(_comp, _proj2, _first2, _proj1, _first1))
                {
                    *_out = *_first2;
                    ++_out;
                    ++_first2;
                }
                else
                {
                    ++_first1;
                    ++_first2;
                }
            }
            for (; _first1 != _last1; ++_first1)
            {
                *_out = *_first1;
                ++_out;
            }
            for (; _first2 != _last2; ++_first2)
            {
                *_out = *_first2;
                ++_out;
            }

            return { re_std::move(_first1),
                     re_std::move(_first2),
                     re_std::move(_out) };
        }
    };

}  // internal

namespace ranges
{

// set_symmetric_difference_result
//   type: what ranges::set_symmetric_difference gives.
template<typename In1,
         typename In2,
         typename Out>
using set_symmetric_difference_result = in_in_out_result<In1, In2, Out>;

// set_symmetric_difference
//   object: copies the elements that are in one of two ranges and not in the
// other to another place, in order.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_set_symmetric_difference_fn
    set_symmetric_difference{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SET_SYMMETRIC_DIFFERENCE_HPP
