/*******************************************************************************
* djinterp [parse.commonmark]                          commonmark_tests_limits.c
*
* The CommonMark suite's limits block: nesting past the limit, blocks before
* the first event and inlines when the walk reaches them; storage the caller
* gives, alone, and too small; and inputs that make a careless reader
* quadratic.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/commonmark/commonmark_tests_limits.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./commonmark_tests.h"  // corresponding header


// D_TESTS_COMMONMARK_SCALE
//   constant: what the pathological cases' counts are divided by: a build
// without the heap reads them from the fixtures' fixed storage.
#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
    #define D_TESTS_COMMONMARK_SCALE  1u
#else
    #define D_TESTS_COMMONMARK_SCALE  20u
#endif

/**
 * @brief Reads a text to its end or an error, with a lower nesting limit,
 *        and gives the last event's kind.
 *
 * @param[in]  _text   the text.
 * @param[in]  _size   its bytes.
 * @param[in]  _depth  the reader's limit; 0 for the knob's.
 * @param[out] _first  the first event's kind.
 * @return the last event's kind.
 */
static
int
d_internal_read_to_end(
    const char* _text,
    size_t      _size,
    uint32_t    _depth,
    int*        _first
)
{
    static struct dj_tests_commonmark_run run;
    int                                   kind  = 0;
    bool                                  first = true;

    d_tests_commonmark_open(&run,
                            _text,
                            _size,
                            false);
    d_tests_commonmark_storage(&run.reader,
                               0u);
    d_parse_commonmark_reader_depth(&run.reader,
                                    _depth);

    // each event, to the end or an error
    do
    {
        kind = d_parse_commonmark_next(&run.reader,
                                       NULL);

        // the first event's kind kept
        if (first)
        {
            *_first = kind;
            first   = false;
        }
    } while ( (kind != (int)D_PARSE_COMMONMARK_EVENT_END) &&
              (kind != (int)D_PARSE_COMMONMARK_EVENT_ERROR) );

    d_tests_commonmark_close(&run);

    return kind;
}

/*
d_tests_commonmark_limits_depth
  Nesting past the limit.
  Tests the following:
  - blocks past it stop the reader before its first event
  - inlines past it stop it when the walk reaches them
  - a reader's own limit, lower than the knob's; 0 the knob's
*/
bool
d_tests_commonmark_limits_depth(void)
{
    int first = 0;

    // four quotes: the document, four quotes and a paragraph, six deep
    D_TEST_REQUIRE( (d_internal_read_to_end("> > > > a\n",
                                            10u,
                                            5u,
                                            &first) ==
                     (int)D_PARSE_COMMONMARK_EVENT_ERROR) &&
                    (first == (int)D_PARSE_COMMONMARK_EVENT_ERROR) );
    D_TEST_REQUIRE(d_internal_read_to_end("> > > > a\n",
                                          10u,
                                          7u,
                                          &first) ==
                   (int)D_PARSE_COMMONMARK_EVENT_END);

    // emphasis in emphasis: the blocks pass, the inlines do not
    D_TEST_REQUIRE( (d_internal_read_to_end("*a **b *c* b** a*\n",
                                            18u,
                                            4u,
                                            &first) ==
                     (int)D_PARSE_COMMONMARK_EVENT_ERROR) &&
                    (first == (int)D_PARSE_COMMONMARK_EVENT_ENTER) );
    D_TEST_REQUIRE(d_internal_read_to_end("*a **b *c* b** a*\n",
                                          18u,
                                          0u,
                                          &first) ==
                   (int)D_PARSE_COMMONMARK_EVENT_END);

    return true;
}

/*
d_tests_commonmark_limits_storage
  Storage the caller gives.
  Tests the following:
  - a reader given storage enough reads the whole document from it
  - storage too small stops it, a fatal storage diagnostic naming what
  - storage given after the first event is refused
*/
bool
d_tests_commonmark_limits_storage(void)
{
    static const char                     text[] = "# a\n\n- b *c*\n- d\n";
    static uint64_t                       big[4096];
    static uint64_t                       small[16];
    static struct dj_tests_commonmark_run run;

    d_tests_commonmark_open(&run,
                            text,
                            strlen(text),
                            false);
    d_parse_commonmark_reader_storage(&run.reader,
                                      big,
                                      sizeof(big));

    int kind = d_parse_commonmark_next(&run.reader,
                                       NULL);

    // each event, more storage offered after each, and refused
    while ( (kind == (int)D_PARSE_COMMONMARK_EVENT_ENTER)  ||
            (kind == (int)D_PARSE_COMMONMARK_EVENT_EXIT)   ||
            (kind == (int)D_PARSE_COMMONMARK_EVENT_LEAF) )
    {
        d_parse_commonmark_reader_storage(&run.reader,
                                          small,
                                          sizeof(small));
        kind = d_parse_commonmark_next(&run.reader,
                                       NULL);
    }

    D_TEST_REQUIRE( (kind == (int)D_PARSE_COMMONMARK_EVENT_END) &&
                    (run.reader.buffer == (void*)big) );
    d_tests_commonmark_close(&run);

    // too small: the reader stops and says why
    d_tests_commonmark_open(&run,
                            text,
                            strlen(text),
                            true);
    d_parse_commonmark_reader_storage(&run.reader,
                                      small,
                                      sizeof(small));
    D_TEST_REQUIRE(d_parse_commonmark_next(&run.reader,
                                           NULL) ==
                   (int)D_PARSE_COMMONMARK_EVENT_ERROR);
    const struct dj_parse_diagnostic* d = d_parse_diag_at(&run.sink,
                                                          0u);
    D_TEST_REQUIRE( (d != NULL)                                             &&
                    (d->code == (uint16_t)D_PARSE_COMMONMARK_DIAG_STORAGE)  &&
                    (d->severity == (uint8_t)D_PARSE_SEVERITY_FATAL)        &&
                    (run.reader.errors == 1u) );
    d_tests_commonmark_close(&run);

    return true;
}

/*
d_tests_commonmark_limits_pathological
  Inputs that make a careless reader quadratic.
  Tests the following:
  - openers with no closers, closers with no openers, emphasis, links and
    brackets; links in images; backticks of every length; many references
    looked up on one long line; each read whole
*/
bool
d_tests_commonmark_limits_pathological(void)
{
    // cases
    //   constant: each case's unit, and how many times it is repeated.
    static const struct
    {
        const char* unit;
        size_t      count;
    } cases[] =
    {
        { "_a ",      20000u },
        { "a_ ",      20000u },
        { "[a",       20000u },
        { "a]",       20000u },
        { "*a_ ",     20000u },
        { "[ a_",     20000u },
        { "[ (](",    20000u },
        { "![[]()",   20000u },
        { "[a](<b",   10000u },
        { "<!--",     20000u },
        { "a**b c* ", 10000u },
        { "[0] ",     20000u }
    };
    // text
    //   variable: each case's text, filled before it is read.
    static char text[200000];

    // each case, read whole
    for (size_t i = 0u; i < (sizeof(cases) / sizeof(cases[0])); ++i)
    {
        const size_t n  = strlen(cases[i].unit);
        size_t       at = 0u;

        // the references' case defines its label first
        if (i == 11u)
        {
            memcpy(text,
                   "[0]: /u\n\n",
                   9u);
            at = 9u;
        }

        // the unit, repeated to its count
        for (size_t k = 0u;
             ( (k < cases[i].count / D_TESTS_COMMONMARK_SCALE) &&
               (at + n < sizeof(text)) );
             ++k)
        {
            memcpy(text + at,
                   cases[i].unit,
                   n);
            at += n;
        }

        int first = 0;

        D_TEST_REQUIRE(d_internal_read_to_end(text,
                                              at,
                                              0u,
                                              &first) ==
                       (int)D_PARSE_COMMONMARK_EVENT_END);
    }

    return true;
}
