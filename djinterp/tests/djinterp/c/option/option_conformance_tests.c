/*******************************************************************************
* djinterp [option]                                   option_conformance_tests.c
*
*   The conformance suite for body-options.tex, in DTest's C face. Goal 1:
* "Every formal relation and operator ships with tests that transcribe the
* .tex's own claims - including its stated non-properties." Each claim is a
* named check, named by its number in the .tex's table.
*
*   Two checks here exist for that second clause and are the reason the file
* is worth reading:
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
* requires:  C17
* path:      /tests/djinterp/c/option/option_conformance_tests.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./option_conformance_tests.h"  // corresponding header

// std
#include <string.h>  // memset
// djinterp
#include "../../../../inc/djinterp/c/option/option_override_common.h"  // merges


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// dj_tests_conformance_key
//   enum: the keys the fixtures use, of one key type.
enum dj_tests_conformance_key
{
    D_TESTS_CONFORMANCE_FOO = 1,
    D_TESTS_CONFORMANCE_BAR = 2,
    D_TESTS_CONFORMANCE_BAZ = 3
};

// D_TESTS_CONFORMANCE_CELLS
//   constant: a fixture's room, in cells.
#define D_TESTS_CONFORMANCE_CELLS  8

// D_TESTS_CONFORMANCE_BYTES
//   constant: a fixture's room, in value bytes.
#define D_TESTS_CONFORMANCE_BYTES  128

// dj_tests_conformance_fixture
//   struct: a small set of int32 values and its storage.
struct dj_tests_conformance_fixture
{
    uint64_t             block[D_TESTS_CONFORMANCE_BYTES / 8];
    struct dj_option     cells[D_TESTS_CONFORMANCE_CELLS];
    struct dj_option_set set;
};

/**
 * @brief Makes a fixture's set, empty, over its own storage.
 *
 * @param[out] _f  the fixture.
 */
static
void
d_internal_conformance_init(
    struct dj_tests_conformance_fixture* _f
)
{
    memset(_f,
           0,
           sizeof(*_f));
    _f->set = d_option_set_view(_f->cells,
                                (unsigned char*)_f->block,
                                D_TESTS_CONFORMANCE_CELLS,
                                D_TESTS_CONFORMANCE_BYTES);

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
d_internal_conformance_put(
    struct dj_tests_conformance_fixture* _f,
    uint64_t                             _key,
    int32_t                              _value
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
d_internal_conformance_counterexample(
    struct dj_tests_conformance_fixture* _o1,
    struct dj_tests_conformance_fixture* _o2,
    struct dj_tests_conformance_fixture* _o3
)
{
    d_internal_conformance_init(_o1);
    d_internal_conformance_put(_o1,
                               D_TESTS_CONFORMANCE_FOO,
                               1);
    d_internal_conformance_init(_o2);
    d_internal_conformance_put(_o2,
                               D_TESTS_CONFORMANCE_BAR,
                               2);
    d_internal_conformance_init(_o3);
    d_internal_conformance_put(_o3,
                               D_TESTS_CONFORMANCE_FOO,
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
d_internal_conformance_same(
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
// 2.  THE TESTS
//==============================================================================

/*
d_tests_conformance_definitions
  The definitions: keys are unique, and identity is key and value.
  Tests the following:
  - C01  k(.) is injective: a duplicate key is refused
  - C02  the set's own invariant holds
  - C03  identity is key and value
  - C04  the key-only relation is a different one
*/
static
void
d_tests_conformance_definitions(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_conformance_fixture a = { 0 };
    struct dj_tests_conformance_fixture b = { 0 };
    struct dj_option_result             dup = { 0 };

    (void)d_test_suite_test(_suite,
                            "definitions");
    (void)d_test_suite_describe(
        _suite,
        "keys are unique, and identity is key and value");

    d_internal_conformance_init(&a);
    d_internal_conformance_put(&a,
                               D_TESTS_CONFORMANCE_FOO,
                               1);
    dup = d_option_set_add(&a.set,
                           D_TESTS_CONFORMANCE_FOO,
                           (dj_type_info16)7,
                           (dj_type_info16)9,
                           4u,
                           4u);
    D_TEST_CHECK_MSG(_suite,
                     "C01",
                     ( (!dup.is_ok) &&
                       (dup.payload.error ==
                        (int32_t)D_OPTION_STATUS_KEY_DUPLICATE) ),
                     "k(.) is injective - duplicate yields KEY_DUPLICATE");
    D_TEST_CHECK_MSG(_suite,
                     "C02",
                     d_option_set_is_valid(&a.set),
                     "the set's own invariant predicate holds");

    // identity is key AND value - the relation DKvPair::operator== gets wrong
    d_internal_conformance_init(&b);
    d_internal_conformance_put(&b,
                               D_TESTS_CONFORMANCE_FOO,
                               99);
    D_TEST_CHECK_MSG(_suite,
                     "C03",
                     !d_option_eq(&a.set.options[0],
                                  a.set.values,
                                  &b.set.options[0],
                                  b.set.values,
                                  NULL,
                                  NULL,
                                  NULL),
                     "identity is key AND value: same key, different value "
                     "is NOT identical");
    D_TEST_CHECK_MSG(_suite,
                     "C04",
                     d_option_key_eq(&a.set.options[0],
                                     &b.set.options[0]),
                     "the key-only relation still reports them equal "
                     "(the two relations are distinct)");

    return;
}

/*
d_tests_conformance_comparing
  Comparing sets: agreement, its non-transitivity, and conflict.
  Tests the following:
  - C05a, C05b, C05c  agreement is reflexive and symmetric, and disjoint sets
    agree vacuously
  - C05  agreement is not transitive
  - C06  agreement does not imply equality
  - C07, C08  conflict is agreement's negation, and names its witness
*/
static
void
d_tests_conformance_comparing(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_conformance_fixture o1 = { 0 };
    struct dj_tests_conformance_fixture o2 = { 0 };
    struct dj_tests_conformance_fixture o3 = { 0 };
    uint64_t                            witness = 0u;

    (void)d_test_suite_test(_suite,
                            "comparing option sets");
    (void)d_test_suite_describe(
        _suite,
        "agreement, its non-transitivity, and conflict");

    // the counterexample the .tex's table describes, built exactly:
    //     O1 = { (foo,1) }   O2 = { (bar,2) }   O3 = { (foo,99) }
    d_internal_conformance_counterexample(&o1,
                                          &o2,
                                          &o3);

    D_TEST_CHECK_MSG(_suite,
                     "C05a",
                     d_option_set_agrees(&o1.set,
                                         &o1.set,
                                         NULL,
                                         NULL,
                                         NULL),
                     "agreement is reflexive");
    D_TEST_CHECK_MSG(_suite,
                     "C05b",
                     d_option_set_agrees(&o1.set,
                                         &o2.set,
                                         NULL,
                                         NULL,
                                         NULL) ==
                     d_option_set_agrees(&o2.set,
                                         &o1.set,
                                         NULL,
                                         NULL,
                                         NULL),
                     "agreement is symmetric");
    D_TEST_CHECK_MSG(_suite,
                     "C05c",
                     d_option_set_agrees(&o1.set,
                                         &o2.set,
                                         NULL,
                                         NULL,
                                         NULL),
                     "disjoint key sets agree VACUOUSLY");

    // the stated non-property: O1~O2 and O2~O3 but not O1~O3
    D_TEST_CHECK_MSG(_suite,
                     "C05",
                     ( (d_option_set_agrees(&o1.set,
                                            &o2.set,
                                            NULL,
                                            NULL,
                                            NULL))  &&
                       (d_option_set_agrees(&o2.set,
                                            &o3.set,
                                            NULL,
                                            NULL,
                                            NULL))  &&
                       (!d_option_set_agrees(&o1.set,
                                             &o3.set,
                                             NULL,
                                             NULL,
                                             NULL)) ),
                     "*** agreement is NOT transitive ***");
    D_TEST_CHECK_MSG(_suite,
                     "C06",
                     ( (d_option_set_agrees(&o1.set,
                                            &o2.set,
                                            NULL,
                                            NULL,
                                            NULL)) &&
                       (!d_internal_conformance_same(&o1.set,
                                                     &o2.set)) ),
                     "agreement does not imply equality "
                     "(disjoint sets agree, are not equal)");
    D_TEST_CHECK_MSG(_suite,
                     "C07",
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
                                           NULL)),
                     "conflict is exactly the negation of agreement");
    D_TEST_CHECK_MSG(_suite,
                     "C08",
                     (witness == (uint64_t)D_TESTS_CONFORMANCE_FOO),
                     "conflict reports its witness key");

    return;
}

/*
d_tests_conformance_union
  Union and intersection: partial union, identity-filtered intersection.
  Tests the following:
  - C09, C09b  the union of conflicting sets is undefined, a formal status
  - C10, C10b  the union of agreeing sets is defined, and holds both key sets
  - C11, C11b  intersection is identity-filtered, the key intersection is not
*/
static
void
d_tests_conformance_union(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_conformance_fixture c = { 0 };
    struct dj_tests_conformance_fixture o1 = { 0 };
    struct dj_tests_conformance_fixture o2 = { 0 };
    struct dj_tests_conformance_fixture o3 = { 0 };
    struct dj_option_result             u = { 0 };
    struct dj_option_result             ki = { 0 };

    (void)d_test_suite_test(_suite,
                            "union and intersection");
    (void)d_test_suite_describe(
        _suite,
        "a partial union, an identity-filtered intersection");

    d_internal_conformance_counterexample(&o1,
                                          &o2,
                                          &o3);

    d_internal_conformance_init(&c);
    D_TEST_CHECK_MSG(_suite,
                     "C09",
                     (!d_option_set_union(&c.set,
                                          &o1.set,
                                          &o3.set,
                                          NULL,
                                          NULL,
                                          NULL).is_ok),
                     "union of CONFLICTING sets is undefined -> CONFLICT "
                     "(formal)");
    u = d_option_set_union(&c.set,
                           &o1.set,
                           &o3.set,
                           NULL,
                           NULL,
                           NULL);
    D_TEST_CHECK_MSG(_suite,
                     "C09b",
                     ( (D_OPTION_STATUS_IS_FORMAL(u.payload.error)) &&
                       (u.payload.error ==
                        (int32_t)D_OPTION_STATUS_CONFLICT) ),
                     "and that status is FORMAL, not mechanical");

    d_internal_conformance_init(&c);
    D_TEST_CHECK_MSG(_suite,
                     "C10",
                     d_option_set_union(&c.set,
                                        &o1.set,
                                        &o2.set,
                                        NULL,
                                        NULL,
                                        NULL).is_ok,
                     "union of AGREEING sets is defined");
    D_TEST_CHECK_MSG(_suite,
                     "C10b",
                     ( (d_option_set_size(&c.set) == 2u)                 &&
                       (d_option_set_contains(&c.set,
                                              D_TESTS_CONFORMANCE_FOO))  &&
                       (d_option_set_contains(&c.set,
                                              D_TESTS_CONFORMANCE_BAR)) ),
                     "and carries K(O1) u K(O2)");

    // intersection is IDENTITY-filtered, key intersection is not: they must
    // disagree on a conflicting key, or one of them is wrong
    d_internal_conformance_init(&c);
    (void)d_option_set_intersection(&c.set,
                                    &o1.set,
                                    &o3.set,
                                    NULL,
                                    NULL,
                                    NULL);
    ki = d_option_set_key_intersection(&o1.set,
                                       &o3.set,
                                       NULL,
                                       0u);
    D_TEST_CHECK_MSG(_suite,
                     "C11",
                     (d_option_set_size(&c.set) == 0u),
                     "intersection is identity-filtered: a shared key with "
                     "different values is in NEITHER");
    D_TEST_CHECK_MSG(_suite,
                     "C11b",
                     ( (ki.is_ok) &&
                       (ki.payload.value == 1u) ),
                     "while the KEY intersection does contain it "
                     "(the two are different operations)");

    return;
}

/*
d_tests_conformance_precedence
  Precedence: (+) case-splits to the delta and does not commute.
  Tests the following:
  - C12  the delta wins on a shared key
  - C13  (+) is not commutative in general
  - C14, C14b  two sets commute exactly when they agree
*/
static
void
d_tests_conformance_precedence(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_conformance_fixture c = { 0 };
    struct dj_tests_conformance_fixture o1 = { 0 };
    struct dj_tests_conformance_fixture o2 = { 0 };
    struct dj_tests_conformance_fixture o3 = { 0 };
    struct dj_tests_conformance_fixture sc = { 0 };
    struct dj_option_policy             replace = d_option_policy_replace();
    int32_t                             v = 0;

    (void)d_test_suite_test(_suite,
                            "precedence");
    (void)d_test_suite_describe(
        _suite,
        "(+) case-splits to the delta, and does not commute");

    d_internal_conformance_counterexample(&o1,
                                          &o2,
                                          &o3);

    d_internal_conformance_init(&c);
    (void)d_option_set_override(&c.set,
                                &o1.set,
                                &o3.set,
                                &replace);
    (void)d_option_set_get(&c.set,
                           D_TESTS_CONFORMANCE_FOO,
                           &v,
                           sizeof(v));
    D_TEST_CHECK_MSG(_suite,
                     "C12",
                     (v == 99),
                     "(+) case split: the DELTA wins on a shared key");

    // the second stated non-property
    d_internal_conformance_init(&sc);
    (void)d_option_set_override(&sc.set,
                                &o3.set,
                                &o1.set,
                                &replace);
    (void)d_option_set_get(&sc.set,
                           D_TESTS_CONFORMANCE_FOO,
                           &v,
                           sizeof(v));
    D_TEST_CHECK_MSG(_suite,
                     "C13",
                     ( (v == 1) &&
                       (!d_internal_conformance_same(&c.set,
                                                     &sc.set)) ),
                     "*** (+) is NOT commutative in general ***");
    D_TEST_CHECK_MSG(_suite,
                     "C14",
                     d_option_set_commutes(&o1.set,
                                           &o3.set,
                                           NULL,
                                           NULL,
                                           NULL) ==
                     d_option_set_agrees(&o1.set,
                                         &o3.set,
                                         NULL,
                                         NULL,
                                         NULL),
                     "commutes(A,B) <=> A ~ B  [conflicting pair]");
    D_TEST_CHECK_MSG(_suite,
                     "C14b",
                     ( (d_option_set_commutes(&o1.set,
                                              &o2.set,
                                              NULL,
                                              NULL,
                                              NULL)) &&
                       (d_option_set_agrees(&o1.set,
                                            &o2.set,
                                            NULL,
                                            NULL,
                                            NULL)) ),
                     "commutes(A,B) <=> A ~ B  [agreeing pair]");

    return;
}

/*
d_tests_conformance_monoid
  Precedence, continued: the monoid's identity element and associativity.
  Tests the following:
  - C15, C16, C17  the empty set is the identity, on either side
  - C18  (+) is associative
*/
static
void
d_tests_conformance_monoid(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_conformance_fixture a = { 0 };
    struct dj_tests_conformance_fixture c = { 0 };
    struct dj_tests_conformance_fixture o1 = { 0 };
    struct dj_tests_conformance_fixture o2 = { 0 };
    struct dj_tests_conformance_fixture o3 = { 0 };
    struct dj_tests_conformance_fixture ab = { 0 };
    struct dj_tests_conformance_fixture ab_c = { 0 };
    struct dj_tests_conformance_fixture bc = { 0 };
    struct dj_tests_conformance_fixture a_bc = { 0 };
    struct dj_option_policy             replace = d_option_policy_replace();

    (void)d_test_suite_test(_suite,
                            "the monoid");
    (void)d_test_suite_describe(
        _suite,
        "(+)'s identity element, and its associativity");

    d_internal_conformance_counterexample(&o1,
                                          &o2,
                                          &o3);

    // the monoid: identity, then associativity
    d_internal_conformance_init(&a);
    D_TEST_CHECK_MSG(_suite,
                     "C15",
                     d_option_set_is_identity(&a.set),
                     "the empty set is the monoid identity element");

    d_internal_conformance_init(&c);
    (void)d_option_set_override(&c.set,
                                &a.set,
                                &o1.set,
                                &replace);
    D_TEST_CHECK_MSG(_suite,
                     "C16",
                     d_internal_conformance_same(&c.set,
                                                 &o1.set),
                     "{} (+) A == A");

    d_internal_conformance_init(&c);
    (void)d_option_set_override(&c.set,
                                &o1.set,
                                &a.set,
                                &replace);
    D_TEST_CHECK_MSG(_suite,
                     "C17",
                     d_internal_conformance_same(&c.set,
                                                 &o1.set),
                     "A (+) {} == A");

    d_internal_conformance_init(&ab);
    (void)d_option_set_override(&ab.set,
                                &o1.set,
                                &o2.set,
                                &replace);
    d_internal_conformance_init(&ab_c);
    (void)d_option_set_override(&ab_c.set,
                                &ab.set,
                                &o3.set,
                                &replace);
    d_internal_conformance_init(&bc);
    (void)d_option_set_override(&bc.set,
                                &o2.set,
                                &o3.set,
                                &replace);
    d_internal_conformance_init(&a_bc);
    (void)d_option_set_override(&a_bc.set,
                                &o1.set,
                                &bc.set,
                                &replace);
    (void)d_option_set_canon(&ab_c.set);
    (void)d_option_set_canon(&a_bc.set);
    D_TEST_CHECK_MSG(_suite,
                     "C18",
                     d_internal_conformance_same(&ab_c.set,
                                                 &a_bc.set),
                     "(A (+) B) (+) C == A (+) (B (+) C) - associative");

    return;
}

/*
d_tests_conformance_union_override
  Union against (+): on agreeing sets the two coincide.
  Tests the following:
  - C19  on agreeing sets, union and (+) coincide
*/
static
void
d_tests_conformance_union_override(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_conformance_fixture o1 = { 0 };
    struct dj_tests_conformance_fixture o2 = { 0 };
    struct dj_tests_conformance_fixture o3 = { 0 };
    struct dj_tests_conformance_fixture un = { 0 };
    struct dj_tests_conformance_fixture ov = { 0 };
    struct dj_option_policy             replace = d_option_policy_replace();

    (void)d_test_suite_test(_suite,
                            "union against override");
    (void)d_test_suite_describe(_suite,
                                "on agreeing sets, union and (+) coincide");

    d_internal_conformance_counterexample(&o1,
                                          &o2,
                                          &o3);

    // u is the agreement-restricted total of (+): on agreeing sets the two
    // coincide, in either order
    d_internal_conformance_init(&un);
    (void)d_option_set_union(&un.set,
                             &o1.set,
                             &o2.set,
                             NULL,
                             NULL,
                             NULL);
    d_internal_conformance_init(&ov);
    (void)d_option_set_override(&ov.set,
                                &o1.set,
                                &o2.set,
                                &replace);
    (void)d_option_set_canon(&un.set);
    (void)d_option_set_canon(&ov.set);
    D_TEST_CHECK_MSG(_suite,
                     "C19",
                     d_internal_conformance_same(&un.set,
                                                 &ov.set),
                     "on agreeing sets, u and (+) coincide");

    return;
}

/*
d_tests_conformance_carriers
  Carriers: absent equals absent, and differs from every value.
  Tests the following:
  - C20  absent equals absent
  - C21  absent differs from a value, either way round
  - C22  a value equals itself
*/
static
void
d_tests_conformance_carriers(
    struct dj_test_suite* _suite
)
{
    struct dj_option_carrier absent  = D_OPTION_CARRIER_ABSENT;
    int32_t                  datum   = 5;
    struct dj_option_carrier present = { 0 };

    (void)d_test_suite_test(_suite,
                            "carriers");
    (void)d_test_suite_describe(
        _suite,
        "absent equals absent, and differs from every value");

    present.data      = &datum;
    present.size      = (uint32_t)sizeof(datum);
    present.has_value = 1u;

    D_TEST_CHECK_MSG(_suite,
                     "C20",
                     d_option_carrier_eq(&absent,
                                         &absent,
                                         NULL,
                                         NULL),
                     "_|_ = _|_");
    D_TEST_CHECK_MSG(_suite,
                     "C21",
                     ( (!d_option_carrier_eq(&absent,
                                             &present,
                                             NULL,
                                             NULL)) &&
                       (!d_option_carrier_eq(&present,
                                             &absent,
                                             NULL,
                                             NULL)) ),
                     "_|_ != v  for any value v");
    D_TEST_CHECK_MSG(_suite,
                     "C22",
                     d_option_carrier_eq(&present,
                                         &present,
                                         NULL,
                                         NULL),
                     "v = v structurally");

    return;
}

/*
d_tests_conformance_order
  A set is a set: order is representation, and canon fixes one.
  Tests the following:
  - C23  insertion order does not affect equality
  - C24  canon puts the cells in ascending key order
  - C25  canon is idempotent
*/
static
void
d_tests_conformance_order(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_conformance_fixture fwd = { 0 };
    struct dj_tests_conformance_fixture rev = { 0 };

    (void)d_test_suite_test(_suite,
                            "representation and object");
    (void)d_test_suite_describe(_suite,
                                "order is representation, and canon fixes one");

    d_internal_conformance_init(&fwd);
    d_internal_conformance_put(&fwd,
                               D_TESTS_CONFORMANCE_FOO,
                               1);
    d_internal_conformance_put(&fwd,
                               D_TESTS_CONFORMANCE_BAR,
                               2);
    d_internal_conformance_init(&rev);
    d_internal_conformance_put(&rev,
                               D_TESTS_CONFORMANCE_BAR,
                               2);
    d_internal_conformance_put(&rev,
                               D_TESTS_CONFORMANCE_FOO,
                               1);
    D_TEST_CHECK_MSG(_suite,
                     "C23",
                     d_internal_conformance_same(&fwd.set,
                                                 &rev.set),
                     "a set is a SET: insertion order does not affect "
                     "equality");

    (void)d_option_set_canon(&rev.set);
    D_TEST_CHECK_MSG(_suite,
                     "C24",
                     d_option_set_is_canon(&rev.set),
                     "canon puts cells in ascending key order");

    (void)d_option_set_canon(&rev.set);
    D_TEST_CHECK_MSG(_suite,
                     "C25",
                     ( (d_option_set_is_canon(&rev.set)) &&
                       (d_internal_conformance_same(&fwd.set,
                                                    &rev.set)) ),
                     "canon is idempotent");

    return;
}


//==============================================================================
// 3.  THE SECTION
//==============================================================================

/*
d_tests_option_conformance
  The section: option's module, the conformance block, each group of the
  .tex's table a test.
*/
void
d_tests_option_conformance(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "option");
    (void)d_test_suite_block(_suite,
                             "conformance to body-options.tex");

    d_tests_conformance_definitions(_suite);
    d_tests_conformance_comparing(_suite);
    d_tests_conformance_union(_suite);
    d_tests_conformance_precedence(_suite);
    d_tests_conformance_monoid(_suite);
    d_tests_conformance_union_override(_suite);
    d_tests_conformance_carriers(_suite);
    d_tests_conformance_order(_suite);

    return;
}
