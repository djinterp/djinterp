/*******************************************************************************
* djinterp [parse.mdoc]                                      mdoc_tests_events.c
*
* The mdoc suite's events block: a page's nodes entered and left or given
* whole, at their depths; spans across lines, line endings and characters of
* more than a byte; and what comes after the end, or after an error.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_events.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/*
d_tests_mdoc_events_document
  A page's nodes as events.
  Tests the following:
  - an empty page: the document entered and left
  - a text line: one text, beginning its line
  - the prologue's macros as elements; sections and subsections as blocks
    of a head and a body; the description as a block of a body
  - each event's depth: the document 0, a section 1, its head 2, the head's
    text 3
*/
bool
d_tests_mdoc_events_document(void)
{
    static const char               page[] =
        ".Dd today\n.Dt T 1\n.Os\n.Sh NAME\n.Nm t\n.Nd a test\n"
        ".Sh DESCRIPTION\ntext\n.Ss Sub\n.Pp\nmore\n";
    static const char               want[] =
        "+document +element:Dd{L} text'today' -element +element:Dt{L} "
        "text'T' text'1' -element +element:Os{L} -element +block:Sh{L} "
        "+head:Sh text'NAME' -head +body:Sh +element:Nm{L} text't' "
        "-element +block:Nd{L} +body:Nd text'a' text'test' -body -block "
        "-body -block +block:Sh{L} +head:Sh text'DESCRIPTION' -head "
        "+body:Sh text'text'{L} +block:Ss{L} +head:Ss text'Sub' -head "
        "+body:Ss +element:Pp{L} -element text'more'{L} -body -block -body "
        "-block -document";
    static struct dj_tests_mdoc_run run;
    char                            trace[D_TESTS_MDOC_TRACE] = {0};

    // an empty page, and a text line alone
    D_TEST_REQUIRE(d_tests_mdoc_trace("",
                                      D_PARSE_MDOC_OPT_NONE,
                                      D_TESTS_MDOC_ALL_FLAGS,
                                      trace,
                                      sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          "+document -document") == 0);
    D_TEST_REQUIRE(d_tests_mdoc_trace("hello world\n",
                                      D_PARSE_MDOC_OPT_NONE,
                                      D_TESTS_MDOC_ALL_FLAGS,
                                      trace,
                                      sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          "+document text'hello world'{L} -document") == 0);

    // a page's prologue, sections and text
    D_TEST_REQUIRE(d_tests_mdoc_trace(page,
                                      D_PARSE_MDOC_OPT_NONE,
                                      D_PARSE_MDOC_FLAG_LINE,
                                      trace,
                                      sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          want) == 0);

    // depths: the document 0, a section 1, its head 2, the head's text 3
    D_TEST_REQUIRE(d_tests_mdoc_read(&run,
                                     page,
                                     strlen(page),
                                     D_PARSE_MDOC_OPT_NONE));

    const size_t at = d_tests_mdoc_find(&run,
                                        0u,
                                        D_PARSE_MDOC_NODE_BLOCK,
                                        D_PARSE_MDOC_MACRO_SH);

    D_TEST_REQUIRE(at + 2u < run.count);
    D_TEST_REQUIRE( (run.events[0].depth == 0u)        &&
                    (run.events[at].depth == 1u)       &&
                    (run.events[at + 1u].depth == 2u)  &&
                    (run.events[at + 2u].depth == 3u) );
    D_TEST_REQUIRE( (run.reader.errors == 0u) &&
                    (run.reader.warnings == 0u) );
    d_tests_mdoc_close(&run);

    return true;
}

/**
 * @brief Whether a run's event at a place has a span.
 *
 * @param[in] _run     the run.
 * @param[in] _at      the event's place.
 * @param[in] _offset  its first byte.
 * @param[in] _length  its bytes.
 * @param[in] _line    its line, from 1.
 * @param[in] _column  its column, from 1, in characters.
 * @return true where it has.
 */
static
bool
d_internal_span_is(
    const struct dj_tests_mdoc_run* _run,
    size_t                          _at,
    uint32_t                        _offset,
    uint32_t                        _length,
    uint32_t                        _line,
    uint32_t                        _column
)
{
    // no such event
    if (_at >= _run->count)
    {
        return false;
    }

    const struct dj_parse_span* s = &_run->events[_at].span;

    return ( (s->offset == _offset)  &&
             (s->length == _length)  &&
             (s->line == _line)      &&
             (s->column == _column) );
}

/*
d_tests_mdoc_events_spans
  Each node's span.
  Tests the following:
  - a macro line's element over its line, its CR not among its bytes
  - words at their bytes, a character escape's over its escape
  - a block from its macro to its closing macro's line
  - an argument over its flag and its value, a quoted value with its quotes
  - a text line over its line
  - columns counted in characters: a word after "é" one column nearer than
    its byte
*/
bool
d_tests_mdoc_events_spans(void)
{
    static const char               page[] =
        ".Ar  file \\(em \xC3\xA9t\xC3\xA9\r\n"
        ".Bl -width \"Ds x\"\r\n"
        "\xC3\xA9 x\r\n"
        ".El\r\n";
    static struct dj_tests_mdoc_run run;

    D_TEST_REQUIRE(d_tests_mdoc_read(&run,
                                     page,
                                     strlen(page),
                                     D_PARSE_MDOC_OPT_NONE));
    D_TEST_REQUIRE(run.count == 15u);

    // .Ar's element and its words: "file", the em dash's escape, "été"
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      1u,
                                      0u,
                                      20u,
                                      1u,
                                      1u));
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      2u,
                                      5u,
                                      4u,
                                      1u,
                                      6u));
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      3u,
                                      10u,
                                      4u,
                                      1u,
                                      11u));
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      4u,
                                      15u,
                                      5u,
                                      1u,
                                      16u));

    // the list, from .Bl to .El; its argument; the quoted value; the text
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      6u,
                                      22u,
                                      28u,
                                      2u,
                                      1u));
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      7u,
                                      26u,
                                      13u,
                                      2u,
                                      5u));
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      8u,
                                      33u,
                                      6u,
                                      2u,
                                      12u));
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      11u,
                                      41u,
                                      4u,
                                      3u,
                                      1u));
    d_tests_mdoc_close(&run);

    // columns count characters: "file" at byte 7, column 7
    D_TEST_REQUIRE(d_tests_mdoc_read(&run,
                                     ".Ar \xC3\xA9 file\n",
                                     12u,
                                     D_PARSE_MDOC_OPT_NONE));
    D_TEST_REQUIRE(d_internal_span_is(&run,
                                      3u,
                                      7u,
                                      4u,
                                      1u,
                                      7u));
    d_tests_mdoc_close(&run);

    return true;
}

/*
d_tests_mdoc_events_after_end
  The calls after the last event.
  Tests the following:
  - END given again at every call after it
  - a page nested past a reader's limit: ERROR from the first call, the
    error reported once and counted, and ERROR again at every call after
*/
bool
d_tests_mdoc_events_after_end(void)
{
    static const char               deep[] = ".Bd\n.Bd\n.Bd\nx\n";
    static struct dj_tests_mdoc_run run;
    struct dj_parse_mdoc_event      e      = {0};

    // END, and END again
    D_TEST_REQUIRE(d_tests_mdoc_read(&run,
                                     ".Sh A\n",
                                     6u,
                                     D_PARSE_MDOC_OPT_NONE));
    D_TEST_REQUIRE( (d_parse_mdoc_next(&run.reader,
                                       &e) ==
                     (int)D_PARSE_MDOC_EVENT_END) &&
                    (d_parse_mdoc_next(&run.reader,
                                       &e) ==
                     (int)D_PARSE_MDOC_EVENT_END) );
    d_tests_mdoc_close(&run);

    // past a limit of 3: ERROR, and ERROR again, the error once
    d_tests_mdoc_open(&run,
                      deep,
                      strlen(deep),
                      true,
                      D_PARSE_MDOC_OPT_NONE);
    d_tests_mdoc_storage(&run.reader,
                         0u);
    d_parse_mdoc_reader_depth(&run.reader,
                              3u);
    D_TEST_REQUIRE( (d_parse_mdoc_next(&run.reader,
                                       &e) ==
                     (int)D_PARSE_MDOC_EVENT_ERROR) &&
                    (d_parse_mdoc_next(&run.reader,
                                       &e) ==
                     (int)D_PARSE_MDOC_EVENT_ERROR) );
    D_TEST_REQUIRE(run.reader.errors == 1u);
    D_TEST_REQUIRE( (run.sink.count >= 1u) &&
                    (run.items[run.sink.count - 1u].code ==
                     (uint16_t)D_PARSE_MDOC_DIAG_TOO_DEEP) );
    d_tests_mdoc_close(&run);

    return true;
}
