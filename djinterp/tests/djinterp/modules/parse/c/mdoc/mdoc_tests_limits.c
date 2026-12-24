/*******************************************************************************
* djinterp [parse.mdoc]                                      mdoc_tests_limits.c
*
* The mdoc suite's limits block: a page nested past the limit, the knob's
* and a reader's own, stopped before its first event and said; and the
* storage a caller gives, used alone, and too small.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_limits.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/**
 * @brief Writes a page of enclosures opened and never closed, each on its
 *        own line, as many as asked for.
 *
 * @param[out] _page   the page's place.
 * @param[in]  _count  how many.
 * @return the page's bytes.
 */
static
size_t
d_internal_nested(
    char*  _page,
    size_t _count
)
{
    size_t size = 0u;

    // each .Bo, a block and its body
    for (size_t i = 0u; i < _count; ++i)
    {
        memcpy(_page + size,
               ".Bo\n",
               4u);
        size += 4u;
    }

    _page[size] = '\0';

    return size;
}

/*
d_tests_mdoc_limits_depth
  Pages nested past a limit.
  Tests the following:
  - D_CFG_PARSE_MDOC_DEPTH_MAX's limit: a page within it read, one past it
    stopped before its first event, the error said once with the limit
  - a reader's own limit, lower: the same page stopped at it
  - a limit of 0, or above the knob's, the knob's
*/
bool
d_tests_mdoc_limits_depth(void)
{
    // each .Bo opens two nodes, under the document
    static char                     page[4u * 256u + 1u];
    static struct dj_tests_mdoc_run run;
    const size_t                    within =
        d_internal_nested(page,
                          (D_CFG_PARSE_MDOC_DEPTH_MAX - 1u) / 2u);

    // within the knob's limit: read, each block unclosed
    D_TEST_REQUIRE(d_tests_mdoc_well_formed(page,
                                            within,
                                            NULL,
                                            NULL));

    // past it: stopped, said once
    const size_t past = d_internal_nested(page,
                                          D_CFG_PARSE_MDOC_DEPTH_MAX / 2u +
                                          1u);

    D_TEST_REQUIRE(!d_tests_mdoc_read(&run,
                                      page,
                                      past,
                                      D_PARSE_MDOC_OPT_NONE));
    D_TEST_REQUIRE( (run.count == 0u)                            &&
                    (run.last == (int)D_PARSE_MDOC_EVENT_ERROR)  &&
                    (run.reader.errors == 1u)                    &&
                    (run.sink.count == 1u)                       &&
                    (run.items[0].code ==
                     (uint16_t)D_PARSE_MDOC_DIAG_TOO_DEEP)       &&
                    (run.items[0].severity ==
                     (uint8_t)D_PARSE_SEVERITY_FATAL) );
    d_tests_mdoc_close(&run);

    // a reader's own limit: eight
    (void)d_internal_nested(page,
                            4u);
    d_tests_mdoc_open(&run,
                      page,
                      16u,
                      true,
                      D_PARSE_MDOC_OPT_NONE);
    d_tests_mdoc_storage(&run.reader,
                         0u);
    d_parse_mdoc_reader_depth(&run.reader,
                              8u);
    D_TEST_REQUIRE(d_parse_mdoc_next(&run.reader,
                                     NULL) ==
                   (int)D_PARSE_MDOC_EVENT_ERROR);
    d_tests_mdoc_close(&run);

    // 0, and a limit past the knob's: the knob's
    d_tests_mdoc_open(&run,
                      page,
                      16u,
                      false,
                      D_PARSE_MDOC_OPT_NONE);
    d_parse_mdoc_reader_depth(&run.reader,
                              0u);
    D_TEST_REQUIRE(run.reader.depth_max == D_CFG_PARSE_MDOC_DEPTH_MAX);
    d_parse_mdoc_reader_depth(&run.reader,
                              D_CFG_PARSE_MDOC_DEPTH_MAX + 1u);
    D_TEST_REQUIRE(run.reader.depth_max == D_CFG_PARSE_MDOC_DEPTH_MAX);
    d_tests_mdoc_close(&run);

    return true;
}

/*
d_tests_mdoc_limits_storage
  Storage the caller gives.
  Tests the following:
  - a reader given storage enough reads the whole page from it, and gives
    every event, more storage offered after each refused
  - storage too small stops it before its first event, a fatal storage
    diagnostic said once
*/
bool
d_tests_mdoc_limits_storage(void)
{
    static const char               page[] =
        ".Sh NAME\n.Nm a\n.Nd b\n.Sh DESCRIPTION\n.Bl -tag -width Ds\n"
        ".It Fl x\ntext \\(em more\n.El\n";
    static uint64_t                 big[8192];
    static uint64_t                 tight[16];
    static struct dj_tests_mdoc_run run;

    d_tests_mdoc_open(&run,
                      page,
                      strlen(page),
                      false,
                      D_PARSE_MDOC_OPT_NONE);
    d_parse_mdoc_reader_storage(&run.reader,
                                big,
                                (uint32_t)sizeof(big));

    int kind = d_parse_mdoc_next(&run.reader,
                                 NULL);

    // each event, more storage offered after each, and refused
    while ( (kind == (int)D_PARSE_MDOC_EVENT_ENTER)  ||
            (kind == (int)D_PARSE_MDOC_EVENT_EXIT)   ||
            (kind == (int)D_PARSE_MDOC_EVENT_LEAF) )
    {
        d_parse_mdoc_reader_storage(&run.reader,
                                    tight,
                                    (uint32_t)sizeof(tight));
        kind = d_parse_mdoc_next(&run.reader,
                                 NULL);
    }

    D_TEST_REQUIRE( (kind == (int)D_PARSE_MDOC_EVENT_END) &&
                    (run.reader.buffer == (void*)big) );
    d_tests_mdoc_close(&run);

    // too small: the reader stops and says why
    d_tests_mdoc_open(&run,
                      page,
                      strlen(page),
                      true,
                      D_PARSE_MDOC_OPT_NONE);
    d_parse_mdoc_reader_storage(&run.reader,
                                tight,
                                (uint32_t)sizeof(tight));
    D_TEST_REQUIRE(d_parse_mdoc_next(&run.reader,
                                     NULL) ==
                   (int)D_PARSE_MDOC_EVENT_ERROR);

    const struct dj_parse_diagnostic* d = d_parse_diag_at(&run.sink,
                                                          0u);

    D_TEST_REQUIRE( (d != NULL)                                       &&
                    (d->code == (uint16_t)D_PARSE_MDOC_DIAG_STORAGE)  &&
                    (d->severity == (uint8_t)D_PARSE_SEVERITY_FATAL)  &&
                    (run.sink.count == 1u)                            &&
                    (run.reader.errors == 1u) );
    d_tests_mdoc_close(&run);

    return true;
}
