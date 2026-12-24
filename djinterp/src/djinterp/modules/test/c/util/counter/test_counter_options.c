/*******************************************************************************
* djinterp [test]                                         test_counter_options.c
*
* DTest's counters' options: the counter's and the full tally's
* defaults, from cfg_test_counter.h's knobs.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/util/counter/test_counter_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/test/c/util/counter/test_counter_options.h"  // corresponding header
// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../../inc/djinterp/modules/test/config/c/cfg_test_counter.h"  // D_INTERNAL_TEST_COUNTER_*
#include "../../../../../../../inc/djinterp/modules/test/c/util/counter/test_counter.h"  // D_TEST_TALLY_CAPACITY
// re_std
#include "../../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

/*
d_test_counter_options_init
  The knobs, resolved by cfg_test_counter.h.
*/
void
d_test_counter_options_init(
    struct dj_test_counter_options* _options
)
{
    // parameter validation
    if (!_options)
    {
        return;
    }

    _options->step      = (int64_t)D_INTERNAL_TEST_COUNTER_STEP;
    _options->has_floor = (D_INTERNAL_TEST_COUNTER_FLOOR != 0);

    return;
}

/*
d_test_tally_options_init
  The knobs, resolved by cfg_test_counter.h.
*/
void
d_test_tally_options_init(
    struct dj_test_tally_options* _options
)
{
    // parameter validation
    if (!_options)
    {
        return;
    }

    _options->limit     = (size_t)D_TEST_TALLY_CAPACITY;
    _options->when_full =
        (enum dj_test_tally_when_full)D_INTERNAL_TEST_TALLY_WHEN_FULL;
    d_test_counter_options_init(&_options->counter);

    return;
}
