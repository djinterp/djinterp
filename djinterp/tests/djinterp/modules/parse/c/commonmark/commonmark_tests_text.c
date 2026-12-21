/*******************************************************************************
* djinterp [parse.commonmark]                            commonmark_tests_text.c
*
* The CommonMark suite's text block: escapes resolved and references
* decoded, each flagged, their spans still on the source; and what cannot be
* read, U+0000 and bytes that are not UTF-8, replaced and reported.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header


/*
d_tests_commonmark_text_decoded
  Text as the specification decodes it.
  Tests the following:
  - a backslash escape, a named, a decimal and a hexadecimal reference, in
    one text, DECODED, its span the source's bytes
  - a destination and a title decoded the same way
  - a code span's text literal, its references not decoded
*/
bool
d_tests_commonmark_text_decoded(void)
{
    static const char text[] =
        "\\*a &amp; &#65;&#x42; &copy; `&amp;` [l](/a&amp;b \"t\\\"\")\n";
    static struct dj_tests_commonmark_run run;

    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           text,
                                           strlen(text)));
    const struct dj_parse_commonmark_event* e = &run.events[2];
    D_TEST_REQUIRE( (e->node == (uint8_t)D_PARSE_COMMONMARK_NODE_TEXT)    &&
                    (e->size == 11u)                                      &&
                    (memcmp(e->text,
                            "*a & AB \xC2\xA9 ",
                            11u) == 0)                                    &&
                    ((e->flags & D_PARSE_COMMONMARK_FLAG_DECODED) != 0u)  &&
                    (e->span.offset == 0u)                                &&
                    (e->span.length == 29u) );
    e = d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_CODE);
    D_TEST_REQUIRE( (e != NULL)      &&
                    (e->size == 5u)  &&
                    (memcmp(e->text,
                            "&amp;",
                            5u) == 0) );
    e = d_tests_commonmark_find(&run,
                                D_PARSE_COMMONMARK_NODE_LINK);
    D_TEST_REQUIRE( (e != NULL)           &&
                    (e->size == 4u)       &&
                    (memcmp(e->text,
                            "/a&b",
                            4u) == 0)     &&
                    (e->info_size == 2u)  &&
                    (memcmp(e->info,
                            "t\"",
                            2u) == 0) );
    d_tests_commonmark_close(&run);

    return true;
}

/*
d_tests_commonmark_text_replaced
  What cannot be read.
  Tests the following:
  - U+0000 in text as U+FFFD, a warning at its line and column
  - a byte that is no UTF-8 as U+FFFD, a warning at its place
  - a reference to U+0000 decoded as U+FFFD, with no warning
  - the document read whole all the same
*/
bool
d_tests_commonmark_text_replaced(void)
{
    static const char text[] = "a\0b\n\nc\xFF" "d &#0;\n";
    static struct dj_tests_commonmark_run run;

    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           text,
                                           sizeof(text) - 1u));
    D_TEST_REQUIRE( (run.events[2].size == 5u) &&
                    (memcmp(run.events[2].text,
                            "a\xEF\xBF\xBD" "b",
                            5u) == 0) );
    D_TEST_REQUIRE( (run.events[5].size == 9u) &&
                    (memcmp(run.events[5].text,
                            "c\xEF\xBF\xBD" "d \xEF\xBF\xBD",
                            9u) == 0) );
    D_TEST_REQUIRE( (run.reader.warnings == 2u)  &&
                    (run.reader.errors == 0u)    &&
                    (run.sink.count == 2u) );
    const struct dj_parse_diagnostic* d = d_parse_diag_at(&run.sink,
                                                          0u);
    D_TEST_REQUIRE( (d != NULL)                                              &&
                    (d->domain == (uint16_t)D_PARSE_DIAG_DOMAIN_COMMONMARK)  &&
                    (d->code == (uint16_t)D_PARSE_COMMONMARK_DIAG_NUL)       &&
                    (d->span.line == 1u)                                     &&
                    (d->span.column == 2u) );
    d = d_parse_diag_at(&run.sink,
                        1u);
    D_TEST_REQUIRE( (d != NULL)                                          &&
                    (d->code == (uint16_t)D_PARSE_COMMONMARK_DIAG_UTF8)  &&
                    (d->span.line == 3u)                                 &&
                    (d->span.column == 2u) );
    d_tests_commonmark_close(&run);

    return true;
}
