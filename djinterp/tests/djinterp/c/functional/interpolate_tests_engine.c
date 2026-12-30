/*******************************************************************************
* djinterp [functional]                               interpolate_tests_engine.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/interpolate_tests_engine.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <string.h>  // strcmp, memcmp
// djinterp
#include "./interpolate_tests.h"          // the sections
#include "./interpolate_tests_helpers.h"  // bindings, scan, render


// the bindings most tests resolve against
static const struct dj_test_interp_row dj_internal_interp_rows[] =
{
    { "name", "Ada" },
    { "n",    "42"  }
};

static const struct dj_test_interp_table dj_internal_interp_table =
{
    dj_internal_interp_rows,
    2
};

/**
 * @brief A scanner of the caller's own, its state a flag, yielding one key,
 *        "gone", and no placeholder text.
 *
 * @param[in,out] _state  points to the int flag: 0 before the key is given, 1
 *                        after.
 * @param[out]    _out    receives the piece, a struct dj_interp_piece.
 * @return `true` with the key, then `false`.
 */
static
bool
d_internal_tests_interp_one_key(
    void* _state,
    void* _out
)
{
    int*                    done  = (int*)_state;
    struct dj_interp_piece* piece = (struct dj_interp_piece*)_out;

    if (*done)
    {
        return false;
    }

    *done         = 1;
    piece->kind   = D_INTERP_KEY;
    piece->begin  = "gone";
    piece->length = 4;

    return true;
}

/**
 * @brief As d_internal_tests_interp_one_key, with "[[gone]]" as the key's
 *        placeholder text.
 *
 * @param[in,out] _state  points to the int flag: 0 before the key is given, 1
 *                        after.
 * @param[out]    _out    receives the piece, a struct dj_interp_piece.
 * @return `true` with the key, then `false`.
 */
static
bool
d_internal_tests_interp_one_raw_key(
    void* _state,
    void* _out
)
{
    if (!d_internal_tests_interp_one_key(_state,
                                         _out))
    {
        return false;
    }

    struct dj_interp_piece* piece = (struct dj_interp_piece*)_out;
    piece->raw        = "[[gone]]";
    piece->raw_length = 8;

    return true;
}

/*
d_tests_interp_engine_substitution
  Tests d_interpolate_text's hits and misses.
  Tests the following:
  - a hit substitutes, and the report counts it and the pieces
  - a miss leaves its placeholder as written, spaces included
  - the output of a partial pass is a template a second pass completes
  - the empty text writes nothing
*/
bool
d_tests_interp_engine_substitution(
    struct dj_test_suite* _suite
)
{
    static const struct dj_test_interp_row later_rows[] =
        { { "gone", "found" } };
    struct dj_interp_frame frames[1]  = {0};
    char                   out[128]   = {0};
    char                   again[128] = {0};

    d_test_suite_test(_suite,
                      "substitution");

    bool result = true;

    struct dj_test_interp_table later = {0};

    later.rows  = later_rows;
    later.count = 1;
    frames[0]   = d_interp_frame_make(&interp_lookup,
                                      (void*)&dj_internal_interp_table);

    struct dj_interp_chain chain = {0};

    (void)d_interp_chain_init(&chain,
                              frames,
                              1);

    struct dj_interp_report report = {0};

    (void)interp_render("hello {name}!",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    bool ok = ( (strcmp(out,
                        "hello Ada!") == 0)  &&
                (report.resolved == 1)       &&
                (report.missed == 0)         &&
                (report.pieces == 3) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_hit",
                               ok,
                               "a hit substitutes, and is counted");

    (void)interp_render("{name} has {n} and {gone}",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    ok      = ( (strcmp(out,
                        "Ada has 42 and {gone}") == 0)  &&
                (report.resolved == 2)                  &&
                (report.missed == 1) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_miss",
                               ok,
                               "a miss leaves its placeholder standing");

    frames[0] = d_interp_frame_make(&interp_lookup,
                                    &later);
    (void)interp_render(out,
                        &chain,
                        again,
                        sizeof(again),
                        &report);
    ok      = strcmp(again,
                     "Ada has 42 and found") == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_partial_pass",
                               ok,
                               "a second pass completes a partial one");

    frames[0] = d_interp_frame_make(&interp_lookup,
                                    (void*)&dj_internal_interp_table);
    (void)interp_render("{ gone } {  } {\tgone\n}",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    ok      = ( (strcmp(out,
                        "{ gone } {  } {\tgone\n}") == 0) &&
                (report.missed == 3) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_miss_as_written",
                               ok,
                               "a miss puts back its spaces too");

    (void)interp_render("",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    ok      = ( (report.written == 0) &&
                (report.pieces == 0) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_empty_text",
                               ok,
                               "the empty text writes nothing");

    return result;
}

/*
d_tests_interp_engine_escapes
  Tests escapes and padded keys through the engine, in both syntaxes.
  Tests the following:
  - doubled braces render as one brace, around and between placeholders
  - a padded key resolves as its name
  - a doubled sigil renders as one sigil; a sigil miss is put back
*/
bool
d_tests_interp_engine_escapes(
    struct dj_test_suite* _suite
)
{
    struct dj_interp_frame frames[1] = {0};
    char                   out[128]  = {0};

    d_test_suite_test(_suite,
                      "escapes");

    bool result = true;
    frames[0] = d_interp_frame_make(&interp_lookup,
                                    (void*)&dj_internal_interp_table);

    struct dj_interp_chain chain = {0};

    (void)d_interp_chain_init(&chain,
                              frames,
                              1);

    struct dj_interp_report report = {0};

    (void)interp_render("{{name}} is {name}",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    bool ok = ( (strcmp(out,
                        "{name} is Ada") == 0)  &&
                (report.resolved == 1)          &&
                (report.missed == 0) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_brace_escape",
                               ok,
                               "an escaped placeholder is text, not a key");

    (void)interp_render("a }} b {{ c }",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    ok      = strcmp(out,
                     "a } b { c }") == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_brace_escape_lone",
                               ok,
                               "doubled closers and openers, and a lone "
                               "closer");

    (void)interp_render("{ name } and {\tname\r\n}",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    ok      = ( (strcmp(out,
                        "Ada and Ada") == 0) &&
                (report.resolved == 2) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_padded_key",
                               ok,
                               "a padded key resolves as its name");

    (void)interp_render_sigil("$$name costs $$5, $name$",
                              '$',
                              &chain,
                              out,
                              sizeof(out),
                              &report);
    ok      = ( (strcmp(out,
                        "$name costs $5, Ada$") == 0) &&
                (report.resolved == 1) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_sigil_escape",
                               ok,
                               "a doubled sigil is one sigil");

    (void)interp_render_sigil("hi $gone.",
                              '$',
                              &chain,
                              out,
                              sizeof(out),
                              &report);
    ok      = ( (strcmp(out,
                        "hi $gone.") == 0) &&
                (report.missed == 1) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "engine_sigil_miss",
                               ok,
                               "a sigil miss is put back with its sigil");

    return result;
}

/*
d_tests_interp_engine_chain
  Tests the chain of frames.
  Tests the following:
  - the first frame to answer wins, so the order is observable
  - a frame with no resolver is passed over
  - with no chain, every key misses
  - d_interp_chain_init's and d_interp_chain_resolve's unusable requests
*/
bool
d_tests_interp_engine_chain(
    struct dj_test_suite* _suite
)
{
    static const struct dj_test_interp_row a_rows[] = { { "x", "A" } };
    static const struct dj_test_interp_row b_rows[] =
        { { "x", "B" }, { "y", "B2" } };
    struct dj_interp_frame frames[2] = {0};
    char                   out[64]   = {0};

    d_test_suite_test(_suite,
                      "chain");

    bool result = true;

    struct dj_test_interp_table a = {0};

    a.rows  = a_rows;
    a.count = 1;

    struct dj_test_interp_table b = {0};

    b.rows  = b_rows;
    b.count = 2;

    frames[0] = d_interp_frame_make(&interp_lookup,
                                    &a);
    frames[1] = d_interp_frame_make(&interp_lookup,
                                    &b);

    struct dj_interp_chain chain = {0};

    (void)d_interp_chain_init(&chain,
                              frames,
                              2);

    struct dj_interp_report report = {0};

    (void)interp_render("{x}{y}",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    bool ok = strcmp(out,
                     "AB2") == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "chain_first_hit",
                               ok,
                               "the first frame to answer wins");

    frames[0] = d_interp_frame_make(&interp_lookup,
                                    &b);
    frames[1] = d_interp_frame_make(&interp_lookup,
                                    &a);
    (void)interp_render("{x}",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    ok      = strcmp(out,
                     "B") == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "chain_order",
                               ok,
                               "the chain's order is observable");

    frames[0] = d_interp_frame_make(NULL,
                                    NULL);
    frames[1] = d_interp_frame_make(&interp_lookup,
                                    &a);
    (void)interp_render("{x}",
                        &chain,
                        out,
                        sizeof(out),
                        &report);
    ok      = strcmp(out,
                     "A") == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "chain_no_resolver",
                               ok,
                               "a frame with no resolver is passed over");

    (void)interp_render("{x}",
                        NULL,
                        out,
                        sizeof(out),
                        &report);
    ok      = ( (strcmp(out,
                        "{x}") == 0) &&
                (report.missed == 1) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "chain_none",
                               ok,
                               "with no chain every key misses");

    ok      = ( (!d_interp_chain_init(NULL,
                                      frames,
                                      2))  &&
                (!d_interp_chain_init(&chain,
                                      NULL,
                                      1))  &&
                (d_interp_chain_init(&chain,
                                     NULL,
                                     0)) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "chain_init_unusable",
                               ok,
                               "a chain claiming frames must have them");

    const char* value  = NULL;
    size_t      length = 0;

    ok      = ( (!d_interp_chain_resolve(&chain,
                                         NULL,
                                         1,
                                         &value,
                                         &length)) &&
                (!d_interp_chain_resolve(&chain,
                                         "x",
                                         1,
                                         &value,
                                         &length)) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "chain_resolve_unusable",
                               ok,
                               "a NULL key, or no frame, misses");

    return result;
}

/*
d_tests_interp_engine_sink
  Tests the bounded sink.
  Tests the following:
  - a full sink takes what fits, counts the rest, and the pass reports it
  - d_interp_sink_init's and d_interp_sink_append's edges
*/
bool
d_tests_interp_engine_sink(
    struct dj_test_suite* _suite
)
{
    struct dj_interp_frame frames[1] = {0};
    char                   out[8]    = {0};

    d_test_suite_test(_suite,
                      "sink");

    bool result = true;
    frames[0] = d_interp_frame_make(&interp_lookup,
                                    (void*)&dj_internal_interp_table);

    struct dj_interp_chain chain = {0};

    (void)d_interp_chain_init(&chain,
                              frames,
                              1);

    struct dj_interp_report report = {0};

    bool ok = ( (!d_interpolate_text("{name} is long",
                                     14,
                                     &chain,
                                     out,
                                     4,
                                     &report))  &&
                (report.written == 4)           &&
                (report.overflow == 7)          &&
                (memcmp(out,
                        "Ada ",
                        4) == 0) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sink_overflow",
                               ok,
                               "a full sink takes what fits and counts the "
                               "rest");

    struct dj_interp_sink sink = {0};

    ok      = ( (d_interp_sink_init(&sink,
                                    NULL,
                                    0))   &&
                (!d_interp_sink_init(&sink,
                                     NULL,
                                     4))  &&
                (!d_interp_sink_init(NULL,
                                     out,
                                     4)) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sink_init_edges",
                               ok,
                               "storage is needed only for a capacity");

    (void)d_interp_sink_init(&sink,
                             out,
                             2);
    ok      = ( (d_interp_sink_append(&sink,
                                      "ab",
                                      0))   &&
                (d_interp_sink_append(&sink,
                                      "ab",
                                      2))   &&
                (!d_interp_sink_append(&sink,
                                       "c",
                                       1))  &&
                (!d_interp_sink_append(&sink,
                                       NULL,
                                       1))  &&
                (sink.written == 2)         &&
                (sink.overflow == 1) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sink_append_edges",
                               ok,
                               "an empty run fits; a full sink counts");

    return result;
}

/*
d_tests_interp_engine_own_scanners
  Tests the engine over scanners the caller shapes.
  Tests the following:
  - other delimiters: a miss is put back with its own closer
  - a scanner of the caller's own: a key with placeholder text misses as that
    text, and one without misses as its name
*/
bool
d_tests_interp_engine_own_scanners(
    struct dj_test_suite* _suite
)
{
    struct dj_interp_frame frames[1] = {0};
    char                   out[64]   = {0};

    d_test_suite_test(_suite,
                      "own_scanners");

    bool result = true;
    frames[0] = d_interp_frame_make(&interp_lookup,
                                    (void*)&dj_internal_interp_table);

    struct dj_interp_chain chain = {0};

    (void)d_interp_chain_init(&chain,
                              frames,
                              1);

    struct dj_interp_sink sink = {0};

    (void)d_interp_sink_init(&sink,
                             out,
                             sizeof(out) - 1);

    struct dj_interp_scanner state = {0};

    struct dj_producer scanner =
        d_interp_brace_scanner(&state,
                               "<name> and <gone> {name}",
                               24);
    state.open  = '<';
    state.close = '>';

    struct dj_interp_report report = {0};

    (void)d_interpolate(&scanner,
                        &chain,
                        &sink,
                        &report);
    out[sink.written] = '\0';
    bool ok = strcmp(out,
                     "Ada and <gone> {name}") == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "own_delimiters_miss",
                               ok,
                               "a miss keeps its own closer");

    (void)d_interp_sink_init(&sink,
                             out,
                             sizeof(out) - 1);

    int done = 0;

    scanner = d_producer_make(&d_internal_tests_interp_one_raw_key,
                              &done,
                              sizeof(struct dj_interp_piece));
    (void)d_interpolate(&scanner,
                        &chain,
                        &sink,
                        &report);
    out[sink.written] = '\0';
    ok      = ( (strcmp(out,
                        "[[gone]]") == 0) &&
                (report.missed == 1) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "own_scanner_raw",
                               ok,
                               "a missed key is put back as its placeholder "
                               "text");

    done = 0;
    (void)d_interp_sink_init(&sink,
                             out,
                             sizeof(out) - 1);
    scanner = d_producer_make(&d_internal_tests_interp_one_key,
                              &done,
                              sizeof(struct dj_interp_piece));
    (void)d_interpolate(&scanner,
                        &chain,
                        &sink,
                        &report);
    out[sink.written] = '\0';
    ok      = ( (strcmp(out,
                        "gone") == 0) &&
                (report.missed == 1) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "own_scanner_no_raw",
                               ok,
                               "without placeholder text a miss is its name");

    return result;
}

/*
d_tests_interp_engine_unusable
  Tests the engine's unusable requests.
  Tests the following:
  - no scanner, or no sink: false, and a report of zeros
  - d_interpolate_text with no buffer for a capacity: false
*/
bool
d_tests_interp_engine_unusable(
    struct dj_test_suite* _suite
)
{
    char out[16] = {0};

    d_test_suite_test(_suite,
                      "unusable");

    bool result = true;

    struct dj_interp_report report = {0};

    report.pieces = 7;

    struct dj_interp_sink sink = {0};

    (void)d_interp_sink_init(&sink,
                             out,
                             sizeof(out));
    bool ok = ( (!d_interpolate(NULL,
                                NULL,
                                &sink,
                                &report))  &&
                (report.pieces == 0)       &&
                (report.written == 0) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "unusable_no_scanner",
                               ok,
                               "no scanner: false, and a report of zeros");

    struct dj_interp_scanner state = {0};

    struct dj_producer scanner = d_interp_brace_scanner(&state,
                                                        "{x}",
                                                        3);
    ok      = !d_interpolate(&scanner,
                             NULL,
                             NULL,
                             &report);
    result &= D_TEST_CHECK_MSG(_suite,
                               "unusable_no_sink",
                               ok,
                               "no sink: false");

    ok      = !d_interpolate_text("{x}",
                                  3,
                                  NULL,
                                  NULL,
                                  4,
                                  &report);
    result &= D_TEST_CHECK_MSG(_suite,
                               "unusable_no_buffer",
                               ok,
                               "no buffer for a capacity: false");

    return result;
}

/*
d_tests_interp_engine_all
  Section 2: the engine.
*/
bool
d_tests_interp_engine_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "engine");

    bool result = true;

    result &= d_tests_interp_engine_substitution(_suite);
    result &= d_tests_interp_engine_escapes(_suite);
    result &= d_tests_interp_engine_chain(_suite);
    result &= d_tests_interp_engine_sink(_suite);
    result &= d_tests_interp_engine_own_scanners(_suite);
    result &= d_tests_interp_engine_unusable(_suite);

    return result;
}
