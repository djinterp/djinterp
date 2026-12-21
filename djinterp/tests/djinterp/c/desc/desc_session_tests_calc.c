/*******************************************************************************
* djinterp [desc]                                      desc_session_tests_calc.c
*
*   Sums in sentences tested (desc_calc.h; the parser plan's step 6): a sum
* reads where a number stands, as (calc TREE) in expr's operator names, each
* operator binding as desc says, an explicit form's operands a list with or
* without its serial comma, a group closed by its comma or by where its sum
* ends; a sum ends at the first word it cannot go on with; it counts, its
* noun agreeing with its value; the parser and the chart reader, kept as its
* oracle, read sums alike; its value is worked out exactly, or why it has none
* is said; desc says a sum without leaning on which operator binds first, or,
* in the written style, where written math does; and what desc says of a sum
* reads back as the same sum, a run of sums made at random.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_calc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // sessions
#include "../../../../inc/djinterp/c/desc/desc_en.h"       // English
#include "../../../../inc/djinterp/c/container/stack/min_stack_desc.h"  // push
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t,
                                                       // uint32_t


//==============================================================================
// 1.  READING
//==============================================================================

struct dj_tests_desc_calc_read
{
    const char* said;
    const char* meaning;
};

// each sentence, and the meaning it reads, first
static const struct dj_tests_desc_calc_read
    dj_internal_tests_desc_calc_reads[] =
{
    { "push 2 plus 3", "(command (clause push (obj (calc (+ 2 3)))))" },
    { "push 2 plus 3 times 4",
      "(command (clause push (obj (calc (+ 2 (* 3 4))))))" },
    { "push 2 times 3 plus 4",
      "(command (clause push (obj (calc (+ (* 2 3) 4)))))" },
    { "push the sum of 3, 4 and 5",
      "(command (clause push (obj (calc (+ 3 4 5)))))" },
    { "push the sum of 3, 4, and 5",
      "(command (clause push (obj (calc (+ 3 4 5)))))" },
    { "push the product of the sum of 2 and 3 and 4",
      "(command (clause push (obj (calc (* (+ 2 3) 4)))))" },
    { "push the quantity 2 plus 3, to the power of 2",
      "(command (clause push (obj (calc (^ (+ 2 3) 2)))))" },
    { "push 2 to the power of 3 to the power of 2",
      "(command (clause push (obj (calc (^ 2 (^ 3 2))))))" },
    { "push 7 modulo 3", "(command (clause push (obj (calc (% 7 3)))))" },
    { "push two plus three",
      "(command (clause push (obj (calc (+ 2 3)))))" },
    { "push 2 + 3 * 4",
      "(command (clause push (obj (calc (+ 2 (* 3 4))))))" },
    { "push 2.5 times 4", "(command (clause push (obj (calc (* 2.5 4)))))" },
    { "push minus the sum of 2 and 3",
      "(command (clause push (obj (calc (neg (+ 2 3))))))" },
    { "push the negative of the sum of 2 and 3",
      "(command (clause push (obj (calc (neg (+ 2 3))))))" },
    { "push minus 5", "(command (clause push (obj -5)))" },
    { "push negative 5", "(command (clause push (obj -5)))" },
    { "push 10 divided by 2 onto the stack",
      "(command (clause push (obj (calc (/ 10 2))) "
      "(onto (np stack (det the)))))" },
    { "push 2 plus 3 and 4",
      "(command (clause push (obj (and (calc (+ 2 3)) 4))))" },
    { "push the sum of 2 and 3 and 4",
      "(command (clause push (obj (and (calc (+ 2 3)) 4))))" },
    { "push the difference between 5 and 3",
      "(command (clause push (obj (calc (- 5 3)))))" },
    { "pop 2 plus 1 numbers",
      "(command (clause pop (obj (np number (num (calc (+ 2 1)))))))" },
    { NULL, NULL }
};

/**
 * @brief The meanings a session reads a sentence to, in order, joined by " | ".
 *
 * @param[in,out] _session  the session that reads it.
 * @param[in]     _said     the sentence.
 * @param[out]    _out      the meanings, as s-expressions; cut at _size.
 * @param[in]     _size     _out's size, in bytes.
 * @return the reading's status.
 */
static int
d_internal_tests_desc_calc_meanings(
    struct dj_desc* _session,
    const char*     _said,
    char*           _out,
    size_t          _size
)
{
    struct dj_desc_report   report = { 0 };
    char                    one[512] = { 0 };
    size_t                  at = 0;

    const int status = d_desc_read(_session,
                                   _said,
                                   strlen(_said),
                                   &report);
    _out[0] = '\0';

    // each reading, while there is room
    for (unsigned k = 0;
         ( (k < report.count) &&
           (at + 1u < _size) );
         ++k)
    {
        (void)d_desc_term_write(_session,
                                report.readings[k].meaning,
                                one,
                                sizeof(one));
        at += (size_t)snprintf(_out + at,
                               _size - at,
                               "%s%s",
                               (k != 0u) ? " | " : "",
                               one);
    }

    return status;
}

/*
d_tests_desc_calc_read
  A sum reads where a number stands, as (calc TREE): each operator binding
as desc says, a power from the right; an explicit form's operands a list,
its serial comma or none; a group; the marks of written math; a sign word
before a number that number's own; a sum ending at the first word it cannot
go on with, so that a list or a phrase follows it; and a sum that counts,
its noun agreeing with its value. Read by the parser and by the chart
reader alike.
  Tests the following:
  - a sum reads where a number stands, as (calc TREE), by the parser and the
    chart reader alike
  - a sum that does not end whole is not read, and the longest part that does is
*/
static void
d_tests_desc_calc_read(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*             session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc*   stack   = d_min_stack_desc_new(session);
    struct dj_desc_report       report = { 0 };
    char                        parser[2048] = { 0 };
    char                        chart[2048] = { 0 };
    int                         first = 0;
    int                         second = 0;

    (void)d_test_suite_test(_suite,
                            "a sum reads where a number stands, as "
                            "(calc TREE), by the parser and the chart "
                            "reader alike");
    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (stack != NULL) ));

    // each sentence and what it reads as
    for (size_t i = 0;
         ( (stack != NULL) &&
           (dj_internal_tests_desc_calc_reads[i].said != NULL) );
         ++i)
    {
        (void)d_desc_set_reader(session,
                                D_DESC_READER_GLR);
        first = d_internal_tests_desc_calc_meanings(
                    session,
                    dj_internal_tests_desc_calc_reads[i].said,
                    parser,
                    sizeof(parser));
        (void)d_desc_set_reader(session,
                                D_DESC_READER_CHART);
        second = d_internal_tests_desc_calc_meanings(
                     session,
                     dj_internal_tests_desc_calc_reads[i].said,
                     chart,
                     sizeof(chart));

        // the first meaning is the one meant; the oracle reads them all alike
        D_TEST_CHECK(_suite,
                     ( (first == D_DESC_OK) &&
                       (strncmp(parser,
                                dj_internal_tests_desc_calc_reads[i].meaning,
                                strlen(dj_internal_tests_desc_calc_reads[i]
                                           .meaning)) == 0) ));
        D_TEST_CHECK_TEXT(_suite,
                          dj_internal_tests_desc_calc_reads[i].said,
                          d_test_text_cstr(parser),
                          d_test_text_cstr(chart));
        D_TEST_CHECK(_suite,
                     first == second);
    }

    (void)d_desc_set_reader(session,
                            D_DESC_READER_GLR);
    (void)d_test_suite_test(_suite,
                            "a sum that does not end whole is not "
                            "read, and the longest part that does is");
    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (d_desc_read(session,
                                "push 2 plus",
                                11u,
                                &report) == D_DESC_NO_READING) ));
    // the sum first; "the quantity" named by its value reads after it, at a
    // cost (DS97 A)
    D_TEST_CHECK(_suite,
                 ( (session != NULL)  &&
                   (d_internal_tests_desc_calc_meanings(
                       session,
                       "push the quantity 2 plus 3 to the "
                       "power of 2",
                       parser,
                       sizeof(parser)) ==
                    D_DESC_OK)        &&
                   (strncmp(parser,
                            "(command (clause push (obj (calc "
                            "(+ 2 (^ 3 2)))))) | ",
                            strlen("(command (clause push (obj (calc "
                                   "(+ 2 (^ 3 2)))))) | ")) == 0) ));

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}


//==============================================================================
// 2.  VALUES
//==============================================================================

struct dj_tests_desc_calc_value
{
    const char*   term;
    int           status;
    int64_t       digits;
    int           exponent;
};

static const struct dj_tests_desc_calc_value
    dj_internal_tests_desc_calc_values[] =
{
    { "(calc (+ 2 3))",                   D_DESC_CALC_EXACT,         5,  0 },
    { "(calc (+ 2 (* 3 4)))",             D_DESC_CALC_EXACT,        14,  0 },
    { "(calc (+ 3 4 5))",                 D_DESC_CALC_EXACT,        12,  0 },
    { "(calc (- 3 5))",                   D_DESC_CALC_EXACT,        -2,  0 },
    { "(calc (/ 10 4))",                  D_DESC_CALC_EXACT,        25, -1 },
    { "(calc (/ 1 8))",                   D_DESC_CALC_EXACT,       125, -3 },
    { "(calc (+ 1.5 1.5))",               D_DESC_CALC_EXACT,         3,  0 },
    { "(calc (* 2.5 4))",                 D_DESC_CALC_EXACT,        10,  0 },
    { "(calc (% 7 3))",                   D_DESC_CALC_EXACT,         1,  0 },
    { "(calc (% -7 3))",                  D_DESC_CALC_EXACT,         2,  0 },
    { "(calc (% 7 -3))",                  D_DESC_CALC_EXACT,        -2,  0 },
    { "(calc (^ 2 10))",                  D_DESC_CALC_EXACT,      1024,  0 },
    { "(calc (^ 2 -2))",                  D_DESC_CALC_EXACT,        25, -2 },
    { "(calc (^ 0 0))",                   D_DESC_CALC_EXACT,         1,  0 },
    { "(calc (^ 10 30))",                 D_DESC_CALC_EXACT,         1, 30 },
    { "(calc (neg (+ 2 3)))",             D_DESC_CALC_EXACT,        -5,  0 },
    { "(calc (* 123456789 987654321))",   D_DESC_CALC_EXACT,
      (int64_t)121932631112635269LL,                                     0 },
    { "2.50",                             D_DESC_CALC_EXACT,       250, -2 },
    { "(calc (/ 1 3))",                   D_DESC_CALC_NOT_EXACT,     0,  0 },
    { "(calc (^ 2 0.5))",                 D_DESC_CALC_NOT_EXACT,     0,  0 },
    { "(calc (/ 1 0))",                   D_DESC_CALC_UNDEFINED,     0,  0 },
    { "(calc (% 1 0))",                   D_DESC_CALC_UNDEFINED,     0,  0 },
    { "(calc (^ 0 -1))",                  D_DESC_CALC_UNDEFINED,     0,  0 },
    { "(calc (* 1234567891 9876543211))", D_DESC_CALC_TOO_BIG,       0,  0 },
    { "(calc (+ 1))",                     D_DESC_CALC_NOT_A_SUM,     0,  0 },
    { "(calc (neg 1 2))",                 D_DESC_CALC_NOT_A_SUM,     0,  0 },
    { "(calc (sqrt 4))",                  D_DESC_CALC_NOT_A_SUM,     0,  0 },
    { "(np number)",                      D_DESC_CALC_NOT_A_SUM,     0,  0 },
    { NULL,                               0,                         0,  0 }
};

/*
d_tests_desc_calc_value
  A sum's value worked out exactly, in as few digits as say it, a number's
its own as written; and why there is none: a decimal that never ends, a
division by 0, more digits than 18, or not a sum at all.
  Tests the following:
  - a sum's value is worked out exactly, or why it has none is said
*/
static void
d_tests_desc_calc_value(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*              session = d_desc_new(&dj_desc_en);
    const struct dj_desc_term*   term = NULL;
    struct dj_desc_number        value = { 0 };

    (void)d_test_suite_test(_suite,
                            "a sum's value is worked out exactly, "
                            "or why it has none is said");
    D_TEST_CHECK(_suite,
                 session != NULL);

    // each sum and its value
    for (size_t i = 0;
         ( (session != NULL) &&
           (dj_internal_tests_desc_calc_values[i].term != NULL) );
         ++i)
    {
        term = d_desc_term_read(
                   session,
                   dj_internal_tests_desc_calc_values[i].term,
                   strlen(dj_internal_tests_desc_calc_values[i].term));
        memset(&value,
               0,
               sizeof(value));
        const int status = d_desc_calc_value(session,
                                             term,
                                             &value);
        D_TEST_CHECK(_suite,
                     status == dj_internal_tests_desc_calc_values[i].status);

        // exact: the value it must have
        if (status == D_DESC_CALC_EXACT)
        {
            D_TEST_CHECK(_suite,
                         ( (value.digits ==
                            dj_internal_tests_desc_calc_values[i].digits) &&
                           ((int)value.exponent ==
                            dj_internal_tests_desc_calc_values[i].exponent) ));
        }
    }

    D_TEST_CHECK(_suite,
                 ( (session != NULL)                        &&
                   (d_desc_calc_is(session,
                                   d_desc_term_read(session,
                                                    "(calc (+ 2 3))",
                                                    14u)))  &&
                   (!d_desc_calc_is(session,
                                    d_desc_term_read(session,
                                                     "5",
                                                     1u))) ));
    D_TEST_CHECK(_suite,
                 d_desc_calc_value(NULL,
                                   NULL,
                                   &value) ==
                 D_DESC_CALC_NOT_A_SUM);

    d_desc_free(session);

    return;
}


//==============================================================================
// 3.  SAYING
//==============================================================================

struct dj_tests_desc_calc_said
{
    const char*   term;
    unsigned      sums;
    const char*   written;
};

static const struct dj_tests_desc_calc_said
    dj_internal_tests_desc_calc_saids[] =
{
    { "(+ 2 3)",             D_DESC_SUMS_PLAIN, "Push 2 plus 3." },
    { "(+ 2 (* 3 4))",       D_DESC_SUMS_PLAIN,
      "Push 2 plus the product of 3 and 4." },
    { "(+ (* 2 3) 4)",       D_DESC_SUMS_PLAIN, "Push 2 times 3 plus 4." },
    { "(* (+ 2 3) 4)",       D_DESC_SUMS_PLAIN,
      "Push the product of 2 plus 3 and 4." },
    { "(- 2 (- 3 4))",       D_DESC_SUMS_PLAIN,
      "Push 2 minus the difference between 3 and 4." },
    { "(+ 3 4 5)",           D_DESC_SUMS_PLAIN,
      "Push the sum of 3, 4, and 5." },
    { "(* 2 (^ 3 2))",       D_DESC_SUMS_PLAIN,
      "Push 2 times 3 to the power of 2." },
    { "(^ (+ 2 3) 2)",       D_DESC_SUMS_PLAIN,
      "Push the quantity 2 plus 3, to the power of 2." },
    { "(neg (+ 2 3))",       D_DESC_SUMS_PLAIN,
      "Push the negative of the sum of 2 and 3." },
    { "(neg (% 7 3))",       D_DESC_SUMS_PLAIN,
      "Push the negative of the quantity 7 modulo 3." },
    { "(+ 2 (* 3 4))",       D_DESC_SUMS_WRITTEN, "Push 2 plus 3 times 4." },
    { "(* (+ 2 3) 4)",       D_DESC_SUMS_WRITTEN,
      "Push the product of 2 plus 3 and 4." },
    { "(+ 2 (^ (+ 1 2) 2))", D_DESC_SUMS_WRITTEN,
      "Push 2 plus the quantity 1 plus 2, to the power of 2." },
    { NULL,                  0u,                NULL }
};

/*
d_tests_desc_calc_say
  A sum said, plain: an operation inside another in its explicit form, a
power of two numbers as a number, a group where nothing else holds it, its
comma left out where the sentence's mark follows; written: leaning on which
operator binds first where written math does. Each reads back as itself.
  Tests the following:
  - a sum is said without leaning on which operator binds first, or where
    written math does, and reads back as itself
*/
static void
d_tests_desc_calc_say(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*              session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc*    stack   = d_min_stack_desc_new(session);
    struct dj_desc_style         style = { 0 };
    struct dj_desc_report        report = { 0 };
    char                         meaning[512] = { 0 };
    char                         said[512] = { 0 };
    char                         back[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a sum is said without leaning on which "
                            "operator binds first, or where written math "
                            "does, and reads back as itself");
    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (stack != NULL) ));

    // each sum and how it is said
    for (size_t i = 0;
         ( (stack != NULL) &&
           (dj_internal_tests_desc_calc_saids[i].term != NULL) );
         ++i)
    {
        (void)snprintf(meaning,
                       sizeof(meaning),
                       "(command (clause push (obj (calc %s))))",
                       dj_internal_tests_desc_calc_saids[i].term);
        d_desc_style_init(&style);
        style.sums = (uint8_t)dj_internal_tests_desc_calc_saids[i].sums;
        const struct dj_desc_term* term = d_desc_term_read(session,
                                                           meaning,
                                                           strlen(meaning));
        (void)d_desc_say(session,
                         term,
                         &style,
                         said,
                         sizeof(said));
        D_TEST_CHECK_TEXT(_suite,
                          dj_internal_tests_desc_calc_saids[i].term,
                          d_test_text_cstr(said),
                          d_test_text_cstr(dj_internal_tests_desc_calc_saids[i]
                                               .written));
        back[0] = '\0';

        // the sentence read back
        if ( (d_desc_read(session,
                          said,
                          strlen(said),
                          &report) ==
              D_DESC_OK) &&
             (report.count != 0u) )
        {
            (void)d_desc_term_write(session,
                                    report.readings[0].meaning,
                                    back,
                                    sizeof(back));
        }

        D_TEST_CHECK_TEXT(_suite,
                          said,
                          d_test_text_cstr(back),
                          d_test_text_cstr(meaning));
    }

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}


//==============================================================================
// 4.  THE ROUND TRIP
//==============================================================================

// a run of sums made at random from one seed, the same each run
struct dj_tests_desc_calc_random
{
    uint32_t state;
};

/**
 * @brief The next of a seeded generator's numbers, below _n.
 *
 * @param[in,out] _r  the generator.
 * @param[in]     _n  the bound; above 0.
 * @return the number, from 0 to _n - 1.
 */
static unsigned
d_internal_tests_desc_calc_next(
    struct dj_tests_desc_calc_random* _r,
    unsigned                          _n
)
{
    _r->state = _r->state * 1103515245u + 12345u;

    return (unsigned)((_r->state >> 16) % _n);
}

/**
 * @brief A sum at most _depth operators deep, as its s-expression.
 *
 * @param[in,out] _r      the generator the sum is made from.
 * @param[out]    _out    the sum.
 * @param[in]     _size   _out's size, in bytes.
 * @param[in]     _depth  the most operators deep it goes.
 *
 * Its operators + - * / % ^, + and * of three now and then, a sign before a
 * sum; its numbers small, now and then a half or negative.
 */
static void
d_internal_tests_desc_calc_tree(
    struct dj_tests_desc_calc_random* _r,
    char*                             _out,
    size_t                            _size,
    unsigned                          _depth
)
{
    static const char* const   ops[] = { "+", "-", "*", "/", "%", "^",
                                         "neg" };
    size_t                     at = strlen(_out);
    unsigned                   op = 0u;
    unsigned                   i = 0u;

    // at the deepest, or by chance: a number
    if ( (_depth == 0u) ||
         (d_internal_tests_desc_calc_next(_r,
                                          4u) == 0u) )
    {
        op = d_internal_tests_desc_calc_next(_r,
                                             10u);
        (void)snprintf(_out + at,
                       _size - at,
                       (op == 0u) ? "%u.5" : (op == 1u) ? "-%u" : "%u",
                       (op == 1u) ? 1u + d_internal_tests_desc_calc_next(_r,
                                                                         9u)
                                  : d_internal_tests_desc_calc_next(_r,
                                                                    13u));

        return;
    }

    op    = d_internal_tests_desc_calc_next(_r,
                                            7u);
    unsigned count = ( ( (op == 0u) ||
                         (op == 2u) ) &&
                       (d_internal_tests_desc_calc_next(_r,
                                                        4u) == 0u) )
                         ? 3u
                         : (op == 6u) ? 1u : 2u;
    (void)snprintf(_out + at,
                   _size - at,
                   "(%s",
                   ops[op]);

    // each operand
    for (i = 0; i < count; ++i)
    {
        at = strlen(_out);
        (void)snprintf(_out + at,
                       _size - at,
                       " ");

        // a sign is before a sum, never a number: it is that number's
        if (op == 6u)
        {
            (void)snprintf(_out + at + 1u,
                           _size - at - 1u,
                           "(+ 1 ");
            d_internal_tests_desc_calc_tree(_r,
                                            _out,
                                            _size,
                                            _depth - 1u);
            at = strlen(_out);
            (void)snprintf(_out + at,
                           _size - at,
                           ")");
        }
        else
        {
            d_internal_tests_desc_calc_tree(_r,
                                            _out,
                                            _size,
                                            _depth - 1u);
        }
    }

    at = strlen(_out);
    (void)snprintf(_out + at,
                   _size - at,
                   ")");

    return;
}

/*
d_tests_desc_calc_trip
  What desc says of a sum reads back as the same sum: 100 sums made at
random a depth, one and two operators deep, said in each style, numbers in
digits and in words, every one read back to the meaning it was said from.
  Tests the following:
  - what desc says of a sum reads back as the same sum, 800 made at random
*/
static void
d_tests_desc_calc_trip(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*                    session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc*          stack   = d_min_stack_desc_new(session);
    struct dj_tests_desc_calc_random   random = { 0 };
    struct dj_desc_style               style = { 0 };
    struct dj_desc_report              report = { 0 };
    char                               sum[1024] = { 0 };
    char                               meaning[1200] = { 0 };
    char                               said[2048] = { 0 };
    char                               back[1200] = { 0 };
    unsigned                           same  = 0u;
    unsigned                           total = 0u;
    unsigned                           made = 0u;
    unsigned                           i = 0u;

    (void)d_test_suite_test(_suite,
                            "what desc says of a sum reads back as "
                            "the same sum, 800 made at random");
    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (stack != NULL) ));
    random.state = 2026u;

    // each mode of saying sums
    for (unsigned mode = 0;
         ( (stack != NULL) &&
           (mode < 4u) );
         ++mode)
    {
        // random sums, up to 200 made
        for (i = 0, made = 0u;
             ( (made < 200u) &&
               (i < 2000u) );
             ++i)
        {
            sum[0] = '\0';
            d_internal_tests_desc_calc_tree(&random,
                                            sum,
                                            sizeof(sum),
                                            1u + (i % 2u));

            // a number alone is no sum
            if (sum[0] != '(')
            {
                continue;
            }

            ++made;

            (void)snprintf(meaning,
                           sizeof(meaning),
                           "(command (clause push (obj (calc %s))))",
                           sum);
            d_desc_style_init(&style);
            style.sums   = (uint8_t)(mode & 1u);
            style.values = (mode & 2u) ? D_DESC_NUMBERS_WORDS
                                       : D_DESC_NUMBERS_DIGITS;
            const struct dj_desc_term* term = d_desc_term_read(session,
                                                               meaning,
                                                               strlen(meaning));
            ++total;

            // a sum that cannot be said, or does not read back
            if ( (term == NULL)  ||
                 (d_desc_say(session,
                             term,
                             &style,
                             said,
                             sizeof(said)) ==
                  0u)            ||
                 (d_desc_read(session,
                              said,
                              strlen(said),
                              &report) !=
                  D_DESC_OK)     ||
                 (report.count == 0u) )
            {
                continue;
            }

            (void)d_desc_term_write(session,
                                    report.readings[0].meaning,
                                    back,
                                    sizeof(back));
            same += (strcmp(back,
                            meaning) == 0) ? 1u : 0u;
        }
    }

    D_TEST_CHECK(_suite,
                 ( (total == 800u) &&
                   (same == total) ));

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}


//==============================================================================
// 5.  THE SECTION
//==============================================================================

/*
d_tests_desc_calc
  The sums' section of the suite.
  Tests the following:
  - d_tests_desc_calc_read
  - d_tests_desc_calc_value
  - d_tests_desc_calc_say
  - d_tests_desc_calc_trip
*/
void
d_tests_desc_calc(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_calc");
    d_tests_desc_calc_read(_suite);
    d_tests_desc_calc_value(_suite);
    d_tests_desc_calc_say(_suite);
    d_tests_desc_calc_trip(_suite);

    return;
}
