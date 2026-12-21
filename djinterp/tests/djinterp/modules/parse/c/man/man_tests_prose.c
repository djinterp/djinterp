/*******************************************************************************
* djinterp [parse.man]                                         man_tests_prose.c
*
* The man suite's prose and page blocks: djinterp's prose read with nothing
* said; each construct mdoc cannot hold refused at its place; text before the
* first heading, and a section the page makes, refused; and the page made
* from djinterp's description: its sections in mdoc(7)'s order, its synopsis
* lines and their parts, and its head.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/man/man_tests_prose.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./man_tests.h"  // corresponding header
// std
#include <stdio.h>  // snprintf


// D_INTERNAL_BOTH
//   constant: forms and markup, the modes djinterp's prose is written for.
#define D_INTERNAL_BOTH  (D_PARSE_MAN_SPANS_FORMS | D_PARSE_MAN_SPANS_MARKUP)

/**
 * @brief djinterp's prose, from the data.
 *
 * @return the prose; "" where the leaf wrote none.
 */
static
const char*
d_internal_prose(void)
{
    const struct dj_tests_man_datum* prose =
        d_tests_man_datum("djinterp.prose.txt");

    return (prose != NULL) ? (const char*)prose->bytes : "";
}

/**
 * @brief Writes the titles of a node's children of a type, joined by "|".
 *
 * @param[in]  _page    the page.
 * @param[in]  _parent  the node.
 * @param[in]  _type    enum dj_parse_man_node.
 * @param[out] _out     the titles.
 * @param[in]  _room    its bytes.
 */
static
void
d_internal_titles(
    const struct dj_parse_man_page* _page,
    uint32_t                        _parent,
    int                             _type,
    char*                           _out,
    size_t                          _room
)
{
    uint32_t at   = d_parse_man_page_node(_page,
                                          _parent)->first;
    size_t   used = 0u;

    _out[0] = '\0';

    while (at != D_PARSE_MAN_NO_NODE)
    {
        const struct dj_parse_man_page_node* node = d_parse_man_page_node(
                                                        _page,
                                                        at);

        if (node->type == (uint8_t)_type)
        {
            uint32_t    size  = 0u;
            const char* text  = d_parse_man_page_text(_page,
                                                      at,
                                                      &size);
            const int   wrote = snprintf(_out + used,
                                         _room - used,
                                         "%s%s",
                                         (used != 0u) ? "|" : "",
                                         text);

            if ( (wrote < 0) ||
                 ((size_t)wrote >= _room - used) )
            {
                return;
            }

            used += (size_t)wrote;
        }

        at = node->next;
    }

    return;
}

/*
d_tests_man_prose_sample
  djinterp's prose.
  Tests the following:
  - read under forms and markup with nothing said
  - its links, cross-references, literals, lists and quotes in the page
*/
bool
d_tests_man_prose_sample(void)
{
    static struct dj_tests_man_run run;

    d_tests_man_djinterp(&run,
                         d_internal_prose(),
                         D_INTERNAL_BOTH);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         ""));
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_XREF,
                                    "djinterp-cli") != D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_LINK,
                                    "https://example.org/djinterp") !=
                   D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_LINK,
                                    "mailto:user@example.com") !=
                   D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_LITERAL,
                                    NULL) != D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_QUOTE,
                                    NULL) != D_PARSE_MAN_NO_NODE);
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_prose_refused
  What mdoc cannot hold.
  Tests the following:
  - each page of refused/ refused at the construct's place, an inline
    HTML's opening and closing tags each, and no page built whole
*/
bool
d_tests_man_prose_refused(void)
{
    static const char* const pages[11][2] =
    {
        { "refused/01_thematic_break.txt",      "5:1:refused"               },
        { "refused/02_heading_level_3.txt",     "5:1:refused"               },
        { "refused/03_heading_in_list.txt",     "5:3:refused"               },
        { "refused/04_heading_in_quote.txt",    "3:3:refused"               },
        { "refused/05_html_block.txt",          "3:1:refused"               },
        { "refused/06_inline_html.txt",         "3:23:refused 3:32:refused" },
        { "refused/07_image.txt",               "3:1:refused"               },
        { "refused/08_link_title.txt",          "3:5:refused"               },
        { "refused/09_markup_in_link_text.txt", "3:10:refused"              },
        { "refused/10_strong_and_emphasis.txt", "3:24:refused"              },
        { "refused/11_link_in_heading.txt",     "3:4:refused"               }
    };
    static struct dj_tests_man_run run;
    size_t                         i  = 0u;
    bool                           ok = true;

    for (i = 0u; i < 11u; ++i)
    {
        const struct dj_tests_man_datum* page = d_tests_man_datum(pages[i][0]);

        D_TEST_REQUIRE(page != NULL);
        d_tests_man_djinterp(&run,
                             (const char*)page->bytes,
                             D_INTERNAL_BOTH);

        // each named where it falls short
        if ( (run.built) ||
             (!d_tests_man_diags_are(&run,
                                     pages[i][1])) )
        {
            D_TEST_NOTE("%s",
                        pages[i][0]);
            ok = false;
        }

        d_tests_man_close(&run);
    }

    D_TEST_REQUIRE(ok);

    return true;
}

/*
d_tests_man_prose_sections
  The prose's sections against the page's.
  Tests the following:
  - text before the first heading refused as outside
  - NAME and SYNOPSIS, which the page makes, refused as generated, the
    text under them with them
  - a subsection, and a section the page does not make, read
*/
bool
d_tests_man_prose_sections(void)
{
    static struct dj_tests_man_run run;

    d_tests_man_djinterp(&run,
                         "Before any heading.\n\n# NOTES\n\nAfter.\n",
                         D_INTERNAL_BOTH);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         "1:1:outside"));
    d_tests_man_close(&run);
    d_tests_man_djinterp(&run,
                         "# NAME\n\nx\n\n# SYNOPSIS\n\ny\n",
                         D_INTERNAL_BOTH);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         "1:1:generated 5:1:generated"));
    d_tests_man_close(&run);
    d_tests_man_djinterp(&run,
                         "# NOTES\n\nx\n\n## Under it\n\ny\n",
                         D_INTERNAL_BOTH);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         ""));
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_SUBSECTION,
                                    "Under it") != D_PARSE_MAN_NO_NODE);
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_page_sections
  The page's sections.
  Tests the following:
  - those the description makes and the prose's, in mdoc(7)'s order, NAME
    being the page's own
*/
bool
d_tests_man_page_sections(void)
{
    static struct dj_tests_man_run run;
    char                           titles[512];  // filled before it is read

    d_tests_man_djinterp(&run,
                         d_internal_prose(),
                         D_INTERNAL_BOTH);
    D_TEST_REQUIRE(run.built);
    d_internal_titles(&run.page,
                      d_parse_man_page_root(&run.page),
                      (int)D_PARSE_MAN_NODE_SECTION,
                      titles,
                      sizeof(titles));
    D_TESTS_MAN_SAME(titles,
                     "SYNOPSIS|DESCRIPTION|ENVIRONMENT|EXIT STATUS|SEE ALSO");
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_page_synopsis
  The synopsis.
  Tests the following:
  - a line for the command, its short flags without values grouped, and a
    line for each command below it, depth first
  - an optional value bracketed with its =, an argument that repeats
*/
bool
d_tests_man_page_synopsis(void)
{
    static struct dj_tests_man_run run;
    static struct dj_tests_man_out out;
    const char*                    line = NULL;

    d_tests_man_djinterp(&run,
                         NULL,
                         D_PARSE_MAN_SPANS_FORMS);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_WIKI,
                                     &out));
    line = strstr(out.bytes,
                  "## SYNOPSIS\n\n");
    D_TEST_REQUIRE(line != NULL);
    line = strstr(line,
                  "**djinterp** \\[**-hqv**\\] \\[**--version**\\] "
                  "\\[**--color**\\[=*WHEN*\\]\\]\n\n"
                  "**djinterp list**\n\n"
                  "**djinterp describe** \\[**--format**=*FORMAT*\\] "
                  "*DJIN* \\[*COMMAND*\\]\n\n");
    D_TEST_REQUIRE(line != NULL);
    D_TEST_REQUIRE(strstr(line,
                          "**djinterp set** *SETTING* ...") != NULL);
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_page_head
  The page's head.
  Tests the following:
  - its name the program's, its line NAME's, its section 1
  - its date the run's, its system line the program and its version
*/
bool
d_tests_man_page_head(void)
{
    static struct dj_tests_man_run run;
    uint32_t                       size = 0u;
    uint32_t                       at   = D_PARSE_MAN_NO_NODE;

    d_tests_man_djinterp(&run,
                         NULL,
                         D_PARSE_MAN_SPANS_FORMS);
    D_TEST_REQUIRE(run.built);
    at = d_parse_man_page_root(&run.page);
    D_TEST_REQUIRE(at != D_PARSE_MAN_NO_NODE);
    D_TESTS_MAN_SAME(d_parse_man_page_text(&run.page,
                                           at,
                                           &size),
                     "djinterp");
    D_TEST_REQUIRE(strncmp(d_parse_man_page_info(&run.page,
                                                 at,
                                                 &size),
                           "the djinterp language's command line",
                           36u) == 0);
    D_TEST_REQUIRE(d_parse_man_page_node(&run.page,
                                         at)->start == 1u);
    D_TEST_REQUIRE( (run.page.date_size == 17u) &&
                    (memcmp(run.page.text + run.page.date,
                            D_TESTS_MAN_DATE,
                            17u) == 0) );
    D_TEST_REQUIRE( (run.page.os_size == 18u) &&
                    (memcmp(run.page.text + run.page.os,
                            "djinterp 0.8.0-dev",
                            18u) == 0) );
    d_tests_man_close(&run);

    return true;
}
