/*******************************************************************************
* djinterp [parse.json]                                      json_tests_errors.c
*
* The JSON reader's suite, block "errors": every error the reader reports,
* at its line and column, with the words its row gives.
*
*
* path:      /tests/djinterp/modules/parse/c/json/json_tests_errors.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


/**
 * @brief Whether a text is refused with one fatal diagnostic of a code, at a
 *        line and column.
 *
 * @param[in,out] _run     the run to read with.
 * @param[in]     _text    the text, terminated.
 * @param[in]     _code    the code the diagnostic must have.
 * @param[in]     _line    the line it must stand at.
 * @param[in]     _column  the column.
 * @return true when the text is refused so, false otherwise.
 */
static bool
d_tests_json_refused_at(
    struct dj_tests_json_run* _run,
    const char*               _text,
    uint16_t                  _code,
    uint32_t                  _line,
    uint32_t                  _column
)
{
    return ( (!d_tests_json_read(_run,
                                 _text,
                                 0u))  &&
             (_run->sink.count == 1u)  &&
             (d_tests_json_diag_is(_run,
                                   0u,
                                   _code,
                                   (int)D_PARSE_SEVERITY_FATAL,
                                   _line,
                                   _column)) );
}

/*
d_tests_json_errors_structure
  The text's structure.
  Tests the following:
  - a text of space alone holds no value, reported where it ends
  - a text that ends inside a value says which
  - a character out of place says what must stand there
  - a second value after the first is refused
  - after a byte-order mark, the first column is still 1
*/
bool
d_tests_json_errors_structure(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "",
                                             D_PARSE_JSON_DIAG_EMPTY,
                                             1u,
                                             1u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text holds no value")) );
    D_TEST_REQUIRE( d_tests_json_refused_at(&run,
                                            "  \n ",
                                            D_PARSE_JSON_DIAG_EMPTY,
                                            2u,
                                            2u) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "[1,",
                                             D_PARSE_JSON_DIAG_TRUNCATED,
                                             1u,
                                             4u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text ends inside an "
                                             "array")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "{\"a\":",
                                             D_PARSE_JSON_DIAG_TRUNCATED,
                                             1u,
                                             6u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text ends inside an "
                                             "object")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "\"abc",
                                             D_PARSE_JSON_DIAG_TRUNCATED,
                                             1u,
                                             1u))     &&
                    (run.items[0].span.length == 4u)  &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text ends inside a "
                                             "string")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "[1 2]",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             4u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "'2' stands where ',' or ']' "
                                             "must")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "{\"a\" 1}",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             6u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "'1' stands where ':' must")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "{1:2}",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             2u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "'1' stands where a name or '}' "
                                             "must")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "\xEF\xBB\xBF]",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             1u)) &&
                    (run.items[0].span.offset == 3u) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "1\n 2",
                                             D_PARSE_JSON_DIAG_TRAILING,
                                             2u,
                                             2u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "more text follows the value, and "
                                             "a JSON text is one value")) );

    return true;
}

/*
d_tests_json_errors_slips
  The common slips, each with its word.
  Tests the following:
  - a comma before a closing bracket or brace
  - a comment, a single quote, and space JSON does not have
  - a word that is not true, false or null, read whole
*/
bool
d_tests_json_errors_slips(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "[1,]",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             4u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "']' stands where a value must: "
                                             "JSON allows no comma before a "
                                             "closing bracket")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "{\"a\":1,}",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             8u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "'}' stands where a name must: "
                                             "JSON allows no comma before a "
                                             "closing brace")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "// c\n1",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             1u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "'/' stands where a value must: "
                                             "JSON has no comments")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "['a']",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             2u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a single quote stands where a "
                                             "value must: JSON quotes a string "
                                             "with '\"'")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "\xC2\xA0" "1",
                                             D_PARSE_JSON_DIAG_UNEXPECTED,
                                             1u,
                                             1u))     &&
                    (run.items[0].span.length == 2u)  &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "U+00A0 stands where a value "
                                             "must: JSON's space is space, "
                                             "tab, line feed and carriage "
                                             "return")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "[True]",
                                             D_PARSE_JSON_DIAG_LITERAL,
                                             1u,
                                             2u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "'True' is no JSON value: the "
                                             "words are true, false and "
                                             "null")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "[true1]",
                                             D_PARSE_JSON_DIAG_LITERAL,
                                             1u,
                                             2u)) &&
                    (run.items[0].span.length == 5u) );
    D_TEST_REQUIRE( d_tests_json_refused_at(&run,
                                            "nulls",
                                            D_PARSE_JSON_DIAG_LITERAL,
                                            1u,
                                            1u) );

    return true;
}

/*
d_tests_json_errors_strings
  What a string may not hold.
  Tests the following:
  - an escape JSON does not have, and a `\u` without four hexadecimal
    digits, each shown as written
  - a control character, by its code point
  - bytes that are not UTF-8, in a string and out of one: a stray
    continuation byte, an overlong form, an encoded surrogate
*/
bool
d_tests_json_errors_strings(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "\"a\\x\"",
                                             D_PARSE_JSON_DIAG_ESCAPE,
                                             1u,
                                             3u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "\\x is no escape JSON has")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "\"\\u12G4\"",
                                             D_PARSE_JSON_DIAG_ESCAPE,
                                             1u,
                                             2u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "\\u12G is no escape JSON has")) );
    D_TEST_REQUIRE( d_tests_json_refused_at(&run,
                                            "\"\\u12",
                                            D_PARSE_JSON_DIAG_TRUNCATED,
                                            1u,
                                            1u) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "\"a\tb\"",
                                             D_PARSE_JSON_DIAG_CONTROL,
                                             1u,
                                             3u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a string holds the control "
                                             "character U+0009 unescaped")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "\"a\x80\"",
                                             D_PARSE_JSON_DIAG_UTF8,
                                             1u,
                                             3u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the bytes here are not UTF-8")) );
    D_TEST_REQUIRE( d_tests_json_refused_at(&run,
                                            "\"\xC0\xAF\"",
                                            D_PARSE_JSON_DIAG_UTF8,
                                            1u,
                                            2u) );
    D_TEST_REQUIRE( d_tests_json_refused_at(&run,
                                            "\"\xED\xA0\x80\"",
                                            D_PARSE_JSON_DIAG_UTF8,
                                            1u,
                                            2u) );
    D_TEST_REQUIRE( d_tests_json_refused_at(&run,
                                            "[\xFF]",
                                            D_PARSE_JSON_DIAG_UTF8,
                                            1u,
                                            2u) );

    return true;
}

/**
 * @brief The last event of a text read with nothing kept but its diagnostics.
 *
 * @param[in,out] _run   the run to read with.
 * @param[in]     _text  the text, terminated.
 * @return the last event's kind.
 */
static int
d_tests_json_outcome(
    struct dj_tests_json_run* _run,
    const char*               _text
)
{
    int kind = 0;

    d_tests_json_open(_run,
                      _text,
                      strlen(_text),
                      0u,
                      false);

    // read to the end or to the first error
    do
    {
        kind = d_parse_json_next(&_run->reader,
                                 NULL);
    }
    while ( (kind != (int)D_PARSE_JSON_EVENT_END) &&
            (kind != (int)D_PARSE_JSON_EVENT_ERROR) );

    return kind;
}

/*
d_tests_json_errors_depth
  The nesting limit.
  Tests the following:
  - the knob's depth is read, and one more is refused at its bracket
  - a reader's lower limit holds, and is named in the message
  - a limit of 0, or above the knob, is the knob's
*/
bool
d_tests_json_errors_depth(void)
{
    struct dj_tests_json_run run = {0};
    static char              text[2u * D_CFG_PARSE_JSON_DEPTH_MAX + 4u];
    const uint32_t           deepest = (uint32_t)D_CFG_PARSE_JSON_DEPTH_MAX;

    // the deepest nesting the limit allows
    for (uint32_t i = 0u; i < deepest; ++i)
    {
        text[i]           = '[';
        text[deepest + i] = ']';
    }

    text[2u * deepest] = '\0';
    D_TEST_REQUIRE( (d_tests_json_outcome(&run,
                                          text) ==
                     (int)D_PARSE_JSON_EVENT_END) &&
                    (run.sink.count == 0u) );

    // one deeper: the last bracket's open is refused
    memmove(text + 1u,
            text,
            2u * deepest);
    text[0]                 = '[';
    text[2u * deepest + 1u] = ']';
    text[2u * deepest + 2u] = '\0';
    D_TEST_REQUIRE( (d_tests_json_outcome(&run,
                                          text) ==
                     (int)D_PARSE_JSON_EVENT_ERROR)  &&
                    (run.sink.count == 1u)           &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_TOO_DEEP,
                                          (int)D_PARSE_SEVERITY_FATAL,
                                          1u,
                                          deepest + 1u)) );

    d_tests_json_open(&run,
                      "[[[[1]]]]",
                      9u,
                      0u,
                      true);
    d_parse_json_reader_depth(&run.reader,
                              3u);
    (void)d_tests_json_read_all(&run);
    D_TEST_REQUIRE( (d_tests_json_last(&run) ==
                     (int)D_PARSE_JSON_EVENT_ERROR)  &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_TOO_DEEP,
                                          (int)D_PARSE_SEVERITY_FATAL,
                                          1u,
                                          4u))       &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text nests deeper than 3")) );

    d_parse_json_reader_depth(&run.reader,
                              0u);
    D_TEST_REQUIRE( run.reader.depth_max == deepest );
    d_parse_json_reader_depth(&run.reader,
                              deepest + 1u);
    D_TEST_REQUIRE( run.reader.depth_max == deepest );

    return true;
}

/**
 * @brief Whether a text is refused, and its one diagnostic flagged incomplete.
 *
 * @param[in,out] _run   the run to read with.
 * @param[in]     _text  the text, terminated.
 * @return true when it is, false otherwise.
 */
static bool
d_tests_json_incomplete(
    struct dj_tests_json_run* _run,
    const char*               _text
)
{
    return ( (d_tests_json_outcome(_run,
                                   _text) ==
              (int)D_PARSE_JSON_EVENT_ERROR)  &&
             (_run->sink.count == 1u)         &&
             ((_run->items[0].flags & D_PARSE_DIAG_FLAG_INCOMPLETE) != 0u) );
}

/*
d_tests_json_errors_incomplete
  Errors the text's end alone causes.
  Tests the following:
  - no value, and a container, a name, a string, an escape, a number, a
    word and a character's bytes cut short, are each flagged incomplete
  - a word and a character's bytes cut short say what the text ends inside
  - every proper prefix of a text holding each of those is refused so, and
    a number's prefix that is a number is read
  - an error more text cannot mend is not flagged: a stray, a bad word, a
    word too long, bytes out of their range, a lead byte UTF-8 lacks
*/
bool
d_tests_json_errors_incomplete(void)
{
    static const char* const cut[] =
    {
        "", " \n", "[", "{\"a\"", "{\"a\":", "[1,", "\"ab", "\"\\",
        "\"\\u00", "-", "1.", "1e+", "t", "fals", "[nu", "\"\xC3",
        "\"\xE2\x82", "\"\xF0\x9F\x98"
    };
    static const char* const whole[] =
    {
        "[1,]", "[tru]", "nulls", "\"\xC3(", "\"\xE0\x9F", "\"\xF5",
        "[1 2]"
    };
    static const char        sample[] =
        "{\"a\":[1,-2.5e+3,true,false,null],"
        "\"b\":\"\\u00e9\xC3\xA9\xF0\x9F\x98\x80\\n\",\"c\":{}}";
    static const char        number[] = "-12.5e+3";
    struct dj_tests_json_run run      = {0};
    char                     text[sizeof(sample)];
    size_t                   i        = 0u;

    // each text cut short
    for (i = 0u; i < sizeof(cut) / sizeof(cut[0]); ++i)
    {
        D_TEST_REQUIRE( d_tests_json_incomplete(&run,
                                                cut[i]) );
    }

    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "nul",
                                             D_PARSE_JSON_DIAG_TRUNCATED,
                                             1u,
                                             1u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text ends inside the word "
                                             "null")) );
    D_TEST_REQUIRE( (d_tests_json_refused_at(&run,
                                             "[\"a\xE2\x82",
                                             D_PARSE_JSON_DIAG_TRUNCATED,
                                             1u,
                                             2u))     &&
                    (run.items[0].span.length == 4u)  &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text ends inside a "
                                             "string")) );

    // every proper prefix of the sample
    for (i = 0u; i + 1u < sizeof(sample); ++i)
    {
        memcpy(text,
               sample,
               i);
        text[i] = '\0';
        D_TEST_REQUIRE( d_tests_json_incomplete(&run,
                                                text) );
    }

    D_TEST_REQUIRE( d_tests_json_outcome(&run,
                                         sample) ==
                    (int)D_PARSE_JSON_EVENT_END );

    // every prefix of the number: cut short, or a number already whole
    for (i = 0u; i < sizeof(number); ++i)
    {
        memcpy(text,
               number,
               i);
        text[i] = '\0';
        D_TEST_REQUIRE( (d_tests_json_incomplete(&run,
                                                 text)) ||
                        ( (d_tests_json_outcome(&run,
                                                text) ==
                           (int)D_PARSE_JSON_EVENT_END) &&
                          (strchr(".e+",
                                  text[i - 1u]) == NULL) ) );
    }

    // each whole text, refused once and not as cut short
    for (i = 0u; i < sizeof(whole) / sizeof(whole[0]); ++i)
    {
        D_TEST_REQUIRE( (d_tests_json_outcome(&run,
                                              whole[i]) ==
                         (int)D_PARSE_JSON_EVENT_ERROR)  &&
                        (run.sink.count == 1u)           &&
                        ((run.items[0].flags &
                          D_PARSE_DIAG_FLAG_INCOMPLETE) == 0u) );
    }

    return true;
}
