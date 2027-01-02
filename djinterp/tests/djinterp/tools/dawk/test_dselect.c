/*******************************************************************************
* djinterp [tools]                                                test_dselect.c
*
* Exercises the selector engine of `dmatch.h` and `dss.h`: the attribute
* tests on text, the Selectors Level 4 pseudo-classes (:not :is :has
* :first-child :last-child :only-child :nth-child :nth-last-child), relative
* selectors inside :has, contiguity of nested selector lists, and the parser's
* `a[x] [y]` warning.
*
*
* requires:  C11
* path:      /tests/djinterp/tools/dawk/test_dselect.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2027.01.01
*******************************************************************************/
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dmatch.h"  // d_match_rule,
                                                         // d_match_unsupported
#include "../../../../inc/djinterp/tools/dawk/dnode.h"   // dj_node_tree,
                                                         // d_node_add
#include "../../../../inc/djinterp/tools/dawk/dss.h"     // dj_dss_sheet,
                                                         // d_dss_parse
// std
#include <stdbool.h>  // bool
#include <stdio.h>    // printf, snprintf
#include <string.h>   // strcmp, strlen, strncat


// D_TESTS_NONE
//   constant: no node, where d_tests_select_expect() is given fewer than
// three.
#define D_TESTS_NONE 999u

// dj_tests_select_tree
//   struct: the fixture's tree, and the index of each node the tests name:
//
//     file
//       fn(name=a)  > param(n=1) param(n=2) param(n=3) body > ret(lang=en)
//       fn(name=b)  > param(n=1) body
//       fn(name=c, lang=english)  > body
//       decl(name=d, lang=en-US, words="static  const<tab>volatile")
struct dj_tests_select_tree
{
    struct dj_node_tree* tree;
    uint32_t             file;
    uint32_t             fn_a;
    uint32_t             fn_b;
    uint32_t             fn_c;
    uint32_t             decl_d;
    uint32_t             params_a[3];
    uint32_t             param_b;
    uint32_t             body_a;
    uint32_t             body_b;
    uint32_t             body_c;
    uint32_t             ret;
};

static int                         dj_internal_failed  = 0;
static struct dj_tests_select_tree dj_internal_fixture = {0};

/**
 * @brief Counts a check that fails, and names it.
 *
 * @param[in] _ok    whether the check held.
 * @param[in] _what  what it checked, printed when it did not hold.
 */
static
void
d_tests_check(
    bool        _ok,
    const char* _what
)
{
    // a failed check is named
    if (!_ok)
    {
        printf("  FAIL %s\n",
               _what);
        ++dj_internal_failed;
    }

    return;
}

/**
 * @brief Builds the fixture's tree into dj_internal_fixture.
 */
static
void
d_tests_select_build(void)
{
    struct dj_tests_select_tree* const f = &dj_internal_fixture;

    f->tree = d_node_tree_new();
    f->file = d_node_add(f->tree,
                         D_DSS_NO_INDEX,
                         "file");
    f->fn_a = d_node_add(f->tree,
                         f->file,
                         "fn");
    (void)d_node_set_attribute(f->tree,
                               f->fn_a,
                               "name",
                               "a");

    // fn a's three params, numbered from 1
    for (int k = 0; k < 3; ++k)
    {
        const char n[2] = { (char)('1' + k), 0 };

        f->params_a[k] = d_node_add(f->tree,
                                    f->fn_a,
                                    "param");
        (void)d_node_set_attribute(f->tree,
                                   f->params_a[k],
                                   "n",
                                   n);
    }

    f->body_a = d_node_add(f->tree,
                           f->fn_a,
                           "body");
    f->ret    = d_node_add(f->tree,
                           f->body_a,
                           "ret");
    (void)d_node_set_attribute(f->tree,
                               f->ret,
                               "lang",
                               "en");
    f->fn_b = d_node_add(f->tree,
                         f->file,
                         "fn");
    (void)d_node_set_attribute(f->tree,
                               f->fn_b,
                               "name",
                               "b");
    f->param_b = d_node_add(f->tree,
                            f->fn_b,
                            "param");
    (void)d_node_set_attribute(f->tree,
                               f->param_b,
                               "n",
                               "1");
    f->body_b = d_node_add(f->tree,
                           f->fn_b,
                           "body");
    f->fn_c   = d_node_add(f->tree,
                           f->file,
                           "fn");
    (void)d_node_set_attribute(f->tree,
                               f->fn_c,
                               "name",
                               "c");
    (void)d_node_set_attribute(f->tree,
                               f->fn_c,
                               "lang",
                               "english");
    f->body_c = d_node_add(f->tree,
                           f->fn_c,
                           "body");
    f->decl_d = d_node_add(f->tree,
                           f->file,
                           "decl");
    (void)d_node_set_attribute(f->tree,
                               f->decl_d,
                               "name",
                               "d");
    (void)d_node_set_attribute(f->tree,
                               f->decl_d,
                               "lang",
                               "en-US");
    (void)d_node_set_attribute(f->tree,
                               f->decl_d,
                               "words",
                               "static  const\tvolatile");

    return;
}

/**
 * @brief Writes the nodes, in index order, that a sheet's first rule selects.
 *
 * @param[in]  _sheet_text  the sheet.
 * @param[out] _out         the indices, separated by spaces, or "PARSE: "
 *                          and the parser's message when the sheet does not
 *                          parse.
 * @param[in]  _size        the size of `_out`.
 */
static
void
d_tests_select_matches(
    const char* _sheet_text,
    char*       _out,
    size_t      _size
)
{
    struct dj_dss_error        error = {0};
    struct dj_dss_sheet* const sheet = d_dss_parse(_sheet_text,
                                                   strlen(_sheet_text),
                                                   &error);

    _out[0] = 0;

    // a sheet that does not parse says why
    if (!sheet)
    {
        snprintf(_out,
                 _size,
                 "PARSE: %s",
                 error.message ? error.message : "?");

        return;
    }

    const struct dj_dss_rule* const rule = d_dss_rule_at(sheet,
                                                         0);

    // every node, in index order
    for (uint32_t n = 0;
         n < (uint32_t)d_node_count(dj_internal_fixture.tree);
         ++n)
    {
        // a node the rule does not select
        if (!d_match_rule(sheet,
                          dj_internal_fixture.tree,
                          n,
                          rule))
        {
            continue;
        }

        char item[16] = {0};

        snprintf(item,
                 sizeof(item),
                 "%s%u",
                 _out[0] ? " " : "",
                 n);
        strncat(_out,
                item,
                _size - strlen(_out) - 1);
    }

    d_dss_free(sheet);

    return;
}

/**
 * @brief Checks that a sheet's first rule selects exactly the nodes given.
 *
 * @param[in] _sheet_text  the sheet.
 * @param[in] _first       the first node selected, in index order, or
 *                         D_TESTS_NONE for none at all.
 * @param[in] _second      the second, or D_TESTS_NONE.
 * @param[in] _third       the third, or D_TESTS_NONE.
 *
 * A mismatch is printed with what was selected and what was wanted.
 */
static
void
d_tests_select_expect(
    const char* _sheet_text,
    uint32_t    _first,
    uint32_t    _second,
    uint32_t    _third
)
{
    const uint32_t ids[3]   = { _first, _second, _third };
    char           want[64] = {0};
    char           got[256] = {0};

    // the wanted indices, separated by spaces
    for (size_t k = 0; k < 3; ++k)
    {
        // fewer than three
        if (ids[k] == D_TESTS_NONE)
        {
            break;
        }

        char item[16] = {0};

        snprintf(item,
                 sizeof(item),
                 "%s%u",
                 want[0] ? " " : "",
                 ids[k]);
        strncat(want,
                item,
                sizeof(want) - strlen(want) - 1);
    }

    d_tests_select_matches(_sheet_text,
                           got,
                           sizeof(got));

    // what was selected is not what was wanted
    if (strcmp(got,
               want) != 0)
    {
        printf("  FAIL %-44s got [%s] want [%s]\n",
               _sheet_text,
               got,
               want);
        ++dj_internal_failed;
    }

    return;
}

/*
d_tests_select_text
  The attribute tests on text, as Selectors Level 4 has them.
  Tests the following:
  - ~= finds a word whole, first, between and last, whatever white space parts
    them
  - ~= finds no part of a word, no two words, and no empty one
  - |= finds the value itself and the value before a hyphen, and nothing else
    that begins with it
  - ^=, $= and *= find a prefix, a suffix and a substring
  - an empty prefix, suffix or substring matches nothing
*/
static
void
d_tests_select_text(void)
{
    static const char* const found[] =
    {
        "[words~=static]",
        "[words~=const]",
        "[words~=volatile]",
        "[words^=stat]",
        "[words$=tile]",
        "[words*=\"  const\"]"
    };
    static const char* const missed[] =
    {
        "[words~=cons]",
        "[words~=onst]",
        "[words~=\"static  const\"]",
        "[words~=\"\"]",
        "[words^=\"\"]",
        "[words$=\"\"]",
        "[words*=\"\"]",
        "[words^=const]",
        "[words$=const]",
        "[lang|=e]"
    };

    const struct dj_tests_select_tree* const f = &dj_internal_fixture;

    char sheet[64] = {0};

    // each finds the declaration alone
    for (size_t k = 0;
         k < (sizeof(found) / sizeof(found[0]));
         ++k)
    {
        snprintf(sheet,
                 sizeof(sheet),
                 "%s { x: 1; }",
                 found[k]);
        d_tests_select_expect(sheet,
                              f->decl_d,
                              D_TESTS_NONE,
                              D_TESTS_NONE);
    }

    // each finds nothing
    for (size_t k = 0;
         k < (sizeof(missed) / sizeof(missed[0]));
         ++k)
    {
        snprintf(sheet,
                 sizeof(sheet),
                 "%s { x: 1; }",
                 missed[k]);
        d_tests_select_expect(sheet,
                              D_TESTS_NONE,
                              D_TESTS_NONE,
                              D_TESTS_NONE);
    }

    // en is en and en-US, and not english
    d_tests_select_expect("[lang|=en] { x: 1; }",
                          f->ret,
                          f->decl_d,
                          D_TESTS_NONE);
    d_tests_select_expect("[lang|=en-US] { x: 1; }",
                          f->decl_d,
                          D_TESTS_NONE,
                          D_TESTS_NONE);

    return;
}

/*
d_tests_select_structural
  The structural pseudo-classes, each against the fixture.
  Tests the following:
  - :first-child, :last-child and :only-child
  - :nth-child with a number, odd, 2n, n + 2 and -n+2
  - :nth-last-child
*/
static
void
d_tests_select_structural(void)
{
    const struct dj_tests_select_tree* const f = &dj_internal_fixture;

    d_tests_select_expect("param:first-child { x: 1; }",
                          f->params_a[0],
                          f->param_b,
                          D_TESTS_NONE);
    d_tests_select_expect("param:last-child { x: 1; }",
                          D_TESTS_NONE,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("*:only-child { x: 1; }",
                          f->ret,
                          f->body_c,
                          D_TESTS_NONE);
    d_tests_select_expect("param:nth-child(2) { x: 1; }",
                          f->params_a[1],
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("param:nth-child(odd) { x: 1; }",
                          f->params_a[0],
                          f->params_a[2],
                          f->param_b);
    d_tests_select_expect("param:nth-child(2n) { x: 1; }",
                          f->params_a[1],
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("param:nth-child(n + 2) { x: 1; }",
                          f->params_a[1],
                          f->params_a[2],
                          D_TESTS_NONE);
    // fn b's own param is first of two children, so it is in both of these
    d_tests_select_expect("param:nth-child(-n+2) { x: 1; }",
                          f->params_a[0],
                          f->params_a[1],
                          f->param_b);
    d_tests_select_expect("param:nth-last-child(2) { x: 1; }",
                          f->params_a[2],
                          f->param_b,
                          D_TESTS_NONE);

    return;
}

/*
d_tests_select_logical
  The logical pseudo-classes.
  Tests the following:
  - :not of an attribute selector
  - :is of a list
*/
static
void
d_tests_select_logical(void)
{
    const struct dj_tests_select_tree* const f = &dj_internal_fixture;

    d_tests_select_expect("fn:not([name=a]) { x: 1; }",
                          f->fn_b,
                          f->fn_c,
                          D_TESTS_NONE);
    d_tests_select_expect(":is(fn[name=a], decl) { x: 1; }",
                          f->fn_a,
                          f->decl_d,
                          D_TESTS_NONE);

    return;
}

/*
d_tests_select_has
  :has, in its relative forms.
  Tests the following:
  - a child, a descendant and a path of children
  - a next sibling and a following one
  - :has inside :not, and :not of :has
*/
static
void
d_tests_select_has(void)
{
    const struct dj_tests_select_tree* const f = &dj_internal_fixture;

    d_tests_select_expect("fn:has(> param) { x: 1; }",
                          f->fn_a,
                          f->fn_b,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:has(ret) { x: 1; }",
                          f->fn_a,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:has(> body > ret) { x: 1; }",
                          f->fn_a,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:has(> ret) { x: 1; }",
                          D_TESTS_NONE,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:has(+ fn) { x: 1; }",
                          f->fn_a,
                          f->fn_b,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:has(... decl) { x: 1; }",
                          f->fn_a,
                          f->fn_b,
                          f->fn_c);
    d_tests_select_expect("fn:not(:has(ret)) { x: 1; }",
                          f->fn_b,
                          f->fn_c,
                          D_TESTS_NONE);
    d_tests_select_expect("file:has(fn[name=c]) { x: 1; }",
                          f->file,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:not(:has(> param)) { x: 1; }",
                          f->fn_c,
                          D_TESTS_NONE,
                          D_TESTS_NONE);

    return;
}

/*
d_tests_select_together
  :has and a combinator in one selector: the one may look at every node after
its own, and waits until the other holds.
  Tests the following:
  - :has, or :not of it, on the node a combinator leads to
  - the same on the node it leads from
  - :has beside an attribute, inside :is
*/
static
void
d_tests_select_together(void)
{
    const struct dj_tests_select_tree* const f = &dj_internal_fixture;

    d_tests_select_expect("fn + fn:has(... decl) { x: 1; }",
                          f->fn_b,
                          f->fn_c,
                          D_TESTS_NONE);
    d_tests_select_expect("fn[name=b] + :not(:has(ret)) { x: 1; }",
                          f->fn_c,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("fn[name=a] + fn:not(:has(> param)) { x: 1; }",
                          D_TESTS_NONE,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:has(ret) ... fn { x: 1; }",
                          f->fn_b,
                          f->fn_c,
                          D_TESTS_NONE);
    d_tests_select_expect("fn:has(> param) + fn:not(:has(> param)) { x: 1; }",
                          f->fn_c,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("file > :is(:has(ret), fn[name=c]) { x: 1; }",
                          f->fn_a,
                          f->fn_c,
                          D_TESTS_NONE);

    return;
}

/*
d_tests_select_siblings
  The links a look back and a count are read from.
  Tests the following:
  - each child's previous sibling is the one whose next it is, and a first
    child has none
  - a root has none
  - a child that is not there is counted on neither side
*/
static
void
d_tests_select_siblings(void)
{
    const struct dj_tests_select_tree* const f = &dj_internal_fixture;

    const uint32_t children[4] = { f->params_a[0], f->params_a[1],
                                   f->params_a[2], f->body_a };
    uint32_t       before      = D_DSS_NO_INDEX;
    bool           linked      =
        (d_node_at(f->tree,
                   f->file)->previous_sibling == D_DSS_NO_INDEX);

    // fn a's children, each against the one before it
    for (size_t k = 0u; k < 4u; ++k)
    {
        linked = ( (linked) &&
                   (d_node_at(f->tree,
                              children[k])->previous_sibling == before) );
        before = children[k];
    }

    d_tests_check(linked,
                  "each child links to the one before it");

    // the first param, as a placeholder for one the file does not carry
    d_node_at(f->tree,
              f->params_a[0])->present = false;
    d_tests_select_expect("param[n=2]:first-child { x: 1; }",
                          f->params_a[1],
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("param[n=3]:nth-child(2) { x: 1; }",
                          f->params_a[2],
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_tests_select_expect("body:nth-child(3) { x: 1; }",
                          f->body_a,
                          D_TESTS_NONE,
                          D_TESTS_NONE);
    d_node_at(f->tree,
              f->params_a[0])->present = true;

    return;
}

/*
d_tests_select_lists
  Nested lists stay contiguous.
  Tests the following:
  - a rule list whose members nest lists of their own
*/
static
void
d_tests_select_lists(void)
{
    const struct dj_tests_select_tree* const f = &dj_internal_fixture;

    d_tests_select_expect(
        "fn:not(:has(param), :is([name=a])), decl:not(:has(x)) { x: 1; }",
        f->fn_c,
        f->decl_d,
        D_TESTS_NONE);

    return;
}

/*
d_tests_select_refusals
  What the parser refuses, or reports.
  Tests the following:
  - a misspelt pseudo-class inside :not is reported
  - a structural pseudo-class takes no argument
  - An+B is checked
*/
static
void
d_tests_select_refusals(void)
{
    struct dj_dss_error        error    = {0};
    const char* const          misspelt = "fn:not(:frist-child) { x: 1; }";
    struct dj_dss_sheet* const sheet    = d_dss_parse(misspelt,
                                                      strlen(misspelt),
                                                      &error);
    uint32_t                   line     = 0;
    const char*                name     = NULL;

    d_tests_check( ( (sheet)                       &&
                     (d_match_unsupported(sheet,
                                          &line,
                                          &name))  &&
                     (name)                        &&
                     (!strcmp(name,
                              "frist-child")) ),
                   "a misspelt pseudo-class inside :not is reported");
    d_dss_free(sheet);

    const char* const argued = "fn:first-child(2) { x: 1; }";

    d_tests_check(d_dss_parse(argued,
                              strlen(argued),
                              &error) == NULL,
                  "a structural pseudo-class takes no argument");

    const char* const unchecked = "fn:nth-child(x) { x: 1; }";

    d_tests_check(d_dss_parse(unchecked,
                              strlen(unchecked),
                              &error) == NULL,
                  "An+B is checked");

    return;
}

/**
 * @brief Whether an attribute test is reported as one nothing could match, by
 *        its attribute's name.
 *
 * @param[in] _test  the test of `n`, its brackets with it.
 * @return true when it is reported so; false when it is not reported, or by
 *         another name.
 */
static
bool
d_tests_select_reported(
    const char* _test
)
{
    char                text[64] = {0};
    struct dj_dss_error error    = {0};
    uint32_t            line     = 0;
    const char*         name     = NULL;

    snprintf(text,
             sizeof(text),
             "param%s { x: 1; }",
             _test);

    struct dj_dss_sheet* const sheet = d_dss_parse(text,
                                                   strlen(text),
                                                   &error);

    const bool reported = ( (sheet)                       &&
                            (d_match_unsupported(sheet,
                                                 &line,
                                                 &name))  &&
                            (line == 1)                   &&
                            (strcmp(name,
                                    "n") == 0) );

    d_dss_free(sheet);

    return reported;
}

/*
d_tests_select_impossible
  An attribute test that no value could pass is reported; one that a value
could pass is not.
  Tests the following:
  - text tested against a number, by each of the five operators on text
  - order tested against a word, by each of the four operators on numbers
  - the same number in quotes, a number under >=, and a word under =, ~= and |=
    are not reported
*/
static
void
d_tests_select_impossible(void)
{
    static const char* const impossible[] =
    {
        "[n^=1]",
        "[n$=1]",
        "[n*=1]",
        "[n~=1]",
        "[n|=1]",
        "[n<one]",
        "[n<=one]",
        "[n>one]",
        "[n>=one]"
    };
    static const char* const possible[] =
    {
        "[n]",
        "[n=1]",
        "[n=one]",
        "[n>=1]",
        "[n^=\"1\"]",
        "[n~=one]",
        "[n|=one]"
    };

    for (size_t k = 0;
         k < (sizeof(impossible) / sizeof(impossible[0]));
         ++k)
    {
        d_tests_check(d_tests_select_reported(impossible[k]),
                      impossible[k]);
    }

    for (size_t k = 0;
         k < (sizeof(possible) / sizeof(possible[0]));
         ++k)
    {
        d_tests_check(!d_tests_select_reported(possible[k]),
                      possible[k]);
    }

    return;
}

/*
d_tests_select_warnings
  C2: whitespace before `[` warns; `*[` silences it.
  Tests the following:
  - a compound broken across a line warns, on the line of the `[`
  - an explicit `*[` does not warn
*/
static
void
d_tests_select_warnings(void)
{
    struct dj_dss_error        error  = {0};
    const char* const          broken = "fn[name=a]\n    [n=1] { x: 1; }";
    struct dj_dss_sheet* const sheet  = d_dss_parse(broken,
                                                    strlen(broken),
                                                    &error);

    d_tests_check( ( (sheet)                            &&
                     (d_dss_warning_count(sheet) == 1)  &&
                     (d_dss_warning_at(sheet,
                                       0)->line == 2) ),
                   "a compound broken across a line warns, on the line of the "
                   "`[`");
    d_dss_free(sheet);

    const char* const          starred = "fn[name=a] *[n=1] { x: 1; }";
    struct dj_dss_sheet* const quiet   = d_dss_parse(starred,
                                                     strlen(starred),
                                                     &error);

    d_tests_check( ( (quiet) &&
                     (d_dss_warning_count(quiet) == 0) ),
                   "an explicit `*[` does not warn");
    d_dss_free(quiet);

    return;
}

/*
main
  Builds the fixture and runs the checks against it.
*/
int
main(void)
{
    d_tests_select_build();
    d_tests_select_text();
    d_tests_select_structural();
    d_tests_select_logical();
    d_tests_select_has();
    d_tests_select_together();
    d_tests_select_siblings();
    d_tests_select_lists();
    d_tests_select_refusals();
    d_tests_select_impossible();
    d_tests_select_warnings();

    d_node_tree_free(dj_internal_fixture.tree);
    printf(dj_internal_failed ? "%d failure(s)\n" : "all checks passed\n",
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}
