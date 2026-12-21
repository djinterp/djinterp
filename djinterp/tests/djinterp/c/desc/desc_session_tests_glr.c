/*******************************************************************************
* djinterp [desc]                                       desc_session_tests_glr.c
*
*   Step 5's parser tested (desc_glr.c, the parser plan's step 5): a session
* reads with it, and with the chart reader it replaced, kept as its oracle,
* when told to; the two read a small grammar's sentences alike - their
* meanings in order, their penalties, and where nothing reads, where reading
* stopped; a filler word is left out at a cost of 1, which the penalty
* leaves out and the report names, while a construction that reads the
* filler is the better reading (DS6 A); a filler is never read as a new word,
* by either reader (DS7 A). Finishing step 5 (DS8 A): the parser reads a
* category that reads no words, where it is used, as the chart reader does;
* a category may begin with itself, which the parser reads and the chart
* reader refuses, and a grammar whose category reads itself alone, or runs
* of nothing, is refused; where nothing reads, the parser says why, a word
* that agrees by every form (DS9 C); and a reading that saw past a slip is
* said back as it would be written (L22 A).
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_glr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // sessions
#include "../../../../inc/djinterp/c/desc/desc_en.h"       // English


//==============================================================================
// 1.  A SMALL GRAMMAR
//==============================================================================

// commands of a number or a list of them, one that reads "please" itself,
// and a question
static const char* const dj_internal_tests_desc_glr_grammar[] =
{
    "S g.push   : push {number}          => (command (clause push (obj $1)))",
    "S g.pop    : pop {number}           => (command (clause pop (obj $1)))",
    "S g.polite : please pop {number}    => "
    "(command (clause pop (obj $1)) (please))",
    "S g.add    : add {list number and}  => (command (clause add (obj $1...)))",
    "Q g.what   : what is {number}       => (question (clause be (subj $1)))",
    NULL
};

// what a reading came to: its status, its readings' meanings and penalties
// in order, the first's parts, the words left out, and what is said where
// nothing reads, and of where it stopped
struct dj_tests_desc_glr_look
{
    int                  status;
    unsigned             count;
    unsigned             penalty;   // the first reading's
    unsigned             stop;
    unsigned             part_count;
    struct dj_desc_part  parts[16];
    char                 first[256];
    char                 meanings[1024];
    char                 costs[128];
    char                 ignored[128];
    char                 message[D_DESC_REPORT_TEXT];
    char                 read_as[D_DESC_REPORT_TEXT];
};

/**
 * @brief What one reader reads a sentence to: its status, meanings and costs.
 *
 * @param[in,out] _session   the session; its reader becomes _reader.
 * @param[in]     _reader    the reader, D_DESC_READER_*.
 * @param[in]     _sentence  the sentence.
 * @param[out]    _out       what it read to.
 */
static void
d_internal_tests_desc_glr_look(
    struct dj_desc*                _session,
    unsigned                       _reader,
    const char*                    _sentence,
    struct dj_tests_desc_glr_look* _out
)
{
    struct dj_desc_report   report = { 0 };
    char                    one[256] = { 0 };
    size_t                  at = 0;
    size_t                  c = 0;

    memset(_out,
           0,
           sizeof(*_out));
    (void)d_desc_set_reader(_session,
                            _reader);
    _out->status = d_desc_read(_session,
                               _sentence,
                               strlen(_sentence),
                               &report);
    _out->count  = report.count;

    // each reading, while there is room
    for (unsigned k = 0;
         ( (k < report.count)                  &&
           (at + 1u < sizeof(_out->meanings))  &&
           (c + 1u < sizeof(_out->costs)) );
         ++k)
    {
        (void)d_desc_term_write(_session,
                                report.readings[k].meaning,
                                one,
                                sizeof(one));

        // the first
        if (k == 0u)
        {
            (void)snprintf(_out->first,
                           sizeof(_out->first),
                           "%s",
                           one);
            _out->penalty = report.readings[0].penalty;
        }

        at += (size_t)snprintf(_out->meanings + at,
                               sizeof(_out->meanings) - at,
                               "%s%s",
                               (k != 0u) ? " | " : "",
                               one);
        c  += (size_t)snprintf(_out->costs + c,
                               sizeof(_out->costs) - c,
                               " %u+%u",
                               report.readings[k].penalty,
                               report.readings[k].left_out);
    }

    (void)snprintf(_out->ignored,
                   sizeof(_out->ignored),
                   "%s",
                   report.ignored);
    (void)snprintf(_out->message,
                   sizeof(_out->message),
                   "%s",
                   report.message);
    (void)snprintf(_out->read_as,
                   sizeof(_out->read_as),
                   "%s",
                   report.read_as);
    _out->stop = (unsigned)report.stop;

    // the first reading's parts
    if ( (report.count != 0u) &&
         (report.readings[0].parts != NULL) )
    {
        _out->part_count = (report.readings[0].part_count < 16u)
                               ? report.readings[0].part_count : 16u;
        memcpy(_out->parts,
               report.readings[0].parts,
               sizeof(_out->parts[0]) * _out->part_count);
    }

    return;
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_desc_glr_reader
  The reader a session reads with.
  Tests the following:
  - a session reads with step 5's parser, and with the chart reader when told to
  - a reader there is not is refused
*/
static void
d_tests_desc_glr_reader(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   look = { 0 };

    (void)d_test_suite_test(_suite,
                            "a session reads with step 5's parser, "
                            "and with the chart reader when told to");

    D_TEST_CHECK(_suite,
                 session != NULL);

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    D_TEST_CHECK(_suite,
                 d_desc_reader(session) == D_DESC_READER_GLR);
    d_internal_tests_desc_glr_look(session,
                                   d_desc_reader(session),
                                   "push 5",
                                   &look);
    D_TEST_CHECK_TEXT(_suite,
                      "push 5",
                      d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(command (clause push (obj 5)))"));
    D_TEST_CHECK(_suite,
                 d_desc_set_reader(session,
                                   D_DESC_READER_CHART) ==
                 D_DESC_OK);
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_CHART,
                                   "pop 3",
                                   &look);
    D_TEST_CHECK(_suite,
                 ( (look.status == D_DESC_OK) &&
                   (d_desc_reader(session) == D_DESC_READER_CHART) ));

    (void)d_test_suite_test(_suite,
                            "a reader there is not is refused");

    D_TEST_CHECK(_suite,
                 d_desc_set_reader(session,
                                   7u) ==
                 D_DESC_BAD_ARGUMENT);
    D_TEST_CHECK(_suite,
                 d_desc_set_reader(NULL,
                                   D_DESC_READER_GLR) ==
                 D_DESC_BAD_ARGUMENT);
    D_TEST_CHECK(_suite,
                 d_desc_reader(session) == D_DESC_READER_CHART);
    D_TEST_CHECK(_suite,
                 d_desc_set_reader(session,
                                   D_DESC_READER_GLR) ==
                 D_DESC_OK);
    d_desc_free(session);

    return;
}

// sentences of the small grammar, read and not: the two readers alike
static const char* const dj_internal_tests_desc_glr_sentences[] =
{
    "push 5", "pop three", "add 1, 2 and 3", "add 1, 2, and 3",
    "add 1 and 2", "add 1, and 2", "what is 5?", "push 5 6", "pop the",
    "add 1, 2", "push", "please push 5", "pop just 2", "please pop 5",
    "push 5 please", NULL
};

/*
d_tests_desc_glr_alike
  The parser and the chart reader read alike.
  Tests the following:
  - the parser and the chart reader read alike: the first meaning and its
    penalty; where nothing reads, the parser reads as far, and says why
*/
static void
d_tests_desc_glr_alike(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   parser = { 0 };
    struct dj_tests_desc_glr_look   chart = { 0 };

    (void)d_test_suite_test(_suite,
                            "the parser and the chart reader read "
                            "alike: the first meaning and its penalty; where "
                            "nothing reads, the parser reads as far, and "
                            "says why");

    // each sentence, by both readers
    for (size_t i = 0;
         ( (session != NULL) &&
           (dj_internal_tests_desc_glr_sentences[i] != NULL) );
         ++i)
    {
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_GLR,
                                       dj_internal_tests_desc_glr_sentences[i],
                                       &parser);
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_CHART,
                                       dj_internal_tests_desc_glr_sentences[i],
                                       &chart);

        // "please pop 5": the chart reads "please"; the parser reads it,
        // and also leaves it out at a cost, a second reading
        D_TEST_CHECK_TEXT(_suite,
                          dj_internal_tests_desc_glr_sentences[i],
                          d_test_text_cstr(parser.first),
                          d_test_text_cstr(chart.first));
        // "add 1, 2": the chart reader says reading stopped at "add", the
        // parser at the end, where a conjunction or a comma was wanted
        D_TEST_CHECK(_suite,
                     ( (parser.status == chart.status)    &&
                       (parser.penalty == chart.penalty)  &&
                       ( (parser.status == D_DESC_OK) ||
                         ( (parser.stop >= chart.stop) &&
                           (parser.message[0] != '\0') ) ) ));
    }

    d_desc_free(session);

    return;
}

/*
d_tests_desc_glr_fillers
  Filler words, left out at a cost (DS6 A).
  Tests the following:
  - a filler word is left out at a cost of 1, which the penalty leaves out, and
    the report names it (DS6 A)
  - a construction that reads the filler is the better reading
*/
static void
d_tests_desc_glr_fillers(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   look = { 0 };

    // no session, or no parser
    if ( (session == NULL) ||
         (d_desc_set_reader(session,
                            D_DESC_READER_GLR) != D_DESC_OK) )
    {
        d_desc_free(session);

        return;
    }

    (void)d_test_suite_test(_suite,
                            "a filler word is left out at a cost of "
                            "1, which the penalty leaves out, and the report "
                            "names it (DS6 A)");

    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "please push 5",
                                   &look);
    D_TEST_CHECK_TEXT(_suite,
                      "please push 5",
                      d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(command (clause push (obj 5)))"));
    D_TEST_CHECK_TEXT(_suite,
                      "its cost",
                      d_test_text_cstr(look.costs),
                      d_test_text_cstr(" 0+1"));
    D_TEST_CHECK_TEXT(_suite,
                      "ignored",
                      d_test_text_cstr(look.ignored),
                      d_test_text_cstr("'please'"));
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "push just 5",
                                   &look);
    D_TEST_CHECK_TEXT(_suite,
                      "push just 5",
                      d_test_text_cstr(look.ignored),
                      d_test_text_cstr("'just'"));
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "push 5",
                                   &look);
    D_TEST_CHECK(_suite,
                 ( (strcmp(look.costs,
                           " 0+0") == 0) &&
                   (look.ignored[0] == '\0') ));

    (void)d_test_suite_test(_suite,
                            "a construction that reads the filler "
                            "is the better reading");

    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "please pop 5",
                                   &look);
    D_TEST_CHECK_TEXT(_suite,
                      "please pop 5",
                      d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(command (clause pop (obj 5)) "
                                       "(please)) | (command (clause pop "
                                       "(obj 5)))"));
    D_TEST_CHECK_TEXT(_suite,
                      "their costs",
                      d_test_text_cstr(look.costs),
                      d_test_text_cstr(" 0+0 0+1"));
    D_TEST_CHECK(_suite,
                 look.ignored[0] == '\0');
    d_desc_free(session);

    return;
}

/*
d_tests_desc_glr_new
  A filler is never a new word (DS7 A).
  Tests the following:
  - a word the lexicon has as a filler is never read as a new word, by either
    reader (DS7 A)
*/
static void
d_tests_desc_glr_new(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    static const char* const go =
        "S g.go    : go              => (command (clause go))\n"
        "S g.go.to : go {noun.new}   => (command (clause go (to $1)))\n"
        "S g.drop  : drop {noun.new} => (command (clause drop (obj $1)))\n";
    static const unsigned readers[2] =
    {
        D_DESC_READER_GLR, D_DESC_READER_CHART
    };
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   look = { 0 };
    char                            said[D_DESC_REPORT_TEXT] = { 0 };
    size_t                          r = 0u;

    (void)d_test_suite_test(_suite,
                            "a word the lexicon has as a filler is "
                            "never read as a new word, by either reader "
                            "(DS7 A)");

    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (d_desc_grammar(session,
                                   go,
                                   strlen(go),
                                   NULL,
                                   0u) == 0) ));
    said[0] = '\0';

    for (r = 0;
         ( (session != NULL) &&
           (r < 2u) );
         ++r)
    {
        // a word no lexicon has is still a new noun, at a penalty of 1
        d_internal_tests_desc_glr_look(session,
                                       readers[r],
                                       "go blicket",
                                       &look);
        D_TEST_CHECK_TEXT(_suite,
                          "go blicket",
                          d_test_text_cstr(look.meanings),
                          d_test_text_cstr("(command (clause go (to "
                                           "blicket*)))"));
        D_TEST_CHECK(_suite,
                     look.penalty == 1u);

        // "please" is left out, and is not where one goes: one reading
        d_internal_tests_desc_glr_look(session,
                                       readers[r],
                                       "go please",
                                       &look);
        D_TEST_CHECK_TEXT(_suite,
                          "go please",
                          d_test_text_cstr(look.meanings),
                          d_test_text_cstr("(command (clause go))"));
        D_TEST_CHECK_TEXT(_suite,
                          "ignored",
                          d_test_text_cstr(look.ignored),
                          d_test_text_cstr("'please'"));
        D_TEST_CHECK(_suite,
                     ( (look.status == D_DESC_OK) &&
                       (look.penalty == 0u) ));

        // where only a new word would read, nothing reads, and both
        // readers say the same of it
        d_internal_tests_desc_glr_look(session,
                                       readers[r],
                                       "drop kindly",
                                       &look);
        D_TEST_CHECK(_suite,
                     ( (look.status == D_DESC_NO_READING)  &&
                       (look.count == 0u)                  &&
                       (look.message[0] != '\0') ));
        D_TEST_CHECK(_suite,
                     ( (r == 0u) ||
                       (strcmp(said,
                               look.message) == 0) ));
        (void)snprintf(said,
                       sizeof(said),
                       "%s",
                       look.message);
    }

    d_desc_free(session);

    return;
}

// sentences of a grammar whose category WHEN may read no words, its empty
// reading at a sentence's end, at its start, and as the whole sentence
static const char* const dj_internal_tests_desc_glr_empties[] =
{
    "please", "go", "go now", "go then", "stop", "then stop", "now stop",
    "please stop", NULL
};

/*
d_tests_desc_glr_empty
  A category that reads no words (DS8 A).
  Tests the following:
  - a category that reads no words is read by the parser where it is used, as
    the chart reader reads it (DS8 A)
*/
static void
d_tests_desc_glr_empty(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    static const char* const empty =
        "S g.idle    : [please]     => (command (clause idle))\n"
        "S g.go      : go {WHEN}    => (command (clause go $1))\n"
        "S g.stop    : {WHEN} stop  => (command (clause stop $1))\n"
        "WHEN w.now  : now          => (now)\n"
        "WHEN w.none : [then]       => (whenever)\n";
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   parser = { 0 };
    struct dj_tests_desc_glr_look   chart = { 0 };
    size_t                          i = 0u;

    (void)d_test_suite_test(_suite,
                            "a category that reads no words is read "
                            "by the parser where it is used, as the chart "
                            "reader reads it (DS8 A)");

    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (d_desc_grammar(session,
                                   empty,
                                   strlen(empty),
                                   NULL,
                                   0u) == 0) ));

    // each sentence of a category that reads none, by both readers
    for (i = 0;
         ( (session != NULL) &&
           (dj_internal_tests_desc_glr_empties[i] != NULL) );
         ++i)
    {
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_GLR,
                                       dj_internal_tests_desc_glr_empties[i],
                                       &parser);
        D_TEST_CHECK(_suite,
                     ( (parser.status == D_DESC_OK) &&
                       (d_desc_reader(session) == D_DESC_READER_GLR) ));
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_CHART,
                                       dj_internal_tests_desc_glr_empties[i],
                                       &chart);
        D_TEST_CHECK_TEXT(_suite,
                          dj_internal_tests_desc_glr_empties[i],
                          d_test_text_cstr(parser.first),
                          d_test_text_cstr(chart.first));

        // the parts, each where it was read; the chart reader counts a
        // sentence it read without its fillers in the tokens it kept
        D_TEST_CHECK(_suite,
                     ( (parser.penalty == chart.penalty) &&
                       ( (chart.ignored[0] != '\0') ||
                         ( (parser.part_count == chart.part_count) &&
                           (memcmp(parser.parts,
                                   chart.parts,
                                   sizeof(parser.parts[0]) *
                                   parser.part_count) == 0) ) ) ));
    }

    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "go",
                                   &parser);
    D_TEST_CHECK_TEXT(_suite,
                      "go",
                      d_test_text_cstr(parser.meanings),
                      d_test_text_cstr("(command (clause go (whenever)))"));
    d_desc_free(session);

    return;
}

/*
d_tests_desc_glr_left
  A category that begins with itself (DS8 A).
  Tests the following:
  - a category may begin with itself: the parser reads it, and the chart reader,
    the oracle, refuses it (DS8 A)
  - a category that reads itself alone, and a run of a category that reads no
    words, are refused, by name
*/
static void
d_tests_desc_glr_left(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    static const char* const then =
        "S g.then : {S} then pop {number} => "
        "(then $1 (command (clause pop (obj $2))))\n";
    static const char* const self  = "S g.self : {S} => $1\n";
    static const char* const runs  =
        "WHEN w.none : [then] => (whenever)\n"
        "S g.runs : go {many WHEN} => (command (clause go $1...))\n";
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_desc*                 oracle  = d_desc_new(_language);
    struct dj_tests_desc_glr_look   look = { 0 };
    struct dj_desc_report           report = { 0 };
    char                            why[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a category may begin with itself: the "
                            "parser reads it, and the chart reader, the "
                            "oracle, refuses it (DS8 A)");

    D_TEST_CHECK(_suite,
                 ( (session != NULL)  &&
                   (oracle != NULL)   &&
                   (d_desc_grammar(session,
                                   then,
                                   strlen(then),
                                   NULL,
                                   0u) == 0) ));

    // no session, or no oracle
    if ( (session == NULL) ||
         (oracle == NULL) )
    {
        d_desc_free(session);
        d_desc_free(oracle);

        return;
    }

    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "push 5 then pop 3 then pop 2",
                                   &look);
    D_TEST_CHECK_TEXT(_suite,
                      "push 5 then pop 3 then pop 2",
                      d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(then (then (command (clause push "
                                       "(obj 5))) (command (clause pop (obj "
                                       "3)))) (command (clause pop (obj "
                                       "2))))"));
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_reader(session,
                                      D_DESC_READER_CHART) ==
                    D_DESC_BAD_ARGUMENT) &&
                   (d_desc_reader(session) == D_DESC_READER_GLR) ));

    // told to read with the chart reader before the grammar came to begin a
    // category with itself: it reads nothing, and says so
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_reader(oracle,
                                      D_DESC_READER_CHART) ==
                    D_DESC_OK) &&
                   (d_desc_grammar(oracle,
                                   then,
                                   strlen(then),
                                   NULL,
                                   0u) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_read(oracle,
                                "push 5",
                                6u,
                                &report) ==
                    D_DESC_BAD_ARGUMENT) &&
                   (d_desc_reader(oracle) == D_DESC_READER_CHART) ));

    (void)d_test_suite_test(_suite,
                            "a category that reads itself alone, and "
                            "a run of a category that reads no words, are "
                            "refused, by name");

    D_TEST_CHECK(_suite,
                 ( (d_desc_grammar(session,
                                   self,
                                   strlen(self),
                                   why,
                                   sizeof(why)) != 0)  &&
                   (strstr(why,
                           "read itself") != NULL)     &&
                   (strstr(why,
                           "S") != NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_grammar(session,
                                   runs,
                                   strlen(runs),
                                   why,
                                   sizeof(why)) != 0)     &&
                   (strstr(why,
                           "run, list or join") != NULL)  &&
                   (strstr(why,
                           "WHEN") != NULL) ));
    d_desc_free(session);
    d_desc_free(oracle);

    return;
}

/**
 * @brief Whether two messages name the same forms of "be" in the present.
 *
 * @param[in] _parser  the parser's message.
 * @param[in] _chart   the chart reader's.
 * @return 1 when each of 'am', 'is' and 'are' is in both or in neither; else 0.
 */
static int
d_internal_tests_desc_glr_same_forms(
    const char* _parser,
    const char* _chart
)
{
    static const char* const forms[3] = { "'am'", "'is'", "'are'" };
    size_t                   k = 0u;

    // each form, said by both or neither
    for (k = 0; k < 3u; ++k)
    {
        if ( (strstr(_parser,
                     forms[k]) == NULL) !=
             (strstr(_chart,
                     forms[k]) == NULL) )
        {
            return 0;
        }
    }

    return 1;
}

/*
d_tests_desc_glr_why_inside
  An agreeing word inside an optional, and inside one in another: each named in
the form what was read before the optional asks for (DS9 A).
  Tests the following:
  - and inside an optional, and an optional inside another, as the chart reader
    names it (DS9 A)
*/
static void
d_tests_desc_glr_why_inside(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    static const char* const inside =
        "S g.maybe : {pronoun} [{=be.pres@1}] set => "
        "(statement (clause be (subj $1) (comp (adj set))))\n"
        "S g.deep : the {noun} [not [{=be.pres@1}]] there => "
        "(statement (clause be (subj $1) (comp (adj there))))\n";
    static const char* const said[4][2] =
    {
        { "I quickly",              "'am'"  },
        { "they quickly",           "'are'" },
        { "the stacks not quickly", "'are'" },
        { "the stack not quickly",  "'is'"  }
    };
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   parser = { 0 };
    struct dj_tests_desc_glr_look   chart = { 0 };
    size_t                          k = 0u;

    (void)d_test_suite_test(_suite,
                            "and inside an optional, and an optional "
                            "inside another, as the chart reader names it "
                            "(DS9 A)");

    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (d_desc_grammar(session,
                                   inside,
                                   strlen(inside),
                                   NULL,
                                   0u) == 0) ));

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    // each sentence, by both readers
    for (k = 0; k < sizeof(said) / sizeof(said[0]); ++k)
    {
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_GLR,
                                       said[k][0],
                                       &parser);
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_CHART,
                                       said[k][0],
                                       &chart);
        D_TEST_CHECK(_suite,
                     ( (parser.status == D_DESC_NO_READING)  &&
                       (parser.stop == chart.stop)           &&
                       (strstr(parser.message,
                               said[k][1]) != NULL)          &&
                       (d_internal_tests_desc_glr_same_forms(parser.message,
                                                             chart.message)) ));
    }

    d_desc_free(session);

    return;
}

/*
d_tests_desc_glr_why
  Why nothing reads, as the parser says it (DS8 A, DS9 A).
  Tests the following:
  - where nothing reads, the parser says why itself: where it stopped, and what
    could have come there (DS8 A)
  - a word that agrees is named in the form what was read before it asks for,
    from the stacks the parse left, as the chart reader names it (DS9 A)
*/
static void
d_tests_desc_glr_why(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language
)
{
    static const char* const ready =
        "S g.ready : {pronoun} {=be.pres@1} ready => "
        "(statement (clause be (subj $1) (comp (adj ready))))\n"
        "S g.stack : the {noun} {=be.pres@1} ready => "
        "(statement (clause be (subj $1) (comp (adj ready))))\n"
        "Q g.ready.q : {=be.pres@1} {pronoun} ready => "
        "(question (clause be (subj $1) (comp (adj ready))))\n";
    // the form the subject read asks for, as the chart reader names it
    static const char* const agree[5][2] =
    {
        { "I ready",          "'am'"  },
        { "he ready",         "'is'"  },
        { "they ready",       "'are'" },
        { "the stacks ready", "'are'" },
        { "the stack ready",  "'is'"  }
    };
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   parser = { 0 };
    struct dj_tests_desc_glr_look   chart = { 0 };
    char                            said[128] = { 0 };
    size_t                          k = 0u;

    (void)d_test_suite_test(_suite,
                            "where nothing reads, the parser says "
                            "why itself: where it stopped, and what could "
                            "have come there (DS8 A)");

    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (d_desc_grammar(session,
                                   ready,
                                   strlen(ready),
                                   NULL,
                                   0u) == 0) ));

    // no session: nothing to check
    if (session == NULL)
    {
        return;
    }

    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "push",
                                   &parser);
    D_TEST_CHECK_TEXT(_suite,
                      "push",
                      d_test_text_cstr(parser.message),
                      d_test_text_cstr("The sentence ended too soon: I "
                                       "expected a number."));
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "pop the",
                                   &parser);
    D_TEST_CHECK(_suite,
                 ( (parser.status == D_DESC_NO_READING)  &&
                   (parser.stop == 4u)                   &&
                   (strstr(parser.message,
                           "'the'") != NULL) ));

    (void)d_test_suite_test(_suite,
                            "a word that agrees is named in the form "
                            "what was read before it asks for, from the "
                            "stacks the parse left, as the chart reader "
                            "names it (DS9 A)");

    // each agreeing sentence, made and read
    for (k = 0; k < sizeof(agree) / sizeof(agree[0]); ++k)
    {
        (void)snprintf(said,
                       sizeof(said),
                       "I could not read on from "
                       "'ready': I expected %s.",
                       agree[k][1]);
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_GLR,
                                       agree[k][0],
                                       &parser);
        d_internal_tests_desc_glr_look(session,
                                       D_DESC_READER_CHART,
                                       agree[k][0],
                                       &chart);
        D_TEST_CHECK_TEXT(_suite,
                          agree[k][0],
                          d_test_text_cstr(parser.message),
                          d_test_text_cstr(said));
        D_TEST_CHECK(_suite,
                     ( (parser.status == D_DESC_NO_READING)  &&
                       (parser.stop == chart.stop)           &&
                       (strcmp(parser.message,
                               chart.message) == 0) ));
    }

    // where nothing was read before it: the form nothing asks for, as the
    // chart reader names it, beside what else a sentence may begin with
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "ready he ready?",
                                   &parser);
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_CHART,
                                   "ready he ready?",
                                   &chart);
    D_TEST_CHECK(_suite,
                 ( (parser.status == D_DESC_NO_READING)  &&
                   (parser.stop == chart.stop)           &&
                   (strstr(parser.message,
                           "'are'") != NULL)             &&
                   (strstr(chart.message,
                           "'are'") != NULL)             &&
                   (strstr(parser.message,
                           "'am'") == NULL)              &&
                   (strstr(parser.message,
                           "'is'") == NULL) ));
    d_desc_free(session);

    return;
}

/**
 * @brief A receiver that takes every reading and says nothing back.
 *
 * @param[in]  _context  unread.
 * @param[in]  _session  unread.
 * @param[in]  _meaning  unread.
 * @param[in]  _dry      unread.
 * @param[out] _reply    no terms.
 * @return D_DESC_OK.
 */
static int
d_internal_tests_desc_glr_take(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    (void)_context;
    (void)_session;
    (void)_meaning;
    (void)_dry;
    _reply->count = 0;

    return D_DESC_OK;
}

/**
 * @brief A put that keeps each line a conversation puts, one after another, a
 *        "|" after each.
 *
 * @param[in,out] _context  the lines, in a buffer of 512 bytes.
 * @param[in]     _text     the line.
 * @param[in]     _size     its size, in bytes.
 * @return 0: go on.
 */
static int
d_internal_tests_desc_glr_put(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    char*   lines = (char*)_context;
    size_t  at    = strlen(lines);

    (void)snprintf(lines + at,
                   512u - at,
                   "%.*s|",
                   (int)_size,
                   _text);

    return 0;
}

/*
d_tests_desc_glr_read_as
  A reading said back as written (L22 A).
  Tests the following:
  - a reading that saw past a slip is said back as it would be written, and one
    whose cost is a construction's own is not (L22 A)
  - a conversation puts the line before the reply
*/
static void
d_tests_desc_glr_read_as(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*                 session = d_desc_new(&dj_desc_en);
    struct dj_desc_receiver         taker = { 0 };
    struct dj_tests_desc_glr_look   look = { 0 };
    char                            lines[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a reading that saw past a slip is said "
                            "back as it would be written, and one whose cost "
                            "is a construction's own is not (L22 A)");

    // no session
    if (session == NULL)
    {
        D_TEST_CHECK(_suite,
                     session != NULL);

        return;
    }

    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "I is ready",
                                   &look);
    D_TEST_CHECK_TEXT(_suite,
                      "I is ready",
                      d_test_text_cstr(look.read_as),
                      d_test_text_cstr("(I read that as: I am ready.)"));
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "the stack are empty",
                                   &look);
    D_TEST_CHECK_TEXT(_suite,
                      "the stack are empty",
                      d_test_text_cstr(look.read_as),
                      d_test_text_cstr("(I read that as: The stack is "
                                       "empty.)"));
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "what is on top?",
                                   &look);
    D_TEST_CHECK(_suite,
                 ( (look.status == D_DESC_OK)  &&
                   (look.penalty != 0u)        &&
                   (look.read_as[0] == '\0') ));
    d_internal_tests_desc_glr_look(session,
                                   D_DESC_READER_GLR,
                                   "I am ready",
                                   &look);
    D_TEST_CHECK(_suite,
                 ( (look.status == D_DESC_OK) &&
                   (look.read_as[0] == '\0') ));

    (void)d_test_suite_test(_suite,
                            "a conversation puts the line before the "
                            "reply");

    taker.object.meta = &dj_desc_receiver_meta;
    taker.name        = "taker";
    taker.context     = NULL;
    taker.accept      = d_internal_tests_desc_glr_take;
    lines[0]      = '\0';
    D_TEST_CHECK(_suite,
                 d_desc_converse(session,
                                 "I is ready. I am ready.",
                                 23u,
                                 &taker,
                                 NULL,
                                 d_internal_tests_desc_glr_put,
                                 lines) == 0);
    D_TEST_CHECK_TEXT(_suite,
                      "lines",
                      d_test_text_cstr(lines),
                      d_test_text_cstr("(I read that as: I am ready.)|"));
    d_desc_free(session);

    return;
}

/*
d_tests_desc_glr
  Step 5's parser's section of the suite.
  Tests the following:
  - d_tests_desc_glr_reader
  - d_tests_desc_glr_alike
  - d_tests_desc_glr_fillers
  - d_tests_desc_glr_new
  - d_tests_desc_glr_empty
  - d_tests_desc_glr_left
  - d_tests_desc_glr_why
  - d_tests_desc_glr_why_inside
  - d_tests_desc_glr_read_as
*/
void
d_tests_desc_glr(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_language   small = dj_desc_en;

    small.grammar = dj_internal_tests_desc_glr_grammar;
    d_tests_desc_glr_reader(_suite,
                            &small);
    d_tests_desc_glr_alike(_suite,
                           &small);
    d_tests_desc_glr_fillers(_suite,
                             &small);
    d_tests_desc_glr_new(_suite,
                         &small);
    d_tests_desc_glr_empty(_suite,
                           &small);
    d_tests_desc_glr_left(_suite,
                          &small);
    d_tests_desc_glr_why(_suite,
                         &small);
    d_tests_desc_glr_why_inside(_suite,
                                &small);
    d_tests_desc_glr_read_as(_suite);

    return;
}
