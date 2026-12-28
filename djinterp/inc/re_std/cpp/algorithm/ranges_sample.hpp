/*******************************************************************************
* djinterp [re_std]                                            ranges_sample.hpp
*
* ranges::sample:
*   Copies so many elements, any with the same chance, to another place.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::sample, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_sample.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SAMPLE_HPP
#define RE_STD_ALGORITHM_RANGES_SAMPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../random/random_internal.hpp"     // random_below
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/range_difference_t.hpp"  // range_difference_t
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_sample_fn
    //   struct: ranges::sample.
    struct ranges_sample_fn
    {
        /**
         * @brief Copies so many elements, any with the same chance, to another
         *        place.
         *
         * @note  In their order, where the elements can be gone through again.
         * @param[in]     _first      the first element.
         * @param[in]     _last       the end.
         * @param[in]     _out        where to write.
         * @param[in]     _count      how many; all where there are not as many.
         * @param[in,out] _generator  where the random numbers come from.
         * @return where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Generator,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_weakly_incrementable<Out>,
                         is_indirectly_copyable<Iter, Out>,
                         disjunction<
                             is_forward_iterator<Iter>,
                             is_random_access_iterator<Out>>,
                         is_bit_generator<
                             typename remove_reference<
                                 Generator>::type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Iter                    _first,
            Sent                    _last,
            Out                     _out,
            iter_difference_t<Iter> _count,
            Generator&&             _generator
        ) const
        {
            return run(re_std::move(_first),
                       re_std::move(_last),
                       re_std::move(_out),
                       _count,
                       _generator,
                       is_forward_iterator<Iter>());
        }

        /**
         * @brief The same of a range.
         *
         * @note  In their order, where the elements can be gone through again.
         * @param[in]     _range      the range.
         * @param[in]     _out        where to write.
         * @param[in]     _count      how many; all where there are not as many.
         * @param[in,out] _generator  where the random numbers come from.
         * @return where the next one would be written.
         */
        template<typename Range,
                 typename Out,
                 typename Generator,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_weakly_incrementable<Out>,
                         is_indirectly_copyable<ranges::iterator_t<Range>,
                                                Out>,
                         disjunction<
                             is_forward_iterator<ranges::iterator_t<Range>>,
                             is_random_access_iterator<Out>>,
                         is_bit_generator<
                             typename remove_reference<
                                 Generator>::type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Range&&                           _range,
            Out                               _out,
            ranges::range_difference_t<Range> _count,
            Generator&&                       _generator
        ) const
        {
            return run(ranges::begin(_range),
                       ranges::end(_range),
                       re_std::move(_out),
                       _count,
                       _generator,
                       is_forward_iterator<ranges::iterator_t<Range> >());
        }

    private:
        /**
         * @brief Takes each element with the chance that is left for it.
         *
         * @param[in]     _first      the first element.
         * @param[in]     _last       the end.
         * @param[in]     _out        where to write.
         * @param[in]     _count      how many.
         * @param[in,out] _generator  where the random numbers come from.
         * @return where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Generator>
        static RE_STD_CONSTEXPR_CPP14
        Out
        run(
            Iter                    _first,
            Sent                    _last,
            Out                     _out,
            iter_difference_t<Iter> _count,
            Generator&              _generator,
            true_type
        )
        {
            iter_difference_t<Iter> left = ranges::distance(_first, _last);

            if (_count > left)
            {
                _count = left;
            }
            for (; _count > 0; --left)
            {
                if (random_below(_generator,
                                 static_cast<random_word>(left - 1)) <
                    static_cast<random_word>(_count))
                {
                    *_out = *_first;
                    ++_out;
                    --_count;
                }
                ++_first;
            }

            return _out;
        }

        /**
         * @brief Keeps the first ones, and lets each that follows take the
         *        place of one of them with the chance that it has.
         *
         * @param[in]     _first      the first element.
         * @param[in]     _last       the end.
         * @param[in]     _out        where to write.
         * @param[in]     _count      how many.
         * @param[in,out] _generator  where the random numbers come from.
         * @return where the next one would be written.
         */
        template<typename Iter,
                 typename Sent,
                 typename Out,
                 typename Generator>
        static RE_STD_CONSTEXPR_CPP14
        Out
        run(
            Iter                    _first,
            Sent                    _last,
            Out                     _out,
            iter_difference_t<Iter> _count,
            Generator&              _generator,
            false_type
        )
        {
            iter_difference_t<Iter> seen = 0;

            for (; ( (_first != _last) && (seen < _count) ); ++_first)
            {
                _out[static_cast<iter_difference_t<Out> >(seen)] = *_first;
                ++seen;
            }
            if (seen < _count)
            {
                return _out + static_cast<iter_difference_t<Out> >(seen);
            }

            for (; _first != _last; ++_first)
            {
                const random_word place =
                    random_below(_generator, static_cast<random_word>(seen));

                if (place < static_cast<random_word>(_count))
                {
                    _out[static_cast<iter_difference_t<Out> >(place)] = *_first;
                }
                ++seen;
            }

            return _out + static_cast<iter_difference_t<Out> >(_count);
        }
    };

}  // internal

namespace ranges
{

// sample
//   object: copies so many elements, any with the same chance, to another
// place.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_sample_fn sample{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SAMPLE_HPP
