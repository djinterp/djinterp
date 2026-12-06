/*******************************************************************************
* djinterp [c][desc]                                    desc_session_tests_glr.c
*
*   Step 5's parser tested (desc_glr.c, the parser plan's step 5): a session
* reads with it, and with the chart reader it replaced when told to; the two
* read a small grammar's sentences alike - their meanings in order, their
* penalties, and what is said where nothing reads; a filler word is left out
* at a cost of 1, which the penalty leaves out and the report names, while a
* construction that reads the filler is the better reading (DS6 A); a filler
* is never read as a new word, by either reader (DS7 A); and a grammar with a
* category that reads no words is read by the chart.
*
*
* path:      /tests/djinterp/c/desc/desc_session_tests_glr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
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
static const char* const d_tests_desc_glr_grammar[] =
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
// in order, the words left out, and what is said where nothing reads
struct dj_tests_desc_glr_look
{
    int        status;
    unsigned   count;
    unsigned   penalty;   // the first reading's
    char       first[256];
    char       meanings[1024];
    char       costs[128];
    char       ignored[128];
    char       message[D_DESC_REPORT_TEXT];
};

static void
d_tests_desc_glr_look(
    struct dj_desc*                   _session,
    unsigned                          _reader,
    const char*                       _sentence,
    struct dj_tests_desc_glr_look*    _out
)
{
    struct dj_desc_report   report;
    char                    one[256];
    size_t                  at = 0;
    size_t                  c = 0;
    unsigned                k;

    memset(_out, 0, sizeof(*_out));
    (void)d_desc_set_reader(_session, _reader);
    _out->status = d_desc_read(_session, _sentence, strlen(_sentence),
                               &report);
    _out->count  = report.count;

    for (k = 0; (k < report.count) && (at + 1u < sizeof(_out->meanings)) &&
                (c + 1u < sizeof(_out->costs)); ++k)
    {
        (void)d_desc_term_write(_session, report.readings[k].meaning, one,
                                sizeof(one));

        if (k == 0u)
        {
            (void)snprintf(_out->first, sizeof(_out->first), "%s", one);
            _out->penalty = report.readings[0].penalty;
        }

        at += (size_t)snprintf(_out->meanings + at,
                               sizeof(_out->meanings) - at, "%s%s",
                               (k != 0u) ? " | " : "", one);
        c  += (size_t)snprintf(_out->costs + c, sizeof(_out->costs) - c,
                               " %u+%u", report.readings[k].penalty,
                               report.readings[k].left_out);
    }

    (void)snprintf(_out->ignored, sizeof(_out->ignored), "%s",
                   report.ignored);
    (void)snprintf(_out->message, sizeof(_out->message), "%s",
                   report.message);

    return;
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

static void
d_tests_desc_glr_reader(
    struct dj_test_suite*            _suite,
    const struct dj_desc_language*   _language
)
{
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   look;

    (void)d_test_suite_test(_suite, "a session reads with step 5's parser, "
                            "and with the chart reader when told to");

    D_TEST_CHECK(_suite, session != NULL);

    if (session == NULL)
    {
        return;
    }

    D_TEST_CHECK(_suite, d_desc_reader(session) ==
                         ( (D_CFG_DESC_GLR == 1) ? D_DESC_READER_GLR
                                                 : D_DESC_READER_CHART ));
    d_tests_desc_glr_look(session, d_desc_reader(session), "push 5", &look);
    D_TEST_CHECK_TEXT(_suite, "push 5", d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(command (clause push (obj 5)))"));
    D_TEST_CHECK(_suite, d_desc_set_reader(session, D_DESC_READER_CHART) ==
                         D_DESC_OK);
    d_tests_desc_glr_look(session, D_DESC_READER_CHART, "pop 3", &look);
    D_TEST_CHECK(_suite, (look.status == D_DESC_OK) &&
                         (d_desc_reader(session) == D_DESC_READER_CHART));

    (void)d_test_suite_test(_suite, "a reader there is not, or one the "
                            "build left out, is refused");

    D_TEST_CHECK(_suite, d_desc_set_reader(session, 7u) ==
                         D_DESC_BAD_ARGUMENT);
    D_TEST_CHECK(_suite, d_desc_set_reader(NULL, D_DESC_READER_GLR) ==
                         D_DESC_BAD_ARGUMENT);
    D_TEST_CHECK(_suite, d_desc_reader(session) == D_DESC_READER_CHART);
    D_TEST_CHECK(_suite, d_desc_set_reader(session, D_DESC_READER_GLR) ==
                         ( (D_CFG_DESC_GLR == 1) ? D_DESC_OK
                                                 : D_DESC_BAD_ARGUMENT ));
    d_desc_free(session);

    return;
}

// sentences of the small grammar, read and not: the two readers alike
static const char* const d_tests_desc_glr_sentences[] =
{
    "push 5", "pop three", "add 1, 2 and 3", "add 1, 2, and 3",
    "add 1 and 2", "add 1, and 2", "what is 5?", "push 5 6", "pop the",
    "add 1, 2", "push", "please push 5", "pop just 2", "please pop 5",
    "push 5 please", NULL
};

static void
d_tests_desc_glr_alike(
    struct dj_test_suite*            _suite,
    const struct dj_desc_language*   _language
)
{
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   parser;
    struct dj_tests_desc_glr_look   chart;
    size_t                          i;

    (void)d_test_suite_test(_suite, "the parser and the chart reader read "
                            "alike: the first meaning, its penalty, and "
                            "where nothing reads, what is said");

    for (i = 0; (session != NULL) && (d_tests_desc_glr_sentences[i] != NULL);
         ++i)
    {
        d_tests_desc_glr_look(session, D_DESC_READER_GLR,
                              d_tests_desc_glr_sentences[i], &parser);
        d_tests_desc_glr_look(session, D_DESC_READER_CHART,
                              d_tests_desc_glr_sentences[i], &chart);

        // "please pop 5": the chart reads "please"; the parser reads it,
        // and also leaves it out at a cost, a second reading
        D_TEST_CHECK_TEXT(_suite, d_tests_desc_glr_sentences[i],
                          d_test_text_cstr(parser.first),
                          d_test_text_cstr(chart.first));
        D_TEST_CHECK(_suite, (parser.status == chart.status) &&
                             (parser.penalty == chart.penalty) &&
                             (strcmp(parser.message, chart.message) == 0));
    }

    d_desc_free(session);

    return;
}

static void
d_tests_desc_glr_fillers(
    struct dj_test_suite*            _suite,
    const struct dj_desc_language*   _language
)
{
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   look;

    if ( (session == NULL) ||
         (d_desc_set_reader(session, D_DESC_READER_GLR) != D_DESC_OK) )
    {
        d_desc_free(session);

        return;
    }

    (void)d_test_suite_test(_suite, "a filler word is left out at a cost of "
                            "1, which the penalty leaves out, and the report "
                            "names it (DS6 A)");

    d_tests_desc_glr_look(session, D_DESC_READER_GLR, "please push 5", &look);
    D_TEST_CHECK_TEXT(_suite, "please push 5",
                      d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(command (clause push (obj 5)))"));
    D_TEST_CHECK_TEXT(_suite, "its cost", d_test_text_cstr(look.costs),
                      d_test_text_cstr(" 0+1"));
    D_TEST_CHECK_TEXT(_suite, "ignored", d_test_text_cstr(look.ignored),
                      d_test_text_cstr("'please'"));
    d_tests_desc_glr_look(session, D_DESC_READER_GLR, "push just 5", &look);
    D_TEST_CHECK_TEXT(_suite, "push just 5", d_test_text_cstr(look.ignored),
                      d_test_text_cstr("'just'"));
    d_tests_desc_glr_look(session, D_DESC_READER_GLR, "push 5", &look);
    D_TEST_CHECK( _suite, (strcmp(look.costs, " 0+0") == 0) &&
                          (look.ignored[0] == '\0') );

    (void)d_test_suite_test(_suite, "a construction that reads the filler "
                            "is the better reading");

    d_tests_desc_glr_look(session, D_DESC_READER_GLR, "please pop 5", &look);
    D_TEST_CHECK_TEXT(_suite, "please pop 5",
                      d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(command (clause pop (obj 5)) "
                                       "(please)) | (command (clause pop "
                                       "(obj 5)))"));
    D_TEST_CHECK_TEXT(_suite, "their costs", d_test_text_cstr(look.costs),
                      d_test_text_cstr(" 0+0 0+1"));
    D_TEST_CHECK(_suite, look.ignored[0] == '\0');
    d_desc_free(session);

    return;
}

static void
d_tests_desc_glr_new(
    struct dj_test_suite*            _suite,
    const struct dj_desc_language*   _language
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
    struct dj_tests_desc_glr_look   look;
    char                            said[D_DESC_REPORT_TEXT];
    size_t                          r;

    (void)d_test_suite_test(_suite, "a word the lexicon has as a filler is "
                            "never read as a new word, by either reader "
                            "(DS7 A)");

    D_TEST_CHECK(_suite, (session != NULL) &&
                         (d_desc_grammar(session, go, strlen(go), NULL,
                                         0u) == 0));
    said[0] = '\0';

    for (r = 0; (session != NULL) && (r < 2u); ++r)
    {
        // a word no lexicon has is still a new noun, at a penalty of 1
        d_tests_desc_glr_look(session, readers[r], "go blicket", &look);
        D_TEST_CHECK_TEXT(_suite, "go blicket",
                          d_test_text_cstr(look.meanings),
                          d_test_text_cstr("(command (clause go (to "
                                           "blicket*)))"));
        D_TEST_CHECK(_suite, look.penalty == 1u);

        // "please" is left out, and is not where one goes: one reading
        d_tests_desc_glr_look(session, readers[r], "go please", &look);
        D_TEST_CHECK_TEXT(_suite, "go please",
                          d_test_text_cstr(look.meanings),
                          d_test_text_cstr("(command (clause go))"));
        D_TEST_CHECK_TEXT(_suite, "ignored", d_test_text_cstr(look.ignored),
                          d_test_text_cstr("'please'"));
        D_TEST_CHECK(_suite, (look.status == D_DESC_OK) &&
                             (look.penalty == 0u));

        // where only a new word would read, nothing reads, and both
        // readers say the same of it
        d_tests_desc_glr_look(session, readers[r], "drop kindly", &look);
        D_TEST_CHECK(_suite, (look.status == D_DESC_NO_READING) &&
                             (look.count == 0u) &&
                             (look.message[0] != '\0'));
        D_TEST_CHECK(_suite, (r == 0u) || (strcmp(said, look.message) == 0));
        (void)snprintf(said, sizeof(said), "%s", look.message);
    }

    d_desc_free(session);

    return;
}

static void
d_tests_desc_glr_chart(
    struct dj_test_suite*            _suite,
    const struct dj_desc_language*   _language
)
{
    static const char* const idle =
        "S g.idle : [please] => (command (clause idle))\n";
    struct dj_desc*                 session = d_desc_new(_language);
    struct dj_tests_desc_glr_look   look;

    (void)d_test_suite_test(_suite, "a grammar with a category that reads "
                            "no words is read by the chart reader");

    D_TEST_CHECK(_suite, (session != NULL) &&
                         (d_desc_grammar(session, idle, strlen(idle), NULL,
                                         0u) == 0));
    d_tests_desc_glr_look(session, D_DESC_READER_GLR, "please", &look);
    D_TEST_CHECK_TEXT(_suite, "please", d_test_text_cstr(look.meanings),
                      d_test_text_cstr("(command (clause idle))"));
    D_TEST_CHECK(_suite, d_desc_reader(session) == D_DESC_READER_CHART);
    d_tests_desc_glr_look(session, D_DESC_READER_GLR, "push 5", &look);
    D_TEST_CHECK(_suite, (look.status == D_DESC_OK) &&
                         (d_desc_reader(session) == D_DESC_READER_CHART));
    d_desc_free(session);

    return;
}

void
d_tests_desc_glr(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_language   small = d_desc_en;

    small.grammar = d_tests_desc_glr_grammar;
    d_tests_desc_glr_reader(_suite, &small);
    d_tests_desc_glr_alike(_suite, &small);
    d_tests_desc_glr_fillers(_suite, &small);
    d_tests_desc_glr_new(_suite, &small);
    d_tests_desc_glr_chart(_suite, &small);

    return;
}
