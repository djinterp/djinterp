/*******************************************************************************
* djinterp [tools]                                               test_dexplain.c
*
*   Unit tests for the explainer, and for the places the parser records.
*     A place is checked by the text it slices out of the source: a statement
* is exactly its statement, keyword and closing bracket included and its
* terminator not. A token's role is checked where context decides it - `>`
* after print and in a condition, a parameter used as a working variable.
* The storyboard is checked whole, as text, for programs that cover each
* kind of statement; and a program dawk cannot read keeps its tokens and
* says its error plainly.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/dawk/test_dexplain.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dexplain.h"  // corresponding header
// std
#include <stdio.h>   // printf
#include <stdlib.h>  // free
#include <string.h>  // strlen, strcmp, strncmp, strstr
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dparse.h"  // d_awk_parse


static int dj_internal_checks = 0;
static int dj_internal_failed = 0;

/**
 * @brief Counts a check, and reports it when it fails.
 *
 * @param[in] _ok    whether the check held: nonzero when it did.
 * @param[in] _what  what is checked, as a failure names it.
 */
static
void
d_tests_check(
    int         _ok,
    const char* _what
)
{
    dj_internal_checks++;

    // only a failure is reported, with what it was
    if (!_ok)
    {
        dj_internal_failed++;
        printf("  FAIL %s\n",
               _what);
    }

    return;
}

/**
 * @brief Whether a stretch of a source is exactly the text expected.
 *
 * @param[in] _source    the source.
 * @param[in] _start     the offset where it starts.
 * @param[in] _end       the offset where it ends.
 * @param[in] _expected  what is expected.
 * @return 1 when it is; 0 otherwise.
 */
static
int
d_tests_slice_is(
    const char* _source,
    size_t      _start,
    size_t      _end,
    const char* _expected
)
{
    const size_t length = strlen(_expected);

    return ( (_end >= _start)             &&
             ((_end - _start) == length)  &&
             (strncmp(&_source[_start],
                      _expected,
                      length) == 0) );
}

/**
 * @brief Whether an explanation has an item of a level and kind whose place is
 *        exactly the text expected.
 *
 * @param[in] _ex      the explanation being built.
 * @param[in] _source  the source.
 * @param[in] _level   the level.
 * @param[in] _kind    the kind.
 * @param[in] _text    the text.
 * @return 1 when it has; 0 otherwise.
 */
static
int
d_tests_has_item(
    const struct dj_awk_explanation* _ex,
    const char*                      _source,
    enum dj_awk_explain_level        _level,
    const char*                      _kind,
    const char*                      _text
)
{
    for (size_t at = 0u; at < d_awk_explain_item_count(_ex); ++at)
    {
        const struct dj_awk_explained_item* const item = d_awk_explain_item(_ex,
                                                                            at);

        if ( (item->level == _level)  &&
             (strcmp(item->kind,
                     _kind) == 0)     &&
             (d_tests_slice_is(_source,
                               item->start,
                               item->end,
                               _text)) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The role of the nth token whose text is the text given, or
 *        D_AWK_ROLE_COUNT when there is none.
 *
 * @param[in] _ex      the explanation being built.
 * @param[in] _source  the source.
 * @param[in] _text    the text.
 * @param[in] _nth     which of them, counted from 0.
 * @return the role; D_AWK_ROLE_COUNT when there is none.
 */
static
enum dj_awk_role
d_tests_role_of(
    const struct dj_awk_explanation* _ex,
    const char*                      _source,
    const char*                      _text,
    size_t                           _nth
)
{
    for (size_t at = 0u; at < d_awk_explain_token_count(_ex); ++at)
    {
        const struct dj_awk_explained_token* const token =
            d_awk_explain_token(_ex,
                                at);

        if ( (d_tests_slice_is(_source,
                               token->start,
                               token->end,
                               _text)) &&
             (_nth-- == 0u) )
        {
            return token->role;
        }
    }

    return D_AWK_ROLE_COUNT;
}

/**
 * @brief The parser's places: a node's bytes are its construct's.
 */
static
void
d_tests_places(void)
{
    const char* const source =
        "BEGIN { FS = \",\" }\n"
        "/err/ { n++; print $1, $(NF - 1) > \"out\" }\n"
        "END { if (n > 3) print \"many\"; else { print \"few\" }\n"
        "      delete seen; for (k in a) total += a[k] }\n"
        "function f(x,   y) { y = (x + 1) * 2; return y }\n";
    struct dj_awk_program* const program = d_awk_parse(source,
                                                       strlen(source),
                                                       "-");

    d_tests_check(program != NULL,
                  "places: the program parses");

    // abandon the group when the program did not parse
    if (!program)
    {
        return;
    }

    const struct dj_awk_rule* const rules = program->rules;

    d_tests_check(d_tests_slice_is(source,
                                   rules[0].start,
                                   rules[0].end,
                                   "BEGIN { FS = \",\" }"),
                  "places: BEGIN's rule, from BEGIN to its brace");
    d_tests_check(d_tests_slice_is(source,
                                   rules[1].start,
                                   rules[1].end,
                                   "/err/ { n++; print $1, $(NF - 1) > "
                                   "\"out\" }"),
                  "places: a rule from its pattern");
    d_tests_check(d_tests_slice_is(source,
                                   rules[1].pattern->start,
                                   rules[1].pattern->end,
                                   "/err/"),
                  "places: a pattern");
    d_tests_check(d_tests_slice_is(source,
                                   rules[1].action->list[1]->start,
                                   rules[1].action->list[1]->end,
                                   "print $1, $(NF - 1) > \"out\""),
                  "places: print, its redirection, no terminator");
    d_tests_check(d_tests_slice_is(source,
                                   rules[1].action->list[1]->list[1]->start,
                                   rules[1].action->list[1]->list[1]->end,
                                   "$(NF - 1)"),
                  "places: a field from its $, through its )");
    d_tests_check(d_tests_slice_is(source,
                                   rules[2].action->list[0]->start,
                                   rules[2].action->list[0]->end,
                                   "if (n > 3) print \"many\"; else { "
                                   "print \"few\" }"),
                  "places: if, through its else arm's brace");
    d_tests_check(d_tests_slice_is(source,
                                   rules[2].action->list[1]->start,
                                   rules[2].action->list[1]->end,
                                   "delete seen"),
                  "places: delete of a whole array");
    d_tests_check(d_tests_slice_is(source,
                                   rules[2].action->list[2]->start,
                                   rules[2].action->list[2]->end,
                                   "for (k in a) total += a[k]"),
                  "places: for-in, through its body");
    d_tests_check(d_tests_slice_is(source,
                                   program->functions[0].start,
                                   program->functions[0].end,
                                   "function f(x,   y) { y = (x + 1) * 2; "
                                   "return y }"),
                  "places: a function, from function to its brace");
    d_tests_check(program->functions[0].line == 5u,
                  "places: a function's line");

    const struct dj_awk_node* const product =
        program->functions[0].body->list[0]->a->b;

    d_tests_check(d_tests_slice_is(source,
                                   product->start,
                                   product->end,
                                   "(x + 1) * 2"),
                  "places: an operation, its parenthesised operand too");
    d_tests_check(d_tests_slice_is(source,
                                   product->a->start,
                                   product->a->end,
                                   "(x + 1)"),
                  "places: a group, from ( to )");

    d_awk_program_free(program);

    return;
}

/**
 * @brief Each token's role, where context decides it.
 */
static
void
d_tests_roles(void)
{
    const char* const source =
        "function f(x,   y) { y = x; return y }\n"
        "BEGIN { n = split(\"a b\", parts) }\n"
        "$2 > 9 { print $1 > \"big\"; c[$1]++ }  # note\n"
        "{ \"date\" | getline d; z = story_open(\"c.story\") + nope(1) }\n";
    struct dj_awk_explanation* const ex = d_awk_explain(source,
                                                        strlen(source),
                                                        "-");

    d_tests_check(ex != NULL,
                  "roles: explained");

    // abandon the group when nothing was explained
    if (!ex)
    {
        return;
    }

    d_tests_check(d_awk_explain_ok(ex),
                  "roles: the program parses");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "f",
                                  0u) ==
                  D_AWK_ROLE_USER_FUNCTION,
                  "roles: f is the program's");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "x",
                                  0u) ==
                  D_AWK_ROLE_PARAMETER,
                  "roles: x is a parameter: no call, and no wide gap");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "y",
                                  0u) == D_AWK_ROLE_LOCAL,
                  "roles: y, after the wide gap, is a working variable");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "parts",
                                  0u) ==
                  D_AWK_ROLE_ARRAY,
                  "roles: split's second is an array");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "split",
                                  0u) ==
                  D_AWK_ROLE_BUILTIN_FUNCTION,
                  "roles: split is a builtin");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  ">",
                                  0u) ==
                  D_AWK_ROLE_OPERATOR,
                  "roles: > in a pattern compares");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  ">",
                                  1u) ==
                  D_AWK_ROLE_REDIRECTION,
                  "roles: > after print writes");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "|",
                                  0u) ==
                  D_AWK_ROLE_REDIRECTION,
                  "roles: | before getline reads");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "$",
                                  0u) == D_AWK_ROLE_FIELD,
                  "roles: $ is a field");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "c",
                                  0u) == D_AWK_ROLE_ARRAY,
                  "roles: a subscripted name is an array");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "++",
                                  0u) ==
                  D_AWK_ROLE_ASSIGNMENT,
                  "roles: ++ changes");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "# note",
                                  0u) ==
                  D_AWK_ROLE_COMMENT,
                  "roles: a comment is a token");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "story_open",
                                  0u) ==
                  D_AWK_ROLE_HOST_FUNCTION,
                  "roles: an extension's function");
    d_tests_check(d_tests_role_of(ex,
                                  source,
                                  "nope",
                                  0u) ==
                  D_AWK_ROLE_UNKNOWN_FUNCTION,
                  "roles: a function no one has");
    d_tests_check( (d_awk_explain_need_count(ex) == 1u) &&
                   (strcmp(d_awk_explain_need(ex,
                                              0u),
                           "story") == 0),
                   "roles: story_open needs -x story");
    d_tests_check(d_awk_explain_note_count(ex) >= 2u,
                  "roles: writing a file and running a command are noted");

    // the token at a byte, and the item there
    const size_t at   = (size_t)(strstr(source,
                                        "getline") - source) + 2u;
    const size_t word = d_awk_explain_token_at(ex,
                                               at);

    d_tests_check( (word != D_AWK_EXPLAIN_NONE) &&
                   (d_awk_explain_token(ex,
                                        word)->kind ==
                    D_AWK_TOK_GETLINE),
                   "roles: the token at a byte inside getline");
    d_tests_check(d_awk_explain_token_at(ex,
                                         (size_t)(strstr(
                                             source,
                                             "  # note") - source)) ==
                  D_AWK_EXPLAIN_NONE,
                  "roles: no token between tokens");
    d_tests_check(d_awk_explain_item_at(ex,
                                        at) != D_AWK_EXPLAIN_NONE,
                  "roles: an item holds getline");

    d_awk_explain_free(ex);

    return;
}

/**
 * @brief Groups, statements and expressions, placed.
 */
static
void
d_tests_items(void)
{
    const char* const source =
        "NR == 1 { next }\n"
        "!seen[$0]++\n"
        "{ for (i = 1; i <= NF; i++) if ($i ~ /^x/) n++; else m++ }\n";
    struct dj_awk_explanation* const ex = d_awk_explain(source,
                                                        strlen(source),
                                                        "-");

    d_tests_check(ex != NULL,
                  "items: explained");

    // abandon the group when nothing was explained
    if (!ex)
    {
        return;
    }

    d_tests_check(d_tests_has_item(ex,
                                   source,
                                   D_AWK_EXPLAIN_GROUP,
                                   "rule",
                                   "NR == 1 { next }"),
                  "items: a rule is a group");
    d_tests_check(d_tests_has_item(ex,
                                   source,
                                   D_AWK_EXPLAIN_STATEMENT,
                                   "next",
                                   "next"),
                  "items: next is a statement");
    d_tests_check(d_tests_has_item(ex,
                                   source,
                                   D_AWK_EXPLAIN_GROUP,
                                   "rule",
                                   "!seen[$0]++"),
                  "items: a rule with no action is placed on its pattern");
    d_tests_check(d_tests_has_item(ex,
                                   source,
                                   D_AWK_EXPLAIN_STATEMENT,
                                   "print",
                                   "!seen[$0]++"),
                  "items: its print, implied, is a beat of it");
    d_tests_check(d_tests_has_item(ex,
                                   source,
                                   D_AWK_EXPLAIN_STATEMENT,
                                   "else",
                                   "else m++"),
                  "items: an else arm, from else");
    d_tests_check(d_tests_has_item(ex,
                                   source,
                                   D_AWK_EXPLAIN_EXPRESSION,
                                   "match",
                                   "$i ~ /^x/"),
                  "items: an if's condition");
    d_tests_check(d_tests_has_item(ex,
                                   source,
                                   D_AWK_EXPLAIN_EXPRESSION,
                                   "field",
                                   "$i"),
                  "items: a field");

    for (size_t at = 0u; at < d_awk_explain_item_count(ex); ++at)
    {
        const struct dj_awk_explained_item* const item = d_awk_explain_item(ex,
                                                                            at);

        // every item sits inside its parent, and below it
        if (item->parent != D_AWK_EXPLAIN_NONE)
        {
            const struct dj_awk_explained_item* const parent =
                d_awk_explain_item(ex,
                                   item->parent);

            d_tests_check( (parent->start <= item->start)  &&
                           (item->end <= parent->end)      &&
                           (item->depth == (parent->depth + 1u)),
                           "items: inside the parent, one deeper");
        }
    }

    d_awk_explain_free(ex);

    return;
}

/**
 * @brief The storyboard read aloud, whole.
 */
static
void
d_tests_storyboard(void)
{
    // dj_tests_case
    //   struct: a program and its storyboard.
    struct dj_tests_case
    {
        const char* program;
        const char* storyboard;
    };

    static const struct dj_tests_case cases[] =
    {
        { "BEGIN { FS = \",\" }\n"
          "/error/ { count++; print $1, $3 > \"errors.txt\" }\n"
          "$3 > 100 { total += $3 }\n"
          "END { printf \"%d errors, total %.2f\\n\", count, total }\n",
          "Before reading any input\n"
          "  1. Set the field separator (FS) to a comma.\n"
          "\n"
          "For every line that contains \"error\"\n"
          "  1. Add 1 to count.\n"
          "  2. Write field 1 and field 3 to the file \"errors.txt\", with "
          "the output field separator between them.\n"
          "\n"
          "For every line where field 3 is greater than 100\n"
          "  1. Add field 3 to total.\n"
          "\n"
          "After the last line\n"
          "  1. Print count and total, formatted by "
          "\"%d errors, total %.2f\\n\".\n" },
        { "{ words[$1]++ }\n"
          "END { for (w in words) if (words[w] > 1) print w; else n++ }\n",
          "For every line\n"
          "  1. Count field 1 in the array words.\n"
          "\n"
          "After the last line\n"
          "  1. For each key w of words, in no particular order:\n"
          "    1.1. If words' entry for w is greater than 1:\n"
          "      1.1.1. Print w.\n"
          "      Otherwise:\n"
          "      1.1.2. Add 1 to n.\n" },
        { "NR == 1 { next }\n"
          "/^#/, /^$/\n"
          "{ for (i = 1; i <= NF; i++) sum += $i }\n",
          "For the first line only\n"
          "  1. Stop here and go on to the next line.\n"
          "\n"
          "For the lines from one that starts with \"#\" through the next "
          "that is empty\n"
          "  1. Print the whole line.\n"
          "\n"
          "For every line\n"
          "  1. For each i from 1 up to the number of fields (NF):\n"
          "    1.1. Add field i to sum.\n" },
        { "BEGIN { while ((getline line < \"f\") > 0) n++; exit n }\n",
          "When the program starts\n"
          "  1. While another line can be read from the file \"f\" into "
          "line, repeat:\n"
          "    1.1. Add 1 to n.\n"
          "  2. Stop reading input (the END rules still run), with the "
          "status n.\n" },
        { "function max(a, b) { return a > b ? a : b }\n"
          "{ m = max(m, $1) }\n",
          "For every line\n"
          "  1. Set m to what max gives for m and field 1.\n"
          "\n"
          "Helper: max(a, b)\n"
          "  1. Give back a if a is greater than b, otherwise b as the "
          "result.\n" },
        { "BEGIN { a = b = 0; if (x == \"\") print \"none\" > \"/dev/stderr\"\n"
          "        if (!sub(/a/, \"b\", s)) n = n + 0\n"
          "        if (gsub(/x/, \"y\")) print\n"
          "        printf \"%s\", n ? \"some\" : \"none\", s }\n",
          "When the program starts\n"
          "  1. Set a and b to 0.\n"
          "  2. If x is empty:\n"
          "    2.1. Write \"none\" to standard error, where errors are "
          "shown.\n"
          "  3. If no \"a\" was found in s to replace with \"b\":\n"
          "    3.1. Set n to n as a number.\n"
          "  4. If \"x\" was found in the whole line and replaced with "
          "\"y\":\n"
          "    4.1. Print the whole line.\n"
          "  5. Print (\"some\" if n is not zero or empty, otherwise "
          "\"none\") and s, formatted by \"%s\".\n" },
        { "",
          "The program is empty: it does nothing yet.\n" }
    };

    for (size_t at = 0u; at < (sizeof(cases) / sizeof(cases[0])); ++at)
    {
        struct dj_awk_explanation* const ex =
            d_awk_explain(cases[at].program,
                          strlen(cases[at].program),
                          "-");

        char* const text = (ex) ? d_awk_explain_text(ex,
                                                     NULL) : NULL;
        const int   same = ( (text) &&
                             (strcmp(text,
                                     cases[at].storyboard) == 0) );

        d_tests_check(same,
                      "storyboard: read aloud as expected");

        // a storyboard that differs is shown, to compare
        if (!same)
        {
            printf("    program:\n%s    gave:\n%s",
                   cases[at].program,
                   (text) ? text : "(nothing)\n");
        }

        free(text);
        d_awk_explain_free(ex);
    }

    return;
}

/*
d_tests_errors
  A program dawk cannot read: its tokens kept, its error said plainly.
*/
static
void
d_tests_errors(void)
{
    // dj_tests_error
    //   struct: a program, where its error is, and words the plain
    //   message holds.
    struct dj_tests_error
    {
        const char* program;
        size_t      line;
        size_t      column;
        const char* words;
    };

    static const struct dj_tests_error cases[] =
    {
        { "BEGIN { if (x print }", 1u, 15u,
          "expected a closing parenthesis ) but found print" },
        { "BEGIN { print \"open }", 1u, 22u, "has no closing \"" },
        { "BEGIN\n", 1u, 6u, "BEGIN and END need an action" },
        { "{ x = 1 + }", 1u, 11u, "a value is missing here" }
    };

    for (size_t at = 0u; at < (sizeof(cases) / sizeof(cases[0])); ++at)
    {
        struct dj_awk_explanation* const ex =
            d_awk_explain(cases[at].program,
                          strlen(cases[at].program),
                          "-");

        d_tests_check( (ex) &&
                       (!d_awk_explain_ok(ex)),
                       "errors: the program does not parse");

        // a failed explanation has nothing more to check
        if (!ex)
        {
            continue;
        }

        const char* const plain = d_awk_explain_error_plain(ex);

        d_tests_check( (d_awk_explain_error_line(ex) == cases[at].line) &&
                       (d_awk_explain_error_column(ex) ==
                        cases[at].column),
                       "errors: placed where the parser says");
        d_tests_check( (plain) &&
                       (strstr(plain,
                               cases[at].words) != NULL),
                       "errors: said plainly");
        d_tests_check(d_awk_explain_token_count(ex) > 0u,
                      "errors: the tokens read are kept");

        // a message that differs is shown
        if ( (!plain) ||
             (!strstr(plain,
                      cases[at].words)) )
        {
            printf("    gave: %s\n",
                   (plain) ? plain : "(nothing)");
        }

        d_awk_explain_free(ex);
    }

    return;
}

/**
 * @brief The JSON rendering holds what a front end reads.
 */
static
void
d_tests_json(void)
{
    const char* const source = "/a\"b/ { print \"tab\\there\" }  # \"q\"\n";

    struct dj_awk_explanation* const ex   = d_awk_explain(source,
                                                          strlen(source),
                                                          "-");
    char* const                      json = (ex) ? d_awk_explain_json(
                                                       ex,
                                                       NULL) : NULL;

    d_tests_check(json != NULL,
                  "json: rendered");

    // abandon the group when nothing was rendered
    if (!json)
    {
        d_awk_explain_free(ex);

        return;
    }

    int depth  = 0;
    int quoted = 0;
    int sound  = 1;

    // brackets balance outside strings, and strings close
    for (const char* at = json; *at != '\0'; ++at)
    {
        if (quoted)
        {
            at     += (*at == '\\') ? 1 : 0;
            quoted  = (*at != '"');

            continue;
        }

        quoted  = (*at == '"');
        depth  += ( (*at == '{') ||
                    (*at == '[') ) ? 1 : 0;
        depth  -= ( (*at == '}') ||
                    (*at == ']') ) ? 1 : 0;
        sound   = ( (sound)       &&
                    (depth >= 0)  &&
                    ((unsigned char)*at >= 0x20u) );
    }

    d_tests_check( (sound)       &&
                   (depth == 0)  &&
                   (!quoted),
                   "json: brackets and strings balance");
    d_tests_check( (strstr(json,
                           "\"ok\":true") != NULL)   &&
                   (strstr(json,
                           "\"tokens\":[") != NULL)  &&
                   (strstr(json,
                           "\"items\":[") != NULL)   &&
                   (strstr(json,
                           "\"role\":\"comment\"") != NULL),
                   "json: the facts, the tokens and the items");

    free(json);
    d_awk_explain_free(ex);

    return;
}

/*
d_tests_long
  A chain of operators is explained however long it is, and a list too long to
say whole says how much is left.
  Tests the following:
  - 36 parts joined are said as the first 32 and how many more there are
  - a name used only in the last operand of 2,000 sums is settled
*/
static
void
d_tests_long(void)
{
    static char source[16384];
    size_t      used = 0u;

    used += (size_t)snprintf(source,
                             sizeof(source),
                             "BEGIN { x = \"p0\"");

    for (unsigned part = 1u; part < 36u; ++part)
    {
        used += (size_t)snprintf(&source[used],
                                 sizeof(source) - used,
                                 " \"p%u\"",
                                 part);
    }

    used += (size_t)snprintf(&source[used],
                             sizeof(source) - used,
                             " }\n");

    struct dj_awk_explanation* const joined = d_awk_explain(source,
                                                            used,
                                                            "-");
    char* const                      text   = d_awk_explain_text(joined,
                                                                 NULL);

    d_tests_check( (text) &&
                   (strstr(text,
                           "\"p30\", \"p31\" and 4 more, joined together") !=
                    NULL),
                   "long: a list's rest is counted");
    free(text);
    d_awk_explain_free(joined);

    used = (size_t)snprintf(source,
                            sizeof(source),
                            "BEGIN { x = 1");

    for (unsigned part = 1u; part < 2000u; ++part)
    {
        used += (size_t)snprintf(&source[used],
                                 sizeof(source) - used,
                                 " + 1");
    }

    used += (size_t)snprintf(&source[used],
                             sizeof(source) - used,
                             " + system(\"true\") }\n");

    struct dj_awk_explanation* const summed = d_awk_explain(source,
                                                            used,
                                                            "-");

    d_tests_check( (d_awk_explain_ok(summed)) &&
                   (d_awk_explain_note_count(summed) > 0u),
                   "long: the last operand of a chain is settled");
    d_awk_explain_free(summed);

    return;
}

/*
main
  Runs every test group and reports the aggregate result.

Parameter(s):
  none.
Return:
  Zero when every check passed, and one otherwise.
*/
int
main(void)
{
    d_tests_places();
    d_tests_roles();
    d_tests_items();
    d_tests_storyboard();
    d_tests_errors();
    d_tests_json();
    d_tests_long();

    printf("\n%d checks, %d failed\n",
           dj_internal_checks,
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}
