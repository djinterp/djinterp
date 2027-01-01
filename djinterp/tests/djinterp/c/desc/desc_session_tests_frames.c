/*******************************************************************************
* djinterp [desc]                                    desc_session_tests_frames.c
*
*   desc's verb frames tested (DS26 A to DS28 A; L31 B, L32 B, L59 B): a
* verb's frame= fields read, refused and written back, and its to= (DS164
* A), se= (DS170 A) and obj= (DS168 A);
* adjunct lines, and a line of a keyword alone; readings held to a verb's
* frames, a phrase in its frame's role, an adjunct at its cost, a complement
* taken or needed, and why a sentence nothing reads did not; a relative
* clause's verb and its phrases; roles written as frames mark them, and read
* back; the lookups a session keeps, dropped once a layer changes; the
* stack's frames; and how many phrases a frame may list, as the knob and a
* lexicon's own limit say (DS67 A).
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_frames.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // the engine
#include "../../../../inc/djinterp/c/desc/desc_pack.h"                  // packs
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // English
#include "../../../../inc/djinterp/c/string_fn.h"  // d_strncpy_s
#include "../../../../inc/djinterp/c/container/stack/min_stack_desc.h"  // stack


//==============================================================================
// 1.  HELPERS
//==============================================================================

// dj_internal_tests_desc_frames_words
//   constant: verbs with frames, each with the core's forms where the core
// has the verb, and the nouns they are said with: put a phrase's role by its
// preposition, set one by a role that is no preposition (L59 B), sleep none,
// carry an object or none, say a clause with that, want one with to, keep an
// object; stay none and refuse "near", hide an object and refuse "by" and
// "near" (DS37 A); seem "to" and a verb, or a "like" phrase it needs, and
// never nothing (DS79 A); and stash, a verb with no frames at all, which no
// core verb is since V1 gave each its frames (DS28 A, DS71 B).
static const char* const dj_internal_tests_desc_frames_words =
    "verb put past=put frame=\"obj onto>onto on>onto into>into in>into\"\n"
    "verb seem frame=to frame=like>like!\n"
    "verb set past=set frame=\"obj on>surface in>inside\"\n"
    "verb sleep past=slept frame=\"\"\n"
    "verb carry frame=\"obj?\"\n"
    "verb say past=said frame=that\n"
    "verb want frame=to\n"
    "verb keep past=kept frame=obj\n"
    "verb stay frame=\"\" refuses=near\n"
    "verb hide past=hid participle=hidden frame=obj refuses=\"by near\"\n"
    "verb stash\n"
    "noun shelf plural=shelves\n";

/**
 * @brief Reads a sentence: its first reading's meaning, written, and its
 *        penalty.
 *
 * @param[in,out] _session   the session that reads it.
 * @param[in]     _text      the sentence.
 * @param[out]    _out       the meaning; where nothing reads, the report's
 *                           message.
 * @param[in]     _capacity  _out's size, in bytes.
 * @param[out]    _penalty   the reading's penalty; 0 where nothing reads.
 * @return D_DESC_OK; else the reading's status, D_DESC_NO_READING where it read
 *         to nothing.
 */
static int
d_internal_tests_desc_frames_read(
    struct dj_desc* _session,
    const char*     _text,
    char*           _out,
    size_t          _capacity,
    unsigned*       _penalty
)
{
    struct dj_desc_report report = { 0 };

    _out[0]   = '\0';
    *_penalty = 0u;

    const int status = d_desc_read(_session,
                                   _text,
                                   strlen(_text),
                                   &report);

    // no reading: why
    if ( (status != D_DESC_OK) ||
         (report.count == 0u) )
    {
        (void)d_strncpy_s(_out,
                          _capacity,
                          report.message,
                          _capacity - 1u);

        return (status != D_DESC_OK) ? status : D_DESC_NO_READING;
    }

    *_penalty = report.readings[0].penalty;
    (void)d_desc_term_write(_session,
                            report.readings[0].meaning,
                            _out,
                            _capacity);

    return D_DESC_OK;
}

/**
 * @brief Writes a lexicon line of a verb, drop, whose frame lists _n phrases,
 *        or whose refuses= names _n prepositions, each a distinct pair of
 *        letters: frame="aa>aa ab>ab ...", refuses="aa ab ..." (DS67 A).
 *
 * @param[out] _out       the line, its end written.
 * @param[in]  _capacity  _out's size, in bytes.
 * @param[in]  _n         how many, to 676.
 * @param[in]  _refuses   1 for refuses=, 0 for frame=.
 * @return the line's length; _capacity or more where it was cut.
 */
static size_t
d_internal_tests_desc_frames_wide(
    char*    _out,
    size_t   _capacity,
    unsigned _n,
    int      _refuses
)
{
    size_t at = (size_t)snprintf(_out,
                                 _capacity,
                                 "verb drop %s=\"",
                                 (_refuses != 0) ? "refuses" : "frame");

    // each pair of letters, a phrase or a word
    for (unsigned i = 0u;
         ( (i < _n) &&
           (at < _capacity) );
         ++i)
    {
        const char a = (char)('a' + (char)(i / 26u));
        const char b = (char)('a' + (char)(i % 26u));

        at += (size_t)snprintf(_out + at,
                               _capacity - at,
                               (_refuses != 0) ? "%s%c%c" : "%s%c%c>%c%c",
                               (i != 0u) ? " " : "",
                               a,
                               b,
                               a,
                               b);
    }

    // its closing quote, where there is room
    if (at < _capacity)
    {
        at += (size_t)snprintf(_out + at,
                               _capacity - at,
                               "\"\n");
    }

    return at;
}

/**
 * @brief Whether a lexicon line loads into a new lexicon whose frames may list
 *        _limit phrases; where it does not, whether the reason holds _why.
 *
 * @param[in] _line   the line.
 * @param[in] _limit  the lexicon's limit; 0 for the knob.
 * @param[in] _why    a part of the reason a line refused must give, or NULL
 *                    for a line that must load.
 * @return 1 when it does as it must, else 0.
 */
static int
d_internal_tests_desc_frames_loads(
    const char* _line,
    unsigned    _limit,
    const char* _why
)
{
    struct dj_desc_lexicon* lexicon = d_desc_lexicon_new(&dj_desc_en,
                                                         "limit");
    char                    why[256] = { 0 };
    int                     line = -1;

    // a limit the lexicon takes, and the line read
    if (d_desc_lexicon_set_frame_phrases(lexicon,
                                         _limit) == 0)
    {
        line = d_desc_lexicon_load(lexicon,
                                   _line,
                                   strlen(_line),
                                   why,
                                   sizeof(why));
    }

    const size_t count = d_desc_lexicon_count(lexicon);

    d_desc_lexicon_free(lexicon);

    return (_why == NULL) ? ( (line == 0) &&
                              (count == 1u) )
                          : ( (line == 1)    &&
                              (count == 0u)  &&
                              (strstr(why,
                                      _why) != NULL) );
}

/**
 * @brief Reads a sentence, says its first reading, and reads that.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence.
 * @param[out]    _said      the first reading, said; "" when nothing reads.
 * @param[in]     _capacity  _said's size, in bytes.
 * @return 1 when both read to the same meaning; else 0.
 */
static int
d_internal_tests_desc_frames_back(
    struct dj_desc* _session,
    const char*     _text,
    char*           _said,
    size_t          _capacity
)
{
    char       first[512] = { 0 };
    char       again[512] = { 0 };
    unsigned   penalty = 0u;
    struct dj_desc_report report = { 0 };

    _said[0] = '\0';

    // a sentence that does not read
    if ( (d_desc_read(_session,
                      _text,
                      strlen(_text),
                      &report) != D_DESC_OK) ||
         (report.count == 0u) )
    {
        return 0;
    }

    (void)d_desc_term_write(_session,
                            report.readings[0].meaning,
                            first,
                            sizeof(first));

    // a meaning that cannot be said
    if (d_desc_say(_session,
                   report.readings[0].meaning,
                   NULL,
                   _said,
                   _capacity) == 0u)
    {
        return 0;
    }

    return ( (d_internal_tests_desc_frames_read(_session,
                                                _said,
                                                again,
                                                sizeof(again),
                                                &penalty) == D_DESC_OK) &&
             (strcmp(first,
                     again) == 0) );
}

/**
 * @brief A session of English that reads through a lexicon of the verbs with
 *        frames (dj_internal_tests_desc_frames_words).
 *
 * @param[out] _words  the lexicon, which the caller frees after the session;
 *                     NULL when either could not be made.
 * @return the session, which the caller frees; NULL when either could not be
 *         made.
 */
static struct dj_desc*
d_internal_tests_desc_frames_session(
    struct dj_desc_lexicon** _words
)
{
    struct dj_desc* session = d_desc_new(&dj_desc_en);

    *_words = d_desc_lexicon_new(&dj_desc_en,
                                 "frames");

    // no session, no words, or words that do not load
    if ( (session == NULL)              ||
         (*_words == NULL)              ||
         (d_desc_lexicon_load(*_words,
                              dj_internal_tests_desc_frames_words,
                              strlen(dj_internal_tests_desc_frames_words),
                              NULL,
                              0) != 0)  ||
         (d_desc_use(session,
                     *_words) != D_DESC_OK) )
    {
        d_desc_free(session);
        d_desc_lexicon_free(*_words);
        *_words = NULL;

        return NULL;
    }

    return session;
}


//==============================================================================
// 2.  A VERB'S FRAMES IN ITS LEXICON
//==============================================================================

// dj_tests_desc_frame_refusal
//   struct: a lexicon line refused for its frame, and why.
struct dj_tests_desc_frame_refusal
{
    const char*   line;  // the line
    const char*   why;   // a part of the reason
};

// dj_internal_tests_desc_frame_refusals
//   constant: frame= fields a lexicon refuses: on a word that is no verb, an
// empty value unquoted, a complement twice, a preposition twice, "|" (which a
// lexicon keeps between frames), an item no frame has, and a "!" anywhere but
// after a phrase's role, once (DS79 A); refuses= fields (DS37 A): on a word
// that is no verb, twice on a line, a preposition twice, none, and one not
// lower case; to= fields (DS164 A): on a word that is no verb, twice on a
// line, empty, quoted or not, two words, and one not lower case; and se=
// fields (DS170 A): on a word that is no verb, twice on a line, neither yes
// nor intr, and empty; and obj= fields (DS168 A): on a word that is no
// verb, twice on a line, and not to. Lines past a limit are the knob's
// tests' (d_tests_desc_frames_limit).
static const struct dj_tests_desc_frame_refusal
    dj_internal_tests_desc_frame_refusals[] =
{
    { "noun box frame=obj",                       "a frame is a verb's" },
    { "verb drop frame=",                         "not a frame" },
    { "verb drop frame=\"obj obj\"",              "not a frame" },
    { "verb drop frame=\"on>onto on>upon\"",      "not a frame" },
    { "verb drop frame=\"obj|that\"",             "not a frame" },
    { "verb drop frame=what",                     "not a frame" },
    { "verb drop frame=on>onto!!",                "not a frame" },
    { "verb drop frame=on>!",                     "not a frame" },
    { "verb drop frame=!on>onto",                 "not a frame" },
    { "verb drop frame=obj!",                     "not a frame" },
    { "noun box refuses=at",                      "refuses= is a verb's" },
    { "verb drop refuses=at refuses=in",          "refuses= is given once" },
    { "verb drop refuses=\"at at\"",              "not a list of prep" },
    { "verb drop refuses=\"\"",                   "not a list of prep" },
    { "verb drop refuses=\" \"",                  "not a list of prep" },
    { "verb drop refuses=At",                     "not a list of prep" },
    { "noun box to=de",                           "to= is a verb's" },
    { "verb drop to=de to=a",                     "to= is given once" },
    { "verb drop to=",                            "not a word" },
    { "verb drop to=\"\"",                        "not a word" },
    { "verb drop to=\"de la\"",                   "not a word" },
    { "verb drop to=De",                          "not a word" },
    { "noun box se=yes",                          "se= is a verb's" },
    { "verb drop se=yes se=intr",                 "se= is given once" },
    { "verb drop se=no",                          "se= is yes or intr" },
    { "verb drop se=",                            "se= is yes or intr" },
    { "noun box obj=to",                          "obj= is a verb's" },
    { "verb drop obj=to obj=to",                  "obj= is given once" },
    { "verb drop obj=from",                       "obj= is to" }
};

/*
d_tests_desc_frames_lexicon
  A verb's frames in its lexicon line (DS26 A), and its refuses= (DS37 A) and
to= (DS164 A).
  Tests the following:
  - frame=, refuses=, to=, se= and obj= read, kept, and written back as
    they were
  - refuses= kept one space apart, however it was spaced
  - frame=, refuses=, to=, se= and obj= refused, saying why, and nothing
    added
*/
static void
d_tests_desc_frames_lexicon(
    struct dj_test_suite* _suite
)
{
    static const char* const lines =
        "verb allow frame=\"obj to?\" to=de obj=to\n"
        "verb call frame=\"obj? as?\" frame=obj\n"
        "verb hold past=held frame=obj\n"
        "verb push frame=\"obj? onto>onto on>onto to>onto\"\n"
        "verb remember frame=to? to=de se=yes\n"
        "verb rest se=intr\n"
        "verb seem frame=to frame=like>like!\n"
        "verb stay frame=\"\" refuses=near\n"
        "verb try frame=to? to=de\n"
        "verb wait frame=\"\" refuses=\"at during\"\n";
    struct dj_desc_lexicon* lexicon = d_desc_lexicon_new(&dj_desc_en,
                                                         "frames");
    char                    out[512] = { 0 };
    char                    why[256] = { 0 };
    int                     all = 1;

    (void)d_test_suite_test(_suite,
                            "frame=, refuses=, to=, se= and obj= read, kept, "
                            "and written back as they were");

    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(lexicon,
                                     lines,
                                     strlen(lines),
                                     why,
                                     sizeof(why)) == 0);
    (void)d_desc_lexicon_write(lexicon,
                               out,
                               sizeof(out));
    D_TEST_CHECK_TEXT(_suite,
                      "the lexicon written back",
                      d_test_text_cstr(out),
                      d_test_text_cstr(lines));

    const struct dj_desc_entry* call =
        d_desc_lexicon_find(lexicon,
                            "call",
                            D_DESC_CATEGORY_VERB);
    const struct dj_desc_entry* wait =
        d_desc_lexicon_find(lexicon,
                            "wait",
                            D_DESC_CATEGORY_VERB);

    D_TEST_CHECK(_suite,
                 ( (call != NULL)          &&
                   (call->frames != NULL)  &&
                   (strcmp(call->frames,
                           "obj? as?|obj") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (wait != NULL)             &&
                   (wait->frames != NULL)     &&
                   (wait->frames[0] == '\0')  &&
                   (wait->refuses != NULL)    &&
                   (strcmp(wait->refuses,
                           "at during") == 0) ));
    D_TEST_CHECK(_suite,
                 ( (call != NULL) &&
                   (call->refuses == NULL) ));

    const struct dj_desc_entry* try_to =
        d_desc_lexicon_find(lexicon,
                            "try",
                            D_DESC_CATEGORY_VERB);

    D_TEST_CHECK(_suite,
                 ( (try_to != NULL)      &&
                   (try_to->to != NULL)  &&
                   (strcmp(try_to->to,
                           "de") == 0)   &&
                   (call != NULL)        &&
                   (call->to == NULL) ));

    const struct dj_desc_entry* remember =
        d_desc_lexicon_find(lexicon,
                            "remember",
                            D_DESC_CATEGORY_VERB);
    const struct dj_desc_entry* rest =
        d_desc_lexicon_find(lexicon,
                            "rest",
                            D_DESC_CATEGORY_VERB);

    const struct dj_desc_entry* allow =
        d_desc_lexicon_find(lexicon,
                            "allow",
                            D_DESC_CATEGORY_VERB);

    // se=: said with the subject's own pronoun, always or without an
    // object; obj=to: its object, with an infinitive, one given to
    D_TEST_CHECK(_suite,
                 ( (remember != NULL)               &&
                   (remember->se == D_DESC_SE_YES)  &&
                   (rest != NULL)                   &&
                   (rest->se == D_DESC_SE_INTR)     &&
                   (call != NULL)                   &&
                   (call->se == D_DESC_SE_NONE)     &&
                   (allow != NULL)                  &&
                   (allow->obj == D_DESC_OBJ_TO)    &&
                   (call->obj == D_DESC_OBJ_DIRECT) ));
    d_desc_lexicon_free(lexicon);

    (void)d_test_suite_test(_suite,
                            "refuses= kept one space apart, however it was "
                            "spaced");

    static const char* const spaced =
        "verb wait refuses=\"  at   during \"\n";

    lexicon = d_desc_lexicon_new(&dj_desc_en,
                                 "spaced");
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(lexicon,
                                     spaced,
                                     strlen(spaced),
                                     NULL,
                                     0) == 0);
    (void)d_desc_lexicon_write(lexicon,
                               out,
                               sizeof(out));
    D_TEST_CHECK_TEXT(_suite,
                      "the line written back",
                      d_test_text_cstr(out),
                      d_test_text_cstr("verb wait refuses=\"at during\"\n"));
    d_desc_lexicon_free(lexicon);

    (void)d_test_suite_test(_suite,
                            "frame=, refuses=, to=, se= and obj= refused, "
                            "saying why, and nothing added");

    // each frame line that must be refused
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_frame_refusals) /
             sizeof(dj_internal_tests_desc_frame_refusals[0]);
         ++i)
    {
        const char* line = dj_internal_tests_desc_frame_refusals[i].line;

        lexicon = d_desc_lexicon_new(&dj_desc_en,
                                     "refused");
        why[0]  = '\0';

        // refused otherwise than it must be
        if ( (d_desc_lexicon_load(lexicon,
                                  line,
                                  strlen(line),
                                  why,
                                  sizeof(why)) != 1)                         ||
             (strstr(why,
                     dj_internal_tests_desc_frame_refusals[i].why) == NULL)  ||
             (d_desc_lexicon_count(lexicon) != 0u) )
        {
            all = 0;
        }

        d_desc_lexicon_free(lexicon);
    }

    D_TEST_CHECK(_suite,
                 all);

    return;
}


//==============================================================================
// 3.  ADJUNCT LINES
//==============================================================================

// dj_tests_desc_line_refusal
//   struct: a grammar line refused, and why.
struct dj_tests_desc_line_refusal
{
    const char*   line;  // the line
    const char*   why;   // a part of the reason
};

// dj_internal_tests_desc_line_refusals
//   constant: grammar lines refused: an adjunct line with no preposition, a
// cost past 255, an item that is no preposition or role, "passive" anywhere
// but first, and a line of a keyword alone, which says what it lacks.
static const struct dj_tests_desc_line_refusal
    dj_internal_tests_desc_line_refusals[] =
{
    { "adjunct",              "an adjunct line names a preposition" },
    { "adjunct cost=3",       "an adjunct line names a preposition" },
    { "adjunct cost=256 at",  "cost= is a number to 255" },
    { "adjunct at>",          "an adjunct is PREPOSITION or" },
    { "adjunct >at",          "an adjunct is PREPOSITION or" },
    { "adjunct passive",      "an adjunct line names a preposition" },
    { "adjunct at passive",   "passive is no preposition" },
    { "adjunct cost=0 passive by", "passive is no preposition" },
    { "open",                 "an open line names a category" },
    { "expect",               "not expect A B" }
};

/*
d_tests_desc_frames_adjuncts
  The phrases any verb may take (DS27 A): adjunct lines.
  Tests the following:
  - a program's adjunct line, its role and cost, given last and found first
  - a program's passive line, in a passive clause only, and written back
  - adjunct lines refused, and keyword lines alone, saying why
  - a pack's grammar adds no adjunct
*/
static void
d_tests_desc_frames_adjuncts(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_lexicon* words = NULL;
    struct dj_desc*         session =
        d_internal_tests_desc_frames_session(&words);
    char                    out[512] = { 0 };
    char                    why[512] = { 0 };
    unsigned                penalty = 0u;
    int                     all = 1;

    (void)d_test_suite_test(_suite,
                            "a program's adjunct line, its role and cost, "
                            "given last and found first");

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    // the core's beside, at its cost of 2 and in its own role
    D_TEST_CHECK(
        _suite,
        ( (d_internal_tests_desc_frames_read(session,
                                             "sleep beside the shelf",
                                             out,
                                             sizeof(out),
                                             &penalty) == D_DESC_OK)  &&
          (penalty == 2u)                                             &&
          (strstr(out,
                  "(beside (np shelf") != NULL) ));
    static const char* const nearby = "adjunct cost=3 beside>nearby\n";

    D_TEST_CHECK(_suite,
                 d_desc_grammar(session,
                                nearby,
                                strlen(nearby),
                                why,
                                sizeof(why)) == 0);
    D_TEST_CHECK(
        _suite,
        ( (d_internal_tests_desc_frames_read(session,
                                             "sleep beside the shelf",
                                             out,
                                             sizeof(out),
                                             &penalty) == D_DESC_OK)  &&
          (penalty == 3u)                                             &&
          (strstr(out,
                  "(nearby (np shelf") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a program's passive line, in a passive clause "
                            "only, and written back");

    static const char* const agent = "adjunct passive cost=1 by>agent\n";
    char                     said[512] = { 0 };

    D_TEST_CHECK(_suite,
                 d_desc_grammar(session,
                                agent,
                                strlen(agent),
                                why,
                                sizeof(why)) == 0);
    D_TEST_CHECK(
        _suite,
        ( (d_internal_tests_desc_frames_read(session,
                                             "the box was put by you",
                                             out,
                                             sizeof(out),
                                             &penalty) == D_DESC_OK)  &&
          (penalty == 1u)                                             &&
          (strstr(out,
                  "(voice passive) (agent (pronoun you)))") != NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_back(session,
                                                      "the box was put by you",
                                                      said,
                                                      sizeof(said))) &&
                   (strcmp(said,
                           "The box was put by you.") == 0) ));
    D_TEST_CHECK(
        _suite,
        ( (d_internal_tests_desc_frames_read(session,
                                             "sleep by the shelf",
                                             out,
                                             sizeof(out),
                                             &penalty) == D_DESC_OK)  &&
          (penalty == 2u)                                             &&
          (strstr(out,
                  "(by (np shelf") != NULL) ));
    d_desc_free(session);
    d_desc_lexicon_free(words);

    (void)d_test_suite_test(_suite,
                            "adjunct lines refused, and keyword lines "
                            "alone, saying why");

    // each grammar line that must be refused
    for (size_t i = 0;
         i < sizeof(dj_internal_tests_desc_line_refusals) /
             sizeof(dj_internal_tests_desc_line_refusals[0]);
         ++i)
    {
        const char* line = dj_internal_tests_desc_line_refusals[i].line;

        session = d_desc_new(&dj_desc_en);
        why[0]  = '\0';

        // refused otherwise than it must be
        if ( (session == NULL)                   ||
             (d_desc_grammar(session,
                             line,
                             strlen(line),
                             why,
                             sizeof(why)) != 1)  ||
             (strstr(why,
                     dj_internal_tests_desc_line_refusals[i].why) == NULL) )
        {
            all = 0;
        }

        d_desc_free(session);
    }

    D_TEST_CHECK(_suite,
                 all);

    (void)d_test_suite_test(_suite,
                            "a pack's grammar adds no adjunct");

    static const char* const pack =
        "pack test.lamp\nversion 2\nlanguage en\nir 0\n"
        "== grammar\nadjunct at\n";
    struct dj_desc_pack* loaded = NULL;

    session = d_desc_new(&dj_desc_en);
    why[0]  = '\0';
    D_TEST_CHECK(_suite,
                 ( (session != NULL)                                  &&
                   (d_desc_pack_load(session,
                                     pack,
                                     strlen(pack),
                                     0u,
                                     NULL,
                                     &loaded,
                                     why,
                                     sizeof(why)) == D_DESC_REFUSED)  &&
                   (loaded == NULL)                                   &&
                   (strstr(why,
                           "a pack's grammar adds no adjunct") != NULL) ));
    d_desc_free(session);

    return;
}


//==============================================================================
// 4.  READINGS HELD TO FRAMES
//==============================================================================

// dj_tests_desc_frame_reading
//   struct: a sentence, and a part of what it reads to, or of the message
// where nothing reads it.
struct dj_tests_desc_frame_reading
{
    const char*   text;     // the sentence
    int           reads;    // 1 when it reads
    unsigned      penalty;  // its penalty, when it reads
    const char*   part;     // a part of its meaning, or of the message
};

// dj_internal_tests_desc_frame_readings
//   constant: a phrase in its frame's role; an adjunct with the verb at its
// cost, and with the noun before it free; a phrase neither lists, with the
// noun or not read, and the phrases its verb takes said; complements taken,
// left out, needed and not taken; a passive's agent, the verb's and free,
// and "by" in an active clause, an adjunct (DS32 A); a listed phrase its
// verb refuses, not read with it, another listed one read, and a passive's
// agent read though "by" is refused (DS37 A); a phrase a frame needs, said,
// and lacked, the message naming it with what the other frame lacks, and a
// complement no frame takes (DS79 A); an adjective after the object no frame
// takes (DS207 A); and an -ing form one does (DS206 A).
static const struct dj_tests_desc_frame_reading
    dj_internal_tests_desc_frame_readings[] =
{
    { "put the box on the shelf",     1, 0u,
      "(clause put (obj (np box (det the))) (onto (np shelf" },
    { "put the box in the room",      1, 0u, "(into (np room" },
    { "sleep near the shelf",         1, 2u,
      "(clause sleep (near (np shelf" },
    { "put the box near the shelf",   1, 1u,
      "(obj (np box (det the) (near (np shelf" },
    { "put the box from the shelf",   1, 1u,
      "(obj (np box (det the) (from (np shelf" },
    { "sleep from the shelf",         0, 0u,
      "'sleep' does not take 'from'." },
    { "put from the shelf",           0, 0u,
      "'put' does not take 'from'; it takes 'onto', 'on', 'into', or "
      "'in'." },
    { "put on the shelf",             0, 0u, "'put' needs an object." },
    { "sleep the box",                0, 0u,
      "'sleep' does not take an object." },
    { "carry",                        1, 0u, "(clause carry)" },
    { "carry the box",                1, 0u, "(clause carry (obj" },
    { "I say that the box is open",   1, 0u, "(that (clause be" },
    { "I want to sleep",              1, 0u, "(to (clause sleep" },
    { "I want that the box is open",  0, 0u,
      "'want' does not take a clause with 'that'." },
    { "I say to sleep",               0, 0u,
      "'say' does not take 'to' and a verb." },
    { "the box was put onto the shelf by you", 1, 0u,
      "(voice passive) (onto (np shelf (det the))) (by (pronoun you)))" },
    { "the box was put by the shelf", 1, 0u,
      "(voice passive) (by (np shelf" },
    { "sleep by the shelf",           1, 2u, "(clause sleep (by (np shelf" },
    { "put the box by the shelf",     1, 1u,
      "(obj (np box (det the) (by (np shelf" },
    { "stay near the shelf",          0, 0u,
      "'stay' does not take 'near'." },
    { "stay by the shelf",            1, 2u, "(clause stay (by (np shelf" },
    { "the box was hidden by you",    1, 0u,
      "(voice passive) (by (pronoun you)))" },
    { "hide the box near the shelf",  1, 1u,
      "(obj (np box (det the) (near (np shelf" },
    { "you seem like the box",        1, 0u,
      "(clause seem (subj (pronoun you)) (like (np box (det the))))" },
    { "you seem to sleep",            1, 0u, "(to (clause sleep" },
    { "you seem",                     0, 0u,
      "'seem' needs 'to' and a verb or 'like'." },
    { "you seem the box",             0, 0u,
      "'seem' does not take an object." },
    { "put the box full",             0, 0u,
      "'put' does not take an adjective." },
    { "stop pushing 5 on the stack",  1, 0u,
      "(clause stop (ing (clause push (obj 5) (onto (np stack" },
    { "begin to stop pushing 5",      1, 0u,
      "(to (clause stop (ing (clause push (obj 5)))))" }
};

/*
d_tests_desc_frames_reading
  Readings held to a verb's frames (L31 B, DS27 A).
  Tests the following:
  - each sentence reads as its verb's frames let, or says why it does not
*/
static void
d_tests_desc_frames_reading(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_lexicon* words = NULL;
    struct dj_desc*         session =
        d_internal_tests_desc_frames_session(&words);
    char                    out[512] = { 0 };
    unsigned                penalty = 0u;

    (void)d_test_suite_test(_suite,
                            "each sentence reads as its verb's frames let, "
                            "or says why it does not");

    D_TEST_CHECK(_suite,
                 session != NULL);

    // each sentence and what it reads as
    for (size_t i = 0;
         ( (session != NULL) &&
           (i < sizeof(dj_internal_tests_desc_frame_readings) /
                sizeof(dj_internal_tests_desc_frame_readings[0])) );
         ++i)
    {
        const struct dj_tests_desc_frame_reading* r =
            &dj_internal_tests_desc_frame_readings[i];
        const int status = d_internal_tests_desc_frames_read(session,
                                                             r->text,
                                                             out,
                                                             sizeof(out),
                                                             &penalty);

        D_TEST_CHECK_TEXT(_suite,
                          r->text,
                          d_test_text_cstr( ( ( (status == D_DESC_OK) ==
                                                (r->reads != 0) )          &&
                                              ( (!r->reads) ||
                                                (penalty == r->penalty) )  &&
                                              (strstr(out,
                                                      r->part) != NULL) )
                                                ? r->part
                                                : out ),
                          d_test_text_cstr(r->part));
    }

    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}


//==============================================================================
// 5.  RELATIVE CLAUSES
//==============================================================================

/*
d_tests_desc_frames_relative
  A relative clause's verb and the phrases after it (L32 B).
  Tests the following:
  - a framed verb takes its frames' phrases, each in its role
  - a verb with no frames takes none: the outer clause's
  - no adjunct: the noun's
  - an adverb after it is the outer clause's
*/
static void
d_tests_desc_frames_relative(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_lexicon* words = NULL;
    struct dj_desc*         session =
        d_internal_tests_desc_frames_session(&words);
    char                    out[512] = { 0 };
    unsigned                penalty = 0u;

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    (void)d_test_suite_test(_suite,
                            "a framed verb takes its frames' phrases, each "
                            "in its role");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                       session,
                       "the box that you put on the shelf is open",
                       out,
                       sizeof(out),
                       &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(rel (clause put (subj (pronoun you)) (obj (gap)) "
                           "(onto (np shelf") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a verb with no frames takes none: the outer "
                            "clause's");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                       session,
                       "print the file that you stashed on the stack",
                       out,
                       sizeof(out),
                       &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(tense past))))) (onto (np stack") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "no adjunct: the noun's");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                       session,
                       "the box that you put near the shelf is open",
                       out,
                       sizeof(out),
                       &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(obj (gap)))) (near (np shelf") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "an adverb after it is the outer clause's");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                       session,
                       "read the file that keeps the box carefully",
                       out,
                       sizeof(out),
                       &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(np box (det the))))))) (adv carefully))") !=
                    NULL) ));
    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}


//==============================================================================
// 6.  WRITING
//==============================================================================

/*
d_tests_desc_frames_writing
  Roles written as frames mark them (L59 B), and read back.
  Tests the following:
  - a role that is no preposition written with its frame's
  - a role written with the preposition its frames mark it with
  - a role a frame marks with itself written as itself
  - questions and relative clauses with framed verbs read back
  - a .framed slot writes a verb with frames only
*/
static void
d_tests_desc_frames_writing(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_lexicon* words = NULL;
    struct dj_desc*         session =
        d_internal_tests_desc_frames_session(&words);
    char                    said[512] = { 0 };

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    (void)d_test_suite_test(_suite,
                            "a role that is no preposition written with its "
                            "frame's");

    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_back(session,
                                                   "set the box on the shelf",
                                                   said,
                                                   sizeof(said)));
    D_TEST_CHECK_TEXT(_suite,
                      "(surface X) said",
                      d_test_text_cstr(said),
                      d_test_text_cstr("Set the box on the shelf."));

    (void)d_test_suite_test(_suite,
                            "a role written with the preposition its frames "
                            "mark it with");

    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_back(session,
                                                   "set the box in the room",
                                                   said,
                                                   sizeof(said)));
    D_TEST_CHECK_TEXT(_suite,
                      "(inside X) said",
                      d_test_text_cstr(said),
                      d_test_text_cstr("Set the box in the room."));

    (void)d_test_suite_test(_suite,
                            "a role a frame marks with itself written as "
                            "itself");

    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_back(session,
                                                   "put the box on the shelf",
                                                   said,
                                                   sizeof(said)));
    D_TEST_CHECK_TEXT(_suite,
                      "(onto X) said",
                      d_test_text_cstr(said),
                      d_test_text_cstr("Put the box onto the shelf."));

    (void)d_test_suite_test(_suite,
                            "questions and relative clauses with framed "
                            "verbs read back");

    D_TEST_CHECK(
        _suite,
        d_internal_tests_desc_frames_back(session,
                                          "did you set the box on the shelf?",
                                          said,
                                          sizeof(said)));
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_back(session,
                                                   "what does the box keep?",
                                                   said,
                                                   sizeof(said)));
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_back(
                     session,
                     "the box that you set on the shelf is open",
                     said,
                     sizeof(said)));

    (void)d_test_suite_test(_suite,
                            "a .framed slot writes a verb with frames only");

    static const char* const unframed =
        "(statement (clause be (subj (np box (det the) (rel (clause stash "
        "(subj (pronoun you)) (obj (gap)) (onto (np shelf (det the))))))) "
        "(comp (adj open))))";
    const struct dj_desc_term* term = d_desc_term_read(session,
                                                       unframed,
                                                       strlen(unframed));

    D_TEST_CHECK(_suite,
                 ( (term != NULL) &&
                   (d_desc_say(session,
                               term,
                               NULL,
                               said,
                               sizeof(said)) == 0u) ));
    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}


//==============================================================================
// 7.  LOOKUPS KEPT
//==============================================================================

/**
 * @brief Reads "put the box on the shelf" through a lexicon of one line,
 *        made, used, then no longer used and freed.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _line     the lexicon's line.
 * @param[in]     _role     what the meaning must hold: "(ROLE (np shelf".
 * @return 1 when it reads so, else 0.
 */
static int
d_internal_tests_desc_frames_through(
    struct dj_desc* _session,
    const char*     _line,
    const char*     _role
)
{
    struct dj_desc_lexicon* words    = d_desc_lexicon_new(&dj_desc_en,
                                                          "through");
    char                    out[512] = { 0 };
    unsigned                penalty  = 0u;
    int                     held     = ( (words != NULL)                &&
                                         (d_desc_lexicon_load(words,
                                                              _line,
                                                              strlen(_line),
                                                              NULL,
                                                              0) == 0)  &&
                                         (d_desc_use(_session,
                                                     words) == D_DESC_OK) )
                                           ? 1 : 0;

    held = ( (held != 0)                                                 &&
             (d_internal_tests_desc_frames_read(_session,
                                                "put the box on the shelf",
                                                out,
                                                sizeof(out),
                                                &penalty) == D_DESC_OK)  &&
             (strstr(out,
                     _role) != NULL)                                     &&
             (d_desc_unuse(_session,
                           words) == D_DESC_OK) );
    d_desc_lexicon_free(words);

    return held;
}

/*
d_tests_desc_frames_kept
  The lookups a session keeps for its frames, dropped once a layer changes.
  Tests the following:
  - a verb's frames changed in a lexicon the session reads through
  - a lexicon no longer read through
  - a lexicon freed, and another made, likely where it was: the other's
    frames, not what the freed one's lookups kept
*/
static void
d_tests_desc_frames_kept(
    struct dj_test_suite* _suite
)
{
    static const char* const atop =
        "verb put past=put frame=\"obj on>atop\"\n";
    struct dj_desc_lexicon* words = NULL;
    struct dj_desc*         session =
        d_internal_tests_desc_frames_session(&words);
    char                    out[512] = { 0 };
    unsigned                penalty = 0u;

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    (void)d_test_suite_test(_suite,
                            "a verb's frames changed in a lexicon the "
                            "session reads through");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                        session,
                        "put the box on the shelf",
                        out,
                        sizeof(out),
                        &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(onto (np shelf") != NULL) ));
    D_TEST_CHECK(_suite,
                 d_desc_lexicon_load(words,
                                     atop,
                                     strlen(atop),
                                     NULL,
                                     0) == 0);
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                        session,
                        "put the box on the shelf",
                        out,
                        sizeof(out),
                        &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(atop (np shelf") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a lexicon no longer read through");

    D_TEST_CHECK(_suite,
                 d_desc_unuse(session,
                              words) == D_DESC_OK);
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                        session,
                        "put the box on the stack",
                        out,
                        sizeof(out),
                        &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(onto (np stack") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a lexicon freed, and another made where it "
                            "was: the other's frames");

    // a few times over, so that an allocator that gives the freed address
    // again gives it; each lexicon has two entries, as its stamp counts them,
    // but put is the second's second, so that what the first's lookup kept
    // would find another word there
    for (unsigned i = 0u;
         i < 4u;
         ++i)
    {
        D_TEST_CHECK(_suite,
                     d_internal_tests_desc_frames_through(
                         session,
                         "verb put past=put frame=\"obj on>atop\"\n"
                         "noun blicket\n",
                         "(atop (np shelf"));
        D_TEST_CHECK(_suite,
                     d_internal_tests_desc_frames_through(
                         session,
                         "noun blicket\n"
                         "verb put past=put frame=\"obj on>surface\"\n",
                         "(surface (np shelf"));
    }

    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}


//==============================================================================
// 8.  THE STACK'S FRAMES
//==============================================================================

/*
d_tests_desc_frames_stack
  The stack's verbs' frames, from what its receiver takes (DS28 A).
  Tests the following:
  - on and to read as onto
  - a phrase its frames do not take, refused, saying which it takes
  - a complement its frames need
  - a passive's agent, the verb's and free
  - what a thing is called, as
*/
static void
d_tests_desc_frames_stack(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*           session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc* stack = (session != NULL)
        ? d_min_stack_desc_new(session) : NULL;
    char                      out[512] = { 0 };
    unsigned                  penalty = 0u;

    D_TEST_CHECK(_suite,
                 stack != NULL);

    // no stack
    if (stack == NULL)
    {
        d_desc_free(session);

        return;
    }

    (void)d_test_suite_test(_suite,
                            "on and to read as onto");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(session,
                                                      "push 5 on the stack",
                                                      out,
                                                      sizeof(out),
                                                      &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(onto (np stack") != NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(session,
                                                      "push 5 to the stack",
                                                      out,
                                                      sizeof(out),
                                                      &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(onto (np stack") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a phrase its frames do not take, refused, "
                            "saying which it takes");

    (void)d_internal_tests_desc_frames_read(session,
                                            "push 3 from the stack",
                                            out,
                                            sizeof(out),
                                            &penalty);
    D_TEST_CHECK_TEXT(_suite,
                      "push from",
                      d_test_text_cstr(out),
                      d_test_text_cstr("'push' does not take 'from'; it "
                                       "takes 'onto', 'on', 'to', or "
                                       "'into'."));
    (void)d_internal_tests_desc_frames_read(session,
                                            "pop 5 onto the stack",
                                            out,
                                            sizeof(out),
                                            &penalty);
    D_TEST_CHECK_TEXT(_suite,
                      "pop onto",
                      d_test_text_cstr(out),
                      d_test_text_cstr("'pop' does not take 'onto'; it "
                                       "takes 'from' or 'off'."));

    (void)d_test_suite_test(_suite,
                            "a complement its frames need");

    (void)d_internal_tests_desc_frames_read(session,
                                            "hold",
                                            out,
                                            sizeof(out),
                                            &penalty);
    D_TEST_CHECK_TEXT(_suite,
                      "hold alone",
                      d_test_text_cstr(out),
                      d_test_text_cstr("'hold' needs an object."));

    (void)d_test_suite_test(_suite,
                            "a passive's agent, the verb's and free");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(
                       session,
                       "5 was pushed onto the stack by the program",
                       out,
                       sizeof(out),
                       &penalty) == D_DESC_OK)  &&
                   (penalty == 0u)              &&
                   (strstr(out,
                           "(onto (np stack (det the))) (by (np program") !=
                    NULL) ));

    (void)d_test_suite_test(_suite,
                            "what a thing is called, as");

    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_read(session,
                                                      "call the stack todo",
                                                      out,
                                                      sizeof(out),
                                                      &penalty) == D_DESC_OK) &&
                   (strstr(out,
                           "(as ") != NULL) ));
    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}


//==============================================================================
// 9.  HOW MANY PHRASES A FRAME LISTS
//==============================================================================

/*
d_tests_desc_frames_knob
  As many phrases as the knob in a frame, and words in a refuses= (DS67 A).
  Tests the following:
  - the knob's in each loads, where its frame's text is no longer than the
    knob's bytes; one more is refused, saying how many
*/
static void
d_tests_desc_frames_knob(
    struct dj_test_suite* _suite
)
{
    const unsigned most = (unsigned)D_CFG_DESC_FRAME_PHRASES;
    char           line[2048] = { 0 };
    char           why[96] = { 0 };

    (void)d_test_suite_test(_suite,
                            "as many phrases as the knob a frame may list, "
                            "and words a refuses= may name; one more "
                            "refused, saying how many");

    // the knob's phrases, six bytes each but the last's space, where a frame
    // may be as long
    if ((size_t)most * 6u - 1u <= (size_t)D_CFG_DESC_FRAME_TEXT)
    {
        (void)d_internal_tests_desc_frames_wide(line,
                                                sizeof(line),
                                                most,
                                                0);
        D_TEST_CHECK(_suite,
                     d_internal_tests_desc_frames_loads(line,
                                                        0u,
                                                        NULL));
    }

    (void)d_internal_tests_desc_frames_wide(line,
                                            sizeof(line),
                                            most + 1u,
                                            0);
    (void)snprintf(why,
                   sizeof(why),
                   "a frame of %u phrases, more than the %u this lexicon "
                   "takes",
                   most + 1u,
                   most);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_loads(line,
                                                    0u,
                                                    why));
    (void)d_internal_tests_desc_frames_wide(line,
                                            sizeof(line),
                                            most,
                                            1);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_loads(line,
                                                    0u,
                                                    NULL));
    (void)d_internal_tests_desc_frames_wide(line,
                                            sizeof(line),
                                            most + 1u,
                                            1);
    (void)snprintf(why,
                   sizeof(why),
                   "refuses= of %u prepositions, more than the %u this "
                   "lexicon takes",
                   most + 1u,
                   most);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_loads(line,
                                                    0u,
                                                    why));

    return;
}

/*
d_tests_desc_frames_own_limit
  A lexicon's own limit on its frames (DS67 A).
  Tests the following:
  - one past it refused, saying so, in a frame and in a refuses=
  - set and read back; 0 the knob's again; past the knob refused
*/
static void
d_tests_desc_frames_own_limit(
    struct dj_test_suite* _suite
)
{
    const unsigned          most    = (unsigned)D_CFG_DESC_FRAME_PHRASES;
    struct dj_desc_lexicon* lexicon = d_desc_lexicon_new(&dj_desc_en,
                                                         "limit");

    (void)d_test_suite_test(_suite,
                            "a lexicon's own limit: one past it refused, "
                            "saying so; 0 the knob's again; past the knob "
                            "refused");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_desc_frames_loads(
                        "verb drop frame=\"obj? aa>aa ab>ab ac>ac\"\n",
                        3u,
                        NULL))     &&
                   (d_internal_tests_desc_frames_loads(
                        "verb drop frame=\"obj? aa>aa ab>ab ac>ac ad>ad\"\n",
                        3u,
                        "a frame of 4 phrases, more than the 3 this lexicon "
                        "takes"))  &&
                   (d_internal_tests_desc_frames_loads(
                        "verb drop refuses=\"aa ab ac ad\"\n",
                        3u,
                        "refuses= of 4 prepositions, more than the 3 this "
                        "lexicon takes")) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_frame_phrases(lexicon) == most)      &&
                   (d_desc_lexicon_set_frame_phrases(lexicon,
                                                     3u) == 0)          &&
                   (d_desc_lexicon_frame_phrases(lexicon) == 3u)        &&
                   (d_desc_lexicon_set_frame_phrases(lexicon,
                                                     0u) == 0)          &&
                   (d_desc_lexicon_frame_phrases(lexicon) == most)      &&
                   (d_desc_lexicon_set_frame_phrases(lexicon,
                                                     most + 1u) == -1)  &&
                   (d_desc_lexicon_frame_phrases(lexicon) == most)      &&
                   (d_desc_lexicon_set_frame_phrases(NULL,
                                                     3u) == -1)         &&
                   (d_desc_lexicon_frame_phrases(NULL) == 0u) ));
    d_desc_lexicon_free(lexicon);

    return;
}

/*
d_tests_desc_frames_held_limit
  A lexicon's limit against what it holds and what is added (DS67 A).
  Tests the following:
  - a limit an entry held is past refused, the limit kept
  - an entry added with a frame or a refuses= past it refused; one within
    it added
*/
static void
d_tests_desc_frames_held_limit(
    struct dj_test_suite* _suite
)
{
    static const char* const held =
        "verb drop frame=\"obj? aa>aa ab>ab ac>ac\"\n";
    const unsigned           most    = (unsigned)D_CFG_DESC_FRAME_PHRASES;
    struct dj_desc_lexicon*  lexicon = d_desc_lexicon_new(&dj_desc_en,
                                                          "held");
    struct dj_desc_entry     entry   = { 0 };

    (void)d_test_suite_test(_suite,
                            "a limit an entry held is past refused, the limit "
                            "kept; an entry added past it refused");
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_load(lexicon,
                                        held,
                                        strlen(held),
                                        NULL,
                                        0u) == 0)                   &&
                   (d_desc_lexicon_set_frame_phrases(lexicon,
                                                     2u) == -1)     &&
                   (d_desc_lexicon_frame_phrases(lexicon) == most)  &&
                   (d_desc_lexicon_set_frame_phrases(lexicon,
                                                     3u) == 0) ));
    entry.lemma    = "roll";
    entry.category = D_DESC_CATEGORY_VERB;
    entry.frames   = "obj aa>aa|obj? aa>aa ab>ab ac>ac ad>ad";
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_add(lexicon,
                                       &entry,
                                       D_DESC_POLICY_REPLACE) == -1) &&
                   (d_desc_lexicon_count(lexicon) == 1u) ));
    entry.frames  = "obj aa>aa";
    entry.refuses = "aa ab ac ad";
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_add(lexicon,
                                       &entry,
                                       D_DESC_POLICY_REPLACE) == -1) &&
                   (d_desc_lexicon_count(lexicon) == 1u) ));
    entry.refuses = "aa ab ac";
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_add(lexicon,
                                       &entry,
                                       D_DESC_POLICY_REPLACE) == 0) &&
                   (d_desc_lexicon_count(lexicon) == 2u) ));
    d_desc_lexicon_free(lexicon);

    return;
}

/*
d_tests_desc_frames_too_long
  A frame longer than D_CFG_DESC_FRAME_TEXT (DS67 A).
  Tests the following:
  - refused, saying how long, though it lists one phrase
*/
static void
d_tests_desc_frames_too_long(
    struct dj_test_suite* _suite
)
{
    const size_t word = (size_t)D_CFG_DESC_FRAME_TEXT / 2u;
    char         line[2 * D_CFG_DESC_FRAME_TEXT + 32] = { 0 };
    char         why[96] = { 0 };
    size_t       at = (size_t)snprintf(line,
                                       sizeof(line),
                                       "verb drop frame=\"");

    (void)d_test_suite_test(_suite,
                            "a frame longer than the knob's bytes refused, "
                            "saying how long");

    // one phrase, its preposition half the bytes and its role one more
    memset(line + at,
           'a',
           word);
    line[at + word] = '>';
    memset(line + at + word + 1u,
           'b',
           word + 1u);
    at += 2u * word + 2u;
    (void)snprintf(line + at,
                   sizeof(line) - at,
                   "\"\n");
    (void)snprintf(why,
                   sizeof(why),
                   "a frame of %lu bytes, more than the %lu a frame may "
                   "have",
                   (unsigned long)(2u * word + 2u),
                   (unsigned long)D_CFG_DESC_FRAME_TEXT);
    D_TEST_CHECK(_suite,
                 d_internal_tests_desc_frames_loads(line,
                                                    0u,
                                                    why));

    return;
}

// dj_internal_tests_desc_frames_roam
//   constant: a verb whose one frame lists 20 phrases, more than desc took
// before DS67 A, and the noun it is said with.
static const char* const dj_internal_tests_desc_frames_roam =
    "verb roam frame=\"obj? across>across along>along among>among "
    "around>around behind>behind below>below beside>beside between>between "
    "beyond>beyond down>down inside>inside into>into near>near off>off "
    "onto>onto out>out outside>outside over>over past>past toward>toward\"\n"
    "noun shelf plural=shelves\n";

/*
d_tests_desc_frames_wide_verb
  A verb whose frame lists 20 phrases (DS67 A).
  Tests the following:
  - it reads through each of them, the last too, in its role
  - a phrase it does not take refused, every one it takes said
*/
static void
d_tests_desc_frames_wide_verb(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*         session = d_desc_new(&dj_desc_en);
    struct dj_desc_lexicon* words   = d_desc_lexicon_new(&dj_desc_en,
                                                         "roam");
    char                    out[1024] = { 0 };
    unsigned                penalty = 0u;

    int ready = ( (session != NULL)               &&
                  (words != NULL)                 &&
                  (d_desc_lexicon_load(words,
                                       dj_internal_tests_desc_frames_roam,
                                       strlen(
                                           dj_internal_tests_desc_frames_roam),
                                       NULL,
                                       0u) == 0)  &&
                  (d_desc_use(session,
                              words) == D_DESC_OK) );

    (void)d_test_suite_test(_suite,
                            "a verb of 20 phrases reads through each, the "
                            "last too, in its role");
    D_TEST_CHECK(
        _suite,
        ( (ready)                                                     &&
          (d_internal_tests_desc_frames_read(session,
                                             "roam toward the shelf",
                                             out,
                                             sizeof(out),
                                             &penalty) == D_DESC_OK)  &&
          (strstr(out,
                  "(clause roam (toward (np shelf") != NULL)          &&
          (penalty == 0u) ));
    D_TEST_CHECK(
        _suite,
        ( (ready)                                                     &&
          (d_internal_tests_desc_frames_read(session,
                                             "roam across the shelf",
                                             out,
                                             sizeof(out),
                                             &penalty) == D_DESC_OK)  &&
          (strstr(out,
                  "(clause roam (across (np shelf") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a phrase it does not take refused, every one it "
                            "takes said");
    D_TEST_CHECK_TEXT(
        _suite,
        "roam from the shelf",
        d_test_text_cstr(
            ( (ready) &&
              (d_internal_tests_desc_frames_read(session,
                                                 "roam from the shelf",
                                                 out,
                                                 sizeof(out),
                                                 &penalty) !=
               D_DESC_OK) ) ? out : ""),
        d_test_text_cstr("'roam' does not take 'from'; it takes 'across', "
                         "'along', 'among', 'around', 'behind', 'below', "
                         "'beside', 'between', 'beyond', 'down', 'inside', "
                         "'into', 'near', 'off', 'onto', 'out', 'outside', "
                         "'over', 'past', or 'toward'."));

    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}


//==============================================================================
// 10.  THE SECTION
//==============================================================================

/*
d_tests_desc_frames
  section: verb frames, block by block.
  - d_tests_desc_frames_lexicon
  - d_tests_desc_frames_adjuncts
  - d_tests_desc_frames_reading
  - d_tests_desc_frames_relative
  - d_tests_desc_frames_writing
  - d_tests_desc_frames_kept
  - d_tests_desc_frames_stack
  - d_tests_desc_frames_knob
  - d_tests_desc_frames_own_limit
  - d_tests_desc_frames_held_limit
  - d_tests_desc_frames_too_long
  - d_tests_desc_frames_wide_verb
*/
void
d_tests_desc_frames(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_frames");
    d_tests_desc_frames_lexicon(_suite);
    d_tests_desc_frames_adjuncts(_suite);
    d_tests_desc_frames_reading(_suite);
    d_tests_desc_frames_relative(_suite);
    d_tests_desc_frames_writing(_suite);
    d_tests_desc_frames_kept(_suite);
    d_tests_desc_frames_stack(_suite);
    d_tests_desc_frames_knob(_suite);
    d_tests_desc_frames_own_limit(_suite);
    d_tests_desc_frames_held_limit(_suite);
    d_tests_desc_frames_too_long(_suite);
    d_tests_desc_frames_wide_verb(_suite);

    return;
}
