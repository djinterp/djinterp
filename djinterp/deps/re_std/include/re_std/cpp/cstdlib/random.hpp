/*******************************************************************************
* re_std [cstdlib]                                                    random.hpp
*
* rand and srand (re-exports):
*   The C pseudo-random generator. Re-exported rather than reimplemented
* because the sequence is the runtime's, and code that seeds with srand
* and reads with a re_std::rand would otherwise be drawing from a
* different generator than the rest of the process.
*
*   KNOW WHAT THIS IS BEFORE USING IT:
*   rand() carries hidden global state, so it is not thread-safe; its
* quality is unspecified and is poor on several widely used runtimes; and
* the common `rand() % n` idiom is biased whenever n does not divide
* RAND_MAX + 1. RAND_MAX itself is only guaranteed to reach 32767.
*
*   None of that is fixable from here - a better generator would be a
* different generator, and providing one under this name would break the
* interoperation that is the reason for re-exporting. The right answer is
* <random>'s engines and distributions, catalogued at priority 40 and not
* yet implemented.
*
*   RAND_MAX is a macro and therefore has no re_std:: spelling; including
* this header makes it available exactly as <cstdlib> does.
*
* HOW TO USE
* ----------
*   Include this header for re_std::random, part of re_std's <cstdlib>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/cstdlib/random.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CSTDLIB_RANDOM_HPP
#define RE_STD_CSTDLIB_RANDOM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstdlib>  // abort


namespace re_std
{

    // rand
    //   function: next value in the runtime's pseudo-random sequence,
    // in [0, RAND_MAX]. Not thread-safe; quality unspecified.
    using ::std::rand;

    // srand
    //   function: seed the sequence. The same seed reproduces the same
    // sequence within one runtime, but not across runtimes.
    using ::std::srand;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CSTDLIB_RANDOM_HPP
