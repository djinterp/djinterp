/*******************************************************************************
* djinterp [tools]                                                        lint.c
*
* Lint driver: builds a tree per file through the extension that claims it,
* runs a sheet over it, and reports every finding.  A finding is a
* declaration the engine's own evaluator evaluates and finds failing, as it is
* under dcheck; the first findings (24, or LINT_SHOW's count) are printed with
* the line they are on, and each rule's count after.  A file that says near
* its top that it is generated is passed over: its generator is judged, not
* it.
*   usage: lint <sheet> <files...>
*
*
* requires:  C11
* path:      /tests/dawk/lint.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.05
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdbool.h>  // bool, true, false
#include <stdio.h>    // fopen, fread, printf, fprintf, snprintf
#include <stdlib.h>   // malloc, calloc, free, getenv, atoi
#include <string.h>   // strcmp, strstr
// djinterp
#include "../../inc/djinterp/c/text/text_intern.h"           // dj_text_intern
#include "../../inc/djinterp/tools/dawk/dmatch.h"            // d_match_rule
#include "../../inc/djinterp/tools/dawk/dproperty.h"  // d_property_evaluate
#include "../../inc/djinterp/tools/dawk/dss.h"               // d_dss_parse
#include "../../inc/djinterp/tools/dawk/ext/check/dext_c.h"  // d_ext_c_build
#include "../../inc/djinterp/tools/dawk/ext/check/dext_cpp.h"  // d_ext_cpp_build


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
d_tests_lint_source_of(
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
d_tests_lint_input_of(
    const char* _text,
    size_t      _length,
    const char* _path
)
{
    static struct dj_token_node_input input = {0};

    input.source = d_tests_lint_source_of(_text,
                                          _length,
                                          _path);
    input.sink   = NULL;

    return &input;
}

/**
 * @brief Reads a file whole.
 *
 * @param[in]  _path    the file.
 * @param[out] _length  receives the count of bytes read.
 * @return the bytes, NUL-terminated, for the caller to free; NULL when the
 *         file does not open.
 */
static
char*
d_tests_lint_read(
    const char* _path,
    size_t*     _length
)
{
    FILE* const file = fopen(_path,
                             "rb");

    // a file that does not open
    if (!file)
    {
        return NULL;
    }

    (void)fseek(file,
                0,
                SEEK_END);

    const long size = ftell(file);

    (void)fseek(file,
                0,
                SEEK_SET);

    char* const text = malloc((size_t)size + 1);

    *_length       = fread(text,
                           1,
                           (size_t)size,
                           file);
    (void)fclose(file);
    text[*_length] = 0;

    return text;
}

/**
 * @brief Prints one line of a text, its leading blanks dropped and at most
 *        70 characters of it, under a finding.
 *
 * @param[in] _text    the text.
 * @param[in] _length  the length of `_text`, in bytes.
 * @param[in] _line    the line's number, from 1.
 */
static
void
d_tests_lint_print_line(
    const char* _text,
    size_t      _length,
    uint32_t    _line
)
{
    uint32_t at    = 1;
    size_t   start = 0;

    // up to the line's first character
    while ( (start < _length) &&
            (at < _line) )
    {
        // each line feed passed is a line done
        if (_text[start++] == '\n')
        {
            ++at;
        }
    }

    size_t end = start;

    // up to the line's end
    while ( (end < _length)      &&
            (_text[end] != '\n') &&
            (_text[end] != '\r') )
    {
        ++end;
    }

    // past its leading blanks
    while ( (start < end)            &&
            ( (_text[start] == ' ') ||
              (_text[start] == '\t') ) )
    {
        ++start;
    }

    printf("      | %.*s\n",
           (int)( ((end - start) > 70) ? 70 : (end - start) ),
           _text + start);

    return;
}

/*
main
  Parses the sheet named first and reports its findings over each file named
after it, then each rule's count.
  Returns 0 when the sheet parses, whatever it finds; 2 when too few names are
given or the sheet does not parse.
  Nested six deep where a failed declaration is reported by its property,
inside the walk over each node, each rule and each declaration, for each file
named.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    // no sheet, or no file
    if (_argc < 3)
    {
        fprintf(stderr,
                "usage: lint <sheet> <files...>\n");

        return 2;
    }

    size_t      sheet_length = 0;
    char* const sheet_text   = d_tests_lint_read(_argv[1],
                                                 &sheet_length);

    struct dj_dss_error          error   = {0};
    struct dj_dss_sheet* const   sheet   = d_dss_parse(sheet_text,
                                                       sheet_length,
                                                       &error);
    struct dj_text_intern* const symbols = d_text_intern_new();

    // a sheet that parsed is named in the files' symbols
    if (sheet)
    {
        (void)d_dss_bind(sheet,
                         symbols);
    }

    // a sheet that did not parse
    if (!sheet)
    {
        fprintf(stderr,
                "sheet did not parse\n");

        return 2;
    }

    const size_t      rules      = d_dss_rule_count(sheet);
    size_t* const     hits       = calloc(rules,
                                          sizeof(size_t));
    size_t            files      = 0;
    size_t            nodes      = 0;
    size_t            shown      = 0;
    size_t            limit      = 24;
    size_t            lex_errors = 0;
    const char* const env        = getenv("LINT_SHOW");

    // LINT_SHOW sets how many findings are printed
    if (env)
    {
        limit = (size_t)atoi(env);
    }

    static const char marker[]  = "Auto-generated. Do not edit by hand.";
    size_t            generated = 0;

    // each file named after the sheet
    for (int a = 2; a < _argc; ++a)
    {
        size_t      length = 0;
        char* const text   = d_tests_lint_read(_argv[a],
                                               &length);

        // a file that does not open
        if (!text)
        {
            continue;
        }

        // a file that declares itself generated is judged by its generator,
        // not by a style sheet: look for the marker near its top
        {
            const size_t head = (length < 4096) ? length : 4096;
            const char   kept = text[head];

            text[head] = 0;

            const bool marked = (strstr(text,
                                        marker) != NULL);

            text[head] = kept;

            // generated: passed over
            if (marked)
            {
                ++generated;
                free(text);

                continue;
            }
        }

        struct dj_node_tree* const              tree  =
            d_node_tree_new_shared(symbols);
        struct dj_token_node_stats              stats = {0};
        const struct dj_token_node_input* const input =
            d_tests_lint_input_of(text,
                                  length,
                                  _argv[a]);

        const uint32_t root = d_ext_cpp_accepts(_argv[a])
                            ? d_ext_cpp_build(tree,
                                              D_DSS_NO_INDEX,
                                              0,
                                              input,
                                              &stats)
                            : d_ext_c_build(tree,
                                            D_DSS_NO_INDEX,
                                            0,
                                            input,
                                            &stats);

        // a file neither extension builds
        if (root == D_DSS_NO_INDEX)
        {
            d_node_tree_free(tree);
            free(text);

            continue;
        }

        ++files;
        nodes      += d_node_count(tree);
        lex_errors += stats.lex_errors;

        // each node, against each rule
        for (uint32_t node = 0; node < (uint32_t)d_node_count(tree); ++node)
        {
            for (size_t r = 0; r < rules; ++r)
            {
                const struct dj_dss_rule* const rule =
                    d_dss_rule_at(sheet,
                                  (uint32_t)r);

                // a rule that does not match the node
                if (!d_match_rule(sheet,
                                  tree,
                                  node,
                                  rule))
                {
                    continue;
                }

                // each of the rule's declarations
                for (uint32_t d = 0; d < rule->declaration_count; ++d)
                {
                    const struct dj_dss_declaration* const decl    =
                        d_dss_declaration_at(sheet,
                                             rule->first_declaration + d);
                    const char* const                      prop    =
                        d_dss_text(sheet,
                                   decl->property);
                    const struct dj_dss_value* const       value   =
                        d_dss_value_at(sheet,
                                       decl->first_value);
                    const struct dj_node* const            at      =
                        d_node_at(tree,
                                  node);
                    bool                                   found   = false;
                    char                                   why[96] = "";

                    // the engine's evaluator decides, as it does for dcheck:
                    // a finding is a declaration that evaluated and failed
                    bool       evaluated = false;
                    const bool holds     = d_property_evaluate(sheet,
                                                               tree,
                                                               node,
                                                               decl,
                                                               &evaluated);

                    // evaluated, and failed: why, by the property
                    if ( (evaluated) &&
                         (!holds) )
                    {
                        found = true;

                        // a violation says its own message
                        if ( (strcmp(prop,
                                     "violation") == 0) &&
                             (value)                    &&
                             (value->text != D_DSS_NO_INDEX) )
                        {
                            (void)snprintf(why,
                                           sizeof why,
                                           "%s",
                                           d_dss_text(sheet,
                                                      value->text));
                        }
                        // a column says where it is and where it should be
                        else if (strcmp(prop,
                                        "start-column") == 0)
                        {
                            (void)snprintf(why,
                                           sizeof why,
                                           "column %u, want %.0f",
                                           at->start_column,
                                           value ? value->number : 0.0);
                        }
                        else
                        {
                            (void)snprintf(why,
                                           sizeof why,
                                           "%s fails",
                                           prop);
                        }
                    }

                    // no finding
                    if (!found)
                    {
                        continue;
                    }

                    ++hits[r];

                    // the first few findings, printed with their line
                    if (shown++ < limit)
                    {
                        printf("  %s:%u:%u  rule %zu (line %u of sheet): "
                               "%s\n",
                               _argv[a],
                               at->line,
                               at->start_column,
                               r,
                               rule->line,
                               why);
                        d_tests_lint_print_line(text,
                                                length,
                                                at->line);
                    }
                }
            }
        }

        d_node_tree_free(tree);
        free(text);
    }

    printf("\n%zu files, %zu nodes (%zu generated files skipped), "
           "%zu lexical errors\n",
           files,
           nodes,
           generated,
           lex_errors);

    // each rule's count
    for (size_t r = 0; r < rules; ++r)
    {
        printf("  rule %zu (sheet line %u): %zu finding(s)\n",
               r,
               d_dss_rule_at(sheet,
                             (uint32_t)r)->line,
               hits[r]);
    }

    free(hits);
    d_dss_free(sheet);
    free(sheet_text);

    return 0;
}
