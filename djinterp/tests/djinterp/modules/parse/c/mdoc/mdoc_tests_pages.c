/*******************************************************************************
* djinterp [parse.mdoc]                                       mdoc_tests_pages.c
*
* The mdoc suite's pages block: whole pages read through. The suite's own,
* under data/pages/, each with no diagnostic at all, its tree giving its
* events back, and the reader's manual's sections in their order; each
* page of the directory the leaf was given, under given/, read with no
* error and its events keeping the reader's promises; and mandoc's manuals
* and mdoc test inputs, under data/mandoc/, the manuals with nothing said,
* the inputs with no error.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_pages.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/**
 * @brief Writes the titles of a page's sections, each as its head's words
 *        joined by spaces, the titles joined by "|".
 *
 * @param[in]  _text      the page.
 * @param[in]  _size      its bytes.
 * @param[out] _out       the titles' place.
 * @param[in]  _capacity  its bytes.
 * @return true where the page was read to its end and the titles fit.
 */
static
bool
d_internal_sections(
    const char* _text,
    size_t      _size,
    char*       _out,
    size_t      _capacity
)
{
    struct dj_source            source = {0};
    struct dj_parse_mdoc_reader reader = {0};
    struct dj_parse_mdoc_event  e      = {0};
    size_t                      used   = 0u;
    bool                        head   = false;
    bool                        first  = true;
    bool                        fits   = true;
    int                         kind   = (int)D_PARSE_MDOC_EVENT_NONE;

    _out[0] = '\0';
    d_source_init(&source,
                  _text,
                  _size,
                  "t.3");
    d_parse_mdoc_reader_init(&reader,
                             &source,
                             NULL,
                             D_PARSE_MDOC_OPT_NONE);
    d_tests_mdoc_storage(&reader,
                         1u);

    // each event to the end
    while ( (kind = d_parse_mdoc_next(&reader,
                                      &e)) < (int)D_PARSE_MDOC_EVENT_END)
    {
        const bool section = ( (e.node == (uint8_t)D_PARSE_MDOC_NODE_HEAD) &&
                               (e.macro ==
                                (uint16_t)D_PARSE_MDOC_MACRO_SH) );

        // a section's head entered: a title begins; left: it ends
        if (section)
        {
            head = (e.kind == (uint8_t)D_PARSE_MDOC_EVENT_ENTER);

            // a title after the first, after a bar
            if ( (head) &&
                 (!first) )
            {
                fits         = ( (fits) &&
                                 (used + 1u < _capacity) );
                _out[used++] = fits ? '|' : '\0';
            }

            first = ( (first) &&
                      (!head) );

            continue;
        }

        // a word of a title, a space before all but its first
        if ( (head) &&
             (e.kind == (uint8_t)D_PARSE_MDOC_EVENT_LEAF) )
        {
            const bool spaced = ( (used > 0u) &&
                                  (_out[used - 1u] != '|') );

            fits = ( (fits) &&
                     (used + (spaced ? 1u : 0u) + e.size < _capacity) );

            // the word, where it fits
            if (fits)
            {
                // a space between words
                if (spaced)
                {
                    _out[used++] = ' ';
                }

                memcpy(_out + used,
                       e.text,
                       e.size);
                used += e.size;
            }
        }
    }

    _out[(used < _capacity) ? used : _capacity - 1u] = '\0';
    d_parse_mdoc_reader_release(&reader);

    return ( (fits) &&
             (kind == (int)D_PARSE_MDOC_EVENT_END) );
}

/**
 * @brief Reads through each page of the data whose name begins with a
 *        prefix: with no error, its events keeping the reader's promises,
 *        its tree giving them back; where asked, with nothing said at all.
 *        A page that falls short is named.
 *
 * @param[in]  _prefix    the names' prefix, as "given/".
 * @param[in]  _quiet     whether a caveat fails a page too.
 * @param[out] _read      the pages read.
 * @param[out] _warnings  the caveats said over them.
 * @return true where each page was read so.
 */
static
bool
d_internal_read_through(
    const char* _prefix,
    bool        _quiet,
    size_t*     _read,
    uint32_t*   _warnings
)
{
    const size_t length = strlen(_prefix);

    *_read     = 0u;
    *_warnings = 0u;

    // each page under the prefix
    for (size_t i = 0u; i < d_tests_mdoc_data_count; ++i)
    {
        const struct dj_tests_mdoc_datum* page     = &d_tests_mdoc_data[i];
        uint32_t                          errors   = 0u;
        uint32_t                          warnings = 0u;

        // a datum of another kind, which another test reads
        if (strncmp(page->name,
                    _prefix,
                    length) != 0)
        {
            continue;
        }

        const bool kept = d_tests_mdoc_well_formed((const char*)page->bytes,
                                                   page->size,
                                                   &errors,
                                                   &warnings);
        const bool fair = ( (kept)          &&
                            (errors == 0u)  &&
                            ( (!_quiet) ||
                              (warnings == 0u) ) );

        // a page that breaks a promise, stops the reader, or says what it
        // should not, named
        if (!fair)
        {
            D_TEST_NOTE("%s: %s, %u errors, %u warnings",
                        page->name,
                        kept ? "its events kept" : "its events broken",
                        (unsigned)errors,
                        (unsigned)warnings);
        }

        D_TEST_REQUIRE(fair);
        D_TEST_REQUIRE(d_tests_mdoc_tree_matches((const char*)page->bytes,
                                                 page->size));
        *_read     += 1u;
        *_warnings += warnings;
    }

    return true;
}

/*
d_tests_mdoc_pages_written
  The suite's own pages.
  Tests the following:
  - each page under data/pages/ read with no diagnostic, its events keeping
    the reader's promises, its tree giving them back
  - the reader's manual: its sections, in their order
*/
bool
d_tests_mdoc_pages_written(void)
{
    static const char                 sections[]  =
        "NAME|LIBRARY|SYNOPSIS|DESCRIPTION|RETURN VALUES|EXAMPLES|"
        "DIAGNOSTICS|SEE ALSO|STANDARDS|AUTHORS";
    const struct dj_tests_mdoc_datum* manual      =
        d_tests_mdoc_datum("pages/mdoc_reader.3.txt");
    char                              titles[256] = {0};
    size_t                            read        = 0u;
    uint32_t                          warnings    = 0u;

    // each of the suite's pages
    D_TEST_REQUIRE(d_internal_read_through("pages/",
                                           true,
                                           &read,
                                           &warnings));
    D_TEST_REQUIRE( (read > 0u) &&
                    (manual != NULL) );

    // the manual's sections
    D_TEST_REQUIRE(d_internal_sections((const char*)manual->bytes,
                                       manual->size,
                                       titles,
                                       sizeof(titles)));
    D_TEST_REQUIRE(strcmp(titles,
                          sections) == 0);

    return true;
}

/*
d_tests_mdoc_pages_given
  The pages of the directory the leaf was given.
  Tests the following:
  - each read with no error, its events keeping the reader's promises, its
    tree giving them back; what it says beyond, a caveat on a page read
    through, counted and noted
  - skipped where the leaf was given no directory
*/
bool
d_tests_mdoc_pages_given(void)
{
    size_t   read     = 0u;
    uint32_t warnings = 0u;

    // each page given
    D_TEST_REQUIRE(d_internal_read_through("given/",
                                           false,
                                           &read,
                                           &warnings));

    // no directory given
    if (read == 0u)
    {
        D_TEST_SKIP("no directory of pages: DJINTERP_PARSE_MDOC_PAGES");
    }

    D_TEST_NOTE("%u pages read through, with %u caveats",
                (unsigned)read,
                (unsigned)warnings);

    return true;
}

/*
d_tests_mdoc_pages_mandoc
  mandoc's manuals and its mdoc test inputs, under mandoc/, as
  mandoc.NOTICE.txt gives them.
  Tests the following:
  - each manual read with nothing said, its events keeping the reader's
    promises, its tree giving them back
  - each test input read with no error, likewise; what it says beyond, a
    caveat on a page read through, counted and noted
  - every one of them there: the four manuals and the 287 inputs, and the
    notice beside them
*/
bool
d_tests_mdoc_pages_mandoc(void)
{
    size_t   manuals  = 0u;
    size_t   inputs   = 0u;
    uint32_t warnings = 0u;

    D_TEST_REQUIRE(d_tests_mdoc_datum("mandoc.NOTICE.txt") != NULL);

    // the manuals, with nothing said
    D_TEST_REQUIRE(d_internal_read_through("mandoc/manuals/",
                                           true,
                                           &manuals,
                                           &warnings));
    D_TEST_REQUIRE(manuals == 4u);

    // the test inputs, with no error
    D_TEST_REQUIRE(d_internal_read_through("mandoc/regress/",
                                           false,
                                           &inputs,
                                           &warnings));
    D_TEST_REQUIRE(inputs == 287u);
    D_TEST_NOTE("%u test inputs read through, with %u caveats",
                (unsigned)inputs,
                (unsigned)warnings);

    return true;
}
