/*******************************************************************************
* re_std [random]                               uniform_random_bit_generator.hpp
*
* The concept uniform_random_bit_generator:
*   What a distribution draws from: a function object whose call gives an
* unsigned integer, each one from min() to max() as likely as another, both
* known at compile time.
*
*   THE FLOOR IS C++20, since it is a concept. re_std's distributions ask
* nothing of a generator but the same members, and take one at every level.
*
* HOW TO USE
* ----------
*   Include this header for re_std::uniform_random_bit_generator, part of
* re_std's <random>.
*
*     template<re_std::uniform_random_bit_generator Generator>
*     int roll(Generator& generator);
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/random/uniform_random_bit_generator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_UNIFORM_RANDOM_BIT_GENERATOR_HPP
#define RE_STD_RANDOM_UNIFORM_RANDOM_BIT_GENERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

#include "../concepts/invocable.hpp"             // invocable
#include "../concepts/same_as.hpp"               // same_as
#include "../concepts/unsigned_integral.hpp"     // unsigned_integral
#include "../type_traits/integral_constant.hpp"  // bool_constant


namespace re_std
{

// uniform_random_bit_generator
//   concept: a call of a Generator& gives an unsigned integer, and min() and
// max() are constants of its type, the first below the second.
template<typename Generator>
concept uniform_random_bit_generator =
    invocable<Generator&> &&
    requires (Generator& _generator)
    {
        requires unsigned_integral<decltype(_generator())>;
        { (Generator::min)() } -> same_as<decltype(_generator())>;
        { (Generator::max)() } -> same_as<decltype(_generator())>;
        requires bool_constant<
            ((Generator::min)() < (Generator::max)())>::value;
    };

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_RANDOM_UNIFORM_RANDOM_BIT_GENERATOR_HPP
