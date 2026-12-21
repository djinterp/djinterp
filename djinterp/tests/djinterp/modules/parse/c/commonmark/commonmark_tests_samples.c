/*******************************************************************************
* djinterp [parse.commonmark]                         commonmark_tests_samples.c
*
* The CommonMark suite's samples block: the pages a man page renderer reads,
* written for it (data/, from the renderer's work of 2026.11.24). The page of
* prose renders as its expected HTML, which two other CommonMark readers
* give too; each refused page holds the construct its name says at the line
* and column the renderer's note gives.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_samples.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header


// dj_tests_commonmark_refusal
//   struct: one refused page: its name under data/, the node that holds the
// construct, a flag the node must have (0 for none), and where it starts.
struct dj_tests_commonmark_refusal
{
    const char* name;
    int         node;
    uint16_t    flag;
    uint8_t     level;
    uint32_t    line;
    uint32_t    column;
};

/*
d_tests_commonmark_samples_prose
  A page of prose with every construct a man page renders.
  Tests the following:
  - read to its end with nothing reported
  - rendered, its HTML the expected HTML; a checkout's CRs in either file
    left aside
*/
bool
d_tests_commonmark_samples_prose(void)
{
    static char                           html[D_TESTS_COMMONMARK_HTML];
    static char                           want[D_TESTS_COMMONMARK_HTML];
    static struct dj_tests_commonmark_run run;

    const struct dj_tests_commonmark_datum* page =
        d_tests_commonmark_datum("djinterp.prose.txt");
    const struct dj_tests_commonmark_datum* expected =
        d_tests_commonmark_datum("djinterp.prose.expected");
    D_TEST_REQUIRE( (page != NULL)      &&
                    (expected != NULL)  &&
                    (expected->size < sizeof(want)) );

    D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                           (const char*)page->bytes,
                                           page->size));
    D_TEST_REQUIRE( (run.sink.count == 0u) &&
                    (run.reader.warnings == 0u) );
    d_tests_commonmark_close(&run);

    size_t n = 0u;

    // the expected HTML, its CRs left aside
    for (size_t i = 0u; i < expected->size; ++i)
    {
        // the bytes but CRs
        if (expected->bytes[i] != '\r')
        {
            want[n++] = (char)expected->bytes[i];
        }
    }

    want[n] = '\0';
    D_TEST_REQUIRE(d_tests_commonmark_html((const char*)page->bytes,
                                           page->size,
                                           html,
                                           sizeof(html)));
    D_TEST_REQUIRE(strcmp(html,
                          want) == 0);

    return true;
}

/*
d_tests_commonmark_samples_refused
  Each construct a man page refuses.
  Tests the following:
  - a thematic break; a heading of level 3; a heading in a list, and in a
    quote; an HTML block; inline HTML; an image; a link's title; markup in
    a link's text; strong emphasis in emphasis; a link in a heading
  - each at the line and column the renderer's note gives
*/
bool
d_tests_commonmark_samples_refused(void)
{
    static const struct dj_tests_commonmark_refusal cases[] =
    {
        { "refused/01_thematic_break.txt",
          D_PARSE_COMMONMARK_NODE_THEMATIC_BREAK,
          0u,
          0u,
          5u,
          1u },
        { "refused/02_heading_level_3.txt",
          D_PARSE_COMMONMARK_NODE_HEADING,
          0u,
          3u,
          5u,
          1u },
        { "refused/03_heading_in_list.txt",
          D_PARSE_COMMONMARK_NODE_HEADING,
          D_PARSE_COMMONMARK_FLAG_NESTED,
          2u,
          5u,
          3u },
        { "refused/04_heading_in_quote.txt",
          D_PARSE_COMMONMARK_NODE_HEADING,
          D_PARSE_COMMONMARK_FLAG_NESTED,
          2u,
          3u,
          3u },
        { "refused/05_html_block.txt",
          D_PARSE_COMMONMARK_NODE_HTML_BLOCK,
          0u,
          0u,
          3u,
          1u },
        { "refused/06_inline_html.txt",
          D_PARSE_COMMONMARK_NODE_HTML_INLINE,
          0u,
          0u,
          3u,
          23u },
        { "refused/07_image.txt",
          D_PARSE_COMMONMARK_NODE_IMAGE,
          0u,
          0u,
          3u,
          1u },
        { "refused/08_link_title.txt",
          D_PARSE_COMMONMARK_NODE_LINK,
          D_PARSE_COMMONMARK_FLAG_TITLED,
          0u,
          3u,
          5u },
        { "refused/09_markup_in_link_text.txt",
          D_PARSE_COMMONMARK_NODE_EMPH,
          0u,
          0u,
          3u,
          10u },
        { "refused/10_strong_and_emphasis.txt",
          D_PARSE_COMMONMARK_NODE_EMPH,
          0u,
          0u,
          3u,
          23u },
        { "refused/11_link_in_heading.txt",
          D_PARSE_COMMONMARK_NODE_LINK,
          0u,
          0u,
          3u,
          4u }
    };
    static struct dj_tests_commonmark_run run;

    // each refused page
    for (size_t i = 0u; i < (sizeof(cases) / sizeof(cases[0])); ++i)
    {
        const struct dj_tests_commonmark_datum* page =
            d_tests_commonmark_datum(cases[i].name);

        D_TEST_REQUIRE(page != NULL);
        D_TEST_REQUIRE(d_tests_commonmark_read(&run,
                                               (const char*)page->bytes,
                                               page->size));

        bool found = false;

        // the construct: its node, its flag and level, where it starts
        for (size_t k = 0u;
             ( (k < run.count) &&
               (!found) );
             ++k)
        {
            const struct dj_parse_commonmark_event* e = &run.events[k];

            found = ( (e->kind != (uint8_t)D_PARSE_COMMONMARK_EVENT_EXIT)  &&
                      (e->node == (uint8_t)cases[i].node)                  &&
                      ((e->flags & cases[i].flag) == cases[i].flag)        &&
                      ( (cases[i].level == 0u) ||
                        (e->level == cases[i].level) )                     &&
                      (e->span.line == cases[i].line)                      &&
                      (e->span.column == cases[i].column) );
        }

        d_tests_commonmark_close(&run);

        // no construct there, named
        if (!found)
        {
            D_TEST_NOTE("%s: no construct at %u:%u",
                        cases[i].name,
                        (unsigned)cases[i].line,
                        (unsigned)cases[i].column);
        }

        D_TEST_REQUIRE(found);
    }

    return true;
}
