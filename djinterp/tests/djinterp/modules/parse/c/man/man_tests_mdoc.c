/*******************************************************************************
* djinterp [parse.man]                                          man_tests_mdoc.c
*
* The man suite's mdoc block: the hand-written page read, its head, name,
* sections and blocks, and its mdoc written as it was; its synopsis lines
* and their parts; djinterp's page read back from the mdoc it was written
* as, to the model it was written from, by the two models' dumps; and a
* page the mdoc reader stops at.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/man/man_tests_mdoc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./man_tests.h"  // corresponding header
// std
#include <stdio.h>  // snprintf


/**
 * @brief The hand-written page, from the data.
 *
 * @return the page; "" where the leaf wrote none.
 */
static
const char*
d_internal_hand(void)
{
    const struct dj_tests_man_datum* hand =
        d_tests_man_datum("pages/hand.1.txt");

    return (hand != NULL) ? (const char*)hand->bytes : "";
}

/**
 * @brief The flags of the n-th child of a node, from 0.
 *
 * @param[in] _page    the page.
 * @param[in] _parent  the node.
 * @param[in] _place   which child.
 * @param[out] _text   the child's text.
 * @return its flags; 0xFFFF where there is no such child.
 */
static
unsigned
d_internal_child(
    const struct dj_parse_man_page* _page,
    uint32_t                        _parent,
    uint32_t                        _place,
    const char**                    _text
)
{
    uint32_t at   = d_parse_man_page_node(_page,
                                          _parent)->first;
    uint32_t size = 0u;

    while ( (at != D_PARSE_MAN_NO_NODE) &&
            (_place != 0u) )
    {
        at      = d_parse_man_page_node(_page,
                                        at)->next;
        _place -= 1u;
    }

    if (at == D_PARSE_MAN_NO_NODE)
    {
        *_text = "";

        return 0xFFFFu;
    }

    *_text = d_parse_man_page_text(_page,
                                   at,
                                   &size);

    return (unsigned)d_parse_man_page_node(_page,
                                           at)->flags;
}

/*
d_tests_man_mdoc_hand
  The hand-written page.
  Tests the following:
  - read with nothing said; its name NAME's first, its line .Nd's, its
    section .Dt's, its date $Mdocdate:'s with its comma
  - its lists, quote, literals and subsection in the model
  - a node with no text, its list of tags, with the empty text for its own
  - its mdoc the page as written, byte for byte
*/
bool
d_tests_man_mdoc_hand(void)
{
    static struct dj_tests_man_run run;
    static struct dj_tests_man_out out;
    const char*                    hand = d_internal_hand();
    uint32_t                       size = 0u;
    uint32_t                       root = D_PARSE_MAN_NO_NODE;
    uint32_t                       tags = D_PARSE_MAN_NO_NODE;

    d_tests_man_mdoc(&run,
                     hand);
    root = d_parse_man_page_root(&run.page);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         ""));
    D_TESTS_MAN_SAME(d_parse_man_page_text(&run.page,
                                           root,
                                           &size),
                     "toolbox");
    D_TESTS_MAN_SAME(d_parse_man_page_info(&run.page,
                                           root,
                                           &size),
                     "keep small tools in one box");
    D_TEST_REQUIRE( (run.page.date_size == 17u) &&
                    (memcmp(run.page.text + run.page.date,
                            "December 20, 2026",
                            17u) == 0) );
    tags = d_tests_man_find(&run.page,
                            (int)D_PARSE_MAN_NODE_TAGS,
                            NULL);
    D_TEST_REQUIRE(tags != D_PARSE_MAN_NO_NODE);
    D_TESTS_MAN_SAME(d_parse_man_page_text(&run.page,
                                           tags,
                                           &size),
                     "");
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_SUBSECTION,
                                    "Files kept") != D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_LITERAL,
                                    "toolbox list -v\n") !=
                   D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE(d_tests_man_find(&run.page,
                                    (int)D_PARSE_MAN_NODE_XREF,
                                    "make") != D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MDOC,
                                     &out));
    D_TESTS_MAN_SAME(out.bytes,
                     hand);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MAN,
                                     &out));
    D_TEST_REQUIRE(strstr(out.bytes,
                          "The \\fBtoolbox\\fR utility exits 0 on success, "
                          "and >0 if an error\noccurs.") != NULL);
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_mdoc_synopsis
  Its synopsis.
  Tests the following:
  - two lines, the second's name its command's path
  - grouped flags, an option with a value beside it, after an =, and after
    a bracketed =, each bracketed; an argument that repeats
  - a required option with its value, and an optional argument
*/
bool
d_tests_man_mdoc_synopsis(void)
{
    static struct dj_tests_man_run run;
    const char*                    text   = NULL;
    uint32_t                       first  = D_PARSE_MAN_NO_NODE;
    uint32_t                       next   = D_PARSE_MAN_NO_NODE;
    uint32_t                       option = D_PARSE_MAN_NO_NODE;
    uint32_t                       size   = 0u;

    d_tests_man_mdoc(&run,
                     d_internal_hand());
    D_TEST_REQUIRE(run.built);
    first = d_tests_man_find(&run.page,
                             (int)D_PARSE_MAN_NODE_SYNOPSIS,
                             NULL);
    D_TEST_REQUIRE(first != D_PARSE_MAN_NO_NODE);

    // the first line: toolbox [-nv] [-o file] [--mode=MODE]
    // [--color[=WHEN]] name ...
    D_TEST_REQUIRE( (d_internal_child(&run.page, first, 0u, &text) == 0u) &&
                    (strcmp(text, "toolbox") == 0) );
    D_TEST_REQUIRE( (d_internal_child(&run.page, first, 1u, &text) ==
                     D_PARSE_MAN_FLAG_OPTIONAL) &&
                    (strcmp(text, "-nv") == 0) );
    D_TEST_REQUIRE( (d_internal_child(&run.page, first, 2u, &text) ==
                     D_PARSE_MAN_FLAG_OPTIONAL) &&
                    (strcmp(text, "-o") == 0) );
    D_TEST_REQUIRE( (d_internal_child(&run.page, first, 3u, &text) ==
                     (D_PARSE_MAN_FLAG_OPTIONAL | D_PARSE_MAN_FLAG_EQUALS)) &&
                    (strcmp(text, "--mode") == 0) );
    D_TEST_REQUIRE( (d_internal_child(&run.page, first, 4u, &text) ==
                     (D_PARSE_MAN_FLAG_OPTIONAL |
                      D_PARSE_MAN_FLAG_OPTIONAL_VALUE)) &&
                    (strcmp(text, "--color") == 0) );
    D_TEST_REQUIRE( (d_internal_child(&run.page, first, 5u, &text) ==
                     D_PARSE_MAN_FLAG_REPEATS) &&
                    (strcmp(text, "name") == 0) );
    D_TEST_REQUIRE(d_internal_child(&run.page, first, 6u, &text) == 0xFFFFu);

    // the second: toolbox add -f path [tag]
    next = d_parse_man_page_node(&run.page,
                                 first)->next;
    D_TEST_REQUIRE(next != D_PARSE_MAN_NO_NODE);
    D_TEST_REQUIRE( (d_internal_child(&run.page, next, 0u, &text) == 0u) &&
                    (strcmp(text, "toolbox add") == 0) );
    D_TEST_REQUIRE( (d_internal_child(&run.page, next, 1u, &text) == 0u) &&
                    (strcmp(text, "-f") == 0) );
    D_TEST_REQUIRE( (d_internal_child(&run.page, next, 2u, &text) ==
                     D_PARSE_MAN_FLAG_OPTIONAL) &&
                    (strcmp(text, "tag") == 0) );

    // the options' values
    option = d_tests_man_find(&run.page,
                              (int)D_PARSE_MAN_NODE_SYN_OPTION,
                              "-f");
    D_TEST_REQUIRE(option != D_PARSE_MAN_NO_NODE);
    D_TESTS_MAN_SAME(d_parse_man_page_info(&run.page,
                                           option,
                                           &size),
                     "path");
    option = d_tests_man_find(&run.page,
                              (int)D_PARSE_MAN_NODE_SYN_OPTION,
                              "--mode");
    D_TEST_REQUIRE(option != D_PARSE_MAN_NO_NODE);
    D_TESTS_MAN_SAME(d_parse_man_page_info(&run.page,
                                           option,
                                           &size),
                     "MODE");
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_mdoc_round_trip
  djinterp's page through its mdoc.
  Tests the following:
  - the page written as mdoc and read back dumps as the page it was written
    from: its head, sections, blocks, inlines and kinds, its synopsis's
    parts and their flags
  - written again as mdoc, it is the mdoc it was read from
*/
bool
d_tests_man_mdoc_round_trip(void)
{
    static struct dj_tests_man_run   run;
    static struct dj_tests_man_run   back;
    static struct dj_tests_man_out   out;
    static struct dj_tests_man_out   again;
    static char                      want[D_TESTS_MAN_DUMP];
    static char                      got[D_TESTS_MAN_DUMP];
    const struct dj_tests_man_datum* prose =
        d_tests_man_datum("djinterp.prose.txt");
    size_t                           i     = 0u;

    D_TEST_REQUIRE(prose != NULL);
    d_tests_man_djinterp(&run,
                         (const char*)prose->bytes,
                         D_PARSE_MAN_SPANS_FORMS | D_PARSE_MAN_SPANS_MARKUP);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MDOC,
                                     &out));
    d_tests_man_mdoc(&back,
                     out.bytes);
    D_TEST_REQUIRE(back.built);
    D_TEST_REQUIRE(d_tests_man_diags_are(&back,
                                         ""));
    D_TEST_REQUIRE(d_tests_man_dump(&run.page,
                                    want,
                                    sizeof(want)));
    D_TEST_REQUIRE(d_tests_man_dump(&back.page,
                                    got,
                                    sizeof(got)));

    // where they part, what each has there
    while ( (want[i] != '\0') &&
            (want[i] == got[i]) )
    {
        ++i;
    }

    if (want[i] != got[i])
    {
        D_TEST_NOTE("written: ...%.60s",
                    want + ((i > 20u) ? i - 20u : 0u));
        D_TEST_NOTE("read:    ...%.60s",
                    got + ((i > 20u) ? i - 20u : 0u));
    }

    D_TEST_REQUIRE(want[i] == got[i]);
    D_TEST_REQUIRE(d_tests_man_write(&back.page,
                                     D_PARSE_MAN_FORMAT_MDOC,
                                     &again));
    D_TESTS_MAN_SAME(again.bytes,
                     out.bytes);
    d_tests_man_close(&back);
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_mdoc_unread
  A page the mdoc reader stops at.
  Tests the following:
  - a page nested past the reader's depth: the reader's error, then the
    renderer's, and no page
  - a page with no NAME and no title: nothing to call it, said; so too where
    a .Nm asks for the name before the page has stored any text
*/
bool
d_tests_man_mdoc_unread(void)
{
    static struct dj_tests_man_run run;
    static char                    deep[1200];
    struct dj_source               source;  // filled before it is read
    struct dj_parse_man_page       page;    // filled before it is read
    size_t                         used = 0u;
    size_t                         i    = 0u;

    // a page that nests deeper than the reader goes
    used = (size_t)snprintf(deep,
                            sizeof(deep),
                            "%s",
                            ".Dd December 20, 2026\n.Dt X 1\n.Os\n.Sh NAME\n"
                            ".Nm x\n.Nd y\n.Sh DESCRIPTION\n.Op");

    for (i = 0u; i < 300u; ++i)
    {
        memcpy(deep + used,
               " Op",
               3u);
        used += 3u;
    }

    memcpy(deep + used,
           " x\n",
           4u);
    d_tests_man_mdoc(&run,
                     deep);
    D_TEST_REQUIRE(!run.built);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         "8:383:other 0:0:reader"));
    D_TEST_REQUIRE(d_parse_man_page_root(&run.page) == D_PARSE_MAN_NO_NODE);
    d_tests_man_close(&run);

    // a page with no NAME and no title
    d_tests_man_mdoc(&run,
                     ".Dd December 20, 2026\n.Os\n.Sh DESCRIPTION\n"
                     "Words.\n");
    D_TEST_REQUIRE(!run.built);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         "0:0:reader"));
    d_tests_man_close(&run);

    // and one whose .Nm asks for it, with no options to have stored a word
    d_source_init(&source,
                  ".Sh\n.Nm\n",
                  8u,
                  "unnamed.1");
    D_TEST_REQUIRE(d_parse_man_page_init(&page));
    D_TEST_REQUIRE(!d_parse_man_page_from_mdoc(&page,
                                               &source,
                                               NULL,
                                               NULL));
    d_parse_man_page_release(&page);

    return true;
}
