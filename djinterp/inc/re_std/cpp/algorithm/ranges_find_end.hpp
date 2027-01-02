/*******************************************************************************
* djinterp [re_std]                                          ranges_find_end.hpp
*
* ranges::find_end:
*   Finds the last place where a range has the elements of another, one after
* another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::find_end, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_find_end.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_FIND_END_HPP
#define RE_STD_ALGORITHM_RANGES_FIND_END_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"        // identity
#include "../functional/invoke.hpp"          // invoke
#include "../functional/ranges_comparisons.hpp"  // ranges::less, equal_to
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

    // ranges_find_end_fn
    //   struct: ranges::find_end.
    struct ranges_find_end_fn
    {
        /**
         * @brief Finds the last place where a range has the elements of
         *        another, one after another.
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
         * @return the elements there, or none of them, at the end.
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
        ranges::subrange<Iter1>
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
         * @return the elements there, or none of them, at the end.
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
        ranges::borrowed_subrange_t<Range1>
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
         * @brief Goes backwards where both can, or forward.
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
         * @return the elements there, or none.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Rel,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter1>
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
            // goes_back
            //   type: whether both can go backwards.
            typedef integral_constant<
                bool,
                ( (is_bidirectional_iterator<Iter1>::value) &&
                  (is_bidirectional_iterator<Iter2>::value) )> goes_back;

            return run_by(re_std::move(_first1),
                          re_std::move(_last1),
                          re_std::move(_first2),
                          re_std::move(_last2),
                          _rel,
                          _proj1,
                          _proj2,
                          goes_back());
        }

        /**
         * @brief Goes backwards.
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
         * @return the elements there, or none.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Rel,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter1>
        run_by(
            Iter1  _first1,
            Sent1  _last1,
            Iter2  _first2,
            Sent2  _last2,
            Rel&   _rel,
            Proj1& _proj1,
            Proj2& _proj2,
            true_type
        )
        {
            const Iter1 end1 = ranges::next(_first1, re_std::move(_last1));
            const Iter2 end2 = ranges::next(_first2, re_std::move(_last2));

            if (_first2 == end2)
            {
                return ranges::subrange<Iter1>(end1, end1);
            }

            for (Iter1 last = end1; last != _first1; --last)
            {
                Iter1 at1 = last;
                Iter2 at2 = end2;

                while (true)
                {
                    if (at2 == _first2)
                    {
                        return ranges::subrange<Iter1>(
                            re_std::move(at1),
                            re_std::move(last));
                    }
                    if (at1 == _first1)
                    {
                        // what is left is shorter, and so is all that is before
                        // it
                        return ranges::subrange<Iter1>(end1, end1);
                    }
                    --at1;
                    --at2;
                    if (!relates(_rel, _proj1, at1, _proj2, at2))
                    {
                        break;
                    }
                }
            }

            return ranges::subrange<Iter1>(end1, end1);
        }

        /**
         * @brief Goes forward, from one place to the next.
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
         * @return the elements there, or none.
         */
        template<typename Iter1,
                 typename Sent1,
                 typename Iter2,
                 typename Sent2,
                 typename Rel,
                 typename Proj1,
                 typename Proj2>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter1>
        run_by(
            Iter1  _first1,
            Sent1  _last1,
            Iter2  _first2,
            Sent2  _last2,
            Rel&   _rel,
            Proj1& _proj1,
            Proj2& _proj2,
            false_type
        )
        {
            if (_first2 == _last2)
            {
                const Iter1 end = ranges::next(re_std::move(_first1),
                                               re_std::move(_last1));

                return ranges::subrange<Iter1>(end, end);
            }

            Iter1 found_first = _first1;
            Iter1 found_last  = _first1;
            bool  is_found    = false;
            while (true)
            {
                // the next place
                while ( (_first1 != _last1) &&
                        (!relates(_rel, _proj1, _first1, _proj2, _first2)) )
                {
                    ++_first1;
                }
                if (_first1 == _last1)
                {
                    break;
                }

                Iter1 at1 = _first1;
                Iter2 at2 = _first2;
                while (true)
                {
                    ++at1;
                    ++at2;
                    if (at2 == _last2)
                    {
                        found_first = _first1;
                        found_last  = at1;
                        is_found    = true;
                        break;
                    }
                    if (at1 == _last1)
                    {
                        if (is_found)
                        {
                            return ranges::subrange<Iter1>(
                                found_first,
                                found_last);
                        }

                        return ranges::subrange<Iter1>(at1, at1);
                    }
                    if (!relates(_rel, _proj1, at1, _proj2, at2))
                    {
                        break;
                    }
                }
                ++_first1;
            }
            if (is_found)
            {
                return ranges::subrange<Iter1>(found_first, found_last);
            }

            return ranges::subrange<Iter1>(_first1, _first1);
        }
    };

}  // internal

namespace ranges
{

// find_end
//   object: finds the last place where a range has the elements of another, one
// after another.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_find_end_fn find_end{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_FIND_END_HPP
