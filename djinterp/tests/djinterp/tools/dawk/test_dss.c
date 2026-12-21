/*******************************************************************************
* djinterp [tools]                                                    test_dss.c
*
* Exercises `dss.h`: parses the sheet a file holds and prints what the parser
* stored, at-rules and then style rules, each selector as its compounds'
* simples and its steps' combinators, each declaration as its property and
* its count of values.  A sheet that does not parse is reported at its line
* and column.
*
*
* requires:  C11
* path:      /tests/djinterp/tools/dawk/test_dss.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dss.h"  // corresponding header
// std
#include <stdio.h>   // fopen, fread, printf, fprintf, perror
#include <stdlib.h>  // malloc, free


/**
 * @brief The name of a simple selector's kind, as printed.
 *
 * @param[in] _kind  the kind.
 * @return "*", "type", "class", "attr", "pseudo" or "pseudo-el"; "?" for a
 *         kind past those.
 */
static
const char*
d_tests_dss_kind_name(
    unsigned _kind
)
{
    static const char* const names[] =
    {
        "*", "type", "class", "attr", "pseudo", "pseudo-el"
    };

    return (_kind < 6) ? names[_kind] : "?";
}

/**
 * @brief The name of a step's combinator, as printed.
 *
 * @param[in] _combinator  the combinator.
 * @return "desc", ">", "+" or "..."; "?" for a combinator past those.
 */
static
const char*
d_tests_dss_combinator_name(
    unsigned _combinator
)
{
    static const char* const names[] = { "desc", ">", "+", "..." };

    return (_combinator < 4) ? names[_combinator] : "?";
}

/**
 * @brief Reads a file whole.
 *
 * @param[in]  _path    the file.
 * @param[out] _length  the count of bytes read.
 * @return the bytes, NUL-terminated, for the caller to free; NULL, having
 *         said why on stderr, when the file cannot be read.
 */
static
char*
d_tests_dss_read(
    const char* _path,
    size_t*     _length
)
{
    FILE* const file = fopen(_path,
                             "rb");

    // a file that does not open
    if (!file)
    {
        perror(_path);

        return NULL;
    }

    (void)fseek(file,
                0,
                SEEK_END);

    const long size = ftell(file);

    (void)fseek(file,
                0,
                SEEK_SET);

    char* const text = (size >= 0) ? malloc((size_t)size + 1)
                                   : NULL;

    // a size that cannot be told, or no room for it
    if (!text)
    {
        fprintf(stderr,
                "%s: cannot be read\n",
                _path);
        (void)fclose(file);

        return NULL;
    }

    *_length       = fread(text,
                           1,
                           (size_t)size,
                           file);
    text[*_length] = 0;
    (void)fclose(file);

    return text;
}

/**
 * @brief Prints a compound's simples, each as its kind and its name.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _compound  the compound's index.
 */
static
void
d_tests_dss_print_compound(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _compound
)
{
    const struct dj_dss_compound* const compound = d_dss_compound_at(_sheet,
                                                                     _compound);

    // each simple, in order
    for (uint32_t k = 0; k < compound->simple_count; k++)
    {
        const struct dj_dss_simple* const simple =
            d_dss_simple_at(_sheet,
                            compound->first_simple + k);

        printf("%s(%s)",
               d_tests_dss_kind_name(simple->kind),
               (simple->name == D_DSS_NO_INDEX) ? ""
                                                : d_dss_text(_sheet,
                                                             simple->name));
    }

    return;
}

/**
 * @brief Prints a style rule on one line: its line, its selectors, and each
 *        declaration's property with its count of values.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _rule   the rule.
 */
static
void
d_tests_dss_print_rule(
    const struct dj_dss_sheet* _sheet,
    const struct dj_dss_rule*  _rule
)
{
    printf("  line %-4u ",
           _rule->line);

    // each selector, separated by commas
    for (uint32_t s = 0; s < _rule->selector_count; s++)
    {
        const struct dj_dss_selector* const selector =
            d_dss_selector_at(_sheet,
                              _rule->first_selector + s);

        // a separator before all but the first
        if (s)
        {
            printf(", ");
        }

        d_tests_dss_print_compound(_sheet,
                                   selector->head);

        // each step: its combinator, then its compound
        for (uint32_t t = 0; t < selector->step_count; t++)
        {
            const struct dj_dss_step* const step =
                d_dss_step_at(_sheet,
                              selector->first_step + t);

            printf(" %s ",
                   d_tests_dss_combinator_name(step->combinator));
            d_tests_dss_print_compound(_sheet,
                                       step->compound);
        }
    }

    printf("  {");

    // each declaration
    for (uint32_t d = 0; d < _rule->declaration_count; d++)
    {
        const struct dj_dss_declaration* const declaration =
            d_dss_declaration_at(_sheet,
                                 _rule->first_declaration + d);

        printf(" %s:%u",
               d_dss_text(_sheet,
                          declaration->property),
               declaration->value_count);
    }

    printf(" }\n");

    return;
}

/*
main
  Parses the sheet the file named on the command line holds, and prints it.
  Returns 0 when it parses, 1 when it does not, and 2 when no file is named
or the file cannot be read.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    // no sheet named
    if (_argc < 2)
    {
        fprintf(stderr,
                "usage: test_dss <sheet.dss>\n");

        return 2;
    }

    size_t      length = 0;
    char* const text   = d_tests_dss_read(_argv[1],
                                          &length);

    // a file that cannot be read
    if (!text)
    {
        return 2;
    }

    struct dj_dss_error        error = {0};
    struct dj_dss_sheet* const sheet = d_dss_parse(text,
                                                   length,
                                                   &error);

    // a sheet that does not parse
    if (!sheet)
    {
        fprintf(stderr,
                "%s:%u:%u: %s\n",
                _argv[1],
                error.line,
                error.column,
                error.message ? error.message : "parse failed");
        free(text);

        return 1;
    }

    printf("at-rules: %zu   style rules: %zu\n\n",
           d_dss_at_rule_count(sheet),
           d_dss_rule_count(sheet));

    // each at-rule: its name, its prelude, its rows and its line
    for (size_t i = 0; i < d_dss_at_rule_count(sheet); i++)
    {
        const struct dj_dss_at_rule* const at = d_dss_at_rule_at(sheet,
                                                                 i);

        printf("  @%s %s  (%u rows, line %u)\n",
               d_dss_text(sheet,
                          at->name),
               (at->prelude == D_DSS_NO_INDEX) ? ""
                                               : d_dss_text(sheet,
                                                            at->prelude),
               at->declaration_count,
               at->line);
    }

    printf("\n");

    // each style rule
    for (size_t i = 0; i < d_dss_rule_count(sheet); i++)
    {
        d_tests_dss_print_rule(sheet,
                               d_dss_rule_at(sheet,
                                             i));
    }

    d_dss_free(sheet);
    free(text);

    return 0;
}
