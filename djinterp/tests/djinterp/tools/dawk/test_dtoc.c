/*******************************************************************************
* djinterp [tools]                                                   test_dtoc.c
*
* Exercises `dtoc.h`: each kind of finding, from a text that has it, with and
* without mending; the line ends kept; a note after a section's name; an
* underline counted in characters; an entry's further names; and the arguments
* refused.
*
*
* requires:  C11
* path:      /tests/djinterp/tools/dawk/test_dtoc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dtoc.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // printf, snprintf
#include <stdlib.h>   // free
#include <string.h>   // strcmp, strlen, strstr


// D_TESTS_TOC_BANNER
//   constant: a banner's last line and the empty line after it, which a
// table is written after; the rule of 79 `*` and a `/`, in two halves.
#define D_TESTS_TOC_BANNER                                                    \
    "/* a banner */\n"                                                        \
    "****************************************"                                \
    "***************************************/\n"                              \
    "\n"

// D_TESTS_TOC_RULE_SECTION
//   constant: a section's rule, `//` and 78 `=`, in two halves.
#define D_TESTS_TOC_RULE_SECTION                                              \
    "//======================================="                               \
    "=======================================\n"

// D_TESTS_TOC_RULE_SUBSECTION
//   constant: a subsection's rule, `//` and 78 `-`, in two halves.
#define D_TESTS_TOC_RULE_SUBSECTION                                           \
    "//---------------------------------------"                               \
    "---------------------------------------\n"

// D_TESTS_TOC_BODY
//   constant: a body of one section, one subsection and two items.
#define D_TESTS_TOC_BODY                                                      \
    D_TESTS_TOC_RULE_SECTION                                                  \
    "// 1.  CONSTANTS\n"                                                      \
    D_TESTS_TOC_RULE_SECTION                                                  \
    "\n"                                                                      \
    "// 1.1    Limits\n"                                                      \
    D_TESTS_TOC_RULE_SUBSECTION                                               \
    "// 1.1.1\n"                                                              \
    "// D_A\n"                                                                \
    "#define D_A 1\n"                                                         \
    "\n"                                                                      \
    "// 1.1.2\n"                                                              \
    "// D_B\n"                                                                \
    "#define D_B 2\n"

// D_TESTS_TOC_TABLE
//   constant: the table that agrees with D_TESTS_TOC_BODY.
#define D_TESTS_TOC_TABLE                                                     \
    "/*\n"                                                                    \
    "TABLE OF CONTENTS\n"                                                     \
    "=================\n"                                                     \
    "1.  CONSTANTS\n"                                                         \
    "    ---------\n"                                                         \
    "    1.  Limits\n"                                                        \
    "         1.  D_A\n"                                                      \
    "         2.  D_B\n"                                                      \
    "*/\n"

static int dj_internal_checks = 0;
static int dj_internal_failed = 0;

/**
 * @brief Counts one check, and prints its verdict.
 *
 * @param[in] _name  what the check is, as printed.
 * @param[in] _held  whether it held.
 */
static
void
d_tests_toc_check(
    const char* _name,
    bool        _held
)
{
    ++dj_internal_checks;

    // a check that did not hold
    if (!_held)
    {
        ++dj_internal_failed;
    }

    printf("  %s  %s\n",
           (_held) ? "ok  " : "FAIL",
           _name);

    return;
}

/**
 * @brief Holds a text to its table, and counts its findings of one kind.
 *
 * @param[in]  _text      the text.
 * @param[in]  _fix       whether to mend.
 * @param[in]  _kind      the kind to count.
 * @param[out] _out       receives the mended text, for the caller to free.
 * @param[out] _mended    receives how many of the kind were mended.
 * @return how many findings of the kind there were; (size_t)-1 when the text
 *         could not be read.
 */
static
size_t
d_tests_toc_run(
    const char*      _text,
    bool             _fix,
    enum dj_toc_kind _kind,
    char**           _out,
    size_t*          _mended
)
{
    struct dj_toc_findings findings = {0};
    size_t                 length   = 0u;
    size_t                 count    = 0u;

    *_mended = 0u;

    // the text, held to its table
    if (!d_toc_text(_text,
                    strlen(_text),
                    _fix,
                    _out,
                    &length,
                    &findings))
    {
        return (size_t)-1;
    }

    for (size_t at = 0u; at < findings.count; ++at)
    {
        if (findings.items[at].kind == _kind)
        {
            ++count;
            *_mended += (findings.items[at].mended) ? 1u : 0u;
        }
    }

    d_toc_findings_free(&findings);

    return count;
}

/*
d_tests_toc_agrees
  A table that agrees, and one whose section's name carries a note.
  Tests the following:
  - no finding, and nothing mended
  - a note after a section's name agrees with it
*/
static
void
d_tests_toc_agrees(void)
{
    char*  out    = NULL;
    size_t mended = 0u;

    printf("-- agreeing --\n");
    d_tests_toc_check("a table that agrees has no layout finding",
                      (d_tests_toc_run(D_TESTS_TOC_BANNER D_TESTS_TOC_TABLE
                                       D_TESTS_TOC_BODY,
                                       true,
                                       D_TOC_LAYOUT,
                                       &out,
                                       &mended) == 0u));
    d_tests_toc_check("and nothing is written",
                      (out == NULL));
    free(out);
    out = NULL;
    d_tests_toc_check("a note after a section's name agrees",
                      (d_tests_toc_run(D_TESTS_TOC_BANNER
                                       "/*\n"
                                       "TABLE OF CONTENTS\n"
                                       "=================\n"
                                       "1.  CONSTANTS (a note)\n"
                                       "    ---------\n"
                                       "    1.  Limits\n"
                                       "         1.  D_A\n"
                                       "         2.  D_B\n"
                                       "*/\n"
                                       D_TESTS_TOC_BODY,
                                       true,
                                       D_TOC_NAME,
                                       &out,
                                       &mended) == 0u));
    free(out);

    return;
}

/*
d_tests_toc_mended
  The three kinds a run mends.
  Tests the following:
  - a heading the table leaves out is said, and added under _fix
  - without _fix it is said and nothing is written
  - a header with no table gets one after its banner
  - a table laid out wrong is laid out again, an underline counted in
    characters
  - CRLF line ends are kept
*/
static
void
d_tests_toc_mended(void)
{
    char*       out     = NULL;
    size_t      mended  = 0u;
    const char* missing = D_TESTS_TOC_BANNER
                          "/*\n"
                          "TABLE OF CONTENTS\n"
                          "=================\n"
                          "1.  CONSTANTS\n"
                          "    ---------\n"
                          "    1.  Limits\n"
                          "         1.  D_A\n"
                          "*/\n"
                          D_TESTS_TOC_BODY;

    printf("-- mended --\n");
    d_tests_toc_check("a heading the table leaves out is missing",
                      (d_tests_toc_run(missing,
                                       false,
                                       D_TOC_MISSING,
                                       &out,
                                       &mended) == 1u));
    d_tests_toc_check("and without _fix nothing is written",
                      ( (out == NULL) &&
                        (mended == 0u) ));
    (void)d_tests_toc_run(missing,
                          true,
                          D_TOC_MISSING,
                          &out,
                          &mended);
    d_tests_toc_check("under _fix it is added",
                      ( (out != NULL)   &&
                        (mended == 1u)  &&
                        (strstr(out,
                                "         2.  D_B\n*/\n") != NULL) ));
    free(out);
    out = NULL;
    (void)d_tests_toc_run(D_TESTS_TOC_BANNER D_TESTS_TOC_BODY,
                          true,
                          D_TOC_NO_TABLE,
                          &out,
                          &mended);
    d_tests_toc_check("a header with no table gets one after its banner",
                      ( (out != NULL)   &&
                        (mended == 1u)  &&
                        (strstr(out,
                                "/\n\n" D_TESTS_TOC_TABLE "\n") != NULL) ));
    free(out);
    out = NULL;
    (void)d_tests_toc_run(D_TESTS_TOC_BANNER
                          "/*\n"
                          "TABLE OF CONTENTS\n"
                          "=================\n"
                          "1.  CONSTANTS \xE2\x80\x94 ALL\n"
                          "    --------------------\n"
                          "    1.  Limits\n"
                          "        1. D_A\n"
                          "\n"
                          "        2. D_B\n"
                          "*/\n"
                          D_TESTS_TOC_RULE_SECTION
                          "// 1.  CONSTANTS \xE2\x80\x94 ALL\n"
                          D_TESTS_TOC_RULE_SECTION
                          "// 1.1    Limits\n"
                          D_TESTS_TOC_RULE_SUBSECTION
                          "// 1.1.1\n"
                          "// D_A\n"
                          "// 1.1.2\n"
                          "// D_B\n",
                          true,
                          D_TOC_LAYOUT,
                          &out,
                          &mended);
    d_tests_toc_check("a table laid out wrong is laid out again",
                      ( (out != NULL)   &&
                        (mended == 1u)  &&
                        (strstr(out,
                                "    1.  Limits\n"
                                "         1.  D_A\n"
                                "         2.  D_B\n") != NULL) ));
    d_tests_toc_check("its underline counted in characters",
                      ( (out != NULL) &&
                        (strstr(out,
                                "\n    ---------------\n") != NULL) ));
    free(out);
    out = NULL;
    (void)d_tests_toc_run("/*\r\n"
                          "TABLE OF CONTENTS\r\n"
                          "=================\r\n"
                          "1.  CONSTANTS\r\n"
                          "    ---------\r\n"
                          "*/\r\n"
                          D_TESTS_TOC_RULE_SECTION
                          "// 1.  CONSTANTS\r\n"
                          D_TESTS_TOC_RULE_SECTION
                          "// 1.1    Limits\r\n"
                          D_TESTS_TOC_RULE_SUBSECTION,
                          true,
                          D_TOC_MISSING,
                          &out,
                          &mended);
    d_tests_toc_check("CRLF line ends are kept",
                      ( (out != NULL) &&
                        (strstr(out,
                                "    1.  Limits\r\n*/\r\n") != NULL) ));
    free(out);

    return;
}

/*
d_tests_toc_said
  The kinds a run says and leaves.
  Tests the following:
  - a table line no heading claims is an orphan, and kept
  - a name that is not its heading's is said, and kept
  - a marker followed by prose has no name
  - a line the table cannot read leaves it whole
  - a number used twice is said, and no table is written
*/
static
void
d_tests_toc_said(void)
{
    char*  out    = NULL;
    size_t mended = 0u;

    printf("-- said and left --\n");
    d_tests_toc_check("a table line no heading claims is an orphan",
                      (d_tests_toc_run(D_TESTS_TOC_BANNER
                                       "/*\n"
                                       "TABLE OF CONTENTS\n"
                                       "=================\n"
                                       "1.  CONSTANTS\n"
                                       "    ---------\n"
                                       "    1.  Limits\n"
                                       "         1.  D_A\n"
                                       "         2.  D_B\n"
                                       "         3.  D_C\n"
                                       "*/\n"
                                       D_TESTS_TOC_BODY,
                                       true,
                                       D_TOC_ORPHAN,
                                       &out,
                                       &mended) == 1u));
    d_tests_toc_check("and the table is kept",
                      (out == NULL));
    free(out);
    out = NULL;
    d_tests_toc_check("a name that is not its heading's is said",
                      (d_tests_toc_run(D_TESTS_TOC_BANNER
                                       "/*\n"
                                       "TABLE OF CONTENTS\n"
                                       "=================\n"
                                       "1.  CONSTANTS\n"
                                       "    ---------\n"
                                       "    1.  Limits\n"
                                       "         1.  D_A\n"
                                       "         2.  D_BEE\n"
                                       "*/\n"
                                       D_TESTS_TOC_BODY,
                                       true,
                                       D_TOC_NAME,
                                       &out,
                                       &mended) == 1u));
    free(out);
    out = NULL;
    d_tests_toc_check("a marker followed by prose has no name",
                      (d_tests_toc_run(D_TESTS_TOC_BANNER D_TESTS_TOC_TABLE
                                       D_TESTS_TOC_BODY
                                       "// 1.1.3\n"
                                       "// what the third one is, said at "
                                       "length.\n",
                                       true,
                                       D_TOC_UNNAMED,
                                       &out,
                                       &mended) == 1u));
    free(out);
    out = NULL;
    d_tests_toc_check("a line the table cannot read is said",
                      (d_tests_toc_run(D_TESTS_TOC_BANNER
                                       "/*\n"
                                       "TABLE OF CONTENTS\n"
                                       "=================\n"
                                       "1.  CONSTANTS\n"
                                       "    (a note on a line of its own)\n"
                                       "*/\n"
                                       D_TESTS_TOC_BODY,
                                       true,
                                       D_TOC_UNREAD,
                                       &out,
                                       &mended) == 1u));
    d_tests_toc_check("and the table is left whole",
                      (out == NULL));
    free(out);
    out = NULL;
    d_tests_toc_check("a number used twice is said",
                      (d_tests_toc_run(D_TESTS_TOC_BANNER D_TESTS_TOC_BODY
                                       "// 1.1.2\n"
                                       "// D_C\n",
                                       true,
                                       D_TOC_NUMBERING,
                                       &out,
                                       &mended) == 1u));
    d_tests_toc_check("and no table is written",
                      (out == NULL));
    free(out);

    return;
}

/*
d_tests_toc_further
  An entry that covers two or more symbols, each on a line of its own.
  Tests the following:
  - beneath an item, in the first name's column, a name is read, and a table
    laid out again keeps it, in the column the first one moves to
  - a heading that gives them all on one line, by commas, slashes or `and`,
    agrees; one that gives others does not
  - in another column, as two words, or beneath a subsection's words, the line
    is not read
*/
static
void
d_tests_toc_further(void)
{
    static const char* const agreed[] =
    {
        "D_A",
        "D_A, D_B, D_C",
        "D_A / D_B / D_C",
        "D_A, D_B and D_C",
        "D_A, D_B, and D_C (three)"
    };
    static const char* const other[] =
    {
        "D_A, D_B",
        "D_A, D_C, D_B",
        "D_A, D_B, D_CC",
        "D_A D_B D_C"
    };
    static const char* const unread[] =
    {
        "    1.  Limits\n         1.  D_A\n          D_B\n",
        "    1.  Limits\n         1.  D_A\n             D_B D_C\n",
        "    1.  Limits\n        beyond\n         1.  D_A\n"
    };

    char   text[1024] = {0};
    char*  out        = NULL;
    size_t mended     = 0u;

    printf("-- further names --\n");

    // each heading that gives the three names, then each that does not
    for (size_t at = 0u; at < 9u; ++at)
    {
        const bool agrees = (at < 5u);

        snprintf(text,
                 sizeof(text),
                 "%s%s%s%s\n",
                 "/*\nTABLE OF CONTENTS\n=================\n"
                 "1.  CONSTANTS\n    ---------\n    1.  Limits\n"
                 "         1.  D_A\n             D_B\n             D_C\n"
                 "*/\n",
                 D_TESTS_TOC_RULE_SECTION "// 1.  CONSTANTS\n"
                 D_TESTS_TOC_RULE_SECTION "// 1.1    Limits\n"
                 D_TESTS_TOC_RULE_SUBSECTION "// 1.1.1\n",
                 "// ",
                 (agrees) ? agreed[at] : other[at - 5u]);
        d_tests_toc_check((agrees) ? "a heading that gives them all agrees"
                                   : "a heading that gives others does not",
                          ( (d_tests_toc_run(text,
                                             true,
                                             D_TOC_NAME,
                                             &out,
                                             &mended) ==
                             ((agrees) ? 0u : 1u)) &&
                            (out == NULL) ));
        free(out);
        out = NULL;
    }

    // a line that is no further name
    for (size_t at = 0u; at < (sizeof(unread) / sizeof(unread[0])); ++at)
    {
        snprintf(text,
                 sizeof(text),
                 "%s%s%s",
                 "/*\nTABLE OF CONTENTS\n=================\n"
                 "1.  CONSTANTS\n    ---------\n",
                 unread[at],
                 "*/\n" D_TESTS_TOC_BODY);
        d_tests_toc_check("a line in another column, or of words, is unread",
                          (d_tests_toc_run(text,
                                           false,
                                           D_TOC_UNREAD,
                                           &out,
                                           &mended) == 1u));
        free(out);
        out = NULL;
    }

    (void)d_tests_toc_run("/*\nTABLE OF CONTENTS\n=================\n"
                          "1.  CONSTANTS\n    ---------\n"
                          "    1.  Limits\n"
                          "        1. D_A\n"
                          "           D_AA\n"
                          "        2. D_B\n"
                          "*/\n"
                          D_TESTS_TOC_BODY,
                          true,
                          D_TOC_LAYOUT,
                          &out,
                          &mended);
    d_tests_toc_check("a table laid out again keeps them, in their column",
                      ( (out != NULL)   &&
                        (mended == 1u)  &&
                        (strstr(out,
                                "         1.  D_A\n"
                                "             D_AA\n"
                                "         2.  D_B\n*/\n") != NULL) ));
    free(out);

    return;
}

/*
d_tests_toc_arguments
  The arguments, and the kinds' names.
  Tests the following:
  - a NULL text, output or list is refused
  - a text with no heading and no table has no finding
  - each kind has its word, and a value out of range reads `?`
  - a list freed is left empty, and a NULL list is safe
*/
static
void
d_tests_toc_arguments(void)
{
    struct dj_toc_findings findings = {0};
    char*                  out      = NULL;
    size_t                 length   = 0u;

    printf("-- arguments --\n");
    d_tests_toc_check("a NULL text is refused",
                      (!d_toc_text(NULL,
                                   0u,
                                   false,
                                   &out,
                                   &length,
                                   &findings)));
    d_tests_toc_check("a NULL output is refused",
                      (!d_toc_text("",
                                   0u,
                                   false,
                                   NULL,
                                   &length,
                                   &findings)));
    d_tests_toc_check("a NULL list is refused",
                      (!d_toc_text("",
                                   0u,
                                   false,
                                   &out,
                                   &length,
                                   NULL)));
    d_tests_toc_check("no heading and no table: no finding",
                      ( (d_toc_text("int x;\n",
                                    7u,
                                    true,
                                    &out,
                                    &length,
                                    &findings))  &&
                        (findings.count == 0u)   &&
                        (out == NULL) ));
    d_tests_toc_check("each kind has its word",
                      ( (strcmp(d_toc_kind_name(D_TOC_NO_TABLE),
                                "no-table") == 0)   &&
                        (strcmp(d_toc_kind_name(D_TOC_NUMBERING),
                                "numbering") == 0)  &&
                        (strcmp(d_toc_kind_name(D_TOC_KIND_COUNT),
                                "?") == 0) ));
    findings.count = 3u;
    d_toc_findings_free(&findings);
    d_tests_toc_check("a list freed is left empty",
                      ( (findings.items == NULL) &&
                        (findings.count == 0u) ));
    d_toc_findings_free(NULL);
    d_tests_toc_check("a NULL list is safe to free",
                      true);

    return;
}

/*
main
  Runs every group, then the tally CTest reads.
*/
int
main(void)
{
    d_tests_toc_agrees();
    d_tests_toc_mended();
    d_tests_toc_said();
    d_tests_toc_further();
    d_tests_toc_arguments();
    printf("%d checks, %d failed\n",
           dj_internal_checks,
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}
