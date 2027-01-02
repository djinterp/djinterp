/*******************************************************************************
* djinterp [tools]                                               desc_gen_pack.c
*
*   desc_gen's C for one language, as gen_desc.py wrote it: its pack,
* desc_<tag>_data.c - its feature names and layout, its forms and the
* morphology's tables, the tables its functions read, its messages, its core
* lexicon and grammar as lines, and the language itself; the tables its
* functions read, declared (desc_<tag>_data.h); and its word form's
* questions (desc_<tag>_elicit_data.c).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_pack.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <ctype.h>   // isalpha, isspace
#include <string.h>  // strchr, strcmp, strlen


/*
TABLE OF CONTENTS
=================
1.  PIECES
2.  THE MORPHOLOGY
3.  THE PACK
4.  ITS TABLES DECLARED, AND ITS QUESTIONS
*/


//==============================================================================
// 1.  PIECES
//==============================================================================

// D_DESC_GEN_RES
//   constant: where the languages are, under the root.
#define D_DESC_GEN_RES "res/desc"

// dj_internal_desc_gen_pack
//   struct: what writing a language's pack needs: the run, the data, the
// language, its prefix and tag in capitals, and the text.
struct dj_internal_desc_gen_pack
{
    struct dj_desc_gen*            gen;
    const struct dj_desc_gen_data* data;
    const struct dj_desc_gen_lang* lang;
    const char*                    p;
    const char*                    tag;
    struct dj_desc_gen_text*       out;
};

/**
 * @brief A category's name in capitals.
 *
 * @param[in,out] _gen       the run's memory.
 * @param[in]     _category  the category.
 * @return the name, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_category(
    struct dj_desc_gen* _gen,
    const char*         _category
)
{
    return d_desc_gen_upper(_gen,
                            _category,
                            "a category");
}

/**
 * @brief A form's features, named ("pres.3.sg"), as C: each value's
 *        constant, joined by " | "; "0u" for none.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the dimensions.
 * @param[in]     _spec  the features.
 * @return the C, or NULL for a value no dimension has or no memory, said.
 */
static
const char*
d_internal_desc_gen_features(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const char*                    _spec
)
{
    struct dj_desc_gen_text out  = { NULL, 0u, 0u, 0u };
    const char*             at   = _spec;
    int                     held = 0;

    // none: 0u
    if (_spec[0] == '\0')
    {
        return "0u";
    }

    // each value, to each "."
    while (held == 0)
    {
        const char* const dot  = strchr(at,
                                        '.');
        const size_t      size = (dot != NULL) ? (size_t)(dot - at)
                                               : strlen(at);
        const char*       id   = NULL;
        size_t            d    = 0u;
        size_t            v    = 0u;

        // the value, the last dimension's of that name
        for (d = 0u; d < _data->dims.count; ++d)
        {
            const struct dj_desc_gen_dim* const dim = d_desc_gen_dim(_data,
                                                                     d);

            // each of its values
            for (v = 0u; v < dim->values.count; ++v)
            {
                const struct dj_desc_gen_value* const value =
                    (const struct dj_desc_gen_value*)d_desc_gen_at(&dim->values,
                                                                   v);

                id = ( (strlen(value->name) == size) &&
                       (strncmp(value->name,
                                at,
                                size) == 0) ) ? value->ident : id;
            }
        }

        // none: said
        held = (id != NULL)
                   ? d_desc_gen_format(_gen,
                                       &out,
                                       (at > _spec) ? " | D_DESC_FEATURE_%s"
                                                    : "D_DESC_FEATURE_%s",
                                       id)
                   : d_desc_gen_fail(_gen,
                                     "a form's features name %.*s, which no "
                                     "dimension has",
                                     (int)size,
                                     at);

        // the last: done
        if (dot == NULL)
        {
            break;
        }

        at = dot + 1;
    }

    return (held == 0) ? out.data : NULL;
}

/**
 * @brief Puts a NULL-ended table of string literals: its declaration, its
 *        braces, and its literals packed into lines.
 *
 * @param[in,out] _pack   the writing.
 * @param[in]     _head   the declaration's line.
 * @param[in]     _items  the texts.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_table(
    struct dj_internal_desc_gen_pack* _pack,
    const char*                       _head,
    const struct dj_desc_gen_array*   _items
)
{
    int held = d_desc_gen_line(_pack->gen,
                               _pack->out,
                               "");

    held = (held == 0) ? d_desc_gen_line(_pack->gen,
                                         _pack->out,
                                         "%s\n{",
                                         _head)
                       : -1;
    _pack->out->lines += 1u;
    held = (held == 0) ? d_desc_gen_c_strings(_pack->gen,
                                              _pack->out,
                                              _items,
                                              1)
                       : -1;

    return (held == 0) ? d_desc_gen_line(_pack->gen,
                                         _pack->out,
                                         "};")
                       : -1;
}

/**
 * @brief Puts a NULL-ended table of a text's lines, one literal a line.
 *
 * @param[in,out] _pack   the writing.
 * @param[in]     _head   the declaration's line.
 * @param[in]     _lines  the lines (const char*).
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_line_table(
    struct dj_internal_desc_gen_pack* _pack,
    const char*                       _head,
    const struct dj_desc_gen_array*   _lines
)
{
    size_t i    = 0u;
    int    held = d_desc_gen_line(_pack->gen,
                                  _pack->out,
                                  "%s\n{",
                                  _head);

    // each line, a literal
    for (i = 0u;
         ( (held == 0) &&
           (i < _lines->count) );
         ++i)
    {
        held = d_desc_gen_line(_pack->gen,
                               _pack->out,
                               "    %s,",
                               d_desc_gen_c_string(_pack->gen,
                                                   d_desc_gen_str(_lines,
                                                                  i)));
    }

    return (held == 0) ? d_desc_gen_line(_pack->gen,
                                         _pack->out,
                                         "    NULL\n};")
                       : -1;
}


//==============================================================================
// 2.  THE MORPHOLOGY
//==============================================================================

/**
 * @brief A morphology's classes, lists and heads.
 *
 * @param[in,out] _gen    the run.
 * @param[in,out] _out    the text.
 * @param[in]     _p      the language's prefix.
 * @param[in]     _rules  the morphology.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_classes(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_text*        _out,
    const char*                     _p,
    const struct dj_desc_gen_rules* _rules
)
{
    size_t i    = 0u;
    size_t k    = 0u;
    int    held = d_desc_gen_line(_gen,
                                  _out,
                                  "// letter classes: a pattern's byte k (1 "
                                  "to 31) is class k\nstatic const struct "
                                  "dj_desc_letter_class %s_classes[] =\n{",
                                  _p);

    // each class
    for (i = 0u;
         ( (held == 0) &&
           (i < _rules->classes.count) );
         ++i)
    {
        const struct dj_desc_gen_class* const klass =
            (const struct dj_desc_gen_class*)d_desc_gen_at(&_rules->classes,
                                                           i);

        held = d_desc_gen_line(_gen,
                               _out,
                               "    { %s, %du },  // %s",
                               d_desc_gen_c_string(_gen,
                                                   klass->letters),
                               klass->complement,
                               klass->name);
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "    { NULL, 0u }\n};\n")
                       : -1;

    // each list, by name
    for (i = 0u;
         ( (held == 0) &&
           (i < _rules->lists.count) );
         ++i)
    {
        const struct dj_desc_gen_named* list = NULL;

        // the i-th by name: the one with i names before it
        for (k = 0u; k < _rules->lists.count; ++k)
        {
            size_t before = 0u;
            size_t j      = 0u;

            list = (const struct dj_desc_gen_named*)d_desc_gen_at(
                &_rules->lists,
                k);

            // how many names come before its
            for (j = 0u; j < _rules->lists.count; ++j)
            {
                before += (strcmp(((const struct dj_desc_gen_named*)
                                       d_desc_gen_at(&_rules->lists,
                                                     j))->name,
                                  list->name) < 0) ? 1u : 0u;
            }

            // the i-th
            if (before == i)
            {
                break;
            }
        }

        held = d_desc_gen_line(_gen,
                               _out,
                               "static const char* const %s_list_%s[] =\n{",
                               _p,
                               list->name);
        held = (held == 0) ? d_desc_gen_c_strings(_gen,
                                                  _out,
                                                  &list->words,
                                                  1)
                           : -1;
        held = (held == 0) ? d_desc_gen_line(_gen,
                                             _out,
                                             "};\n")
                           : -1;
    }

    return held;
}

/**
 * @brief The place of a category in the engine's order.
 *
 * @param[in] _category  the category.
 * @return the place.
 */
static
size_t
d_internal_desc_gen_category_place(
    const char* _category
)
{
    const char* const* const categories = d_desc_gen_categories();
    size_t                   i          = 0u;

    // each category, in order
    while ( (categories[i] != NULL) &&
            (strcmp(categories[i],
                    _category) != 0) )
    {
        ++i;
    }

    return i;
}

/**
 * @brief Whether a rule goes before another: by category, form, direction,
 *        then the order read.
 *
 * @param[in] _a       a rule.
 * @param[in] _a_read  its place in the order read.
 * @param[in] _b       another.
 * @param[in] _b_read  its place.
 * @return 1 where _a goes before _b.
 */
static
int
d_internal_desc_gen_rule_before(
    const struct dj_desc_gen_rule* _a,
    size_t                         _a_read,
    const struct dj_desc_gen_rule* _b,
    size_t                         _b_read
)
{
    const size_t a = d_internal_desc_gen_category_place(_a->category);
    const size_t b = d_internal_desc_gen_category_place(_b->category);

    // the category's order, then the form, then a lemma rule after, and an
    // other spelling's after that (DS173 A)
    if (a != b)
    {
        return (a < b) ? 1 : 0;
    }

    if (_a->form != _b->form)
    {
        return (_a->form < _b->form) ? 1 : 0;
    }

    if (_a->reverse != _b->reverse)
    {
        return (_a->reverse < _b->reverse) ? 1 : 0;
    }

    return (_a_read < _b_read) ? 1 : 0;
}

// dj_internal_desc_gen_span
//   struct: a rule line's span of the tests and steps: where its tests and
// steps start, and how many; set once its first rule is written.
struct dj_internal_desc_gen_span
{
    int    set;
    size_t t0;
    size_t tn;
    size_t s0;
    size_t sn;
};

// dj_internal_desc_gen_sorted
//   struct: the rules, ordered, and the spans of the tests and steps.
struct dj_internal_desc_gen_sorted
{
    size_t*                           order;
    struct dj_internal_desc_gen_span* spans;
    struct dj_desc_gen_array          tests;
    struct dj_desc_gen_array          args;
    struct dj_desc_gen_array          steps;
};

/**
 * @brief Puts a rule line's tests at the end of the ordered tests, each
 *        with its argument: its patterns' table, its list's, or NULL.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _p       the language's prefix.
 * @param[in]     _rule    the line's first rule.
 * @param[in,out] _sorted  the order and spans.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_span_tests(
    struct dj_desc_gen*                 _gen,
    const char*                         _p,
    const struct dj_desc_gen_rule*      _rule,
    struct dj_internal_desc_gen_sorted* _sorted
)
{
    size_t k    = 0u;
    int    held = 0;

    // each test, and its argument
    for (k = 0u;
         ( (held == 0) &&
           (k < _rule->tests->count) );
         ++k)
    {
        const struct dj_desc_gen_test* const test =
            (const struct dj_desc_gen_test*)d_desc_gen_at(_rule->tests,
                                                          k);
        struct dj_desc_gen_text arg = { NULL, 0u, 0u, 0u };
        const struct dj_desc_gen_test** const slot =
            (const struct dj_desc_gen_test**)d_desc_gen_push(_gen,
                                                             &_sorted->tests);

        held = (strcmp(test->kind,
                       "ENDS") == 0)
                   ? d_desc_gen_format(_gen,
                                       &arg,
                                       "%s_ends_%lu",
                                       _p,
                                       (unsigned long)(
                                           _sorted->tests.count - 1u))
               : (strcmp(test->kind,
                         "IN") == 0)
                   ? d_desc_gen_format(_gen,
                                       &arg,
                                       "%s_list_%s",
                                       _p,
                                       test->list)
                   : d_desc_gen_format(_gen,
                                       &arg,
                                       "NULL");
        held = ( (held == 0) &&
                 (slot != NULL) ) ? d_desc_gen_push_str(_gen,
                                                        &_sorted->args,
                                                        arg.data)
                                  : -1;

        // kept
        if (held == 0)
        {
            *slot = test;
        }
    }

    return held;
}

/**
 * @brief Orders a morphology's rules: by category, form, direction, then
 *        the order read, an even order kept.
 *
 * @param[in]  _rules  the morphology.
 * @param[out] _order  the rules' places, in order.
 */
static
void
d_internal_desc_gen_order_rules(
    const struct dj_desc_gen_rules* _rules,
    size_t*                         _order
)
{
    size_t i = 0u;
    size_t k = 0u;

    // each rule, put in order
    for (i = 0u; i < _rules->rules.count; ++i)
    {
        // moved up past each that goes after it
        for (k = i;
             ( (k > 0u) &&
               (d_internal_desc_gen_rule_before(d_desc_gen_at(&_rules->rules,
                                                              i),
                                                i,
                                                d_desc_gen_at(&_rules->rules,
                                                              _order[k - 1u]),
                                                _order[k - 1u]) != 0) );
             --k)
        {
            _order[k] = _order[k - 1u];
        }

        _order[k] = i;
    }

    return;
}

/**
 * @brief Orders the rules, each form's in the order read, and gives each
 *        rule line its span of the tests and steps where its first rule
 *        falls; each test's argument too: its patterns' table, its list's,
 *        or NULL.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _p       the language's prefix.
 * @param[in]     _rules   the morphology.
 * @param[out]    _sorted  the order and spans.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_sort_rules(
    struct dj_desc_gen*                 _gen,
    const char*                         _p,
    const struct dj_desc_gen_rules*     _rules,
    struct dj_internal_desc_gen_sorted* _sorted
)
{
    const size_t count = _rules->rules.count;
    size_t       i     = 0u;
    size_t       k     = 0u;
    int          held  = 0;

    _sorted->order = (size_t*)d_desc_gen_alloc(_gen,
                                               (count + 1u) * sizeof(size_t));
    _sorted->spans = (struct dj_internal_desc_gen_span*)d_desc_gen_alloc(
        _gen,
        (_rules->sources + 1u) * sizeof(struct dj_internal_desc_gen_span));
    d_desc_gen_array_init(&_sorted->tests,
                          sizeof(const struct dj_desc_gen_test*));
    d_desc_gen_array_init(&_sorted->args,
                          sizeof(const char*));
    d_desc_gen_array_init(&_sorted->steps,
                          sizeof(const struct dj_desc_gen_step*));

    // no memory: said
    if ( (_sorted->order == NULL) ||
         (_sorted->spans == NULL) )
    {
        return -1;
    }

    d_internal_desc_gen_order_rules(_rules,
                                    _sorted->order);

    // each rule line's span, where its first rule falls
    for (i = 0u;
         ( (held == 0) &&
           (i < count) );
         ++i)
    {
        const struct dj_desc_gen_rule* const rule =
            (const struct dj_desc_gen_rule*)d_desc_gen_at(&_rules->rules,
                                                          _sorted->order[i]);
        struct dj_internal_desc_gen_span* const span =
            &_sorted->spans[rule->source];

        // its line's span set already
        if (span->set != 0)
        {
            continue;
        }

        span->set = 1;
        span->t0  = _sorted->tests.count;
        span->s0  = _sorted->steps.count;

        held = d_internal_desc_gen_span_tests(_gen,
                                              _p,
                                              rule,
                                              _sorted);

        // each step
        for (k = 0u;
             ( (held == 0) &&
               (k < rule->steps->count) );
             ++k)
        {
            const struct dj_desc_gen_step** const slot =
                (const struct dj_desc_gen_step**)d_desc_gen_push(
                    _gen,
                    &_sorted->steps);

            held = (slot != NULL) ? 0 : -1;

            // kept
            if (slot != NULL)
            {
                *slot = (const struct dj_desc_gen_step*)d_desc_gen_at(
                    rule->steps,
                    k);
            }
        }

        span->tn = _sorted->tests.count - span->t0;
        span->sn = _sorted->steps.count - span->s0;
    }

    return held;
}

/**
 * @brief A morphology's heads, and its patterns' tables.
 *
 * @param[in,out] _gen     the run.
 * @param[in,out] _out     the text.
 * @param[in]     _p       the language's prefix.
 * @param[in]     _rules   the morphology.
 * @param[in]     _sorted  the order and spans.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_heads(
    struct dj_desc_gen*                       _gen,
    struct dj_desc_gen_text*                  _out,
    const char*                               _p,
    const struct dj_desc_gen_rules*           _rules,
    const struct dj_internal_desc_gen_sorted* _sorted
)
{
    size_t i    = 0u;
    size_t k    = 0u;
    int    held = d_desc_gen_line(_gen,
                                  _out,
                                  "static const struct dj_desc_head "
                                  "%s_heads[] =\n{",
                                  _p);

    // each head, by category's name
    for (i = 0u;
         ( (held == 0) &&
           (i < _rules->heads.count) );
         ++i)
    {
        const struct dj_desc_gen_head* head = NULL;

        // the i-th by name
        for (k = 0u; k < _rules->heads.count; ++k)
        {
            size_t before = 0u;
            size_t j      = 0u;

            head = (const struct dj_desc_gen_head*)d_desc_gen_at(&_rules->heads,
                                                                 k);

            // how many come before it
            for (j = 0u; j < _rules->heads.count; ++j)
            {
                before += (strcmp(((const struct dj_desc_gen_head*)
                                       d_desc_gen_at(&_rules->heads,
                                                     j))->category,
                                  head->category) < 0) ? 1u : 0u;
            }

            // the i-th
            if (before == i)
            {
                break;
            }
        }

        held = d_desc_gen_line(_gen,
                               _out,
                               "    { D_DESC_CATEGORY_%s, %s },",
                               d_internal_desc_gen_category(_gen,
                                                            head->category),
                               d_desc_gen_c_string(_gen,
                                                   head->text));
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "    { 0u, NULL }\n};\n")
                       : -1;

    // each patterns' table
    for (i = 0u;
         ( (held == 0) &&
           (i < _sorted->tests.count) );
         ++i)
    {
        const struct dj_desc_gen_test* const test =
            *(const struct dj_desc_gen_test* const*)d_desc_gen_at(
                &_sorted->tests,
                i);

        // not a pattern's
        if (strcmp(test->kind,
                   "ENDS") != 0)
        {
            continue;
        }

        held = d_desc_gen_line(_gen,
                               _out,
                               "static const char* const %s[] =\n{",
                               d_desc_gen_str(&_sorted->args,
                                              i));
        held = (held == 0) ? d_desc_gen_c_strings(_gen,
                                                  _out,
                                                  &test->texts,
                                                  1)
                           : -1;
        held = (held == 0) ? d_desc_gen_line(_gen,
                                             _out,
                                             "};")
                           : -1;
    }

    return held;
}

/**
 * @brief A morphology's tests and steps.
 *
 * @param[in,out] _gen     the run.
 * @param[in,out] _out     the text.
 * @param[in]     _p       the language's prefix.
 * @param[in]     _sorted  the order and spans.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_tests(
    struct dj_desc_gen*                       _gen,
    struct dj_desc_gen_text*                  _out,
    const char*                               _p,
    const struct dj_internal_desc_gen_sorted* _sorted
)
{
    size_t i    = 0u;
    size_t k    = 0u;
    int    held = d_desc_gen_line(_gen,
                                  _out,
                                  "\nstatic const struct dj_desc_rule_test "
                                  "%s_tests[] =\n{",
                                  _p);

    // each test
    for (i = 0u;
         ( (held == 0) &&
           (i < _sorted->tests.count) );
         ++i)
    {
        const struct dj_desc_gen_test* const test =
            *(const struct dj_desc_gen_test* const*)d_desc_gen_at(
                &_sorted->tests,
                i);
        struct dj_desc_gen_text number = { NULL, 0u, 0u, 0u };

        held = (strcmp(test->kind,
                       "FLAG") != 0) ? d_desc_gen_format(_gen,
                                                         &number,
                                                         "%ldu",
                                                         test->number)
                                     : 0;

        // a flag's: its names' constants
        for (k = 0u;
             ( (held == 0)            &&
               (strcmp(test->kind,
                       "FLAG") == 0)  &&
               (k < test->texts.count) );
             ++k)
        {
            held = d_desc_gen_format(_gen,
                                     &number,
                                     (k > 0u) ? " | D_DESC_FLAG_%s"
                                              : "D_DESC_FLAG_%s",
                                     d_desc_gen_ident(_gen,
                                                      d_desc_gen_str(
                                                          &test->texts,
                                                          k),
                                                      1));
        }

        held = (held == 0)
                   ? d_desc_gen_line(_gen,
                                     _out,
                                     "    { D_DESC_TEST_%s, %du, %s, %ldu, "
                                     "%s },",
                                     test->kind,
                                     test->negate,
                                     number.data,
                                     test->klass,
                                     d_desc_gen_str(&_sorted->args,
                                                    i))
                   : -1;
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "    { 0u, 0u, 0u, 0u, NULL }\n};\n"
                                         "\nstatic const struct "
                                         "dj_desc_rule_step %s_steps[] =\n{",
                                         _p)
                       : -1;

    // each step
    for (i = 0u;
         ( (held == 0) &&
           (i < _sorted->steps.count) );
         ++i)
    {
        const struct dj_desc_gen_step* const step =
            *(const struct dj_desc_gen_step* const*)d_desc_gen_at(
                &_sorted->steps,
                i);

        held = d_desc_gen_line(_gen,
                               _out,
                               "    { D_DESC_STEP_%s, %ldu, %s },",
                               step->kind,
                               step->number,
                               (step->text != NULL)
                                   ? d_desc_gen_c_string(_gen,
                                                         step->text)
                                   : "NULL");
    }

    return (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "    { 0u, 0u, NULL }\n};\n")
                       : -1;
}

/**
 * @brief Where a form's run of rules ends: the first rule, from _from on,
 *        of another category, form or direction than _rule.
 *
 * @param[in] _rules   the morphology.
 * @param[in] _sorted  the order.
 * @param[in] _rule    the run's first rule.
 * @param[in] _from    its place in the order.
 * @return the place past the run's last rule.
 */
static
size_t
d_internal_desc_gen_run_end(
    const struct dj_desc_gen_rules*           _rules,
    const struct dj_internal_desc_gen_sorted* _sorted,
    const struct dj_desc_gen_rule*            _rule,
    size_t                                    _from
)
{
    size_t j = _from;

    // each rule of the run
    for (j = _from; j < _rules->rules.count; ++j)
    {
        const struct dj_desc_gen_rule* const next =
            (const struct dj_desc_gen_rule*)d_desc_gen_at(&_rules->rules,
                                                          _sorted->order[j]);

        // another category, form or direction: its end
        if ( (strcmp(next->category,
                     _rule->category) != 0)  ||
             (next->form != _rule->form)     ||
             (next->reverse != _rule->reverse) )
        {
            break;
        }
    }

    return j;
}

/**
 * @brief A morphology's rules, each form's set of them, and the morphology.
 *
 * @param[in,out] _gen     the run.
 * @param[in,out] _out     the text.
 * @param[in]     _p       the language's prefix.
 * @param[in]     _rules   the morphology.
 * @param[in]     _sorted  the order and spans.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_rule_rows(
    struct dj_desc_gen*                       _gen,
    struct dj_desc_gen_text*                  _out,
    const char*                               _p,
    const struct dj_desc_gen_rules*           _rules,
    const struct dj_internal_desc_gen_sorted* _sorted
)
{
    const size_t count = _rules->rules.count;
    size_t       i     = 0u;
    size_t       j     = 0u;
    int          held  = d_desc_gen_line(_gen,
                                         _out,
                                         "static const struct dj_desc_rule "
                                         "%s_rules[] =\n{",
                                         _p);

    // each rule, in order
    for (i = 0u;
         ( (held == 0) &&
           (i < count) );
         ++i)
    {
        const struct dj_desc_gen_rule* const rule =
            (const struct dj_desc_gen_rule*)d_desc_gen_at(&_rules->rules,
                                                          _sorted->order[i]);
        const struct dj_internal_desc_gen_span* const span =
            &_sorted->spans[rule->source];

        held = d_desc_gen_line(_gen,
                               _out,
                               "    { %3luu, %luu, %3luu, %luu },  // %s "
                               "%ld%s, line %lu",
                               (unsigned long)span->t0,
                               (unsigned long)span->tn,
                               (unsigned long)span->s0,
                               (unsigned long)span->sn,
                               rule->category,
                               rule->form,
                               (rule->reverse == 1)
                                   ? " lemma"
                                   : (rule->reverse == 2) ? " other" : "",
                               (unsigned long)rule->line);
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "    { 0u, 0u, 0u, 0u }\n};\n\n"
                                         "static const struct "
                                         "dj_desc_rule_set %s_rule_sets[] ="
                                         "\n{",
                                         _p)
                       : -1;

    // each form's run of rules
    for (i = 0u;
         ( (held == 0) &&
           (i < count) );
         i = j)
    {
        const struct dj_desc_gen_rule* const rule =
            (const struct dj_desc_gen_rule*)d_desc_gen_at(&_rules->rules,
                                                          _sorted->order[i]);

        // the run's end
        j = d_internal_desc_gen_run_end(_rules,
                                        _sorted,
                                        rule,
                                        i);

        held = d_desc_gen_line(_gen,
                               _out,
                               "    { D_DESC_CATEGORY_%s, %ldu, %du, %luu, "
                               "%luu },",
                               d_internal_desc_gen_category(_gen,
                                                            rule->category),
                               rule->form,
                               rule->reverse,
                               (unsigned long)i,
                               (unsigned long)(j - i));
    }

    return (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "    { 0u, 0u, 0u, 0u, 0u }\n};\n\n"
                                 "static const struct dj_desc_morphology "
                                 "%s_morphology =\n{\n    %s_classes,\n"
                                 "    %s_heads,\n    %s_rule_sets,\n"
                                 "    %s_rules,\n    %s_tests,\n"
                                 "    %s_steps\n};",
                                 _p,
                                 _p,
                                 _p,
                                 _p,
                                 _p,
                                 _p,
                                 _p)
               : -1;
}

/*
d_desc_gen_write_rules
  A morphology's tables: classes, lists, heads, tests, steps, rules and each
form's span of them.
*/
int
d_desc_gen_write_rules(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_text*        _out,
    const char*                     _p,
    const struct dj_desc_gen_rules* _rules
)
{
    struct dj_internal_desc_gen_sorted sorted;  // filled before it is read
    int                                held = d_internal_desc_gen_sort_rules(
        _gen,
        _p,
        _rules,
        &sorted);

    held = (held == 0) ? d_internal_desc_gen_classes(_gen,
                                                     _out,
                                                     _p,
                                                     _rules)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_heads(_gen,
                                                   _out,
                                                   _p,
                                                   _rules,
                                                   &sorted)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_tests(_gen,
                                                   _out,
                                                   _p,
                                                   &sorted)
                       : -1;

    return (held == 0) ? d_internal_desc_gen_rule_rows(_gen,
                                                       _out,
                                                       _p,
                                                       _rules,
                                                       &sorted)
                       : -1;
}


//==============================================================================
// 3.  THE PACK
//==============================================================================

/**
 * @brief The pack's banner, its includes, and its first section: the
 *        language's feature names and its layout.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_head(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen   = _pack->gen;
    const struct dj_desc_gen_lang* const lang  = _pack->lang;
    struct dj_desc_gen_text              path  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text              what  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text              files = { NULL, 0u, 0u, 0u };
    const char*                          paragraphs[2] = { NULL };
    size_t                               i     = 0u;
    int                                  held  = 0;

    held = d_desc_gen_format(gen,
                             &path,
                             "src/djinterp/c/desc/desc_%s_data.c",
                             lang->tag);
    held = (held == 0)
               ? d_desc_gen_format(gen,
                                   &what,
                                   "desc's %s, whole: its profile, its "
                                   "feature layout, its forms and the rules "
                                   "that make them, the tables its functions "
                                   "read, its messages, and its core lexicon "
                                   "and grammar, as lines; and the language "
                                   "itself, dj_desc_%s, which names the "
                                   "functions that hold what tables cannot "
                                   "(desc_%s.c).",
                                   lang->name,
                                   lang->tag,
                                   lang->tag)
               : -1;
    held = (held == 0) ? d_desc_gen_format(gen,
                                           &files,
                                           D_DESC_GEN_RES "/%s/ (language.def, "
                                           "morphology.rules",
                                           lang->tag)
                       : -1;

    // each lists file, by stem
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->lists.count) );
         ++i)
    {
        held = d_desc_gen_format(
            gen,
            &files,
            ", %s.def",
            ((const struct dj_desc_gen_lists*)d_desc_gen_at(&lang->lists,
                                                            i))->stem);
    }

    held = (held == 0) ? d_desc_gen_format(gen,
                                           &files,
                                           ", messages.msg, core.lex, "
                                           "core.gram)")
                       : -1;
    paragraphs[0] = what.data;
    paragraphs[1] = (held == 0) ? d_desc_gen_generated(gen,
                                                       files.data)
                                : NULL;
    held = (paragraphs[1] != NULL) ? d_desc_gen_banner(gen,
                                                       _pack->out,
                                                       path.data,
                                                       paragraphs,
                                                       2u)
                                   : -1;

    return (held == 0)
               ? d_desc_gen_line(gen,
                                 _pack->out,
                                 "#include \"./desc_%s_data.h\"  // "
                                 "corresponding header\n#include "
                                 "\"../../../../inc/djinterp/c/desc/"
                                 "desc_%s.h\"  // dj_desc_%s, its functions"
                                 "\n\n\n#if D_CFG_DESC_%s\n\n#include "
                                 "<stddef.h>  // NULL\n\n",
                                 lang->tag,
                                 lang->tag,
                                 lang->tag,
                                 d_desc_gen_upper(gen,
                                                  lang->name,
                                                  lang->tag))
               : -1;
}

/**
 * @brief The pack's feature names: each value the language has, of each
 *        dimension it has, its dimension's bits and its own.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_feature_names(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               d    = 0u;
    size_t                               v    = 0u;
    int                                  held = 0;

    // each value the language has, of each dimension it has
    for (d = 0u;
         ( (held == 0) &&
           (d < _pack->data->dims.count) );
         ++d)
    {
        const struct dj_desc_gen_dim* const dim = d_desc_gen_dim(_pack->data,
                                                                 d);

        // each value of the dimension, where the language has it
        for (v = 0u;
             ( (held == 0)           &&
               (lang->has[d] != 0u)  &&
               (v < dim->values.count) );
             ++v)
        {
            const struct dj_desc_gen_value* const value =
                (const struct dj_desc_gen_value*)d_desc_gen_at(&dim->values,
                                                               v);
            struct dj_desc_gen_text name = { NULL, 0u, 0u, 0u };
            size_t                  k    = 0u;

            // the language's
            for (k = 0u; k < lang->features[d].count; ++k)
            {
                // this one
                if (strcmp(d_desc_gen_str(&lang->features[d],
                                          k),
                           value->name) == 0)
                {
                    break;
                }
            }

            // not the language's
            if (k == lang->features[d].count)
            {
                continue;
            }

            held = d_desc_gen_format(gen,
                                     &name,
                                     "%s,",
                                     d_desc_gen_c_string(gen,
                                                         value->name));
            held = (held == 0)
                       ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "    { %-9s D_DESC_FEATURE_%s, "
                                         "D_DESC_FEATURE_%s },",
                                         name.data,
                                         d_desc_gen_upper(gen,
                                                          dim->name,
                                                          dim->name),
                                         value->ident)
                       : -1;
        }
    }

    return held;
}

/**
 * @brief The pack's first section: its feature names and layout.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_layout(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               d    = 0u;
    int                                  held = 0;

    held = d_desc_gen_rule_line(gen,
                                _pack->out,
                                "1.  THE FEATURE LAYOUT");
    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "\nstatic const struct "
                                         "dj_desc_feature_name "
                                         "%s_feature_names[] =\n{",
                                         _pack->p)
                       : -1;

    held = (held == 0) ? d_internal_desc_gen_feature_names(_pack) : -1;
    held = (held == 0)
               ? d_desc_gen_line(gen,
                                 _pack->out,
                                 "    { NULL, 0u, 0u }\n};\n\nstatic const "
                                 "struct dj_desc_layout %s_layout =\n{\n"
                                 "    D_DESC_%s_FIELDS,\n    D_DESC_%s_HI,\n"
                                 "    D_DESC_%s_LO,\n    {",
                                 _pack->p,
                                 _pack->tag,
                                 _pack->tag,
                                 _pack->tag)
               : -1;

    // each dimension: its bits, or 0u and its name
    for (d = 0u;
         ( (held == 0) &&
           (d < _pack->data->dims.count) );
         ++d)
    {
        const struct dj_desc_gen_dim* const dim = d_desc_gen_dim(_pack->data,
                                                                 d);

        held = (lang->has[d] != 0u)
                   ? d_desc_gen_line(gen,
                                     _pack->out,
                                     "        D_DESC_FEATURE_%s,",
                                     d_desc_gen_upper(gen,
                                                      dim->name,
                                                      dim->name))
                   : d_desc_gen_line(gen,
                                     _pack->out,
                                     "        0u,  // %s",
                                     dim->name);
    }

    return (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "    },\n    %s_feature_names,\n"
                                         "    D_DESC_%s_OCTETS\n};\n\n",
                                         _pack->p,
                                         _pack->tag)
                       : -1;
}

/**
 * @brief The pack's lists, a table a line: each lists file's lines, by
 *        stem.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_lists(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               i    = 0u;
    size_t                               k    = 0u;
    int                                  held = 0;

    // each lists file's lines, by stem
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->lists.count) );
         ++i)
    {
        const struct dj_desc_gen_lists* const lists =
            (const struct dj_desc_gen_lists*)d_desc_gen_at(&lang->lists,
                                                           i);

        // each line, a table
        for (k = 0u;
             ( (held == 0) &&
               (k < lists->lines.count) );
             ++k)
        {
            const struct dj_desc_gen_named* const line =
                (const struct dj_desc_gen_named*)d_desc_gen_at(&lists->lines,
                                                               k);
            struct dj_desc_gen_text head = { NULL, 0u, 0u, 0u };

            held = d_desc_gen_format(gen,
                                     &head,
                                     "const char* const %s_%s_%s[] =",
                                     _pack->p,
                                     d_desc_gen_ident(gen,
                                                      lists->stem,
                                                      0),
                                     d_desc_gen_ident(gen,
                                                      line->name,
                                                      0));
            held = (held == 0) ? d_internal_desc_gen_table(_pack,
                                                           head.data,
                                                           &line->words)
                               : -1;
        }
    }

    return held;
}

/**
 * @brief The pack's second and third sections: its forms and morphology,
 *        and the tables its functions read.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_forms(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               i    = 0u;
    int                                  held = d_desc_gen_rule_line(
        gen,
        _pack->out,
        "2.  FORMS AND THEIR RULES");

    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "\nstatic const struct "
                                         "dj_desc_form_spec %s_forms[] =\n{",
                                         _pack->p)
                       : -1;

    // each form
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->forms.count) );
         ++i)
    {
        const struct dj_desc_gen_form* const form =
            (const struct dj_desc_gen_form*)d_desc_gen_at(&lang->forms,
                                                          i);
        const char* const features = d_internal_desc_gen_features(gen,
                                                                  _pack->data,
                                                                  form->spec);

        held = (features != NULL)
                   ? d_desc_gen_line(gen,
                                     _pack->out,
                                     "    { D_DESC_CATEGORY_%s, %ldu, %s, "
                                     "%s },",
                                     d_internal_desc_gen_category(
                                         gen,
                                         form->category),
                                     form->slot,
                                     features,
                                     d_desc_gen_c_string(gen,
                                                         form->name))
                   : -1;
    }

    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "    { 0u, 0u, 0u, NULL }\n};\n")
                       : -1;
    held = (held == 0) ? d_desc_gen_write_rules(gen,
                                                _pack->out,
                                                _pack->p,
                                                &lang->rules)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "\n")
                       : -1;
    held = (held == 0) ? d_desc_gen_rule_line(gen,
                                              _pack->out,
                                              "3.  THE TABLES ITS FUNCTIONS "
                                              "READ")
                       : -1;

    return (held == 0) ? d_internal_desc_gen_pack_lists(_pack)
                       : -1;
}

/**
 * @brief A word as a variant spells it (L34 B), or as the language does.
 *
 * @param[in] _variant  the variant.
 * @param[in] _word     the word.
 * @param[in] _size     its size, in bytes.
 * @param[in] _ours     1 for the variant's spelling of the language's word,
 *                      0 for the language's of the variant's.
 * @return the other spelling, or NULL for a word spelled alike.
 */
static
const char*
d_internal_desc_gen_spelled(
    const struct dj_desc_gen_variant* _variant,
    const char*                       _word,
    size_t                            _size,
    int                               _ours
)
{
    size_t i = 0u;

    // each pair, the language's spelling first
    for (i = 0u; i + 1u < _variant->spellings.count; i += 2u)
    {
        const char* const from = d_desc_gen_str(&_variant->spellings,
                                                _ours ? i : i + 1u);

        if ( (strlen(from) == _size) &&
             (memcmp(from,
                     _word,
                     _size) == 0) )
        {
            return d_desc_gen_str(&_variant->spellings,
                                  _ours ? i + 1u : i);
        }
    }

    return NULL;
}

/**
 * @brief A text's words as a variant spells them (L34 B), but a sense's,
 *        which is a meaning's symbol and stays as the language spells it.
 *
 * @param[in,out] _gen      the run.
 * @param[in,out] _out      the text, the words put at its end.
 * @param[in]     _variant  the variant.
 * @param[in]     _text     the text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_respell(
    struct dj_desc_gen*               _gen,
    struct dj_desc_gen_text*          _out,
    const struct dj_desc_gen_variant* _variant,
    const char*                       _text
)
{
    const char* at   = _text;
    int         held = 0;

    // each run of letters, and what is between them
    while ( (held == 0) &&
            (*at != '\0') )
    {
        const char* end = at;

        while ( isalpha((unsigned char)*end) )
        {
            ++end;
        }

        // not a letter: put as it is
        if (end == at)
        {
            held = d_desc_gen_put(_gen,
                                  _out,
                                  at,
                                  1u);
            ++at;

            continue;
        }

        const char* const other = ( (at - _text >= 6) &&
                                    (memcmp(at - 6,
                                            "sense=",
                                            6u) == 0) )
                                      ? NULL
                                      : d_internal_desc_gen_spelled(
                                            _variant,
                                            at,
                                            (size_t)(end - at),
                                            1);

        held = (other != NULL) ? d_desc_gen_put(_gen,
                                                _out,
                                                other,
                                                strlen(other))
                               : d_desc_gen_put(_gen,
                                                _out,
                                                at,
                                                (size_t)(end - at));
        at   = end;
    }

    return held;
}

/**
 * @brief A core lexicon's line as a variant has it (L34 B): an entry whose
 *        lemma it spells otherwise spelled so, with the language's lemma its
 *        sense, so that it means as it did; the flags the variant adds to the
 *        lemma's entry; and the rest of its words respelled. A comment is
 *        not kept.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _variant  the variant.
 * @param[in]     _line     the language's line.
 * @return the variant's line; "" for a comment; NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_variant_line(
    struct dj_desc_gen*               _gen,
    const struct dj_desc_gen_variant* _variant,
    const char*                       _line
)
{
    struct dj_desc_gen_text out    = { NULL, 0u, 0u, 0u };
    const char*             lemma  = strchr(_line,
                                            ' ');
    const char*             end    = NULL;
    const char*             other  = NULL;
    size_t                  i      = 0u;
    int                     held   = d_desc_gen_put(_gen,
                                                    &out,
                                                    "",
                                                    0u);

    // a comment: not kept; a line that carries one on, or no lemma: its
    // words respelled
    if (_line[0] == '#')
    {
        return "";
    }

    if ( (lemma == NULL) ||
         isspace((unsigned char)_line[0]) )
    {
        return ( (held == 0) &&
                 (d_internal_desc_gen_respell(_gen,
                                              &out,
                                              _variant,
                                              _line) == 0) ) ? out.data : NULL;
    }

    ++lemma;
    end   = lemma + strcspn(lemma,
                            " ");
    other = d_internal_desc_gen_spelled(_variant,
                                        lemma,
                                        (size_t)(end - lemma),
                                        1);

    // its category and lemma, the variant's where it spells it otherwise
    held = (held == 0) ? d_desc_gen_put(_gen,
                                        &out,
                                        _line,
                                        (size_t)(lemma - _line))
                       : -1;
    held = (held == 0) ? ( (other != NULL)
                               ? d_desc_gen_put(_gen,
                                                &out,
                                                other,
                                                strlen(other))
                               : d_desc_gen_put(_gen,
                                                &out,
                                                lemma,
                                                (size_t)(end - lemma)) )
                       : -1;

    // the language's lemma its sense, where it has none of its own
    if ( (held == 0)      &&
         (other != NULL)  &&
         (strstr(end,
                 " sense=") == NULL) )
    {
        held = d_desc_gen_format(_gen,
                                 &out,
                                 " sense=%.*s",
                                 (int)(end - lemma),
                                 lemma);
    }

    // each flag the variant adds to it
    for (i = 0u;
         ( (held == 0) &&
           (i + 1u < _variant->flags.count) );
         i += 2u)
    {
        const char* const flagged = d_desc_gen_str(&_variant->flags,
                                                   i);

        if ( (strlen(flagged) == (size_t)(end - lemma)) &&
             (memcmp(flagged,
                     lemma,
                     (size_t)(end - lemma)) == 0) )
        {
            held = d_desc_gen_format(_gen,
                                     &out,
                                     " %s",
                                     d_desc_gen_str(&_variant->flags,
                                                    i + 1u));
        }
    }

    held = (held == 0) ? d_internal_desc_gen_respell(_gen,
                                                     &out,
                                                     _variant,
                                                     end)
                       : -1;

    return (held == 0) ? out.data : NULL;
}

/**
 * @brief A variant's spellings as contractions read, never written (L34 B):
 *        for the variant, each word the language spells otherwise read as the
 *        variant does; for the language, each the variant spells otherwise
 *        read as the language does.
 *
 * @param[in,out] _pack     the writing.
 * @param[in]     _variant  the variant.
 * @param[in]     _ours     1 for the variant's readings, 0 for the
 *                          language's.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_spellings(
    struct dj_internal_desc_gen_pack* _pack,
    const struct dj_desc_gen_variant* _variant,
    int                               _ours
)
{
    size_t k    = 0u;
    int    held = 0;

    // each pair: read the other spelling as this one's
    for (k = 0u;
         ( (held == 0) &&
           (k + 1u < _variant->spellings.count) );
         k += 2u)
    {
        struct dj_desc_gen_array items;  // filled before it is read

        d_desc_gen_array_init(&items,
                              sizeof(const char*));
        held = d_desc_gen_push_str(_pack->gen,
                                   &items,
                                   d_desc_gen_str(&_variant->spellings,
                                                  _ours ? k : k + 1u));
        held = (held == 0) ? d_desc_gen_push_str(
                                 _pack->gen,
                                 &items,
                                 d_desc_gen_str(&_variant->spellings,
                                                _ours ? k + 1u : k))
                           : -1;
        held = (held == 0) ? d_desc_gen_c_strings(_pack->gen,
                                                  _pack->out,
                                                  &items,
                                                  1)
                           : -1;
    }

    return held;
}

/**
 * @brief A language's or a variant's contractions read, never written: the
 *        language's own; then, for the language, each word a variant spells
 *        otherwise read as the language spells it, and for a variant, each
 *        word the language spells otherwise read as the variant does (L34
 *        B); a form, its ways, NULL each.
 *
 * @param[in,out] _pack     the writing.
 * @param[in]     _p        the table's prefix.
 * @param[in]     _variant  the variant, or NULL for the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_readings(
    struct dj_internal_desc_gen_pack* _pack,
    const char*                       _p,
    const struct dj_desc_gen_variant* _variant
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    struct dj_desc_gen_array             none;  // filled before it is read
    size_t                               i    = 0u;
    size_t                               k    = 0u;
    int                                  held = 0;

    d_desc_gen_array_init(&none,
                          sizeof(const char*));
    held = d_desc_gen_line(gen,
                           _pack->out,
                           "\n// contractions read, never written: each "
                           "form, its ways, NULL\nstatic const char* const "
                           "%s_readings[] =\n{",
                           _p);

    // each contraction: its form, its ways, NULL
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->contractions.count) );
         ++i)
    {
        const struct dj_desc_gen_contraction* const c =
            (const struct dj_desc_gen_contraction*)d_desc_gen_at(
                &lang->contractions,
                i);
        struct dj_desc_gen_array items;  // filled before it is read

        d_desc_gen_array_init(&items,
                              sizeof(const char*));
        held = d_desc_gen_push_str(gen,
                                   &items,
                                   c->form);

        // its ways
        for (k = 0u;
             ( (held == 0) &&
               (k < c->ways.count) );
             ++k)
        {
            held = d_desc_gen_push_str(gen,
                                       &items,
                                       d_desc_gen_str(&c->ways,
                                                      k));
        }

        held = (held == 0) ? d_desc_gen_c_strings(gen,
                                                  _pack->out,
                                                  &items,
                                                  1)
                           : -1;
    }

    // each variant's other spellings, or this variant's
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->variants.count) );
         ++i)
    {
        const struct dj_desc_gen_variant* const v =
            (const struct dj_desc_gen_variant*)d_desc_gen_at(
                &lang->variants,
                i);

        held = ( (_variant == NULL) ||
                 (_variant == v) ) ? d_internal_desc_gen_spellings(
                                         _pack,
                                         v,
                                         (_variant != NULL))
                                   : 0;
    }

    held = (held == 0) ? d_desc_gen_c_strings(gen,
                                              _pack->out,
                                              &none,
                                              1)
                       : -1;

    return (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "};")
                       : -1;
}

// dj_internal_desc_gen_spelled
//   constant: the orthography's tables a language may have, as their names'
// ends, in the order dj_desc_orthography holds them: contractions written
// and read, elisions, enclitics, then (after the ordinals) vowels, and last
// links.
static const char* const dj_internal_desc_gen_spelled[] =
{
    "fuses",
    "elisions",
    "enclitics",
    "vowels",
    "links"
};

/**
 * @brief An orthography table of a language's: its fuses, elisions,
 *        enclitics, vowels or links (dj_internal_desc_gen_spelled's order).
 *
 * @param[in] _lang  the language.
 * @param[in] _k     which.
 * @return the table.
 */
static
const struct dj_desc_gen_array*
d_internal_desc_gen_spelled_table(
    const struct dj_desc_gen_lang* _lang,
    size_t                         _k
)
{
    return (_k == 0u) ? &_lang->fuses
         : (_k == 1u) ? &_lang->elisions
         : (_k == 2u) ? &_lang->enclitics
         : (_k == 3u) ? &_lang->vowels
                      : &_lang->links;
}

/**
 * @brief The orthography's tables a language writes as well as reads: each
 *        it has, NULL-ended (dj_internal_desc_gen_spelled).
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_orthography_tables(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen_text head = { NULL, 0u, 0u, 0u };
    int                     held = 0;
    size_t                  k    = 0u;

    // each table it has
    for (k = 0u;
         ( (held == 0) &&
           (k < 5u) );
         ++k)
    {
        const struct dj_desc_gen_array* const items =
            d_internal_desc_gen_spelled_table(_pack->lang,
                                              k);

        // none: NULL in its place
        if (items->count == 0u)
        {
            continue;
        }

        head.size = 0u;
        held      = d_desc_gen_format(_pack->gen,
                                      &head,
                                      "static const char* const "
                                      "%s_%s[] =",
                                      _pack->p,
                                      dj_internal_desc_gen_spelled[k]);
        held      = (held == 0) ? d_internal_desc_gen_table(_pack,
                                                            head.data,
                                                            items)
                                : -1;
    }

    return held;
}

/**
 * @brief The language's inversion, dj_desc_inversion, and its two tables
 *        (DS193 A), where it has one: its words before a turned verb.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_inversion(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen   = _pack->gen;
    const struct dj_desc_gen_lang* const lang  = _pack->lang;
    const char* const                    never =
        (lang->never != NULL) ? d_internal_desc_gen_features(gen,
                                                             _pack->data,
                                                             lang->never)
                              : "0u";
    struct dj_desc_gen_text              head  = { NULL, 0u, 0u, 0u };
    size_t                               k     = 0u;
    int                                  held  = (never != NULL) ? 0 : -1;

    // none
    if (lang->before.count == 0u)
    {
        return held;
    }

    // its words before the verb, and the words written otherwise
    for (k = 0u;
         ( (held == 0) &&
           (k < 2u) );
         ++k)
    {
        const struct dj_desc_gen_array* const items = (k == 0u)
                                                          ? &lang->before
                                                          : &lang->turned;

        // none: NULL in its place
        if (items->count == 0u)
        {
            continue;
        }

        head.size = 0u;
        held      = d_desc_gen_format(gen,
                                      &head,
                                      "static const char* const %s_%s[] =",
                                      _pack->p,
                                      (k == 0u) ? "before" : "turned");
        held      = (held == 0) ? d_internal_desc_gen_table(_pack,
                                                            head.data,
                                                            items)
                                : -1;
    }

    return (held == 0)
               ? d_desc_gen_line(gen,
                                 _pack->out,
                                 "\nstatic const struct dj_desc_inversion "
                                 "%s_inversion =\n{\n    %s_before, %s%s,\n"
                                 "    %s\n};",
                                 _pack->p,
                                 _pack->p,
                                 (lang->turned.count > 0u) ? _pack->p : "NULL",
                                 (lang->turned.count > 0u) ? "_turned" : "",
                                 never)
               : -1;
}

/**
 * @brief The name of an orthography table of a language's, or NULL where it
 *        has none (dj_internal_desc_gen_spelled).
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _p     its tables' prefix.
 * @param[in]     _lang  the language.
 * @param[in]     _k     which.
 * @return the name, or "NULL".
 */
static
const char*
d_internal_desc_gen_spelled_name(
    struct dj_desc_gen*            _gen,
    const char*                    _p,
    const struct dj_desc_gen_lang* _lang,
    size_t                         _k
)
{
    struct dj_desc_gen_text name = { NULL, 0u, 0u, 0u };

    return (d_internal_desc_gen_spelled_table(_lang,
                                              _k)->count == 0u)
               ? "NULL"
           : (d_desc_gen_format(_gen,
                                &name,
                                "%s_%s",
                                _p,
                                dj_internal_desc_gen_spelled[_k]) == 0)
               ? name.data
               : "NULL";
}

/**
 * @brief A language's orthography as its struct begins it, up to its readings:
 *        its contractions, elisions and enclitics (or NULL), its ordinals, its
 *        vowels (or NULL), and its spacing: "{ NAME, NULL, NULL,
 *        P_ordinals, NULL, ";:", " ",".
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _p     its tables' prefix.
 * @param[in]     _lang  the language.
 * @return the text, or "" where memory runs out.
 */
static
const char*
d_internal_desc_gen_spelling(
    struct dj_desc_gen*            _gen,
    const char*                    _p,
    const struct dj_desc_gen_lang* _lang
)
{
    struct dj_desc_gen_text text = { NULL, 0u, 0u, 0u };

    return (d_desc_gen_format(_gen,
                              &text,
                              "{ %s, %s, %s, %s_ordinals, %s, %s, %s,",
                              d_internal_desc_gen_spelled_name(_gen,
                                                               _p,
                                                               _lang,
                                                               0u),
                              d_internal_desc_gen_spelled_name(_gen,
                                                               _p,
                                                               _lang,
                                                               1u),
                              d_internal_desc_gen_spelled_name(_gen,
                                                               _p,
                                                               _lang,
                                                               2u),
                              _p,
                              d_internal_desc_gen_spelled_name(_gen,
                                                               _p,
                                                               _lang,
                                                               3u),
                              d_desc_gen_c_string(_gen,
                                                  _lang->space_before),
                              d_desc_gen_c_string(_gen,
                                                  _lang->space)) == 0)
               ? text.data
               : "";
}

/**
 * @brief An orthography's last two members as written: its links (or NULL),
 *        and its inversion's address (or NULL).
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _p     its tables' prefix.
 * @param[in]     _lang  the language.
 * @return the text, or "" where memory runs out.
 */
static
const char*
d_internal_desc_gen_spelling_end(
    struct dj_desc_gen*            _gen,
    const char*                    _p,
    const struct dj_desc_gen_lang* _lang
)
{
    struct dj_desc_gen_text text = { NULL, 0u, 0u, 0u };
    const int               has  = (_lang->before.count > 0u);

    return (d_desc_gen_format(_gen,
                              &text,
                              "%s, %s%s%s",
                              d_internal_desc_gen_spelled_name(_gen,
                                                               _p,
                                                               _lang,
                                                               4u),
                              has ? "&" : "",
                              has ? _p : "NULL",
                              has ? "_inversion" : "") == 0) ? text.data : "";
}

/**
 * @brief The pack's number words, ordinals, contractions and messages.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_words(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen   = _pack->gen;
    const struct dj_desc_gen_lang* const lang  = _pack->lang;
    struct dj_desc_gen_text              head  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array             none;  // filled before it is read
    int                                  held  = 0;

    d_desc_gen_array_init(&none,
                          sizeof(const char*));

    // its number words, where it has some
    if ( (lang->number_words != NULL) &&
         (lang->number_words->count > 0u) )
    {
        held = d_desc_gen_format(gen,
                                 &head,
                                 "static const char* const "
                                 "%s_number_words[] =",
                                 _pack->p);
        held = (held == 0) ? d_internal_desc_gen_table(_pack,
                                                       head.data,
                                                       lang->number_words)
                           : -1;
    }

    head.size = 0u;
    held      = (held == 0) ? d_desc_gen_format(gen,
                                                &head,
                                                "static const char* const "
                                                "%s_ordinals[] =",
                                                _pack->p)
                            : -1;
    held      = (held == 0) ? d_internal_desc_gen_table(_pack,
                                                        head.data,
                                                        &lang->ordinals)
                            : -1;
    held      = (held == 0) ? d_internal_desc_gen_orthography_tables(_pack)
                            : -1;
    held      = (held == 0) ? d_internal_desc_gen_inversion(_pack) : -1;
    return (held == 0) ? d_internal_desc_gen_readings(_pack,
                                                      _pack->p,
                                                      NULL)
                       : -1;
}

/**
 * @brief A language's messages' lines for each address (DS140 B), where it
 *        has any: one row of D_DESC_MESSAGES for each D_DESC_ADDRESS_*, NULL
 *        where the plain line is said.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_message_ways(
    struct dj_internal_desc_gen_pack* _pack
)
{
    static const char* const ways[3] = { "formal", "familiar", "infinitive" };
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               a    = 0u;
    size_t                               i    = 0u;
    size_t                               k    = 0u;
    int                                  held = 0;

    // none: the plain lines for each address
    if (lang->message_ways.count == 0u)
    {
        return 0;
    }

    held = d_desc_gen_line(gen,
                           _pack->out,
                           "// each message's line for an address "
                           "(DS140 B): a row for each D_DESC_ADDRESS_*,\n"
                           "// NULL where the plain line is said\n"
                           "static const char* const "
                           "%s_message_ways[D_DESC_ADDRESSES * "
                           "D_DESC_MESSAGES] =\n{",
                           _pack->p);

    // each address, each message: its line, or NULL
    for (a = 0u; (held == 0) && (a < 3u); ++a)
    {
        // each message
        for (i = 0u; (held == 0) && (i < lang->messages.count); ++i)
        {
            const struct dj_desc_gen_message* const plain =
                (const struct dj_desc_gen_message*)d_desc_gen_at(
                    &lang->messages,
                    i);
            const char* text = NULL;

            // its line for this address, where it has one
            for (k = 0u; k < lang->message_ways.count; ++k)
            {
                const struct dj_desc_gen_message* const way =
                    (const struct dj_desc_gen_message*)d_desc_gen_at(
                        &lang->message_ways,
                        k);

                text = ( (way->way == a + 1u) &&
                         (strcmp(way->key,
                                 plain->key) == 0) ) ? way->text : text;
            }

            held = d_desc_gen_line(gen,
                                   _pack->out,
                                   "    // %s.%s\n    %s,",
                                   plain->key,
                                   ways[a],
                                   (text != NULL)
                                       ? d_desc_gen_c_string(gen,
                                                             text)
                                       : "NULL");
        }
    }

    return (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "};\n")
                       : -1;
}

/**
 * @brief The pack's fourth and fifth sections: its messages, and its core
 *        lexicon and grammar, as lines.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_lines(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    struct dj_desc_gen_text              head = { NULL, 0u, 0u, 0u };
    size_t                               i    = 0u;
    int                                  held = d_desc_gen_line(gen,
                                                                _pack->out,
                                                                "\n");

    held = (held == 0) ? d_desc_gen_rule_line(gen,
                                              _pack->out,
                                              "4.  ITS MESSAGES")
                       : -1;
    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "\nstatic const char* const "
                                         "%s_messages[D_DESC_MESSAGES] =\n{",
                                         _pack->p)
                       : -1;

    // each message: its key, its text
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->messages.count) );
         ++i)
    {
        const struct dj_desc_gen_message* const message =
            (const struct dj_desc_gen_message*)d_desc_gen_at(&lang->messages,
                                                             i);

        held = d_desc_gen_line(gen,
                               _pack->out,
                               "    // %s\n    %s,",
                               message->key,
                               d_desc_gen_c_string(gen,
                                                   message->text));
    }

    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "};\n")
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_message_ways(_pack) : -1;
    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "")
                       : -1;
    held = (held == 0) ? d_desc_gen_rule_line(gen,
                                              _pack->out,
                                              "5.  ITS CORE LEXICON AND "
                                              "GRAMMAR, AS LINES")
                       : -1;
    held = (held == 0) ? d_desc_gen_format(gen,
                                           &head,
                                           "\n// lines, not one string: C99 "
                                           "promises a string literal of "
                                           "4,095 characters\n// and no more, "
                                           "and a grammar alone is longer\n"
                                           "static const char* const "
                                           "%s_lexicon[] =",
                                           _pack->p)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_line_table(_pack,
                                                        head.data,
                                                        &lang->lex)
                       : -1;
    head.size = 0u;
    held = (held == 0) ? d_desc_gen_format(gen,
                                           &head,
                                           "\nstatic const char* const "
                                           "%s_grammar[] =",
                                           _pack->p)
                       : -1;

    return (held == 0) ? d_internal_desc_gen_line_table(_pack,
                                                        head.data,
                                                        &lang->gram)
                       : -1;
}

/**
 * @brief The pack's sixth section's start: the language's class, and the
 *        language's tag, name and profile.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_profile(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    const char* const* const             prof = lang->profile;
    struct dj_desc_gen_text              meta = { NULL, 0u, 0u, 0u };
    int                                  held = d_desc_gen_format(gen,
                                                                  &meta,
                                                                  "dj_desc_%s",
                                                                  lang->tag);

    held = (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "\n")
                       : -1;
    held = (held == 0) ? d_desc_gen_rule_line(gen,
                                              _pack->out,
                                              "6.  THE PACK")
                       : -1;

    return (held == 0)
               ? d_desc_gen_line(gen,
                                 _pack->out,
                                 "\n// dj_desc_%s_meta\n//   constant: %s's "
                                 "class, based on a language's "
                                 "(desc_object.h).\nconst struct "
                                 "dj_desc_meta dj_desc_%s_meta =\n{\n    "
                                 "%s,\n    &dj_desc_language_meta\n};\n\n"
                                 "const struct dj_desc_language dj_desc_%s "
                                 "=\n{\n    D_DESC_OBJECT_INIT(&dj_desc_%s_"
                                 "meta),\n    %s,\n    %s,\n    {\n"
                                 "        D_DESC_ORDER_%s,\n        %du,  // "
                                 "adjectives %s the noun\n        %du,  // "
                                 "adpositions %s their noun phrase\n"
                                 "        %du,  // articles\n        %du,  "
                                 "// a serial comma",
                                 lang->tag,
                                 lang->name,
                                 lang->tag,
                                 d_desc_gen_c_string(gen,
                                                     meta.data),
                                 lang->tag,
                                 lang->tag,
                                 d_desc_gen_c_string(gen,
                                                     lang->tag),
                                 d_desc_gen_c_string(gen,
                                                     lang->name),
                                 d_desc_gen_upper(gen,
                                                  prof[0],
                                                  "order"),
                                 (strcmp(prof[1],
                                         "after") == 0),
                                 prof[1],
                                 (strcmp(prof[2],
                                         "after") == 0),
                                 prof[2],
                                 (strcmp(prof[3],
                                         "yes") == 0),
                                 (strcmp(prof[4],
                                         "yes") == 0))
               : -1;
}

/**
 * @brief Whether a variant spells a word of the language's messages
 *        otherwise, and so has messages of its own (L34 B).
 *
 * @param[in] _variant  the variant.
 * @param[in] _lang     the language.
 * @return 1 when it does, else 0.
 */
static
int
d_internal_desc_gen_variant_respelt(
    const struct dj_desc_gen_variant* _variant,
    const struct dj_desc_gen_lang*    _lang
)
{
    size_t i = 0u;

    // each message, each run of letters in it
    for (i = 0u; i < _lang->messages.count; ++i)
    {
        const struct dj_desc_gen_message* const message =
            (const struct dj_desc_gen_message*)d_desc_gen_at(
                &_lang->messages,
                i);
        const char*                             at      = message->text;

        while (*at != '\0')
        {
            const char* end = at;

            while ( isalpha((unsigned char)*end) )
            {
                ++end;
            }

            if ( (end > at) &&
                 (d_internal_desc_gen_spelled(_variant,
                                              at,
                                              (size_t)(end - at),
                                              1) != NULL) )
            {
                return 1;
            }

            at = (end > at) ? end : at + 1;
        }
    }

    return 0;
}

/**
 * @brief A variant's messages, as it spells them, where it spells a word of
 *        them otherwise (L34 B); else none, and it has the language's.
 *
 * @param[in,out] _pack     the writing.
 * @param[in]     _variant  the variant.
 * @param[in]     _p        its tables' prefix.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_variant_messages(
    struct dj_internal_desc_gen_pack* _pack,
    const struct dj_desc_gen_variant* _variant,
    const char*                       _p
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               i    = 0u;
    int                                  held = 0;

    // spelled alike: the language's
    if (!d_internal_desc_gen_variant_respelt(_variant,
                                             lang))
    {
        return 0;
    }

    held = d_desc_gen_line(gen,
                           _pack->out,
                           "\nstatic const char* const %s_messages[] =\n{",
                           _p);

    // each message, respelled
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->messages.count) );
         ++i)
    {
        const struct dj_desc_gen_message* const message =
            (const struct dj_desc_gen_message*)d_desc_gen_at(&lang->messages,
                                                             i);
        struct dj_desc_gen_text                 text    = { NULL, 0u, 0u, 0u };

        held = d_desc_gen_put(gen,
                              &text,
                              "",
                              0u);
        held = (held == 0) ? d_internal_desc_gen_respell(gen,
                                                         &text,
                                                         _variant,
                                                         message->text)
                           : -1;
        held = (held == 0) ? d_desc_gen_line(gen,
                                             _pack->out,
                                             "    // %s\n    %s,",
                                             message->key,
                                             d_desc_gen_c_string(gen,
                                                                 text.data))
                           : -1;
    }

    return (held == 0) ? d_desc_gen_line(gen,
                                         _pack->out,
                                         "};")
                       : -1;
}

/**
 * @brief A variant's names (L34 B): its name in C, its tag in small letters
 *        with "_" for "-"; its tables' prefix; and its number flags, its own
 *        or the language's.
 *
 * @param[in,out] _pack     the writing.
 * @param[in]     _variant  the variant.
 * @param[in]     _flags    the language's number flags, as written.
 * @param[out]    _id       its name in C.
 * @param[out]    _p        its tables' prefix.
 * @param[out]    _written  its number flags, as written.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_variant_names(
    struct dj_internal_desc_gen_pack* _pack,
    const struct dj_desc_gen_variant* _variant,
    const char*                       _flags,
    struct dj_desc_gen_text*          _id,
    struct dj_desc_gen_text*          _p,
    struct dj_desc_gen_text*          _written
)
{
    struct dj_desc_gen* const gen  = _pack->gen;
    size_t                    i    = 0u;
    int                       held = d_desc_gen_put(gen,
                                                    _id,
                                                    "",
                                                    0u);

    // its tag in small letters, "_" for "-"
    for (i = 0u;
         ( (held == 0) &&
           (_variant->tag[i] != '\0') );
         ++i)
    {
        const char c = (_variant->tag[i] == '-')
                           ? '_'
                           : (char)tolower((unsigned char)_variant->tag[i]);

        held = d_desc_gen_put(gen,
                              _id,
                              &c,
                              1u);
    }

    held = (held == 0) ? d_desc_gen_format(gen,
                                           _p,
                                           "dj_internal_desc_%s",
                                           _id->data)
                       : -1;
    held = (held == 0) ? d_desc_gen_put(gen,
                                        _written,
                                        _variant->own_flags ? "" : _flags,
                                        _variant->own_flags ? 0u
                                                            : strlen(_flags))
                       : -1;

    // its own number flags
    for (i = 0u;
         ( (held == 0) &&
           (i < _variant->number_flags.count) );
         ++i)
    {
        held = d_desc_gen_format(gen,
                                 _written,
                                 (i > 0u) ? " | D_DESC_%s_%s" : "D_DESC_%s_%s",
                                 _pack->tag,
                                 d_desc_gen_ident(gen,
                                                  d_desc_gen_str(
                                                      &_variant->number_flags,
                                                      i),
                                                  1));
    }

    return held;
}

/**
 * @brief The words a variant writes as its language does where a style asks
 *        for -ize (DS115 C), as a table, where it has some; and the table's
 *        name, or "NULL".
 *
 * @param[in,out] _pack     the writing.
 * @param[in]     _variant  the variant.
 * @param[in]     _p        its tables' prefix.
 * @param[out]    _name     the table's name, or "NULL".
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_ize(
    struct dj_internal_desc_gen_pack* _pack,
    const struct dj_desc_gen_variant* _variant,
    const char*                       _p,
    struct dj_desc_gen_text*          _name
)
{
    struct dj_desc_gen_text head = { NULL, 0u, 0u, 0u };

    // none: NULL in its place
    if (_variant->ize.count == 0u)
    {
        return d_desc_gen_put(_pack->gen,
                              _name,
                              "NULL",
                              4u);
    }

    return ( (d_desc_gen_format(_pack->gen,
                                _name,
                                "%s_ize",
                                _p) == 0) &&
             (d_desc_gen_format(_pack->gen,
                                &head,
                                "\n// the words %s writes as %s does where "
                                "a style asks for\n// -ize (DS115 C): its "
                                "spelling, then %s's\nstatic const char* "
                                "const %s[] =",
                                _variant->name,
                                _pack->lang->name,
                                _pack->lang->name,
                                _name->data) == 0) )
               ? d_internal_desc_gen_table(_pack,
                                           head.data,
                                           &_variant->ize)
               : -1;
}

/**
 * @brief A variant itself (L34 B): the language's in all but its tag, name,
 *        number flags, readings, messages where it has its own, and lexicon.
 *
 * @param[in,out] _pack     the writing.
 * @param[in]     _variant  the variant.
 * @param[in]     _id       its name in C.
 * @param[in]     _p        its tables' prefix.
 * @param[in]     _hooks    the language's hooks, as written.
 * @param[in]     _flags    its number flags, as written.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_variant_language(
    struct dj_internal_desc_gen_pack* _pack,
    const struct dj_desc_gen_variant* _variant,
    const char*                       _id,
    const char*                       _p,
    const char* const*                _hooks,
    const char*                       _flags
)
{
    struct dj_desc_gen* const            gen   = _pack->gen;
    const struct dj_desc_gen_lang* const lang  = _pack->lang;
    const char* const* const             prof  = lang->profile;
    const int                            words = ( (lang->number_words !=
                                                    NULL) &&
                                                   (lang->number_words->count
                                                    > 0u) );
    struct dj_desc_gen_text              ize   = { NULL, 0u, 0u, 0u };
    const int                            held  = d_internal_desc_gen_ize(
                                                     _pack,
                                                     _variant,
                                                     _p,
                                                     &ize);

    return (held != 0) ? -1
        : d_desc_gen_line(gen,
                           _pack->out,
                           "\nconst struct dj_desc_language dj_desc_%s =\n{"
                           "\n    D_DESC_OBJECT_INIT(&dj_desc_%s_meta),\n"
                           "    %s,\n    %s,\n    {\n        D_DESC_ORDER_%s,"
                           "\n        %du,\n        %du,\n        %du,\n"
                           "        %du,\n        { 0u, 0u, 0u },\n"
                           "        %s,\n        %s\n    },\n"
                           "    &%s_layout,\n    &%s_morphology,\n    %s,\n"
                           "    %s,\n    %s,\n    %s,\n    %s,\n    %s,\n"
                           "    %s_forms,\n    %s\n      "
                           "%s_readings,\n      %s, %s },\n    %s_messages,\n"
                           "    %s%s,\n    %s_lexicon,\n"
                           "    %s_grammar,\n    NULL,\n    %s%s\n};",
                           _id,
                           _id,
                           d_desc_gen_c_string(gen,
                                               _variant->tag),
                           d_desc_gen_c_string(gen,
                                               _variant->name),
                           d_desc_gen_upper(gen,
                                            prof[0],
                                            "order"),
                           (strcmp(prof[1],
                                   "after") == 0),
                           (strcmp(prof[2],
                                   "after") == 0),
                           (strcmp(prof[3],
                                   "yes") == 0),
                           (strcmp(prof[4],
                                   "yes") == 0),
                           d_desc_gen_c_string(gen,
                                               prof[5]),
                           d_desc_gen_c_string(gen,
                                               prof[6]),
                           _pack->p,
                           _pack->p,
                           _hooks[0],
                           _hooks[1],
                           _hooks[2],
                           _hooks[3],
                           _hooks[4],
                           (_flags[0] != '\0') ? _flags : "0u",
                           _pack->p,
                           d_internal_desc_gen_spelling(gen,
                                                        _pack->p,
                                                        lang),
                           _p,
                           (_variant->ize.count > 0u) ? ize.data : "NULL",
                           d_internal_desc_gen_spelling_end(gen,
                                                            _pack->p,
                                                            lang),
                           d_internal_desc_gen_variant_respelt(_variant,
                                                               lang)
                               ? _p
                               : _pack->p,
                           words ? _pack->p : "NULL",
                           words ? "_number_words" : "",
                           _p,
                           _pack->p,
                           (lang->message_ways.count > 0u) ? _pack->p
                                                           : "NULL",
                           (lang->message_ways.count > 0u) ? "_message_ways"
                                                           : "");
}

/**
 * @brief Each variant of the language (L34 B): its class, based on the
 *        language's; its readings, lexicon and messages as it spells them;
 *        and itself. It shares the language's grammar, so that a pack checked
 *        for one is checked for both.
 *
 * @param[in,out] _pack   the writing.
 * @param[in]     _hooks  the language's hooks, as written.
 * @param[in]     _flags  the language's number flags, as written.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_variants(
    struct dj_internal_desc_gen_pack* _pack,
    const char* const*                _hooks,
    const char*                       _flags
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               v    = 0u;
    size_t                               i    = 0u;
    int                                  held = 0;

    // each variant
    for (v = 0u;
         ( (held == 0) &&
           (v < lang->variants.count) );
         ++v)
    {
        const struct dj_desc_gen_variant* const variant =
            (const struct dj_desc_gen_variant*)d_desc_gen_at(&lang->variants,
                                                             v);
        struct dj_desc_gen_text  id      = { NULL, 0u, 0u, 0u };
        struct dj_desc_gen_text  p       = { NULL, 0u, 0u, 0u };
        struct dj_desc_gen_text  head    = { NULL, 0u, 0u, 0u };
        struct dj_desc_gen_text  flags   = { NULL, 0u, 0u, 0u };
        struct dj_desc_gen_array lines;  // filled before it is read

        d_desc_gen_array_init(&lines,
                              sizeof(const char*));
        held = d_internal_desc_gen_variant_names(_pack,
                                                 variant,
                                                 _flags,
                                                 &id,
                                                 &p,
                                                 &flags);

        // its lexicon's lines: the language's, as the variant spells them
        for (i = 0u;
             ( (held == 0) &&
               (i < lang->lex.count) );
             ++i)
        {
            const char* const line = d_internal_desc_gen_variant_line(
                gen,
                variant,
                d_desc_gen_str(&lang->lex,
                               i));

            held = (line == NULL)     ? -1
                 : (line[0] == '\0') ? 0
                                      : d_desc_gen_push_str(gen,
                                                            &lines,
                                                            line);
        }

        held = (held == 0)
                   ? d_desc_gen_line(gen,
                                     _pack->out,
                                     "\n\n// dj_desc_%s_meta\n//   constant: "
                                     "%s's class, based on %s's: a variant\n"
                                     "// of it, as it spells (L34 B).\nconst "
                                     "struct dj_desc_meta dj_desc_%s_meta =\n"
                                     "{\n    \"dj_desc_%s\",\n    &dj_desc_%s"
                                     "_meta\n};",
                                     id.data,
                                     variant->name,
                                     lang->name,
                                     id.data,
                                     id.data,
                                     lang->tag)
                   : -1;
        held = (held == 0) ? d_internal_desc_gen_readings(_pack,
                                                          p.data,
                                                          variant)
                           : -1;
        held = (held == 0) ? d_desc_gen_format(gen,
                                               &head,
                                               "\n// %s's core lexicon, as it "
                                               "spells: %s's, its entries' "
                                               "senses the same\nstatic const "
                                               "char* const %s_lexicon[] =",
                                               variant->name,
                                               lang->name,
                                               p.data)
                           : -1;
        held = (held == 0) ? d_internal_desc_gen_line_table(_pack,
                                                            head.data,
                                                            &lines)
                           : -1;
        held = (held == 0) ? d_internal_desc_gen_variant_messages(_pack,
                                                                  variant,
                                                                  p.data)
                           : -1;
        held = (held == 0) ? d_internal_desc_gen_variant_language(_pack,
                                                                  variant,
                                                                  id.data,
                                                                  p.data,
                                                                  _hooks,
                                                                  flags.data)
                           : -1;
    }

    return held;
}

/**
 * @brief The language's number flags' constants, "D_DESC_FR_NUMBER_A |
 *        D_DESC_FR_NUMBER_B", or "" where it has none.
 *
 * @param[in,out] _pack   the writing.
 * @param[in,out] _flags  the text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_number_flags(
    struct dj_internal_desc_gen_pack* _pack,
    struct dj_desc_gen_text*          _flags
)
{
    struct dj_desc_gen* const            gen  = _pack->gen;
    const struct dj_desc_gen_lang* const lang = _pack->lang;
    size_t                               i    = 0u;
    int                                  held = d_desc_gen_put(gen,
                                                               _flags,
                                                               "",
                                                               0u);

    // each flag's constant, after the one before it
    for (i = 0u;
         ( (held == 0) &&
           (i < lang->number_flags.count) );
         ++i)
    {
        held = d_desc_gen_format(gen,
                                 _flags,
                                 (i > 0u) ? " | D_DESC_%s_%s" : "D_DESC_%s_%s",
                                 _pack->tag,
                                 d_desc_gen_ident(gen,
                                                  d_desc_gen_str(
                                                      &lang->number_flags,
                                                      i),
                                                  1));
    }

    return held;
}

/**
 * @brief The pack's sixth section's rest: the language's tables, the
 *        functions that hold what tables cannot, and its number flags.
 *
 * @param[in,out] _pack  the writing.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pack_language(
    struct dj_internal_desc_gen_pack* _pack
)
{
    struct dj_desc_gen* const            gen   = _pack->gen;
    const struct dj_desc_gen_lang* const lang  = _pack->lang;
    const char* const* const             prof  = lang->profile;
    const int                            words = ( (lang->number_words !=
                                                    NULL) &&
                                                   (lang->number_words->count
                                                    > 0u) );
    const int                            ways  = (lang->message_ways.count > 0);
    struct dj_desc_gen_text              flags = { NULL, 0u, 0u, 0u };
    const char*                          hooks[D_DESC_GEN_HOOKS] = { NULL };
    size_t                               i     = 0u;
    int                                  held  =
        d_internal_desc_gen_number_flags(_pack,
                                         &flags);

    // its hooks, or NULL
    for (i = 0u; i < D_DESC_GEN_HOOKS; ++i)
    {
        hooks[i] = (lang->hooks[i] != NULL) ? lang->hooks[i] : "NULL";
    }

    held = (held == 0) ? d_internal_desc_gen_pack_profile(_pack) : -1;
    held = (held == 0)
               ? d_desc_gen_line(gen,
                                 _pack->out,
                                 "        { 0u, 0u, 0u },\n        %s,\n"
                                 "        %s\n    },\n    &%s_layout,\n"
                                 "    &%s_morphology,\n    %s,\n    %s,\n"
                                 "    %s,\n    %s,\n    %s,\n    %s,\n"
                                 "    %s_forms,\n    %s\n      "
                                 "%s_readings,\n      NULL, %s },\n"
                                 "    %s_messages,",
                                 d_desc_gen_c_string(gen,
                                                     prof[5]),
                                 d_desc_gen_c_string(gen,
                                                     prof[6]),
                                 _pack->p,
                                 _pack->p,
                                 hooks[0],
                                 hooks[1],
                                 hooks[2],
                                 hooks[3],
                                 hooks[4],
                                 (flags.size > 0u) ? flags.data : "0u",
                                 _pack->p,
                                 d_internal_desc_gen_spelling(gen,
                                                              _pack->p,
                                                              lang),
                                 _pack->p,
                                 d_internal_desc_gen_spelling_end(gen,
                                                                  _pack->p,
                                                                  lang),
                                 _pack->p)
               : -1;

    held = (held == 0)
               ? d_desc_gen_line(gen,
                                 _pack->out,
                                 "    %s%s,\n    %s_lexicon,\n"
                                 "    %s_grammar,\n    NULL,  // none in C; "
                                 "a C++ language's object (DLanguage)\n"
                                 "    %s%s\n};",
                                 words ? _pack->p : "NULL",
                                 words ? "_number_words" : "",
                                 _pack->p,
                                 _pack->p,
                                 ways ? _pack->p : "NULL",
                                 ways ? "_message_ways" : "")
               : -1;

    // each variant (L34 B)
    held = (held == 0) ? d_internal_desc_gen_pack_variants(
                             _pack,
                             hooks,
                             (flags.size > 0u) ? flags.data : "0u")
                       : -1;

    return (held == 0)
               ? d_desc_gen_line(gen,
                                 _pack->out,
                                 "\n#endif  // D_CFG_DESC_%s\n",
                                 d_desc_gen_upper(gen,
                                                  lang->name,
                                                  lang->tag))
               : -1;
}

/*
d_desc_gen_write_pack_c
  Makes a language's pack, desc_<tag>_data.c: its profile, its feature layout,
its forms and the rules that make them, the tables its functions read, its
messages, its core lexicon and grammar as lines, and the language itself.
*/
int
d_desc_gen_write_pack_c(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const struct dj_desc_gen_lang* _lang
)
{
    struct dj_desc_gen_text          out  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text          p    = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text          path = { NULL, 0u, 0u, 0u };
    struct dj_internal_desc_gen_pack pack;  // filled before it is read
    int                              held = 0;

    held      = d_desc_gen_format(_gen,
                                  &p,
                                  "dj_internal_desc_%s",
                                  _lang->tag);
    held      = (held == 0) ? d_desc_gen_format(_gen,
                                                &path,
                                                "src/djinterp/c/desc/"
                                                "desc_%s_data.c",
                                                _lang->tag)
                            : -1;
    pack.gen  = _gen;
    pack.data = _data;
    pack.lang = _lang;
    pack.p    = p.data;
    pack.tag  = d_desc_gen_upper(_gen,
                                 _lang->tag,
                                 _lang->tag);
    pack.out  = &out;
    held      = ( (held == 0) &&
                  (pack.tag != NULL) ) ? d_internal_desc_gen_pack_head(&pack)
                                       : -1;
    held      = (held == 0) ? d_internal_desc_gen_pack_layout(&pack) : -1;
    held      = (held == 0) ? d_internal_desc_gen_pack_forms(&pack) : -1;
    held      = (held == 0) ? d_internal_desc_gen_pack_words(&pack) : -1;
    held      = (held == 0) ? d_internal_desc_gen_pack_lines(&pack) : -1;
    held      = (held == 0) ? d_internal_desc_gen_pack_language(&pack) : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             path.data,
                                             &out)
                       : -1;
}


//==============================================================================
// 4.  ITS TABLES DECLARED, AND ITS QUESTIONS
//==============================================================================

/**
 * @brief Each lists file's tables declared, under its name, by stem.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _lang  the language, read whole.
 * @param[in,out] _out   the header's text.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_externs(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang,
    struct dj_desc_gen_text*       _out
)
{
    size_t i    = 0u;
    size_t k    = 0u;
    int    held = 0;

    // each lists file, by stem: its tables
    for (i = 0u;
         ( (held == 0) &&
           (i < _lang->lists.count) );
         ++i)
    {
        const struct dj_desc_gen_lists* const lists =
            (const struct dj_desc_gen_lists*)d_desc_gen_at(&_lang->lists,
                                                           i);

        held = d_desc_gen_line(_gen,
                               _out,
                               "// %s.def",
                               lists->stem);

        // each line's table
        for (k = 0u;
             ( (held == 0) &&
               (k < lists->lines.count) );
             ++k)
        {
            held = d_desc_gen_line(
                _gen,
                _out,
                "extern const char* const dj_internal_desc_%s_%s_%s[];",
                _lang->tag,
                d_desc_gen_ident(_gen,
                                 lists->stem,
                                 0),
                d_desc_gen_ident(_gen,
                                 ((const struct dj_desc_gen_named*)
                                      d_desc_gen_at(&lists->lines,
                                                    k))->name,
                                 0));
        }

        held = (held == 0) ? d_desc_gen_line(_gen,
                                             _out,
                                             "")
                           : -1;
    }

    return held;
}

/*
d_desc_gen_write_pack_h
  Makes desc_<tag>_data.h: the tables a language's functions read, declared,
each lists file's under its name.
*/
int
d_desc_gen_write_pack_h(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang
)
{
    struct dj_desc_gen_text out   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text path  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text what  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text from  = { NULL, 0u, 0u, 0u };
    const char*             paragraphs[2] = { NULL };
    const char* const       tag   = d_desc_gen_upper(_gen,
                                                     _lang->tag,
                                                     _lang->tag);
    int                     held  = (tag != NULL) ? 0 : -1;

    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &path,
                                           "src/djinterp/c/desc/"
                                           "desc_%s_data.h",
                                           _lang->tag)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &what,
                                           "the tables desc's %s functions "
                                           "read (desc_%s.c), as "
                                           "desc_%s_data.c defines them: "
                                           "each a list of words, "
                                           "NULL-ended.",
                                           _lang->name,
                                           _lang->tag,
                                           _lang->tag)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &from,
                                           "the .def files of "
                                           D_DESC_GEN_RES "/%s",
                                           _lang->tag)
                       : -1;
    paragraphs[0] = what.data;
    paragraphs[1] = (held == 0) ? d_desc_gen_generated(_gen,
                                                       from.data)
                                : NULL;
    held = (paragraphs[1] != NULL) ? d_desc_gen_banner(_gen,
                                                       &out,
                                                       path.data,
                                                       paragraphs,
                                                       2u)
                                   : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "\n#ifndef DJINTERP_C_DESC_DESC_%s_"
                                         "DATA_H\n#define DJINTERP_C_DESC_"
                                         "DESC_%s_DATA_H 1\n",
                                         tag,
                                         tag)
                       : -1;

    held = (held == 0) ? d_internal_desc_gen_externs(_gen,
                                                     _lang,
                                                     &out)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "\n#endif  // DJINTERP_C_DESC_DESC_"
                                         "%s_DATA_H\n",
                                         tag)
                       : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             path.data,
                                             &out)
                       : -1;
}

/*
d_desc_gen_write_elicit_c
  Makes desc_<tag>_elicit_data.c: a language's word-form questions (elicit.def)
as the lines desc_elicit.c reads, comments and blank lines left out, in a unit
of their own, so that a program that never asks about a word links none of it.
*/
int
d_desc_gen_write_elicit_c(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang,
    const char*                    _path
)
{
    struct dj_desc_gen_text  out   = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  path  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  what  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_text  from  = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_array lines;  // filled before it is read
    const char*              paragraphs[2] = { NULL };
    const char* const        knob  = d_desc_gen_upper(_gen,
                                                      _lang->name,
                                                      _lang->tag);
    size_t                   i     = 0u;
    int                      held  = (knob != NULL) ? 0 : -1;

    d_desc_gen_array_init(&lines,
                          sizeof(struct dj_desc_gen_line));
    held = (held == 0) ? d_desc_gen_logical(_gen,
                                            _path,
                                            &lines)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &path,
                                           "src/djinterp/c/desc/"
                                           "desc_%s_elicit_data.c",
                                           _lang->tag)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &what,
                                           "The word form's questions in %s "
                                           "(desc_elicit.h): elicit.def's "
                                           "lines, which d_desc_elicit_new "
                                           "reads.",
                                           _lang->name)
                       : -1;
    held = (held == 0) ? d_desc_gen_format(_gen,
                                           &from,
                                           D_DESC_GEN_RES "/%s/elicit.def",
                                           _lang->tag)
                       : -1;
    paragraphs[0] = what.data;
    paragraphs[1] = (held == 0) ? d_desc_gen_generated(_gen,
                                                       from.data)
                                : NULL;
    held = (paragraphs[1] != NULL) ? d_desc_gen_banner(_gen,
                                                       &out,
                                                       path.data,
                                                       paragraphs,
                                                       2u)
                                   : -1;
    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 &out,
                                 "\n// std\n#include <stddef.h>  // NULL\n"
                                 "// djinterp\n#include \"../../../../inc/"
                                 "djinterp/c/desc/desc_%s.h\"  // "
                                 "dj_desc_%s_elicit\n\n\n"
                                 "#if D_CFG_DESC_%s\n\n// dj_desc_%s_elicit"
                                 "\n//   constant: elicit.def's lines, "
                                 "NULL-ended.\nconst char* const "
                                 "dj_desc_%s_elicit[] =\n{",
                                 _lang->tag,
                                 _lang->tag,
                                 knob,
                                 _lang->tag,
                                 _lang->tag)
               : -1;

    // each logical line
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        held = d_desc_gen_line(
            _gen,
            &out,
            "    %s,",
            d_desc_gen_c_string(_gen,
                                ((const struct dj_desc_gen_line*)
                                     d_desc_gen_at(&lines,
                                                   i))->text));
    }

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         &out,
                                         "    NULL\n};\n\n#endif  // "
                                         "D_CFG_DESC_%s\n",
                                         knob)
                       : -1;

    return (held == 0) ? d_desc_gen_add_file(_gen,
                                             path.data,
                                             &out)
                       : -1;
}
