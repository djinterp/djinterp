/*******************************************************************************
* djinterp [tools]                                                   test_dext.c
*
* The extensions end to end: which files each claims, the shape of the trees
* they build and their file node's attributes, and the findings a sheet makes
* on files whose violations are known in advance, the shipped c_style.dss's
* among them.  The shipped sheet is read from res/sheets, so the program runs
* from the bundle's root.
*
*
* requires:  C11
* path:      /tests/dawk/test_dext.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.05
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "../../inc/djinterp/tools/dawk/dmatch.h"            // d_match_rule
#include "../../inc/djinterp/tools/dawk/dproperty.h"  // d_property_evaluate
#include "../../inc/djinterp/tools/dawk/dss.h"               // d_dss_parse
#include "../../inc/djinterp/tools/dawk/ext/check/dext_c.h"  // d_ext_c_build
#include "../../inc/djinterp/tools/dawk/ext/check/dext_cpp.h"  // d_ext_cpp_build
// std
#include <stdbool.h>  // bool, true, false
#include <stdio.h>    // fopen, fread, printf
#include <string.h>   // strcmp, strlen


static int dj_internal_failed = 0;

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
 * @brief Makes the source the extensions take from a text, as a host would.
 *
 * @param[in] _text    the text.
 * @param[in] _length  the length of `_text`, in bytes.
 * @param[in] _path    the path the text is named by.
 * @return the source, past any byte order mark; static, so valid until the
 *         next call.
 */
static
const struct dj_source*
d_tests_dext_source_of(
    const char* _text,
    size_t      _length,
    const char* _path
)
{
    static struct dj_source source = {0};

    d_source_init(&source,
                  _text,
                  _length,
                  _path);
    (void)d_source_skip_bom(&source);

    return &source;
}

/**
 * @brief Makes the input a build reads: a text's source, and no sink.
 *
 * @param[in] _text    the text.
 * @param[in] _length  the length of `_text`, in bytes.
 * @param[in] _path    the path the text is named by.
 * @return the input; static, so valid until the next call.
 */
static
const struct dj_token_node_input*
d_tests_dext_input_of(
    const char* _text,
    size_t      _length,
    const char* _path
)
{
    static struct dj_token_node_input input = {0};

    input.source = d_tests_dext_source_of(_text,
                                          _length,
                                          _path);
    input.sink   = NULL;

    return &input;
}

/**
 * @brief A node's attribute, by its name.
 *
 * @param[in] _tree  the tree.
 * @param[in] _node  the node's index.
 * @param[in] _name  the attribute's name.
 * @return the attribute's text, "" for one with no value; NULL when the node
 *         has no attribute of that name.
 */
static
const char*
d_tests_dext_attribute(
    struct dj_node_tree* _tree,
    uint32_t             _node,
    const char*          _name
)
{
    const struct dj_node* const node = d_node_at(_tree,
                                                 _node);

    // each of the node's attributes
    for (uint32_t a = 0; a < node->attribute_count; ++a)
    {
        const struct dj_node_attribute* const at =
            d_node_attribute_at(_tree,
                                node->first_attribute + a);

        // the one named
        if (strcmp(d_node_name(_tree,
                               at->name),
                   _name) == 0)
        {
            return (at->value == D_DSS_NO_INDEX) ? ""
                                                 : d_node_text(_tree,
                                                               at->value);
        }
    }

    return NULL;
}

/**
 * @brief Counts the matches a sheet's rules make on a text, each node against
 *        each rule: what matches, whether or not it fails.
 *
 * @param[in] _sheet  the sheet's text.
 * @param[in] _text   the source.
 * @param[in] _cpp    whether the source is built as C++, not C.
 * @return the count of (node, rule) matches.
 */
static
size_t
d_tests_dext_findings(
    const char* _sheet,
    const char* _text,
    bool        _cpp
)
{
    struct dj_dss_error        error = {0};
    struct dj_dss_sheet* const sheet = d_dss_parse(_sheet,
                                                   strlen(_sheet),
                                                   &error);
    struct dj_node_tree* const tree  = d_node_tree_new();

    // the source, as the language it is
    if (_cpp)
    {
        (void)d_ext_cpp_build(tree,
                              D_DSS_NO_INDEX,
                              0,
                              d_tests_dext_input_of(_text,
                                                    strlen(_text),
                                                    "t.cpp"),
                              NULL);
    }
    else
    {
        (void)d_ext_c_build(tree,
                            D_DSS_NO_INDEX,
                            0,
                            d_tests_dext_input_of(_text,
                                                  strlen(_text),
                                                  "t.c"),
                            NULL);
    }

    size_t hits = 0;

    // each node, against each rule
    for (uint32_t n = 0; n < (uint32_t)d_node_count(tree); ++n)
    {
        for (size_t r = 0; r < d_dss_rule_count(sheet); ++r)
        {
            // a match
            if (d_match_rule(sheet,
                             tree,
                             n,
                             d_dss_rule_at(sheet,
                                           (uint32_t)r)))
            {
                ++hits;
            }
        }
    }

    d_node_tree_free(tree);
    d_dss_free(sheet);

    return hits;
}

/**
 * @brief Counts what the lint driver reports on a C text, not what merely
 *        matches: the engine's evaluator decides, as it does for dcheck.
 *
 * @param[in] _sheet  the sheet's text.
 * @param[in] _text   the C source.
 * @return the count of declarations that evaluated and failed.
 *
 * `violation` fails on every match, `start-column` only on a node in another
 * column, and a modifier such as `severity` is not a claim at all.
 */
static
size_t
d_tests_dext_violations(
    const char* _sheet,
    const char* _text
)
{
    struct dj_dss_error        error = {0};
    struct dj_dss_sheet* const sheet = d_dss_parse(_sheet,
                                                   strlen(_sheet),
                                                   &error);
    struct dj_node_tree* const tree  = d_node_tree_new();

    (void)d_ext_c_build(tree,
                        D_DSS_NO_INDEX,
                        0,
                        d_tests_dext_input_of(_text,
                                              strlen(_text),
                                              "t.c"),
                        NULL);

    size_t hits = 0;

    // each node, against each rule
    for (uint32_t n = 0; n < (uint32_t)d_node_count(tree); ++n)
    {
        for (size_t r = 0; r < d_dss_rule_count(sheet); ++r)
        {
            const struct dj_dss_rule* const rule = d_dss_rule_at(sheet,
                                                                 (uint32_t)r);

            // a rule that does not match the node
            if (!d_match_rule(sheet,
                              tree,
                              n,
                              rule))
            {
                continue;
            }

            // each of its declarations, evaluated
            for (uint32_t d = 0; d < rule->declaration_count; ++d)
            {
                bool       evaluated = false;
                const bool holds     =
                    d_property_evaluate(sheet,
                                        tree,
                                        n,
                                        d_dss_declaration_at(
                                            sheet,
                                            rule->first_declaration + d),
                                        &evaluated);

                // evaluated, and failed
                if ( (evaluated) &&
                     (!holds) )
                {
                    ++hits;
                }
            }
        }
    }

    d_node_tree_free(tree);
    d_dss_free(sheet);

    return hits;
}

/*
d_tests_dext_claims
  Which files each extension claims.
  Tests the following:
  - C claims .c and .h; C++ claims .cpp and .hpp
  - no file is claimed by both
*/
static
void
d_tests_dext_claims(void)
{
    d_tests_check( (d_ext_c_accepts("a.c")) &&
                   (d_ext_c_accepts("a.h")),
                   "C claims .c and .h");
    d_tests_check( (d_ext_cpp_accepts("a.cpp")) &&
                   (d_ext_cpp_accepts("a.hpp")),
                   "C++ claims .cpp and .hpp");
    d_tests_check( (!d_ext_cpp_accepts("a.h")) &&
                   (!d_ext_c_accepts("a.cpp")),
                   "no extension claimed twice");

    return;
}

/*
d_tests_dext_file_node
  The file node of a C++ tree.
  Tests the following:
  - the tree is built
  - `lang` is the language and `std` the standard, apart
*/
static
void
d_tests_dext_file_node(void)
{
    struct dj_node_tree* const tree = d_node_tree_new();
    const uint32_t             root = d_ext_cpp_build(tree,
                                                      D_DSS_NO_INDEX,
                                                      0,
                                                      d_tests_dext_input_of(
                                                          "int x;",
                                                          6,
                                                          "a.cpp"),
                                                      NULL);

    d_tests_check(root != D_DSS_NO_INDEX,
                  "C++ tree built");
    d_tests_check( (d_tests_dext_attribute(tree,
                                           root,
                                           "lang") != NULL) &&
                   (strcmp(d_tests_dext_attribute(tree,
                                                  root,
                                                  "lang"),
                           "c++") == 0),
                   "lang is the language");
    d_tests_check( (d_tests_dext_attribute(tree,
                                           root,
                                           "std") != NULL) &&
                   (strcmp(d_tests_dext_attribute(tree,
                                                  root,
                                                  "std"),
                           "c++23") == 0),
                   "std is the standard");
    d_node_tree_free(tree);

    return;
}

/*
d_tests_dext_groups
  A call's arguments in a C tree.
  Tests the following:
  - they are a group, found by its type, not its position
  - the group holds its contents and not its closing bracket
*/
static
void
d_tests_dext_groups(void)
{
    struct dj_node_tree* const tree = d_node_tree_new();

    (void)d_ext_c_build(tree,
                        D_DSS_NO_INDEX,
                        0,
                        d_tests_dext_input_of("f(a, b);",
                                              8,
                                              "a.c"),
                        NULL);

    // found by type, not position: the statement is an item holding it
    uint32_t group = D_DSS_NO_INDEX;

    // the first group
    for (uint32_t n = 0; n < (uint32_t)d_node_count(tree); ++n)
    {
        // a group: found
        if (strcmp(d_node_name(tree,
                               d_node_at(tree,
                                         n)->type),
                   "group") == 0)
        {
            group = n;

            break;
        }
    }

    d_tests_check(group != D_DSS_NO_INDEX,
                  "the call's arguments are a group");

    // no group: nothing more to check
    if (group == D_DSS_NO_INDEX)
    {
        d_node_tree_free(tree);

        return;
    }

    d_tests_check(strcmp(d_node_name(tree,
                                     d_node_at(tree,
                                               group)->type),
                         "group") == 0,
                  "call args are a group");

    size_t kids = 0;

    // the group's children
    for (uint32_t c = d_node_at(tree,
                                group)->first_child;
         c != D_DSS_NO_INDEX;
         c = d_node_at(tree,
                       c)->next_sibling)
    {
        ++kids;
    }

    d_tests_check(kids == 3,
                  "the group holds a , b and no closer");
    d_node_tree_free(tree);

    return;
}

/*
d_tests_dext_negation
  A negated prefix test on a name with no underscore at all.
  Tests the following:
  - the name is still caught: an empty prefix is still compared
*/
static
void
d_tests_dext_negation(void)
{
    const char* const sheet =
        "identifier:not([text^=\"d_\"]) "
        "{ violation: \"x\"; severity: warn; }";

    d_tests_check(d_tests_dext_findings(sheet,
                                        "Bad d_ok",
                                        false) == 1,
                  "an empty prefix is still compared");

    return;
}

/*
d_tests_dext_naming
  The shipped sheet's naming rules for macros and tags, on violations planted
in advance.
  Tests the following:
  - a bad macro is found; reserved names, guards and tested macros are not
  - a bad tag is found, its brace on its own line; another's tag in use, and
a good tag, are not
  - the C sheet does not judge C++
*/
static
void
d_tests_dext_naming(void)
{
    const char* const sheet =
        "file[lang=c] directive[name=define] > identifier[macro]"
        ":not([text^=\"D_\"])"
        ":not([text^=\"DJINTERP_\"], [text^=\"_\"]) "
        "{ violation: \"x\"; severity: warn; }\n"
        "file[lang=c] keyword[text=struct] + identifier:not([text^=\"d_\"])"
        " + group[open=\"{\"] { violation: \"x\"; severity: warn; }\n";

    d_tests_check(d_tests_dext_findings(sheet,
                                        "#define D_OK 1\n#define bad 1\n",
                                        false) == 1,
                  "one bad macro");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "#define _POSIX_C_SOURCE 1\n",
                                        false) == 0,
                  "reserved names exempt");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "#define DJINTERP_X_H 1\n",
                                        false) == 0,
                  "guards exempt");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "#ifdef _WIN32\n#endif\n",
                                        false) == 0,
                  "tested macros exempt");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "struct stat st;\n",
                                        false) == 0,
                  "a use of another's tag is not a definition");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "struct Bad\n{\n    int x;\n};\n",
                                        false) == 1,
                  "a bad tag, brace on its own line");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "struct d_ok { int x; };\n",
                                        false) == 0,
                  "a good tag");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "struct Bad { int x; };\n",
                                        true) == 0,
                  "the C sheet does not judge C++");

    return;
}

/*
d_tests_dext_items
  The item layer, as the shipped sheet's rules read it.
  Tests the following:
  - a parameter's name, plain or inside a function-pointer parameter
  - a void function without a return, and what is not one
  - a typedef that hides a struct, and those that do not
  - a function's count of lines
*/
static
void
d_tests_dext_items(void)
{
    const char* const sheet =
        "file[lang=c] param identifier[declarator]:not([text^=\"_\"]) "
        "{ violation: \"x\"; severity: warn; }\n"
        "file[lang=c] fn-def[returns=void][ends!=return] "
        "{ violation: \"x\"; severity: warn; }\n"
        "file[lang=c] typedef[hides] { violation: \"x\"; severity: warn; }\n"
        "file[lang=c] fn-def[lines>3] { severity: info; }\n";

    d_tests_check(d_tests_dext_findings(sheet,
                                        "void f(int bad) { return; }\n",
                                        false) == 1,
                  "an unprefixed parameter");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "void f(int _ok) { return; }\n",
                                        false) == 0,
                  "a prefixed parameter");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "void f(size_t) ;\n",
                                        false) == 0,
                  "a type alone names no parameter");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "void f(void (*bad)(int)) "
                                        "{ return; }\n",
                                        false) == 1,
                  "the name inside a function-pointer parameter");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "void f(int _a) { g(); }\n",
                                        false) == 1,
                  "a void function without return");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(int _a) { return _a; }\n",
                                        false) == 0,
                  "a value function");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "void* f(int _a) { g(); }\n",
                                        false) == 0,
                  "a pointer is not void");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "typedef struct d_x d_x_t;\n",
                                        false) == 1,
                  "a typedef hiding a struct");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "typedef void (*d_fn)"
                                        "(struct d_x*);\n",
                                        false) == 0,
                  "a function-pointer typedef mentioning a struct");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "typedef unsigned d_off_t;\n",
                                        false) == 0,
                  "a scalar alias");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(int _a)\n{\n\n\n"
                                        "    return _a;\n}\n",
                                        false) == 1,
                  "a numeric comparison on lines");

    return;
}

/*
d_tests_dext_shipped
  The shipped sheet itself, not a fragment of it: one violation of each
naming and declaration rule, and nothing else, must give one finding per
rule, so a rule that silently matches nothing fails here.  Each snippet is
otherwise conforming, documentation comments included.
  Tests the following:
  - the shipped sheet opens
  - a bad macro, a bad tag, a hiding typedef, a bad parameter name and a void
function without return give one finding each
  - a fallback definition, an external configuration macro and a conforming
definition give none
*/
static
void
d_tests_dext_shipped(void)
{
    FILE* const file = fopen("res/sheets/c_style.dss",
                             "rb");

    d_tests_check(file != NULL,
                  "the shipped sheet opens (run from the bundle root)");

    // a sheet that does not open: nothing more to check
    if (!file)
    {
        return;
    }

    static char  sheet[65536] = {0};
    const size_t length       = fread(sheet,
                                      1,
                                      sizeof sheet - 1,
                                      file);

    (void)fclose(file);
    sheet[length] = 0;

    d_tests_check(d_tests_dext_violations(sheet,
                                          "// bad_macro\n"
                                          "//   macro: planted.\n"
                                          "#define bad_macro 1\n") == 1,
                  "sheet: a bad macro");
    d_tests_check(d_tests_dext_violations(sheet,
                                          "#ifndef X_OK\n#define X_OK 1\n"
                                          "#endif\n") == 0,
                  "sheet: a fallback definition");
    d_tests_check(d_tests_dext_violations(sheet,
                                          "// WIN32_LEAN_AND_MEAN\n"
                                          "//   macro: external.\n"
                                          "#define WIN32_LEAN_AND_MEAN\n") == 0,
                  "sheet: an external configuration macro");
    d_tests_check(d_tests_dext_violations(sheet,
                                          "struct Bad\n{\n"
                                          "    int _x;\n};\n") == 1,
                  "sheet: a bad tag");
    d_tests_check(d_tests_dext_violations(sheet,
                                          "typedef struct dj_x dj_x_t;\n") == 1,
                  "sheet: a hiding typedef");
    d_tests_check(d_tests_dext_violations(sheet,
                                          "/*\nd_f\n  planted.\n*/\n"
                                          "void\nd_f(\n    int bad\n)\n"
                                          "{\n    return;\n}\n") == 1,
                  "sheet: a bad parameter name");
    d_tests_check(d_tests_dext_violations(sheet,
                                          "/*\nd_f\n  planted.\n*/\n"
                                          "void\nd_f(\n    int _a\n)\n"
                                          "{\n    d_g();\n}\n") == 1,
                  "sheet: a void function without return");
    d_tests_check(d_tests_dext_violations(sheet,
                                          "/*\nd_f\n  conforming.\n*/\n"
                                          "int\nd_f(\n    int _a\n)\n"
                                          "{\n    return _a;\n}\n") == 0,
                  "sheet: a conforming definition");

    return;
}

/*
d_tests_dext_fallbacks
  A fallback for another header's name, which is not djinterp's to spell.
  Tests the following:
  - a definition guarded by #ifndef, or by #if !defined() with a comment
between, is not judged
  - an unguarded definition, or one whose guard tests another name, is
  - an allowed external name is not
*/
static
void
d_tests_dext_fallbacks(void)
{
    const char* const sheet =
        "file[lang=c] directive[name=define]:not([guarded]) "
        "> identifier[macro]"
        ":not([text^=\"D_\"])[text!=WIN32_LEAN_AND_MEAN] "
        "{ violation: \"x\"; severity: warn; }\n";

    d_tests_check(d_tests_dext_findings(sheet,
                                        "#ifndef X_OK\n#define X_OK 1\n"
                                        "#endif\n",
                                        false) == 0,
                  "a guarded fallback definition");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "#if !defined(X_OK)\n/* posix */\n"
                                        "#define X_OK 1\n#endif\n",
                                        false) == 0,
                  "a fallback tested with defined(), a comment between");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "#define X_OK 1\n",
                                        false) == 1,
                  "an unguarded definition");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "#ifndef Y_OK\n#define X_OK 1\n"
                                        "#endif\n",
                                        false) == 1,
                  "a guard testing a different name");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "#define WIN32_LEAN_AND_MEAN\n",
                                        false) == 0,
                  "an allowed external name");

    return;
}

/*
d_tests_dext_params
  Parameter layout, once per function, and only past one parameter.
  Tests the following:
  - a two-parameter definition on one line is found; a one-parameter one,
and (void), are not
  - the guide's definition layout is not found
  - a declaration with a detached parameter is found; the guide's declaration
layout is not
*/
static
void
d_tests_dext_params(void)
{
    const char* const sheet =
        "file[lang=c] fn-def[aligned][params>1] "
        "{ violation: \"x\"; severity: warn; }\n"
        "file[lang=c] fn-decl[detached] "
        "{ violation: \"x\"; severity: warn; }\n";

    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(int _a, int _b) "
                                        "{ return 0; }\n",
                                        false) == 1,
                  "a two-parameter definition on one line");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(int _a) { return 0; }\n",
                                        false) == 0,
                  "a one-parameter definition may stay on one line");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int main(void) { return 0; }\n",
                                        false) == 0,
                  "(void) is no layout at all");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int\nf(\n    int _a,\n"
                                        "    int _b\n)\n{\n"
                                        "    return 0;\n}\n",
                                        false) == 0,
                  "the guide's definition layout");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(\n    int _a);\n",
                                        false) == 1,
                  "a declaration with a detached parameter");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(int _a,\n      int _b);\n",
                                        false) == 0,
                  "the guide's declaration layout");

    return;
}

/*
d_tests_dext_indentation
  Indentation: a statement is measured, an aligned parameter is not.
  Tests the following:
  - a line-starting statement carries level 1
  - an aligned parameter carries no level
*/
static
void
d_tests_dext_indentation(void)
{
    const char* const sheet =
        "file[lang=c] *[line-start][level=1][pp-depth=0] "
        "{ severity: info; }\n";

    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(int _a)\n{\n"
                                        "    return _a;\n}\n",
                                        false) == 1,
                  "a line-starting statement carries level 1");
    d_tests_check(d_tests_dext_findings(sheet,
                                        "int f(int _a,\n      int _b);\n",
                                        false) == 0,
                  "an aligned parameter carries no level");

    return;
}

/*
d_tests_dext_shipped_parses
  The shipped sheet parses without a warning and uses nothing the matcher
refuses: a broken compound or a misspelt pseudo-class there would disable a
rule silently.
  Tests the following:
  - no warning
  - only supported selectors
*/
static
void
d_tests_dext_shipped_parses(void)
{
    FILE* const file = fopen("res/sheets/c_style.dss",
                             "rb");

    // a sheet that does not open: d_tests_dext_shipped says so
    if (!file)
    {
        return;
    }

    static char  text[1 << 16] = {0};
    const size_t length        = fread(text,
                                       1,
                                       sizeof text - 1,
                                       file);

    (void)fclose(file);

    struct dj_dss_error        error = {0};
    struct dj_dss_sheet* const sheet = d_dss_parse(text,
                                                   length,
                                                   &error);
    uint32_t                   line  = 0;
    const char*                name  = NULL;

    d_tests_check( (sheet != NULL) &&
                   (d_dss_warning_count(sheet) == 0),
                   "the shipped sheet parses without a warning");
    d_tests_check( (sheet != NULL) &&
                   (!d_match_unsupported(sheet,
                                         &line,
                                         &name)),
                   "the shipped sheet uses only supported selectors");
    d_dss_free(sheet);

    return;
}

/*
main
  Runs every check, and says how many failed.
  Returns 0 when none failed, 1 otherwise.
*/
int
main(void)
{
    d_tests_dext_claims();
    d_tests_dext_file_node();
    d_tests_dext_groups();
    d_tests_dext_negation();
    d_tests_dext_naming();
    d_tests_dext_items();
    d_tests_dext_shipped();
    d_tests_dext_fallbacks();
    d_tests_dext_params();
    d_tests_dext_indentation();
    d_tests_dext_shipped_parses();

    printf(dj_internal_failed ? "\n%d check(s) failed\n"
                              : "\nall checks passed\n",
           dj_internal_failed);

    return dj_internal_failed ? 1 : 0;
}
