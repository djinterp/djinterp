/*******************************************************************************
* djinterp [re_std]                                       ranges_shift_right.hpp
*
* ranges::shift_right:
*   Moves the elements towards the end by some places; the last ones are gone.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::shift_right, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_shift_right.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SHIFT_RIGHT_HPP
#define RE_STD_ALGORITHM_RANGES_SHIFT_RIGHT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_move.hpp"         // ranges::iter_move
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
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_shift_right_fn
    //   struct: ranges::shift_right.
    struct ranges_shift_right_fn
    {
        /**
         * @brief Moves the elements towards the end by some places; the last
         *        ones are gone.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _count  by how many places.
         * @return the elements that are left; none where it was by as many as
         *         there are, or more.
         */
        template<typename Iter,
                 typename Sent,
                 typename enable_if<
                     conjunction<
                         is_forward_run<Iter, Sent>,
                         is_permutable<Iter>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        operator()(
            Iter                    _first,
            Sent                    _last,
            iter_difference_t<Iter> _count
        ) const
        {
            return run(re_std::move(_first), re_std::move(_last), _count);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _count  by how many places.
         * @return the elements that are left; none where it was by as many as
         *         there are, or more.
         */
        template<typename Range,
                 typename enable_if<
                     conjunction<
                         is_forward_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_subrange_t<Range>
        operator()(
            Range&&                                      _range,
            iter_difference_t<ranges::iterator_t<Range>> _count
        ) const
        {
            return run(ranges::begin(_range), ranges::end(_range), _count);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _count  by how many places.
         * @return the elements that are left; none where it was by as many as
         *         there are, or more.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP14
        ranges::subrange<Iter>
        run(
            Iter                    _first,
            Sent                    _last,
            iter_difference_t<Iter> _count
        )
        {
            Iter found = _first;

            if (_count > 0)
            {
                if (ranges::advance(found, _count, _last) != 0)
                {
                    return ranges::subrange<Iter>(found, found);
                }
            }
            else
            {
                return ranges::subrange<Iter>(
                    _first,
                    ranges::next(_first, re_std::move(_last)));
            }

            const Iter end = run_by(re_std::move(_first),
                                    found,
                                    re_std::move(_last),
                                    integral_constant<
                                        bool,
                                        is_bidirectional_iterator<
                                            Iter>::value>());

            return ranges::subrange<Iter>(re_std::move(found), end);
        }

        /**
         * @brief Moves the last one first.
         *
         * @param[in] _first  the first element.
         * @param[in] _found  where the first one is to go.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run_by(
            Iter _first,
            Iter _found,
            Sent _last,
            true_type
        )
        {
            const Iter end  = ranges::next(_found, re_std::move(_last));
            Iter       from = end;
            Iter       out  = end;

            ranges::advance(from, -ranges::distance(_first, _found));
            while (from != _first)
            {
                --from;
                --out;
                *out = ranges::iter_move(from);
            }

            return end;
        }

        /**
         * @brief Goes forward: the places at the front keep the elements that
         *        are to be written over, a part as long as they are after the
         *        other.
         *
         * @param[in] _first  the first element.
         * @param[in] _found  where the first one is to go.
         * @param[in] _last   the end.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run_by(
            Iter _first,
            Iter _found,
            Sent _last,
            false_type
        )
        {
            // where the part that is being moved is, and where it goes
            Iter head = _first;
            Iter tail = _found;

            while (head != _found)
            {
                if (tail == _last)
                {
                    // no more than one part is left
                    for (; _first != head; ++_first)
                    {
                        *_found = ranges::iter_move(_first);
                        ++_found;
                    }

                    return tail;
                }
                ++head;
                ++tail;
            }

            while (true)
            {
                for (Iter kept = _first; kept != _found; ++kept)
                {
                    if (tail == _last)
                    {
                        // the rest of the part goes before what was exchanged
                        // already
                        for (Iter from = kept; from != _found; ++from)
                        {
                            *head = ranges::iter_move(from);
                            ++head;
                        }
                        for (Iter from = _first; from != kept; ++from)
                        {
                            *head = ranges::iter_move(from);
                            ++head;
                        }

                        return tail;
                    }
                    ranges::iter_swap(kept, head);
                    ++head;
                    ++tail;
                }
            }
        }
    };

}  // internal

namespace ranges
{

// shift_right
//   object: moves the elements towards the end by some places; the last ones
// are gone.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_shift_right_fn shift_right{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SHIFT_RIGHT_HPP
