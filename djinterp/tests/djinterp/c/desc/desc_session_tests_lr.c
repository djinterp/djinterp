/*******************************************************************************
* djinterp [desc]                                        desc_session_tests_lr.c
*
*   desc's frontend to parsegen tested (desc_lr.h, the parser plan's steps 3
* and 4): a small grammar's conflict found, named by its construction and the
* shift, with a sentence; declared by an expect line, as a piece is by its
* name however it is written; a stale word, a name and a word that are
* nothing, and a construction no reading can use, each found; and English's
* core grammar, every conflict of it declared, as IELR(1) and LALR(1)
* tables; and a like line, a construction declared as one of core's is
* (DS143 A); and a host's check of this header's structs (DS157 A).
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_lr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // malloc, free
#include <string.h>  // strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // English
#include "../../../../inc/djinterp/c/desc/desc_lr.h"  // the frontend


//==============================================================================
// 1.  A SMALL GRAMMAR
//==============================================================================

// "push 5 on 6" reads two ways: 5 on 6 pushed, or 5 pushed on 6; and "drop
// very good" two more, very left out or said. Z has no construction, so
// t.pop can never be read
static const char* const dj_internal_tests_desc_lr_grammar[] =
{
    "S t.a    : push {N}       => (statement (a $1))",
    "S t.b    : push {N} {P}   => (statement (b $1 $2))",
    "S t.pop  : pop {Z}        => (statement (pop $1))",
    "S t.drop : drop [very] {A} => (statement (drop $1))",
    "N n.one  : {number}       => $1",
    "N n.of   : {number} {P}   => (of $1 $2)",
    "P p.on   : on {number}    => (on $1)",
    "A a.very : very good      => (good very)",
    "A a.good : good           => (good)",
    NULL
};

/**
 * @brief A session of English with the small grammar for its core and the
 *        expect lines given, built.
 *
 * @param[in]  _language  the language.
 * @param[in]  _expect    the expect lines; NULL for none.
 * @param[out] _session   the session, which the caller frees; NULL when it
 *                        could not be made.
 * @return the build; NULL when the expect lines could not be read or it could
 *         not be built.
 */
static struct dj_desc_lr*
d_internal_tests_desc_lr_build(
    const struct dj_desc_language* _language,
    const char*                    _expect,
    struct dj_desc**               _session
)
{
    struct dj_desc_lr*   lr = NULL;

    *_session = d_desc_new(_language);

    // no session, or expect lines refused
    if ( (*_session == NULL) ||
         ( (_expect != NULL) &&
           (d_desc_grammar(*_session,
                           _expect,
                           strlen(_expect),
                           NULL,
                           0u)
            != 0) ) )
    {
        return NULL;
    }

    (void)d_desc_lr_build(*_session,
                          D_DESC_LR_IELR,
                          &lr);

    return lr;
}

/**
 * @brief A build's first finding of a kind.
 *
 * @param[in] _lr    the build; may be NULL.
 * @param[in] _kind  the kind, D_DESC_LR_*.
 * @return the finding; NULL when it has none of that kind.
 */
static const struct dj_desc_lr_finding*
d_internal_tests_desc_lr_find(
    const struct dj_desc_lr* _lr,
    unsigned                 _kind
)
{
    const struct dj_desc_lr_finding*   f = NULL;
    size_t                             n = d_desc_lr_findings(_lr,
                                                              &f);

    // each finding, for one of the kind
    for (size_t i = 0; i < n; ++i)
    {
        // found
        if (f[i].kind == _kind)
        {
            return &f[i];
        }
    }

    return NULL;
}

/**
 * @brief A finding's text, or "".
 *
 * @param[in] _text  the text; may be NULL.
 * @return _text; "" for NULL.
 */
static const char*
d_internal_tests_desc_lr_text(
    const char* _text
)
{
    return (_text != NULL) ? _text : "";
}

/*
d_tests_desc_lr_undeclared
  A conflict no expect line declares.
  Tests the following:
  - a conflict no line declares is found, by what made it and its words, with a
    sentence
  - the report gives the line that would declare it
  - a construction a reading cannot use is found, and makes no production
*/
static void
d_tests_desc_lr_undeclared(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    struct dj_desc* session = NULL;

    struct dj_desc_lr* lr = d_internal_tests_desc_lr_build(_language,
                                                           NULL,
                                                           &session);

    (void)d_test_suite_test(_suite,
                            "a conflict no line declares is found, "
                            "by what made it and its words, with a "
                            "sentence");

    const struct dj_desc_lr_finding* f =
        d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_UNDECLARED);
    D_TEST_CHECK(_suite,
                 ( (lr != NULL) &&
                   (f != NULL) ));
    D_TEST_CHECK_TEXT(_suite,
                      "first",
                      d_test_text_cstr((f != NULL) ? f->first : ""),
                      d_test_text_cstr("[very]"));
    D_TEST_CHECK_TEXT(_suite,
                      "second",
                      d_test_text_cstr((f != NULL) ? f->second : ""),
                      d_test_text_cstr("shift"));
    D_TEST_CHECK_TEXT(_suite,
                      "words",
                      d_test_text_cstr((f != NULL) ? f->words : ""),
                      d_test_text_cstr("very"));
    D_TEST_CHECK(_suite,
                 ( (f != NULL) &&
                   ((f + 1)->kind ==
                    D_DESC_LR_UNDECLARED) ));
    D_TEST_CHECK_TEXT(_suite,
                      "the other",
                      d_test_text_cstr((f != NULL) ? (f + 1)->first : ""),
                      d_test_text_cstr("n.one"));
    D_TEST_CHECK_TEXT(_suite,
                      "its words",
                      d_test_text_cstr((f != NULL) ? (f + 1)->words : ""),
                      d_test_text_cstr("on"));
    D_TEST_CHECK(_suite,
                 ( (f != NULL) &&
                   (strstr(d_internal_tests_desc_lr_text((f + 1)->example),
                           "ambiguous: push 5 ") != NULL) ));
    D_TEST_CHECK(_suite,
                 d_desc_lr_failing(lr) == 3u);

    (void)d_test_suite_test(_suite,
                            "the report gives the line that would "
                            "declare it");

    const size_t need = d_desc_lr_report(lr,
                                         NULL,
                                         0u,
                                         0,
                                         NULL,
                                         0u);
    char* report = (char*)malloc(need + 1u);
    D_TEST_CHECK(_suite,
                 report != NULL);

    // the report, where there is memory
    if (report != NULL)
    {
        D_TEST_CHECK(_suite,
                     d_desc_lr_report(lr,
                                      NULL,
                                      0u,
                                      0,
                                      report,
                                      need + 1u) == need);
        D_TEST_CHECK(_suite,
                     strstr(report,
                            "expect n.one shift on on "
                            "# why") != NULL);
        D_TEST_CHECK(_suite,
                     strstr(report,
                            "t.pop: no reading can use it")
                     != NULL);
        free(report);
    }

    (void)d_test_suite_test(_suite,
                            "a construction a reading cannot use is "
                            "found, and makes no production");

    f = d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_UNREAD);
    D_TEST_CHECK_TEXT(_suite,
                      "unread",
                      d_test_text_cstr((f != NULL) ? f->first : ""),
                      d_test_text_cstr("t.pop"));
    d_desc_lr_free(lr);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_lr_declared
  A conflict an expect line declares.
  Tests the following:
  - an expect line declares a conflict, a piece by its name however it is
    written
  - a production says what made it
*/
static void
d_tests_desc_lr_declared(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    static const char* const expect =
        "expect n.one shift on on # 5 on 6, or 5 then on 6\n"
        "expect [ very ] shift on very # very said, or left out\n";
    struct dj_desc*                    session = NULL;
    struct dj_desc_lr_counts           counts = { 0 };

    struct dj_desc_lr* lr = d_internal_tests_desc_lr_build(_language,
                                                           expect,
                                                           &session);

    (void)d_test_suite_test(_suite,
                            "an expect line declares a conflict, a "
                            "piece by its name however it is written");

    D_TEST_CHECK(_suite,
                 lr != NULL);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_lr_find(lr,
                                               D_DESC_LR_UNDECLARED) ==
                 NULL);
    const struct dj_desc_lr_finding* f =
        d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_DECLARED);
    D_TEST_CHECK_TEXT(_suite,
                      "declared",
                      d_test_text_cstr((f != NULL) ? f->first : ""),
                      d_test_text_cstr("[very]"));
    D_TEST_CHECK(_suite,
                 ( (f != NULL) &&
                   (f->example == NULL) ));
    D_TEST_CHECK(_suite,
                 d_desc_lr_failing(lr) == 1u);
    d_desc_lr_counts(lr,
                     &counts);
    D_TEST_CHECK(_suite,
                 ( (counts.constructions == 8u)  &&
                   (counts.pieces == 1u)         &&
                   (counts.undeclared == 0u)     &&
                   (counts.conflicts >= 2u) ));

    (void)d_test_suite_test(_suite,
                            "a production says what made it");

    D_TEST_CHECK(_suite,
                 ( (d_desc_lr_tables(lr) != NULL)  &&
                   (strcmp(d_desc_lr_label(lr,
                                           0u),
                           "") == 0)               &&
                   (strcmp(d_desc_lr_label(lr,
                                           100000u),
                           "") == 0) ));
    D_TEST_CHECK(_suite,
                 d_desc_lr_bnf(lr,
                               NULL,
                               0u) > 0u);
    d_desc_lr_free(lr);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_lr_lines
  What a grammar's lines name that is not there.
  Tests the following:
  - a line's word with no conflict left on it is found, with its text and line
  - a word that is no terminal, and a name that is nothing, are found; a piece
    by its one name
*/
static void
d_tests_desc_lr_lines(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    static const char* const expect =
        "expect n.one shift on on push 7 # push answers none; 7 is no word\n"
        "expect [very] shift on very # very said, or left out\n"
        "expect n.zz shift on on # no such construction\n"
        "expect {many PRE.pl} shift on on # no such piece\n";
    struct dj_desc*                    session = NULL;

    struct dj_desc_lr* lr = d_internal_tests_desc_lr_build(_language,
                                                           expect,
                                                           &session);

    (void)d_test_suite_test(_suite,
                            "a line's word with no conflict left on "
                            "it is found, with its text and line");

    const struct dj_desc_lr_finding* f =
        d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_STALE);
    D_TEST_CHECK_TEXT(_suite,
                      "stale",
                      d_test_text_cstr((f != NULL) ? f->words : ""),
                      d_test_text_cstr("push"));
    D_TEST_CHECK(_suite,
                 ( (f != NULL)      &&
                   (f->text == 1u)  &&
                   (f->line == 1u) ));

    (void)d_test_suite_test(_suite,
                            "a word that is no terminal, and a name "
                            "that is nothing, are found; a piece by its "
                            "one name");

    f = d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_NO_TERMINAL);
    D_TEST_CHECK_TEXT(_suite,
                      "no terminal",
                      d_test_text_cstr((f != NULL) ? f->words : ""),
                      d_test_text_cstr("7"));
    f = d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_NO_NAME);
    D_TEST_CHECK_TEXT(_suite,
                      "no name",
                      d_test_text_cstr((f != NULL) ? f->first : ""),
                      d_test_text_cstr("n.zz"));
    D_TEST_CHECK(_suite,
                 ( (f != NULL) &&
                   (f->line == 3u) ));
    D_TEST_CHECK_TEXT(_suite,
                      "a piece's one name",
                      d_test_text_cstr((f != NULL) ? (f + 1)->first : ""),
                      d_test_text_cstr("{many PRE}"));
    D_TEST_CHECK(_suite,
                 d_desc_lr_failing(lr) == 5u);
    d_desc_lr_free(lr);
    d_desc_free(session);

    return;
}


//==============================================================================
// 2.  ENGLISH'S CORE GRAMMAR
//==============================================================================

/*
d_tests_desc_lr_core
  English's core grammar's tables, every conflict declared (DS3 A).
  Tests the following:
  - English's core grammar: every conflict of its IELR(1) tables declared (DS3
    A)
  - and of its LALR(1) tables
  - a build asked for what there is not is refused
*/
static void
d_tests_desc_lr_core(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_lr_finding*   f = NULL;
    struct dj_desc*                    session = d_desc_new(&dj_desc_en);
    struct dj_desc_lr*                 lr = NULL;
    size_t                             declared = 0;

    (void)d_test_suite_test(_suite,
                            "English's core grammar: every conflict "
                            "of its IELR(1) tables declared (DS3 A)");

    D_TEST_CHECK(_suite,
                 d_desc_lr_build(session,
                                 D_DESC_LR_IELR,
                                 &lr) ==
                 D_DESC_OK);
    const size_t n = d_desc_lr_findings(lr,
                                        &f);

    // each finding: the declared counted
    for (size_t i = 0; i < n; ++i)
    {
        declared += (f[i].kind == D_DESC_LR_DECLARED) ? 1u : 0u;
    }

    // 29 groups, 12 more where a phrase may go with a relative clause's verb
    // with frames (L32 B), 2 where "the" is a superlative's (DS62 A), 14 where
    // a thing said as another's ends or goes on (DS91 A, DS217 A), and 12 of
    // DS97 A's shapes: a receiver said first, 4 where a thing named by its
    // value or a noun before a noun ends or goes on, and 7 where a question's
    // word left in place ends; and 6 of the French line's shapes (DS105 C):
    // "please" said last, "any" asked alone, a plural named by its values
    // and a particle before its object; and 10 where a phrase may go with
    // the verb of a clause about a thing said with no "that", with -ing or
    // done to it (DS113 A); and 16 where "both" or "either", a second "and",
    // "as well" or a count with a bound may begin (DS114 A); and 1 where a
    // command's range or its times begin (DS118 A); and 2 where a phrase may
    // go with the verb of a clause about what is not done to a thing (DS152
    // A); and 1 where a clause after its verb may begin with an adverb
    // (DS165 A); and 3 where "whose" asks of a thing, as "what" does, or a
    // question's complement or subject goes on as a list (DS210 A); and 3
    // more where few, most, none of or not every begins a thing (DS213 A);
    // and 104 of a clause about a thing with a not, a modal, the perfect or
    // one's own doer, and of what is left out; 14 where a bound, one of them,
    // not all or only begins a thing; and 6 where two clauses or complements
    // are joined; 3 where a clause or a question is told; and 3 where now is
    // said otherwise, a question follows a command or a thing is summed
    // (DS217 A)
    D_TEST_CHECK(_suite,
                 ( (d_desc_lr_failing(lr) == 0u) &&
                   (declared == 241u) ));
    d_desc_lr_free(lr);
    lr = NULL;

    (void)d_test_suite_test(_suite,
                            "and of its LALR(1) tables");

    D_TEST_CHECK(_suite,
                 ( (d_desc_lr_build(session,
                                    D_DESC_LR_LALR,
                                    &lr) ==
                    D_DESC_OK) &&
                   (d_desc_lr_failing(lr) == 0u) ));
    d_desc_lr_free(lr);

    (void)d_test_suite_test(_suite,
                            "a build asked for what there is not is "
                            "refused");

    D_TEST_CHECK(_suite,
                 d_desc_lr_build(session,
                                 0x80u,
                                 &lr) ==
                 D_DESC_BAD_ARGUMENT);
    D_TEST_CHECK(_suite,
                 ( (lr == NULL)                     &&
                   (d_desc_lr_failing(NULL) == 0u)  &&
                   (d_desc_lr_tables(NULL) == NULL) ));
    d_desc_free(session);

    return;
}

/*
d_tests_desc_lr_like
  An expect line "expect NAME like CORE" over English's core (DS143 A).
  Tests the following:
  - a construction that ends as np does: each of its conflicts declared by
    np's lines, the line it took each from said, and a line of its own
    answering first
  - a like line that declares nothing is stale, and one whose CORE is
    nothing is found
*/
static void
d_tests_desc_lr_like(
    struct dj_test_suite* _suite
)
{
    static const char* const like =
        "NP np.blick read : {DET} blick {noun.new.sg} {many POSTS} => (np $2 "
        "$1 (blick) $3...)\n"
        "expect np.blick shift on that # its own\n"
        "expect np.blick like np # the rest, as np's\n";
    static const char* const wanting =
        "NP np.blick read : {DET} blick {noun.new.sg} {many POSTS} => (np $2 "
        "$1 (blick) $3...)\n"
        "expect np.blick like np # as np's\n"
        "expect np.blick like np.value # np.value's lines name none\n"
        "expect np.blick like np.nothing # nothing is called that\n";
    const struct dj_desc_lr_finding*   f = NULL;
    struct dj_desc*                    session = NULL;
    size_t                             liked = 0u;
    size_t                             own = 0u;

    struct dj_desc_lr* lr = d_internal_tests_desc_lr_build(&dj_desc_en,
                                                           like,
                                                           &session);
    const size_t       n  = d_desc_lr_findings(lr,
                                               &f);

    // each finding: the declared, by a like line or by a line of its own
    for (size_t i = 0; i < n; ++i)
    {
        // np.blick's, declared
        if ( (f[i].kind == D_DESC_LR_DECLARED) &&
             (strcmp(d_internal_tests_desc_lr_text(f[i].first),
                     "np.blick") == 0) )
        {
            liked += ( (f[i].like != NULL)   &&
                       (strcmp(f[i].like,
                               "np") == 0)   &&
                       (f[i].line == 3u)     &&
                       (f[i].by_text == 0u)  &&
                       (f[i].by_line != 0u) ) ? 1u : 0u;
            own   += ( (f[i].like == NULL) &&
                       (strcmp(d_internal_tests_desc_lr_text(f[i].words),
                               "that") == 0) ) ? 1u : 0u;
        }
    }

    (void)d_test_suite_test(_suite,
                            "a construction that ends as np does, "
                            "declared by np's lines, its own line first "
                            "(DS143 A)");
    D_TEST_CHECK(_suite,
                 ( (lr != NULL)                   &&
                   (d_desc_lr_failing(lr) == 0u)  &&
                   (liked == 4u)                  &&
                   (own == 1u) ));
    d_desc_lr_free(lr);
    d_desc_free(session);
    lr = d_internal_tests_desc_lr_build(&dj_desc_en,
                                        wanting,
                                        &session);

    (void)d_test_suite_test(_suite,
                            "a like line that declares nothing is stale; "
                            "one whose CORE is nothing is found");
    const struct dj_desc_lr_finding* stale =
        d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_STALE);
    const struct dj_desc_lr_finding* none =
        d_internal_tests_desc_lr_find(lr,
                                      D_DESC_LR_NO_NAME);
    D_TEST_CHECK(_suite,
                 ( (d_desc_lr_failing(lr) == 2u)        &&
                   (d_internal_tests_desc_lr_find(
                        lr,
                        D_DESC_LR_UNDECLARED) == NULL)  &&
                   (stale != NULL)                      &&
                   (stale->line == 3u)                  &&
                   (strcmp(d_internal_tests_desc_lr_text(stale->like),
                           "np.value") == 0)            &&
                   (none != NULL)                       &&
                   (none->line == 4u)                   &&
                   (strcmp(d_internal_tests_desc_lr_text(none->first),
                           "np.nothing") == 0) ));
    d_desc_lr_free(lr);
    d_desc_free(session);

    return;
}

// D_INTERNAL_TESTS_DESC_LR_SIZE
//   macro: a struct's size as D_DESC_SIZE_OF gives it, dj_desc_lr_finding's
// one more, as a host built with other headers would have it.
#define D_INTERNAL_TESTS_DESC_LR_SIZE(_name)                                   \
    (sizeof(struct _name) + (strcmp(#_name,                                    \
                                    "dj_desc_lr_finding") == 0)),

/*
d_tests_desc_lr_sizes
  A host's sizes of desc_lr.h's structs compared with the library's (DS157 A).
  Tests the following:
  - the same: 0, and nothing said
  - a finding of another size: 1, named
  - a list too short: -1, said
*/
static void
d_tests_desc_lr_sizes(
    struct dj_test_suite* _suite
)
{
    char why[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a host's sizes of desc_lr.h's structs compared "
                            "with the library's (DS157 A)");
    D_TEST_CHECK(_suite,
                 ( (D_DESC_LR_CHECK() == 0)                 &&
                   (D_DESC_LR_CHECK_WHY(why,
                                        sizeof(why)) == 0)  &&
                   (why[0] == '\0')                         &&
                   (d_desc_lr_check_sizes(
                        why,
                        sizeof(why),
                        D_DESC_LR_STRUCTS(D_INTERNAL_TESTS_DESC_LR_SIZE)
                        (size_t)0) == 1)                    &&
                   (strstr(why,
                           "dj_desc_lr_finding") != NULL)   &&
                   (d_desc_lr_check_sizes(
                        why,
                        sizeof(why),
                        sizeof(struct dj_desc_lr_finding),
                        (size_t)0) == -1)                   &&
                   (strstr(why,
                           "fewer") != NULL) ));

    return;
}

/*
d_tests_desc_lr
  The LR tables' section of the suite.
  Tests the following:
  - d_tests_desc_lr_undeclared
  - d_tests_desc_lr_declared
  - d_tests_desc_lr_lines
  - d_tests_desc_lr_core
  - d_tests_desc_lr_like
  - d_tests_desc_lr_sizes
*/
void
d_tests_desc_lr(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_language   small = dj_desc_en;

    small.grammar = dj_internal_tests_desc_lr_grammar;
    d_tests_desc_lr_undeclared(_suite,
                               &small);
    d_tests_desc_lr_declared(_suite,
                             &small);
    d_tests_desc_lr_lines(_suite,
                          &small);
    d_tests_desc_lr_core(_suite);
    d_tests_desc_lr_like(_suite);
    d_tests_desc_lr_sizes(_suite);

    return;
}
