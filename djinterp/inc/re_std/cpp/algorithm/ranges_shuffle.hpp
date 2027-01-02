/*******************************************************************************
* djinterp [re_std]                                           ranges_shuffle.hpp
*
* ranges::shuffle:
*   Puts the elements in an order that is any with the same chance.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::shuffle, part of re_std's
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
* path:      /inc/re_std/cpp/algorithm/ranges_shuffle.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_SHUFFLE_HPP
#define RE_STD_ALGORITHM_RANGES_SHUFFLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iter_swap.hpp"         // ranges::iter_swap
#include "../iterator/range_operations.hpp"  // ranges::advance and its kin
#include "../random/random_internal.hpp"     // random_below
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"          // iterator_t
#include "../ranges/range_checks.hpp"        // is_input_range and its kin
#include "../ranges/ranges_access.hpp"       // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"    // enable_if, invoke_result, is_...
#include "../utility/move.hpp"               // move
#include "./ranges_requirements.hpp"         // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_shuffle_fn
    //   struct: ranges::shuffle.
    struct ranges_shuffle_fn
    {
        /**
         * @brief Puts the elements in an order that is any with the same
         *        chance.
         *
         * @param[in]     _first      the first element.
         * @param[in]     _last       the end.
         * @param[in,out] _generator  where the random numbers come from.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Generator,
                 typename enable_if<
                     conjunction<
                         is_random_access_run<Iter, Sent>,
                         is_permutable<Iter>,
                         is_bit_generator<
                             typename remove_reference<
                                 Generator>::type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Iter
        operator()(
            Iter        _first,
            Sent        _last,
            Generator&& _generator
        ) const
        {
            return run(re_std::move(_first), re_std::move(_last), _generator);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in]     _range      the range.
         * @param[in,out] _generator  where the random numbers come from.
         * @return the end.
         */
        template<typename Range,
                 typename Generator,
                 typename enable_if<
                     conjunction<
                         is_random_access_range<Range>,
                         is_permutable<ranges::iterator_t<Range>>,
                         is_bit_generator<
                             typename remove_reference<
                                 Generator>::type>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&     _range,
            Generator&& _generator
        ) const
        {
            return run(ranges::begin(_range), ranges::end(_range), _generator);
        }

    private:
        /**
         * @brief Exchanges each element with one of those up to it.
         *
         * @param[in]     _first      the first element.
         * @param[in]     _last       the end.
         * @param[in,out] _generator  where the random numbers come from.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Generator>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter       _first,
            Sent       _last,
            Generator& _generator
        )
        {
            const Iter                    end   = ranges::next(_first,
                                                               re_std::move(
                                                                   _last));
            const iter_difference_t<Iter> count = end - _first;

            for (iter_difference_t<Iter> i = 1; i < count; ++i)
            {
                const iter_difference_t<Iter> other =
                    static_cast<iter_difference_t<Iter> >(
                        random_below(_generator, static_cast<random_word>(i)));

                if (other != i)
                {
                    ranges::iter_swap(_first + i, _first + other);
                }
            }

            return end;
        }
    };

}  // internal

namespace ranges
{

// shuffle
//   object: puts the elements in an order that is any with the same chance.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_shuffle_fn shuffle{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_SHUFFLE_HPP
