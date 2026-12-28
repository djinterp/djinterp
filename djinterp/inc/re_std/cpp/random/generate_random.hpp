/*******************************************************************************
* djinterp [re_std]                                          generate_random.hpp
*
* The function templates ranges::generate_random:
*   A whole range filled with a generator's numbers, or a distribution's, in one
* call, C++26's.
*
*   WHAT IT IS FOR IS A GENERATOR THAT CAN DO BETTER THAN ONE AT A TIME: where
* the generator, or the distribution, has a member generate_random that takes
* the range, that is called; otherwise each element is given a number of its
* own, in order.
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

#include "../iterator/range_operations.hpp"      // ranges::next
#include "../ranges/borrowed_iterator_t.hpp"     // borrowed_iterator_t
#include "../ranges/range_checks.hpp"            // is_range
#include "../ranges/ranges_access.hpp"           // ranges::begin, ranges::end
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../type_traits/integral_constant.hpp"  // true_type, false_type
#include "../utility/declval.hpp"                // declval
#include "../utility/forward.hpp"                // forward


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

}  // internal


//==============================================================================
// 2.  GENERATE_RANDOM
//==============================================================================

namespace ranges
{

/**
 * @brief Fills a range between two places with a generator's numbers.
 *
 * @param[out]    _first      the first element.
 * @param[in]     _last       the end.
 * @param[in,out] _generator  the generator.
 * @return the end reached.
 */
template<typename Output,
         typename Sentinel,
         typename Generator>
RE_STD_CONSTEXPR_CPP14
typename enable_if<(re_std::internal::random_ends<Output, Sentinel>::value),
                   Output>::type
generate_random(
    Output      _first,
    Sentinel    _last,
    Generator&& _generator
)
{
    for (; _first != _last; ++_first)
    {
        *_first = _generator();
    }

    return _first;
}

/**
 * @brief Fills a range between two places with a distribution's numbers.
 *
 * @param[out]    _first         the first element.
 * @param[in]     _last          the end.
 * @param[in,out] _generator     the generator.
 * @param[in,out] _distribution  the distribution.
 * @return the end reached.
 */
template<typename Output,
         typename Sentinel,
         typename Generator,
         typename Distribution>
RE_STD_CONSTEXPR_CPP14
typename enable_if<(re_std::internal::random_ends<Output, Sentinel>::value),
                   Output>::type
generate_random(
    Output         _first,
    Sentinel       _last,
    Generator&&    _generator,
    Distribution&& _distribution
)
{
    for (; _first != _last; ++_first)
    {
        *_first = _distribution(_generator);
    }

    return _first;
}

/**
 * @brief Fills a range with a generator's numbers, by the generator's own
 *        generate_random.
 *
 * @param[out]    _range      the range.
 * @param[in,out] _generator  the generator.
 * @return the range's end.
 */
template<typename Range,
         typename Generator>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    ( (re_std::internal::is_range<Range>::value) &&
      (re_std::internal::random_fills<Generator, Range>::value) ),
    borrowed_iterator_t<Range> >::type
generate_random(
    Range&&     _range,
    Generator&& _generator
)
{
    _generator.generate_random(re_std::forward<Range>(_range));

    return ranges::next(ranges::begin(_range), ranges::end(_range));
}

/**
 * @brief Fills a range with a generator's numbers, one after another.
 *
 * @param[out]    _range      the range.
 * @param[in,out] _generator  the generator.
 * @return the range's end.
 */
template<typename Range,
         typename Generator>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    ( (re_std::internal::is_range<Range>::value) &&
      (!re_std::internal::random_fills<Generator, Range>::value) ),
    borrowed_iterator_t<Range> >::type
generate_random(
    Range&&     _range,
    Generator&& _generator
)
{
    return ranges::generate_random(ranges::begin(_range),
                                   ranges::end(_range),
                                   _generator);
}

/**
 * @brief Fills a range with a distribution's numbers, by the distribution's own
 *        generate_random.
 *
 * @param[out]    _range         the range.
 * @param[in,out] _generator     the generator.
 * @param[in,out] _distribution  the distribution.
 * @return the range's end.
 */
template<typename Range,
         typename Generator,
         typename Distribution>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    ( (re_std::internal::is_range<Range>::value) &&
      (re_std::internal::random_draws<Distribution, Range, Generator>::value) ),
    borrowed_iterator_t<Range> >::type
generate_random(
    Range&&        _range,
    Generator&&    _generator,
    Distribution&& _distribution
)
{
    _distribution.generate_random(re_std::forward<Range>(_range), _generator);

    return ranges::next(ranges::begin(_range), ranges::end(_range));
}

/**
 * @brief Fills a range with a distribution's numbers, one after another.
 *
 * @param[out]    _range         the range.
 * @param[in,out] _generator     the generator.
 * @param[in,out] _distribution  the distribution.
 * @return the range's end.
 */
template<typename Range,
         typename Generator,
         typename Distribution>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    ( (re_std::internal::is_range<Range>::value) &&
      (!re_std::internal::random_draws<Distribution,
                                       Range,
                                       Generator>::value) ),
    borrowed_iterator_t<Range> >::type
generate_random(
    Range&&        _range,
    Generator&&    _generator,
    Distribution&& _distribution
)
{
    return ranges::generate_random(ranges::begin(_range),
                                   ranges::end(_range),
                                   _generator,
                                   _distribution);
}

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANDOM_GENERATE_RANDOM_HPP
