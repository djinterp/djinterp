/*******************************************************************************
* re_std [random]                                      default_random_engine.hpp
*
* The type default_random_engine:
*   The engine for whoever has no reason to choose another. The standard leaves
* which one it is to the library, and they differ: libstdc++ has minstd_rand0,
* libc++ minstd_rand, MSVC mt19937. re_std's is mt19937 with every compiler.
*
* HOW TO USE
* ----------
*   Include this header for re_std::default_random_engine, part of re_std's
* <random>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/random/default_random_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANDOM_DEFAULT_RANDOM_ENGINE_HPP
#define RE_STD_RANDOM_DEFAULT_RANDOM_ENGINE_HPP 1

// re_std
#include "../../config.hpp"               // RE_STD_* configuration
#include "./mersenne_twister_engine.hpp"  // mt19937


namespace re_std
{

// default_random_engine
//   type: mt19937.
typedef mt19937 default_random_engine;

}  // re_std


#endif  // RE_STD_RANDOM_DEFAULT_RANDOM_ENGINE_HPP
