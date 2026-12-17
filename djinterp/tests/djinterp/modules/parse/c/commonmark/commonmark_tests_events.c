/*******************************************************************************
* djinterp [parse.commonmark]                          commonmark_tests_events.c
*
* The CommonMark suite's events block: every block and every inline, entered
* and left or given whole; spans across lines and line endings; the flags,
* levels, markers and starts; and what comes after the end.
*
*
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_events.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header


/*
d_tests_commonmark_events_blocks
  Every block a document holds.
  Tests the following:
  - the document, a heading, a quote, a list and its items, a paragraph
    entered and left; a code block, fenced and indented, an HTML block and a
    thematic break each one event with its text
  - each event's depth
  - an underline under definitions alone: a thematic break, or text
*/
bool
d_tests_commonmark_events_blocks(void)
{
    static const char                     text[] =
        "# H\n\n> q\n\n- a\n- b\n\n```c\nx\n```\n\n    code\n\n"
        "<div>\nh\n</div>\n\n---\npara\n";
    static const char                     want[] =
        "+document +heading text'H' -heading +block_quote +paragraph text'q' "
        "-paragraph -block_quote +list +item +paragraph text'a' -paragraph "
        "-item +item +paragraph text'b' -paragraph -item -list "
        "code_block'x\n' code_block'code\n' html_block'<div>\nh\n</div>\n' "
        "thematic_break +paragraph text'para' -paragraph -document";
    static struct dj_tests_commonmark_run run;
    char                                  trace[D_TESTS_COMMONMARK_TRACE] =
        {0};

    D_TEST_REQUIRE(d_tests_commonmark_trace(text,
                                            trace,
                                            sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          want) == 0);

    // depths: the document 0, its blocks 1, an item's paragraph 3
    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           text,
                                           strlen(text)));
    D_TEST_REQUIRE( (run.events[0].depth == 0u) &&
                    (run.events[1].depth == 1u) &&
                    (run.events[2].depth == 2u) );
    D_TEST_REQUIRE( (run.events[11].node ==
                     (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH) &&
                    (run.events[11].depth == 3u) );
    d_tests_commonmark_close(&run);

    // an underline under definitions alone: a thematic break where it is
    // one, the paragraph's text where it is not
    D_TEST_REQUIRE(d_tests_commonmark_trace("[a]: /u\n---\n",
                                            trace,
                                            sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          "+document thematic_break -document") == 0);
    D_TEST_REQUIRE(d_tests_commonmark_trace("[a]: /u\n-\n",
                                            trace,
                                            sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          "+document +paragraph text'-' -paragraph "
                          "-document") == 0);

    return true;
}

/*
d_tests_commonmark_events_inlines
  Every inline a paragraph holds.
  Tests the following:
  - text, a soft and a hard break, a code span, raw HTML, emphasis, strong
    emphasis, a link and an image, with their texts and destinations
  - an empty document: the document alone
*/
bool
d_tests_commonmark_events_inlines(void)
{
    static const char                     text[] =
        "a *b* **c** `d`\ne  \nf <i> [g](/u) ![h](/v)\n";
    static const char                     want[] =
        "+document +paragraph text'a ' +emph text'b' -emph text' ' +strong "
        "text'c' -strong text' ' code'd' softbreak text'e' linebreak "
        "text'f ' html_inline'<i>' text' ' +link text'g' -link text' ' "
        "+image text'h' -image -paragraph -document";
    static struct dj_tests_commonmark_run run;
    char                                  trace[D_TESTS_COMMONMARK_TRACE] =
        {0};

    D_TEST_REQUIRE(d_tests_commonmark_trace(text,
                                            trace,
                                            sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          want) == 0);

    // a link's and an image's destination are their events' text
    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           text,
                                           strlen(text)));
    const struct dj_parse_commonmark_event* e =
        d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_LINK);
    D_TEST_REQUIRE( (e != NULL)          &&
                    (e->size == 2u)      &&
                    (memcmp(e->text,
                            "/u",
                            2u) == 0) );
    e = d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_IMAGE);
    D_TEST_REQUIRE( (e != NULL)          &&
                    (e->size == 2u)      &&
                    (memcmp(e->text,
                            "/v",
                            2u) == 0) );
    d_tests_commonmark_close(&run);

    D_TEST_REQUIRE(d_tests_commonmark_trace("",
                                            trace,
                                            sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          "+document -document") == 0);

    return true;
}

/*
d_tests_commonmark_events_spans
  Where each event stands.
  Tests the following:
  - a block's span from its marker to its last line's end, an inline's its
    own bytes, entering and leaving alike
  - lines ended by LF, CR LF and CR alike; columns counted in code points
  - a byte-order mark passed over, counting no column
*/
bool
d_tests_commonmark_events_spans(void)
{
    static const char crlf[] = "> a\r\n> *b*\r\n\r\nc\rd\xC3\xA9 `e`\n";
    static const char bom[]  = "\xEF\xBB\xBF# T\n";
    static struct dj_tests_commonmark_run run;

    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           crlf,
                                           strlen(crlf)));
    // the quote: from its > to the end of "> *b*"
    D_TEST_REQUIRE(d_tests_commonmark_event_is(
                       &run,
                       1u,
                       D_PARSE_COMMONMARK_EVENT_ENTER,
                       D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE,
                       1u,
                       1u,
                       10u));
    // the emphasis on the second line, its column after "> "
    D_TEST_REQUIRE(d_tests_commonmark_event_is(&run,
                                               5u,
                                               D_PARSE_COMMONMARK_EVENT_ENTER,
                                               D_PARSE_COMMONMARK_NODE_EMPH,
                                               2u,
                                               3u,
                                               3u));
    D_TEST_REQUIRE(d_tests_commonmark_event_is(&run,
                                               7u,
                                               D_PARSE_COMMONMARK_EVENT_EXIT,
                                               D_PARSE_COMMONMARK_NODE_EMPH,
                                               2u,
                                               3u,
                                               3u));
    // after a CR alone, line 5; the code span after an é, a column apart
    D_TEST_REQUIRE(d_tests_commonmark_event_is(&run,
                                               14u,
                                               D_PARSE_COMMONMARK_EVENT_LEAF,
                                               D_PARSE_COMMONMARK_NODE_CODE,
                                               5u,
                                               4u,
                                               3u));
    d_tests_commonmark_close(&run);

    // a byte-order mark: the heading at column 1, offset 3
    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           bom,
                                           strlen(bom)));
    D_TEST_REQUIRE(d_tests_commonmark_event_is(&run,
                                               1u,
                                               D_PARSE_COMMONMARK_EVENT_ENTER,
                                               D_PARSE_COMMONMARK_NODE_HEADING,
                                               1u,
                                               1u,
                                               3u));
    D_TEST_REQUIRE(run.events[1].span.offset == 3u);
    d_tests_commonmark_close(&run);

    return true;
}

/*
d_tests_commonmark_events_flags
  What more each event says of its node.
  Tests the following:
  - a list's ORDERED and TIGHT, its start and marker, its items' alike
  - a code block's FENCED, its marker and info; a heading's SETEXT and level
  - a link's AUTOLINK and EMAIL, TITLED and REFERENCE
  - NESTED on a block in a quote or an item, not on one in the document
*/
bool
d_tests_commonmark_events_flags(void)
{
    static const char text[] =
        "3) a\n4) b\n\nT\n=\n\n~~~ sh\nx\n~~~\n\n<a@b.c> <http://d> "
        "[r] [t](/u \"T\")\n\n[r]: /w\n\n> # Q\n";
    static struct dj_tests_commonmark_run run;

    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           text,
                                           strlen(text)));
    const struct dj_parse_commonmark_event* e =
        d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_LIST);
    D_TEST_REQUIRE( (e != NULL)                                            &&
                    (e->start == 3u)                                       &&
                    (e->marker == ')')                                     &&
                    ((e->flags & D_PARSE_COMMONMARK_FLAG_ORDERED) != 0u)   &&
                    ((e->flags & D_PARSE_COMMONMARK_FLAG_TIGHT) != 0u)     &&
                    ((e->flags & D_PARSE_COMMONMARK_FLAG_NESTED) == 0u) );
    e = d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_ITEM);
    D_TEST_REQUIRE( (e != NULL) &&
                    ((e->flags & D_PARSE_COMMONMARK_FLAG_TIGHT) != 0u) );
    e = d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_HEADING);
    D_TEST_REQUIRE( (e != NULL)                                            &&
                    (e->level == 1u)                                       &&
                    ((e->flags & D_PARSE_COMMONMARK_FLAG_SETEXT) != 0u) );
    e = d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_CODE_BLOCK);
    D_TEST_REQUIRE( (e != NULL)                                         &&
                    (e->marker == '~')                                  &&
                    ((e->flags & D_PARSE_COMMONMARK_FLAG_FENCED) != 0u) &&
                    (e->info_size == 2u)                                &&
                    (memcmp(e->info,
                            "sh",
                            2u) == 0) );
    e = d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_LINK);
    D_TEST_REQUIRE( (e != NULL)                                      &&
                    (e->flags == (D_PARSE_COMMONMARK_FLAG_AUTOLINK |
                                  D_PARSE_COMMONMARK_FLAG_EMAIL))    &&
                    (e->size == 12u)                                 &&
                    (memcmp(e->text,
                            "mailto:a@b.c",
                            12u) == 0) );
    D_TEST_REQUIRE( (run.events[22].node ==
                     (uint8_t)D_PARSE_COMMONMARK_NODE_LINK) &&
                    (run.events[22].flags ==
                     D_PARSE_COMMONMARK_FLAG_AUTOLINK) );
    D_TEST_REQUIRE( (run.events[26].node ==
                     (uint8_t)D_PARSE_COMMONMARK_NODE_LINK) &&
                    (run.events[26].flags ==
                     D_PARSE_COMMONMARK_FLAG_REFERENCE)     &&
                    (run.events[26].size == 2u) );
    D_TEST_REQUIRE( (run.events[30].node ==
                     (uint8_t)D_PARSE_COMMONMARK_NODE_LINK)                  &&
                    (run.events[30].flags == D_PARSE_COMMONMARK_FLAG_TITLED) &&
                    (run.events[30].info_size == 1u) );
    // the setext heading's span takes in its underline
    D_TEST_REQUIRE(d_tests_commonmark_event_is(&run,
                                               13u,
                                               D_PARSE_COMMONMARK_EVENT_ENTER,
                                               D_PARSE_COMMONMARK_NODE_HEADING,
                                               4u,
                                               1u,
                                               3u));
    // the heading in the quote is NESTED; the first one is not
    D_TEST_REQUIRE( (run.events[35].node ==
                     (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING)  &&
                    ((run.events[35].flags &
                      D_PARSE_COMMONMARK_FLAG_NESTED) != 0u)    &&
                    ((run.events[13].flags &
                      D_PARSE_COMMONMARK_FLAG_NESTED) == 0u) );
    d_tests_commonmark_close(&run);

    return true;
}

/*
d_tests_commonmark_events_after_end
  What a reader gives once it has given its last.
  Tests the following:
  - END again at every call after the document is left
  - ERROR again at every call after a limit stops it, reported once
*/
bool
d_tests_commonmark_events_after_end(void)
{
    static struct dj_tests_commonmark_run run;

    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           "a\n",
                                           2u));
    D_TEST_REQUIRE( (d_parse_commonmark_next(&run.reader,
                                             NULL) ==
                     (int)D_PARSE_COMMONMARK_EVENT_END) &&
                    (d_parse_commonmark_next(&run.reader,
                                             NULL) ==
                     (int)D_PARSE_COMMONMARK_EVENT_END) );
    d_tests_commonmark_close(&run);

    // nested past the limit: an error, and then again, reported once
    d_tests_commonmark_open(&run,
                            "> > > a\n",
                            8u,
                            false);
    d_tests_commonmark_storage(&run.reader,
                               0u);
    d_parse_commonmark_reader_depth(&run.reader,
                                    3u);
    D_TEST_REQUIRE(d_parse_commonmark_next(&run.reader,
                                           NULL) ==
                   (int)D_PARSE_COMMONMARK_EVENT_ERROR);
    const uint32_t errors = run.reader.errors;

    D_TEST_REQUIRE( (d_parse_commonmark_next(&run.reader,
                                             NULL) ==
                     (int)D_PARSE_COMMONMARK_EVENT_ERROR) &&
                    (run.reader.errors == errors)         &&
                    (errors == 1u) );
    d_tests_commonmark_close(&run);

    return true;
}
