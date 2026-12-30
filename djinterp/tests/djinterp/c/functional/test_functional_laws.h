/*******************************************************************************
* djinterp [functional]                                   test_functional_laws.h
*
* Conformance declarations for the C functional dataflow and algebra modules.
*   One group per formal object. Each group asserts the claims the subframework
* makes AND the claims it deliberately does not make: that `all` over an empty
* source is vacuously true, that a semigroup fold over an empty source fails for
* want of an identity, that `first` admits no identity at all, and that
* floating-point addition is associative only up to rounding. A conformance test
* that only checks the positive claims lets a later change "fix" a stated
* non-property without anything noticing.
*   This is the conformance suite, not the differential suite. The parity law
* compares C against C++ over the same inputs, and the C++ sources for this
* subframework were not supplied, so that comparison cannot be written yet. The
* nearest available substitute is here in two forms: one reducer driven over an
* array and over a producer, and one transducer chain driven the same two ways,
* each required to agree byte for byte.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /tests/djinterp/c/functional/test_functional_laws.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_C_TEST_FUNCTIONAL_LAWS_
#define DJINTERP_C_TEST_FUNCTIONAL_LAWS_ 1

// std
#include <stdio.h>   // printf (the suite's)
#include <string.h>  // memcmp (the suite's)
// djinterp
#include "../../../../inc/djinterp/c/functional/reducer.h"     // bool
#include "../../../../inc/djinterp/c/functional/producer.h"    // bool
#include "../../../../inc/djinterp/c/functional/transducer.h"  // dj_transducer_stage (the suite's)
#include "../../../../inc/djinterp/c/functional/semigroup.h"  // d_mappend (the suite's)
#include "../../../../inc/djinterp/c/functional/monoid.h"      // d_monoid_make
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // intmax_t


// dj_test_tally
//   struct: the running count of conformance assertions and their outcomes.
struct dj_test_tally
{
    size_t checked;     // assertions attempted
    size_t passed;      // assertions that held
};

// dj_test_probe
//   struct: observation state passed as a callable's context.
// `calls` counts invocations, which is how short-circuiting and latching are
// measured rather than assumed; `target` is the operand a comparing predicate
// tests against.
struct dj_test_probe
{
    size_t   calls;     // how many times the callable ran
    intmax_t target;    // the value a comparing predicate tests against
};

// conformance groups
bool
d_tests_semigroup_laws(
    struct dj_test_tally* _tally
);

bool
d_tests_fold_and_quantifiers(
    struct dj_test_tally* _tally
);

bool
d_tests_producer_protocol(
    struct dj_test_tally* _tally
);

bool
d_tests_transducer_composition(
    struct dj_test_tally* _tally
);

bool
d_tests_cost_and_layout(
    struct dj_test_tally* _tally
);


#endif  // DJINTERP_C_TEST_FUNCTIONAL_LAWS_
