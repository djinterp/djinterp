/*******************************************************************************
* djinterp [parse.json]                                     json_tests_strings.c
*
* The JSON reader's suite, block "strings": every escape, decoded in the
* scratch or left to the caller; UTF-8 as it stands; and surrogates, paired
* and alone.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/json/json_tests_strings.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


/*
d_tests_json_strings_escapes
  Every escape RFC 8259 has.
  Tests the following:
  - the two-character escapes, and `\u` below, at and above U+0800
  - the event is flagged escaped, its size the decoded size
  - a name is decoded as a string is
*/
bool
d_tests_json_strings_escapes(void)
{
    struct dj_tests_json_run run = {0};
    static const char        decoded[] =
        "\" \\ / \b \f \n \r \t A \xC3\xA9 \xE2\x82\xAC";

    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "\"\\\" \\\\ \\/ \\b \\f \\n \\r \\t "
                                       "\\u0041 \\u00e9 \\u20AC\"",
                                       0u))               &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_STRING,
                                           0u,
                                           decoded))      &&
                    (run.events[0].flags ==
                     (uint8_t)D_PARSE_JSON_FLAG_ESCAPED)  &&
                    (run.sink.count == 0u) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "{\"a\\tb\\u0000c\": 1}",
                                       0u))                                   &&
                    (run.events[1].kind == (uint8_t)D_PARSE_JSON_EVENT_NAME)  &&
                    (run.events[1].size == 5u)                                &&
                    (memcmp(run.events[1].text,
                            "a\tb\0c",
                            5u) == 0) );

    return true;
}

/*
d_tests_json_strings_scratch
  Where an escaped string's text is.
  Tests the following:
  - with no escape, the text is the source's own bytes, scratch or none
  - with no scratch, or one too small, an escaped string has no text but
    its decoded size, and d_parse_json_event_decode writes it
  - decoding refuses a buffer smaller than the size, and other events
*/
bool
d_tests_json_strings_scratch(void)
{
    struct dj_tests_json_run run = {0};
    char                     tight[4] = {0};
    char                     out[16] = {0};
    static const char        text[] = "[\"plain\", \"a\\u00e9b\\n\"]";

    d_tests_json_open(&run,
                      text,
                      sizeof(text) - 1u,
                      0u,
                      false);
    (void)d_tests_json_read_all(&run);

    D_TEST_REQUIRE( (run.count == 5u)                         &&
                    (run.events[1].text == text + 2)          &&
                    (run.events[2].text == NULL)              &&
                    (run.events[2].size == 5u)                &&
                    (d_parse_json_event_decode(&run.reader,
                                               &run.events[2],
                                               out,
                                               sizeof(out)))  &&
                    (memcmp(out,
                            "a\xC3\xA9" "b\n",
                            5u) == 0) );
    D_TEST_REQUIRE( (!d_parse_json_event_decode(&run.reader,
                                                &run.events[2],
                                                out,
                                                4u)) &&
                    (!d_parse_json_event_decode(&run.reader,
                                                &run.events[0],
                                                out,
                                                sizeof(out))) );

    // a scratch of four bytes holds no five
    d_tests_json_open(&run,
                      text,
                      sizeof(text) - 1u,
                      0u,
                      false);
    d_parse_json_reader_scratch(&run.reader,
                                tight,
                                sizeof(tight));
    (void)d_tests_json_read_all(&run);

    D_TEST_REQUIRE( (run.events[2].text == NULL)  &&
                    (run.events[2].size == 5u)    &&
                    (d_tests_json_last(&run) ==
                     (int)D_PARSE_JSON_EVENT_END) );

    // the decoder alone gives the size whatever the room
    D_TEST_REQUIRE( (d_parse_json_string_decode("x\\u20ac",
                                                7u,
                                                NULL,
                                                0u) ==
                     4u) );

    return true;
}

/*
d_tests_json_strings_utf8
  UTF-8 in a string.
  Tests the following:
  - two-, three- and four-byte sequences are kept as they stand
  - a column counts code points, an offset bytes
  - U+2028 and U+007F need no escape
*/
bool
d_tests_json_strings_utf8(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "\"\xC3\xA9\xE2\x82\xAC"
                                       "\xF0\x9F\x98\x80\"",
                                       0u))                      &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_STRING,
                                           0u,
                                           "\xC3\xA9\xE2\x82\xAC"
                                           "\xF0\x9F\x98\x80"))  &&
                    (run.events[0].flags == 0u) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "[\"\xF0\x9F\x98\x80\",1]",
                                       0u))     &&
                    (d_tests_json_span_is(&run.events[1].span,
                                          1u,
                                          6u,
                                          1u,
                                          2u))  &&
                    (d_tests_json_span_is(&run.events[2].span,
                                          8u,
                                          1u,
                                          1u,
                                          6u)) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "\"\xE2\x80\xA8\x7F\"",
                                       0u)) &&
                    (run.events[0].size == 4u) );

    return true;
}

/*
d_tests_json_strings_surrogates
  Surrogates, paired and alone.
  Tests the following:
  - a pair is the one code point it encodes, in four bytes
  - half of a pair is a warning at its escape; U+FFFD stands for it and
    the string is flagged replaced; the text is still read to its end
  - under I-JSON it is an error of its own code, and still read past
*/
bool
d_tests_json_strings_surrogates(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "\"\\ud83d\\ude00\"",
                                       0u))                      &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_STRING,
                                           0u,
                                           "\xF0\x9F\x98\x80"))  &&
                    (run.sink.count == 0u) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "\"a\\ud83db\"",
                                       0u))                       &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_STRING,
                                           0u,
                                           "a\xEF\xBF\xBD" "b"))  &&
                    (run.events[0].flags ==
                     (uint8_t)(D_PARSE_JSON_FLAG_ESCAPED |
                               D_PARSE_JSON_FLAG_REPLACED))       &&
                    (run.sink.count == 1u)                        &&
                    (run.reader.warnings == 1u)                   &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_SURROGATE,
                                          (int)D_PARSE_SEVERITY_WARNING,
                                          1u,
                                          3u))                    &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "\\ud83d is half of a surrogate "
                                             "pair, the other half missing; "
                                             "U+FFFD stands in its place")) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "[\"\\udc00\", \"\\ud800\\u0041\"]",
                                       D_PARSE_JSON_OPT_IJSON))  &&
                    (run.sink.count == 2u)                       &&
                    (run.reader.errors == 2u)                    &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_SURROGATE_REFUSED,
                                          (int)D_PARSE_SEVERITY_ERROR,
                                          1u,
                                          3u))                   &&
                    (d_tests_json_diag_is(&run,
                                          1u,
                                          D_PARSE_JSON_DIAG_SURROGATE_REFUSED,
                                          (int)D_PARSE_SEVERITY_ERROR,
                                          1u,
                                          13u))                  &&
                    (d_tests_json_event_is(&run,
                                           2u,
                                           D_PARSE_JSON_EVENT_STRING,
                                           1u,
                                           "\xEF\xBF\xBD" "A")) );

    return true;
}
