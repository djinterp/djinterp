/*******************************************************************************
* djinterp [parse.expr]                                   expr_tests_reporting.c
*
* Expression core v2's C suite, block "reporting": the diagnostics parse
* reports. parse.core's code table; a template written from its facts, and
* checked; facts stored with their record and read back; the streaming hook,
* given each diagnostic with its notes; what a sink's diagnostics carry, and
* the run's switches; each message the parser writes, held to its row's
* template written from the facts it stored; and a sink printed to stdout.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/expr/expr_tests_reporting.c
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./expr_tests.h"  // corresponding header

// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_dup_fd
#include "../../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream


//==============================================================================
// 1.  PARSE.CORE'S TABLE
//==============================================================================

/*
dj_tests_expr_core_row
  struct: one row of parse.core's code table, as text.
*/
struct dj_tests_expr_core_row
{
    const char* module;
    int         number;
    const char* name;
    const char* cls;
    const char* grade;
    const char* text;
    const char* facts;
};

// D_TESTS_EXPR_CORE_ROW
//   macro: a core row as the test reads it back: each field as text.
#define D_TESTS_EXPR_CORE_ROW(_module, _number, _name, _class, _grade,        \
                              _template, _facts)                              \
    { #_module, (_number), #_name, #_class, #_grade, (_template), #_facts },

static const struct dj_tests_expr_core_row dj_internal_core_rows[] =
{
    D_PARSE_CORE_CODES(D_TESTS_EXPR_CORE_ROW,
                       parse_core)
};

/*
d_tests_expr_core_table
  parse.core's code table, as the codes manifest and the log read it.
  Tests the following:
  - a row for each core code, numbered 0 to 9 in order, each parse_core's
    and each name its own
  - each row's class and grade as the log's vocabulary agreed them: one
    class per fault, failed where a budget or memory ran out, rejected
    otherwise
  - every template is one parse writes as the log does, naming only its
    row's facts
*/
bool
d_tests_expr_core_table(void)
{
    static const char* const CLASSES[] =
    {
        "FORMAT_TRUNCATED", "RESOURCE_BUDGET",  "LOOKUP_NOT_FOUND",
        "ARGUMENT_INVALID", "RESOURCE_MEMORY",  "TYPE_MISMATCH",
        "POSITION_RANGE",   "LOOKUP_NOT_FOUND", "FORMAT_UNSUPPORTED",
        "RESOURCE_BUDGET"
    };
    static const char* const GRADES[] =
    {
        "REJECTED", "FAILED",   "REJECTED", "REJECTED", "FAILED",
        "REJECTED", "REJECTED", "REJECTED", "REJECTED", "FAILED"
    };
    const size_t count   = D_ARRAY_COUNT(dj_internal_core_rows);
    bool         ordered = (count == (size_t)D_PARSE_DIAG_CAPACITY + 1u);
    bool         named   = true;
    bool         classed = true;
    bool         sound   = true;

    // each row: numbered in order, of parse.core, its class and grade as
    // listed, and its template sound
    for (size_t i = 0u; ( (ordered) &&
                          (i < count) ); ++i)
    {
        const struct dj_tests_expr_core_row* row = &dj_internal_core_rows[i];
        const int32_t                        at  =
            d_parse_diag_template_check(row->text,
                                        row->facts);

        ordered = (row->number == (int)i);
        named   = ( (named) &&
                    (strcmp(row->module,
                            "parse_core") == 0) );

        // no name used by an earlier row
        for (size_t k = 0u; k < i; ++k)
        {
            named = ( (named) &&
                      (strcmp(row->name,
                              dj_internal_core_rows[k].name) != 0) );
        }

        classed = ( (classed)                  &&
                    (strcmp(row->cls,
                            CLASSES[i]) == 0)  &&
                    (strcmp(row->grade,
                            GRADES[i]) == 0) );

        // a template that does not check says where it fails
        if (at >= 0)
        {
            D_TEST_NOTE("row %d's template fails at byte %ld",
                        row->number,
                        (long)at);
            sound = false;
        }
    }

    named = ( (named)                    &&
              (strcmp(dj_internal_core_rows[D_PARSE_DIAG_CAPACITY].name,
                      "capacity") == 0)  &&
              (strcmp(dj_internal_core_rows[D_PARSE_DIAG_TRUNCATED].name,
                      "truncated") == 0) );

    // each check is reported, whatever the one before it found
    bool ok = d_tests_expr_expect(ordered,
                                  "a row for each core code, in order",
                                  __LINE__);

    ok = ( (d_tests_expr_expect(named,
                                "each row parse_core's, its name its own",
                                __LINE__)) &&
           (ok) );
    ok = ( (d_tests_expr_expect(classed,
                                "each row's class and grade as agreed",
                                __LINE__)) &&
           (ok) );
    ok = ( (d_tests_expr_expect(sound,
                                "each template sound, naming only its facts",
                                __LINE__)) &&
           (ok) );

    return ok;
}


//==============================================================================
// 2.  TEMPLATES
//==============================================================================

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

/**
 * @brief Whether a template, written from some facts into a buffer of a size,
 *        gives a text and reports a length.
 *
 * @param[in] _pattern   the template.
 * @param[in] _facts     the facts; may be NULL when `_count` is 0.
 * @param[in] _count     how many.
 * @param[in] _size      the buffer's size, at most 128.
 * @param[in] _expected  the text it must give.
 * @param[in] _length    the length it must report.
 * @return true when it gives both, false otherwise.
 */
static bool
d_internal_writes(
    const char*                      _pattern,
    const struct dj_parse_diag_fact* _facts,
    uint32_t                         _count,
    size_t                           _size,
    const char*                      _expected,
    size_t                           _length
)
{
    char         out[128] = {0};
    const size_t length   = d_parse_diag_write(_pattern,
                                               _facts,
                                               _count,
                                               out,
                                               _size);

    // a wrong result says what was written and what was wanted
    if ( (length != _length) ||
         (strcmp(out,
                 _expected) != 0) )
    {
        D_TEST_NOTE("\"%s\" wrote \"%s\" (%lu), not \"%s\" (%lu)",
                    _pattern,
                    out,
                    (unsigned long)length,
                    _expected,
                    (unsigned long)_length);

        return false;
    }

    return true;
}

/*
d_tests_expr_diag_write
  A template written from its facts, as the log writes one.
  Tests the following:
  - text is copied, and a field writes its fact's value: text as its bytes,
    an integer in decimal at every magnitude to 2^64 - 1, signed, a flag as
    true or false, and nothing for no value or no fact
  - a block is shown where its fact holds ({?}) or does not ({^}), {:}
    starting the other branch, nested, and closed by {/} or {/name}
  - {{ and }} are braces; an unclosed brace is text; a field's
    specification is not parse's, and the field is written as {name} is
  - the length is snprintf's: the whole text's, the buffer cut and ended
*/
bool
d_tests_expr_diag_write(void)
{
    struct dj_parse_diag_fact facts[8] = {0};

    facts[0] = d_parse_diag_fact_text("t",
                                      "hi",
                                      2u);
    facts[1] = d_parse_diag_fact_unsigned("n",
                                          0ul);
    facts[2] = d_parse_diag_fact_unsigned("u",
                                          4294967295ul);
    facts[3] = d_parse_diag_fact_signed("s",
                                        -5L);
    facts[4] = d_parse_diag_fact_flag("yes",
                                      1);
    facts[5] = d_parse_diag_fact_flag("no",
                                      0);
    facts[6] = d_parse_diag_fact_none("none");
    facts[7] = d_parse_diag_fact_text("empty",
                                      "",
                                      0u);

    bool ok =
        d_tests_expr_expect(( (d_internal_writes("a {t} b",
                                                 facts,
                                                 8u,
                                                 128u,
                                                 "a hi b",
                                                 6u))   &&
                              (d_internal_writes("{n} {u} {s}",
                                                 facts,
                                                 8u,
                                                 128u,
                                                 "0 4294967295 -5",
                                                 15u))  &&
                              (d_internal_writes("{yes}/{no}",
                                                 facts,
                                                 8u,
                                                 128u,
                                                 "true/false",
                                                 10u))  &&
                              (d_internal_writes("[{none}{empty}{missing}]",
                                                 facts,
                                                 8u,
                                                 128u,
                                                 "[]",
                                                 2u)) ),
                            "fields write their values, and nothing for none",
                            __LINE__);

    // past 32 bits, and the most
    struct dj_parse_diag_fact big = d_parse_diag_fact_none("b");
    big.kind = (uint8_t)D_PARSE_DIAG_FACT_INTEGER;
    big.high = 1u;
    ok = d_tests_expr_expect(( (ok) &&
                               (d_internal_writes("{b}",
                                                  &big,
                                                  1u,
                                                  128u,
                                                  "4294967296",
                                                  10u)) ),
                             "2^32 in decimal",
                             __LINE__);

    big.high = 0xFFFFFFFFu;
    big.low  = 0xFFFFFFFFu;
    ok = d_tests_expr_expect(( (ok) &&
                               (d_internal_writes("{b}",
                                                  &big,
                                                  1u,
                                                  128u,
                                                  "18446744073709551615",
                                                  20u)) ),
                             "2^64 - 1 in decimal",
                             __LINE__);

    big.negative = 1u;
    big.high     = 0x80000000u;
    big.low      = 0u;
    ok = d_tests_expr_expect(( (ok) &&
                               (d_internal_writes("{b}",
                                                  &big,
                                                  1u,
                                                  128u,
                                                  "-9223372036854775808",
                                                  20u)) ),
                             "-2^63 in decimal",
                             __LINE__);

    ok = d_tests_expr_expect(
             ( (ok)                     &&
               (d_internal_writes("{?t}y{:}n{/}{?empty}y{:}n{/}{?none}y{/}",
                                  facts,
                                  8u,
                                  128u,
                                  "yn",
                                  2u))  &&
               (d_internal_writes("{?u}y{/}{?n}y{:}n{/}{?yes}y{/}{?no}y{/}",
                                  facts,
                                  8u,
                                  128u,
                                  "yny",
                                  3u))  &&
               (d_internal_writes("{^no}not{/no}{^yes}x{:}so{/yes}",
                                  facts,
                                  8u,
                                  128u,
                                  "notso",
                                  5u))  &&
               (d_internal_writes("{?yes}A{?no}B{:}C{?t}{t}{/}{/}D{:}E{/}!",
                                  facts,
                                  8u,
                                  128u,
                                  "AChiD!",
                                  6u))  &&
               (d_internal_writes("{?no}A{?yes}B{/}C{:}D{/}",
                                  facts,
                                  8u,
                                  128u,
                                  "D",
                                  1u)) ),
             "blocks shown as their facts hold, nested",
             __LINE__);

    ok = d_tests_expr_expect(( (ok)                     &&
                               (d_internal_writes("{{t}} {t",
                                                  facts,
                                                  8u,
                                                  128u,
                                                  "{t} {t",
                                                  6u))  &&
                               (d_internal_writes("<{t:>5}>",
                                                  facts,
                                                  8u,
                                                  128u,
                                                  "<hi>",
                                                  4u)) ),
                             "braces, an unclosed brace, a specification",
                             __LINE__);

    ok = d_tests_expr_expect(( (ok)                            &&
                               (d_internal_writes("abcdef",
                                                  NULL,
                                                  0u,
                                                  4u,
                                                  "abc",
                                                  6u))         &&
                               (d_internal_writes("a {t} b",
                                                  facts,
                                                  8u,
                                                  4u,
                                                  "a h",
                                                  6u))         &&
                               (d_parse_diag_write("a {t} b",
                                                   facts,
                                                   8u,
                                                   NULL,
                                                   0u) == 6u)  &&
                               (d_parse_diag_write(NULL,
                                                   facts,
                                                   8u,
                                                   NULL,
                                                   0u) == 0u) ),
                             "the whole length, the buffer cut and ended",
                             __LINE__);

    return ok;
}

#else

/*
d_tests_expr_diag_write
  No text is carried: skipped.
*/
bool
d_tests_expr_diag_write(void)
{
    D_TEST_SKIP(D_TESTS_EXPR_NO_TEXT);
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT

/*
d_tests_expr_diag_check
  A template's soundness, as parse and the log both need it.
  Tests the following:
  - fields, tests, branches, ends by name and braces, each naming its facts,
    pass
  - each refusal at its construct's byte: a name not among the facts, a
    specification or a conversion, a block never closed, an end with no
    block or of another name, a second {:}, a lone }, a block nested past
    eight
*/
bool
d_tests_expr_diag_check(void)
{
    static const struct
    {
        const char* pattern;
        const char* facts;
        int32_t     at;
    }
    CASES[] =
    {
        { "plain text",                         "()",        -1 },
        { "{a} and {{b}}",                      "(a)",       -1 },
        { "{?a}x{:}y{/}{^b}z{/b}",              "(a, b)",    -1 },
        { "{?a}{?b}{a}{/b}{/a}",                "(a, b)",    -1 },
        { "{b}",                                "(a)",        0 },
        { "x {a:>3}",                           "(a)",        2 },
        { "{a!json}",                           "(a)",        0 },
        { "{?a}open",                           "(a)",        8 },
        { "{/}",                                "()",         0 },
        { "{?a}x{/b}",                          "(a, b)",     5 },
        { "{?a}{:}{:}{/}",                      "(a)",        7 },
        { "a}",                                 "()",         1 },
        { "{}",                                 "()",         0 },
        { "{?a}{?a}{?a}{?a}{?a}{?a}{?a}{?a}{?a}", "(a)",     32 }
    };
    bool ok = true;

    // each template, checked for where it fails, if anywhere
    for (size_t i = 0u; i < D_ARRAY_COUNT(CASES); ++i)
    {
        const int32_t at = d_parse_diag_template_check(CASES[i].pattern,
                                                       CASES[i].facts);

        // the wrong place says so
        if (at != CASES[i].at)
        {
            D_TEST_NOTE("\"%s\": %ld, not %ld",
                        CASES[i].pattern,
                        (long)at,
                        (long)CASES[i].at);
            ok = false;
        }
    }

    ok = d_tests_expr_expect(ok,
                             "each template's soundness at its byte",
                             __LINE__);
    ok = d_tests_expr_expect(( (ok)                                      &&
                               (d_parse_diag_template_check(NULL,
                                                            "()") == 0)  &&
                               (d_parse_diag_template_check("{a}",
                                                            NULL) == 0) ),
                             "no template, and no facts list, refused",
                             __LINE__);

    return ok;
}


//==============================================================================
// 3.  FACTS
//==============================================================================

#if (D_INTERNAL_PARSE_DIAG_FACTS == 1)

/**
 * @brief Reports one error with four facts and a template into a sink.
 *
 * @param[in,out] _sink  the sink.
 * @return what d_parse_diag_report returns: 0 when the sink took it.
 */
static int
d_internal_report_one(
    struct dj_parse_diag_sink* _sink
)
{
    struct dj_parse_diag_fact   facts[4] = {0};
    struct dj_parse_diag_report report   = {0};

    facts[0] = d_parse_diag_fact_text("token",
                                      "+=",
                                      2u);
    facts[1] = d_parse_diag_fact_unsigned("items",
                                          7ul);
    facts[2] = d_parse_diag_fact_flag("at_end",
                                      1);
    facts[3] = d_parse_diag_fact_none("open");

    memset(&report,
           0,
           sizeof(report));
    report.severity   = (uint8_t)D_PARSE_SEVERITY_ERROR;
    report.domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_EXPR;
    report.code       = (uint16_t)D_PARSE_EXPR_DIAG_ARITY;
    report.fact_count = 4u;
    report.span       = d_parse_span_make(3u,
                                          2u);
    report.pattern    = "{token} x{items}";
    report.facts      = facts;

    return d_parse_diag_report(_sink,
                               &report,
                               1u);
}

/*
d_tests_expr_diag_facts
  Facts stored with their record, in the sink's facts arena, and read back.
  Tests the following:
  - a record's facts are stored, its count and offset in the record, and
    read back by place and by name: text with its NUL, an integer, a flag,
    no value; a name it lacks, and a place past its last, read nothing
  - a sink with no room for facts stores none, and is not truncated
  - a sink with too little room stores none of the record's, is truncated,
    and still stores and tallies the record and its text
  - a reset empties the facts arena
*/
bool
d_tests_expr_diag_facts(void)
{
    struct dj_parse_diagnostic items[4] = {0};
    char                       text[256] = {0};
    char                       room[256] = {0};
    struct dj_parse_diag_sink  sink = {0};
    struct dj_parse_diag_fact  fact = {0};

    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));
    d_parse_diag_sink_facts(&sink,
                            room,
                            (uint32_t)sizeof(room));
    (void)d_parse_diag_sink_carry(&sink,
                                  D_PARSE_DIAG_CARRY_TEXT |
                                  D_PARSE_DIAG_CARRY_FACTS);

    bool ok = d_tests_expr_expect(( (d_internal_report_one(&sink) == 0)  &&
                                    (sink.count == 1u)                   &&
                                    (items[0].fact_count == 4u)          &&
                                    (items[0].facts == 0u)               &&
                                    (sink.facts_used > 4u * 16u)         &&
                                    (!d_parse_diag_truncated(&sink)) ),
                                  "a record's four facts are stored with it",
                                  __LINE__);

    ok = d_tests_expr_expect(
             ( (ok)                                               &&
               (d_parse_diag_fact_at(&sink,
                                     &items[0],
                                     0u,
                                     &fact) == 1)                 &&
               (strcmp(fact.name,
                       "token") == 0)                             &&
               (fact.kind == (uint8_t)D_PARSE_DIAG_FACT_TEXT)     &&
               (fact.size == 2u)                                  &&
               (strcmp(fact.text,
                       "+=") == 0)                                &&
               (d_parse_diag_fact_at(&sink,
                                     &items[0],
                                     1u,
                                     &fact) == 1)                 &&
               (fact.kind == (uint8_t)D_PARSE_DIAG_FACT_INTEGER)  &&
               (fact.low == 7u)                                   &&
               (fact.high == 0u)                                  &&
               (d_parse_diag_fact_at(&sink,
                                     &items[0],
                                     2u,
                                     &fact) == 1)                 &&
               (fact.kind == (uint8_t)D_PARSE_DIAG_FACT_FLAG)     &&
               (fact.low == 1u)                                   &&
               (d_parse_diag_fact_at(&sink,
                                     &items[0],
                                     3u,
                                     &fact) == 1)                 &&
               (strcmp(fact.name,
                       "open") == 0)                              &&
               (fact.kind == (uint8_t)D_PARSE_DIAG_FACT_NONE) ),
             "each fact read back by its place",
             __LINE__);

    ok = d_tests_expr_expect(( (ok)                               &&
                               (d_parse_diag_fact_find(&sink,
                                                       &items[0],
                                                       "at_end",
                                                       &fact) ==
                                2)                                &&
                               (fact.low == 1u)                   &&
                               (d_parse_diag_fact_find(&sink,
                                                       &items[0],
                                                       "first",
                                                       NULL) ==
                                -1)                               &&
                               (d_parse_diag_fact_at(&sink,
                                                     &items[0],
                                                     4u,
                                                     NULL) == 0)  &&
                               (d_parse_diag_fact_at(NULL,
                                                     &items[0],
                                                     0u,
                                                     NULL) == 0)  &&
                               (d_parse_diag_fact_find(&sink,
                                                       &items[0],
                                                       NULL,
                                                       NULL) == -1) ),
                             "by name, and nothing past them",
                             __LINE__);

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)
    ok = d_tests_expr_expect(( (ok) &&
                               (strcmp(d_parse_diag_message(&sink,
                                                            &items[0]),
                                       "+= x7") == 0) ),
                             "the text written from the template and the facts",
                             __LINE__);
#endif  // D_INTERNAL_PARSE_DIAG_TEXT

    // no room: none stored, and nothing lost that was asked to be kept
    d_parse_diag_sink_facts(&sink,
                            NULL,
                            0u);
    d_parse_diag_sink_reset(&sink);
    ok = d_tests_expr_expect(
             ( (ok)                                       &&
               (d_internal_report_one(&sink) == 0)        &&
               (items[0].fact_count == 0u)                &&
               (items[0].facts == D_PARSE_DIAG_NO_FACTS)  &&
               (!d_parse_diag_truncated(&sink)) ),
             "a sink with no room keeps no facts, and is not truncated",
             __LINE__);

    // too little room: none of the record's, the record and text kept
    d_parse_diag_sink_facts(&sink,
                            room,
                            40u);
    d_parse_diag_sink_reset(&sink);
    ok = d_tests_expr_expect(
             ( (ok)                                                &&
               (d_internal_report_one(&sink) == 0)                 &&
               (sink.count == 1u)                                  &&
               (items[0].fact_count == 0u)                         &&
               (items[0].facts == D_PARSE_DIAG_NO_FACTS)           &&
               (sink.facts_used == 0u)                             &&
               (d_parse_diag_truncated(&sink))                     &&
               (d_parse_diag_tally(&sink,
                                   D_PARSE_SEVERITY_ERROR) == 1u)  &&
               ( (D_INTERNAL_PARSE_DIAG_TEXT == 0) ||
                 (items[0].message != D_PARSE_DIAG_NO_MESSAGE) ) ),
             "too little room: no facts, the record and its text kept",
             __LINE__);

    // a reset empties the facts arena too
    d_parse_diag_sink_facts(&sink,
                            room,
                            (uint32_t)sizeof(room));
    (void)d_internal_report_one(&sink);
    d_parse_diag_sink_reset(&sink);
    ok = d_tests_expr_expect(( (ok)                     &&
                               (sink.facts_used == 0u)  &&
                               (sink.count == 0u) ),
                             "a reset empties the facts arena",
                             __LINE__);

    d_parse_diag_sink_release(&sink);

    return ok;
}

#else

/*
d_tests_expr_diag_facts
  No facts are carried: skipped.
*/
bool
d_tests_expr_diag_facts(void)
{
    D_TEST_SKIP(D_TESTS_EXPR_NO_FACTS);
}

#endif  // D_INTERNAL_PARSE_DIAG_FACTS


//==============================================================================
// 4.  HOOKS
//==============================================================================

// dj_tests_expr_seen
//   struct: what the hooks saw: the per-record calls, and the streaming
// hook's last event, copied.
struct dj_tests_expr_seen
{
    uint32_t records;
    uint32_t events;
    uint32_t records_at_event;
    uint16_t code;
    bool     text_given;
    char     text[128];
    uint32_t fact_count;
    char     first_fact[16];
    uint32_t note_count;
    bool     note_continues;
    char     note[64];
};

/**
 * @brief The per-record hook: counts.
 *
 * @param[in,out] _ctx   what was seen, a struct dj_tests_expr_seen, whose
 *                       records are counted.
 * @param[in]     _sink  unused.
 * @param[in]     _diag  unused.
 */
static void
d_internal_seen_record(
    void*                             _ctx,
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diag
)
{
    struct dj_tests_expr_seen* const seen = (struct dj_tests_expr_seen*)_ctx;

    (void)_sink;
    (void)_diag;
    ++seen->records;

    return;
}

/**
 * @brief The streaming hook: copies what it was given.
 *
 * @param[in,out] _ctx    what was seen, a struct dj_tests_expr_seen, which
 *                        receives a copy of the event.
 * @param[in]     _sink   unused.
 * @param[in]     _event  the event.
 */
static void
d_internal_seen_event(
    void*                             _ctx,
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diag_event* _event
)
{
    struct dj_tests_expr_seen* const seen = (struct dj_tests_expr_seen*)_ctx;

    (void)_sink;
    ++seen->events;
    seen->records_at_event = seen->records;
    seen->code             = _event->record->code;
    seen->text_given       = (_event->text != NULL);
    seen->text[0]          = '\0';
    seen->fact_count       = _event->fact_count;
    seen->first_fact[0]    = '\0';
    seen->note_count       = _event->note_count;
    seen->note_continues   = false;
    seen->note[0]          = '\0';

    // the event's words, where it has them
    if (_event->text)
    {
        (void)snprintf(seen->text,
                       sizeof(seen->text),
                       "%.*s",
                       (int)_event->text_size,
                       _event->text);
    }

    // the first fact's name, where it has facts
    if ( (_event->facts) &&
         (_event->fact_count > 0u) )
    {
        (void)snprintf(seen->first_fact,
                       sizeof(seen->first_fact),
                       "%s",
                       _event->facts[0].name);
    }

    // the first note, where it has notes
    if (_event->note_count > 0u)
    {
        seen->note_continues = ((_event->notes[0].record->flags &
                                 D_PARSE_DIAG_FLAG_CONTINUATION) != 0u);

        // the note's words, where it has them
        if (_event->notes[0].text)
        {
            (void)snprintf(seen->note,
                           sizeof(seen->note),
                           "%.*s",
                           (int)_event->notes[0].text_size,
                           _event->notes[0].text);
        }
    }

    return;
}

/**
 * @brief Reports an error with a template, a fact and a note of its own words,
 *        and then as many more notes as asked.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _notes  how many notes, the first its own words, up to eleven.
 * @return what d_parse_diag_report returns: 0 when the sink took it.
 */
static int
d_internal_report_noted(
    struct dj_parse_diag_sink* _sink,
    uint32_t                   _notes
)
{
    struct dj_parse_diag_report     reports[12] = {0};
    const struct dj_parse_diag_fact facts[1]    =
    {
        d_parse_diag_fact_text("open",
                               "(",
                               1u)
    };

    memset(reports,
           0,
           sizeof(reports));
    reports[0].severity   = (uint8_t)D_PARSE_SEVERITY_ERROR;
    reports[0].domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_EXPR;
    reports[0].code       = (uint16_t)D_PARSE_EXPR_DIAG_UNCLOSED;
    reports[0].fact_count = 1u;
    reports[0].span       = d_parse_span_make(0u,
                                              1u);
    reports[0].pattern    = "'{open}' is never closed";
    reports[0].facts      = facts;

    // the notes after the diagnostic, as many as asked and the arrays hold
    for (uint32_t i = 1u; ( (i <= _notes) &&
                            (i < 12u) ); ++i)
    {
        reports[i].severity = (uint8_t)D_PARSE_SEVERITY_NOTE;
        reports[i].domain   = (uint16_t)D_PARSE_DIAG_DOMAIN_EXPR;
        reports[i].code     = (uint16_t)D_PARSE_EXPR_DIAG_UNCLOSED;
        reports[i].span     = d_parse_span_make(6u,
                                                0u);
        reports[i].message  = "the expression ends here";
    }

    return d_parse_diag_report(_sink,
                               reports,
                               1u + _notes);
}

/*
d_tests_expr_diag_stream
  The streaming hook, given each diagnostic once, with its notes.
  Tests the following:
  - it is called once for a diagnostic and its note, after the per-record
    hook was called for both, and given the note flagged a continuation,
    with its own words
  - asked for facts alone, it is given the facts and no text; asked for
    text too, the text the sink stored
  - on a sink that stores no text, the text is written for it
  - it is given only what the sink's diagnostics carry, and its
    installation says what that is
  - a diagnostic below the filter is not streamed, nor its notes; notes
    past D_PARSE_DIAG_NOTES_MAX are stored but not streamed
*/
bool
d_tests_expr_diag_stream(void)
{
    struct dj_parse_diagnostic items[16] = {0};
    char                       text[512] = {0};
    struct dj_parse_diag_sink  sink      = {0};
    struct dj_tests_expr_seen  seen      = {0};
    const uint8_t              built     =
        d_parse_diag_sink_carry(NULL,
                                D_PARSE_DIAG_CARRY_TEXT |
                                D_PARSE_DIAG_CARRY_FACTS);
    const bool                 has_text  =
        ((built & D_PARSE_DIAG_CARRY_TEXT) != 0u);
    const bool                 has_facts =
        ((built & D_PARSE_DIAG_CARRY_FACTS) != 0u);

    memset(&seen,
           0,
           sizeof(seen));
    d_parse_diag_sink_init(&sink,
                           items,
                           16u,
                           text,
                           (uint32_t)sizeof(text));
    (void)d_parse_diag_sink_carry(&sink,
                                  built);
    d_parse_diag_sink_hook(&sink,
                           d_internal_seen_record,
                           &seen);
    uint8_t given = d_parse_diag_sink_stream(&sink,
                                             d_internal_seen_event,
                                             &seen,
                                             D_PARSE_DIAG_STREAM_FACTS);

    bool ok = d_tests_expr_expect(
                  ( (given == (built & D_PARSE_DIAG_STREAM_FACTS))       &&
                    (d_internal_report_noted(&sink,
                                             1u) == 0)                   &&
                    (seen.events == 1u)                                  &&
                    (seen.records == 2u)                                 &&
                    (seen.records_at_event == 2u)                        &&
                    (seen.code == (uint16_t)D_PARSE_EXPR_DIAG_UNCLOSED)  &&
                    (seen.note_count == 1u)                              &&
                    (seen.note_continues)                                &&
                    ( (!has_text) ||
                      (strcmp(seen.note,
                              "the expression ends here") == 0) ) ),
                  "once for a diagnostic and its note, after both records",
                  __LINE__);

    ok = d_tests_expr_expect(( (ok)                                          &&
                               (!seen.text_given)                            &&
                               (seen.fact_count == ((has_facts) ? 1u : 0u))  &&
                               ( (!has_facts) ||
                                 (strcmp(seen.first_fact,
                                         "open") == 0) ) ),
                             "asked for facts alone: the facts, and no text",
                             __LINE__);

    // text too: the stored text
    given = d_parse_diag_sink_stream(&sink,
                                     d_internal_seen_event,
                                     &seen,
                                     D_PARSE_DIAG_STREAM_TEXT |
                                     D_PARSE_DIAG_STREAM_FACTS);
    (void)d_internal_report_noted(&sink,
                                  0u);
    ok = d_tests_expr_expect(( (ok)                           &&
                               (given == built)               &&
                               (seen.events == 2u)            &&
                               (seen.note_count == 0u)        &&
                               (seen.text_given == has_text)  &&
                               ( (!has_text) ||
                                 (strcmp(seen.text,
                                         "'(' is never closed") == 0) ) ),
                             "asked for text too: the text the sink stored",
                             __LINE__);

    // a sink that stores nothing: the text written for the hook
    d_parse_diag_sink_init(&sink,
                           NULL,
                           0u,
                           NULL,
                           0u);
    (void)d_parse_diag_sink_carry(&sink,
                                  built);
    (void)d_parse_diag_sink_stream(&sink,
                                   d_internal_seen_event,
                                   &seen,
                                   D_PARSE_DIAG_STREAM_TEXT);
    (void)d_internal_report_noted(&sink,
                                  1u);
    ok = d_tests_expr_expect(
             ( (ok)                                      &&
               (seen.events == 3u)                       &&
               (seen.text_given == has_text)             &&
               ( (!has_text) ||
                 (strcmp(seen.text,
                         "'(' is never closed") == 0) )  &&
               (seen.fact_count == 0u) ),
             "on a sink that stores no text, the text written for it",
             __LINE__);

    // carrying nothing, nothing is given, and the installation says so
    (void)d_parse_diag_sink_carry(&sink,
                                  0u);
    given = d_parse_diag_sink_stream(&sink,
                                     d_internal_seen_event,
                                     &seen,
                                     D_PARSE_DIAG_STREAM_TEXT |
                                     D_PARSE_DIAG_STREAM_FACTS);
    (void)d_internal_report_noted(&sink,
                                  1u);
    ok = d_tests_expr_expect(( (ok)                     &&
                               (given == 0u)            &&
                               (seen.events == 4u)      &&
                               (!seen.text_given)       &&
                               (seen.fact_count == 0u)  &&
                               (seen.note[0] == '\0') ),
                             "carrying nothing, given nothing, and told so",
                             __LINE__);

    // the filter, and notes past the most streamed
    d_parse_diag_sink_init(&sink,
                           items,
                           16u,
                           NULL,
                           0u);
    (void)d_parse_diag_sink_stream(&sink,
                                   d_internal_seen_event,
                                   &seen,
                                   0u);
    ok = d_tests_expr_expect(
             ( (ok)                                         &&
               (d_internal_report_noted(&sink,
                                        10u) == 0)          &&
               (seen.events == 5u)                          &&
               (seen.note_count == D_PARSE_DIAG_NOTES_MAX)  &&
               (sink.count == 11u)                          &&
               (d_parse_diag_tally(&sink,
                                   D_PARSE_SEVERITY_NOTE) == 10u) ),
             "notes past the most are stored, not streamed",
             __LINE__);

    d_parse_diag_sink_init(&sink,
                           items,
                           16u,
                           NULL,
                           0u);
    (void)d_parse_diag_sink_stream(&sink,
                                   d_internal_seen_event,
                                   &seen,
                                   0u);
    {
        struct dj_parse_diag_report warning = {0};

        memset(&warning,
               0,
               sizeof(warning));
        warning.severity = (uint8_t)D_PARSE_SEVERITY_NOTE;
        d_parse_diag_sink_filter(&sink,
                                 D_PARSE_SEVERITY_WARNING);
        ok = d_tests_expr_expect(( (ok)                             &&
                                   (d_parse_diag_report(&sink,
                                                        &warning,
                                                        1u) == -1)  &&
                                   (d_parse_diag_report(&sink,
                                                        NULL,
                                                        1u) == -1)  &&
                                   (d_parse_diag_report(NULL,
                                                        &warning,
                                                        1u) == -1)  &&
                                   (seen.events == 5u)              &&
                                   (sink.count == 0u) ),
                                 "below the filter: not streamed, not stored",
                                 __LINE__);
    }

    return ok;
}


//==============================================================================
// 5.  WHAT IS CARRIED
//==============================================================================

// d_tests_expr_switches
//   variable: what the test's reader gives.
static struct dj_parse_diag_settings d_tests_expr_switches;

/**
 * @brief A reader of the run's switches, as the djin's is.
 *
 * @param[out] _settings  receives the switches set for the test.
 */
static void
d_internal_read_switches(
    struct dj_parse_diag_settings* _settings
)
{
    *_settings = d_tests_expr_switches;

    return;
}

/*
d_tests_expr_diag_carry
  What a sink's diagnostics carry, and the run's switches.
  Tests the following:
  - a sink carries what the build has, and what is asked of it that the
    build lacks is not given
  - carrying nothing, a templated report stores neither text nor facts; a
    sink with no room for facts given a carry of facts stores none
  - the run's switches are the knobs' until a reader is installed, then the
    reader's of what the build has, and a new sink carries what they say
*/
bool
d_tests_expr_diag_carry(void)
{
    struct dj_parse_diagnostic      items[4]  = {0};
    char                            text[256] = {0};
    char                            room[256] = {0};
    struct dj_parse_diag_sink       sink      = {0};
    struct dj_parse_diag_settings   settings  = {0};
    const uint8_t                   built     =
        (uint8_t)( ((D_INTERNAL_PARSE_DIAG_TEXT == 1)
                    ? D_PARSE_DIAG_CARRY_TEXT  : 0u) |
                   ((D_INTERNAL_PARSE_DIAG_FACTS == 1)
                    ? D_PARSE_DIAG_CARRY_FACTS : 0u) );
    struct dj_parse_diag_report     report    = {0};
    const struct dj_parse_diag_fact facts[1]  =
    {
        d_parse_diag_fact_unsigned("n",
                                   3ul)
    };

    memset(&report,
           0,
           sizeof(report));
    report.severity   = (uint8_t)D_PARSE_SEVERITY_ERROR;
    report.fact_count = 1u;
    report.pattern    = "n is {n}";
    report.facts      = facts;

    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));
    d_parse_diag_sink_facts(&sink,
                            room,
                            (uint32_t)sizeof(room));

    bool ok = d_tests_expr_expect(
                  ( (sink.carry == built)                      &&
                    (d_parse_diag_sink_carry(&sink,
                                             0xFFu) == built)  &&
                    (d_parse_diag_sink_carry(NULL,
                                             D_PARSE_DIAG_CARRY_TEXT) ==
                     (built & D_PARSE_DIAG_CARRY_TEXT)) ),
                  "a sink carries what the build has, and no more",
                  __LINE__);

    (void)d_parse_diag_sink_carry(&sink,
                                  0u);
    ok = d_tests_expr_expect(( (ok)                                           &&
                               (d_parse_diag_report(&sink,
                                                    &report,
                                                    1u) == 0)                 &&
                               (items[0].message == D_PARSE_DIAG_NO_MESSAGE)  &&
                               (items[0].facts == D_PARSE_DIAG_NO_FACTS)      &&
                               (sink.text_used == 0u)                         &&
                               (sink.facts_used == 0u) ),
                             "carrying nothing, nothing stored",
                             __LINE__);

    (void)d_parse_diag_sink_carry(&sink,
                                  built);
    ok = d_tests_expr_expect(
             ( (ok)                            &&
               (d_parse_diag_report(&sink,
                                    &report,
                                    1u) == 0)  &&
               ( (D_INTERNAL_PARSE_DIAG_TEXT == 0) ||
                 (strcmp(d_parse_diag_message(&sink,
                                              &items[1]),
                         "n is 3") ==
                  0) )                         &&
               (items[1].fact_count ==
                ((D_INTERNAL_PARSE_DIAG_FACTS == 1) ? 1u : 0u)) ),
             "carrying what the build has, it is stored",
             __LINE__);

    // the switches: the knobs', then the reader's, of what the build has
    d_parse_diag_settings_from(NULL);
    d_parse_diag_settings(&settings);
    ok = d_tests_expr_expect(
             ( (ok)                                                      &&
               (settings.text == (uint8_t)D_INTERNAL_PARSE_DIAG_TEXT)    &&
               (settings.facts == (uint8_t)D_INTERNAL_PARSE_DIAG_FACTS)  &&
               (settings.log == (uint8_t)D_INTERNAL_PARSE_LOG) ),
             "without a reader, the knobs",
             __LINE__);

    d_tests_expr_switches.text  = 0u;
    d_tests_expr_switches.facts = 1u;
    d_tests_expr_switches.log   = 1u;
    d_parse_diag_settings_from(d_internal_read_switches);
    d_parse_diag_settings(&settings);
    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));
    ok = d_tests_expr_expect(
             ( (ok)                                                      &&
               (settings.text == 0u)                                     &&
               (settings.facts == (uint8_t)D_INTERNAL_PARSE_DIAG_FACTS)  &&
               (settings.log == (uint8_t)D_INTERNAL_PARSE_LOG)           &&
               (sink.carry == (built & D_PARSE_DIAG_CARRY_FACTS)) ),
             "with a reader, its switches, of what the build has",
             __LINE__);

    d_parse_diag_settings_from(NULL);
    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));
    ok = d_tests_expr_expect(( (ok) &&
                               (sink.carry == built) ),
                             "the reader taken off, the knobs again",
                             __LINE__);

    return ok;
}


//==============================================================================
// 6.  ONE SOURCE
//==============================================================================

#if ( (D_INTERNAL_PARSE_EXPR_HEAP == 1)  &&                                   \
      (D_INTERNAL_PARSE_DIAG_TEXT == 1)  &&                                   \
      (D_INTERNAL_PARSE_DIAG_FACTS == 1) )

// a row's template, by its code
// D_TESTS_EXPR_PATTERN_ROW
//   macro: a row's template, as a case of the switch over its code.
#define D_TESTS_EXPR_PATTERN_ROW(_module, _number, _name, _class, _grade,     \
                                 _template, _facts)                           \
    case (_number): return (_template);

/**
 * @brief The template parse.expr's table gives a code.
 *
 * @param[in] _code  the code.
 * @return the template, or NULL when the table has no row for the code.
 */
static const char*
d_internal_pattern_of(
    uint16_t _code
)
{
    // each code's row gives its template
    switch (_code)
    {
        D_PARSE_EXPR_CODES(D_TESTS_EXPR_PATTERN_ROW,
                           parse_expr)
        default:
            return NULL;
    }
}

/**
 * @brief Whether every error a parse stored is its row's template written from
 *        the facts it stored with it.
 *
 * @param[in] _run   the run whose sink holds the errors.
 * @param[in] _text  the text parsed.
 * @return true when every error is, false otherwise.
 */
static bool
d_internal_from_facts(
    const struct dj_tests_expr_run* _run,
    const char*                     _text
)
{
    bool ok = (_run->sink.count > 0u);

    // each stored diagnostic, rewritten from its facts
    for (uint32_t i = 0u; ( (ok) &&
                            (i < _run->sink.count) ); ++i)
    {
        const struct dj_parse_diagnostic* d = &_run->items[i];
        struct dj_parse_diag_fact         facts[8] = {0};
        char                              out[256] = {0};
        uint32_t                          n = 0u;

        // notes have words of their own
        if ((d->flags & D_PARSE_DIAG_FLAG_CONTINUATION) != 0u)
        {
            continue;
        }

        // its facts, as many as the array holds
        while ( (n < 8u) &&
                (d_parse_diag_fact_at(&_run->sink,
                                      d,
                                      n,
                                      &facts[n]) == 1) )
        {
            ++n;
        }

        (void)d_parse_diag_write(d_internal_pattern_of(d->code),
                                 facts,
                                 n,
                                 out,
                                 sizeof(out));

        ok = ( (d->domain == (uint16_t)D_PARSE_DIAG_DOMAIN_EXPR)  &&
               (n == (uint32_t)d->fact_count)                     &&
               (strcmp(out,
                       d_parse_diag_message(&_run->sink,
                                            d)) == 0) );

        // a rewrite that differs from the stored words says how
        if (!ok)
        {
            D_TEST_NOTE("'%s': \"%s\" from its facts, \"%s\" stored",
                        _text,
                        out,
                        d_parse_diag_message(&_run->sink,
                                             d));
        }
    }

    return ok;
}

/*
d_tests_expr_one_source
  Each message the parser writes is its row's template written from the
facts it stored: the text and the log come from one definition.
  Tests the following:
  - every error of math's and the command language's tables, each of rows
    0 to 6, the outer close and the unbounded list among them
  - the facts named as the row lists them: the token's own text, unquoted;
    the flags given false where they do not hold
*/
bool
d_tests_expr_one_source(void)
{
    static const char* const MATH[] =
    {
        "1 + * 2", "2 3", "x not y", "1 +", "[1, ]", "x[]", "()",
        "(1 + 2", "f(a, |b", "1 + 2)", "(1 + 2]", "f([1, 2)", "A[1,2,3]",
        "1 + * 2)", "f((a, b))"
    };
    static const char* const CLI[] =
    {
        "a == b == c", "a < b == c"
    };
    struct dj_parse_expr_signature  math = {0};
    struct dj_parse_expr_signature  cli  = {0};
    static struct dj_tests_expr_run run;
    struct dj_parse_diag_fact       fact = {0};
    bool                            ok   = ( (d_tests_expr_math(&math,
                                                                true)) &&
                                             (d_tests_expr_cli(&cli)) );

    // each mathematics case
    for (size_t i = 0u; ( (ok) &&
                          (i < D_ARRAY_COUNT(MATH)) );
         ++i)
    {
        memset(&run,
               0,
               sizeof(run));
        (void)d_tests_expr_parse(&run,
                                 &math,
                                 MATH[i],
                                 0u);
        ok = d_internal_from_facts(&run,
                                   MATH[i]);
        d_parse_expr_term_release(&run.term);
    }

    // each command-line case
    for (size_t i = 0u; ( (ok) &&
                          (i < D_ARRAY_COUNT(CLI)) ); ++i)
    {
        memset(&run,
               0,
               sizeof(run));
        (void)d_tests_expr_parse(&run,
                                 &cli,
                                 CLI[i],
                                 0u);
        ok = d_internal_from_facts(&run,
                                   CLI[i]);
        d_parse_expr_term_release(&run.term);
    }

    ok = d_tests_expr_expect(ok,
                             "every message, its template from its facts",
                             __LINE__);

    // the facts as the row lists them
    memset(&run,
           0,
           sizeof(run));
    (void)d_tests_expr_parse(&run,
                             &math,
                             "f([1, 2)",
                             0u);
    ok = d_tests_expr_expect(( (ok)                                  &&
                               (d_parse_diag_fact_find(&run.sink,
                                                       &run.items[0],
                                                       "token",
                                                       &fact) == 0)  &&
                               (fact.size == 1u)                     &&
                               (fact.text[0] == ')')                 &&
                               (d_parse_diag_fact_find(&run.sink,
                                                       &run.items[0],
                                                       "open",
                                                       &fact) == 1)  &&
                               (fact.text[0] == '[')                 &&
                               (d_parse_diag_fact_find(&run.sink,
                                                       &run.items[0],
                                                       "outer",
                                                       &fact) == 2)  &&
                               (fact.text[0] == '(') ),
                             "an outer close's token, open and outer, unquoted",
                             __LINE__);
    d_parse_expr_term_release(&run.term);

    memset(&run,
           0,
           sizeof(run));
    (void)d_tests_expr_parse(&run,
                             &math,
                             "1 +",
                             0u);
    ok = d_tests_expr_expect(( (ok)                                   &&
                               (d_parse_diag_fact_find(&run.sink,
                                                       &run.items[0],
                                                       "at_end",
                                                       &fact) == 1)   &&
                               (fact.kind ==
                                    (uint8_t)D_PARSE_DIAG_FACT_FLAG)  &&
                               (fact.low == 1u)                       &&
                               (d_parse_diag_fact_find(&run.sink,
                                                       &run.items[0],
                                                       "token",
                                                       &fact) == 0)   &&
                               (fact.kind ==
                                    (uint8_t)D_PARSE_DIAG_FACT_NONE) ),
                             "the end: at_end holds, and the token has no text",
                             __LINE__);
    d_parse_expr_term_release(&run.term);

    memset(&run,
           0,
           sizeof(run));
    (void)d_tests_expr_parse(&run,
                             &math,
                             "1 + * 2",
                             0u);
    ok = d_tests_expr_expect(( (ok)                                   &&
                               (d_parse_diag_fact_find(&run.sink,
                                                       &run.items[0],
                                                       "after_operand",
                                                       &fact) == 1)   &&
                               (fact.kind ==
                                    (uint8_t)D_PARSE_DIAG_FACT_FLAG)  &&
                               (fact.low == 0u) ),
                             "a flag that does not hold is given false",
                             __LINE__);
    d_parse_expr_term_release(&run.term);

    d_parse_expr_signature_release(&math);
    d_parse_expr_signature_release(&cli);

    return ok;
}

#else

/*
d_tests_expr_one_source
  The heap, the text or the facts compiled out: skipped.
*/
bool
d_tests_expr_one_source(void)
{
    D_TEST_SKIP(D_TESTS_EXPR_NO_SOURCE);
}

#endif  // the heap, the text and the facts


//==============================================================================
// 7.  PRINTING
//==============================================================================

// stdout is pointed at a file through descriptors, which a backend with no
// open flags has none of
#if defined(O_WRONLY)

/**
 * @brief Runs d_parse_diag_print on a sink with stdout pointed at a file of the
 *        C level's own, and reads back what it wrote, its carriage returns
 *        left out.
 *
 * @param[in]  _sink  the sink to print; may be NULL.
 * @param[out] _out   receives what was written, terminated, cut to `_size`.
 * @param[in]  _size  the size of `_out`; at least 1.
 * @return true when stdout was pointed at the file and back, false where the
 *         build has no descriptors to do it with.
 */
static bool
d_internal_printed(
    const struct dj_parse_diag_sink* _sink,
    char*                            _out,
    size_t                           _size
)
{
    char path[48];  // filled before it is read

    // a name of the level's own, as the four levels' suites share a folder
    (void)snprintf(path,
                   sizeof(path),
                   "t_parse_diag_print_%ld.tmp",
                   (long)__STDC_VERSION__);
    _out[0] = '\0';
    (void)fflush(stdout);

    // stdout's descriptor, pointed at a file; the FILE* stays the same
    const int  saved      = d_file_dup_fd(1);
    const int  file       = d_file_open(path,
                                        O_WRONLY | O_CREAT | O_TRUNC,
                                        0600);
    const bool redirected = ( (saved >= 0)  &&
                              (file >= 0)   &&
                              (d_file_dup2_fd(file,
                                              1) == 1) );

    // the file's own descriptor: stdout holds the file now
    if (file >= 0)
    {
        (void)d_file_close_fd(file);
    }

    // only a stdout pointed at the file is printed to, and put back after
    if (redirected)
    {
        d_parse_diag_print(_sink);
        (void)fflush(stdout);
        (void)d_file_dup2_fd(saved,
                             1);
    }

    // the copy of stdout's own descriptor, no longer needed
    if (saved >= 0)
    {
        (void)d_file_close_fd(saved);
    }

    FILE* const in = (redirected) ? d_file_open_stream(path,
                                                       "rb")
                                  : NULL;

    // what the print wrote, without the carriage returns a text stream adds
    if (in != NULL)
    {
        size_t at = 0u;
        int    c  = fgetc(in);

        // each byte, up to the room there is
        while ( (c != EOF) &&
                (at + 1u < _size) )
        {
            // a carriage return is the stream's, not the print's
            if (c != '\r')
            {
                _out[at++] = (char)c;
            }

            c = fgetc(in);
        }

        _out[at] = '\0';
        (void)d_file_close_stream(in);
    }

    (void)remove(path);

    return redirected;
}

/**
 * @brief Writes what d_parse_diag_print should write for a sink: each stored
 *        record as d_parse_diag_format writes it into a buffer of
 *        D_PARSE_DIAG_MESSAGE_MAX bytes, a continuation indented two spaces,
 *        and a last line for the records the sink had no room for.
 *
 * @param[in]  _sink  the sink.
 * @param[out] _out   receives the text, terminated, cut to `_size`.
 * @param[in]  _size  the size of `_out`; at least 1.
 */
static void
d_internal_print_expected(
    const struct dj_parse_diag_sink* _sink,
    char*                            _out,
    size_t                           _size
)
{
    static char line[D_PARSE_DIAG_MESSAGE_MAX];
    size_t      at = 0u;

    _out[0] = '\0';

    // each stored record, as its line
    for (uint32_t index = 0u; index < _sink->count; index++)
    {
        const struct dj_parse_diagnostic* const diag = d_parse_diag_at(_sink,
                                                                       index);

        (void)d_parse_diag_format(_sink,
                                  diag,
                                  line,
                                  sizeof(line));
        (void)snprintf(_out + at,
                       _size - at,
                       "%s%s\n",
                       ((diag->flags & D_PARSE_DIAG_FLAG_CONTINUATION) != 0u)
                       ? "  "
                       : "",
                       line);
        at += strlen(_out + at);
    }

    // the records it had no room for, counted
    if (_sink->dropped > 0u)
    {
        (void)snprintf(_out + at,
                       _size - at,
                       "... and %u more not stored\n",
                       (unsigned)_sink->dropped);
    }

    return;
}

/**
 * @brief Fills a sink of three records: an error with a note under it, then
 *        an error longer than D_PARSE_DIAG_MESSAGE_MAX, then two errors it has
 *        no room for.
 *
 * @param[out] _sink    the sink, initialized here.
 * @param[out] _items   its three records.
 * @param[out] _text    its message text.
 * @param[in]  _bytes   the size of `_text`.
 * @param[out] _longer  the long message, of D_PARSE_DIAG_MESSAGE_MAX + 63
 *                      bytes with its terminator.
 */
static void
d_internal_print_sink(
    struct dj_parse_diag_sink*  _sink,
    struct dj_parse_diagnostic* _items,
    char*                       _text,
    uint32_t                    _bytes,
    char*                       _longer
)
{
    struct dj_parse_diag_report reports[2] = {0};

    memset(_longer,
           'x',
           D_PARSE_DIAG_MESSAGE_MAX + 62u);
    _longer[D_PARSE_DIAG_MESSAGE_MAX + 62u] = '\0';
    memset(reports,
           0,
           sizeof(reports));
    reports[0].severity = (uint8_t)D_PARSE_SEVERITY_ERROR;
    reports[0].domain   = (uint16_t)D_PARSE_DIAG_DOMAIN_USER;
    reports[0].code     = 7u;
    reports[0].span     = d_parse_span_make(0u,
                                            1u);
    reports[0].message  = "first";
    reports[1].severity = (uint8_t)D_PARSE_SEVERITY_NOTE;
    reports[1].flags    = (uint8_t)D_PARSE_DIAG_FLAG_CONTINUATION;
    reports[1].domain   = (uint16_t)D_PARSE_DIAG_DOMAIN_USER;
    reports[1].code     = 7u;
    reports[1].span     = d_parse_span_make(2u,
                                            1u);
    reports[1].message  = "under it";
    d_parse_diag_sink_init(_sink,
                           _items,
                           3u,
                           _text,
                           _bytes);
    (void)d_parse_diag_report(_sink,
                              reports,
                              2u);

    // the long one, then two the sink has no room for
    for (uint32_t k = 0u; k < 3u; k++)
    {
        (void)d_parse_diag_emit(_sink,
                                D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSE_DIAG_DOMAIN_USER,
                                8u,
                                d_parse_span_make(4u,
                                                  1u),
                                _longer);
    }

    return;
}

/*
d_tests_expr_diag_print
  d_parse_diag_print, with stdout pointed at a file for the check, where the
build has descriptors to point it with.
  Tests the following:
  - each stored record is a line as d_parse_diag_format writes it, a note
    that continues a diagnostic indented two spaces under it
  - a line longer than D_PARSE_DIAG_MESSAGE_MAX is cut there
  - the records the sink had no room for are counted in a last line
  - no sink prints nothing
*/
bool
d_tests_expr_diag_print(void)
{
    static struct dj_parse_diagnostic items[3];
    static char                       text[4 * D_PARSE_DIAG_MESSAGE_MAX];
    static char                       longer[D_PARSE_DIAG_MESSAGE_MAX + 63];
    static char                       want[8 * D_PARSE_DIAG_MESSAGE_MAX];
    static char                       got[8 * D_PARSE_DIAG_MESSAGE_MAX];
    struct dj_parse_diag_sink         sink;  // filled before it is read

    d_internal_print_sink(&sink,
                          items,
                          text,
                          (uint32_t)sizeof(text),
                          longer);
    d_internal_print_expected(&sink,
                              want,
                              sizeof(want));

    // a build with no descriptors cannot point stdout at a file
    if (!d_internal_printed(&sink,
                            got,
                            sizeof(got)))
    {
        D_TEST_SKIP("no descriptors to point stdout at a file with");
    }

    const char* const second = strchr(got,
                                      '\n');
    const char* const last   = strstr(got,
                                      "... and ");
    const size_t      whole  = d_parse_diag_format(&sink,
                                                   &items[2],
                                                   NULL,
                                                   0u);
    bool              ok     = d_tests_expr_expect(
        ( (sink.count == 3u)    &&
          (sink.dropped == 2u)  &&
          (strcmp(got,
                  want) == 0)   &&
          (second != NULL)      &&
          (strncmp(second + 1,
                   "  ",
                   2u) == 0)    &&
          (last != NULL)        &&
          (strcmp(last,
                  "... and 2 more not stored\n") == 0) ),
        "each record a line, a note under its diagnostic, the rest counted",
        __LINE__);

    ok = d_tests_expr_expect(
             ( (ok) &&
               ( (D_INTERNAL_PARSE_DIAG_TEXT == 0) ||
                 ( (whole >= D_PARSE_DIAG_MESSAGE_MAX) &&
                   (strstr(got,
                           longer) == NULL) ) ) ),
             "a line past D_PARSE_DIAG_MESSAGE_MAX is cut there",
             __LINE__);

    (void)d_internal_printed(NULL,
                             got,
                             sizeof(got));
    ok = d_tests_expr_expect(( (ok) &&
                               (got[0] == '\0') ),
                             "no sink prints nothing",
                             __LINE__);

    return ok;
}

#else

/*
d_tests_expr_diag_print
  A build with no descriptors to point stdout with: skipped.
*/
bool
d_tests_expr_diag_print(void)
{
    D_TEST_SKIP("no descriptors to point stdout at a file with");
}


#endif  // O_WRONLY
