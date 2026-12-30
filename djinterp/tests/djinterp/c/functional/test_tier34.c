/*******************************************************************************
* djinterp [functional]                                            test_tier34.c
*
*   Conformance for the tier 3 and 4 dictionaries: the Functor, Applicative and
* Monad laws through maybe and result, and the free and cofree structures. A
* standalone program.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/functional/test_tier34.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <stdio.h>   // printf
// djinterp
#include "../../../../inc/djinterp/c/functional/functor.h"  // bool, dj_functor
#include "../../../../inc/djinterp/c/functional/free.h"     // bool, dj_free
#include "../../../../inc/djinterp/c/functional/monoid.h"   // dj_monoid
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
 * @brief The identity transformer on intmax_t values.
 *
 * @param[in]  _i        the value.
 * @param[out] _out      receives it.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
idt(
    const void* _i,
    void*       _out,
    void*       _context
)
{
    (void)_context;
    *(intmax_t*)_out = *(const intmax_t*)_i;

    return true;
}

/**
 * @brief A transformer adding 1 to an intmax_t.
 *
 * @param[in]  _i        the value.
 * @param[out] _out      receives the sum.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
inc(
    const void* _i,
    void*       _out,
    void*       _context
)
{
    (void)_context;
    *(intmax_t*)_out = *(const intmax_t*)_i + 1;

    return true;
}

/**
 * @brief A transformer doubling an intmax_t.
 *
 * @param[in]  _i        the value.
 * @param[out] _out      receives the double.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
dbl(
    const void* _i,
    void*       _out,
    void*       _context
)
{
    (void)_context;
    *(intmax_t*)_out = *(const intmax_t*)_i * 2;

    return true;
}

/**
 * @brief A transformer copying an even intmax_t, that fails on an odd one.
 *
 * @param[in]  _i        the value.
 * @param[out] _out      receives it, when it is even.
 * @param[in]  _context  unused.
 * @return true if the value is even, false otherwise.
 */
static
bool
evenonly(
    const void* _i,
    void*       _out,
    void*       _context
)
{
    (void)_context;
    if (*(const intmax_t*)_i % 2)
    {
        return false;
    }

    *(intmax_t*)_out = *(const intmax_t*)_i;

    return true;
}

/**
 * @brief A zipper adding two intmax_t values.
 *
 * @param[in]  _a        the first value.
 * @param[in]  _b        the second value.
 * @param[out] _out      receives the sum.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
addz(
    const void* _a,
    const void* _b,
    void*       _out,
    void*       _context
)
{
    (void)_context;
    *(intmax_t*)_out = *(const intmax_t*)_a + *(const intmax_t*)_b;

    return true;
}

/**
 * @brief The Kleisli arrow a -> just(a + 1) for the maybe carrier.
 *
 * @param[in]  _value    the value, an intmax_t.
 * @param[out] _oc       the output maybe written through.
 * @param[in]  _context  unused.
 */
static
void
k_inc(
    const void* _value,
    void*       _oc,
    void*       _context
)
{
    (void)_context;
    intmax_t n = *(const intmax_t*)_value + 1;
    d_maybe_just((struct dj_maybe*)_oc,
                 &n);

    return;
}

/**
 * @brief The Kleisli arrow a -> just(a): unit, for the maybe carrier.
 *
 * @param[in]  _value    the value, an intmax_t.
 * @param[out] _oc       the output maybe written through.
 * @param[in]  _context  unused.
 */
static
void
k_unit(
    const void* _value,
    void*       _oc,
    void*       _context
)
{
    (void)_context;
    d_maybe_just((struct dj_maybe*)_oc,
                 _value);

    return;
}

/**
 * @brief The Kleisli arrow a -> ok(a * 3) for the result carrier.
 *
 * @param[in]  _value    the value, an intmax_t.
 * @param[out] _oc       the output result written through.
 * @param[in]  _context  unused.
 */
static
void
k_res(
    const void* _value,
    void*       _oc,
    void*       _context
)
{
    (void)_context;
    intmax_t n = *(const intmax_t*)_value * 3;
    d_result_ok((struct dj_result*)_oc,
                &n);

    return;
}

/**
 * @brief The catamorphism's hole arm: a hole folds to its value.
 *
 * @param[in]  _value    the hole's value, an intmax_t.
 * @param[out] _out      receives it.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
oh(
    const void* _value,
    void*       _out,
    void*       _context
)
{
    (void)_context;
    *(intmax_t*)_out = *(const intmax_t*)_value;

    return true;
}

/**
 * @brief The catamorphism's node arm: a node folds to the sum of its children's
 *        results.
 *
 * @param[in]  _label    the node's label; unused.
 * @param[in]  _cr       the children's results, intmax_t values.
 * @param[in]  _n        the number of children.
 * @param[in]  _rs       the size of a result; unused.
 * @param[out] _out      receives the sum.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
on(
    const void* _label,
    const void* _cr,
    size_t      _n,
    size_t      _rs,
    void*       _out,
    void*       _context
)
{
    (void)_label;
    (void)_context;
    (void)_rs;
    intmax_t t = 0;
    for (size_t i = 0; i < _n; i++)
    {
        t += ((const intmax_t*)_cr)[i];
    }
    *(intmax_t*)_out = t;

    return true;
}

/**
 * @brief A graft that replaces a hole with a node over the two children
 *        _context holds.
 *
 * @param[in]     _value    the hole's value; unused.
 * @param[in,out] _ar       the arena the node is made in.
 * @param[in]     _context  the children: an array whose first slot is their
 *                          first.
 * @return the new node, or NULL if the arena is full.
 */
static
struct dj_free*
graft_pair(
    const void*           _value,
    struct dj_free_arena* _ar,
    void*                 _context
)
{
    struct dj_free** slots = (struct dj_free**)_context;
    struct dj_free*  kids  = slots[0];
    (void)_value;

    return d_free_node(_ar,
                       NULL,
                       kids,
                       2);
}

/*
main
  Runs the tier 3 and 4 conformance checks and reports the tally.

Parameter(s):
  none.
Return:
  0 if every check passed, or 1 otherwise.
*/
int
main(void)
{
    printf("djinterp [functional] tier 3/4 conformance\n");

    struct dj_test_maybe_int  ca  = {0};
    struct dj_maybe           ma  = D_MAYBE_VIEW(ca);
    struct dj_test_maybe_int  cb  = {0};
    struct dj_maybe           mb  = D_MAYBE_VIEW(cb);
    struct dj_test_maybe_int  co  = {0};
    struct dj_maybe           mo  = D_MAYBE_VIEW(co);
    struct dj_test_result_int ra  = {0};
    struct dj_result          rra = D_RESULT_VIEW(ra);
    struct dj_test_result_int rb  = {0};
    struct dj_result          rrb = D_RESULT_VIEW(rb);
    struct dj_test_result_int ro  = {0};
    struct dj_result          rro = D_RESULT_VIEW(ro);
    struct dj_functor         fm  = d_functor_maybe();
    struct dj_functor         fr  = d_functor_result();
    struct dj_applicative     am  = d_applicative_maybe();
    struct dj_applicative     ar_ = d_applicative_result();
    struct dj_monad           mm  = d_monad_maybe();
    struct dj_monad           mr  = d_monad_result();
    // functor laws through the dictionary
    intmax_t v = 5;
    d_maybe_just(&ma,
                 &v);
    d_functor_map(&fm,
                  &ma,
                  &mo,
                  idt,
                  NULL);
    ck(co.value == 5,
       "Functor identity (maybe)");
    d_functor_map(&fm,
                  &ma,
                  &mb,
                  inc,
                  NULL);
    d_functor_map(&fm,
                  &mb,
                  &mo,
                  dbl,
                  NULL);
    ck(co.value == 12,
       "Functor composition (maybe)");
    d_maybe_nothing(&ma);
    d_functor_map(&fm,
                  &ma,
                  &mo,
                  inc,
                  NULL);
    ck(d_maybe_is_nothing(&mo),
       "Functor preserves absence");
    d_result_ok(&rra,
                &v);
    d_functor_map(&fr,
                  &rra,
                  &rro,
                  dbl,
                  NULL);
    ck(ro.payload.value == 10,
       "Functor over result");
    intmax_t w = -9;
    d_result_err(&rra,
                 &w);
    d_functor_map(&fr,
                  &rra,
                  &rro,
                  dbl,
                  NULL);
    ck(d_result_is_err(&rro),
       "Functor passes an error through");
    // applicative
    v = 3;
    d_maybe_just(&ma,
                 &v);
    w = 4;
    d_maybe_just(&mb,
                 &w);
    ck(( (d_applicative_map2(&am,
                             &ma,
                             &mb,
                             &mo,
                             addz,
                             NULL)) &&
         (co.value == 7) ),
       "map2 combines");
    d_maybe_nothing(&mb);
    ck(( (!d_applicative_map2(&am,
                              &ma,
                              &mb,
                              &mo,
                              addz,
                              NULL)) &&
         (d_maybe_is_nothing(&mo)) ),
       "map2 propagates absence");
    v = 1;
    d_applicative_pure(&am,
                       &mo,
                       &v);
    ck(( (co.value == 1) &&
         (d_maybe_is_just(&mo)) ),
       "pure embeds");
    v = 2;
    d_result_ok(&rra,
                &v);
    w = 5;
    d_result_ok(&rrb,
                &w);
    ck(( (d_applicative_map2(&ar_,
                             &rra,
                             &rrb,
                             &rro,
                             addz,
                             NULL)) &&
         (ro.payload.value == 7) ),
       "map2 over result");
    w = -1;
    d_result_err(&rrb,
                 &w);
    ck(( (!d_applicative_map2(&ar_,
                              &rra,
                              &rrb,
                              &rro,
                              addz,
                              NULL)) &&
         (d_result_is_err(&rro)) ),
       "map2 takes the first error");
    // both arms failing: the FIRST error must win, not merely some error
    {
        intmax_t e1 = -11;
        intmax_t e2 = -22;
        d_result_err(&rra,
                     &e1);
        d_result_err(&rrb,
                     &e2);
        d_applicative_map2(&ar_,
                           &rra,
                           &rrb,
                           &rro,
                           addz,
                           NULL);

        intmax_t got = 0;

        ck(( (d_result_error(&rro,
                             &got)) &&
             (got == -11) ),
           "map2 error selection is left-biased");
        d_applicative_map2(&ar_,
                           &rrb,
                           &rra,
                           &rro,
                           addz,
                           NULL);
        ck(( (d_result_error(&rro,
                             &got)) &&
             (got == -22) ),
           "map2 error selection follows the order");
    }
    // monad laws
    v = 7;
    d_monad_unit(&mm,
                 &ma,
                 &v);
    ck(( (d_maybe_is_just(&ma)) &&
         (ca.value == 7) ),
       "unit embeds");
    d_monad_bind(&mm,
                 &ma,
                 &mo,
                 k_inc,
                 NULL);
    ck(co.value == 8,
       "Monad left identity");
    d_monad_bind(&mm,
                 &ma,
                 &mo,
                 k_unit,
                 NULL);
    ck(co.value == 7,
       "Monad right identity");
    d_maybe_nothing(&ma);
    d_monad_bind(&mm,
                 &ma,
                 &mo,
                 k_inc,
                 NULL);
    ck(d_maybe_is_nothing(&mo),
       "bind short-circuits on absence");
    v = 4;
    d_result_ok(&rra,
                &v);
    d_monad_bind(&mr,
                 &rra,
                 &rro,
                 k_res,
                 NULL);
    ck(ro.payload.value == 12,
       "bind over result");
    w = -2;
    d_result_err(&rra,
                 &w);
    d_monad_bind(&mr,
                 &rra,
                 &rro,
                 k_res,
                 NULL);
    ck(d_result_is_err(&rro),
       "bind short-circuits on error");
    // free
    {
        struct dj_free           nodes[64] = {0};
        struct dj_free           kids[4]   = {0};
        intmax_t                 vals[16]  = {0};
        intmax_t                 scr[16]   = {0};
        intmax_t                 hv[4]     = { 1, 2, 3, 4 };
        intmax_t                 out       = 0;
        struct dj_reducer        red       = {0};
        struct dj_reducing_state st        = {0};
        struct dj_monoid         sum       = {0};
        struct dj_free_arena     ar2       = {0};

        d_free_arena_init(&ar2,
                          nodes,
                          64);
        kids[0] = *d_free_hole(&ar2,
                               &hv[0]);
        kids[1] = *d_free_hole(&ar2,
                               &hv[1]);
        kids[2] = *d_free_hole(&ar2,
                               &hv[2]);
        struct dj_free* t = d_free_node(&ar2,
                                        NULL,
                                        kids,
                                        3);
        ck(d_free_size(t) == 4,
           "free size counts nodes and holes");
        ck(d_free_depth(t) == 2,
           "free depth");
        ck(d_free_hole_count(t) == 3,
           "free hole count");
        ck(( (!d_free_is_hole(t)) &&
             (d_free_is_hole(&kids[0])) ),
           "hole and node discriminate");
        ck(( (d_free_fold(t,
                          oh,
                          on,
                          NULL,
                          &out,
                          sizeof(intmax_t),
                          scr,
                          sizeof(scr))) &&
             (out == 6) ),
           "catamorphism sums the holes");
        // foldable: the tier 1 reducer folds a free tree
        sum = d_monoid_sum_intmax();
        red = d_monoid_reducer(&sum);
        out = 0;
        d_reducing_state_init(&st,
                              &out);
        ck(( (d_free_drive_holes(t,
                                 &red,
                                 &st,
                                 sizeof(intmax_t)) == 3) &&
             (out == 6) ),
           "a monoid reducer folds a free tree");
        // functor over the hole type
        d_free_arena_init(&ar2,
                          nodes,
                          64);

        struct dj_value_arena va = {0};

        d_value_arena_init(&va,
                           vals,
                           sizeof(intmax_t),
                           16);
        kids[0] = *d_free_hole(&ar2,
                               &hv[0]);
        kids[1] = *d_free_hole(&ar2,
                               &hv[1]);
        t = d_free_node(&ar2,
                        NULL,
                        kids,
                        2);
        struct dj_free* m2 = d_free_map(t,
                                        &ar2,
                                        dbl,
                                        NULL,
                                        &va);
        ck(m2 != NULL,
           "free map rebuilds");
        out = 0;
        d_reducing_state_init(&st,
                              &out);
        d_free_drive_holes(m2,
                           &red,
                           &st,
                           sizeof(intmax_t));
        ck(out == 6,
           "free map doubled every hole");
        ck(d_free_size(m2) == 3,
           "free map preserves the shape");
        // monad: substitution at the holes
        {
            struct dj_free  sub[2]   = {0};
            struct dj_free* slots[1] = {0};
            sub[0] = *d_free_hole(&ar2,
                                  &hv[0]);
            sub[1] = *d_free_hole(&ar2,
                                  &hv[1]);
            slots[0] = sub;
            struct dj_free* b2 = d_free_bind(t,
                                             &ar2,
                                             graft_pair,
                                             slots);
            ck(( (b2 != NULL) &&
                 (d_free_hole_count(b2) == 4) ),
               "bind substitutes a subtree per hole");
        }
        // traverse: the narrow slice
        d_free_arena_init(&ar2,
                          nodes,
                          64);
        d_value_arena_init(&va,
                           vals,
                           sizeof(intmax_t),
                           16);
        {
            intmax_t       ev[2] = { 2, 4 };
            struct dj_free k2[2] = {0};
            k2[0] = *d_free_hole(&ar2,
                                 &ev[0]);
            k2[1] = *d_free_hole(&ar2,
                                 &ev[1]);
            struct dj_free* tt = d_free_node(&ar2,
                                             NULL,
                                             k2,
                                             2);

            struct dj_free* res = NULL;

            ck(( (d_free_traverse(tt,
                                  evenonly,
                                  NULL,
                                  &ar2,
                                  &va,
                                  &res)) &&
                 (res != NULL) ),
               "traverse succeeds when every visit does");
            d_free_arena_init(&ar2,
                              nodes,
                              64);
            d_value_arena_init(&va,
                               vals,
                               sizeof(intmax_t),
                               16);
            k2[0] = *d_free_hole(&ar2,
                                 &hv[0]);
            k2[1] = *d_free_hole(&ar2,
                                 &ev[0]);
            tt = d_free_node(&ar2,
                             NULL,
                             k2,
                             2);
            ck(!d_free_traverse(tt,
                                evenonly,
                                NULL,
                                &ar2,
                                &va,
                                &res),
               "traverse fails if any visit does");
        }
        // scratch too small must be refused, not overrun
        d_free_arena_init(&ar2,
                          nodes,
                          64);
        kids[0] = *d_free_hole(&ar2,
                               &hv[0]);
        kids[1] = *d_free_hole(&ar2,
                               &hv[1]);
        kids[2] = *d_free_hole(&ar2,
                               &hv[2]);
        kids[3] = *d_free_hole(&ar2,
                               &hv[3]);
        t = d_free_node(&ar2,
                        NULL,
                        kids,
                        4);
        ck(!d_free_fold(t,
                        oh,
                        on,
                        NULL,
                        &out,
                        sizeof(intmax_t),
                        scr,
                        sizeof(intmax_t) * 2),
           "fold refuses a scratch that is too small");
        // a two-level tree: 3 inner nodes of 3 holes each. Unwinding the
        // scratch needs 6 slots concurrently; never unwinding would need 12. A
        // scratch of 8 distinguishes the two, which a shallow tree cannot.
        {
            struct dj_free deep[32] = {0};
            struct dj_free inner[3] = {0};
            struct dj_free leaf[9]  = {0};
            intmax_t       dv[9]    = {0};
            intmax_t       sc8[8]   = {0};
            for (size_t i = 0; i < 9; i++)
            {
                dv[i] = (intmax_t)(i + 1);
            }

            struct dj_free_arena da = {0};

            d_free_arena_init(&da,
                              deep,
                              32);
            for (size_t i = 0; i < 9; i++)
            {
                leaf[i] = *d_free_hole(&da,
                                       &dv[i]);
            }
            for (size_t i = 0; i < 3; i++)
            {
                inner[i] = *d_free_node(&da,
                                        NULL,
                                        &leaf[i * 3],
                                        3);
            }
            t = d_free_node(&da,
                            NULL,
                            inner,
                            3);
            ck(d_free_hole_count(t) == 9,
               "deep tree has nine holes");

            intmax_t dout = 0;

            ck(( (d_free_fold(t,
                              oh,
                              on,
                              NULL,
                              &dout,
                              sizeof(intmax_t),
                              sc8,
                              sizeof(sc8))) &&
                 (dout == 45) ),
               "fold unwinds the scratch between siblings");
        }
    }
    // cofree
    {
        struct dj_cofree         cn[8]  = {0};
        struct dj_cofree         ck2[2] = {0};
        intmax_t                 an[3]  = { 10, 20, 30 };
        intmax_t                 out    = 0;
        struct dj_reducer        red    = {0};
        struct dj_reducing_state st     = {0};
        struct dj_monoid         sum    = d_monoid_sum_intmax();
        struct dj_cofree_arena   ca2    = {0};

        d_cofree_arena_init(&ca2,
                            cn,
                            8);
        ck2[0] = *d_cofree_node(&ca2,
                                &an[1],
                                NULL,
                                NULL,
                                0);
        ck2[1] = *d_cofree_node(&ca2,
                                &an[2],
                                NULL,
                                NULL,
                                0);
        struct dj_cofree* c = d_cofree_node(&ca2,
                                            &an[0],
                                            NULL,
                                            ck2,
                                            2);
        ck(*(const intmax_t*)d_cofree_extract(c) == 10,
           "extract is total at the root");
        ck(d_cofree_size(c) == 3,
           "cofree size");
        ck(d_cofree_depth(c) == 2,
           "cofree depth");
        red = d_monoid_reducer(&sum);
        out = 0;
        d_reducing_state_init(&st,
                              &out);
        ck(( (d_cofree_drive(c,
                             &red,
                             &st,
                             sizeof(intmax_t)) == 3) &&
             (out == 60) ),
           "a monoid reducer folds a cofree tree");
    }
    printf("\n  %lu / %lu assertions passed\n",
           (unsigned long)dj_internal_ok,
           (unsigned long)dj_internal_ck);

    return (dj_internal_ok == dj_internal_ck) ? 0 : 1;
}
