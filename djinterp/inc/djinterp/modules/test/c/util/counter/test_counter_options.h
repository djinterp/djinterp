/*******************************************************************************
* djinterp [test]                                         test_counter_options.h
*
* DTest's counters for the C face: their options.
*   How a test counter counts and how a tally keeps its counters: struct
* dj_test_counter_options and struct dj_test_tally_options, with the policy a
* full tally follows, and the two calls that start them from the knobs.
* test_counter.h includes this header.
*
* HOW TO USE
* ----------
*     struct dj_test_tally_options options;
*
*     d_test_tally_options_init(&options);
*     options.when_full = D_TEST_TALLY_FULL_OVERFLOW;
*     d_test_tally_init(&tally, &options);
*
*   d_test_tally_init and d_test_counter_init_with are test_counter.h's.
*
* OPTIONS
* -------
*   struct dj_test_counter_options (a counter's step and floor) and struct
* dj_test_tally_options (a tally's limit, what it does when full, and the
* options of each counter it tracks). Their _options_init functions start from
* the knobs.
*
* CONFIGURATION
* -------------
*   modules/test/config/c/cfg_test_counter.h: D_CFG_TEST_COUNTER_STEP,
* D_CFG_TEST_COUNTER_FLOOR and D_CFG_TEST_TALLY_WHEN_FULL give the defaults the
* _options_init functions set.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/util/counter/test_counter_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Options
         1.  dj_test_tally_when_full
         2.  dj_test_counter_options
         3.  dj_test_tally_options
2.  FUNCTIONS
    ---------
    1.  Defaults
*/

#ifndef DJINTERP_C_TEST_UTIL_COUNTER_TEST_COUNTER_OPTIONS_H
#define DJINTERP_C_TEST_UTIL_COUNTER_TEST_COUNTER_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../../../re_std/c/cstdint/dstdint.h"  // int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_test_tally_when_full
//   enum: what a full tally does with a key it cannot track.
enum dj_test_tally_when_full
{
    D_TEST_TALLY_FULL_REFUSE   = 0,  // tracking fails; counting it fails
    D_TEST_TALLY_FULL_OVERFLOW = 1   // counting it moves the overflow counter
};

// 1.1.2
// dj_test_counter_options
//   struct: how a test counter counts: what one occurrence moves it by, and
// whether it is held at or above zero.
struct dj_test_counter_options
{
    int64_t step;        // per occurrence; not 0
    bool    has_floor;   // held at or above zero
};

// 1.1.3
// dj_test_tally_options
//   struct: how a tally keeps its counters, and the options each new one
// starts with.
struct dj_test_tally_options
{
    size_t                         limit;      // keys at most; 1 to
                                               // D_TEST_TALLY_CAPACITY
    enum dj_test_tally_when_full   when_full;  // past the limit
    struct dj_test_counter_options counter;    // for each counter tracked
};


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Defaults
//------------------------------------------------------------------------------
/**
 * @brief Sets counter options to the knobs' defaults.
 *
 * @param[out] _options  the options; `NULL` is ignored.
 * @post `step` is D_CFG_TEST_COUNTER_STEP and `has_floor` is
 *       D_CFG_TEST_COUNTER_FLOOR.
 */
void
d_test_counter_options_init(
    struct dj_test_counter_options* _options
);

/**
 * @brief Sets tally options to the knobs' defaults.
 *
 * @param[out] _options  the options; `NULL` is ignored.
 * @post `limit` is D_TEST_TALLY_CAPACITY, `when_full` is
 *       D_CFG_TEST_TALLY_WHEN_FULL, and `counter` is
 *       d_test_counter_options_init's.
 */
void
d_test_tally_options_init(
    struct dj_test_tally_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_UTIL_COUNTER_TEST_COUNTER_OPTIONS_H
