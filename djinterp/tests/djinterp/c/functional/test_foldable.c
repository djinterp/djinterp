/*******************************************************************************
* djinterp [functional]                                          test_foldable.c
*
*   Conformance for the tier 3 Foldable and Alternative interfaces over the
* maybe and result carriers: one monoid folds every carrier, a width mismatch
* is refused, and the quantifiers keep short-circuiting. A standalone program.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/functional/test_foldable.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <stdio.h>   // printf
// djinterp
#include "../../../../inc/djinterp/c/functional/foldable.h"  // size_t, bool
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // intmax_t


D_MAYBE_DECLARE(dj_test_maybe_int,
                intmax_t);
D_RESULT_DECLARE(dj_test_result_int,
                 intmax_t,
                 intmax_t);

static size_t dj_internal_ck = 0;
static size_t dj_internal_ok = 0;

/**
 * @brief Records one check: counts it, and names it when it fails.
 *
 * @param[in] _condition  the check's outcome.
 * @param[in] _label      what was checked.
 */
static
void
ck(
    bool        _condition,
    const char* _label
)
{
    dj_internal_ck++;
    if (_condition)
    {
        dj_internal_ok++;
    }
    else
    {
        printf("    FAIL  %s\n",
               _label);
    }

    return;
}

/**
 * @brief A predicate admitting even intmax_t values.
 *
 * @param[in] _element  the value.
 * @param[in] _context  unused.
 * @return true if the value is even.
 */
static
bool
even(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    return (*(const intmax_t*)_element % 2) == 0;
}

/**
 * @brief A predicate admitting intmax_t values above 0.
 *
 * @param[in] _element  the value.
 * @param[in] _context  unused.
 * @return true if the value is positive.
 */
static
bool
pos(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    return *(const intmax_t*)_element > 0;
}

/*
main
  Runs the foldable and alternative conformance checks and reports the tally.

Parameter(s):
  none.
Return:
  0 if every check passed, or 1 otherwise.
*/
int
main(void)
{
    intmax_t arr[4] = { 1, 2, 3, 4 };

    printf("djinterp [functional] foldable/alternative conformance (tier 3)\n");

    struct dj_foldable      fa  = d_foldable_array(sizeof(intmax_t));
    struct dj_foldable      fm  = d_foldable_maybe(sizeof(intmax_t));
    struct dj_foldable      fr  = d_foldable_result(sizeof(intmax_t));
    struct dj_foldable      fp  = d_foldable_producer(sizeof(intmax_t));
    struct dj_monoid        sum = d_monoid_sum_intmax();
    struct dj_array_carrier ac  = {0};

    ac.elements = arr;
    ac.count = 4;
    ac.element_size = sizeof(intmax_t);

    struct dj_test_maybe_int  mc = {0};
    struct dj_maybe           m  = D_MAYBE_VIEW(mc);
    struct dj_test_result_int rc = {0};
    struct dj_result          r  = D_RESULT_VIEW(rc);
    intmax_t                  v  = 10;
    d_maybe_just(&m,
                 &v);
    d_result_ok(&r,
                &v);

    struct dj_producer_array_state ps = {0};

    struct dj_producer prod = d_producer_from_array(&ps,
                                                    arr,
                                                    4,
                                                    sizeof(intmax_t));

    struct dj_producer_carrier pc = {0};

    pc.producer = &prod;

    intmax_t scratch = 0;

    pc.scratch = &scratch;

    // length, through four different carriers, one implementation
    ck(d_foldable_length(&fa,
                         &ac) == 4,
       "length over an array");
    ck(d_foldable_length(&fm,
                         &m) == 1,
       "length over a just");
    ck(d_foldable_length(&fr,
                         &r) == 1,
       "length over an ok");
    ck(d_foldable_length(&fp,
                         &pc) == 4,
       "length over a producer");

    d_maybe_nothing(&m);
    ck(d_foldable_length(&fm,
                         &m) == 0,
       "length over a nothing");
    ck(d_foldable_is_empty(&fm,
                           &m),
       "is_empty over a nothing");
    ck(!d_foldable_is_empty(&fa,
                            &ac),
       "is_empty over a non-empty array");
    // the latch is the point: is_empty must consume ONE element, not all of
    // them, or an unbounded carrier could never be asked
    {
        intmax_t rest[8] = {0};
        prod = d_producer_from_array(&ps,
                                     arr,
                                     4,
                                     sizeof(intmax_t));
        d_foldable_is_empty(&fp,
                            &pc);
        size_t left = d_producer_collect(&prod,
                                         rest,
                                         8);
        ck(left == 3,
           "is_empty latches after one element");
    }

    intmax_t out = 0;

    // the payoff: one monoid folds every carrier, neither knowing the other
    ck(( (d_foldable_mconcat(&fa,
                             &ac,
                             &sum,
                             &out)) &&
         (out == 10) ),
       "mconcat over an array");
    v = 10;
    d_maybe_just(&m,
                 &v);
    ck(( (d_foldable_mconcat(&fm,
                             &m,
                             &sum,
                             &out)) &&
         (out == 10) ),
       "mconcat over a just");
    d_maybe_nothing(&m);
    ck(( (d_foldable_mconcat(&fm,
                             &m,
                             &sum,
                             &out)) &&
         (out == 0) ),
       "mconcat over a nothing is mempty");
    ck(( (d_foldable_mconcat(&fr,
                             &r,
                             &sum,
                             &out)) &&
         (out == 10) ),
       "mconcat over an ok");
    v = -1;
    d_result_err(&r,
                 &v);
    ck(( (d_foldable_mconcat(&fr,
                             &r,
                             &sum,
                             &out)) &&
         (out == 0) ),
       "mconcat over an err is mempty");
    prod = d_producer_from_array(&ps,
                                 arr,
                                 4,
                                 sizeof(intmax_t));
    ck(( (d_foldable_mconcat(&fp,
                             &pc,
                             &sum,
                             &out)) &&
         (out == 10) ),
       "mconcat over a producer");

    // a width mismatch between carrier and monoid must be refused
    {
        struct dj_foldable narrow = d_foldable_array(1);
        ck(!d_foldable_mconcat(&narrow,
                               &ac,
                               &sum,
                               &out),
           "mconcat refuses a width mismatch");
    }

    // quantifiers, short-circuit intact, over any carrier
    ck(d_foldable_any(&fa,
                      &ac,
                      even,
                      NULL),
       "any over an array");
    ck(!d_foldable_all(&fa,
                       &ac,
                       even,
                       NULL),
       "all over an array");
    ck(d_foldable_all(&fa,
                      &ac,
                      pos,
                      NULL),
       "all holds over an array");
    d_maybe_nothing(&m);
    ck(d_foldable_all(&fm,
                      &m,
                      even,
                      NULL),
       "all over an empty carrier is vacuous");
    ck(!d_foldable_any(&fm,
                       &m,
                       even,
                       NULL),
       "any over an empty carrier is false");

    // alternative through a dictionary
    struct dj_alternative    alt = d_alternative_maybe();
    struct dj_test_maybe_int mc2 = {0};
    struct dj_maybe          m2  = D_MAYBE_VIEW(mc2);
    struct dj_test_maybe_int mco = {0};
    struct dj_maybe          mo  = D_MAYBE_VIEW(mco);
    v = 1;
    d_maybe_just(&m,
                 &v);
    v = 2;
    d_maybe_just(&m2,
                 &v);
    ck(( (d_alternative_alt(&alt,
                            &m,
                            &m2,
                            &mo)) &&
         (mco.value == 1) ),
       "alt is left-biased");
    d_maybe_nothing(&m);
    ck(( (d_alternative_alt(&alt,
                            &m,
                            &m2,
                            &mo)) &&
         (mco.value == 2) ),
       "alt falls through");
    ck(( (d_alternative_aempty(&alt,
                               &mo)) &&
         (d_maybe_is_nothing(&mo)) ),
       "aempty is empty");
    v = 5;
    d_maybe_just(&m2,
                 &v);
    d_alternative_aempty(&alt,
                         &m);
    ck(( (d_alternative_alt(&alt,
                            &m,
                            &m2,
                            &mo)) &&
         (mco.value == 5) ),
       "aempty is a left identity");
    ck(( (d_alternative_alt(&alt,
                            &m2,
                            &m,
                            &mo)) &&
         (mco.value == 5) ),
       "aempty is a right identity");

    printf("\n  %lu / %lu assertions passed\n",
           (unsigned long)dj_internal_ok,
           (unsigned long)dj_internal_ck);

    return (dj_internal_ok == dj_internal_ck) ? 0 : 1;
}
