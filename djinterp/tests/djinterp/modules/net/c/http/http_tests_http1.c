/*******************************************************************************
* djinterp [net]                                              http_tests_http1.c
*
* Tests of http1.h: HTTP/1.1 message heads.
*   Every refusal the header names has a case, each expecting its own error.
* Every case is also fed one byte at a time, and must reach the verdict and
* the length its whole parse does: the resumable scan's promise.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/http/http_tests_http1.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./http_tests.h"  // the suite
// std
#include <string.h>  // memcmp, memset, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/http/http1.h"  // the module
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


// dj_tests_http1_case
//   struct: a head's text, and the error its parse must give.
struct dj_tests_http1_case
{
    const char*       text;
    enum dj_http_error error;
};

// dj_internal_requests
//   constant: request heads, accepted and refused.
static const struct dj_tests_http1_case dj_internal_requests[] =
{
    { "GET / HTTP/1.1\r\nHost: a\r\n\r\n",                 D_HTTP_OK },
    { "\r\n\r\nGET / HTTP/1.1\r\nHost: a\r\n\r\n",         D_HTTP_OK },
    { "GET / HTTP/1.0\r\n\r\n",                            D_HTTP_OK },
    { "OPTIONS * HTTP/1.1\r\nHost: a\r\n\r\n",             D_HTTP_OK },
    { "CONNECT a.example:443 HTTP/1.1\r\nHost: a\r\n\r\n", D_HTTP_OK },
    { "GET http://a/x HTTP/1.1\r\nHost: a\r\n\r\n",        D_HTTP_OK },
    { "PROPFIND /x HTTP/1.1\r\nHost: a\r\n\r\n",           D_HTTP_OK },
    { "GET / HTTP/1.1\r\nHost:\r\n\r\n",                   D_HTTP_OK },
    { "GET / HTTP/1.1\r\n\r\n",                            D_HTTP_ERROR_HOST },
    { "GET / HTTP/1.1\r\nHost: a\r\nHOST: b\r\n\r\n",      D_HTTP_ERROR_HOST },
    { "GET / HTTP/1.1\r\nHost: u@a\r\n\r\n",               D_HTTP_ERROR_HOST },
    { "GET / HTTP/1.1\nHost: a\r\n\r\n",
      D_HTTP_ERROR_LINE_ENDING },
    { "GET / HTTP/1.1\r\nHost: a\rb\r\n\r\n",
      D_HTTP_ERROR_LINE_ENDING },
    { "GET /\r HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_LINE_ENDING },
    { "GET / HTTP/1.1\r\nHost: a\r\n X: y\r\n\r\n",
      D_HTTP_ERROR_OBS_FOLD },
    { "GET / HTTP/1.1\r\nHost : a\r\n\r\n",
      D_HTTP_ERROR_FIELD_NAME },
    { "GET / HTTP/1.1\r\nHost a\r\n\r\n",
      D_HTTP_ERROR_FIELD_NAME },
    { "GET / HTTP/1.1\r\nHost: a\x01\r\n\r\n",
      D_HTTP_ERROR_FIELD_VALUE },
    { "GET  / HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_START_LINE },
    { "GET / HTTP/1.1 \r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_START_LINE },
    { "GET /\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_START_LINE },
    { "G@T / HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_METHOD },
    { "GET / HTTP/2.0\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_VERSION },
    { "GET x HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_TARGET },
    { "GET /a#f HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_TARGET },
    { "GET * HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_TARGET },
    { "GET //a HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_TARGET },
    { "CONNECT /x HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_TARGET },
    { "CONNECT a.example HTTP/1.1\r\nHost: a\r\n\r\n",
      D_HTTP_ERROR_TARGET },
    { "GET / HTTP/1.1\r\nHost: a\r\n",
      D_HTTP_ERROR_INCOMPLETE },
    { "GET / HTT",
      D_HTTP_ERROR_INCOMPLETE }
};

// dj_internal_responses
//   constant: response heads, accepted and refused.
static const struct dj_tests_http1_case dj_internal_responses[] =
{
    { "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n", D_HTTP_OK },
    { "HTTP/1.1 204 \r\n\r\n",                        D_HTTP_OK },
    { "HTTP/1.1 204\r\n\r\n",                         D_HTTP_OK },
    { "HTTP/1.0 404 Not Found\r\n\r\n",               D_HTTP_OK },
    { "HTTP/1.1 200 Very\tOK\r\n\r\n",                D_HTTP_OK },
    { "\r\nHTTP/1.1 200 OK\r\n\r\n",                  D_HTTP_ERROR_START_LINE },
    { "HTTP/1.1 2000 OK\r\n\r\n",                     D_HTTP_ERROR_START_LINE },
    { "HTTP/1.1 200 OK\x01\r\n\r\n",                  D_HTTP_ERROR_START_LINE },
    { "HTTP/2 200 OK\r\n\r\n",                        D_HTTP_ERROR_START_LINE },
    { "HTTP/1.x 200 OK\r\n\r\n",                      D_HTTP_ERROR_VERSION },
    { "HTTP/1.1 600 X\r\n\r\n",                       D_HTTP_ERROR_STATUS },
    { "HTTP/1.1 200 OK\r\nX: y\r\n z\r\n\r\n",        D_HTTP_ERROR_OBS_FOLD },
    { "HTTP/1.1 200 OK\r\nX: y\n\r\n",
      D_HTTP_ERROR_LINE_ENDING },
    { "HTTP/1.1 200 OK\r\n",                          D_HTTP_ERROR_INCOMPLETE }
};

/**
 * @brief A view of a C string.
 *
 * @param[in] _text  the string.
 * @return the view.
 */
static
struct dj_pack_text
d_tests_http1_text(
    const char* _text
)
{
    const struct dj_pack_text view = { _text,
                                      strlen(_text) };

    return view;
}

/**
 * @brief Parses a request head whole, into a fresh parser and eight fields.
 *
 * @param[in]  _text      the head.
 * @param[out] _out       receives the request.
 * @param[out] _items     receive the fields; eight.
 * @param[out] _consumed  receives how many bytes the head took.
 * @return the parse's result.
 */
static
enum dj_http_error
d_tests_http1_request(
    struct dj_pack_text      _text,
    struct dj_http1_request* _out,
    struct dj_http1_field*   _items,
    size_t*                  _consumed
)
{
    struct dj_http1_parser parser = { .line = 0u };

    d_http1_parser_init(&parser);
    memset(_out,
           0,
           sizeof(*_out));
    _out->fields.items    = _items;
    _out->fields.capacity = 8u;

    return d_http1_parse_request(&parser,
                                 _text,
                                 _out,
                                 _consumed);
}

/**
 * @brief Parses a response head whole, into a fresh parser and eight fields.
 *
 * @param[in]  _text      the head.
 * @param[out] _out       receives the response.
 * @param[out] _items     receive the fields; eight.
 * @param[out] _consumed  receives how many bytes the head took.
 * @return the parse's result.
 */
static
enum dj_http_error
d_tests_http1_response(
    struct dj_pack_text       _text,
    struct dj_http1_response* _out,
    struct dj_http1_field*    _items,
    size_t*                   _consumed
)
{
    struct dj_http1_parser parser = { .line = 0u };

    d_http1_parser_init(&parser);
    memset(_out,
           0,
           sizeof(*_out));
    _out->fields.items    = _items;
    _out->fields.capacity = 8u;

    return d_http1_parse_response(&parser,
                                  _text,
                                  _out,
                                  _consumed);
}

/**
 * @brief How many cases of a table parse as listed, as requests or as
 *        responses.
 *
 * @param[in] _cases     the cases.
 * @param[in] _count     how many.
 * @param[in] _requests  whether they are requests, not responses.
 * @return how many did.
 */
static
size_t
d_tests_http1_right(
    const struct dj_tests_http1_case* _cases,
    size_t                            _count,
    bool                              _requests
)
{
    size_t right = 0u;

    // each case, whole
    for (size_t i = 0u; i < _count; ++i)
    {
        struct dj_http1_field     items[8];  // filled before it is read
        struct dj_http1_request   request  = { 0 };
        struct dj_http1_response  response = { 0 };
        size_t                    used     = 0u;
        const struct dj_pack_text text     = d_tests_http1_text(_cases[i].text);

        const enum dj_http_error found = (_requests)
            ? d_tests_http1_request(text,
                                    &request,
                                    items,
                                    &used)
            : d_tests_http1_response(text,
                                     &response,
                                     items,
                                     &used);

        right += (found == _cases[i].error) ? 1u
                                            : 0u;
    }

    return right;
}

/*
d_tests_http1_heads
  Http/1.1 heads.
  Tests the following:
  - every case of dj_internal_requests and dj_internal_responses parses as
    listed, whole
*/
bool
d_tests_http1_heads(
    struct dj_test_suite* _suite
)
{
    const size_t requests  = sizeof(dj_internal_requests) /
                             sizeof(dj_internal_requests[0]);
    const size_t responses = sizeof(dj_internal_responses) /
                             sizeof(dj_internal_responses[0]);
    bool         result    = true;

    result = D_TESTS_NET_ASSERT(d_tests_http1_right(dj_internal_requests,
                                                    requests,
                                                    true) == requests,
                                "d_http1_parse_request",
                                "every request case gives its error",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_http1_right(dj_internal_responses,
                                                    responses,
                                                    false) == responses,
                                "d_http1_parse_response",
                                "every response case gives its error",
                                _suite) && result;

    return result;
}

/**
 * @brief Whether a view holds exactly a C string.
 *
 * @param[in] _text      the text.
 * @param[in] _expected  the text expected.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_http1_text_is(
    struct dj_pack_text _text,
    const char*         _expected
)
{
    const size_t length = strlen(_expected);

    return ( (_text.length == length) &&
             ( (length == 0u) ||
               (memcmp(_text.data,
                       _expected,
                       length) == 0) ) );
}

/**
 * @brief Whether CONNECT's target is authority-form, and an extension method
 *        keeps its name.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_tests_http1_forms_hold(void)
{
    struct dj_http1_field   items[8];  // filled before it is read
    struct dj_http1_request request  = { 0 };
    size_t                  used     = 0u;

    const bool connect   = ( (d_tests_http1_request(
                                  d_tests_http1_text(
                                      dj_internal_requests[4].text),
                                  &request,
                                  items,
                                  &used) == D_HTTP_OK) &&
                             (request.target_form ==
                              D_HTTP1_TARGET_AUTHORITY) );
    const bool extension = ( (d_tests_http1_request(
                                  d_tests_http1_text(
                                      dj_internal_requests[6].text),
                                  &request,
                                  items,
                                  &used) == D_HTTP_OK)                &&
                             (request.method == D_HTTP_METHOD_OTHER)  &&
                             (d_tests_http1_text_is(request.method_name,
                                                    "PROPFIND")) );

    return ( (connect) &&
             (extension) );
}

/*
d_tests_http1_parts
  Head parts.
  Tests the following:
  - a request's method, name, target, form, version, and trimmed fields;
    its length stops where a pipelined request begins
  - an extension method keeps its name; each target form is recognized
  - a response's version, status, reason, and fields
*/
bool
d_tests_http1_parts(
    struct dj_test_suite* _suite
)
{
    const char* const        text     = "GET /a?b HTTP/1.1\r\nHost: h\r\n"
                                       "X-Y:  z  \r\n\r\nGET /next";
    struct dj_http1_field    items[8];  // filled before it is read
    struct dj_http1_request  request  = { 0 };
    struct dj_http1_response response = { 0 };
    size_t                   used     = 0u;
    bool                     result   = true;

    const bool request_ok = ( (d_tests_http1_request(
                                   d_tests_http1_text(text),
                                   &request,
                                   items,
                                   &used) == D_HTTP_OK)                     &&
                              (used == strlen(text) - strlen("GET /next"))  &&
                              (request.method == D_HTTP_METHOD_GET)         &&
                              (d_tests_http1_text_is(request.target,
                                                     "/a?b"))               &&
                              (request.target_form ==
                               D_HTTP1_TARGET_ORIGIN)                       &&
                              (request.version == D_HTTP_VERSION_1_1)       &&
                              (request.fields.count == 2u)                  &&
                              (d_tests_http1_text_is(items[1].value,
                                                     "z")) );
    const bool response_ok = ( (d_tests_http1_response(
                                    d_tests_http1_text(
                                        dj_internal_responses[3].text),
                                    &response,
                                    items,
                                    &used) == D_HTTP_OK)                 &&
                               (response.version == D_HTTP_VERSION_1_0)  &&
                               (response.status == 404u)                 &&
                               (d_tests_http1_text_is(response.reason,
                                                      "Not Found"))      &&
                               (response.fields.count == 0u) );

    result = D_TESTS_NET_ASSERT(request_ok,
                                "d_http1_parse_request",
                                "a request's parts, before pipelined bytes",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_http1_forms_hold(),
                                "d_http1_parse_request",
                                "target forms, and an extension's name",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(response_ok,
                                "d_http1_parse_response",
                                "a response's parts",
                                _suite) && result;

    return result;
}

/**
 * @brief Whether a case fed one byte at a time, into one parser, reaches the
 *        verdict and length its whole parse does, answering INCOMPLETE until
 *        then.
 *
 * @param[in] _case      the case.
 * @param[in] _requests  whether they are requests, not responses.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_http1_fed(
    const struct dj_tests_http1_case* _case,
    bool                              _requests
)
{
    const struct dj_pack_text all      = d_tests_http1_text(_case->text);
    struct dj_http1_parser    parser   = { .line = 0u };
    struct dj_http1_field     items[8];  // filled before it is read
    struct dj_http1_request   request  = { 0 };
    struct dj_http1_response  response = { 0 };
    size_t                    whole    = 0u;
    size_t                    used     = 0u;
    enum dj_http_error        found    = D_HTTP_ERROR_INCOMPLETE;

    const enum dj_http_error expected = (_requests)
        ? d_tests_http1_request(all,
                                &request,
                                items,
                                &whole)
        : d_tests_http1_response(all,
                                 &response,
                                 items,
                                 &whole);

    d_http1_parser_init(&parser);
    request.fields  = (struct dj_http1_fields){ items, 8u, 0u };
    response.fields = (struct dj_http1_fields){ items, 8u, 0u };

    // one more byte each time, until a verdict
    for (size_t n = 0u;
         ( (n <= all.length) &&
           (found == D_HTTP_ERROR_INCOMPLETE) );
         ++n)
    {
        const struct dj_pack_text part = { all.data,
                                          n };

        found = (_requests) ? d_http1_parse_request(&parser,
                                                    part,
                                                    &request,
                                                    &used)
                            : d_http1_parse_response(&parser,
                                                     part,
                                                     &response,
                                                     &used);
    }

    return ( (found == expected) &&
             ( (found != D_HTTP_OK) ||
               (used == whole) ) );
}

/*
d_tests_http1_incremental
  Byte at a time.
  Tests the following:
  - every case of both tables, fed a byte at a time, reaches the verdict
    and the length its whole parse does
*/
bool
d_tests_http1_incremental(
    struct dj_test_suite* _suite
)
{
    const size_t requests  = sizeof(dj_internal_requests) /
                             sizeof(dj_internal_requests[0]);
    const size_t responses = sizeof(dj_internal_responses) /
                             sizeof(dj_internal_responses[0]);
    size_t       agreed    = 0u;

    // each request case, then each response case
    for (size_t i = 0u; i < requests; ++i)
    {
        agreed += (d_tests_http1_fed(&dj_internal_requests[i],
                                     true)) ? 1u
                                            : 0u;
    }

    // each response case
    for (size_t i = 0u; i < responses; ++i)
    {
        agreed += (d_tests_http1_fed(&dj_internal_responses[i],
                                     false)) ? 1u
                                             : 0u;
    }

    return D_TESTS_NET_ASSERT(agreed == requests + responses,
                              "d_http1_parse_request",
                              "a byte at a time agrees with the whole",
                              _suite);
}

// dj_tests_http1_limit_case
//   struct: a request, the limits and field room to parse it with, and the
// error that must give. "GET /abc HTTP/1.0" is 17 bytes, and its head 27.
struct dj_tests_http1_limit_case
{
    const char*        text;
    size_t             start_line_max;
    size_t             head_max;
    size_t             capacity;
    enum dj_http_error error;
};

// dj_internal_limits
//   constant: each limit at its bound and one past it, ended and open.
static const struct dj_tests_http1_limit_case dj_internal_limits[] =
{
    { "GET /abc HTTP/1.0\r\nX: y\r\n\r\n",  17u, 1024u, 8u, D_HTTP_OK },
    { "GET /abc HTTP/1.0\r\nX: y\r\n\r\n",  16u, 1024u, 8u,
      D_HTTP_ERROR_START_LINE_TOO_LONG },
    { "GET /abcdefghijklmnop",               64u, 1024u, 8u,
      D_HTTP_ERROR_INCOMPLETE },
    { "GET /abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijk",
      64u, 1024u, 8u, D_HTTP_ERROR_START_LINE_TOO_LONG },
    { "GET /abc HTTP/1.0\r\nX: y\r\n\r\n",  64u, 27u, 8u, D_HTTP_OK },
    { "GET /abc HTTP/1.0\r\nX: y\r\n\r\n",  64u, 26u, 8u,
      D_HTTP_ERROR_HEAD_TOO_LARGE },
    { "GET / HTTP/1.0\r\nX: yyyyyyyyyy",      64u, 20u, 8u,
      D_HTTP_ERROR_HEAD_TOO_LARGE },
    { "GET /abc HTTP/1.0\r\nX: y\r\n\r\n",  64u, 1024u, 0u,
      D_HTTP_ERROR_TOO_MANY_FIELDS },
    { "GET / HTTP/1.0\r\n\r\n",              64u, 1024u, 0u, D_HTTP_OK },
    { "GET /abcdef\n",                        4u, 1024u, 8u,
      D_HTTP_ERROR_START_LINE_TOO_LONG }
};

/**
 * @brief A limit case's request parsed whole with its limits and field room.
 *
 * @param[in] _case  the case.
 * @return the parse's result.
 */
static
enum dj_http_error
d_tests_http1_limited(
    const struct dj_tests_http1_limit_case* _case
)
{
    struct dj_http1_parser  parser   = { .line = 0u };
    struct dj_http1_field   items[8];  // filled before it is read
    struct dj_http1_request request  = { .fields = { items,
                                                    _case->capacity,
                                                    0u } };
    size_t                  used     = 0u;

    d_http1_parser_init(&parser);
    parser.start_line_max = _case->start_line_max;
    parser.head_max       = _case->head_max;

    return d_http1_parse_request(&parser,
                                 d_tests_http1_text(_case->text),
                                 &request,
                                 &used);
}

/**
 * @brief A limit case's request fed one byte at a time, with its limits: the
 *        verdict it reaches.
 *
 * @param[in] _case  the case.
 * @return the verdict reached.
 */
static
enum dj_http_error
d_tests_http1_limited_fed(
    const struct dj_tests_http1_limit_case* _case
)
{
    const struct dj_pack_text all      = d_tests_http1_text(_case->text);
    struct dj_http1_parser    parser   = { .line = 0u };
    struct dj_http1_field     items[8];  // filled before it is read
    struct dj_http1_request   request  = { .fields = { items,
                                                      _case->capacity,
                                                      0u } };
    size_t                    used     = 0u;
    enum dj_http_error        found    = D_HTTP_ERROR_INCOMPLETE;

    d_http1_parser_init(&parser);
    parser.start_line_max = _case->start_line_max;
    parser.head_max       = _case->head_max;

    // one more byte each time, until a verdict
    for (size_t n = 0u;
         ( (n <= all.length) &&
           (found == D_HTTP_ERROR_INCOMPLETE) );
         ++n)
    {
        const struct dj_pack_text part = { all.data,
                                          n };

        found = d_http1_parse_request(&parser,
                                      part,
                                      &request,
                                      &used);
    }

    return found;
}

/*
d_tests_http1_limits
  Head limits.
  Tests the following:
  - a start line over its limit, ended or still open, and one exactly at it
  - a head over its limit, ended or still open, and one exactly at it
  - more fields than room; no room and no fields is fine
  - each case fed a byte at a time reaches the same verdict; the last case
    is the fuzzer's find, a long start line ending in a bare LF, where the
    start line's limit comes first in the bytes
*/
bool
d_tests_http1_limits(
    struct dj_test_suite* _suite
)
{
    const size_t count = sizeof(dj_internal_limits) /
                         sizeof(dj_internal_limits[0]);
    size_t       right = 0u;

    // each case, with its own limits
    for (size_t i = 0u; i < count; ++i)
    {
        right += ( (d_tests_http1_limited(&dj_internal_limits[i]) ==
                    dj_internal_limits[i].error) &&
                   (d_tests_http1_limited_fed(&dj_internal_limits[i]) ==
                    dj_internal_limits[i].error) ) ? 1u
                                                   : 0u;
    }

    return D_TESTS_NET_ASSERT(right == count,
                              "d_http1_parse_request",
                              "every limit, at its bound and past it",
                              _suite);
}

/*
d_tests_http1_lookup
  Field lookup.
  Tests the following:
  - a field found without case; the next of a repeated one; none missing
  - NULL arguments refused
*/
bool
d_tests_http1_lookup(
    struct dj_test_suite* _suite
)
{
    struct dj_http1_field   items[8];  // filled before it is read
    struct dj_http1_request request  = { 0 };
    struct dj_http1_parser  parser   = { .line = 0u };
    size_t                  used     = 0u;
    bool                    result   = true;

    (void)d_tests_http1_request(
        d_tests_http1_text("GET / HTTP/1.1\r\nHost: h\r\nAccept: a\r\n"
                           "accept: b\r\n\r\n"),
        &request,
        items,
        &used);
    d_http1_parser_init(&parser);

    result =
        D_TESTS_NET_ASSERT((d_http1_fields_index(&request.fields,
                                                 d_tests_http1_text("ACCEPT"),
                                                 0u) == 1u)  &&
                           (d_http1_fields_index(&request.fields,
                                                 d_tests_http1_text("Accept"),
                                                 2u) == 2u)  &&
                           (d_http1_fields_index(&request.fields,
                                                 d_tests_http1_text("Cookie"),
                                                 0u) == request.fields.count),
                           "d_http1_fields_index",
                           "found without case, repeated, and missing",
                           _suite) && result;
    result = D_TESTS_NET_ASSERT((d_http1_parse_request(NULL,
                                                       d_tests_http1_text("x"),
                                                       &request,
                                                       &used) ==
                                 D_HTTP_ERROR_INVALID_ARGUMENT) &&
                                (d_http1_parse_response(&parser,
                                                        d_tests_http1_text("x"),
                                                        NULL,
                                                        &used) ==
                                 D_HTTP_ERROR_INVALID_ARGUMENT),
                                "d_http1_parse_request",
                                "NULL arguments are refused",
                                _suite) && result;

    return result;
}
