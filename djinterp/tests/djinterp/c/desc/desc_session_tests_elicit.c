/*******************************************************************************
* djinterp [desc]                                    desc_session_tests_elicit.c
*
*   desc's word form tested (desc_elicit.h; the parser plan's step 8): its
* questions read and refused as desc_elicit.abnf says; a verb's frames, the
* fewest that let what was accepted, its phrases and their roles, refuses=,
* and its forms, typed, unlisted where the rules make them, or the flag
* double; a noun's plural and flags (mass, plural-only, invariant, a and an)
* and its sense where the lexicons have more than one; an adjective's and an
* adverb's questions; answers refused, and why; the check, which asks a
* question again where it is answered otherwise, and reads a noun's
* constructions, each where its word stands, whatever their cost (DS102 A,
* DS104 A); the line, the corpus lines and the review row; and a word in
* French, by French's questions: its forms, a noun's gender asked first and
* the words that agree with it, its sentences as French writes them, what it
* means, and its prepositions in its frames by what they mean (DS127 A).
* Each word is asked
* about by answers scripted by the questions' names, as a batch run over the
* review Sheet would give them.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_elicit.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strchr, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // the engine
#include "../../../../inc/djinterp/c/desc/desc_elicit.h"  // the word form
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // English
#include "../../../../inc/djinterp/c/desc/desc_fr.h"  // French
#include "../../../../inc/djinterp/c/container/stack/min_stack_desc.h"  // stack


//==============================================================================
// 1.  HELPERS
//==============================================================================

// D_TESTS_DESC_ELICIT_STEPS
//   constant: the most questions a scripted form is asked before the test
// gives up on it.
#define D_TESTS_DESC_ELICIT_STEPS 80

// dj_tests_desc_elicit_run
//   struct: what a scripted form came to: the questions asked, in order, a
// space after each; how many; how many answers it refused; whether a
// question had no answer scripted; and what d_desc_elicit_next gave last.
struct dj_tests_desc_elicit_run
{
    char   asked[2048];
    size_t count;
    size_t refused;
    int    unscripted;
    int    last;
};

/**
 * @brief The answer scripted for a question: the text after "NAME=" in the
 *        first of the script's lines whose name is the question's.
 *
 * @param[in]     _script  the script: "NAME=answer" lines, NULL-ended.
 * @param[in]     _q       the question.
 * @param[in,out] _run     what the form came to; marked unscripted when the
 *                         script has no answer.
 * @return the answer; for a question the script has none for, "no" (judge),
 *         "1", its first choice (one), or "none" (pick, or a type question).
 */
static const char*
d_internal_tests_desc_elicit_answer(
    const char* const*                    _script,
    const struct dj_desc_elicit_question* _q,
    struct dj_tests_desc_elicit_run*      _run
)
{
    const size_t n = strlen(_q->name);

    // each line of the script, for the question's answer
    for (size_t i = 0; _script[i] != NULL; ++i)
    {
        // the question named
        if ( (strncmp(_script[i],
                      _q->name,
                      n) == 0) &&
             (_script[i][n] == '=') )
        {
            return _script[i] + n + 1u;
        }
    }

    _run->unscripted = 1;

    return (_q->kind == D_DESC_ELICIT_JUDGE) ? "no"
         : (_q->kind == D_DESC_ELICIT_ONE)   ? "1"
                                             : "none";
}

/**
 * @brief Asks a form every question it gives, answered as the script says
 *        (d_internal_tests_desc_elicit_answer), until it is settled, it fails,
 *        or it has asked D_TESTS_DESC_ELICIT_STEPS questions.
 *
 * @param[in,out] _form    the form.
 * @param[in]     _script  the script, "NAME=answer" lines, NULL-ended.
 * @param[out]    _run     what the form came to: each question's name, in
 *                         order, and the answers it refused.
 */
static void
d_internal_tests_desc_elicit_drive(
    struct dj_desc_elicit*           _form,
    const char* const*               _script,
    struct dj_tests_desc_elicit_run* _run
)
{
    struct dj_desc_elicit_question q        = { 0 };
    char                           why[256] = { 0 };

    memset(_run,
           0,
           sizeof(*_run));

    // each question, answered from the script
    while ( (_run->count < D_TESTS_DESC_ELICIT_STEPS) &&
            ((_run->last = d_desc_elicit_next(_form,
                                              &q)) == 1) )
    {
        const char*  answer = d_internal_tests_desc_elicit_answer(_script,
                                                                  &q,
                                                                  _run);
        const size_t at     = strlen(_run->asked);

        (void)snprintf(_run->asked + at,
                       sizeof(_run->asked) - at,
                       "%s ",
                       q.name);
        ++_run->count;

        // an answer refused: counted
        if (d_desc_elicit_answer(_form,
                                 answer,
                                 why,
                                 sizeof(why)) != 0)
        {
            ++_run->refused;
        }
    }

    return;
}

/**
 * @brief Makes a form on a word in a session, drives it by a script
 *        (d_internal_tests_desc_elicit_drive), and writes its line.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _category  the word's category.
 * @param[in]     _lemma     the word.
 * @param[in]     _script    the script, "NAME=answer" lines, NULL-ended.
 * @param[out]    _run       what the form came to.
 * @param[out]    _line      the form's line; "" when it could not be made.
 * @param[in]     _capacity  _line's size, in bytes.
 * @return the form, which the caller frees; NULL where it could not be made.
 */
static struct dj_desc_elicit*
d_internal_tests_desc_elicit_word(
    struct dj_desc*                  _session,
    unsigned                         _category,
    const char*                      _lemma,
    const char* const*               _script,
    struct dj_tests_desc_elicit_run* _run,
    char*                            _line,
    size_t                           _capacity
)
{
    char                   why[256] = { 0 };
    struct dj_desc_elicit* form     = d_desc_elicit_new(_session,
                                                        dj_desc_en_elicit,
                                                        _category,
                                                        _lemma,
                                                        why,
                                                        sizeof(why));

    _line[0] = '\0';
    memset(_run,
           0,
           sizeof(*_run));

    // a form: driven
    if (form != NULL)
    {
        d_internal_tests_desc_elicit_drive(form,
                                           _script,
                                           _run);
        (void)d_desc_elicit_line(form,
                                 _line,
                                 _capacity);
    }

    return form;
}

/**
 * @brief Whether a scripted form came to its end: settled (d_desc_elicit_next
 *        gave 0), every answer taken, and every question scripted.
 *
 * @param[in] _run  what the form came to.
 * @return 1 when it did; else 0.
 */
static int
d_internal_tests_desc_elicit_settled(
    const struct dj_tests_desc_elicit_run* _run
)
{
    return ( (_run->last == 0)      &&
             (_run->refused == 0u)  &&
             (!_run->unscripted) );
}

// dj_internal_tests_desc_elicit_push
//   constant: push's answers: its forms as the rules make them, alone or with
// an object, into, onto and to, at and in among where, during among when;
// the check as the answers before it said.
static const char* const dj_internal_tests_desc_elicit_push[] =
{
    "verb.forms=s past part ing",
    "verb.takes=bare obj",
    "verb.preps=into onto to",
    "verb.adjuncts.where=at in",
    "verb.adjuncts.apart=none",
    "verb.adjuncts.when=during",
    "verb.adjuncts.manner=none",
    "verb.role.at=at",
    "verb.role.in=in",
    "verb.stative=no",
    "verb.passive=yes",
    "verb.subject=person program",
    "verb.object=number thing",
    "verb.gloss=move it",
    "verb.check=s1 s2 s9 s10 s11",
    NULL
};


//==============================================================================
// 2.  THE QUESTIONS, READ
//==============================================================================

/*
d_tests_desc_elicit_questions
  A language's questions, read as desc_elicit.abnf says them.
  Tests the following:
  - English's read whole
  - a line refused, by its number and why
  - a form refused where the questions lack one its category asks
  - a form on a category it does not ask about, or no lemma, refused
*/
static void
d_tests_desc_elicit_questions(
    struct dj_test_suite* _suite
)
{
    static const char* const bad[][3] =
    {
        { "word subject you", NULL, NULL },
        { "ask verb.takes maybe \"Which?\"", NULL, NULL },
        { "choice bare \"you {base}\"", NULL, NULL },
        { "word subject \"you {base\"", NULL, NULL },
        { "word subject \"you\" too", NULL, NULL },
        { "word Subject \"you\"", NULL, NULL },
        { "mark on", NULL, NULL }
    };
    static const char* const lacking[] =
    {
        "ask verb.forms pick \"Which?\"",
        "choice s \"it {s}\"",
        NULL
    };
    struct dj_desc*          session  = d_desc_new(&dj_desc_en);
    char                     why[256] = { 0 };
    const char*              second[] =
    {
        "word subject \"you\"",
        "ask verb.takes nope \"Which?\"",
        NULL
    };
    int                      refused  = 1;

    (void)d_test_suite_test(_suite,
                            "English's read whole");

    D_TEST_CHECK(_suite,
                 d_desc_elicit_read(dj_desc_en_elicit,
                                    why,
                                    sizeof(why)) == 0);

    (void)d_test_suite_test(_suite,
                            "a line refused, by its number and why");

    // each question set that must be refused
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i)
    {
        refused = ( (refused) &&
                    (d_desc_elicit_read(bad[i],
                                        why,
                                        sizeof(why)) != 0) );
    }

    D_TEST_CHECK(_suite,
                 refused);
    D_TEST_CHECK(_suite,
                 ( (d_desc_elicit_read(second,
                                       why,
                                       sizeof(why)) != 0)  &&
                   (strstr(why,
                           "question line 2") != NULL)     &&
                   (strstr(why,
                           "no kind") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a form refused where the questions lack "
                            "one its category asks");

    D_TEST_CHECK(_suite,
                 ( (d_desc_elicit_new(session,
                                      lacking,
                                      D_DESC_CATEGORY_VERB,
                                      "push",
                                      why,
                                      sizeof(why)) == NULL) &&
                   (strstr(why,
                           "lack") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a form on a category it does not ask "
                            "about, or no lemma, refused");

    D_TEST_CHECK(_suite,
                 d_desc_elicit_new(session,
                                   dj_desc_en_elicit,
                                   D_DESC_CATEGORY_DET,
                                   "the",
                                   why,
                                   sizeof(why)) == NULL);
    D_TEST_CHECK(_suite,
                 d_desc_elicit_new(session,
                                   dj_desc_en_elicit,
                                   D_DESC_CATEGORY_VERB,
                                   "",
                                   why,
                                   sizeof(why)) == NULL);
    D_TEST_CHECK(_suite,
                 d_desc_elicit_new(NULL,
                                   dj_desc_en_elicit,
                                   D_DESC_CATEGORY_VERB,
                                   "push",
                                   why,
                                   sizeof(why)) == NULL);
    D_TEST_CHECK(_suite,
                 ( (d_desc_elicit_next(NULL,
                                       NULL) == -1)  &&
                   (d_desc_elicit_answer(NULL,
                                         "yes",
                                         NULL,
                                         0u) == -1)  &&
                   (d_desc_elicit_line(NULL,
                                       why,
                                       sizeof(why)) == 0u) ));
    d_desc_free(session);

    return;
}


//==============================================================================
// 3.  A VERB
//==============================================================================

/*
d_tests_desc_elicit_verb
  A verb's line from its answers: push, as the stack takes it.
  Tests the following:
  - its frame, the fewest that let what was accepted
  - refuses=, the phrases any verb may take it was not said with
  - a known word's fields kept: its domain
  - the check, which finds nothing, and the corpus lines it gives
  - the review row: each question's name and answer, and the line
*/
static void
d_tests_desc_elicit_verb(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*                 session    = d_desc_new(&dj_desc_en);
    struct dj_tests_desc_elicit_run run        = { 0 };
    char                            line[1024] = { 0 };
    char                            out[4096]  = { 0 };
    struct dj_desc_elicit*          form       =
        d_internal_tests_desc_elicit_word(session,
                                          D_DESC_CATEGORY_VERB,
                                          "push",
                                          dj_internal_tests_desc_elicit_push,
                                          &run,
                                          line,
                                          sizeof(line));

    D_TEST_CHECK(_suite,
                 ( (form != NULL) &&
                   (d_internal_tests_desc_elicit_settled(&run)) ));

    (void)d_test_suite_test(_suite,
                            "its frame, the fewest that let what was "
                            "accepted");

    D_TEST_CHECK(_suite,
                 strstr(line,
                        "frame=\"obj? into>into onto>onto to>to\"") !=
                 NULL);

    (void)d_test_suite_test(_suite,
                            "refuses=, the phrases any verb may take "
                            "it was not said with");

    D_TEST_CHECK(_suite,
                 ( (strstr(line,
                           "refuses=\"on near") != NULL)  &&
                   (strstr(line,
                           " at ") == NULL)               &&
                   (strstr(line,
                           " during ") == NULL) ));

    (void)d_test_suite_test(_suite,
                            "a known word's fields kept: its domain");

    D_TEST_CHECK(_suite,
                 ( (strncmp(line,
                            "verb push ",
                            10u) == 0)                  &&
                   (strstr(line,
                           "domain=djinterp") != NULL)  &&
                   (strstr(line,
                           "gloss=\"move it\"") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "the check, which finds nothing, and the "
                            "corpus lines it gives");

    (void)d_desc_elicit_corpus(form,
                               out,
                               sizeof(out));
    D_TEST_CHECK(_suite,
                 ( (strstr(out,
                           "you push it onto the box\n") != NULL) &&
                   (strstr(out,
                           "x you push to stop\n") != NULL) ));
    (void)d_desc_elicit_row(form,
                            out,
                            sizeof(out));
    D_TEST_CHECK(_suite,
                 strstr(out,
                        "found\t") == NULL);

    (void)d_test_suite_test(_suite,
                            "the review row: each question's name and "
                            "answer, and the line");

    D_TEST_CHECK(_suite,
                 ( (strstr(out,
                           "verb.takes\tbare obj\n") != NULL)       &&
                   (strstr(out,
                           "verb.passive\tyes\n") != NULL)          &&
                   (strstr(out,
                           "verb.adjuncts.apart\tnone\n") != NULL)  &&
                   (strstr(out,
                           "line\tverb push") != NULL) ));
    d_desc_elicit_free(form);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_frames
  A verb's frames from what it takes: one, or more where one cannot let
exactly what was accepted.
  Tests the following:
  - alone or with an object: one frame, its object optional
  - a that clause, and to and a verb
  - an object, then as or not
  - an object or a that clause, but not both: two frames
*/
static void
d_tests_desc_elicit_frames(
    struct dj_test_suite* _suite
)
{
    static const char* const tail[] =
    {
        "verb.forms=s past part ing",
        "verb.preps=none",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.stative=no",
        "verb.passive=no",
        "verb.subject=person",
        "verb.object=thing",
        "verb.gloss=say",
        NULL
    };
    static const struct
    {
        const char* lemma;
        const char* takes;
        const char* check;
        const char* frame;
    } cases[] =
    {
        { "carry", "verb.takes=bare obj", "verb.check=s1 s2",
          "frame=obj?" },
        { "claim", "verb.takes=that", "verb.check=s3", "frame=that" },
        { "hope", "verb.takes=to", "verb.check=s4", "frame=to" },
        { "name", "verb.takes=obj obj+as", "verb.check=s2 s8",
          "frame=\"obj as?\"" },
        { "tell", "verb.takes=obj that", "verb.check=s2 s3",
          "frame=obj frame=that" }
    };
    struct dj_desc*                 session = d_desc_new(&dj_desc_en);
    int                             each    = 1;

    (void)d_test_suite_test(_suite,
                            "alone or with an object; a that clause; "
                            "to and a verb; as; two frames");

    // each case
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const char*                     script[16] = { NULL };
        struct dj_tests_desc_elicit_run run        = { 0 };
        char                            line[1024] = { 0 };
        size_t                          n          = 0u;

        script[n++] = cases[i].takes;
        script[n++] = cases[i].check;

        // the script's tail
        for (size_t k = 0; tail[k] != NULL; ++k)
        {
            script[n++] = tail[k];
        }

        struct dj_desc_elicit* form =
            d_internal_tests_desc_elicit_word(session,
                                              D_DESC_CATEGORY_VERB,
                                              cases[i].lemma,
                                              script,
                                              &run,
                                              line,
                                              sizeof(line));
        each = ( (each)                                        &&
                 (form != NULL)                                &&
                 (d_internal_tests_desc_elicit_settled(&run))  &&
                 (strstr(line,
                         cases[i].frame) != NULL) );
        d_desc_elicit_free(form);
    }

    D_TEST_CHECK(_suite,
                 each);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_after_object
  What a verb has after its object besides a phrase: an infinitive said bare,
"you let it stop", and an adjective, "you keep it full" (DS207 A).
  Tests the following:
  - an object and an infinitive said bare: to=bare, by its sets line; that
    desc reads "you let it to stop" too, found
  - an object, with an adjective or not: one frame
  - all three: two frames, and to=bare
  - neither said: no to=, and their sentences the check's last, after a
    phrase's, so that the review Sheet's rows keep their numbers
*/
static void
d_tests_desc_elicit_after_object(
    struct dj_test_suite* _suite
)
{
    static const char* const tail[] =
    {
        "verb.forms=s past part ing",
        "verb.preps=none",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.stative=no",
        "verb.passive=no",
        "verb.subject=person",
        "verb.object=thing",
        "verb.gloss=say",
        NULL
    };
    static const struct
    {
        const char* lemma;
        const char* takes;
        const char* check;
        const char* frame;
        const char* found;
        int         bare;
    } cases[] =
    {
        { "permit", "verb.takes=obj+to_bare", "verb.check=s9",
          " frame=\"obj to\" ",
          "\nfound\tdesc reads: you permit it to stop; \n", 1 },
        { "paint", "verb.takes=obj obj+comp", "verb.check=s2 s10",
          " frame=\"obj comp?\" ", "\n", 0 },
        { "render", "verb.takes=obj obj+to_bare obj+comp",
          "verb.check=s2 s9 s10",
          " frame=\"obj to?\" frame=\"obj comp?\" ",
          "\nfound\tdesc reads: you render it to stop; \n", 1 },
        { "halt", "verb.takes=bare ing", "verb.check=s1 s11",
          " frame=ing? ", "\n", 0 }
    };
    struct dj_desc* session = d_desc_new(&dj_desc_en);
    int             each    = 1;

    (void)d_test_suite_test(_suite,
                            "an infinitive said bare after an object, an "
                            "adjective after one, both, and an -ing form");

    // each case: its frames, its to= or none, and what the check finds
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const char*                     script[16] = { NULL };
        struct dj_tests_desc_elicit_run run        = { 0 };
        char                            line[1024] = { 0 };
        char                            row[4096]  = { 0 };
        size_t                          n          = 0u;

        script[n++] = cases[i].takes;
        script[n++] = cases[i].check;

        // the script's tail
        for (size_t k = 0; tail[k] != NULL; ++k)
        {
            script[n++] = tail[k];
        }

        struct dj_desc_elicit* form =
            d_internal_tests_desc_elicit_word(session,
                                              D_DESC_CATEGORY_VERB,
                                              cases[i].lemma,
                                              script,
                                              &run,
                                              line,
                                              sizeof(line));

        (void)d_desc_elicit_row(form,
                                row,
                                sizeof(row));
        each = ( (each)                                        &&
                 (form != NULL)                                &&
                 (d_internal_tests_desc_elicit_settled(&run))  &&
                 (strstr(line,
                         cases[i].frame) != NULL)              &&
                 ( (strstr(line,
                           " to=bare ") != NULL) ==
                   (cases[i].bare != 0) )                      &&
                 (strstr(row,
                         cases[i].found) != NULL)              &&
                 ( (cases[i].bare != 0) ||
                   (strstr(row,
                           "found\t") == NULL) ) );
        d_desc_elicit_free(form);
    }

    D_TEST_CHECK(_suite,
                 each);

    (void)d_test_suite_test(_suite,
                            "neither said: no to=, and their sentences the "
                            "check's last");

    struct dj_tests_desc_elicit_run run         = { 0 };
    char                            line[1024]  = { 0 };
    char                            said[4096]  = { 0 };
    static const char               last[]      = "you push it to the box\n"
                                                  "x you push it stop\n"
                                                  "x you push it full\n"
                                                  "x you push stopping\n";
    struct dj_desc_elicit* const    form        =
        d_internal_tests_desc_elicit_word(session,
                                          D_DESC_CATEGORY_VERB,
                                          "push",
                                          dj_internal_tests_desc_elicit_push,
                                          &run,
                                          line,
                                          sizeof(line));

    (void)d_desc_elicit_corpus(form,
                               said,
                               sizeof(said));
    D_TEST_CHECK(_suite,
                 ( (form != NULL)                                &&
                   (d_internal_tests_desc_elicit_settled(&run))  &&
                   (strstr(line,
                           " to=") == NULL)                      &&
                   (strstr(line,
                           "comp") == NULL)                      &&
                   (strlen(said) > sizeof(last))                 &&
                   (strcmp(said + strlen(said) - (sizeof(last) - 1u),
                           last) == 0) ));
    d_desc_elicit_free(form);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_needed
  A phrase a frame needs (DS79 A): one said after a sentence the verb was not
said with.
  Tests the following:
  - "to" alone, and "like the box" said after "you seem", which is not: a
    frame of its own that needs the phrase, besides the cover's
  - the same phrase where "you seem" is said too: no frame needs it
*/
static void
d_tests_desc_elicit_needed(
    struct dj_test_suite* _suite
)
{
    static const char* const tail[] =
    {
        "verb.forms=s past part ing",
        "verb.preps=like",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.stative=no",
        "verb.passive=no",
        "verb.subject=person",
        "verb.object=thing",
        "verb.gloss=appear to be",
        NULL
    };
    static const struct
    {
        const char* takes;
        const char* check;
        const char* frames;
    } cases[] =
    {
        { "verb.takes=to", "verb.check=s4 s9",
          "frame=\"to like>like\" frame=like>like! " },
        { "verb.takes=bare to", "verb.check=s1 s4 s9",
          "frame=\"to? like>like\" " }
    };
    struct dj_desc* session = d_desc_new(&dj_desc_en);

    (void)d_test_suite_test(_suite,
                            "a phrase said after a sentence the verb was not "
                            "said with: a frame that needs it");

    // each case: its frames, and a "!" only where the phrase is needed
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const char*                     script[16] = { NULL };
        struct dj_tests_desc_elicit_run run        = { 0 };
        char                            line[1024] = { 0 };
        size_t                          n          = 0u;

        script[n++] = cases[i].takes;
        script[n++] = cases[i].check;

        // the script's tail
        for (size_t k = 0; tail[k] != NULL; ++k)
        {
            script[n++] = tail[k];
        }

        struct dj_desc_elicit* form =
            d_internal_tests_desc_elicit_word(session,
                                              D_DESC_CATEGORY_VERB,
                                              "seem",
                                              script,
                                              &run,
                                              line,
                                              sizeof(line));
        D_TEST_CHECK(_suite,
                     ( (form != NULL) &&
                       (d_internal_tests_desc_elicit_settled(&run)) ));
        D_TEST_CHECK_TEXT(_suite,
                          cases[i].takes,
                          d_test_text_cstr( (strstr(line,
                                                    cases[i].frames) != NULL)
                                              ? cases[i].frames
                                              : line ),
                          d_test_text_cstr(cases[i].frames));
        D_TEST_CHECK(_suite,
                     (strchr(line,
                             '!') != NULL) == (i == 0u));
        d_desc_elicit_free(form);
    }

    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_forms
  A verb's forms: those the rules make confirmed, or typed.
  Tests the following:
  - a form typed that the rules do not make, listed
  - forms typed that the rules make anyway, not listed
  - doubled forms the rules do not make, as the flag double
  - a form of two words refused
  - the question about a form, the form left blank in its sentence
*/
static void
d_tests_desc_elicit_forms(
    struct dj_test_suite* _suite
)
{
    static const char* const rest[] =
    {
        "verb.takes=obj",
        "verb.preps=none",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.stative=no",
        "verb.passive=no",
        "verb.subject=person",
        "verb.object=thing",
        "verb.gloss=take",
        "verb.check=s2",
        NULL
    };
    static const char* const blick[] =
    {
        "verb.forms=s part ing",
        "verb.form.past=black",
        NULL
    };
    static const char* const grab[] =
    {
        "verb.forms=s",
        "verb.form.past=grabbed",
        "verb.form.part=grabbed",
        "verb.form.ing=grabbing",
        NULL
    };
    static const char* const travel[] =
    {
        "verb.forms=s",
        "verb.form.past=travelled",
        "verb.form.part=travelled",
        "verb.form.ing=travelling",
        NULL
    };
    const char* const* const  words[] = { blick, grab, travel };
    const char* const         lemmas[] = { "blick", "grab", "travel" };
    const char* const         wanted[] =
    {
        "verb blick past=black frame=obj",
        "verb grab frame=obj",
        "verb travel double frame=obj"
    };
    struct dj_desc*           session  = d_desc_new(&dj_desc_en);
    struct dj_desc_elicit_question q = { 0 };
    char                      why[256] = { 0 };
    struct dj_desc_elicit*    form     = NULL;

    // each of the three words
    for (size_t w = 0; w < 3u; ++w)
    {
        const char*                     script[24] = { NULL };
        struct dj_tests_desc_elicit_run run        = { 0 };
        char                            line[1024] = { 0 };
        size_t                          n          = 0u;

        // its answers
        for (size_t k = 0; words[w][k] != NULL; ++k)
        {
            script[n++] = words[w][k];
        }

        // then the rest
        for (size_t k = 0; rest[k] != NULL; ++k)
        {
            script[n++] = rest[k];
        }

        (void)d_test_suite_test(_suite,
                                (w == 0u) ? "a form typed that the "
                                            "rules do not make, listed"
                              : (w == 1u) ? "forms typed that the "
                                            "rules make anyway, not "
                                            "listed"
                                          : "doubled forms the rules "
                                            "do not make, as the "
                                            "flag double");

        form = d_internal_tests_desc_elicit_word(session,
                                                 D_DESC_CATEGORY_VERB,
                                                 lemmas[w],
                                                 script,
                                                 &run,
                                                 line,
                                                 sizeof(line));
        D_TEST_CHECK(_suite,
                     ( (form != NULL)                                &&
                       (d_internal_tests_desc_elicit_settled(&run))  &&
                       (strncmp(line,
                                wanted[w],
                                strlen(wanted[w])) == 0) ));
        d_desc_elicit_free(form);
    }

    (void)d_test_suite_test(_suite,
                            "a form of two words refused, and the "
                            "form left blank in its sentence");

    form = d_desc_elicit_new(session,
                             dj_desc_en_elicit,
                             D_DESC_CATEGORY_VERB,
                             "blick",
                             why,
                             sizeof(why));

    // the questions up to the one checked
    for (size_t step = 0;
         ( (form != NULL)                 &&
           (step < 40u)                   &&
           (d_desc_elicit_next(form,
                               &q) == 1)  &&
           (strcmp(q.name,
                   "verb.form.past") != 0) );
         ++step)
    {
        (void)d_desc_elicit_answer(form,
                                   (strcmp(q.name,
                                           "verb.forms") == 0)
                                   ? "s part ing"
                                   : (strcmp(q.name,
                                             "verb.takes") == 0) ? "obj"
                                   : (q.kind == D_DESC_ELICIT_TYPE) ? "take"
                                   : (q.kind == D_DESC_ELICIT_JUDGE) ? "no"
                                   : (q.kind == D_DESC_ELICIT_ONE) ? "1"
                                                                   : "none",
                                   why,
                                   sizeof(why));
    }

    D_TEST_CHECK(_suite,
                 ( (form != NULL)                   &&
                   (strcmp(q.name,
                           "verb.form.past") == 0)  &&
                   (strstr(q.prompt,
                           "yesterday you ___ it") != NULL) ));
    D_TEST_CHECK(_suite,
                 ( (form != NULL)                            &&
                   (d_desc_elicit_answer(form,
                                         "black ened",
                                         why,
                                         sizeof(why)) == 1)  &&
                   (strstr(why,
                           "one word") != NULL) ));
    d_desc_elicit_free(form);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_roles
  The role a phrase marks after a verb, where its preposition may mark
another: a phrase any verb may take, said to mark another role, joins the
verb's frame; one said to mark its own does not.
  Tests the following:
  - on, said to mark onto, in the frame as on>onto
  - at, said to mark its own, left to the adjunct line
*/
static void
d_tests_desc_elicit_roles(
    struct dj_test_suite* _suite
)
{
    static const char* const script[] =
    {
        "verb.forms=s past part ing",
        "verb.takes=obj",
        "verb.preps=into",
        "verb.adjuncts.where=on at",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.role.on=onto",
        "verb.role.at=at",
        "verb.stative=no",
        "verb.passive=yes",
        "verb.subject=person",
        "verb.object=thing",
        "verb.gloss=put",
        "verb.check=s2 s9",
        NULL
    };
    struct dj_desc*                 session    = d_desc_new(&dj_desc_en);
    struct dj_tests_desc_elicit_run run = { 0 };
    char                            line[1024] = { 0 };
    struct dj_desc_elicit*          form       =
        d_internal_tests_desc_elicit_word(session,
                                          D_DESC_CATEGORY_VERB,
                                          "place",
                                          script,
                                          &run,
                                          line,
                                          sizeof(line));

    (void)d_test_suite_test(_suite,
                            "on, said to mark onto, in the frame as "
                            "on>onto; at left to the adjunct line");

    D_TEST_CHECK(_suite,
                 ( (form != NULL) &&
                   (d_internal_tests_desc_elicit_settled(&run)) ));
    D_TEST_CHECK(_suite,
                 ( (strstr(run.asked,
                           "verb.role.on ") != NULL) &&
                   (strstr(run.asked,
                           "verb.role.at ") != NULL) ));
    D_TEST_CHECK(_suite,
                 ( (strstr(line,
                           "frame=\"obj into>into on>onto\"") != NULL) &&
                   (strstr(line,
                           "at>") == NULL) ));
    d_desc_elicit_free(form);
    d_desc_free(session);

    return;
}

/**
 * @brief Drives a form by a script until it asks the question named, and
 *        gives that question.
 *
 * @param[in,out] _form    the form.
 * @param[in]     _script  the script, "NAME=answer" lines, NULL-ended.
 * @param[in]     _name    the question's name.
 * @param[out]    _q       the question.
 * @return 1 when it asked it; else 0.
 */
static int
d_internal_tests_desc_elicit_until(
    struct dj_desc_elicit*          _form,
    const char* const*              _script,
    const char*                     _name,
    struct dj_desc_elicit_question* _q
)
{
    struct dj_tests_desc_elicit_run run   = { 0 };
    size_t                          steps = 0u;

    // each question before the one named, answered from the script
    while ( (steps++ < D_TESTS_DESC_ELICIT_STEPS) &&
            (d_desc_elicit_next(_form,
                                _q) == 1) )
    {
        // the one named: given
        if (strcmp(_q->name,
                   _name) == 0)
        {
            return 1;
        }

        (void)d_desc_elicit_answer(_form,
                                   d_internal_tests_desc_elicit_answer(_script,
                                                                       _q,
                                                                       &run),
                                   NULL,
                                   0u);
    }

    return 0;
}

/**
 * @brief Whether a question has a choice of the text given.
 *
 * @param[in] _q     the question.
 * @param[in] _text  the text.
 * @return 1 when it has; else 0.
 */
static int
d_internal_tests_desc_elicit_offers(
    const struct dj_desc_elicit_question* _q,
    const char*                           _text
)
{
    // each choice, for the text
    for (size_t c = 0u; c < _q->count; ++c)
    {
        if (strcmp(_q->choices[c],
                   _text) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_tests_desc_elicit_perfect
  A phrase whose sentences are said in the perfect (DS68 A): since.
  Tests the following:
  - the when group's since in the perfect, its other phrases as before
  - English's questions without their patterns in the perfect refused, since
    is in the perfect
*/
static void
d_tests_desc_elicit_perfect(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*                session = d_desc_new(&dj_desc_en);
    struct dj_desc_elicit*         form    =
        d_desc_elicit_new(session,
                          dj_desc_en_elicit,
                          D_DESC_CATEGORY_VERB,
                          "push",
                          NULL,
                          0u);
    struct dj_desc_elicit_question q        = { 0 };
    const char*                    plain[256] = { NULL };
    size_t                         n        = 0u;
    char                           why[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "since asked in the perfect, the when group's "
                            "other phrases as before");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_elicit_until(
                        form,
                        dj_internal_tests_desc_elicit_push,
                        "verb.adjuncts.when",
                        &q))                              &&
                   (d_internal_tests_desc_elicit_offers(
                        &q,
                        "you have pushed it since the "
                        "start"))                         &&
                   (d_internal_tests_desc_elicit_offers(
                        &q,
                        "you push it during the night"))  &&
                   (!d_internal_tests_desc_elicit_offers(
                         &q,
                         "you push it since the start")) ));
    d_desc_elicit_free(form);

    // English's lines but its patterns in the perfect
    for (size_t i = 0u;
         ( (dj_desc_en_elicit[i] != NULL) &&
           (n < 255u) );
         ++i)
    {
        if (strncmp(dj_desc_en_elicit[i],
                    "pattern perfect",
                    15u) != 0)
        {
            plain[n++] = dj_desc_en_elicit[i];
        }
    }

    (void)d_test_suite_test(_suite,
                            "a phrase in the perfect, and no pattern in the "
                            "perfect to ask it with, refused");
    D_TEST_CHECK(_suite,
                 ( (n < 255u)                                &&
                   (d_desc_elicit_new(session,
                                      plain,
                                      D_DESC_CATEGORY_VERB,
                                      "push",
                                      why,
                                      sizeof(why)) == NULL)  &&
                   (strstr(why,
                           "no pattern in the perfect") != NULL) ));
    d_desc_free(session);

    return;
}


//==============================================================================
// 4.  A NOUN, AN ADJECTIVE, AN ADVERB
//==============================================================================

/*
d_tests_desc_elicit_nouns
  A noun's plural and flags from whether it is counted, its plural and its
article.
  Tests the following:
  - counted, its plural as the rules make it: no flag
  - an amount alone: mass, and no plural asked
  - its plural the word itself: invariant
  - neither one nor an amount: plural-only
  - the article the rules choose, picked: no flag; another: the flag a
  - the article as settled, in the sentences
*/
static void
d_tests_desc_elicit_nouns(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char* lemma;
        const char* answers[8];
        const char* wanted;
        const char* never;
    } nouns[] =
    {
        { "crate",
          { "noun.article=a", "noun.count=one", "noun.forms=plural",
            "noun.check=s1 s3", NULL },
          "noun crate gloss", " mass" },
        { "sand",
          { "noun.article=a", "noun.count=much", "noun.check=s2", NULL },
          "noun sand mass", "noun.forms" },
        { "sheep",
          { "noun.article=a", "noun.count=one", "noun.forms=none",
            "noun.form.plural=sheep", "noun.check=s1 s3", NULL },
          "noun sheep invariant", "plural=" },
        { "scissors",
          { "noun.article=a", "noun.count=none", "noun.forms=plural",
            "noun.check=s3", NULL },
          "noun scissors plural-only", " invariant" },
        { "hour",
          { "noun.article=an", "noun.count=one", "noun.forms=plural",
            "noun.check=s1 s3", NULL },
          "noun hour", " an " },
        { "honour",
          { "noun.article=a", "noun.count=one", "noun.forms=plural",
            "noun.check=s1 s3", NULL },
          "noun honour a gloss", " an " }
    };
    static const char* const rest[] =
    {
        "noun.type=thing",
        "noun.name=no",
        "noun.gloss=a thing",
        NULL
    };
    struct dj_desc*          session = d_desc_new(&dj_desc_en);

    // each noun
    for (size_t i = 0; i < sizeof(nouns) / sizeof(nouns[0]); ++i)
    {
        const char*                     script[16] = { NULL };
        struct dj_tests_desc_elicit_run run        = { 0 };
        char                            line[1024] = { 0 };
        char                            out[2048]  = { 0 };
        size_t                          n          = 0u;

        // its answers
        for (size_t k = 0; nouns[i].answers[k] != NULL; ++k)
        {
            script[n++] = nouns[i].answers[k];
        }

        // then the rest
        for (size_t k = 0; rest[k] != NULL; ++k)
        {
            script[n++] = rest[k];
        }

        (void)d_test_suite_test(_suite,
                                nouns[i].lemma);
        struct dj_desc_elicit* form =
            d_internal_tests_desc_elicit_word(session,
                                              D_DESC_CATEGORY_NOUN,
                                              nouns[i].lemma,
                                              script,
                                              &run,
                                              line,
                                              sizeof(line));
        (void)d_desc_elicit_row(form,
                                out,
                                sizeof(out));
        D_TEST_CHECK(_suite,
                     ( (form != NULL) &&
                       (d_internal_tests_desc_elicit_settled(&run)) ));
        D_TEST_CHECK(_suite,
                     ( (strncmp(line,
                                nouns[i].wanted,
                                strlen(nouns[i].wanted)) == 0)  &&
                       (strstr(line,
                               nouns[i].never) == NULL)         &&
                       (strstr(run.asked,
                               nouns[i].never) == NULL) ));
        d_desc_elicit_free(form);
    }

    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_sense
  A noun the session's lexicons have in more than one domain: which it is,
asked, and the line the one picked settles.
  Tests the following:
  - the stack's own and the core's, asked about by domain
  - the stack's picked: its domain kept
*/
static void
d_tests_desc_elicit_sense(
    struct dj_test_suite* _suite
)
{
    static const char* const script[] =
    {
        "noun.sense=container.stack",
        "noun.article=a",
        "noun.count=one",
        "noun.forms=plural",
        "noun.type=thing",
        "noun.name=no",
        "noun.gloss=a thing",
        "noun.check=s1 s3",
        NULL
    };
    struct dj_desc*                 session    = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc*       stack      =
        (session != NULL) ? d_min_stack_desc_new(session) : NULL;
    struct dj_tests_desc_elicit_run run = { 0 };
    char                            line[1024] = { 0 };
    struct dj_desc_elicit*          form       =
        (stack != NULL)
        ? d_internal_tests_desc_elicit_word(session,
                                            D_DESC_CATEGORY_NOUN,
                                            "stack",
                                            script,
                                            &run,
                                            line,
                                            sizeof(line))
        : NULL;

    (void)d_test_suite_test(_suite,
                            "the stack's own and the core's, asked "
                            "about by domain; the stack's kept");

    D_TEST_CHECK(_suite,
                 ( (form != NULL) &&
                   (d_internal_tests_desc_elicit_settled(&run)) ));
    D_TEST_CHECK(_suite,
                 strstr(run.asked,
                        "noun.sense ") != NULL);
    D_TEST_CHECK(_suite,
                 strstr(line,
                        "domain=container.stack") != NULL);
    d_desc_elicit_free(form);
    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_adj_adv
  An adjective's and an adverb's questions: an adjective's forms and degree in
its entry (DS61 A), the rest in the review row (DS36 C).
  Tests the following:
  - an adjective: graded, its forms the rules', none listed
  - forms the rules do not give, typed: listed in the entry, and checked
  - forms said with "more" where the rules give -er: the flag more
  - a form of two words refused unless "more" and the word
  - an ungraded adjective: no form asked; the flag ungraded
  - an adverb: where it stands and what it says, in the row
*/
static void
d_tests_desc_elicit_adj_adv(
    struct dj_test_suite* _suite
)
{
    static const char* const big[] =
    {
        "adj.grade=very",
        "adj.forms=comparative superlative",
        "adj.complements=none",
        "adj.gloss=of more than usual size",
        "adj.check=s1 s2 s3 s4 s5",
        NULL
    };
    static const char* const narrow[] =
    {
        "adj.grade=very",
        "adj.forms=none",
        "adj.form.comparative=narrower",
        "adj.form.superlative=narrowest",
        "adj.complements=none",
        "adj.gloss=small from side to side",
        "adj.check=s1 s2 s3 s4 s5",
        NULL
    };
    static const char* const prone[] =
    {
        "adj.grade=very",
        "adj.forms=none",
        "adj.form.comparative=more prone",
        "adj.form.superlative=most prone",
        "adj.complements=to",
        "adj.gloss=ready to do it",
        "adj.check=s1 s2 s3 s4 s5",
        NULL
    };
    static const char* const total[] =
    {
        "adj.grade=none",
        "adj.complements=none",
        "adj.gloss=whole",
        "adj.check=s2 s3",
        NULL
    };
    static const char* const slowly[] =
    {
        "adv.position=middle end",
        "adv.kind=manner",
        "adv.gloss=in a slow way",
        "adv.check=s2 s3",
        NULL
    };
    struct dj_desc*                 session    = d_desc_new(&dj_desc_en);
    struct dj_tests_desc_elicit_run run = { 0 };
    char                            line[1024] = { 0 };
    char                            out[2048]  = { 0 };
    char                            why[256]   = { 0 };
    struct dj_desc_elicit_question  q = { 0 };

    (void)d_test_suite_test(_suite,
                            "an adjective: graded, its forms the "
                            "rules', none listed");

    struct dj_desc_elicit* form =
        d_internal_tests_desc_elicit_word(session,
                                          D_DESC_CATEGORY_ADJ,
                                          "big",
                                          big,
                                          &run,
                                          line,
                                          sizeof(line));
    D_TEST_CHECK(_suite,
                 ( (form != NULL) &&
                   (d_internal_tests_desc_elicit_settled(&run)) ));
    D_TEST_CHECK(_suite,
                 strcmp(line,
                        "adj big gloss=\"of more than usual size\"") == 0);
    d_desc_elicit_free(form);

    (void)d_test_suite_test(_suite,
                            "forms the rules do not give, typed: listed "
                            "in the entry, and checked");

    form = d_internal_tests_desc_elicit_word(session,
                                             D_DESC_CATEGORY_ADJ,
                                             "narrow",
                                             narrow,
                                             &run,
                                             line,
                                             sizeof(line));
    (void)d_desc_elicit_row(form,
                            out,
                            sizeof(out));
    D_TEST_CHECK(_suite,
                 ( (form != NULL)                                &&
                   (d_internal_tests_desc_elicit_settled(&run))  &&
                   (strstr(out,
                           "found\t") == NULL) ));
    D_TEST_CHECK(_suite,
                 strcmp(line,
                        "adj narrow comparative=narrower "
                        "superlative=narrowest "
                        "gloss=\"small from side to side\"") == 0);
    d_desc_elicit_free(form);

    (void)d_test_suite_test(_suite,
                            "forms said with \"more\" where the rules "
                            "give -er: the flag more");

    form = d_internal_tests_desc_elicit_word(session,
                                             D_DESC_CATEGORY_ADJ,
                                             "prone",
                                             prone,
                                             &run,
                                             line,
                                             sizeof(line));
    D_TEST_CHECK(_suite,
                 ( (form != NULL) &&
                   (d_internal_tests_desc_elicit_settled(&run)) ));
    D_TEST_CHECK(_suite,
                 strcmp(line,
                        "adj prone more gloss=\"ready to do it\"") == 0);
    d_desc_elicit_free(form);

    (void)d_test_suite_test(_suite,
                            "a form of two words refused unless \"more\" "
                            "and the word");

    form = d_desc_elicit_new(session,
                             dj_desc_en_elicit,
                             D_DESC_CATEGORY_ADJ,
                             "big",
                             why,
                             sizeof(why));

    // the questions up to the one checked
    for (size_t step = 0;
         ( (form != NULL)                 &&
           (step < 40u)                   &&
           (d_desc_elicit_next(form,
                               &q) == 1)  &&
           (strcmp(q.name,
                   "adj.form.comparative") != 0) );
         ++step)
    {
        (void)d_desc_elicit_answer(form,
                                   (strcmp(q.name,
                                           "adj.grade") == 0) ? "very"
                                   : (q.kind == D_DESC_ELICIT_TYPE) ? "big"
                                                                    : "none",
                                   why,
                                   sizeof(why));
    }

    D_TEST_CHECK(_suite,
                 ( (form != NULL)                                    &&
                   (strstr(q.prompt,
                           "the box is ___ than the file") != NULL)  &&
                   (d_desc_elicit_answer(form,
                                         "much bigger",
                                         why,
                                         sizeof(why)) == 1)          &&
                   (strstr(why,
                           "\"more big\"") != NULL)                  &&
                   (d_desc_elicit_answer(form,
                                         "more big",
                                         why,
                                         sizeof(why)) == 0) ));
    d_desc_elicit_free(form);

    (void)d_test_suite_test(_suite,
                            "an ungraded adjective: no form asked; the "
                            "flag ungraded");

    form = d_internal_tests_desc_elicit_word(session,
                                             D_DESC_CATEGORY_ADJ,
                                             "total",
                                             total,
                                             &run,
                                             line,
                                             sizeof(line));
    D_TEST_CHECK(_suite,
                 ( (form != NULL)                                &&
                   (d_internal_tests_desc_elicit_settled(&run))  &&
                   (strstr(run.asked,
                           "adj.form") == NULL) ));
    D_TEST_CHECK(_suite,
                 strcmp(line,
                        "adj total ungraded gloss=whole") == 0);
    d_desc_elicit_free(form);

    (void)d_test_suite_test(_suite,
                            "an adverb: where it stands and what it "
                            "says, in the row");

    form = d_internal_tests_desc_elicit_word(session,
                                             D_DESC_CATEGORY_ADV,
                                             "slowly",
                                             slowly,
                                             &run,
                                             line,
                                             sizeof(line));
    (void)d_desc_elicit_row(form,
                            out,
                            sizeof(out));
    D_TEST_CHECK(_suite,
                 ( (form != NULL) &&
                   (d_internal_tests_desc_elicit_settled(&run)) ));
    D_TEST_CHECK(_suite,
                 ( (strstr(line,
                           "adv slowly") == line)                  &&
                   (strstr(line,
                           "gloss=\"in a slow way\"") != NULL)     &&
                   (strstr(out,
                           "adv.position\tmiddle end\n") != NULL)  &&
                   (strstr(out,
                           "adv.kind\tmanner\n") != NULL) ));
    d_desc_elicit_free(form);
    d_desc_free(session);

    return;
}


//==============================================================================
// 5.  ANSWERS AND THE CHECK
//==============================================================================

/*
d_tests_desc_elicit_answers
  Answers taken, and refused with why.
  Tests the following:
  - a judge answered other than yes or no, refused
  - a pick by a name it does not have, refused; by number, taken
  - a one answered by two, refused
  - what a verb takes answered none, refused
  - a gloss with a word no lexicon has, refused naming it
  - an answer given before any question, refused
*/
static void
d_tests_desc_elicit_answers(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*                session  = d_desc_new(&dj_desc_en);
    struct dj_desc_elicit*         form     =
        d_desc_elicit_new(session,
                          dj_desc_en_elicit,
                          D_DESC_CATEGORY_VERB,
                          "push",
                          NULL,
                          0u);
    struct dj_desc_elicit_question q        = { 0 };
    char                           why[256] = { 0 };
    int                            judge    = 0;
    int                            pick     = 0;
    int                            one      = 0;
    int                            takes    = 0;
    int                            gloss    = 0;

    (void)d_test_suite_test(_suite,
                            "an answer given before any question, "
                            "refused");

    D_TEST_CHECK(_suite,
                 ( (form != NULL) &&
                   (d_desc_elicit_answer(form,
                                         "yes",
                                         why,
                                         sizeof(why)) == -1) ));

    // every question, each refused once the way its kind can be, then taken;
    // on, taken among where, asks the role it marks: a one of two choices
    for (size_t step = 0;
         ( (form != NULL)  &&
           (step < 60u)    &&
           (d_desc_elicit_next(form,
                               &q) == 1) );
         ++step)
    {
        const char* good = (strcmp(q.name,
                                   "verb.takes") == 0) ? "1 2"
                         : (strcmp(q.name,
                                   "verb.forms") == 0) ? "1 2 3 4"
                         : (strcmp(q.name,
                                   "verb.adjuncts.where") == 0) ? "on"
                         : (strcmp(q.name,
                                   "verb.check") == 0) ? "s1 s2"
                         : (q.kind == D_DESC_ELICIT_TYPE) ? "move it"
                         : (q.kind == D_DESC_ELICIT_JUDGE) ? "yes"
                         : (q.kind == D_DESC_ELICIT_ONE) ? "1"
                                                         : "none";

        // a judgement asked
        if (q.kind == D_DESC_ELICIT_JUDGE)
        {
            judge = ( (judge) ||
                      ( (d_desc_elicit_answer(form,
                                              "maybe",
                                              why,
                                              sizeof(why)) == 1) &&
                        (strstr(why,
                                "yes or no") != NULL) ) );
        }
        else if ( (q.kind == D_DESC_ELICIT_PICK) &&
                  (q.count != 0u) )
        {
            pick = ( (pick) ||
                     (d_desc_elicit_answer(form,
                                           "nothing-such",
                                           why,
                                           sizeof(why)) == 1) );
        }
        else if ( (q.kind == D_DESC_ELICIT_ONE) &&
                  (q.count > 1u) )
        {
            one = ( (one) ||
                    ( (d_desc_elicit_answer(form,
                                            "1 2",
                                            why,
                                            sizeof(why)) == 1) &&
                      (strstr(why,
                              "one choice") != NULL) ) );
        }

        // the takes question: its answer
        if (strcmp(q.name,
                   "verb.takes") == 0)
        {
            takes = ( (d_desc_elicit_answer(form,
                                            "none",
                                            why,
                                            sizeof(why)) == 1) &&
                      (strstr(why,
                              "at least one") != NULL) );
        }

        // the gloss question: its answer
        if (strcmp(q.name,
                   "verb.gloss") == 0)
        {
            gloss = ( (d_desc_elicit_answer(form,
                                            "move it with care",
                                            why,
                                            sizeof(why)) == 1) &&
                      (strstr(why,
                              "'care'") != NULL) );
        }

        (void)d_desc_elicit_answer(form,
                                   good,
                                   why,
                                   sizeof(why));
    }

    (void)d_test_suite_test(_suite,
                            "a judge answered other than yes or no, "
                            "refused");
    D_TEST_CHECK(_suite,
                 judge);
    (void)d_test_suite_test(_suite,
                            "a pick by a name it does not have, "
                            "refused; by number, taken");
    D_TEST_CHECK(_suite,
                 pick);
    (void)d_test_suite_test(_suite,
                            "a one answered by two, refused");
    D_TEST_CHECK(_suite,
                 one);
    (void)d_test_suite_test(_suite,
                            "what a verb takes answered none, "
                            "refused");
    D_TEST_CHECK(_suite,
                 takes);
    (void)d_test_suite_test(_suite,
                            "a gloss with a word no lexicon has, "
                            "refused naming it");
    D_TEST_CHECK(_suite,
                 gloss);
    d_desc_elicit_free(form);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_names
  The names of every question a form can ask (d_desc_elicit_names), the
batch run's columns (DS42 B).
  Tests the following:
  - a verb's: the asks in elicit.def's order, the form question one a form,
    the role question one a preposition, the adjuncts' one a group
  - each once, and the count past the room given
  - a noun's, its own
  - no form, none
*/
static void
d_tests_desc_elicit_names(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*        session = d_desc_new(&dj_desc_en);
    struct dj_desc_elicit* verb    = d_desc_elicit_new(session,
                                                       dj_desc_en_elicit,
                                                       D_DESC_CATEGORY_VERB,
                                                       "carry",
                                                       NULL,
                                                       0u);
    struct dj_desc_elicit* noun    = d_desc_elicit_new(session,
                                                       dj_desc_en_elicit,
                                                       D_DESC_CATEGORY_NOUN,
                                                       "box",
                                                       NULL,
                                                       0u);
    char                   names[96][D_DESC_ELICIT_NAME] = { 0 };
    const size_t           count   = d_desc_elicit_names(verb,
                                                         names,
                                                         96u);
    size_t                 twice   = 0u;
    size_t                 at[6]   = { 96u, 96u, 96u, 96u, 96u, 96u };
    const char* const      want[6] = { "verb.forms", "verb.form.past",
                                       "verb.takes", "verb.role.at",
                                       "verb.adjuncts.where", "verb.check" };

    // each name: where the wanted ones are, and whether one is there twice
    for (size_t i = 0u;
         ( (i < count) &&
           (i < 96u) );
         ++i)
    {
        for (size_t w = 0u; w < 6u; ++w)
        {
            at[w] = (strcmp(names[i],
                            want[w]) == 0) ? i : at[w];
        }

        // each name before it, for this one
        for (size_t j = 0u; j < i; ++j)
        {
            twice += (strcmp(names[i],
                             names[j]) == 0) ? 1u : 0u;
        }
    }

    (void)d_test_suite_test(_suite,
                            "a verb's, in elicit.def's order, each kind "
                            "of question spread out");
    D_TEST_CHECK(_suite,
                 ( (count > 40u)    &&
                   (count <= 96u)   &&
                   (at[0] == 0u)    &&
                   (at[0] < at[1])  &&
                   (at[1] < at[2])  &&
                   (at[2] < at[3])  &&
                   (at[3] < at[4])  &&
                   (at[4] < at[5])  &&
                   (at[5] == count - 1u) ));

    (void)d_test_suite_test(_suite,
                            "each once, and the count past the room");
    D_TEST_CHECK(_suite,
                 ( (twice == 0u)                       &&
                   (d_desc_elicit_names(verb,
                                        NULL,
                                        0u) == count)  &&
                   (d_desc_elicit_names(verb,
                                        names,
                                        2u) == count)  &&
                   (strcmp(names[1],
                           "verb.form.s") == 0) ));

    (void)d_test_suite_test(_suite,
                            "a noun's, its own; no form, none");
    D_TEST_CHECK(_suite,
                 ( (d_desc_elicit_names(noun,
                                        names,
                                        96u) > 4u)  &&
                   (strncmp(names[0],
                            "noun.",
                            5u) == 0)               &&
                   (d_desc_elicit_names(NULL,
                                        names,
                                        96u) == 0u) ));
    d_desc_elicit_free(verb);
    d_desc_elicit_free(noun);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_elicit_check
  The check: a sentence answered otherwise than before asks its question
again; answered as before, the word is settled.
  Tests the following:
  - a sentence accepted before, left: its question asked again
  - answered the same way after, settled, with the new answer
*/
static void
d_tests_desc_elicit_check(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*                 session    = d_desc_new(&dj_desc_en);
    const char*                     script[24] = { NULL };
    struct dj_tests_desc_elicit_run run        = { 0 };
    char                            line[1024] = { 0 };
    size_t                          n          = 0u;

    memset(&run,
           0,
           sizeof(run));

    // push's answers, but the check leaves "you push" (s1), accepted before
    for (size_t k = 0; dj_internal_tests_desc_elicit_push[k] != NULL; ++k)
    {
        // each script line but the check's
        if (strncmp(dj_internal_tests_desc_elicit_push[k],
                    "verb.check=",
                    11u) != 0)
        {
            script[n++] = dj_internal_tests_desc_elicit_push[k];
        }
    }

    script[n++] = "verb.check=s2 s9 s10 s11";
    struct dj_desc_elicit* form = d_desc_elicit_new(session,
                                                    dj_desc_en_elicit,
                                                    D_DESC_CATEGORY_VERB,
                                                    "push",
                                                    NULL,
                                                    0u);

    (void)d_test_suite_test(_suite,
                            "a sentence accepted before, left: its "
                            "question asked again");

    // a form: driven to its check
    if (form != NULL)
    {
        struct dj_desc_elicit_question q        = { 0 };
        char                           why[256] = { 0 };
        int                            again    = 0;
        int                            checked  = 0;

        // each question
        while (d_desc_elicit_next(form,
                                  &q) == 1)
        {
            const char* a = d_internal_tests_desc_elicit_answer(script,
                                                                &q,
                                                                &run);

            // the check, counted
            if (strcmp(q.name,
                       "verb.check") == 0)
            {
                ++checked;
                a = "s2 s9 s10 s11";
            }

            again += ( (checked == 1) &&
                       (strcmp(q.name,
                               "verb.takes") == 0) )
                     ? 1 : 0;

            // asked again, what it takes is said: with an object alone
            a = ( (checked == 1) &&
                  (strcmp(q.name,
                          "verb.takes") == 0) )
                ? "obj"
                : a;

            // an answer refused, or a check asked too often
            if ( (d_desc_elicit_answer(form,
                                       a,
                                       why,
                                       sizeof(why)) != 0) ||
                 (checked > 2) )
            {
                break;
            }
        }

        (void)d_desc_elicit_line(form,
                                 line,
                                 sizeof(line));
        D_TEST_CHECK(_suite,
                     again == 1);

        (void)d_test_suite_test(_suite,
                                "answered the same way after, "
                                "settled, with the new answer");

        D_TEST_CHECK(_suite,
                     ( (checked == 2) &&
                       (strstr(line,
                               "frame=\"obj into>into") != NULL) ));
    }

    d_desc_elicit_free(form);
    d_desc_free(session);

    return;
}

// D_TESTS_DESC_ELICIT_LINES
//   constant: the most question lines a test's own questions hold.
#define D_TESTS_DESC_ELICIT_LINES 512

/**
 * @brief Drives a form on a noun by a script, keeping what its check asked
 *        and what the form found (its review row).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _elicit   the questions, NULL-ended.
 * @param[in]     _lemma    the noun.
 * @param[in]     _script   the script, "NAME=answer" lines, NULL-ended.
 * @param[out]    _q        the check as it was last asked.
 * @param[out]    _row      the review row.
 * @param[in]     _cap      _row's size, in bytes.
 * @return 1 when the noun was settled, every answer taken; else 0.
 */
static int
d_internal_tests_desc_elicit_checked(
    struct dj_desc*                 _session,
    const char* const*              _elicit,
    const char*                     _lemma,
    const char* const*              _script,
    struct dj_desc_elicit_question* _q,
    char*                           _row,
    size_t                          _cap
)
{
    const unsigned                  noun     = D_DESC_CATEGORY_NOUN;
    struct dj_tests_desc_elicit_run run      = { 0 };
    struct dj_desc_elicit_question  q        = { 0 };
    char                            why[256] = { 0 };
    struct dj_desc_elicit*          form     = d_desc_elicit_new(_session,
                                                                 _elicit,
                                                                 noun,
                                                                 _lemma,
                                                                 why,
                                                                 sizeof(why));
    int                             last     = -1;
    int                             taken    = 1;

    memset(_q,
           0,
           sizeof(*_q));
    _row[0] = '\0';

    // each question, answered from the script, the check kept
    while ( (form != NULL)                           &&
            (run.count < D_TESTS_DESC_ELICIT_STEPS)  &&
            ((last = d_desc_elicit_next(form,
                                        &q)) == 1) )
    {
        ++run.count;

        // the check: kept
        if (strcmp(q.name,
                   "noun.check") == 0)
        {
            *_q = q;
        }

        taken = taken &&
                (d_desc_elicit_answer(form,
                                      d_internal_tests_desc_elicit_answer(
                                          _script,
                                          &q,
                                          &run),
                                      why,
                                      sizeof(why)) == 0);
    }

    (void)d_desc_elicit_row(form,
                            _row,
                            _cap);
    d_desc_elicit_free(form);

    return ( (last == 0)  &&
             (taken)      &&
             (!run.unscripted) );
}

/*
d_tests_desc_elicit_sweep
  The check of DS97 A's sweep: a noun's constructions, each choice saying
where its word stands (DS102 A); a sentence read when its first reading puts
the word there and holds no word desc does not know, whatever its cost
(DS104 A).
  Tests the following:
  - a noun's check: its other questions' sentences, then its own 39
  - a count noun's right sentences picked: settled; those read at a cost are
    read, and what desc reads that was not said is found, with its cost,
    "some crate is here" among it (DS217 A)
  - a choice's place its first reading does not hold: read otherwise, found
  - a sentence with a word desc does not know: not read so, found
*/
static void
d_tests_desc_elicit_sweep(
    struct dj_test_suite* _suite
)
{
    static const char* const    script[] =
    {
        "noun.article=a",
        "noun.count=one",
        "noun.forms=plural",
        "noun.type=thing",
        "noun.name=no",
        "noun.gloss=a thing",
        "noun.check=s1 s3 s4 s5 s6 s7 s8 s9 s10 s11 s12 s13 s14 s15 s16 s17 "
            "s18 s19 s20 s21 s22 s23 s24 s25 s26 s27 s28 s29 s30 s31 s32 s33 "
            "s34 s35 s36 s37 s38 s39",
        NULL
    };
    static const char* const    own[] =
    {
        "noun.article=a",
        "noun.count=one",
        "noun.forms=plural",
        "noun.type=thing",
        "noun.name=no",
        "noun.gloss=a thing",
        "noun.check=s1 s3 s4 s5",
        NULL
    };
    static const char*          lines[D_TESTS_DESC_ELICIT_LINES] = { NULL };
    struct dj_desc_elicit_question q         = { 0 };
    char                           row[8192] = { 0 };
    struct dj_desc*                session   = d_desc_new(&dj_desc_en);
    size_t                         n         = 0u;
    int                            skipping  = 0;

    (void)d_test_suite_test(_suite,
                            "a noun's check: its other questions' "
                            "sentences, then its own 39");
    const int settled = d_internal_tests_desc_elicit_checked(session,
                                                             dj_desc_en_elicit,
                                                             "crate",
                                                             script,
                                                             &q,
                                                             row,
                                                             sizeof(row));
    D_TEST_CHECK(_suite,
                 ( (q.count == 42u)                     &&
                   (strcmp(q.choices[1],
                           "much crate is here") == 0)  &&
                   (strcmp(q.choices[3],
                           "the crate is here") == 0)   &&
                   (strcmp(q.choices[41],
                           "how much crate is here?") == 0) ));

    (void)d_test_suite_test(_suite,
                            "a count noun's right sentences: settled, the "
                            "costed read, what was not said found");
    D_TEST_CHECK(_suite,
                 ( (settled)                                                 &&
                   (strstr(row,
                           "desc reads: much crate is here; ") != NULL)      &&
                   (strstr(row,
                           "desc reads: crate is here (cost 1); ") != NULL)  &&
                   (strstr(row,
                           "desc reads: some crate is here; ") != NULL)      &&
                   (strstr(row,
                           "crate box") == NULL)                             &&
                   (strstr(row,
                           "with the crate") == NULL) ));

    // English's questions, the noun's check given two choices of its own
    for (size_t i = 0;
         ( (dj_desc_en_elicit[i] != NULL) &&
           (n + 3u < D_TESTS_DESC_ELICIT_LINES) );
         ++i)
    {
        // the noun's own choices left out, the test's put in their place
        if ( (skipping) &&
             (strncmp(dj_desc_en_elicit[i],
                      "choice ",
                      7u) == 0) )
        {
            continue;
        }

        skipping     = 0;
        lines[n++]   = dj_desc_en_elicit[i];

        // the noun's check: two choices of the test's
        if (strncmp(dj_desc_en_elicit[i],
                    "ask noun.check ",
                    15u) == 0)
        {
            lines[n++] = "choice held \"the {base} is here\" at "
                         "\"(obj (np {base} ...))\"";
            lines[n++] = "choice odd \"the {base} is frobbed\"";
            skipping   = 1;
        }
    }

    lines[n] = NULL;
    (void)d_test_suite_test(_suite,
                            "a place not held, and a word desc does not "
                            "know: found");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_elicit_checked(session,
                                                         lines,
                                                         "crate",
                                                         own,
                                                         &q,
                                                         row,
                                                         sizeof(row)))  &&
                   (q.count == 5u)                                      &&
                   (strstr(row,
                           "desc reads otherwise: the crate is here; ") !=
                    NULL)                                               &&
                   (strstr(row,
                           "the crate is frobbed; ") != NULL)           &&
                   (strstr(row,
                           "not said") == NULL) ));
    d_desc_free(session);

    return;
}


//==============================================================================
// 6.  A WORD IN FRENCH (DS127 A, DS161 A)
//==============================================================================

/**
 * @brief Makes a form on a word with a language's questions, drives it by a
 *        script (d_internal_tests_desc_elicit_drive), and writes its line,
 *        keeping the question of one name, where it is asked.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _elicit    the questions.
 * @param[in]     _category  the word's category.
 * @param[in]     _lemma     the word.
 * @param[in]     _script    the script, "NAME=answer" lines, NULL-ended.
 * @param[in]     _keep      the name of the question to keep.
 * @param[out]    _q         that question, zeroed where it is not asked.
 * @param[out]    _line      the form's line; "" when it could not be made.
 * @param[in]     _capacity  _line's size, in bytes.
 * @return 1 when the word was settled, every answer taken and every question
 *         scripted; else 0.
 */
static int
d_internal_tests_desc_elicit_in(
    struct dj_desc*                 _session,
    const char* const*              _elicit,
    unsigned                        _category,
    const char*                     _lemma,
    const char* const*              _script,
    const char*                     _keep,
    struct dj_desc_elicit_question* _q,
    char*                           _line,
    size_t                          _capacity
)
{
    struct dj_tests_desc_elicit_run run      = { 0 };
    struct dj_desc_elicit_question  q        = { 0 };
    char                            why[256] = { 0 };
    struct dj_desc_elicit*          form     = d_desc_elicit_new(_session,
                                                                 _elicit,
                                                                 _category,
                                                                 _lemma,
                                                                 why,
                                                                 sizeof(why));
    int                             last     = -1;
    int                             taken    = 1;

    memset(_q,
           0,
           sizeof(*_q));
    _line[0] = '\0';

    // each question, answered from the script, the one named kept
    while ( (form != NULL)                           &&
            (run.count < D_TESTS_DESC_ELICIT_STEPS)  &&
            ((last = d_desc_elicit_next(form,
                                        &q)) == 1) )
    {
        // the first asked: kept where it is the one named, as each is
        if ( (strcmp(q.name,
                     _keep) == 0) ||
             ( (run.count == 0u) &&
               (strcmp(_keep,
                       "first") == 0) ) )
        {
            *_q = q;
        }

        ++run.count;
        taken = taken &&
                (d_desc_elicit_answer(form,
                                      d_internal_tests_desc_elicit_answer(
                                          _script,
                                          &q,
                                          &run),
                                      why,
                                      sizeof(why)) == 0);
    }

    (void)d_desc_elicit_line(form,
                             _line,
                             _capacity);
    d_desc_elicit_free(form);

    return ( (last == 0)  &&
             (taken)      &&
             (!run.unscripted) );
}

/*
d_tests_desc_elicit_lines
  The lines a language's questions name its forms, what an answer sets, and
a word's other texts with (DS127 A), held to the language.
  Tests the following:
  - each read, as desc_elicit.abnf says
  - a form line of a form the language does not have, refused
  - a sets line of a flag or value the language does not have, refused, and
    one that sets a to= for a question no verb's (DS164 A)
  - a word's other text after a value the language does not have, refused
  - English's and French's questions read whole, and make a form
*/
static void
d_tests_desc_elicit_lines(
    struct dj_test_suite* _suite
)
{
    static const char* const lines[] =
    {
        "word un \"un\" f \"une\"",
        "form verb je",
        "form verb part participle",
        "ask noun.gender one \"Lequel ?\"",
        "choice m \"un {base}\"",
        "sets noun.gender m m",
        "sets verb.stative no state",
        "sets verb.takes to_de to=de",
        NULL
    };
    static const char* const no_form[] =
    {
        "form verb je",
        NULL
    };
    static const char* const no_flag[] =
    {
        "ask verb.stative judge \"Can you?\"",
        "sets verb.stative no blue",
        NULL
    };
    static const char* const no_value[] =
    {
        "word un \"un\" f \"une\"",
        NULL
    };
    static const char* const no_key[] =
    {
        "ask noun.count one \"How?\"",
        "choice one \"one {base}\"",
        "sets noun.count one to=de",
        NULL
    };
    struct dj_desc*          en       = d_desc_new(&dj_desc_en);
    struct dj_desc*          fr       = d_desc_new(&dj_desc_fr);
    char                     why[256] = { 0 };
    struct dj_desc_elicit*   verb     = d_desc_elicit_new(fr,
                                                          dj_desc_fr_elicit,
                                                          D_DESC_CATEGORY_VERB,
                                                          "glisser",
                                                          why,
                                                          sizeof(why));

    (void)d_test_suite_test(_suite,
                            "form, sets and a word's other texts read");
    D_TEST_CHECK(_suite,
                 d_desc_elicit_read(lines,
                                    why,
                                    sizeof(why)) == 0);

    (void)d_test_suite_test(_suite,
                            "a form, flag or value the language lacks, and "
                            "a to= a noun's question sets: refused");
    D_TEST_CHECK(_suite,
                 ( (d_desc_elicit_new(en,
                                      no_form,
                                      D_DESC_CATEGORY_VERB,
                                      "push",
                                      why,
                                      sizeof(why)) == NULL)        &&
                   (strstr(why,
                           "form the language does not") != NULL)  &&
                   (d_desc_elicit_new(en,
                                      no_flag,
                                      D_DESC_CATEGORY_VERB,
                                      "push",
                                      why,
                                      sizeof(why)) == NULL)        &&
                   (strstr(why,
                           "sets line") != NULL)                   &&
                   (d_desc_elicit_new(en,
                                      no_value,
                                      D_DESC_CATEGORY_VERB,
                                      "push",
                                      why,
                                      sizeof(why)) == NULL)        &&
                   (strstr(why,
                           "value") != NULL)                       &&
                   (d_desc_elicit_new(en,
                                      no_key,
                                      D_DESC_CATEGORY_NOUN,
                                      "box",
                                      why,
                                      sizeof(why)) == NULL)        &&
                   (strstr(why,
                           "to=") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "French's questions read whole, and make a "
                            "form");
    D_TEST_CHECK(_suite,
                 ( (d_desc_elicit_read(dj_desc_fr_elicit,
                                       why,
                                       sizeof(why)) == 0) &&
                   (verb != NULL) ));
    d_desc_elicit_free(verb);
    d_desc_free(fr);
    d_desc_free(en);

    return;
}

/*
d_tests_desc_elicit_french_noun
  A French noun, by French's questions (DS127 A).
  Tests the following:
  - its gender asked first, by un or une
  - the words that agree with it said in its gender, its sentences as French
    writes them: "une étoile", "de l'étoile", "l'étoile", "mon étoile"; a
    sentence two of its questions make checked once (28)
  - settled: its gender its feature, what it means its sense
*/
static void
d_tests_desc_elicit_french_noun(
    struct dj_test_suite* _suite
)
{
    static const char* const script[] =
    {
        "noun.gender=f",
        "noun.count=one",
        "noun.forms=plural",
        "noun.type=thing",
        "noun.name=no",
        "noun.means=star",
        "noun.gloss=une chose",
        "noun.check=s1 s3 s4 s5 s6 s7 s8 s9 s10 s11 s12 s13 s14 s15 s16 s17 "
            "s18 s19 s20 s21 s22 s23 s24 s25 s26 s27 s28",
        NULL
    };
    struct dj_desc*                fr        = d_desc_new(&dj_desc_fr);
    struct dj_desc_elicit_question first     = { 0 };
    struct dj_desc_elicit_question check     = { 0 };
    char                           line[512] = { 0 };
    int                            settled   = 0;

    (void)d_internal_tests_desc_elicit_in(fr,
                                          dj_desc_fr_elicit,
                                          D_DESC_CATEGORY_NOUN,
                                          "étoile",
                                          script,
                                          "first",
                                          &first,
                                          line,
                                          sizeof(line));
    settled = d_internal_tests_desc_elicit_in(fr,
                                              dj_desc_fr_elicit,
                                              D_DESC_CATEGORY_NOUN,
                                              "étoile",
                                              script,
                                              "noun.check",
                                              &check,
                                              line,
                                              sizeof(line));

    (void)d_test_suite_test(_suite,
                            "its gender asked first, by un or une");
    D_TEST_CHECK(_suite,
                 ( (strcmp(first.name,
                           "noun.gender") == 0)  &&
                   (first.count == 2u)           &&
                   (strcmp(first.choices[1],
                           "une étoile est ici") == 0) ));

    (void)d_test_suite_test(_suite,
                            "its sentences in its gender, as French writes "
                            "them");
    D_TEST_CHECK(_suite,
                 ( (check.count == 28u)                   &&
                   (strcmp(check.choices[0],
                           "il y a une étoile") == 0)     &&
                   (strcmp(check.choices[1],
                           "il y a de l'étoile") == 0)    &&
                   (strcmp(check.choices[3],
                           "l'étoile est ici") == 0)      &&
                   (strcmp(check.choices[15],
                           "cette étoile est ici") == 0)  &&
                   (strcmp(check.choices[17],
                           "mon étoile est ici") == 0)    &&
                   (strcmp(check.choices[27],
                           "combien d'étoiles sont ici ?") == 0) ));

    (void)d_test_suite_test(_suite,
                            "settled: its gender, and what it means");
    D_TEST_CHECK(_suite,
                 ( (settled)                       &&
                   (strncmp(line,
                            "noun étoile f ",
                            15u) == 0)             &&
                   (strstr(line,
                           "sense=star") != NULL)  &&
                   (strstr(line,
                           "plural=") == NULL) ));
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_elicit_french_verb
  A French verb, by French's questions (DS127 A).
  Tests the following:
  - its forms asked in each person, the future, the participle and the
    subjunctive, as French writes them: "j'irai" for "je irai"
  - each form typed that the rules do not make, listed, and those they do
    (je and tu, "bois") not; a state and être, its flags
  - a phrase's preposition in its frame by what it means: "dans", in
  - the phrases any verb may take that it was not said with, refused, each by
    what it means: "avant" taken, "devant" not, and before is not (DS221 A)
*/
static void
d_tests_desc_elicit_french_verb(
    struct dj_test_suite* _suite
)
{
    static const char* const script[] =
    {
        "verb.forms=fje",
        "verb.form.je=bois",
        "verb.form.tu=bois",
        "verb.form.il=boit",
        "verb.form.nous=buvons",
        "verb.form.vous=buvez",
        "verb.form.ils=boivent",
        "verb.form.participle=bu",
        "verb.form.sje=boive",
        "verb.form.snous=buvions",
        "verb.takes=bare obj",
        "verb.preps=",
        "verb.adjuncts.where=dans",
        "verb.role.dans=into",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=pendant avant",
        "verb.adjuncts.manner=avec sans pour",
        "verb.aux=etre",
        "verb.stative=no",
        "verb.passive=yes",
        "verb.subject=person",
        "verb.object=thing",
        "verb.means=drink",
        "verb.gloss=une chose",
        "verb.check=s1 s2",
        NULL
    };
    struct dj_desc*                fr         = d_desc_new(&dj_desc_fr);
    struct dj_desc_elicit_question forms      = { 0 };
    char                           line[1024] = { 0 };
    const int                      settled    =
        d_internal_tests_desc_elicit_in(fr,
                                        dj_desc_fr_elicit,
                                        D_DESC_CATEGORY_VERB,
                                        "boire",
                                        script,
                                        "verb.forms",
                                        &forms,
                                        line,
                                        sizeof(line));

    (void)d_test_suite_test(_suite,
                            "its forms in each person, tense and mood "
                            "asked, as French writes them");
    D_TEST_CHECK(_suite,
                 ( (forms.count == 10u)  &&
                   (strcmp(forms.choice_names[6],
                           "fje") == 0)  &&
                   (strcmp(forms.choices[6],
                           "demain, je boirai") == 0) ));

    (void)d_test_suite_test(_suite,
                            "each form typed the rules do not make listed; "
                            "a state and être, flags; dans as in; what it "
                            "does not take, refused");
    D_TEST_CHECK(_suite,
                 ( (settled)                                &&
                   (strncmp(line,
                            "verb boire state unaccusative il=boit ",
                            38u) == 0)                      &&
                   (strstr(line,
                           " je=") == NULL)                 &&
                   (strstr(line,
                           " tu=") == NULL)                 &&
                   (strstr(line,
                           "nous=buvons ") != NULL)         &&
                   (strstr(line,
                           "ils=boivent ") != NULL)         &&
                   (strstr(line,
                           "participle=bu ") != NULL)       &&
                   (strstr(line,
                           "sje=boive ") != NULL)           &&
                   (strstr(line,
                           "sense=drink") != NULL)          &&
                   (strstr(line,
                           "in>into") != NULL)              &&
                   (strstr(line,
                           "refuses=\"at on under behind near "
                           "between among around "
                           "after until since\"") != NULL)  &&
                   (strstr(line,
                           "dans") == NULL) ));
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_elicit_french_aspirate
  A French noun that begins with an aspirate h, by French's questions (DS161
A).
  Tests the following:
  - its aspirate asked after its gender, each choice said as its answer
    would have it: "la hache est ici", "l'hache est ici"
  - its sentences said with nothing elided before it: "de la hache", "sa
    hache"; settled with the flag
  - a noun that begins with no h not asked it (étoile, above: every question
    scripted)
  - an asked line of a question the file does not ask, or of one the form
    asks of every word: refused
*/
static void
d_tests_desc_elicit_french_aspirate(
    struct dj_test_suite* _suite
)
{
    static const char* const script[] =
    {
        "noun.gender=f",
        "noun.aspirate=yes",
        "noun.count=one",
        "noun.forms=plural",
        "noun.type=thing",
        "noun.name=no",
        "noun.means=axe",
        "noun.gloss=une chose",
        "noun.check=s1 s3 s4 s5 s6 s7 s8 s9 s10 s11 s12 s13 s14 s15 s16 s17 "
            "s18 s19 s20 s21 s22 s23 s24 s25 s26 s27 s28",
        NULL
    };
    static const char* const no_ask[] =
    {
        "asked noun.aspirate begins \"h\"",
        NULL
    };
    static const char* const needed[] =
    {
        "ask noun.check pick \"Lesquelles ?\"",
        "asked noun.check begins \"h\"",
        NULL
    };
    struct dj_desc*                fr        = d_desc_new(&dj_desc_fr);
    struct dj_desc_elicit_question aspirate  = { 0 };
    struct dj_desc_elicit_question check     = { 0 };
    char                           line[512] = { 0 };
    char                           why[256]  = { 0 };
    int                            settled   = 0;

    (void)d_internal_tests_desc_elicit_in(fr,
                                          dj_desc_fr_elicit,
                                          D_DESC_CATEGORY_NOUN,
                                          "hache",
                                          script,
                                          "noun.aspirate",
                                          &aspirate,
                                          line,
                                          sizeof(line));
    settled = d_internal_tests_desc_elicit_in(fr,
                                              dj_desc_fr_elicit,
                                              D_DESC_CATEGORY_NOUN,
                                              "hache",
                                              script,
                                              "noun.check",
                                              &check,
                                              line,
                                              sizeof(line));

    (void)d_test_suite_test(_suite,
                            "its aspirate asked, each choice said as its "
                            "answer would have it");
    D_TEST_CHECK(_suite,
                 ( (aspirate.count == 2u)             &&
                   (strcmp(aspirate.choices[0],
                           "la hache est ici") == 0)  &&
                   (strcmp(aspirate.choices[1],
                           "l'hache est ici") == 0) ));

    (void)d_test_suite_test(_suite,
                            "nothing elided before it; settled with the "
                            "flag");
    D_TEST_CHECK(_suite,
                 ( (settled)                            &&
                   (check.count == 28u)                 &&
                   (strcmp(check.choices[1],
                           "il y a de la hache") == 0)  &&
                   (strcmp(check.choices[3],
                           "la hache est ici") == 0)    &&
                   (strcmp(check.choices[18],
                           "sa hache est ici") == 0)    &&
                   (strncmp(line,
                            "noun hache aspirate f ",
                            22u) == 0) ));

    (void)d_test_suite_test(_suite,
                            "an asked line of no question, or of one asked "
                            "of every word: refused");
    D_TEST_CHECK(_suite,
                 ( (d_desc_elicit_new(fr,
                                      no_ask,
                                      D_DESC_CATEGORY_NOUN,
                                      "hache",
                                      why,
                                      sizeof(why)) == NULL)    &&
                   (strstr(why,
                           "question the file asks") != NULL)  &&
                   (d_desc_elicit_new(fr,
                                      needed,
                                      D_DESC_CATEGORY_NOUN,
                                      "hache",
                                      why,
                                      sizeof(why)) == NULL)    &&
                   (strstr(why,
                           "of every word") != NULL) ));
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_elicit_french_to
  A French verb's infinitive, after the word its takes answer says, by
French's questions (DS164 A), and its object, le or lui (DS168 A).
  Tests the following:
  - the takes question offers it bare, after de and after à: "vous tentez
    arrêter", "vous tentez d'arrêter", "vous tentez à arrêter", and with an
    object, le or lui: "vous l'osez d'arrêter", "vous lui osez d'arrêter"
  - its line settled with the to= its answer's sets line gives: to=de where
    it takes an object or an infinitive after de; to=à where it takes an
    object and an infinitive after à; none where it takes the infinitive
    bare; and obj=to where its object is lui
*/
static void
d_tests_desc_elicit_french_to(
    struct dj_test_suite* _suite
)
{
    static const char* const de[] =
    {
        "verb.forms=je tu il nous vous ils fje participle sje snous",
        "verb.takes=obj to_de",
        "verb.preps=",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.object=thing",
        "verb.subject=person",
        "verb.aux=avoir",
        "verb.stative=yes",
        "verb.passive=yes",
        "verb.gloss=une chose",
        "verb.means=attempt",
        "verb.check=s2 s5",
        NULL
    };
    static const char* const a[] =
    {
        "verb.forms=je tu il nous vous ils fje participle sje snous",
        "verb.takes=obj obj+to_a",
        "verb.preps=",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.object=person",
        "verb.subject=person",
        "verb.aux=avoir",
        "verb.stative=yes",
        "verb.passive=yes",
        "verb.gloss=une chose",
        "verb.means=assist",
        "verb.check=s2 s11",
        NULL
    };
    static const char* const bare[] =
    {
        "verb.forms=je tu il nous vous ils fje participle sje snous",
        "verb.takes=to",
        "verb.preps=",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.subject=person",
        "verb.aux=avoir",
        "verb.stative=yes",
        "verb.passive=no",
        "verb.gloss=une chose",
        "verb.means=dare",
        "verb.check=s4",
        NULL
    };
    static const char* const given[] =
    {
        "verb.forms=je tu il nous vous ils fje participle sje snous",
        "verb.takes=obj obj_to+to_de",
        "verb.preps=",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.object=thing",
        "verb.subject=person",
        "verb.aux=avoir",
        "verb.stative=yes",
        "verb.passive=yes",
        "verb.gloss=une chose",
        "verb.means=grant",
        "verb.check=s2 s12",
        NULL
    };
    struct dj_desc*                fr          = d_desc_new(&dj_desc_fr);
    struct dj_desc_elicit_question takes       = { 0 };
    char                           line[4][512];
    int                            settled[4]  = { 0, 0, 0, 0 };

    settled[0] = d_internal_tests_desc_elicit_in(fr,
                                                 dj_desc_fr_elicit,
                                                 D_DESC_CATEGORY_VERB,
                                                 "tenter",
                                                 de,
                                                 "verb.takes",
                                                 &takes,
                                                 line[0],
                                                 sizeof(line[0]));
    settled[1] = d_internal_tests_desc_elicit_in(fr,
                                                 dj_desc_fr_elicit,
                                                 D_DESC_CATEGORY_VERB,
                                                 "seconder",
                                                 a,
                                                 "verb.takes",
                                                 &takes,
                                                 line[1],
                                                 sizeof(line[1]));
    settled[3] = d_internal_tests_desc_elicit_in(fr,
                                                 dj_desc_fr_elicit,
                                                 D_DESC_CATEGORY_VERB,
                                                 "accorder",
                                                 given,
                                                 "verb.takes",
                                                 &takes,
                                                 line[3],
                                                 sizeof(line[3]));
    settled[2] = d_internal_tests_desc_elicit_in(fr,
                                                 dj_desc_fr_elicit,
                                                 D_DESC_CATEGORY_VERB,
                                                 "oser",
                                                 bare,
                                                 "verb.takes",
                                                 &takes,
                                                 line[2],
                                                 sizeof(line[2]));

    (void)d_test_suite_test(_suite,
                            "the takes question offers the infinitive bare, "
                            "after de and after à");
    D_TEST_CHECK(_suite,
                 ( (takes.count == 17u)                    &&
                   (strcmp(takes.choice_names[4],
                           "to_de") == 0)                  &&
                   (strcmp(takes.choices[3],
                           "vous osez arrêter") == 0)      &&
                   (strcmp(takes.choices[4],
                           "vous osez d'arrêter") == 0)    &&
                   (strcmp(takes.choices[5],
                           "vous osez à arrêter") == 0)    &&
                   (strcmp(takes.choices[9],
                           "vous l'osez d'arrêter") == 0)  &&
                   (strcmp(takes.choice_names[11],
                           "obj_to+to_de") == 0)           &&
                   (strcmp(takes.choices[11],
                           "vous lui osez d'arrêter") == 0) ));

    (void)d_test_suite_test(_suite,
                            "its line settled with the to= its answer "
                            "gives: de, à, or none; and obj=to where its "
                            "object is lui");
    D_TEST_CHECK(_suite,
                 ( (settled[0])                            &&
                   (strstr(line[0],
                           " frame=to ") != NULL)          &&
                   (strstr(line[0],
                           " to=de") != NULL)              &&
                   (strstr(line[0],
                           "obj=") == NULL)                &&
                   (settled[1])                            &&
                   (strstr(line[1],
                           "frame=\"obj to?\" ") != NULL)  &&
                   (strstr(line[1],
                           " to=à") != NULL)               &&
                   (strstr(line[1],
                           "obj=") == NULL)                &&
                   (settled[2])                            &&
                   (strstr(line[2],
                           " frame=to") != NULL)           &&
                   (strstr(line[2],
                           "to=") == NULL)                 &&
                   (settled[3])                            &&
                   (strstr(line[3],
                           "frame=\"obj to?\" ") != NULL)  &&
                   (strstr(line[3],
                           " to=de obj=to") != NULL) ));
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_elicit_french_se
  A French verb said with its subject's own pronoun, by French's questions
(DS186 A).
  Tests the following:
  - the takes question offers it, "vous vous osez", "vous vous osez
    d'arrêter", "vous vous osez à arrêter"
  - its line settled with se=yes where people take it with the pronoun
    alone, and the to= their infinitive's says; with se=intr where they take
    an object said without it too
  - a verb settled with neither keeps no se=
*/
static void
d_tests_desc_elicit_french_se(
    struct dj_test_suite* _suite
)
{
    static const char* const always[] =
    {
        "verb.forms=je tu il nous vous ils fje participle sje snous",
        "verb.takes=se se+to_de",
        "verb.preps=",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.subject=person",
        "verb.aux=etre",
        "verb.stative=no",
        "verb.passive=no",
        "verb.gloss=une chose",
        "verb.means=hurry",
        "verb.check=s15 s16",
        NULL
    };
    static const char* const intr[] =
    {
        "verb.forms=je tu il nous vous ils fje participle sje snous",
        "verb.takes=obj se se+to_a",
        "verb.preps=",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.object=person",
        "verb.subject=person",
        "verb.aux=avoir",
        "verb.stative=no",
        "verb.passive=yes",
        "verb.gloss=une chose",
        "verb.means=train",
        "verb.check=s2 s15 s17",
        NULL
    };
    static const char* const none[] =
    {
        "verb.forms=je tu il nous vous ils fje participle sje snous",
        "verb.takes=obj",
        "verb.preps=",
        "verb.adjuncts.where=none",
        "verb.adjuncts.apart=none",
        "verb.adjuncts.when=none",
        "verb.adjuncts.manner=none",
        "verb.object=thing",
        "verb.subject=person",
        "verb.aux=avoir",
        "verb.stative=no",
        "verb.passive=yes",
        "verb.gloss=une chose",
        "verb.means=wash",
        "verb.check=s2",
        NULL
    };
    struct dj_desc*                fr          = d_desc_new(&dj_desc_fr);
    struct dj_desc_elicit_question takes       = { 0 };
    char                           line[3][512];
    int                            settled[3]  = { 0, 0, 0 };

    settled[0] = d_internal_tests_desc_elicit_in(fr,
                                                 dj_desc_fr_elicit,
                                                 D_DESC_CATEGORY_VERB,
                                                 "dépêcher",
                                                 always,
                                                 "verb.takes",
                                                 &takes,
                                                 line[0],
                                                 sizeof(line[0]));
    settled[1] = d_internal_tests_desc_elicit_in(fr,
                                                 dj_desc_fr_elicit,
                                                 D_DESC_CATEGORY_VERB,
                                                 "entraîner",
                                                 intr,
                                                 "verb.takes",
                                                 &takes,
                                                 line[1],
                                                 sizeof(line[1]));
    settled[2] = d_internal_tests_desc_elicit_in(fr,
                                                 dj_desc_fr_elicit,
                                                 D_DESC_CATEGORY_VERB,
                                                 "laver",
                                                 none,
                                                 "verb.takes",
                                                 &takes,
                                                 line[2],
                                                 sizeof(line[2]));

    (void)d_test_suite_test(_suite,
                            "the takes question offers the verb with its "
                            "subject's own pronoun");
    D_TEST_CHECK(_suite,
                 ( (takes.count == 17u)                        &&
                   (strcmp(takes.choice_names[14],
                           "se") == 0)                         &&
                   (strcmp(takes.choices[14],
                           "vous vous lavez") == 0)            &&
                   (strcmp(takes.choice_names[15],
                           "se+to_de") == 0)                   &&
                   (strcmp(takes.choices[15],
                           "vous vous lavez d'arrêter") == 0)  &&
                   (strcmp(takes.choices[16],
                           "vous vous lavez à arrêter") == 0) ));

    (void)d_test_suite_test(_suite,
                            "its line settled with se=yes, or se=intr where "
                            "an object is said without the pronoun too");
    D_TEST_CHECK(_suite,
                 ( (settled[0])                       &&
                   (strstr(line[0],
                           " to=de se=yes") != NULL)  &&
                   (settled[1])                       &&
                   (strstr(line[1],
                           " to=à se=intr") != NULL)  &&
                   (settled[2])                       &&
                   (strstr(line[2],
                           " se=") == NULL) ));
    d_desc_free(fr);

    return;
}

/*
d_tests_desc_elicit_french_place
  A French adjective's place before its noun or after it, by French's
questions (DS161 A).
  Tests the following:
  - its place asked: "un joli nombre", "un nombre joli"; its aspirate not,
    as it begins with no h
  - its place kept in the review row, as answered, and in no field
*/
static void
d_tests_desc_elicit_french_place(
    struct dj_test_suite* _suite
)
{
    static const char* const script[] =
    {
        "adj.complements=none",
        "adj.forms=f plural fplural",
        "adj.place=before",
        "adj.grade=very",
        "adj.means=pretty",
        "adj.gloss=une chose",
        "adj.check=s1 s2 s3 s4 s5 s6 s7",
        NULL
    };
    struct dj_desc*                 fr        = d_desc_new(&dj_desc_fr);
    struct dj_desc_elicit_question  place     = { 0 };
    struct dj_tests_desc_elicit_run run       = { 0 };
    char                            line[512] = { 0 };
    char                            row[4096] = { 0 };
    char                            why[256]  = { 0 };
    const int                       settled   =
        d_internal_tests_desc_elicit_in(fr,
                                        dj_desc_fr_elicit,
                                        D_DESC_CATEGORY_ADJ,
                                        "joli",
                                        script,
                                        "adj.place",
                                        &place,
                                        line,
                                        sizeof(line));
    struct dj_desc_elicit*          form      =
        d_desc_elicit_new(fr,
                          dj_desc_fr_elicit,
                          D_DESC_CATEGORY_ADJ,
                          "joli",
                          why,
                          sizeof(why));

    d_internal_tests_desc_elicit_drive(form,
                                       script,
                                       &run);
    (void)d_desc_elicit_row(form,
                            row,
                            sizeof(row));
    d_desc_elicit_free(form);

    (void)d_test_suite_test(_suite,
                            "its place asked; its aspirate not");
    D_TEST_CHECK(_suite,
                 ( (settled)                        &&
                   (place.count == 2u)              &&
                   (strcmp(place.choices[0],
                           "un joli nombre") == 0)  &&
                   (strcmp(place.choices[1],
                           "un nombre joli") == 0)  &&
                   (strstr(run.asked,
                           "adj.aspirate") == NULL) ));

    (void)d_test_suite_test(_suite,
                            "its place kept in the review row, in no field");
    D_TEST_CHECK(_suite,
                 ( (strstr(row,
                           "adj.place\tbefore") != NULL) &&
                   (strncmp(line,
                            "adj joli sense=pretty ",
                            22u) == 0) ));
    d_desc_free(fr);

    return;
}


//==============================================================================
// 7.  THE SECTION
//==============================================================================

/*
d_tests_desc_elicit
  section: the word form, block by block.
  - d_tests_desc_elicit_questions
  - d_tests_desc_elicit_verb
  - d_tests_desc_elicit_frames
  - d_tests_desc_elicit_needed
  - d_tests_desc_elicit_forms
  - d_tests_desc_elicit_roles
  - d_tests_desc_elicit_perfect
  - d_tests_desc_elicit_nouns
  - d_tests_desc_elicit_sense
  - d_tests_desc_elicit_adj_adv
  - d_tests_desc_elicit_answers
  - d_tests_desc_elicit_check
  - d_tests_desc_elicit_sweep
  - d_tests_desc_elicit_names
  - d_tests_desc_elicit_lines
  - d_tests_desc_elicit_french_noun
  - d_tests_desc_elicit_french_verb
  - d_tests_desc_elicit_french_aspirate
  - d_tests_desc_elicit_french_place
*/
void
d_tests_desc_elicit(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_elicit");
    d_tests_desc_elicit_questions(_suite);
    d_tests_desc_elicit_verb(_suite);
    d_tests_desc_elicit_frames(_suite);
    d_tests_desc_elicit_after_object(_suite);
    d_tests_desc_elicit_needed(_suite);
    d_tests_desc_elicit_forms(_suite);
    d_tests_desc_elicit_roles(_suite);
    d_tests_desc_elicit_perfect(_suite);
    d_tests_desc_elicit_nouns(_suite);
    d_tests_desc_elicit_sense(_suite);
    d_tests_desc_elicit_adj_adv(_suite);
    d_tests_desc_elicit_answers(_suite);
    d_tests_desc_elicit_check(_suite);
    d_tests_desc_elicit_sweep(_suite);
    d_tests_desc_elicit_names(_suite);
    d_tests_desc_elicit_lines(_suite);
    d_tests_desc_elicit_french_noun(_suite);
    d_tests_desc_elicit_french_verb(_suite);
    d_tests_desc_elicit_french_aspirate(_suite);
    d_tests_desc_elicit_french_place(_suite);
    d_tests_desc_elicit_french_to(_suite);
    d_tests_desc_elicit_french_se(_suite);

    return;
}
