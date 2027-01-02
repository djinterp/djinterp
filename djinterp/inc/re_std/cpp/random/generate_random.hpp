/*******************************************************************************
* djinterp [re_std]                                          generate_random.hpp
*
* The function object ranges::generate_random:
*   A whole range filled with a generator's numbers, or a distribution's, in one
* call, C++26's.
*
*   WHAT IT IS FOR IS A GENERATOR THAT CAN DO BETTER THAN ONE AT A TIME: where
* the generator, or the distribution, has a member generate_random that takes
* the range, that is called; otherwise each element is given a number of its
* own, in order.
*
*   Two iterators are a range of their own, and go the same way. As every
* algorithm of ranges it is an object, which no argument's namespace has a say
* in; until 2026-12-27 it was a function template.
*
*   THE FLOOR IS C++11, re_std's ranges' own. std has it with concepts, from
* C++26.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::generate_random, part of re_std's
* <random>.
*
*     double                                   heights[100];
*     re_std::mt19937                          engine(42u);
*     re_std::normal_distribution<double>      height(175.0, 7.0);
*
*     re_std::ranges::generate_random(heights, engine, height);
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
* path:      /inc/re_std/cpp/random/generate_random.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A MEMBER OF ITS OWN
    -------------------
2.  GENERATE_RANDOM
    ---------------
*/

#ifndef RE_STD_RANDOM_GENERATE_RANDOM_HPP
#define RE_STD_RANDOM_GENERATE_RANDOM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../algorithm/ranges_requirements.hpp"  // is_bit_generator
#include "../functional/invoke.hpp"              // invoke
#include "../iterator/iterator_checks.hpp"       // is_output_iterator
#include "../iterator/range_operations.hpp"      // ranges::next
#include "../ranges/borrowed_iterator_t.hpp"     // borrowed_iterator_t
#include "../ranges/range_checks.hpp"            // is_output_range
#include "../ranges/iterator_t.hpp"              // iterator_t
#include "../ranges/ranges_access.hpp"           // ranges::begin, ranges::end
#include "../ranges/sentinel_t.hpp"              // sentinel_t
#include "../ranges/subrange.hpp"                // subrange
#include "../type_traits/type_traits.hpp"        // enable_if, invoke_result
#include "../utility/declval.hpp"                // declval
#include "../utility/forward.hpp"                // forward
#include "../utility/move.hpp"                   // move


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  A MEMBER OF ITS OWN
//==============================================================================

    // random_fills
    //   trait: true if generator.generate_random(range) can be written.
    template<typename Generator,
             typename Range>
    struct random_fills
    {
        // test
        //   function: named by its type alone.
        template<typename Other>
        static decltype(
            static_cast<void>(
                declval<Other&>().generate_random(declval<Range>())),
            true_type()) test(int);
        template<typename Other>
        static false_type test(...);

        // value
        //   constant: whether it can.
        static constexpr bool value = decltype(test<Generator>(0))::value;
    };

    // random_draws
    //   trait: true if distribution.generate_random(range, generator) can be
    // written.
    template<typename Distribution,
             typename Range,
             typename Generator>
    struct random_draws
    {
        // test
        //   function: named by its type alone.
        template<typename Other>
        static decltype(
            static_cast<void>(
                declval<Other&>().generate_random(declval<Range>(),
                                                  declval<Generator&>())),
            true_type()) test(int);
        template<typename Other>
        static false_type test(...);

        // value
        //   constant: whether it can.
        static constexpr bool value = decltype(test<Distribution>(0))::value;
    };

    // random_ends
    //   trait: true if a Sentinel can be what an Output runs to: the two are
    // compared by !=. A range and its generator are not.
    template<typename Output,
             typename Sentinel>
    struct random_ends
    {
        // test
        //   function: named by its type alone.
        template<typename Other>
        static decltype(
            static_cast<bool>(declval<Other&>() != declval<Sentinel&>()),
            true_type()) test(int);
        template<typename Other>
        static false_type test(...);

        // value
        //   constant: whether it can.
        static constexpr bool value = decltype(test<Output>(0))::value;
    };


//==============================================================================
// 2.  GENERATE_RANDOM
//==============================================================================

    // ranges_generate_random_fn
    //   struct: ranges::generate_random.
    struct ranges_generate_random_fn
    {
        /**
         * @brief Fills a range between two places with a generator's numbers.
         *
         * @param[in]     _first      the first element.
         * @param[in]     _last       the end.
         * @param[in,out] _generator  the generator.
         * @return the end.
         */
        template<typename Out,
                 typename Sent,
                 typename Generator,
                 typename enable_if<
                     ( (is_bit_generator<
                         typename remove_cvref<Generator>::type>::value)      &&
                       (is_output_iterator<
                           Out,
                           typename invoke_result<Generator&>::type>::value)  &&
                       (is_sentinel_for<Sent, Out>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Out         _first,
            Sent        _last,
            Generator&& _generator
        ) const
        {
            return (*this)(
                ranges::subrange<Out, Sent>(re_std::move(_first),
                                            re_std::move(_last)),
                _generator);
        }

        /**
         * @brief Fills a range between two places with a distribution's
         *        numbers.
         *
         * @param[in]     _first         the first element.
         * @param[in]     _last          the end.
         * @param[in,out] _generator     the generator.
         * @param[in,out] _distribution  the distribution.
         * @return the end.
         */
        template<typename Out,
                 typename Sent,
                 typename Generator,
                 typename Distribution,
                 typename enable_if<
                     ( (is_bit_generator<
                         typename remove_cvref<Generator>::type>::value)  &&
                       (is_arithmetic<typename invoke_result<
                           Distribution&,
                           Generator&>::type>::value)                     &&
                       (is_output_iterator<Out, typename invoke_result<
                           Distribution&,
                           Generator&>::type>::value)                     &&
                       (is_sentinel_for<Sent, Out>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Out
        operator()(
            Out            _first,
            Sent           _last,
            Generator&&    _generator,
            Distribution&& _distribution
        ) const
        {
            return (*this)(
                ranges::subrange<Out, Sent>(re_std::move(_first),
                                            re_std::move(_last)),
                _generator,
                _distribution);
        }

        /**
         * @brief Fills a range with a generator's numbers, by its own
         *        generate_random where it has one.
         *
         * @param[in]     _range      the range.
         * @param[in,out] _generator  the generator.
         * @return the end.
         */
        template<typename Range,
                 typename Generator,
                 typename enable_if<
                     ( (is_bit_generator<
                         typename remove_cvref<Generator>::type>::value) &&
                       (is_output_range<
                           Range,
                           typename invoke_result<Generator&>::type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&     _range,
            Generator&& _generator
        ) const
        {
            return by_generator(re_std::forward<Range>(_range),
                                _generator,
                                integral_constant<
                                    bool,
                                    random_fills<Generator, Range>::value>());
        }

        /**
         * @brief Fills a range with a distribution's numbers, by its own
         *        generate_random where it has one.
         *
         * @param[in]     _range         the range.
         * @param[in,out] _generator     the generator.
         * @param[in,out] _distribution  the distribution.
         * @return the end.
         */
        template<typename Range,
                 typename Generator,
                 typename Distribution,
                 typename enable_if<
                     ( (is_bit_generator<
                         typename remove_cvref<Generator>::type>::value)  &&
                       (is_arithmetic<typename invoke_result<
                           Distribution&,
                           Generator&>::type>::value)                     &&
                       (is_output_range<Range, typename invoke_result<
                           Distribution&,
                           Generator&>::type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&        _range,
            Generator&&    _generator,
            Distribution&& _distribution
        ) const
        {
            return by_distribution(
                re_std::forward<Range>(_range),
                _generator,
                _distribution,
                integral_constant<
                    bool,
                    random_draws<Distribution, Range, Generator>::value>());
        }

    private:
        /**
         * @brief Lets the generator do it.
         *
         * @param[in]     _range      the range.
         * @param[in,out] _generator  the generator.
         * @return the end.
         */
        template<typename Range,
                 typename Generator>
        static RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        by_generator(
            Range&&    _range,
            Generator& _generator,
            true_type
        )
        {
            _generator.generate_random(re_std::forward<Range>(_range));

            return ranges::next(ranges::begin(_range), ranges::end(_range));
        }

        /**
         * @brief Asks for one number after another.
         *
         * @param[in]     _range      the range.
         * @param[in,out] _generator  the generator.
         * @return the end.
         */
        template<typename Range,
                 typename Generator>
        static RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        by_generator(
            Range&&    _range,
            Generator& _generator,
            false_type
        )
        {
            ranges::iterator_t<Range>       at   = ranges::begin(_range);
            const ranges::sentinel_t<Range> last = ranges::end(_range);

            for (; at != last; ++at)
            {
                *at = re_std::invoke(_generator);
            }

            return at;
        }

        /**
         * @brief Lets the distribution do it.
         *
         * @param[in]     _range         the range.
         * @param[in,out] _generator     the generator.
         * @param[in,out] _distribution  the distribution.
         * @return the end.
         */
        template<typename Range,
                 typename Generator,
                 typename Distribution>
        static RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        by_distribution(
            Range&&       _range,
            Generator&    _generator,
            Distribution& _distribution,
            true_type
        )
        {
            _distribution.generate_random(re_std::forward<Range>(_range),
                                          _generator);

            return ranges::next(ranges::begin(_range), ranges::end(_range));
        }

        /**
         * @brief Asks for one number after another.
         *
         * @param[in]     _range         the range.
         * @param[in,out] _generator     the generator.
         * @param[in,out] _distribution  the distribution.
         * @return the end.
         */
        template<typename Range,
                 typename Generator,
                 typename Distribution>
        static RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        by_distribution(
            Range&&       _range,
            Generator&    _generator,
            Distribution& _distribution,
            false_type
        )
        {
            ranges::iterator_t<Range>       at   = ranges::begin(_range);
            const ranges::sentinel_t<Range> last = ranges::end(_range);

            for (; at != last; ++at)
            {
                *at = re_std::invoke(_distribution, _generator);
            }

            return at;
        }
    };

}  // internal

namespace ranges
{

// generate_random
//   object: fills a range with random numbers.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_generate_random_fn generate_random{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANDOM_GENERATE_RANDOM_HPP
