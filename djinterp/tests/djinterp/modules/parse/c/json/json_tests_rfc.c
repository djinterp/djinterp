/*******************************************************************************
* djinterp [parse.json]                                         json_tests_rfc.c
*
* The JSON reader's suite, block "rfc": RFC 8259's grammar, case by case:
* texts it accepts, read to END with nothing reported, and texts it refuses,
* each refused with the code its fault has.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/json/json_tests_rfc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


// dj_tests_json_rfc_case
//   struct: a text, its size where it holds a NUL (0 for its length), and
// the code it is refused with.
struct dj_tests_json_rfc_case
{
    const char* text;
    size_t      size;
    uint16_t    code;
};

/*
d_tests_json_rfc_accepted
  Texts RFC 8259 accepts.
  Tests the following:
  - empty containers, nested ones, and an empty name
  - every number form, an escaped NUL, a pair, U+10FFFF and U+2028
  - a scalar alone as the text, with space around it
  - a byte-order mark at the start, which the reader passes over, as RFC
    8259 allows
*/
bool
d_tests_json_rfc_accepted(void)
{
    static const char* const texts[] =
    {
        "[]", "{}", "[[]]", "[{}]", "{\"\":0}", "[\"\"]",
        "[-0]", "[0e0]", "[0E+1]", "[1e-1]", "[1.0e+2]", "123e65", "[1E22]",
        "[\"\\u0000\"]", "[\"\\uD834\\uDD1E\"]", "\"\\/\"",
        "[\"\x7F\"]", "[\"\xF4\x8F\xBF\xBF\"]", "[\"\xE2\x80\xA8\"]",
        "{\"a\":[1,{\"b\":null}]}", "[1,[2,[3]]]", "[\"a\\nb\"]",
        " [1] ", "1", "-1", "\t[\r\n1\n]\r", "true", "\"\"",
        "{\"a\":{},\"b\":[],\"c\":\"\",\"d\":0}",
        "\xEF\xBB\xBF[]"
    };
    struct dj_tests_json_run run = {0};

    // each text RFC 8259 accepts
    for (size_t i = 0u; i < (sizeof(texts) / sizeof(texts[0])); ++i)
    {
        D_TEST_REQUIRE( (d_tests_json_read(&run,
                                           texts[i],
                                           0u)) &&
                        (run.sink.count == 0u) );
    }

    return true;
}

/*
d_tests_json_rfc_refused
  Texts RFC 8259 refuses.
  Tests the following:
  - structure: brackets unclosed, unopened, commas and colons missing or
    extra, a name that is no string, two values
  - numbers, words, escapes, control characters and bytes the grammar has
    no place for
  - a NUL outside a string
*/
bool
d_tests_json_rfc_refused(void)
{
    static const struct dj_tests_json_rfc_case cases[] =
    {
        { "[",             0u, D_PARSE_JSON_DIAG_TRUNCATED },
        { "]",             0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "[1,]",          0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "[,1]",          0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "{,}",           0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "{\"a\"}",       0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "{\"a\":}",      0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "{\"a\" \"b\"}", 0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "{\"a\":1 \"b\":2}", 0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "{a:1}",         0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "[1:2]",         0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "[\"a\"\"b\"]",  0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "[1}",           0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "{\"a\":1]",     0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "[01]",          0u, D_PARSE_JSON_DIAG_NUMBER },
        { "[1.]",          0u, D_PARSE_JSON_DIAG_NUMBER },
        { "[.1]",          0u, D_PARSE_JSON_DIAG_NUMBER },
        { "[+1]",          0u, D_PARSE_JSON_DIAG_NUMBER },
        { "[1e]",          0u, D_PARSE_JSON_DIAG_NUMBER },
        { "[-]",           0u, D_PARSE_JSON_DIAG_NUMBER },
        { "[NaN]",         0u, D_PARSE_JSON_DIAG_LITERAL },
        { "[Infinity]",    0u, D_PARSE_JSON_DIAG_LITERAL },
        { "[-Infinity]",   0u, D_PARSE_JSON_DIAG_NUMBER },
        { "[tru]",         0u, D_PARSE_JSON_DIAG_LITERAL },
        { "[\"\\a\"]",     0u, D_PARSE_JSON_DIAG_ESCAPE },
        { "[\"\\x41\"]",   0u, D_PARSE_JSON_DIAG_ESCAPE },
        { "[\"\\u00G0\"]", 0u, D_PARSE_JSON_DIAG_ESCAPE },
        { "[\"\\U0041\"]", 0u, D_PARSE_JSON_DIAG_ESCAPE },
        { "[\"\t\"]",      0u, D_PARSE_JSON_DIAG_CONTROL },
        { "[\"\x01\"]",    0u, D_PARSE_JSON_DIAG_CONTROL },
        { "[\"\n\"]",      0u, D_PARSE_JSON_DIAG_CONTROL },
        { "[\"\xFF\"]",    0u, D_PARSE_JSON_DIAG_UTF8 },
        { "[\"\xF4\x90\x80\x80\"]", 0u, D_PARSE_JSON_DIAG_UTF8 },
        { "[1] [2]",       0u, D_PARSE_JSON_DIAG_TRAILING },
        { "{} x",          0u, D_PARSE_JSON_DIAG_TRAILING },
        { "",              0u, D_PARSE_JSON_DIAG_EMPTY },
        { " \r\n",         0u, D_PARSE_JSON_DIAG_EMPTY },
        { "[\"a\"",        0u, D_PARSE_JSON_DIAG_TRUNCATED },
        { "{\"a\":1",      0u, D_PARSE_JSON_DIAG_TRUNCATED },
        { "\"a",           0u, D_PARSE_JSON_DIAG_TRUNCATED },
        { "'a'",           0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "/* c */ 1",     0u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "[\x00]",        3u, D_PARSE_JSON_DIAG_UNEXPECTED },
        { "\x0C" "1",      0u, D_PARSE_JSON_DIAG_UNEXPECTED }
    };
    struct dj_tests_json_run run = {0};

    // each case, at its own size or its text's length
    for (size_t i = 0u; i < (sizeof(cases) / sizeof(cases[0])); ++i)
    {
        const size_t size = (cases[i].size != 0u) ? cases[i].size
                                                  : strlen(cases[i].text);

        d_tests_json_open(&run,
                          cases[i].text,
                          size,
                          0u,
                          true);
        (void)d_tests_json_read_all(&run);

        D_TEST_REQUIRE( (d_tests_json_last(&run) ==
                         (int)D_PARSE_JSON_EVENT_ERROR)  &&
                        (run.sink.count == 1u)           &&
                        (run.items[0].code == cases[i].code) );
    }

    return true;
}
