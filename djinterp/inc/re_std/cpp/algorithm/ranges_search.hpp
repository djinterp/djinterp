/*******************************************************************************
* djinterp [re_std]                                            ranges_search.hpp
*
* ranges::search:
*   Finds the first place where a range has the elements of another, one after
* another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::search, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_search.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SEARCH_HPP
#define RE_STD_ALGORITHM_RANGES_SEARCH_HPP 1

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

    // ranges_search_fn
    //   struct: ranges::search.
    struct ranges_search_fn
    {
        /**
         * @brief Finds the first place where a range has the elements of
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
         * @brief Looks for it: where the distances are known, not where too few
         *        elements are left.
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
            // are_sized
            //   type: whether both know how far it is to the end.
            typedef integral_constant<
                bool,
                ( (is_sized_sentinel_for<Sent1, Iter1>::value) &&
                  (is_sized_sentinel_for<Sent2, Iter2>::value) )> are_sized;

            return run_by(re_std::move(_first1),
                          re_std::move(_last1),
                          re_std::move(_first2),
                          re_std::move(_last2),
                          _rel,
                          _proj1,
                          _proj2,
                          are_sized());
        }

        /**
         * @brief Looks for it where the distances are known.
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
            const iter_difference_t<Iter2> wanted = _last2 - _first2;
            iter_difference_t<Iter1>       left   = _last1 - _first1;

            for (; left >= wanted; ++_first1, (void)--left)
            {
                Iter1 at1 = _first1;
                Iter2 at2 = _first2;

                while (true)
                {
                    if (at2 == _last2)
                    {
                        return ranges::subrange<Iter1>(
                            re_std::move(_first1),
                            re_std::move(at1));
                    }
                    if (!relates(_rel, _proj1, at1, _proj2, at2))
                    {
                        break;
                    }
                    ++at1;
                    ++at2;
                }
            }

            const Iter1 end =
                ranges::next(re_std::move(_first1), re_std::move(_last1));

            return ranges::subrange<Iter1>(end, end);
        }

        /**
         * @brief Looks for it where they are not.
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
            for (; ; ++_first1)
            {
                Iter1 at1 = _first1;
                Iter2 at2 = _first2;

                while (true)
                {
                    if (at2 == _last2)
                    {
                        return ranges::subrange<Iter1>(
                            re_std::move(_first1),
                            re_std::move(at1));
                    }
                    if (at1 == _last1)
                    {
                        return ranges::subrange<Iter1>(at1, at1);
                    }
                    if (!relates(_rel, _proj1, at1, _proj2, at2))
                    {
                        break;
                    }
                    ++at1;
                    ++at2;
                }
            }
        }
    };

}  // internal

namespace ranges
{

// search
//   object: finds the first place where a range has the elements of another,
// one after another.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_search_fn search{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SEARCH_HPP
