/*******************************************************************************
* djinterp [tools]                                        dawk_host_tests_scan.c
*
* The dawk host suite's block-end scanner: blocks it closes, text that ends
* before them, errors more text cannot mend, what each reports to parse's
* sink, and where.
*
*
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_scan.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy, strcmp, strlen, strncmp


// dj_tests_dawk_scan_sink
//   struct: a sink over storage of its own.
struct dj_tests_dawk_scan_sink
{
    struct dj_parse_diag_sink  sink;
    struct dj_parse_diagnostic items[4];
    char                       text[256];
};

/**
 * @brief An empty sink over its own storage.
 *
 * @param[out] _sink  the sink.
 */
static
void
d_tests_dawk_scan_sink_init(
    struct dj_tests_dawk_scan_sink* _sink
)
{
    d_parse_diag_sink_init(&_sink->sink,
                           _sink->items,
                           4u,
                           _sink->text,
                           (uint32_t)sizeof(_sink->text));

    return;
}

/**
 * @brief Scans a NUL-terminated text with no base, into a new sink.
 *
 * @param[in]  _text  the text.
 * @param[out] _sink  the sink, made new.
 * @param[out] _end   receives the scan's end.
 * @return true when the scan found the closing brace; false otherwise.
 */
static
bool
d_tests_dawk_scan(
    const char*                     _text,
    struct dj_tests_dawk_scan_sink* _sink,
    struct dj_awk_block_end*        _end
)
{
    d_tests_dawk_scan_sink_init(_sink);

    return d_awk_scan_block(_text,
                            strlen(_text),
                            NULL,
                            &_sink->sink,
                            _end);
}

/**
 * @brief Whether _text's block closes at _offset, on _line at _column, with
 *        nothing reported.
 *
 * @param[in] _text    the text.
 * @param[in] _offset  the offset.
 * @param[in] _line    the line's number.
 * @param[in] _column  the column, counted from 1.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_dawk_scan_closes(
    const char* _text,
    size_t      _offset,
    size_t      _line,
    size_t      _column
)
{
    struct dj_tests_dawk_scan_sink sink = {0};
    struct dj_awk_block_end        end  = {0};

    return ( (d_tests_dawk_scan(_text,
                                &sink,
                                &end))   &&
             (end.status == D_AWK_BLOCK_CLOSED)       &&
             (end.offset == _offset)                  &&
             (end.line == _line)                      &&
             (end.column == _column)                  &&
             (end.message == NULL)                    &&
             (sink.sink.count == 0u) );
}

/**
 * @brief Whether _text's scan ends with _status and _code at _offset, reporting
 *        one diagnostic there, flagged incomplete exactly when it is UNCLOSED.
 *
 * @param[in] _text    the text.
 * @param[in] _status  the status it must end with.
 * @param[in] _code    the code.
 * @param[in] _offset  the offset.
 * @return true when it does; false otherwise.
 */
static
bool
d_tests_dawk_scan_fails(
    const char*              _text,
    enum dj_awk_block_status _status,
    enum dj_awk_scan_diag    _code,
    size_t                   _offset
)
{
    struct dj_tests_dawk_scan_sink    sink = {0};
    struct dj_awk_block_end           end  = {0};
    const struct dj_parse_diagnostic* diag = NULL;
    const uint8_t                     flag =
        (uint8_t)( (_status == D_AWK_BLOCK_UNCLOSED)
                   ? D_PARSE_DIAG_FLAG_INCOMPLETE
                   : 0u );

    // a text that scans without fault fails the test
    if (d_tests_dawk_scan(_text,
                          &sink,
                          &end))
    {
        return false;
    }

    diag = d_parse_diag_at(&sink.sink,
                           0u);

    return ( (end.status == _status)                                    &&
             (end.code == _code)                                        &&
             (end.offset == _offset)                                    &&
             (end.message != NULL)                                      &&
             (sink.sink.count == 1u)                                    &&
             (diag != NULL)                                             &&
             (diag->severity == (uint8_t)D_PARSE_SEVERITY_ERROR)        &&
             ((diag->flags & D_PARSE_DIAG_FLAG_INCOMPLETE) == flag)     &&
             (diag->domain == (uint16_t)D_PARSE_DIAG_DOMAIN_AWK)        &&
             (diag->code == (uint16_t)_code)                            &&
             (diag->span.offset == (uint32_t)_offset) );
}

/*
d_tests_dawk_scan_closed
  Blocks the scanner closes.
  Tests the following:
  - the first brace at depth 0 closes, its offset, line and column given,
    nothing reported
  - braces the program opens close their own
  - a brace in a string, a regular expression or a comment closes nothing
  - a slash after an operand divides, so the brace after it closes
  - a backslash before a newline, LF or CR LF, continues the line
  - what follows the closing brace is not read
*/
bool
d_tests_dawk_scan_closed(void)
{
    D_TEST_EXPECT(d_tests_dawk_scan_closes("}",
                                           0u,
                                           1u,
                                           1u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("print 1 }",
                                           8u,
                                           1u,
                                           9u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("print 1\n  }",
                                           10u,
                                           2u,
                                           3u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("\r\n}",
                                           2u,
                                           2u,
                                           1u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("BEGIN { if (x) { y = 1 } } }",
                                           27u,
                                           1u,
                                           28u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("print \"}\" }",
                                           10u,
                                           1u,
                                           11u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("print \"\\\"}\" }",
                                           12u,
                                           1u,
                                           13u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("/}/ { n++ } }",
                                           12u,
                                           1u,
                                           13u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("$0 ~ /[}]/ }",
                                           11u,
                                           1u,
                                           12u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("# } here\n}",
                                           9u,
                                           2u,
                                           1u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("x = a / 2 } / 3",
                                           10u,
                                           1u,
                                           11u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("x = 1 \\\n}",
                                           8u,
                                           2u,
                                           1u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("x = 1 \\\r\n}",
                                           9u,
                                           2u,
                                           1u));
    D_TEST_EXPECT(d_tests_dawk_scan_closes("} \"never closed",
                                           0u,
                                           1u,
                                           1u));

    return true;
}

/*
d_tests_dawk_scan_unclosed
  Text that ends before the block closes: UNCLOSED, flagged incomplete.
  Tests the following:
  - no text, a program with no closing brace, and braces all closed by the
    program's own: BLOCK, at the end
  - the end inside a string, a regular expression or an escape: their code
  - the end inside a comment, or after a continuing backslash: BLOCK
  - a backslash the text ends with, or ends with and a carriage return
    after, which a newline would make a continuation: BYTE
*/
bool
d_tests_dawk_scan_unclosed(void)
{
    struct dj_awk_block_end end = {0};

    D_TEST_EXPECT(d_tests_dawk_scan_fails("",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_BLOCK,
                                          0u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("print 1",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_BLOCK,
                                          7u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("{ }\n",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_BLOCK,
                                          4u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("print \"ab}",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_STRING,
                                          10u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("/a}b",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_REGEX,
                                          4u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("print \"a\\",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_ESCAPE,
                                          9u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("/a\\",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_ESCAPE,
                                          3u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("x # }",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_BLOCK,
                                          5u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("x = 1 \\\n",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_BLOCK,
                                          8u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("x = 1 \\",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_BYTE,
                                          7u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("x = 1 \\\r",
                                          D_AWK_BLOCK_UNCLOSED,
                                          D_AWK_SCAN_DIAG_BYTE,
                                          7u));

    // the position of an end on a later line
    D_TEST_EXPECT(!d_awk_scan_block("a\nbc",
                                    4u,
                                    NULL,
                                    NULL,
                                    &end));
    D_TEST_EXPECT( (end.line == 2u) &&
                   (end.column == 3u) &&
                   (end.offset == 4u) &&
                   (strcmp(end.message,
                           "the text ends before the block's closing brace")
                    == 0) );

    return true;
}

/*
d_tests_dawk_scan_lexical
  Errors no more text can mend: LEXICAL, not flagged.
  Tests the following:
  - a newline ending a string or a regular expression, a brace after it or
    not, at the newline
  - a byte that begins no token, a lone ampersand among them, and a
    backslash with more text after it
  - the sink holds the lexer's own words, which name the byte, where the
    message names its kind
*/
bool
d_tests_dawk_scan_lexical(void)
{
    struct dj_tests_dawk_scan_sink    sink = {0};
    struct dj_awk_block_end           end  = {0};
    const struct dj_parse_diagnostic* diag = NULL;

    D_TEST_EXPECT(d_tests_dawk_scan_fails("print \"abc\n\" }",
                                          D_AWK_BLOCK_LEXICAL,
                                          D_AWK_SCAN_DIAG_STRING,
                                          10u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("print \"abc\n",
                                          D_AWK_BLOCK_LEXICAL,
                                          D_AWK_SCAN_DIAG_STRING,
                                          10u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("/ab\n/ }",
                                          D_AWK_BLOCK_LEXICAL,
                                          D_AWK_SCAN_DIAG_REGEX,
                                          3u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("a & b }",
                                          D_AWK_BLOCK_LEXICAL,
                                          D_AWK_SCAN_DIAG_BYTE,
                                          3u));
    D_TEST_EXPECT(d_tests_dawk_scan_fails("x \\ y }",
                                          D_AWK_BLOCK_LEXICAL,
                                          D_AWK_SCAN_DIAG_BYTE,
                                          3u));

    D_TEST_EXPECT(!d_tests_dawk_scan("x @ }",
                                     &sink,
                                     &end));
    diag = d_parse_diag_at(&sink.sink,
                           0u);
    D_TEST_REQUIRE(diag != NULL);
    D_TEST_EXPECT(end.status == D_AWK_BLOCK_LEXICAL);
    D_TEST_EXPECT(strcmp(end.message,
                         "unexpected byte") == 0);
    D_TEST_EXPECT(strcmp(d_parse_diag_message(&sink.sink,
                                              diag),
                         "unexpected byte '@'") == 0);

    return true;
}

/*
d_tests_dawk_scan_span
  The sink's span: the end's position, plus where the text starts.
  Tests the following:
  - the base's source and offset, its column added on the text's first line
    and not after it, its line added
  - a base with no line gives a span with none
  - no base is the start of source 0
*/
bool
d_tests_dawk_scan_span(void)
{
    struct dj_parse_span              at   = { 3u, 100u, 0u, 5u, 9u };
    struct dj_tests_dawk_scan_sink    sink = {0};
    struct dj_awk_block_end           end  = {0};
    const struct dj_parse_diagnostic* diag = NULL;

    d_tests_dawk_scan_sink_init(&sink);
    D_TEST_EXPECT(!d_awk_scan_block("print 1",
                                    7u,
                                    &at,
                                    &sink.sink,
                                    &end));
    diag = d_parse_diag_at(&sink.sink,
                           0u);
    D_TEST_REQUIRE(diag != NULL);
    D_TEST_EXPECT( (diag->span.source == 3u) &&
                   (diag->span.offset == 107u) &&
                   (diag->span.line == 5u) &&
                   (diag->span.column == 16u) );
    D_TEST_EXPECT( (end.offset == 7u) &&
                   (end.line == 1u) &&
                   (end.column == 8u) );

    d_tests_dawk_scan_sink_init(&sink);
    D_TEST_EXPECT(!d_awk_scan_block("x\n\"ab\n",
                                    6u,
                                    &at,
                                    &sink.sink,
                                    &end));
    diag = d_parse_diag_at(&sink.sink,
                           0u);
    D_TEST_REQUIRE(diag != NULL);
    D_TEST_EXPECT( (diag->span.offset == 105u) &&
                   (diag->span.line == 6u) &&
                   (diag->span.column == 4u) );

    at.line = 0u;
    d_tests_dawk_scan_sink_init(&sink);
    D_TEST_EXPECT(!d_awk_scan_block("print 1",
                                    7u,
                                    &at,
                                    &sink.sink,
                                    &end));
    diag = d_parse_diag_at(&sink.sink,
                           0u);
    D_TEST_REQUIRE(diag != NULL);
    D_TEST_EXPECT( (diag->span.offset == 107u) &&
                   (diag->span.line == 0u) &&
                   (diag->span.column == 0u) );

    d_tests_dawk_scan_sink_init(&sink);
    D_TEST_EXPECT(!d_awk_scan_block("x\ny",
                                    3u,
                                    NULL,
                                    &sink.sink,
                                    &end));
    diag = d_parse_diag_at(&sink.sink,
                           0u);
    D_TEST_REQUIRE(diag != NULL);
    D_TEST_EXPECT( (diag->span.source == 0u) &&
                   (diag->span.offset == 3u) &&
                   (diag->span.line == 2u) &&
                   (diag->span.column == 2u) );

    return true;
}

/*
d_tests_dawk_scan_parser
  The position is the one dawk's own parser reports.
  Tests the following:
  - for each lexical error, d_awk_parse over "{" and the same text reports
    the scanner's line, and its column one further on the first line
*/
bool
d_tests_dawk_scan_parser(void)
{
    static const char* const texts[]     =
    {
        "print \"abc\n\" }",
        "x = 1\n  print \"a\nb\" }",
        "/ab\n/ }",
        "a & b }",
        "\n\nx @ }"
    };
    char                     program[64] = {0};
    char                     want[32]    = {0};
    size_t                   at          = 0u;
    bool                     same        = true;

    // each broken text: the scanner and the parser must agree
    for (at = 0u; at < (sizeof(texts) / sizeof(texts[0])); ++at)
    {
        struct dj_awk_block_end end    = {0};
        struct dj_awk_program*  parsed = NULL;
        const size_t            length = strlen(texts[at]);
        const char*             error  = NULL;

        program[0] = '{';
        memcpy(&program[1],
               texts[at],
               length + 1u);

        (void)d_awk_scan_block(texts[at],
                               length,
                               NULL,
                               NULL,
                               &end);
        parsed = d_awk_parse(program,
                             length + 1u,
                             "test");
        error  = d_awk_parse_error();
        (void)snprintf(want,
                       sizeof(want),
                       "test:%zu:%zu:",
                       end.line,
                       end.column + ((end.line == 1u) ? 1u : 0u));

        same = ( (same)                                     &&
                 (end.status == D_AWK_BLOCK_LEXICAL)        &&
                 (parsed == NULL)                           &&
                 (error != NULL)                            &&
                 (strncmp(error,
                          want,
                          strlen(want)) == 0) );

        d_awk_program_free(parsed);
    }

    D_TEST_EXPECT(same);

    return true;
}

/*
d_tests_dawk_scan_refused
  What d_awk_scan_block refuses, and what it takes without.
  Tests the following:
  - no text with a length: false, the end and the sink untouched
  - no sink, and no end, each scan as with one
*/
bool
d_tests_dawk_scan_refused(void)
{
    struct dj_tests_dawk_scan_sink sink = {0};
    struct dj_awk_block_end        end  = {0};

    d_tests_dawk_scan_sink_init(&sink);
    end.status = D_AWK_BLOCK_NO_MEMORY;
    D_TEST_EXPECT(!d_awk_scan_block(NULL,
                                    1u,
                                    NULL,
                                    &sink.sink,
                                    &end));
    D_TEST_EXPECT( (end.status == D_AWK_BLOCK_NO_MEMORY) &&
                   (sink.sink.count == 0u) );

    D_TEST_EXPECT(d_awk_scan_block("}",
                                   1u,
                                   NULL,
                                   NULL,
                                   NULL));
    D_TEST_EXPECT(!d_awk_scan_block("x",
                                    1u,
                                    NULL,
                                    NULL,
                                    &end));
    D_TEST_EXPECT(end.status == D_AWK_BLOCK_UNCLOSED);
    D_TEST_EXPECT(!d_awk_scan_block(NULL,
                                    0u,
                                    NULL,
                                    &sink.sink,
                                    NULL));
    D_TEST_EXPECT(sink.sink.count == 1u);

    return true;
}
