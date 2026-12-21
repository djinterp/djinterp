/*******************************************************************************
* djinterp [test]                                       test_counter_options.hpp
*
* DTest's counters for the C++ face: their options.
*   How a test counter starts: DTestCounterOptions, its step and its floor,
* holding the knobs' defaults when value-initialized; a tally hands its options
* to every counter it tracks. test_counter.hpp includes this header and, like
* it, it is empty below C++17.
*
* HOW TO USE
* ----------
*     DTestCounterOptions<> options;  // the knobs'
*
*     options.step = 2;
*     DTestCounter<> c(options);
*
*   DTestCounter and DTestTally are test_counter.hpp's.
*
* OPTIONS
* -------
*   DTestCounterOptions<V>: its step, how far one occurrence moves a counter,
* and whether it is held at or above zero. Its defaults are the knobs'.
*
* CONFIGURATION
* -------------
*   modules/test/config/c/cfg_test_counter.h: D_CFG_TEST_COUNTER_STEP and
* D_CFG_TEST_COUNTER_FLOOR give the defaults.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/util/counter/test_counter_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  DTestCounterOptions
*/

#ifndef DJINTERP_TEST_UTIL_COUNTER_TEST_COUNTER_OPTIONS_HPP
#define DJINTERP_TEST_UTIL_COUNTER_TEST_COUNTER_OPTIONS_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5), as test_counter.hpp is.
#include "../../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../../../cpp/djinterp.hpp"       // framework root
#include "../../../config/c/cfg_test_counter.h"  // the knobs
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// 1.1    DTestCounterOptions
//------------------------------------------------------------------------------
// DTestCounterOptions
//   struct: how a test counter starts. Value-initialized, it holds the knobs'
// defaults; C's counterpart is struct dj_test_counter_options. For example:
//
//     DTestCounterOptions<> options;    // the knobs'
//     options.step      = 2;
//     options.has_floor = true;
//     DTestCounter<>        c(options);
//     DTestTally<>          t(options);
template<typename ValueType = re_std::int64_t>
struct DTestCounterOptions
{
    // how far one occurrence moves a counter; not 0
    ValueType step      = static_cast<ValueType>(D_INTERNAL_TEST_COUNTER_STEP);
    // hold the counter at or above zero
    bool      has_floor = (D_INTERNAL_TEST_COUNTER_FLOOR != 0);
};

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_UTIL_COUNTER_TEST_COUNTER_OPTIONS_HPP
