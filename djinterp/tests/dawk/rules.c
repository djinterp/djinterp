/*******************************************************************************
* djinterp [tools]                                                       rules.c
*
* Rule harness: a sheet's findings over fixture files, one per line.
*   Builds each file's source tree (dext_c or dext_cpp) and its text layer
* (dline) beneath one file node, evaluates every rule of the sheet through
* the engine's own d_property_evaluate - so a finding here is a finding
* under dcheck - and prints `path:line:column: message`, sorted by line.
* rules.sh diffs that against each fixture's `.expected` file.
*   With `--uncovered` it prints no findings: it reads every file given and
* then names each rule of the sheet that produced none, as
* `sheet:line: no fixture makes this rule fire`, and exits 1 if there is one.
* A rule whose selector names a type or an attribute no extension emits
* matches nothing and says nothing, so a rule is only known to work once
* some fixture has made it fire.
*
*
* requires:  C11
* path:      /tests/dawk/rules.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../inc/djinterp/tools/dawk/ext/check/dext_c.h"  // d_ext_c_build
// djinterp
#include "../../inc/djinterp/tools/dawk/ext/check/dext_cpp.h"  // d_ext_cpp_build
// std
#include <stdio.h>   // printf, fopen
#include <stdlib.h>  // malloc, free, qsort
#include <string.h>  // strcmp
// djinterp
#include "../../inc/djinterp/tools/dawk/dfs.h"        // d_fs_path_normalize
#include "../../inc/djinterp/tools/dawk/dline.h"      // d_line_build_text
#include "../../inc/djinterp/tools/dawk/dmatch.h"     // d_match_rule
#include "../../inc/djinterp/tools/dawk/dproperty.h"  // d_property_evaluate
#include "../../inc/djinterp/tools/dawk/dss.h"        // d_dss_parse
#include "../../inc/djinterp/c/text/text_intern.h"    // dj_text_intern


// dj_internal_finding
//   struct: one line of output, kept so the whole file's can be sorted.
struct dj_internal_finding
{
    uint32_t  line;
    uint32_t  column;
    char      message[160];
};

/**
 * @brief Orders two findings for qsort: by line, then column, then message.
 *
 * @param[in] _a  the first finding.
 * @param[in] _b  the second.
 * @return less than, equal to or greater than zero as `_a` comes before, with
 *         or after `_b`.
 */
static
int
d_internal_by_position(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_finding* a = _a;
    const struct dj_internal_finding* b = _b;

    // different lines: the earlier first
    if (a->line != b->line)
    {
        return (a->line < b->line) ? -1 : 1;
    }

    // one line, different columns: the earlier first
    if (a->column != b->column)
    {
        return (a->column < b->column) ? -1 : 1;
    }

    return strcmp(a->message,
                  b->message);
}

/**
 * @brief Reads a file whole.
 *
 * @param[in]  _path    the file.
 * @param[out] _length  receives the count of bytes read, when it is read.
 * @return the bytes, NUL-terminated, for the caller to free; NULL when the
 *         file does not open or there is no room for it.
 */
static
char*
d_internal_slurp(
    const char* _path,
    size_t*     _length
)
{
    FILE* const handle = fopen(_path,
                               "rb");

    // a file that does not open
    if (!handle)
    {
        return NULL;
    }

    (void)fseek(handle,
                0,
                SEEK_END);

    const long size = ftell(handle);

    (void)fseek(handle,
                0,
                SEEK_SET);

    char* const text = malloc((size_t)((size > 0) ? size : 0) + 1u);

    // room for it: read whole
    if (text)
    {
        *_length       = fread(text,
                               1u,
                               (size_t)((size > 0) ? size : 0),
                               handle);
        text[*_length] = '\0';
    }

    (void)fclose(handle);

    return text;
}

/*
main
  Prints each finding the sheet named first makes over the files named after
it, sorted by line, as `path:line:column: message`; with --uncovered first, it
prints none, and names instead each rule of the sheet that no file made fire.
  Returns 0 when it ran, or when no rule went uncovered; 1 when one did; 2 when
too few names are given, the sheet cannot be read, parsed or bound, or memory
runs out.
  Nested six deep where the findings grow, inside the walk over each node, each
rule and each declaration, for each file named.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const bool uncovered = ( (_argc > 1) &&
                             (strcmp(_argv[1],
                                     "--uncovered") == 0) );

    // the mode is the first argument, when there is one
    if (uncovered)
    {
        --_argc;
        ++_argv;
    }

    if (_argc < 3)
    {
        (void)fprintf(stderr,
                      "usage: rules [--uncovered] <sheet> <file>...\n");

        return 2;
    }

    // a path is read with `/` between its parts, however it was typed: a
    // finding names its file by the path, and the goldens are written so
    for (int arg = 1; arg < _argc; ++arg)
    {
        d_fs_path_normalize(_argv[arg]);
    }

    size_t      sheet_length = 0u;
    char* const sheet_text   = d_internal_slurp(_argv[1],
                                                &sheet_length);

    struct dj_dss_error   error = {0};
    struct dj_dss_sheet*  sheet = sheet_text
                                ? d_dss_parse(sheet_text,
                                              sheet_length,
                                              &error)
                                : NULL;

    // a sheet that cannot be read or does not parse
    if (!sheet)
    {
        (void)fprintf(stderr,
                      "rules: %s did not parse\n",
                      _argv[1]);

        return 2;
    }

    struct dj_text_intern* const symbols  = d_text_intern_new();
    uint32_t                     bad_line = 0u;
    const char*                  bad_name = NULL;
    const char*                  bad_why  = NULL;

    // one table for sheet and trees; a property nobody registered is refused
    if ( (!symbols)                     ||
         (!d_dss_bind(sheet,
                      symbols))         ||
         (!d_schema_validate(d_property_schema(),
                             sheet,
                             &bad_line,
                             &bad_name,
                             &bad_why)) )
    {
        (void)fprintf(stderr,
                      "rules: %s:%u: property '%s' refused: %s\n",
                      _argv[1],
                      bad_line,
                      bad_name ? bad_name : "",
                      bad_why ? bad_why : "no symbol table");

        return 2;
    }

    const size_t rules = d_dss_rule_count(sheet);

    // per rule: the findings it produced over every file
    size_t* const fired = calloc(rules + 1u,
                                 sizeof(*fired));

    // no room to count
    if (!fired)
    {
        return 2;
    }

    // each file named after the sheet
    for (int arg = 2; arg < _argc; ++arg)
    {
        size_t      length = 0u;
        char* const text   = d_internal_slurp(_argv[arg],
                                              &length);

        // a file that cannot be read
        if (!text)
        {
            continue;
        }

        struct dj_source source = {0};

        d_source_init(&source,
                      text,
                      length,
                      _argv[arg]);
        (void)d_source_skip_bom(&source);

        struct dj_token_node_input input = { &source, NULL };
        struct dj_node_tree* const tree = d_node_tree_new_shared(symbols);

        const uint32_t file = d_ext_cpp_accepts(_argv[arg])
            ? d_ext_cpp_build(tree,
                              D_DSS_NO_INDEX,
                              0,
                              &input,
                              NULL)
            : d_ext_c_build(tree,
                            D_DSS_NO_INDEX,
                            0,
                            &input,
                            NULL);

        // the text layer hangs from the same file node as the source tree
        if (file != D_DSS_NO_INDEX)
        {
            (void)d_line_build_text(tree,
                                    file,
                                    text,
                                    length);
        }

        const size_t                count    = d_node_count(tree);
        size_t                      found    = 0u;
        size_t                      capacity = 64u;
        struct dj_internal_finding* findings =
            malloc(capacity * sizeof(*findings));

        // each node, against each rule, while there is room for findings
        for (uint32_t node = 0u;
             ( (findings)               &&
               (node < (uint32_t)count) );
             ++node)
        {
            for (size_t at = 0u; at < rules; ++at)
            {
                const struct dj_dss_rule* const rule =
                    d_dss_rule_at(sheet,
                                  (uint32_t)at);

                // a rule that does not match the node
                if (!d_match_rule(sheet,
                                  tree,
                                  node,
                                  rule))
                {
                    continue;
                }

                // each of the rule's declarations
                for (uint32_t which = 0u;
                     which < rule->declaration_count;
                     ++which)
                {
                    const struct dj_dss_declaration* const declaration =
                        d_dss_declaration_at(sheet,
                                             rule->first_declaration + which);
                    bool                                   evaluated   = false;

                    const bool holds = d_property_evaluate(sheet,
                                                           tree,
                                                           node,
                                                           declaration,
                                                           &evaluated);

                    // a finding: a declaration that evaluated and failed
                    if ( (!evaluated) ||
                         (holds) )
                    {
                        continue;
                    }

                    ++fired[at];

                    // no room left: twice as much
                    if (found == capacity)
                    {
                        capacity *= 2u;

                        struct dj_internal_finding* const grown =
                            realloc(findings,
                                    capacity * sizeof(*findings));

                        // none to be had: the findings so far stand
                        if (!grown)
                        {
                            break;
                        }

                        findings = grown;
                    }

                    const struct dj_node* const  at_node = d_node_at(tree,
                                                                     node);
                    const char* const           property =
                        d_dss_text(sheet,
                                   declaration->property);
                    const struct dj_dss_value* const value =
                        d_dss_value_at(sheet,
                                       declaration->first_value);

                    findings[found].line   = at_node->line;
                    findings[found].column = at_node->start_column;
                    (void)snprintf(findings[found].message,
                                   sizeof(findings[found].message),
                                   "%s",
                                   ( (strcmp(property,
                                             "violation") == 0) &&
                                     (value) &&
                                     (value->text != D_DSS_NO_INDEX) )
                                   ? d_dss_text(sheet,
                                                value->text)
                                   : property);
                    ++found;
                }
            }
        }

        if (findings)
        {
            qsort(findings,
                  found,
                  sizeof(*findings),
                  d_internal_by_position);

            // unless --uncovered: each finding, in order
            for (size_t at = 0u;
                 ( (!uncovered) &&
                   (at < found) );
                 ++at)
            {
                (void)printf("%s:%u:%u: %s\n",
                             _argv[arg],
                             findings[at].line,
                             findings[at].column,
                             findings[at].message);
            }
        }

        free(findings);
        d_node_tree_free(tree);
        free(text);
    }

    int status = 0;

    // the rules no file made fire, by their line in the sheet
    for (size_t at = 0u;
         ( (uncovered)  &&
           (at < rules) );
         ++at)
    {
        // a rule no file made fire
        if (fired[at] == 0u)
        {
            (void)printf("%s:%u: no fixture makes this rule fire\n",
                         _argv[1],
                         d_dss_rule_at(sheet,
                                       (uint32_t)at)->line);
            status = 1;
        }
    }

    free(fired);
    d_dss_free(sheet);
    d_text_intern_free(symbols);
    free(sheet_text);

    return status;
}
