/*******************************************************************************
* djinterp [parse.mdoc]                                        mdoc_tests_text.c
*
* The mdoc suite's text block: text lines, as written; a blank line, read as
* .sp where text fills; lines continued; text in a literal context; a
* byte-order mark and CRLF endings; and what cannot be read, replaced by
* U+FFFD and said at its place.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/*
d_tests_mdoc_text_lines
  Text lines.
  Tests the following:
  - a text line one text, its trailing spaces not its own, its inner and
    leading ones as written
  - a blank line where text fills: an .sp implied, flagged so, and a note
  - a line continued by a backslash at its end, joined to the next
  - text in a literal display flagged literal, a blank line there an empty
    line, and no note
  - a byte-order mark passed over, CRLF endings read as LF
*/
bool
d_tests_mdoc_text_lines(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("first line  \n\nsecond\n  "
                                         "leading\ncont\\\ninued\n.Bd "
                                         "-literal\n\n  lit\n.Ed\n",
                                         D_PARSE_MDOC_FLAG_LINE |
                                         D_PARSE_MDOC_FLAG_IMPLIED |
                                         D_PARSE_MDOC_FLAG_LITERAL,
                                         "+document text'first line'{L} "
                                         "+element:sp{LI} -element "
                                         "text'second'{L} text'  leading'{L} "
                                         "text'continued'{L} +block:Bd{L} "
                                         "+argument:Bd-literal -argument "
                                         "+body:Bd text''{LX} text'  lit'{LX} "
                                         "-body -block -document",
                                         "2:1:blank"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("\xEF\xBB\xBF.Ar x\r\ny\r\n",
                                         D_PARSE_MDOC_FLAG_LINE,
                                         "+document +element:Ar{L} text'x' "
                                         "-element text'y'{L} -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_text_replaced
  What cannot be read.
  Tests the following:
  - U+0000 as U+FFFD, said as NUL at its place
  - each byte that begins no UTF-8 character as U+FFFD, said at its place
  - a character cut off by the line's end as U+FFFD
  - the text flagged decoded and replaced; each said a warning
*/
bool
d_tests_mdoc_text_replaced(void)
{
    static const char               page[] = "a\0b \xFF\xFE c\n.Ar \xC3\n";
    static const char               want[] = "a\xEF\xBF\xBD" "b "
                                             "\xEF\xBF\xBD\xEF\xBF\xBD c";
    static struct dj_tests_mdoc_run run;

    D_TEST_REQUIRE(d_tests_mdoc_read(&run,
                                     page,
                                     sizeof(page) - 1u,
                                     D_PARSE_MDOC_OPT_NONE));
    D_TEST_REQUIRE(run.count == 6u);
    D_TEST_REQUIRE( (run.events[1].size == strlen(want)) &&
                    (memcmp(run.events[1].text,
                            want,
                            strlen(want)) == 0) );
    D_TEST_REQUIRE(run.events[1].flags ==
                   (D_PARSE_MDOC_FLAG_LINE |
                    D_PARSE_MDOC_FLAG_DECODED |
                    D_PARSE_MDOC_FLAG_REPLACED));
    D_TEST_REQUIRE( (run.events[3].size == 3u) &&
                    (memcmp(run.events[3].text,
                            "\xEF\xBF\xBD",
                            3u) == 0) );

    // each said where it stands
    D_TEST_REQUIRE(run.sink.count == 4u);
    D_TEST_REQUIRE( (run.items[0].code == (uint16_t)D_PARSE_MDOC_DIAG_NUL)  &&
                    (run.items[0].span.line == 1u)                          &&
                    (run.items[0].span.column == 2u) );
    D_TEST_REQUIRE( (run.items[1].code == (uint16_t)D_PARSE_MDOC_DIAG_UTF8)  &&
                    (run.items[1].span.column == 5u)                         &&
                    (run.items[2].code == (uint16_t)D_PARSE_MDOC_DIAG_UTF8)  &&
                    (run.items[2].span.column == 6u) );
    D_TEST_REQUIRE( (run.items[3].code == (uint16_t)D_PARSE_MDOC_DIAG_UTF8)  &&
                    (run.items[3].span.line == 2u)                           &&
                    (run.items[3].span.column == 5u) );
    D_TEST_REQUIRE(run.reader.warnings == 4u);
    d_tests_mdoc_close(&run);

    return true;
}
