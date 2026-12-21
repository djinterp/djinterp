/*******************************************************************************
* djinterp [utility]                                         dvalue_tests_copy.c
*
* The dvalue suite's copies, moves and comparisons: deep and apart, onto
* themselves, two hundred thousand levels down, and by a language's rule.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dvalue/dvalue_tests_copy.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dvalue_tests.h"  // corresponding header

// std
#include <math.h>    // NAN
#include <string.h>  // memcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"              // dj_value
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


// D_TESTS_DVALUE_DEEP
//   constant: the depth of the deep tests, far past what recursion on C's
// stack takes.
#define D_TESTS_DVALUE_DEEP  200000u

/**
 * @brief Makes a value a small record.
 *
 * @param[in,out] _value  the value.
 * @return true when it is made; false when an allocation fails.
 *
 * The record is { "name": "ada", "tags": [1, 2.5, true], "meta": { "x": nothing
 * } }.
 */
static
bool
d_tests_dvalue_record(
    struct dj_value* _value
)
{
    struct dj_value* name = NULL;
    struct dj_value* tags = NULL;
    struct dj_value* meta = NULL;
    struct dj_value* item = NULL;

    if ( (!d_value_set_table(_value))                 ||
         ((name = d_value_table_insert(_value,
                                       "name",
                                       4u)) == NULL)  ||
         (!d_value_set_text(name,
                            "ada",
                            3u))                      ||
         ((tags = d_value_table_insert(_value,
                                       "tags",
                                       4u)) == NULL)  ||
         (!d_value_set_list(tags)) )
    {
        return false;
    }

    if ((item = d_value_list_push(tags)) == NULL)
    {
        return false;
    }

    d_value_set_integer(item,
                        1);

    if ((item = d_value_list_push(tags)) == NULL)
    {
        return false;
    }

    d_value_set_real(item,
                     2.5);

    if ((item = d_value_list_push(tags)) == NULL)
    {
        return false;
    }

    d_value_set_boolean(item,
                        true);

    return ( ((meta = d_value_table_insert(_value,
                                           "meta",
                                           4u)) != NULL)  &&
             (d_value_set_table(meta))                    &&
             (d_value_table_insert(meta,
                                   "x",
                                   1u) != NULL) );
}

/**
 * @brief Makes `_value` `_depth` lists, each the only value of the one above,
 *        with `_leaf` at the bottom as an integer.
 *
 * @param[in,out] _value  the value.
 * @param[in]     _depth  how many lists.
 * @param[in]     _leaf   the integer at the bottom.
 * @return true when it is made; false when an allocation fails.
 */
static
bool
d_tests_dvalue_nest(
    struct dj_value* _value,
    size_t           _depth,
    int64_t          _leaf
)
{
    struct dj_value* at = _value;

    for (size_t i = 0u; i < _depth; ++i)
    {
        if ( (!d_value_set_list(at)) ||
             ((at = d_value_list_push(at)) == NULL) )
        {
            return false;
        }
    }

    d_value_set_integer(at,
                        _leaf);

    return true;
}

/**
 * @brief A language's rule for comparing values, as the interpreter's.
 *
 * @param[in]     _a        one value.
 * @param[in]     _b        the other.
 * @param[in,out] _context  a size_t, counting the calls; NULL for none.
 * @return 1 when they are equal, 0 when not; -1 when they cannot be compared.
 *
 * Two numbers compare by number, so 1 equals 1.0; two texts by their bytes; a
 * truth value against a truth value; nothing against nothing. Any other pair, a
 * list against a number among them, cannot be compared. It counts its calls in
 * its context, when there is one.
 */
static
int
d_tests_dvalue_numeric(
    const struct dj_value* _a,
    const struct dj_value* _b,
    void*                  _context
)
{
    double  x     = 0.0;
    double  y     = 0.0;
    int64_t whole = 0;
    bool    p     = false;
    bool    q     = false;
    bool    a_num = false;
    bool    b_num = false;

    if (_context)
    {
        ++*(size_t*)_context;
    }

    a_num = ( (d_value_get_real(_a,
                                &x)) ||
              ( (d_value_get_integer(_a,
                                     &whole)) &&
                ((x = (double)whole), true) ) );
    b_num = ( (d_value_get_real(_b,
                                &y)) ||
              ( (d_value_get_integer(_b,
                                     &whole)) &&
                ((y = (double)whole), true) ) );

    if ( (a_num) &&
         (b_num) )
    {
        return (x == y) ? 1 : 0;
    }

    if ( (d_value_get_boolean(_a,
                              &p)) &&
         (d_value_get_boolean(_b,
                              &q)) )
    {
        return (p == q) ? 1 : 0;
    }

    if ( (d_value_tag(_a) == D_VALUE_TEXT) &&
         (d_value_tag(_b) == D_VALUE_TEXT) )
    {
        size_t      la = 0u;
        size_t      lb = 0u;
        const char* ta = d_value_text(_a,
                                      &la);
        const char* tb = d_value_text(_b,
                                      &lb);

        return ( (la == lb) &&
                 (memcmp(ta,
                         tb,
                         la) == 0) ) ? 1 : 0;
    }

    if ( (d_value_tag(_a) == D_VALUE_NONE) &&
         (d_value_tag(_b) == D_VALUE_NONE) )
    {
        return 1;
    }

    return -1;
}

/**
 * @brief A rule that answers what its context holds.
 *
 * @param[in] _a        unused.
 * @param[in] _b        unused.
 * @param[in] _context  the int it answers.
 * @return that int.
 */
static
int
d_tests_dvalue_answers(
    const struct dj_value* _a,
    const struct dj_value* _b,
    void*                  _context
)
{
    (void)_a;
    (void)_b;

    return *(const int*)_context;
}

/*
d_tests_dvalue_copy
  A deep copy.
  Tests the following:
  - the copy is equal to its source, every level
  - changing the copy, deep inside, leaves the source as it was
  - a copy onto a value that held something frees that first
  - a host's object is shared by the copy, not copied
*/
bool
d_tests_dvalue_copy(void)
{
    struct dj_value*       tags   = NULL;
    char                   node[] = "node";
    struct dj_value_extern host   = { node, NULL, NULL };
    int64_t                whole  = 0;

    struct dj_value source;  // filled before it is read
    d_value_init(&source);
    struct dj_value copy;  // filled before it is read
    d_value_init(&copy);
    D_TEST_REQUIRE(d_tests_dvalue_record(&source));
    D_TEST_REQUIRE(d_value_set_text(&copy,
                                    "freed first",
                                    11u));

    D_TEST_REQUIRE(d_value_copy(&copy,
                                &source));
    D_TEST_EXPECT(d_value_equal(&copy,
                                &source));
    D_TEST_EXPECT(d_value_table_count(&copy) == 3u);

    tags = d_value_table_find(&copy,
                              "tags",
                              4u);
    D_TEST_REQUIRE(tags != NULL);
    d_value_set_integer(d_value_list_at(tags,
                                        0u),
                        9);
    D_TEST_EXPECT(!d_value_equal(&copy,
                                 &source));
    D_TEST_EXPECT( (d_value_get_integer(d_value_list_get(d_value_table_get(
                                                             &source,
                                                             "tags",
                                                             4u),
                                                         0u),
                                        &whole)) &&
                   (whole == 1) );

    d_value_set_extern(&source,
                       &host);
    D_TEST_REQUIRE(d_value_copy(&copy,
                                &source));
    D_TEST_EXPECT( (d_value_tag(&copy) == D_VALUE_EXTERN) &&
                   (copy.as.host.object == node) );
    D_TEST_EXPECT(d_value_equal(&copy,
                                &source));

    D_TEST_EXPECT(!d_value_copy(NULL,
                                &source));
    D_TEST_EXPECT(!d_value_copy(&copy,
                                NULL));

    d_value_clear(&copy);
    d_value_clear(&source);

    return true;
}

/*
d_tests_dvalue_copy_self
  Copies onto themselves.
  Tests the following:
  - a value copied onto itself is unchanged
  - a record copied onto a value inside it holds its old self there
*/
bool
d_tests_dvalue_copy_self(void)
{
    struct dj_value* meta = NULL;

    struct dj_value record;  // filled before it is read
    d_value_init(&record);
    struct dj_value before;  // filled before it is read
    d_value_init(&before);
    D_TEST_REQUIRE(d_tests_dvalue_record(&record));
    D_TEST_REQUIRE(d_value_copy(&before,
                                &record));

    D_TEST_REQUIRE(d_value_copy(&record,
                                &record));
    D_TEST_EXPECT(d_value_equal(&record,
                                &before));

    meta = d_value_table_find(&record,
                              "meta",
                              4u);
    D_TEST_REQUIRE(meta != NULL);
    D_TEST_REQUIRE(d_value_copy(meta,
                                &record));
    D_TEST_EXPECT(d_value_equal(d_value_table_get(&record,
                                                  "meta",
                                                  4u),
                                &before));

    d_value_clear(&before);
    d_value_clear(&record);

    return true;
}

/*
d_tests_dvalue_move
  Moves.
  Tests the following:
  - the destination holds what the source held, and the source is nothing
  - a value moved out of the destination's own list
  - a move onto itself changes nothing
*/
bool
d_tests_dvalue_move(void)
{
    size_t  length = 0u;
    int64_t whole  = 0;

    struct dj_value source;  // filled before it is read
    d_value_init(&source);
    struct dj_value target;  // filled before it is read
    d_value_init(&target);
    struct dj_value list;  // filled before it is read
    d_value_init(&list);

    D_TEST_REQUIRE(d_value_set_text(&source,
                                    "moved",
                                    5u));
    D_TEST_REQUIRE(d_value_set_text(&target,
                                    "freed",
                                    5u));
    d_value_move(&target,
                 &source);
    D_TEST_EXPECT(d_value_tag(&source) == D_VALUE_NONE);
    D_TEST_EXPECT( (d_value_text(&target,
                                 &length) != NULL)  &&
                   (length == 5u)                   &&
                   (memcmp(d_value_text(&target,
                                        NULL),
                           "moved",
                           5u) == 0) );

    // [[7]] becomes [7]: the inner list moved over the outer
    D_TEST_REQUIRE(d_tests_dvalue_nest(&list,
                                       2u,
                                       7));
    d_value_move(&list,
                 d_value_list_at(&list,
                                 0u));
    D_TEST_EXPECT(d_value_list_count(&list) == 1u);
    D_TEST_EXPECT( (d_value_get_integer(d_value_list_get(&list,
                                                         0u),
                                        &whole)) &&
                   (whole == 7) );

    d_value_move(&list,
                 &list);
    D_TEST_EXPECT(d_value_list_count(&list) == 1u);

    d_value_clear(&list);
    d_value_clear(&target);

    return true;
}

/*
d_tests_dvalue_deep
  Values nested far deeper than C's stack would take by recursion.
  Tests the following:
  - two hundred thousand nested lists are built, copied and equal
  - a difference at the bottom is found, by d_value_equal and by a rule
  - the same depth of tables, each the one key of the one above
  - all of it cleared (the sanitizers watch for what is not freed)
*/
bool
d_tests_dvalue_deep(void)
{
    struct dj_value* at = NULL;

    struct dj_value a;  // filled before it is read
    d_value_init(&a);
    struct dj_value b;  // filled before it is read
    d_value_init(&b);

    D_TEST_REQUIRE(d_tests_dvalue_nest(&a,
                                       D_TESTS_DVALUE_DEEP,
                                       1));
    D_TEST_REQUIRE(d_value_copy(&b,
                                &a));
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_numeric,
                                     NULL,
                                     0u)
                  == 1);

    d_value_clear(&b);
    D_TEST_REQUIRE(d_tests_dvalue_nest(&b,
                                       D_TESTS_DVALUE_DEEP,
                                       2));
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_numeric,
                                     NULL,
                                     0u)
                  == 0);

    d_value_clear(&a);
    d_value_clear(&b);

    // tables, each holding the next under "k"
    at = &a;

    for (size_t i = 0u;
         ( (at) &&
           (i < D_TESTS_DVALUE_DEEP) );
         ++i)
    {
        at = (d_value_set_table(at)) ? d_value_table_insert(at,
                                                            "k",
                                                            1u)
                                     : NULL;
    }

    D_TEST_REQUIRE(at != NULL);
    D_TEST_REQUIRE(d_value_set_text(at,
                                    "bottom",
                                    6u));
    D_TEST_REQUIRE(d_value_copy(&b,
                                &a));
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));

    d_value_clear(&a);
    d_value_clear(&b);

    return true;
}

/*
d_tests_dvalue_equal
  d_value_equal, the value's own rule.
  Tests the following:
  - nothing equals nothing; each scalar equals its like
  - an integer is never a real of the same number
  - a NaN equals nothing, itself included
  - text and bytes of the same bytes are not equal
  - lists of different length, or a value in a different place, differ
  - a host's object equals itself, and no other
*/
bool
d_tests_dvalue_equal(void)
{
    char                   one[]  = "1";
    char                   two[]  = "1";
    struct dj_value_extern host_a = { one, NULL, NULL };
    struct dj_value_extern host_b = { two, NULL, NULL };

    struct dj_value a;  // filled before it is read
    d_value_init(&a);
    struct dj_value b;  // filled before it is read
    d_value_init(&b);
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));

    d_value_set_integer(&a,
                        1);
    d_value_set_integer(&b,
                        1);
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));
    d_value_set_real(&b,
                     1.0);
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));

    d_value_set_real(&a,
                     NAN);
    d_value_set_real(&b,
                     NAN);
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &a));

    D_TEST_REQUIRE(d_value_set_text(&a,
                                    "ab",
                                    2u));
    D_TEST_REQUIRE(d_value_set_bytes(&b,
                                     (const uint8_t*)"ab",
                                     2u));
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));
    D_TEST_REQUIRE(d_value_set_text(&b,
                                    "ab",
                                    2u));
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));
    D_TEST_REQUIRE(d_value_set_text(&b,
                                    "ab\0",
                                    3u));
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));

    D_TEST_REQUIRE(d_tests_dvalue_nest(&a,
                                       1u,
                                       5));
    D_TEST_REQUIRE(d_tests_dvalue_nest(&b,
                                       1u,
                                       5));
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));
    D_TEST_REQUIRE(d_value_list_push(&b) != NULL);
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));
    D_TEST_REQUIRE(d_value_list_push(&a) != NULL);
    d_value_set_integer(d_value_list_at(&a,
                                        1u),
                        5);
    d_value_set_integer(d_value_list_at(&a,
                                        0u),
                        0);
    d_value_set_integer(d_value_list_at(&b,
                                        1u),
                        0);
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));

    d_value_set_extern(&a,
                       &host_a);
    d_value_set_extern(&b,
                       &host_a);
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));
    d_value_set_extern(&b,
                       &host_b);
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));

    D_TEST_EXPECT(!d_value_equal(NULL,
                                 &b));

    d_value_clear(&a);
    d_value_clear(&b);

    return true;
}

/*
d_tests_dvalue_equal_records
  Tables compared.
  Tests the following:
  - the same keys in another order: d_value_equal and the flag say no, the
    walk without the flag says yes
  - a key missing, or one more, differs either way
  - the same keys with a value different differs either way
*/
bool
d_tests_dvalue_equal_records(void)
{
    struct dj_value a;  // filled before it is read
    d_value_init(&a);
    struct dj_value b;  // filled before it is read
    d_value_init(&b);
    D_TEST_REQUIRE(d_value_set_table(&a));
    D_TEST_REQUIRE(d_value_set_table(&b));

    d_value_set_integer(d_value_table_insert(&a,
                                             "x",
                                             1u),
                        1);
    d_value_set_integer(d_value_table_insert(&a,
                                             "y",
                                             1u),
                        2);
    d_value_set_integer(d_value_table_insert(&b,
                                             "y",
                                             1u),
                        2);
    d_value_set_integer(d_value_table_insert(&b,
                                             "x",
                                             1u),
                        1);

    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == 1);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     D_VALUE_EQUAL_RECORD_ORDERED) == 0);

    d_value_set_integer(d_value_table_insert(&b,
                                             "z",
                                             1u),
                        3);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == 0);
    d_value_set_integer(d_value_table_insert(&a,
                                             "w",
                                             1u),
                        3);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == 0);

    D_TEST_EXPECT(d_value_table_delete(&a,
                                       "w",
                                       1u));
    d_value_set_integer(d_value_table_insert(&a,
                                             "z",
                                             1u),
                        4);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == 0);
    d_value_set_integer(d_value_table_find(&a,
                                           "z",
                                           1u),
                        3);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == 1);

    d_value_clear(&a);
    d_value_clear(&b);

    return true;
}

/*
d_tests_dvalue_equal_with_rule
  A language's rule.
  Tests the following:
  - [1, [2.0], {"k": true}] equals [1.0, [2], {"k": true}] by number
  - records with the rule: keys in another order, values equal by number
  - the rule is never asked about two lists or two tables, nor about values
    of lists whose lengths differ
  - a list against a number is the rule's to answer: here -1
*/
bool
d_tests_dvalue_equal_with_rule(void)
{
    struct dj_value* inner = NULL;
    size_t           asked = 0u;

    struct dj_value a;  // filled before it is read
    d_value_init(&a);
    struct dj_value b;  // filled before it is read
    d_value_init(&b);
    D_TEST_REQUIRE( (d_value_set_list(&a)) &&
                    (d_value_set_list(&b)) );

    d_value_set_integer(d_value_list_push(&a),
                        1);
    D_TEST_REQUIRE( ((inner = d_value_list_push(&a)) != NULL) &&
                    (d_tests_dvalue_nest(inner,
                                         1u,
                                         2)) );
    D_TEST_REQUIRE( ((inner = d_value_list_push(&a)) != NULL) &&
                    (d_value_set_table(inner)) );
    d_value_set_boolean(d_value_table_insert(inner,
                                             "k",
                                             1u),
                        true);

    d_value_set_real(d_value_list_push(&b),
                     1.0);
    D_TEST_REQUIRE( ((inner = d_value_list_push(&b)) != NULL) &&
                    (d_value_set_list(inner)) );
    d_value_set_real(d_value_list_push(inner),
                     2.0);
    D_TEST_REQUIRE( ((inner = d_value_list_push(&b)) != NULL) &&
                    (d_value_set_table(inner)) );
    d_value_set_boolean(d_value_table_insert(inner,
                                             "k",
                                             1u),
                        true);

    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_numeric,
                                     &asked,
                                     D_VALUE_EQUAL_RECORD_ORDERED) == 1);
    D_TEST_EXPECT(asked == 3u);

    // lengths differ: no pair is asked
    asked = 0u;
    d_value_set_integer(d_value_list_push(&b),
                        4);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_numeric,
                                     &asked,
                                     0u) == 0);
    D_TEST_EXPECT(asked == 0u);

    // a list against a number
    d_value_set_integer(d_value_list_push(&a),
                        4);
    d_value_set_integer(d_value_list_at(&a,
                                        1u),
                        2);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_numeric,
                                     NULL,
                                     0u) == -1);

    // records: another order, equal by number
    D_TEST_REQUIRE( (d_value_set_table(&a)) &&
                    (d_value_set_table(&b)) );
    d_value_set_integer(d_value_table_insert(&a,
                                             "p",
                                             1u),
                        1);
    d_value_set_real(d_value_table_insert(&a,
                                          "q",
                                          1u),
                     0.5);
    d_value_set_real(d_value_table_insert(&b,
                                          "q",
                                          1u),
                     0.5);
    d_value_set_real(d_value_table_insert(&b,
                                          "p",
                                          1u),
                     1.0);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_numeric,
                                     NULL,
                                     0u) == 1);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_numeric,
                                     NULL,
                                     D_VALUE_EQUAL_RECORD_ORDERED) == 0);

    d_value_clear(&a);
    d_value_clear(&b);

    return true;
}

/*
d_tests_dvalue_equal_with_refused
  What a comparison refuses.
  Tests the following:
  - a rule that answers 7, or -3, ends it with -1
  - a rule's 0 ends it with 0, its 1 goes on
  - no value, on either side, is -1
*/
bool
d_tests_dvalue_equal_with_refused(void)
{
    int answer = 7;

    struct dj_value a;  // filled before it is read
    d_value_init(&a);
    struct dj_value b;  // filled before it is read
    d_value_init(&b);
    d_value_set_integer(&a,
                        1);
    d_value_set_integer(&b,
                        1);

    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_answers,
                                     &answer,
                                     0u) == -1);
    answer = -3;
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_answers,
                                     &answer,
                                     0u) == -1);
    answer = 0;
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_answers,
                                     &answer,
                                     0u) == 0);
    answer = 1;
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     d_tests_dvalue_answers,
                                     &answer,
                                     0u) == 1);

    D_TEST_EXPECT(d_value_equal_with(NULL,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == -1);
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     NULL,
                                     NULL,
                                     NULL,
                                     0u) == -1);

    d_value_clear(&a);
    d_value_clear(&b);

    return true;
}
