/*******************************************************************************
* djinterp [parse.json]                                      json_tests_events.c
*
* The JSON reader's suite, block "events": the events a text is read as,
* their depths and their spans, and what comes after the end.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/json/json_tests_events.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


/*
d_tests_json_events_scalars
  Each scalar as a text of its own.
  Tests the following:
  - true, false and null are one event each, then END
  - a string's event holds its text, a number's its spelling
  - space around a value is no event
*/
bool
d_tests_json_events_scalars(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "true",
                                       0u))  &&
                    (run.count == 2u)        &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_TRUE,
                                           0u,
                                           NULL)) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       " false ",
                                       0u)) &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_FALSE,
                                           0u,
                                           NULL)) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "\r\n\tnull\n",
                                       0u)) &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_NULL,
                                           0u,
                                           NULL)) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "\"abc\"",
                                       0u))         &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_STRING,
                                           0u,
                                           "abc"))  &&
                    (run.events[0].flags == 0u) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "-12.5e3",
                                       0u))             &&
                    (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_NUMBER,
                                           0u,
                                           "-12.5e3"))  &&
                    (d_tests_json_last(&run) ==
                     (int)D_PARSE_JSON_EVENT_END)       &&
                    (run.sink.count == 0u) );

    return true;
}

/*
d_tests_json_events_containers
  Objects and arrays, nested and empty.
  Tests the following:
  - a member is its name, then its value's events
  - a container's begin and end stand at its own depth, its contents one
    deeper
  - empty containers are their begin and end alone
*/
bool
d_tests_json_events_containers(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "{\"a\": [1, {}, []], \"b\": {\"c\": "
                                       "null}}",
                                       0u)) &&
                    (run.count == 16u) );
    D_TEST_REQUIRE( (d_tests_json_event_is(&run,
                                           0u,
                                           D_PARSE_JSON_EVENT_OBJECT_BEGIN,
                                           0u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           1u,
                                           D_PARSE_JSON_EVENT_NAME,
                                           1u,
                                           "a"))   &&
                    (d_tests_json_event_is(&run,
                                           2u,
                                           D_PARSE_JSON_EVENT_ARRAY_BEGIN,
                                           1u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           3u,
                                           D_PARSE_JSON_EVENT_NUMBER,
                                           2u,
                                           "1"))   &&
                    (d_tests_json_event_is(&run,
                                           4u,
                                           D_PARSE_JSON_EVENT_OBJECT_BEGIN,
                                           2u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           5u,
                                           D_PARSE_JSON_EVENT_OBJECT_END,
                                           2u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           6u,
                                           D_PARSE_JSON_EVENT_ARRAY_BEGIN,
                                           2u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           7u,
                                           D_PARSE_JSON_EVENT_ARRAY_END,
                                           2u,
                                           NULL)) );
    D_TEST_REQUIRE( (d_tests_json_event_is(&run,
                                           8u,
                                           D_PARSE_JSON_EVENT_ARRAY_END,
                                           1u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           9u,
                                           D_PARSE_JSON_EVENT_NAME,
                                           1u,
                                           "b"))   &&
                    (d_tests_json_event_is(&run,
                                           10u,
                                           D_PARSE_JSON_EVENT_OBJECT_BEGIN,
                                           1u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           11u,
                                           D_PARSE_JSON_EVENT_NAME,
                                           2u,
                                           "c"))   &&
                    (d_tests_json_event_is(&run,
                                           12u,
                                           D_PARSE_JSON_EVENT_NULL,
                                           2u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           13u,
                                           D_PARSE_JSON_EVENT_OBJECT_END,
                                           1u,
                                           NULL))  &&
                    (d_tests_json_event_is(&run,
                                           14u,
                                           D_PARSE_JSON_EVENT_OBJECT_END,
                                           0u,
                                           NULL)) );
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "[ ]",
                                       0u)) &&
                    (run.count == 3u) );

    return true;
}

/*
d_tests_json_events_spans
  Every event's span.
  Tests the following:
  - offsets and lengths are bytes; a string's span holds its quotes
  - lines begin after LF, CR, and CR LF, each once
  - a container's begin and end span their brackets
  - END is a point at the text's end
*/
bool
d_tests_json_events_spans(void)
{
    struct dj_tests_json_run run = {0};

    // {"k":\n  [true,\r\n   -1]\r}
    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "{\"k\":\n  [true,\r\n   -1]\r}",
                                       0u)) &&
                    (run.count == 8u) );
    D_TEST_REQUIRE( (d_tests_json_span_is(&run.events[0].span,
                                          0u,
                                          1u,
                                          1u,
                                          1u))  &&
                    (d_tests_json_span_is(&run.events[1].span,
                                          1u,
                                          3u,
                                          1u,
                                          2u))  &&
                    (d_tests_json_span_is(&run.events[2].span,
                                          8u,
                                          1u,
                                          2u,
                                          3u))  &&
                    (d_tests_json_span_is(&run.events[3].span,
                                          9u,
                                          4u,
                                          2u,
                                          4u))  &&
                    (d_tests_json_span_is(&run.events[4].span,
                                          19u,
                                          2u,
                                          3u,
                                          4u))  &&
                    (d_tests_json_span_is(&run.events[5].span,
                                          21u,
                                          1u,
                                          3u,
                                          6u))  &&
                    (d_tests_json_span_is(&run.events[6].span,
                                          23u,
                                          1u,
                                          4u,
                                          1u))  &&
                    (d_tests_json_span_is(&run.events[7].span,
                                          24u,
                                          0u,
                                          4u,
                                          2u)) );

    return true;
}

/*
d_tests_json_events_after_end
  What comes after END or ERROR.
  Tests the following:
  - END is given again at every call after it
  - ERROR is given again, and nothing is reported again
  - a NULL event reads past one
*/
bool
d_tests_json_events_after_end(void)
{
    struct dj_tests_json_run   run   = {0};
    struct dj_parse_json_event event = {0};

    D_TEST_REQUIRE( (d_tests_json_read(&run,
                                       "[1]",
                                       0u))        &&
                    (d_parse_json_next(&run.reader,
                                       &event) ==
                     (int)D_PARSE_JSON_EVENT_END)  &&
                    (d_parse_json_next(&run.reader,
                                       NULL) ==
                     (int)D_PARSE_JSON_EVENT_END) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "[1,",
                                        0u))                           &&
                    (run.sink.count == 1u)                             &&
                    (d_parse_json_next(&run.reader,
                                       &event) ==
                     (int)D_PARSE_JSON_EVENT_ERROR)                    &&
                    (event.kind == (uint8_t)D_PARSE_JSON_EVENT_ERROR)  &&
                    (run.sink.count == 1u)                             &&
                    (run.reader.errors == 1u) );

    // the events, read past one by one with no record
    d_tests_json_open(&run,
                      "{\"a\":1}",
                      7u,
                      0u,
                      false);
    D_TEST_REQUIRE( (d_parse_json_next(&run.reader,
                                       NULL) ==
                     (int)D_PARSE_JSON_EVENT_OBJECT_BEGIN)  &&
                    (d_parse_json_next(&run.reader,
                                       NULL) ==
                     (int)D_PARSE_JSON_EVENT_NAME)          &&
                    (d_parse_json_next(&run.reader,
                                       NULL) ==
                     (int)D_PARSE_JSON_EVENT_NUMBER)        &&
                    (d_parse_json_next(&run.reader,
                                       NULL) ==
                     (int)D_PARSE_JSON_EVENT_OBJECT_END)    &&
                    (d_parse_json_next(&run.reader,
                                       NULL) ==
                     (int)D_PARSE_JSON_EVENT_END) );

    return true;
}
