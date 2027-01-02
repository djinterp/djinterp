/*******************************************************************************
* djinterp [desc]                                       desc_session_tests_dss.c
*
*   A style sheet told in sentences (dss_desc.h; DS100 A), tested with a few of
* the C sheet's words: each sentence the rule it makes, its selectors and its
* one sentence; a rule of several things, and one told in several ways; what is
* no rule of a sheet, and why; a rule told with its repair, and a way that does
* not reach; a sheet's text, its rules counted, its lines between them and how
* they are reported; words that do not read; and a language the sheet has no
* words in.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_dss.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_en.h"             // English
#include "../../../../inc/djinterp/c/desc/desc_fr.h"             // French
#include "../../../../inc/djinterp/c/desc/desc_session.h"        // sessions
#include "../../../../inc/djinterp/tools/dawk/dss_desc.h"        // the sheet


//==============================================================================
// 1.  A SHEET'S WORDS
//==============================================================================

static const char dj_internal_tests_desc_words[] =
    "# what a few of the C sheet's words are in the tree\n"
    "kind function    : file fn-def\n"
    "kind macro       : file directive > identifier[macro]\n"
    "kind header      : file[path$=\".h\"]\n"
    "kind declaration : file fn-decl\n"
    "kind if          : file statement[kind=if]\n"
    "kind brace       : file group\n"
    "kind brace       : file block\n"
    "\n"
    "fact ours of macro : :not([guarded])\n"
    "fact ours :\n"
    "fact starts of function : > identifier | [text^=$2]\n"
    "fact starts : [text^=$2]\n"
    "fact lines : [lines$2]\n"
    "fact void : [returns=void]\n"
    "fact static : [static]\n"
    "fact main : > identifier | [text=main]\n"
    "fact alias : [alias]\n"
    "fact braced of if fails : > statement |\n"
    "fact sections : :has(> comment[section])\n"
    "fact documented fails : [undocumented]\n"
    "fact blank-after fails : + * | :not([blank])\n"
    "fact blank-after fails unrepaired : + comment + * | :not([blank])\n"
    "\tfact chained : [chained]\r\n"
    "fact chained : [linked]\n"
    "fact opens-block : [level]\n";

// dj_tests_desc_sheet
//   struct: a sheet with those words, in a session of its own.
struct dj_tests_desc_sheet
{
    struct dj_desc*      session;
    struct dj_dss_words* words;
    struct dj_dss_desc*  sheet;
    char                 why[512];
};

/**
 * @brief Makes a sheet with those words, in English.
 *
 * @param[out] _s  the sheet.
 * @return 1 when there is one, else 0.
 */
static int
d_internal_tests_desc_sheet_open(
    struct dj_tests_desc_sheet* _s
)
{
    _s->why[0]  = '\0';
    _s->session = d_desc_new(&dj_desc_en);
    _s->words   = d_dss_words_new(dj_internal_tests_desc_words,
                                  strlen(dj_internal_tests_desc_words),
                                  _s->why,
                                  sizeof(_s->why));
    _s->sheet   = d_dss_desc_new(_s->session,
                                 _s->words);

    return (_s->sheet != NULL) ? 1 : 0;
}

/**
 * @brief Frees a sheet, its words and its session.
 *
 * @param[in,out] _s  the sheet.
 */
static void
d_internal_tests_desc_sheet_close(
    struct dj_tests_desc_sheet* _s
)
{
    d_dss_desc_free(_s->sheet);
    d_dss_words_free(_s->words);
    d_desc_free(_s->session);

    return;
}


//==============================================================================
// 2.  RULES
//==============================================================================

// dj_tests_desc_ruled
//   struct: a sentence told, its rule's one sentence, the selectors each match
// of which breaks it, and what is said of a match: NULL for the sentence.
struct dj_tests_desc_ruled
{
    const char* said;
    const char* meant;
    const char* selectors;
    const char* violation;
};

static const struct dj_tests_desc_ruled dj_internal_tests_desc_ruleds[] =
{
    // what must be so, of texts, of a node by it, and of how many
    { "every macro that djinterp defines must start with \"D_\" or \"NS_\" "
      "unless it is an alias",
      "Each macro that djinterp defines must start with \"D_\" or \"NS_\" "
      "unless it is an alias.",
      "file directive > identifier[macro]:not([guarded]):not([alias])"
      ":not([text^=\"D_\"], [text^=\"NS_\"])",
      "Each macro that djinterp defines must start with \\\"D_\\\" or "
      "\\\"NS_\\\"." },
    { "all functions that djinterp defines have to start with \"d_\"",
      "Each function that djinterp defines must start with \"d_\".",
      "file fn-def > identifier:not([text^=\"d_\"])",
      "Each function that djinterp defines must start with \\\"d_\\\"." },
    { "a function must have at least 2 lines",
      "Each function must have at least 2 lines.",
      "file fn-def:not([lines>=2])", NULL },
    // what may not be
    { "no void function may have more than 60 lines",
      "No void function may have more than 60 lines.",
      "file fn-def[returns=void][lines>60]", NULL },
    { "functions that are void cannot have more than 60 lines",
      "No void function may have more than 60 lines.",
      "file fn-def[returns=void][lines>60]", NULL },
    // told by where it is not so
    { "an if-statement must have braces",
      "Each if-statement must have braces.",
      "file statement[kind=if] > statement", NULL },
    { "every header must have sections",
      "Each header must have sections.",
      "file[path$=\".h\"]:not(:has(> comment[section]))", NULL },
    // a kind, or a fact, that is told in two ways
    { "every brace must open a block",
      "Each brace must open a block.",
      "file group:not([level]),\nfile block:not([level])", NULL },
    { "no if-statement may be in a chain",
      "No if-statement may be in a chain.",
      "file statement[kind=if][chained],\nfile statement[kind=if][linked]",
      NULL },
    { "every if-statement must be in a chain",
      "Each if-statement must be in a chain.",
      "file statement[kind=if]:not([chained]):not([linked])", NULL },
    { "an empty line must come after every declaration",
      "An empty line must come after each declaration.",
      "file fn-decl + *:not([blank]),\n"
      "file fn-decl + comment + *:not([blank])", NULL },
    // under a condition of it, which "it" is
    { "every function must start with \"d_\" unless it is main",
      "Each function must start with \"d_\" unless it is main.",
      "file fn-def:not(:has(> identifier[text=main])) > "
      "identifier:not([text^=\"d_\"])",
      "Each function must start with \\\"d_\\\"." },
    { "if a function is static, it must be void",
      "When a function is static, it must be void.",
      "file fn-def[static]:not([returns=void])",
      "Each function must be void." },
    { "every declaration must have a comment that names it unless an empty "
      "line comes after it",
      "Each declaration must have a comment that names it unless an empty "
      "line comes after it.",
      "file fn-decl:is(:has(+ *:not([blank])), "
      ":has(+ comment + *:not([blank])))[undocumented]",
      "Each declaration must have a comment that names it." },
    { "a declaration must have a comment that names it when an empty line "
      "comes after it",
      "When an empty line comes after it, each declaration must have a comment "
      "that names it.",
      "file fn-decl:not(:has(+ *:not([blank]))):not(:has(+ comment + "
      "*:not([blank])))[undocumented]",
      "Each declaration must have a comment that names it." },
    // of several things
    { "every function must be void or static",
      "Each function must be void or static.",
      "file fn-def:not([returns=void]):not([static])", NULL },
    { "every function must be void and static",
      "Each function must be void and static.",
      "file fn-def:is(:not([returns=void]), :not([static]))", NULL },
    { "no function may be void or static",
      "No function may be void or static.",
      "file fn-def:is([returns=void], [static])", NULL },
    { "no function may be void and static",
      "No function may be void and static.",
      "file fn-def[returns=void][static]", NULL }
};

// dj_internal_tests_desc_mended
//   constant: the sheet of two rules with a repair, one of them told in a way
// it does not reach, and one without.
static const char dj_internal_tests_desc_mended[] =
    "#  An empty line must come after each declaration.\n"
    "file fn-decl + *:not([blank]) {\n"
    "    violation: \"An empty line must come after each declaration.\";\n"
    "    severity:  warn;\n"
    "    repair:    blank-before 1;\n"
    "}\n"
    "file fn-decl + comment + *:not([blank]) {\n"
    "    violation: \"An empty line must come after each declaration.\";\n"
    "    severity:  warn;\n"
    "}\n"
    "#  Each if-statement must have braces.\n"
    "file statement[kind=if] > statement {\n"
    "    violation: \"Each if-statement must have braces.\";\n"
    "    severity:  warn;\n"
    "    repair:    blank-before 1;\n"
    "}\n"
    "#  No function may be void.\n"
    "file fn-def[returns=void] {\n"
    "    violation: \"No function may be void.\";\n"
    "    severity:  warn;\n"
    "}\n";

/*
d_tests_desc_dss_repairs
  A rule told with its repair.
  Tests the following:
  - a rule's repair, and a way it does not reach apart
  - a repair too long to keep
*/
static void
d_tests_desc_dss_repairs(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_desc_sheet s = { 0 };
    char                       longer[200] = { 0 };

    memset(longer,
           'x',
           sizeof(longer) - 1u);
    (void)d_test_suite_test(_suite,
                            "a rule's repair, and a way it does not reach "
                            "apart (DS219 A)");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_sheet_open(&s));

    // two with a repair, and one after it is taken away
    if (s.sheet != NULL)
    {
        D_TEST_CHECK(_suite,
                     d_dss_desc_repair(s.sheet,
                                       "blank-before 1") == D_DESC_OK);
        D_TEST_CHECK(_suite,
                     d_dss_desc_tell(s.sheet,
                                     "an empty line must come after every "
                                     "declaration",
                                     NULL,
                                     0u) == D_DESC_OK);
        D_TEST_CHECK(_suite,
                     d_dss_desc_tell(s.sheet,
                                     "an if-statement must have braces",
                                     NULL,
                                     0u) == D_DESC_OK);
        D_TEST_CHECK(_suite,
                     d_dss_desc_repair(s.sheet,
                                       NULL) == D_DESC_OK);
        D_TEST_CHECK(_suite,
                     d_dss_desc_tell(s.sheet,
                                     "no function may be void",
                                     NULL,
                                     0u) == D_DESC_OK);
        D_TEST_CHECK_TEXT(_suite,
                          "the sheet",
                          d_test_text_cstr(d_dss_desc_text(s.sheet)),
                          d_test_text_cstr(dj_internal_tests_desc_mended));
    }

    (void)d_test_suite_test(_suite,
                            "a repair too long to keep");

    // refused, and none
    if (s.sheet != NULL)
    {
        const size_t had = strlen(d_dss_desc_text(s.sheet));

        D_TEST_CHECK(_suite,
                     d_dss_desc_repair(s.sheet,
                                       longer) == D_DESC_REFUSED);
        D_TEST_CHECK(_suite,
                     d_dss_desc_tell(s.sheet,
                                     "no function may be static",
                                     NULL,
                                     0u) == D_DESC_OK);
        D_TEST_CHECK(_suite,
                     strstr(d_dss_desc_text(s.sheet) + had,
                            "repair:") == NULL);
    }

    d_internal_tests_desc_sheet_close(&s);

    return;
}

/*
d_tests_desc_dss_rules
  A sheet told its rules in sentences.
  Tests the following:
  - each way to say a rule, its one sentence and its selectors
  - a sheet of several, counted, each reported as is said, lines between
*/
static void
d_tests_desc_dss_rules(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_desc_sheet s         = { 0 };
    char                       got[1024] = { 0 };

    (void)d_test_suite_test(_suite,
                            "each way to say a rule, its one sentence and its "
                            "selectors");
    D_TEST_CHECK_MSG(_suite,
                     "a sheet with a few words",
                     d_internal_tests_desc_sheet_open(&s),
                     s.why);

    // each rule, what the sheet has more by it
    for (size_t i = 0;
         ( (s.sheet != NULL) &&
           (i < sizeof(dj_internal_tests_desc_ruleds) /
                sizeof(dj_internal_tests_desc_ruleds[0])) );
         ++i)
    {
        const struct dj_tests_desc_ruled* row  =
            &dj_internal_tests_desc_ruleds[i];
        const size_t                      had  = strlen(
            d_dss_desc_text(s.sheet));
        const int                         told = d_dss_desc_tell(
            s.sheet,
            row->said,
            s.why,
            sizeof(s.why));

        (void)snprintf(got,
                       sizeof(got),
                       "#  %s\n%s {\n    violation: \"%s\";\n"
                       "    severity:  warn;\n}\n",
                       row->meant,
                       row->selectors,
                       (row->violation != NULL) ? row->violation : row->meant);
        D_TEST_CHECK_MSG(_suite,
                         row->said,
                         ( (told == D_DESC_OK) &&
                           (s.why[0] == '\0') ),
                         s.why);
        D_TEST_CHECK_TEXT(_suite,
                          row->said,
                          d_test_text_cstr(d_dss_desc_text(s.sheet) + had),
                          d_test_text_cstr(got));
    }

    D_TEST_CHECK(_suite,
                 d_dss_desc_count(s.sheet) ==
                     sizeof(dj_internal_tests_desc_ruleds) /
                     sizeof(dj_internal_tests_desc_ruleds[0]));
    d_internal_tests_desc_sheet_close(&s);

    (void)d_test_suite_test(_suite,
                            "a sheet of several, counted, each reported as is "
                            "said, lines between");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_sheet_open(&s));

    // a sheet with nothing in it, then a line, a rule and another
    if (s.sheet != NULL)
    {
        D_TEST_CHECK(_suite,
                     ( (d_dss_desc_count(s.sheet) == 0u) &&
                       (d_dss_desc_text(s.sheet)[0] == '\0') ));
        D_TEST_CHECK(_suite,
                     d_dss_desc_line(s.sheet,
                                     "@set source.tree true;") == D_DESC_OK);
        d_dss_desc_severity(s.sheet,
                            "advise");
        D_TEST_CHECK(_suite,
                     d_dss_desc_tell(s.sheet,
                                     "no function may be void",
                                     NULL,
                                     0u) == D_DESC_OK);
        d_dss_desc_severity(s.sheet,
                            NULL);
        D_TEST_CHECK(_suite,
                     d_dss_desc_tell(s.sheet,
                                     "no function may be static",
                                     NULL,
                                     0u) == D_DESC_OK);
        D_TEST_CHECK(_suite,
                     d_dss_desc_count(s.sheet) == 2u);
        D_TEST_CHECK_TEXT(_suite,
                          "the sheet",
                          d_test_text_cstr(d_dss_desc_text(s.sheet)),
                          d_test_text_cstr(
                              "@set source.tree true;\n"
                              "#  No function may be void.\n"
                              "file fn-def[returns=void] {\n"
                              "    violation: \"No function may be void.\";\n"
                              "    severity:  advise;\n"
                              "}\n"
                              "#  No function may be static.\n"
                              "file fn-def[static] {\n"
                              "    violation: \"No function may be static.\";\n"
                              "    severity:  warn;\n"
                              "}\n"));
    }

    d_internal_tests_desc_sheet_close(&s);

    return;
}


//==============================================================================
// 3.  WHAT IS NO RULE OF A SHEET
//==============================================================================

// dj_tests_desc_unruled
//   struct: a sentence that is no rule of the sheet, the status it has, and
// why.
struct dj_tests_desc_unruled
{
    const char* said;
    int         status;
    const char* why;
};

static const struct dj_tests_desc_unruled dj_internal_tests_desc_unruleds[] =
{
    // what may be breaks nothing
    { "a function may be void", D_DESC_REFUSED,
      "What may be is no rule of a sheet: say what must be, or may not." },
    // no rule at all
    { "is every function void?", D_DESC_REFUSED,
      "Say a rule of the sheet: no function may have more than 100 lines." },
    { "is the function a zorp?", D_DESC_REFUSED,
      "I don't know the word 'zorp'." },
    // what is told to be done is not a sheet's
    { "start a function", D_DESC_NOT_MINE, "Nothing here is for the sheet." },
    { "every function is void", D_DESC_REFUSED,
      "Say a rule of the sheet: no function may have more than 100 lines." },
    { "every function must be void, and it must be static", D_DESC_REFUSED,
      "Say a rule of the sheet: no function may have more than 100 lines." },
    // of words these are not among, and of another thing
    { "every typedef must be static", D_DESC_REFUSED,
      "The sheet's words do not say what 'typedef' is in the tree." },
    { "every function must be a test", D_DESC_REFUSED,
      "The sheet's words do not say what 'test' is in the tree." },
    { "every function must be void unless a macro is an alias", D_DESC_REFUSED,
      "A rule of the sheet is of one thing, and says nothing of 'macro' beside "
      "it." },
    // what no sentence of the sheet's says, and what is no sentence
    { "every zorp must be static", D_DESC_REFUSED,
      "I don't know the word 'zorp'." },
    { "every function must", D_DESC_NO_READING, NULL }
};

/*
d_tests_desc_dss_refused
  What a sheet refuses.
  Tests the following:
  - a sentence that is no rule of the sheet, and why
  - words that do not read, a language with none, and nothing given
*/
static void
d_tests_desc_dss_refused(
    struct dj_test_suite* _suite
)
{
    static const char* const bad[] =
    {
        "kind function\n", "kinds function : file fn-def\n",
        "fact void of : [returns=void]\n", "kind\n", NULL
    };
    struct dj_tests_desc_sheet s       = { 0 };
    struct dj_desc*            french  = d_desc_new(&dj_desc_fr);
    struct dj_desc*            british = d_desc_new(&dj_desc_en_gb);
    struct dj_dss_desc*        other   = NULL;

    (void)d_test_suite_test(_suite,
                            "a sentence that is no rule of the sheet, and why");
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_sheet_open(&s));

    // each sentence: refused, and the sheet as it was
    for (size_t i = 0;
         ( (s.sheet != NULL) &&
           (i < sizeof(dj_internal_tests_desc_unruleds) /
                sizeof(dj_internal_tests_desc_unruleds[0])) );
         ++i)
    {
        const struct dj_tests_desc_unruled* row =
            &dj_internal_tests_desc_unruleds[i];

        D_TEST_CHECK_MSG(_suite,
                         row->said,
                         ( (d_dss_desc_tell(s.sheet,
                                            row->said,
                                            s.why,
                                            sizeof(s.why)) == row->status)  &&
                           (d_dss_desc_count(s.sheet) == 0u)                &&
                           (d_dss_desc_text(s.sheet)[0] == '\0') ),
                         s.why);

        // what is not read says so in its own words
        if (row->why != NULL)
        {
            D_TEST_CHECK_TEXT(_suite,
                              row->said,
                              d_test_text_cstr(s.why),
                              d_test_text_cstr(row->why));
        }
    }

    (void)d_test_suite_test(_suite,
                            "words that do not read, a language with none, and "
                            "nothing given");

    // each line, the second after a comment
    for (size_t i = 0; bad[i] != NULL; ++i)
    {
        char text[128];

        (void)snprintf(text,
                       sizeof(text),
                       "# words\n%s",
                       bad[i]);
        D_TEST_CHECK_MSG(_suite,
                         bad[i],
                         ( (d_dss_words_new(text,
                                            strlen(text),
                                            s.why,
                                            sizeof(s.why)) == NULL) &&
                           (strstr(s.why,
                                   "line 2: ") == s.why) ),
                         s.why);
    }

    // its pack is in English, whichever; another sheet of a session shares it
    other = d_dss_desc_new(s.session,
                           s.words);
    D_TEST_CHECK(_suite,
                 ( (other != NULL)                       &&
                   (d_dss_desc_new(french,
                                   s.words) == NULL)     &&
                   (d_dss_desc_new(NULL,
                                   s.words) == NULL)     &&
                   (d_dss_desc_new(s.session,
                                   NULL) == NULL)        &&
                   (d_dss_desc_receiver(other) != NULL)  &&
                   (d_dss_desc_receiver(NULL) == NULL)   &&
                   (d_dss_desc_count(NULL) == 0u)        &&
                   (d_dss_desc_text(NULL)[0] == '\0') ));
    d_dss_desc_free(other);
    other = d_dss_desc_new(british,
                           s.words);
    D_TEST_CHECK(_suite,
                 ( (other != NULL) &&
                   (d_dss_desc_tell(other,
                                    "no function may be void",
                                    NULL,
                                    0u) == D_DESC_OK) ));
    d_dss_desc_free(other);
    d_dss_desc_free(NULL);
    d_dss_words_free(NULL);
    d_desc_free(french);
    d_desc_free(british);
    d_internal_tests_desc_sheet_close(&s);

    return;
}


//==============================================================================
// 4.  THE SECTION
//==============================================================================

/*
d_tests_desc_dss
  The section of a sheet told in sentences.
  Tests the following:
  - d_tests_desc_dss_rules
  - d_tests_desc_dss_refused
*/
void
d_tests_desc_dss(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "dss_desc");
    d_tests_desc_dss_rules(_suite);
    d_tests_desc_dss_repairs(_suite);
    d_tests_desc_dss_refused(_suite);

    return;
}
