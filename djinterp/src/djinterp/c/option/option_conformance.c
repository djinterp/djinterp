/*******************************************************************************
* djinterp [option]                                         option_conformance.c
*
*   The conformance suite for body-options.tex. Goal 1: "Every formal relation
* and operator ships with tests that transcribe the .tex's own claims -
* including its stated non-properties."
*
*   Two tests here exist for that second clause and are the reason the file is
* worth reading:
*
*     C05  agreement is not transitive
*     C13  (+) is not commutative
*
*   Both would still pass if someone "simplified" the relation they guard -
* which is exactly why they assert the failure rather than the success. A suite
* that only tested the positive properties would go green on a tolerance
* silently promoted to an equivalence, and that promotion is a real temptation:
* an equivalence can deduplicate, and a tolerance cannot.
*
*
* path:      /src/djinterp/c/option/option_conformance.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.08
*******************************************************************************/

// std
#include <stdio.h>   // printf
#include <string.h>  // memset
// djinterp
#include "../../../../inc/djinterp/c/option/option_override_common.h"  // merges


//==============================================================================
// 1.  THE CHECK
//==============================================================================

// g_pass, g_fail
//   the counts of claims that held and claims that did not.
static int g_pass = 0;
static int g_fail = 0;

/**
 * @brief Records one claim's verdict, and prints it.
 *
 * @param[in] _id     the claim's number in body-options.tex's table.
 * @param[in] _claim  the claim, as the table states it.
 * @param[in] _held   whether it held.
 */
static
void
check(
    const char* _id,
    const char* _claim,
    bool        _held
)
{
    // a verdict line either way; the counts tell the run's outcome
    if (_held)
    {
        ++g_pass;
        printf("  pass  %-5s %s\n",
               _id,
               _claim);
    }
    else
    {
        ++g_fail;
        printf("  FAIL  %-5s %s\n",
               _id,
               _claim);
    }

    return;
}


//==============================================================================
// 2.  FIXTURES
//==============================================================================

// dj_internal_option_key
//   enum: the keys the fixtures use, of one key type.
enum dj_internal_option_key
{
    KEY_FOO = 1,
    KEY_BAR = 2,
    KEY_BAZ = 3
};

// D_INTERNAL_OPTION_CONFORMANCE_CELLS
//   constant: a fixture's room, in cells.
#define D_INTERNAL_OPTION_CONFORMANCE_CELLS  8

// D_INTERNAL_OPTION_CONFORMANCE_BYTES
//   constant: a fixture's room, in value bytes.
#define D_INTERNAL_OPTION_CONFORMANCE_BYTES  128

// dj_internal_option_fixture
//   struct: a small set of int32 values and its storage.
struct dj_internal_option_fixture
{
    uint64_t             block[D_INTERNAL_OPTION_CONFORMANCE_BYTES / 8];
    struct dj_option     cells[D_INTERNAL_OPTION_CONFORMANCE_CELLS];
    struct dj_option_set set;
};

/**
 * @brief Makes a fixture's set, empty, over its own storage.
 *
 * @param[out] _f  the fixture.
 */
static
void
fx_init(
    struct dj_internal_option_fixture* _f
)
{
    memset(_f,
           0,
           sizeof(*_f));
    _f->set = d_option_set_view(_f->cells,
                                (unsigned char*)_f->block,
                                D_INTERNAL_OPTION_CONFORMANCE_CELLS,
                                D_INTERNAL_OPTION_CONFORMANCE_BYTES);

    return;
}

/**
 * @brief Adds an int32 under a key, and gives it a value.
 *
 * @param[in,out] _f      the fixture.
 * @param[in]     _key    the key.
 * @param[in]     _value  the value.
 */
static
void
fx_put(
    struct dj_internal_option_fixture* _f,
    uint64_t                           _key,
    int32_t                            _value
)
{
    (void)d_option_set_add(&_f->set,
                           _key,
                           (dj_type_info16)7,
                           (dj_type_info16)9,
                           (uint32_t)sizeof(int32_t),
                           4u);
    (void)d_option_set_set(&_f->set,
                           _key,
                           &_value,
                           sizeof(int32_t));

    return;
}

/**
 * @brief The counterexample body-options.tex's table describes: O1 = {
 *        (foo,1) }, O2 = { (bar,2) }, O3 = { (foo,99) }.
 *
 * @param[out] _o1  O1.
 * @param[out] _o2  O2.
 * @param[out] _o3  O3.
 */
static
void
fx_counterexample(
    struct dj_internal_option_fixture* _o1,
    struct dj_internal_option_fixture* _o2,
    struct dj_internal_option_fixture* _o3
)
{
    fx_init(_o1);
    fx_put(_o1,
           KEY_FOO,
           1);
    fx_init(_o2);
    fx_put(_o2,
           KEY_BAR,
           2);
    fx_init(_o3);
    fx_put(_o3,
           KEY_FOO,
           99);

    return;
}

/**
 * @brief Whether two sets are equal: the same keys, each the same option.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return whether they are equal, values compared by their bytes.
 */
static
bool
same(
    const struct dj_option_set* _a,
    const struct dj_option_set* _b
)
{
    return d_option_set_equal(_a,
                              _b,
                              NULL,
                              NULL,
                              NULL);
}


//==============================================================================
// 3.  DEFINITIONS
//==============================================================================

/**
 * @brief The definitions: keys are unique, and identity is key and value.
 */
static
void
d_internal_option_conformance_definitions(void)
{
    struct dj_internal_option_fixture a = { 0 };
    struct dj_internal_option_fixture b = { 0 };

    printf("Definitions\n");

    fx_init(&a);
    fx_put(&a,
           KEY_FOO,
           1);
    {
        struct dj_option_result dup =
            d_option_set_add(&a.set,
                             KEY_FOO,
                             (dj_type_info16)7,
                             (dj_type_info16)9,
                             4u,
                             4u);
        check(
            "C01",
            "k(.) is injective - duplicate yields KEY_DUPLICATE",
            ( (!dup.is_ok) &&
              (dup.payload.error == (int32_t)D_OPTION_STATUS_KEY_DUPLICATE) ));
    }

    check("C02",
          "the set's own invariant predicate holds",
          d_option_set_is_valid(&a.set));

    // identity is key AND value - the relation DKvPair::operator== gets wrong
    fx_init(&b);
    fx_put(&b,
           KEY_FOO,
           99);
    check("C03",
          "identity is key AND value: same key, different value "
          "is NOT identical",
          !d_option_eq(&a.set.options[0],
                       a.set.values,
                       &b.set.options[0],
                       b.set.values,
                       NULL,
                       NULL,
                       NULL));
    check("C04",
          "the key-only relation still reports them equal "
          "(the two relations are distinct)",
          d_option_key_eq(&a.set.options[0],
                          &b.set.options[0]));

    return;
}


//==============================================================================
// 4.  COMPARING OPTION SETS
//==============================================================================

/**
 * @brief Comparing sets: agreement, its non-transitivity, and conflict.
 */
static
void
d_internal_option_conformance_comparing(void)
{
    struct dj_internal_option_fixture o1 = { 0 };
    struct dj_internal_option_fixture o2 = { 0 };
    struct dj_internal_option_fixture o3 = { 0 };

    printf("\nComparing option sets\n");

    // the counterexample the .tex's table describes, built exactly:
    //     O1 = { (foo,1) }   O2 = { (bar,2) }   O3 = { (foo,99) }
    fx_counterexample(&o1,
                      &o2,
                      &o3);

    check("C05a",
          "agreement is reflexive",
          d_option_set_agrees(&o1.set,
                              &o1.set,
                              NULL,
                              NULL,
                              NULL));
    check("C05b",
          "agreement is symmetric",
          d_option_set_agrees(&o1.set,
                              &o2.set,
                              NULL,
                              NULL,
                              NULL) ==
          d_option_set_agrees(&o2.set,
                              &o1.set,
                              NULL,
                              NULL,
                              NULL));
    check("C05c",
          "disjoint key sets agree VACUOUSLY",
          d_option_set_agrees(&o1.set,
                              &o2.set,
                              NULL,
                              NULL,
                              NULL));

    //   the stated non-property. O1~O2 and O2~O3 but not O1~O3.
    check("C05",
          "*** agreement is NOT transitive ***",
          ( (d_option_set_agrees(&o1.set,
                                 &o2.set,
                                 NULL,
                                 NULL,
                                 NULL)) &&
            (d_option_set_agrees(&o2.set,
                                 &o3.set,
                                 NULL,
                                 NULL,
                                 NULL)) &&
            (!d_option_set_agrees(&o1.set,
                                  &o3.set,
                                  NULL,
                                  NULL,
                                  NULL)) ));

    check("C06",
          "agreement does not imply equality "
          "(disjoint sets agree, are not equal)",
          ( (d_option_set_agrees(&o1.set,
                                 &o2.set,
                                 NULL,
                                 NULL,
                                 NULL)) &&
            (!same(&o1.set,
                   &o2.set)) ));

    {
        uint64_t witness = 0u;

        check("C07",
              "conflict is exactly the negation of agreement",
              d_option_set_conflicts(&o1.set,
                                     &o3.set,
                                     NULL,
                                     NULL,
                                     NULL,
                                     &witness) ==
              (!d_option_set_agrees(&o1.set,
                                    &o3.set,
                                    NULL,
                                    NULL,
                                    NULL)));
        check("C08",
              "conflict reports its witness key",
              (witness == (uint64_t)KEY_FOO));
    }

    return;
}


//==============================================================================
// 5.  UNION AND INTERSECTION
//==============================================================================

/**
 * @brief Union and intersection: partial union, identity-filtered intersection.
 */
static
void
d_internal_option_conformance_union(void)
{
    struct dj_internal_option_fixture c = { 0 };
    struct dj_internal_option_fixture o1 = { 0 };
    struct dj_internal_option_fixture o2 = { 0 };
    struct dj_internal_option_fixture o3 = { 0 };

    fx_counterexample(&o1,
                      &o2,
                      &o3);

    printf("\nUnion and intersection\n");

    fx_init(&c);
    check("C09",
          "union of CONFLICTING sets is undefined -> CONFLICT (formal)",
          (!d_option_set_union(&c.set,
                               &o1.set,
                               &o3.set,
                               NULL,
                               NULL,
                               NULL).is_ok));
    {
        struct dj_option_result u =
            d_option_set_union(&c.set,
                               &o1.set,
                               &o3.set,
                               NULL,
                               NULL,
                               NULL);

        check("C09b",
              "and that status is FORMAL, not mechanical",
              ( (D_OPTION_STATUS_IS_FORMAL(u.payload.error)) &&
                (u.payload.error == (int32_t)D_OPTION_STATUS_CONFLICT) ));
    }

    fx_init(&c);
    check("C10",
          "union of AGREEING sets is defined",
          d_option_set_union(&c.set,
                             &o1.set,
                             &o2.set,
                             NULL,
                             NULL,
                             NULL).is_ok);
    check("C10b",
          "and carries K(O1) u K(O2)",
          ( (d_option_set_size(&c.set) == 2u) &&
            (d_option_set_contains(&c.set,
                                   KEY_FOO)) &&
            (d_option_set_contains(&c.set,
                                   KEY_BAR)) ));

    //   intersection is IDENTITY-filtered, key intersection is not: they must
    // disagree on a conflicting key, or one of them is wrong.
    fx_init(&c);
    (void)d_option_set_intersection(&c.set,
                                    &o1.set,
                                    &o3.set,
                                    NULL,
                                    NULL,
                                    NULL);
    {
        struct dj_option_result ki =
            d_option_set_key_intersection(&o1.set,
                                          &o3.set,
                                          NULL,
                                          0u);

        check("C11",
              "intersection is identity-filtered: a shared key with "
              "different values is in NEITHER",
              (d_option_set_size(&c.set) == 0u));
        check("C11b",
              "while the KEY intersection does contain it "
              "(the two are different operations)",
              ( (ki.is_ok) &&
                (ki.payload.value == 1u) ));
    }

    return;
}


//==============================================================================
// 6.  PRECEDENCE
//==============================================================================

/**
 * @brief Precedence: (+) case-splits to the delta and does not commute.
 */
static
void
d_internal_option_conformance_precedence(void)
{
    struct dj_internal_option_fixture c = { 0 };
    struct dj_internal_option_fixture o1 = { 0 };
    struct dj_internal_option_fixture o2 = { 0 };
    struct dj_internal_option_fixture o3 = { 0 };
    struct dj_internal_option_fixture sc = { 0 };
    struct dj_option_policy replace = d_option_policy_replace();
    int32_t                 v       = 0;

    fx_counterexample(&o1,
                      &o2,
                      &o3);

    printf("\nPrecedence\n");

    fx_init(&c);
    (void)d_option_set_override(&c.set,
                                &o1.set,
                                &o3.set,
                                &replace);
    (void)d_option_set_get(&c.set,
                           KEY_FOO,
                           &v,
                           sizeof(v));

    check("C12",
          "(+) case split: the DELTA wins on a shared key",
          (v == 99));

    //   the second stated non-property.
    fx_init(&sc);
    (void)d_option_set_override(&sc.set,
                                &o3.set,
                                &o1.set,
                                &replace);
    (void)d_option_set_get(&sc.set,
                           KEY_FOO,
                           &v,
                           sizeof(v));

    check("C13",
          "*** (+) is NOT commutative in general ***",
          ( (v == 1) &&
            (!same(&c.set,
                   &sc.set)) ));

    check("C14",
          "commutes(A,B) <=> A ~ B  [conflicting pair]",
          d_option_set_commutes(&o1.set,
                                &o3.set,
                                NULL,
                                NULL,
                                NULL) ==
          d_option_set_agrees(&o1.set,
                              &o3.set,
                              NULL,
                              NULL,
                              NULL));
    check("C14b",
          "commutes(A,B) <=> A ~ B  [agreeing pair]",
          ( (d_option_set_commutes(&o1.set,
                                   &o2.set,
                                   NULL,
                                   NULL,
                                   NULL)) &&
            (d_option_set_agrees(&o1.set,
                                 &o2.set,
                                 NULL,
                                 NULL,
                                 NULL)) ));

    return;
}


//==============================================================================
// 7.  THE MONOID
//==============================================================================

/**
 * @brief Precedence, continued: the monoid's identity element and
 *        associativity.
 */
static
void
d_internal_option_conformance_monoid(void)
{
    struct dj_internal_option_fixture a = { 0 };
    struct dj_internal_option_fixture c = { 0 };
    struct dj_internal_option_fixture o1 = { 0 };
    struct dj_internal_option_fixture o2 = { 0 };
    struct dj_internal_option_fixture o3 = { 0 };
    struct dj_option_policy replace = d_option_policy_replace();

    fx_counterexample(&o1,
                      &o2,
                      &o3);

    //   the monoid: identity, then associativity.
    fx_init(&a);
    check("C15",
          "the empty set is the monoid identity element",
          d_option_set_is_identity(&a.set));

    fx_init(&c);
    (void)d_option_set_override(&c.set,
                                &a.set,
                                &o1.set,
                                &replace);
    check("C16",
          "{} (+) A == A",
          same(&c.set,
               &o1.set));

    fx_init(&c);
    (void)d_option_set_override(&c.set,
                                &o1.set,
                                &a.set,
                                &replace);
    check("C17",
          "A (+) {} == A",
          same(&c.set,
               &o1.set));

    {
        struct dj_internal_option_fixture ab = { 0 };
        struct dj_internal_option_fixture ab_c = { 0 };
        struct dj_internal_option_fixture bc = { 0 };
        struct dj_internal_option_fixture a_bc = { 0 };

        fx_init(&ab);

        (void)d_option_set_override(&ab.set,
                                    &o1.set,
                                    &o2.set,
                                    &replace);
        fx_init(&ab_c);
        (void)d_option_set_override(&ab_c.set,
                                    &ab.set,
                                    &o3.set,
                                    &replace);
        fx_init(&bc);
        (void)d_option_set_override(&bc.set,
                                    &o2.set,
                                    &o3.set,
                                    &replace);
        fx_init(&a_bc);
        (void)d_option_set_override(&a_bc.set,
                                    &o1.set,
                                    &bc.set,
                                    &replace);

        (void)d_option_set_canon(&ab_c.set);
        (void)d_option_set_canon(&a_bc.set);

        check("C18",
              "(A (+) B) (+) C == A (+) (B (+) C) - associative",
              same(&ab_c.set,
                   &a_bc.set));
    }

    return;
}


//==============================================================================
// 8.  UNION AGAINST OVERRIDE
//==============================================================================

/**
 * @brief Union against (+): on agreeing sets the two coincide.
 */
static
void
d_internal_option_conformance_union_override(void)
{
    struct dj_internal_option_fixture o1 = { 0 };
    struct dj_internal_option_fixture o2 = { 0 };
    struct dj_internal_option_fixture o3 = { 0 };
    struct dj_option_policy           replace = d_option_policy_replace();

    fx_counterexample(&o1,
                      &o2,
                      &o3);

    //   u is the agreement-restricted total of (+): on agreeing sets the
    // two coincide, in either order.
    struct dj_internal_option_fixture un = { 0 };
    struct dj_internal_option_fixture ov = { 0 };

    fx_init(&un);

    (void)d_option_set_union(&un.set,
                             &o1.set,
                             &o2.set,
                             NULL,
                             NULL,
                             NULL);
    fx_init(&ov);
    (void)d_option_set_override(&ov.set,
                                &o1.set,
                                &o2.set,
                                &replace);
    (void)d_option_set_canon(&un.set);
    (void)d_option_set_canon(&ov.set);

    check("C19",
          "on agreeing sets, u and (+) coincide",
          same(&un.set,
               &ov.set));

    return;
}


//==============================================================================
// 9.  CARRIERS
//==============================================================================

/**
 * @brief Carriers: absent equals absent, and differs from every value.
 */
static
void
d_internal_option_conformance_carriers(void)
{
    printf("\nCarriers\n");

    {
        struct dj_option_carrier absent  = D_OPTION_CARRIER_ABSENT;
        int32_t                  datum   = 5;
        struct dj_option_carrier present = { 0 };

        present.data      = &datum;
        present.size      = (uint32_t)sizeof(datum);
        present.has_value = 1u;

        check("C20",
              "_|_ = _|_",
              d_option_carrier_eq(&absent,
                                  &absent,
                                  NULL,
                                  NULL));
        check("C21",
              "_|_ != v  for any value v",
              ( (!d_option_carrier_eq(&absent,
                                      &present,
                                      NULL,
                                      NULL)) &&
                (!d_option_carrier_eq(&present,
                                      &absent,
                                      NULL,
                                      NULL)) ));
        check("C22",
              "v = v structurally",
              d_option_carrier_eq(&present,
                                  &present,
                                  NULL,
                                  NULL));
    }

    return;
}


//==============================================================================
// 10.  REPRESENTATION AND OBJECT
//==============================================================================

/**
 * @brief A set is a set: order is representation, and canon fixes one.
 */
static
void
d_internal_option_conformance_order(void)
{
    printf("\nRepresentation vs object\n");

    {
        struct dj_internal_option_fixture fwd = { 0 };
        struct dj_internal_option_fixture rev = { 0 };

        fx_init(&fwd); fx_put(&fwd,
                              KEY_FOO,
                              1); fx_put(&fwd,
                                         KEY_BAR,
                                         2);
        fx_init(&rev); fx_put(&rev,
                              KEY_BAR,
                              2); fx_put(&rev,
                                         KEY_FOO,
                                         1);

        check("C23",
              "a set is a SET: insertion order does not affect equality",
              same(&fwd.set,
                   &rev.set));

        (void)d_option_set_canon(&rev.set);
        check("C24",
              "canon puts cells in ascending key order",
              d_option_set_is_canon(&rev.set));

        (void)d_option_set_canon(&rev.set);
        check("C25",
              "canon is idempotent",
              ( (d_option_set_is_canon(&rev.set)) &&
                (same(&fwd.set,
                      &rev.set)) ));
    }

    return;
}


//==============================================================================
// 11.  MAIN
//==============================================================================

/*
main
  Each group in turn, then the counts; the exit status is 1 when any claim
failed.
*/
int
main(void)
{

    printf("body-options.tex conformance\n");
    printf("============================\n\n");

    d_internal_option_conformance_definitions();
    d_internal_option_conformance_comparing();
    d_internal_option_conformance_union();
    d_internal_option_conformance_precedence();
    d_internal_option_conformance_monoid();
    d_internal_option_conformance_union_override();
    d_internal_option_conformance_carriers();
    d_internal_option_conformance_order();

    printf("\n----------------------------------------\n");
    printf("  %d passed, %d failed\n",
           g_pass,
           g_fail);

    return ((g_fail == 0) ? 0 : 1);
}
