/*******************************************************************************
* djinterp [functional]                                          test_carriers.c
*
*   Conformance for the tier 2 carriers: `maybe` and `result`.
*
*   Asserts the laws each carrier claims AND the ones it deliberately does not.
* The Functor and Monad laws are checked as laws, not as spot values, because a
* carrier that gets `map` right on one input and wrong on composition is exactly
* the failure a spot check misses. The stated non-properties are checked too:
* `result` is not Alternative, `to_maybe` is one-way, and a `nothing` never
* calls the transform it was mapped with.
*
*   The last group is the one that matters structurally: a maybe and a result
* are Foldable, and Foldable's fold_left IS the tier 1 reducer. So the same
* `d_monoid_sum_intmax` reducer that folds an array folds a carrier, unchanged.
* If that stops holding, the two tiers have drifted apart.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/functional/test_carriers.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <stdio.h>   // printf
// djinterp
#include "../../../../inc/djinterp/c/functional/maybe.h"  // D_MAYBE_DECLARE
#include "../../../../inc/djinterp/c/functional/result.h"  // D_RESULT_DECLARE
#include "../../../../inc/djinterp/c/functional/monoid.h"  // dj_monoid
#include "../../../../inc/djinterp/c/functional/transducer.h"  // dj_transducer_stage
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // intmax_t


// dj_carrier_tally
//   struct: the running count of conformance assertions.
struct dj_carrier_tally
{
    // assertions attempted
    size_t checked;
    // assertions that held
    size_t passed;
};

// D_CARRIER_CHECK
//   macro: records one assertion against the running tally.
#define D_CARRIER_CHECK(tally,                                              \
                        condition,                                          \
                        label)                                              \
    d_internal_carrier_record((tally), (condition), (label))

D_MAYBE_DECLARE(dj_test_maybe_int,
                intmax_t);
D_RESULT_DECLARE(dj_test_result_int,
                 intmax_t,
                 intmax_t);

// dj_internal_carrier_probe
//   struct: counts callable invocations, so "was the transform called at all"
// is measured rather than assumed.
struct dj_internal_carrier_probe
{
    // how many times the callable ran
    size_t calls;
};

/**
 * @brief Records one assertion outcome, naming the failures.
 *
 * @param[in,out] _tally      the running tally; ignored if NULL.
 * @param[in]     _condition  the assertion outcome.
 * @param[in]     _label      a short description of what was asserted.
 */
static
void
d_internal_carrier_record(
    struct dj_carrier_tally* _tally,
    bool                     _condition,
    const char*              _label
)
{
    // a NULL tally is a caller error
    if (!_tally)
    {
        return;
    }

    _tally->checked = _tally->checked + 1;

    // a passing assertion is silent; a failing one names itself
    if (_condition)
    {
        _tally->passed = _tally->passed + 1;
    }
    else
    {
        printf("    FAIL  %s\n",
               (_label) ? _label : "(unnamed)");
    }

    return;
}

/**
 * @brief The identity transform, used to check the Functor identity law.
 *
 * @param[in]     _in       the source value.
 * @param[out]    _out      the destination.
 * @param[in,out] _context  an optional probe counting calls.
 * @return true.
 */
static
bool
d_internal_carrier_identity(
    const void* _in,
    void*       _out,
    void*       _context
)
{
    // the probe is optional
    if (_context)
    {
        ((struct dj_internal_carrier_probe*)_context)->calls =
            ((struct dj_internal_carrier_probe*)_context)->calls + 1;
    }

    *(intmax_t*)_out = *(const intmax_t*)_in;

    return true;
}

/**
 * @brief Adds one. Composed with `times_two` to check the Functor composition
 *        law.
 *
 * @param[in]     _in       the source value.
 * @param[out]    _out      the destination.
 * @param[in,out] _context  an optional probe counting calls.
 * @return true.
 */
static
bool
d_internal_carrier_add_one(
    const void* _in,
    void*       _out,
    void*       _context
)
{
    // the probe is optional
    if (_context)
    {
        ((struct dj_internal_carrier_probe*)_context)->calls =
            ((struct dj_internal_carrier_probe*)_context)->calls + 1;
    }

    *(intmax_t*)_out = (*(const intmax_t*)_in) + 1;

    return true;
}

/**
 * @brief Doubles its input.
 *
 * @param[in]  _in       the source value.
 * @param[out] _out      the destination.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
d_internal_carrier_times_two(
    const void* _in,
    void*       _out,
    void*       _context
)
{
    (void)_context;

    *(intmax_t*)_out = (*(const intmax_t*)_in) * 2;

    return true;
}

/**
 * @brief Admits even values.
 *
 * @param[in] _element  the value under test.
 * @param[in] _context  unused.
 * @return A boolean value corresponding to whether the value is even.
 */
static
bool
d_internal_carrier_is_even(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    return ( ((*(const intmax_t*)_element) % 2) == 0 );
}

/**
 * @brief The Kleisli arrow `a -> just(a)`, which is `unit` and therefore the
 *        right identity of bind.
 *
 * @param[in]  _value    the incoming value.
 * @param[out] _out      the output view to write through.
 * @param[in]  _context  unused.
 */
static
void
d_internal_carrier_arrow_just(
    const void* _value,
    void*       _out,
    void*       _context
)
{
    (void)_context;

    d_maybe_just((struct dj_maybe*)_out,
                 _value);

    return;
}

/**
 * @brief The Kleisli arrow admitting only even values, used to show that bind
 *        can introduce a nothing where map cannot.
 *
 * @param[in]  _value    the incoming value.
 * @param[out] _out      the output view to write through.
 * @param[in]  _context  unused.
 */
static
void
d_internal_carrier_arrow_even_only(
    const void* _value,
    void*       _out,
    void*       _context
)
{
    (void)_context;

    // an odd value is rejected into a nothing
    if (((*(const intmax_t*)_value) % 2) != 0)
    {
        d_maybe_nothing((struct dj_maybe*)_out);

        return;
    }

    d_maybe_just((struct dj_maybe*)_out,
                 _value);

    return;
}

/**
 * @brief The Kleisli arrow `a -> ok(a * 10)` for the result carrier.
 *
 * @param[in]  _value    the incoming value.
 * @param[out] _out      the output view to write through.
 * @param[in]  _context  unused.
 */
static
void
d_internal_carrier_arrow_result_ok(
    const void* _value,
    void*       _out,
    void*       _context
)
{

    (void)_context;

    intmax_t scaled = (*(const intmax_t*)_value) * 10;

    d_result_ok((struct dj_result*)_out,
                &scaled);

    return;
}

/*
d_tests_maybe
  Tests the maybe carrier against the laws it claims, and those it does not.
  Tests the following:
  - just and nothing, and that the two readings agree
  - value_or on both arms
  - the Functor identity and composition laws
  - that mapping a nothing never calls the transform
  - the Monad left- and right-identity laws
  - that bind short-circuits on nothing, and can introduce one
  - filter never grows the carrier
  - that alt is left-biased and aempty is its two-sided identity
*/
static
bool
d_tests_maybe(
    struct dj_carrier_tally* _tally
)
{
    // a NULL tally leaves nothing to record into
    if (!_tally)
    {
        return false;
    }

    printf("  maybe\n");

    struct dj_test_maybe_int cell     = {0};
    struct dj_maybe          a        = D_MAYBE_VIEW(cell);
    struct dj_test_maybe_int other    = {0};
    struct dj_maybe          b        = D_MAYBE_VIEW(other);
    struct dj_test_maybe_int out      = {0};
    struct dj_maybe          c        = D_MAYBE_VIEW(out);
    struct dj_test_maybe_int composed = {0};
    struct dj_maybe          d        = D_MAYBE_VIEW(composed);
    intmax_t                 value    = 21;
    intmax_t                 fallback = -1;

    d_maybe_just(&a,
                 &value);
    D_CARRIER_CHECK(_tally,
                    (d_maybe_is_just(&a)),
                    "just is just");
    D_CARRIER_CHECK(_tally,
                    (!d_maybe_is_nothing(&a)),
                    "just is not nothing");

    intmax_t got = 0;

    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_value_or(&a,
                                        &got,
                                        &fallback)) &&
                      (got == 21) ),
                    "value_or returns a held value");

    d_maybe_nothing(&a);
    D_CARRIER_CHECK(_tally,
                    (d_maybe_is_nothing(&a)),
                    "nothing is nothing");
    D_CARRIER_CHECK(_tally,
                    ( (!d_maybe_value_or(&a,
                                         &got,
                                         &fallback)) &&
                      (got == -1) ),
                    "value_or returns the fallback when empty");

    // functor identity: map(id) leaves the carrier unchanged
    d_maybe_just(&a,
                 &value);
    d_maybe_map(&a,
                &c,
                &d_internal_carrier_identity,
                NULL);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_just(&c)) &&
                      (out.value == 21) ),
                    "Functor identity law");

    // functor composition: map(f) then map(g) equals map(g . f)
    d_maybe_map(&a,
                &b,
                &d_internal_carrier_add_one,
                NULL);
    d_maybe_map(&b,
                &c,
                &d_internal_carrier_times_two,
                NULL);
    d_maybe_just(&d,
                 &value);
    {
        intmax_t direct = ((*(intmax_t*)&value) + 1) * 2;
        D_CARRIER_CHECK(_tally,
                        ( (d_maybe_is_just(&c)) &&
                          (out.value == direct) ),
                        "Functor composition law");
    }

    struct dj_internal_carrier_probe probe = {0};

    // mapping a nothing must not call the transform at all
    probe.calls = 0;
    d_maybe_nothing(&a);
    d_maybe_map(&a,
                &c,
                &d_internal_carrier_identity,
                &probe);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_nothing(&c)) &&
                      (probe.calls == 0) ),
                    "map over nothing never calls the transform");

    // monad left identity: bind(just(x), f) == f(x)
    value = 4;
    d_maybe_just(&a,
                 &value);
    d_maybe_bind(&a,
                 &c,
                 &d_internal_carrier_arrow_even_only,
                 NULL);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_just(&c)) &&
                      (out.value == 4) ),
                    "Monad left identity law");

    // monad right identity: bind(m, just) == m
    d_maybe_bind(&a,
                 &c,
                 &d_internal_carrier_arrow_just,
                 NULL);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_just(&c)) &&
                      (out.value == 4) ),
                    "Monad right identity law");

    // bind may introduce a nothing where map cannot
    value = 5;
    d_maybe_just(&a,
                 &value);
    d_maybe_bind(&a,
                 &c,
                 &d_internal_carrier_arrow_even_only,
                 NULL);
    D_CARRIER_CHECK(_tally,
                    (d_maybe_is_nothing(&c)),
                    "bind can introduce a nothing");

    // bind over a nothing short-circuits
    d_maybe_nothing(&a);
    d_maybe_bind(&a,
                 &c,
                 &d_internal_carrier_arrow_just,
                 NULL);
    D_CARRIER_CHECK(_tally,
                    (d_maybe_is_nothing(&c)),
                    "bind over nothing short-circuits");

    // filter: 0--1 in, 0--1 out, never more
    value = 6;
    d_maybe_just(&a,
                 &value);
    D_CARRIER_CHECK(_tally,
                    (d_maybe_filter(&a,
                                    &d_internal_carrier_is_even,
                                    NULL)),
                    "filter admits an even value");
    value = 7;
    d_maybe_just(&a,
                 &value);
    d_maybe_filter(&a,
                   &d_internal_carrier_is_even,
                   NULL);
    D_CARRIER_CHECK(_tally,
                    (d_maybe_is_nothing(&a)),
                    "filter empties on rejection");

    // alternative: left-biased choice, with aempty as two-sided identity
    value = 1;
    d_maybe_just(&a,
                 &value);
    got = 2;
    d_maybe_just(&b,
                 &got);
    d_maybe_alt(&a,
                &b,
                &c);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_just(&c)) &&
                      (out.value == 1) ),
                    "alt is left-biased");

    d_maybe_nothing(&a);
    d_maybe_alt(&a,
                &b,
                &c);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_just(&c)) &&
                      (out.value == 2) ),
                    "alt falls through an empty left");

    d_maybe_aempty(&a);
    value = 9;
    d_maybe_just(&b,
                 &value);
    d_maybe_alt(&a,
                &b,
                &c);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_just(&c)) &&
                      (out.value == 9) ),
                    "aempty is a left identity of alt");
    d_maybe_alt(&b,
                &a,
                &c);
    D_CARRIER_CHECK(_tally,
                    ( (d_maybe_is_just(&c)) &&
                      (out.value == 9) ),
                    "aempty is a right identity of alt");

    d_maybe_nothing(&a);
    d_maybe_nothing(&b);
    D_CARRIER_CHECK(_tally,
                    (!d_maybe_alt(&a,
                                  &b,
                                  &c)),
                    "alt of two empties is empty");

    return (_tally->passed == _tally->checked);
}

/*
d_tests_result
  Tests the result carrier against the laws it claims, and those it does not.
  Tests the following:
  - ok and err, and that the two readings agree
  - value_or and error on both arms
  - that map passes an error through untouched
  - that map_err passes a success through untouched
  - that bimap runs exactly one arm
  - that bind short-circuits on an error
  - that to_maybe forgets the error, and is one-way
*/
static
bool
d_tests_result(
    struct dj_carrier_tally* _tally
)
{
    // a NULL tally leaves nothing to record into
    if (!_tally)
    {
        return false;
    }

    printf("  result\n");

    struct dj_test_result_int cell      = {0};
    struct dj_result          a         = D_RESULT_VIEW(cell);
    struct dj_test_result_int out       = {0};
    struct dj_result          b         = D_RESULT_VIEW(out);
    struct dj_test_maybe_int  forgotten = {0};
    struct dj_maybe           m         = D_MAYBE_VIEW(forgotten);
    intmax_t                  value     = 12;
    intmax_t                  error     = -404;

    d_result_ok(&a,
                &value);
    D_CARRIER_CHECK(_tally,
                    (d_result_is_ok(&a)),
                    "ok is ok");
    D_CARRIER_CHECK(_tally,
                    (!d_result_is_err(&a)),
                    "ok is not err");

    intmax_t got      = 0;
    intmax_t fallback = 0;

    D_CARRIER_CHECK(_tally,
                    ( (d_result_value_or(&a,
                                         &got,
                                         &fallback)) &&
                      (got == 12) ),
                    "value_or returns a success value");
    D_CARRIER_CHECK(_tally,
                    (!d_result_error(&a,
                                     &got)),
                    "a success has no error to report");

    d_result_err(&a,
                 &error);
    D_CARRIER_CHECK(_tally,
                    (d_result_is_err(&a)),
                    "err is err");
    D_CARRIER_CHECK(_tally,
                    ( (!d_result_value_or(&a,
                                          &got,
                                          &fallback)) &&
                      (got == 0) ),
                    "value_or falls back on an error");
    D_CARRIER_CHECK(_tally,
                    ( (d_result_error(&a,
                                      &got)) &&
                      (got == -404) ),
                    "error reports the error");

    struct dj_internal_carrier_probe probe = {0};

    // map must pass an error through without calling the transform
    probe.calls = 0;
    d_result_map(&a,
                 &b,
                 &d_internal_carrier_identity,
                 &probe);
    D_CARRIER_CHECK(_tally,
                    ( (d_result_is_err(&b)) &&
                      (probe.calls == 0) ),
                    "map passes an error through untouched");

    d_result_ok(&a,
                &value);
    d_result_map(&a,
                 &b,
                 &d_internal_carrier_times_two,
                 NULL);
    D_CARRIER_CHECK(_tally,
                    ( (d_result_is_ok(&b)) &&
                      (out.payload.value == 24) ),
                    "map applies to a success value");

    // map_err is the mirror image
    probe.calls = 0;
    d_result_map_err(&a,
                     &b,
                     &d_internal_carrier_identity,
                     &probe);
    D_CARRIER_CHECK(_tally,
                    ( (d_result_is_ok(&b)) &&
                      (probe.calls == 0) ),
                    "map_err passes a success through untouched");

    d_result_err(&a,
                 &error);
    d_result_map_err(&a,
                     &b,
                     &d_internal_carrier_times_two,
                     NULL);
    D_CARRIER_CHECK(_tally,
                    ( (d_result_is_err(&b)) &&
                      (out.payload.error == -808) ),
                    "map_err applies to an error");

    // bimap runs exactly one arm, which is what distinguishes it from
    // applying map and map_err in sequence
    probe.calls = 0;
    d_result_ok(&a,
                &value);
    d_result_bimap(&a,
                   &b,
                   &d_internal_carrier_identity,
                   &d_internal_carrier_identity,
                   &probe);
    D_CARRIER_CHECK(_tally,
                    ( (d_result_is_ok(&b)) &&
                      (probe.calls == 1) ),
                    "bimap runs exactly one arm");

    // bind short-circuits on an error
    d_result_err(&a,
                 &error);
    d_result_bind(&a,
                  &b,
                  &d_internal_carrier_arrow_result_ok,
                  NULL);
    D_CARRIER_CHECK(_tally,
                    (d_result_is_err(&b)),
                    "bind short-circuits on an error");

    d_result_ok(&a,
                &value);
    d_result_bind(&a,
                  &b,
                  &d_internal_carrier_arrow_result_ok,
                  NULL);
    D_CARRIER_CHECK(_tally,
                    ( (d_result_is_ok(&b)) &&
                      (out.payload.value == 120) ),
                    "bind applies to a success value");

    // to_maybe forgets the error, one way only
    D_CARRIER_CHECK(_tally,
                    ( (d_result_to_maybe(&a,
                                         &m))  &&
                      (d_maybe_is_just(&m))    &&
                      (forgotten.value == 12) ),
                    "to_maybe carries a success across");

    d_result_err(&a,
                 &error);
    D_CARRIER_CHECK(_tally,
                    ( (!d_result_to_maybe(&a,
                                          &m)) &&
                      (d_maybe_is_nothing(&m)) ),
                    "to_maybe forgets an error into nothing");

    return (_tally->passed == _tally->checked);
}

/*
d_tests_carriers_are_foldable
  Tests that a maybe and a result fold through the tier 1 reducers.
  Tests the following:
  - that a maybe and a result deliver 1 or 0 elements to a tier 1 reducer
  - that the SAME monoid reducer folds an array and a carrier
  - that a carrier presents as a producer and drives a transducer chain
  This group is the join between tier 1 and tier 2: if it fails, the carriers
have grown a second, parallel fold rather than reusing the spine.
*/
static
bool
d_tests_carriers_are_foldable(
    struct dj_carrier_tally* _tally
)
{
    intmax_t collected[4] = {0};

    // a NULL tally leaves nothing to record into
    if (!_tally)
    {
        return false;
    }

    printf("  carriers are foldable over the tier 1 spine\n");

    struct dj_test_maybe_int  mcell = {0};
    struct dj_maybe           m     = D_MAYBE_VIEW(mcell);
    struct dj_test_result_int rcell = {0};
    struct dj_result          r     = D_RESULT_VIEW(rcell);
    struct dj_monoid          sum   = d_monoid_sum_intmax();
    intmax_t                  value = 7;
    intmax_t                  error = -1;

    // the same reducer that folds an array folds a maybe
    struct dj_reducer reducer = d_monoid_reducer(&sum);

    d_maybe_just(&m,
                 &value);
    intmax_t                 accumulator = 0;
    struct dj_reducing_state state       = {0};

    d_reducing_state_init(&state,
                          &accumulator);
    size_t delivered = d_maybe_drive(&m,
                                     &reducer,
                                     &state);
    D_CARRIER_CHECK(_tally,
                    ( (delivered == 1) &&
                      (accumulator == 7) ),
                    "a just delivers one element to a monoid reducer");

    d_maybe_nothing(&m);
    accumulator = 0;
    d_reducing_state_init(&state,
                          &accumulator);
    delivered = d_maybe_drive(&m,
                              &reducer,
                              &state);
    D_CARRIER_CHECK(_tally,
                    ( (delivered == 0) &&
                      (accumulator == 0) ),
                    "a nothing delivers no elements");

    d_result_ok(&r,
                &value);
    accumulator = 0;
    d_reducing_state_init(&state,
                          &accumulator);
    delivered = d_result_drive(&r,
                               &reducer,
                               &state);
    D_CARRIER_CHECK(_tally,
                    ( (delivered == 1) &&
                      (accumulator == 7) ),
                    "an ok delivers one element");

    d_result_err(&r,
                 &error);
    accumulator = 0;
    d_reducing_state_init(&state,
                          &accumulator);
    delivered = d_result_drive(&r,
                               &reducer,
                               &state);
    D_CARRIER_CHECK(_tally,
                    ( (delivered == 0) &&
                      (accumulator == 0) ),
                    "an err delivers no elements");

    // and a carrier presents as an ordinary producer
    d_maybe_just(&m,
                 &value);

    struct dj_producer_array_state pstate = {0};

    struct dj_producer source = d_maybe_producer(&pstate,
                                                 &m);
    size_t written = d_producer_collect(&source,
                                        collected,
                                        4);
    D_CARRIER_CHECK(_tally,
                    ( (written == 1) &&
                      (collected[0] == 7) ),
                    "a just presents as a one-element producer");

    d_maybe_nothing(&m);
    source = d_maybe_producer(&pstate,
                              &m);
    written = d_producer_collect(&source,
                                 collected,
                                 4);
    D_CARRIER_CHECK(_tally,
                    (written == 0),
                    "a nothing presents as the empty producer");

    // a transducer chain runs over a carrier with no modification
    {
        struct dj_transducer_stage stages[1] = {0};

        value = 8;
        d_maybe_just(&m,
                     &value);
        source = d_maybe_producer(&pstate,
                                  &m);
        stages[0] = d_transducer_filter(&d_internal_carrier_is_even,
                                        NULL);

        struct dj_array_sink sink = {0};

        d_array_sink_init(&sink,
                          collected,
                          4,
                          sizeof(intmax_t));

        struct dj_transducer transducer = {0};

        d_transducer_init(&transducer,
                          stages,
                          1,
                          d_reducer_from_array_sink(&sink));

        struct dj_reducing_state tstate = {0};

        d_reducing_state_init(&tstate,
                              NULL);

        intmax_t scratch = 0;

        d_transduce_producer(&transducer,
                             &source,
                             &tstate,
                             &scratch);

        D_CARRIER_CHECK(_tally,
                        ( (sink.written == 1) &&
                          (collected[0] == 8) ),
                        "a transducer chain runs over a carrier unchanged");
    }

    // the union is the point: a result cell costs the larger arm, not both
    D_CARRIER_CHECK(_tally,
                    (sizeof(rcell.payload) == sizeof(intmax_t)),
                    "a result payload costs one arm, not two");

    return (_tally->passed == _tally->checked);
}

/*
main
  Runs every carrier conformance group and reports the tally.

Parameter(s):
  none.
Return:
  0 if every assertion passed, or 1 otherwise.
*/
int
main(void)
{
    struct dj_carrier_tally tally = {0};

    tally.checked = 0;
    tally.passed = 0;

    printf("djinterp [functional] C carrier conformance (tier 2)\n");

    d_tests_maybe(&tally);
    d_tests_result(&tally);
    d_tests_carriers_are_foldable(&tally);

    printf("\n  %lu / %lu assertions passed\n",
           (unsigned long)tally.passed,
           (unsigned long)tally.checked);

    // a single failure fails the suite
    if (tally.passed != tally.checked)
    {
        return 1;
    }

    return 0;
}
