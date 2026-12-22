/*******************************************************************************
* djinterp [net]                                         http_tests_vocabulary.c
*
* Tests of http.h: methods, versions, status codes, reason
* phrases, field syntax, common names, and errors.
*   Every registered status code is looked up, so the enumeration and the
* reason table cannot drift apart unnoticed. Parsing is driven by tables of
* cases, one line each, so adding a case is adding a line.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/http/http_tests_vocabulary.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./http_tests.h"  // the suite
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// std
#include <string.h>  // strchr, strcmp, strlen


// dj_tests_http_method_case
//   struct: a method's text, and the error and method it must parse to.
struct dj_tests_http_method_case
{
    const char*         text;
    enum dj_http_error  error;
    enum dj_http_method method;
};

// dj_tests_http_version_case
//   struct: a version's text, and the error and version it must parse to.
struct dj_tests_http_version_case
{
    const char*          text;
    enum dj_http_error   error;
    enum dj_http_version version;
};

// dj_tests_http_status_case
//   struct: a status code's text, and the error and code it must parse to.
struct dj_tests_http_status_case
{
    const char*        text;
    enum dj_http_error error;
    unsigned int       status;
};

// dj_tests_http_value_case
//   struct: bytes, which may hold a NUL, and whether they are a field value.
struct dj_tests_http_value_case
{
    const char* data;
    size_t      length;
    bool        valid;
};

// dj_internal_method_cases
//   constant: every registered method, case, extension methods, refusals.
static const struct dj_tests_http_method_case dj_internal_method_cases[] =
{
    { "GET",      D_HTTP_OK,           D_HTTP_METHOD_GET },
    { "HEAD",     D_HTTP_OK,           D_HTTP_METHOD_HEAD },
    { "POST",     D_HTTP_OK,           D_HTTP_METHOD_POST },
    { "PUT",      D_HTTP_OK,           D_HTTP_METHOD_PUT },
    { "DELETE",   D_HTTP_OK,           D_HTTP_METHOD_DELETE },
    { "PATCH",    D_HTTP_OK,           D_HTTP_METHOD_PATCH },
    { "OPTIONS",  D_HTTP_OK,           D_HTTP_METHOD_OPTIONS },
    { "TRACE",    D_HTTP_OK,           D_HTTP_METHOD_TRACE },
    { "CONNECT",  D_HTTP_OK,           D_HTTP_METHOD_CONNECT },
    { "get",      D_HTTP_OK,           D_HTTP_METHOD_OTHER },
    { "PROPFIND", D_HTTP_OK,           D_HTTP_METHOD_OTHER },
    { "M-SEARCH", D_HTTP_OK,           D_HTTP_METHOD_OTHER },
    { "",         D_HTTP_ERROR_METHOD, D_HTTP_METHOD_OTHER },
    { "GE T",     D_HTTP_ERROR_METHOD, D_HTTP_METHOD_OTHER },
    { "G(T",      D_HTTP_ERROR_METHOD, D_HTTP_METHOD_OTHER }
};

// dj_internal_version_cases
//   constant: both 1.x versions, a higher minor, and every kind of refusal.
static const struct dj_tests_http_version_case dj_internal_version_cases[] =
{
    { "HTTP/1.0",  D_HTTP_OK,            D_HTTP_VERSION_1_0 },
    { "HTTP/1.1",  D_HTTP_OK,            D_HTTP_VERSION_1_1 },
    { "HTTP/1.9",  D_HTTP_OK,            D_HTTP_VERSION_1_1 },
    { "HTTP/2.0",  D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN },
    { "HTTP/0.9",  D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN },
    { "http/1.1",  D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN },
    { "HTTP/1.",   D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN },
    { "HTTP/1.10", D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN },
    { "HTTP/11",   D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN },
    { "HTTP/1.x",  D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN },
    { "",          D_HTTP_ERROR_VERSION, D_HTTP_VERSION_UNKNOWN }
};

// dj_internal_status_cases
//   constant: codes at both bounds, and every kind of refusal.
static const struct dj_tests_http_status_case dj_internal_status_cases[] =
{
    { "200",  D_HTTP_OK,           200u },
    { "100",  D_HTTP_OK,           100u },
    { "599",  D_HTTP_OK,           599u },
    { "099",  D_HTTP_ERROR_STATUS, 0u },
    { "600",  D_HTTP_ERROR_STATUS, 0u },
    { "20",   D_HTTP_ERROR_STATUS, 0u },
    { "2000", D_HTTP_ERROR_STATUS, 0u },
    { "2x0",  D_HTTP_ERROR_STATUS, 0u },
    { " 20",  D_HTTP_ERROR_STATUS, 0u },
    { "",     D_HTTP_ERROR_STATUS, 0u }
};

// dj_internal_value_cases
//   constant: field values, and bytes that are not one.
static const struct dj_tests_http_value_case dj_internal_value_cases[] =
{
    { "",                 0u,  true },
    { "text/html; q=0.9", 16u, true },
    { "a\tb",             3u,  true },
    { "caf\xC3\xA9",      5u,  true },
    { " a",               2u,  false },
    { "a ",               2u,  false },
    { "\t",               1u,  false },
    { "a\rb",             3u,  false },
    { "a\nb",             3u,  false },
    { "a\0b",             3u,  false },
    { "a\x7F",            2u,  false },
    { "a\x01" "b",        3u,  false }
};

// dj_internal_registered
//   constant: every dj_http_status enumerator, to look each one up.
static const unsigned int dj_internal_registered[] =
{
    D_HTTP_STATUS_CONTINUE, D_HTTP_STATUS_SWITCHING_PROTOCOLS,
    D_HTTP_STATUS_PROCESSING, D_HTTP_STATUS_EARLY_HINTS, D_HTTP_STATUS_OK,
    D_HTTP_STATUS_CREATED, D_HTTP_STATUS_ACCEPTED,
    D_HTTP_STATUS_NON_AUTHORITATIVE_INFORMATION, D_HTTP_STATUS_NO_CONTENT,
    D_HTTP_STATUS_RESET_CONTENT, D_HTTP_STATUS_PARTIAL_CONTENT,
    D_HTTP_STATUS_MULTI_STATUS, D_HTTP_STATUS_ALREADY_REPORTED,
    D_HTTP_STATUS_IM_USED, D_HTTP_STATUS_MULTIPLE_CHOICES,
    D_HTTP_STATUS_MOVED_PERMANENTLY, D_HTTP_STATUS_FOUND,
    D_HTTP_STATUS_SEE_OTHER, D_HTTP_STATUS_NOT_MODIFIED,
    D_HTTP_STATUS_USE_PROXY, D_HTTP_STATUS_TEMPORARY_REDIRECT,
    D_HTTP_STATUS_PERMANENT_REDIRECT, D_HTTP_STATUS_BAD_REQUEST,
    D_HTTP_STATUS_UNAUTHORIZED, D_HTTP_STATUS_PAYMENT_REQUIRED,
    D_HTTP_STATUS_FORBIDDEN, D_HTTP_STATUS_NOT_FOUND,
    D_HTTP_STATUS_METHOD_NOT_ALLOWED, D_HTTP_STATUS_NOT_ACCEPTABLE,
    D_HTTP_STATUS_PROXY_AUTHENTICATION_REQUIRED,
    D_HTTP_STATUS_REQUEST_TIMEOUT, D_HTTP_STATUS_CONFLICT,
    D_HTTP_STATUS_GONE, D_HTTP_STATUS_LENGTH_REQUIRED,
    D_HTTP_STATUS_PRECONDITION_FAILED, D_HTTP_STATUS_CONTENT_TOO_LARGE,
    D_HTTP_STATUS_URI_TOO_LONG, D_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE,
    D_HTTP_STATUS_RANGE_NOT_SATISFIABLE, D_HTTP_STATUS_EXPECTATION_FAILED,
    D_HTTP_STATUS_IM_A_TEAPOT, D_HTTP_STATUS_MISDIRECTED_REQUEST,
    D_HTTP_STATUS_UNPROCESSABLE_CONTENT, D_HTTP_STATUS_LOCKED,
    D_HTTP_STATUS_FAILED_DEPENDENCY, D_HTTP_STATUS_TOO_EARLY,
    D_HTTP_STATUS_UPGRADE_REQUIRED, D_HTTP_STATUS_PRECONDITION_REQUIRED,
    D_HTTP_STATUS_TOO_MANY_REQUESTS,
    D_HTTP_STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE,
    D_HTTP_STATUS_UNAVAILABLE_FOR_LEGAL_REASONS,
    D_HTTP_STATUS_INTERNAL_SERVER_ERROR, D_HTTP_STATUS_NOT_IMPLEMENTED,
    D_HTTP_STATUS_BAD_GATEWAY, D_HTTP_STATUS_SERVICE_UNAVAILABLE,
    D_HTTP_STATUS_GATEWAY_TIMEOUT, D_HTTP_STATUS_HTTP_VERSION_NOT_SUPPORTED,
    D_HTTP_STATUS_VARIANT_ALSO_NEGOTIATES, D_HTTP_STATUS_INSUFFICIENT_STORAGE,
    D_HTTP_STATUS_LOOP_DETECTED, D_HTTP_STATUS_NOT_EXTENDED,
    D_HTTP_STATUS_NETWORK_AUTHENTICATION_REQUIRED
};

// dj_internal_field_names, dj_internal_media_types
//   constant: every field-name and media-type constant.
static const char* const dj_internal_field_names[] =
{
    D_HTTP_FIELD_ACCEPT, D_HTTP_FIELD_ACCEPT_ENCODING,
    D_HTTP_FIELD_AUTHORIZATION, D_HTTP_FIELD_CACHE_CONTROL,
    D_HTTP_FIELD_CONNECTION, D_HTTP_FIELD_CONTENT_ENCODING,
    D_HTTP_FIELD_CONTENT_LENGTH, D_HTTP_FIELD_CONTENT_TYPE,
    D_HTTP_FIELD_COOKIE, D_HTTP_FIELD_DATE, D_HTTP_FIELD_EXPECT,
    D_HTTP_FIELD_HOST, D_HTTP_FIELD_LOCATION,
    D_HTTP_FIELD_PROXY_AUTHENTICATE, D_HTTP_FIELD_PROXY_AUTHORIZATION,
    D_HTTP_FIELD_RETRY_AFTER, D_HTTP_FIELD_SERVER, D_HTTP_FIELD_SET_COOKIE,
    D_HTTP_FIELD_TE, D_HTTP_FIELD_TRAILER, D_HTTP_FIELD_TRANSFER_ENCODING,
    D_HTTP_FIELD_UPGRADE, D_HTTP_FIELD_USER_AGENT,
    D_HTTP_FIELD_WWW_AUTHENTICATE
};
static const char* const dj_internal_media_types[] =
{
    D_HTTP_MEDIA_JSON, D_HTTP_MEDIA_OCTET_STREAM, D_HTTP_MEDIA_FORM_URLENCODED,
    D_HTTP_MEDIA_MULTIPART_FORM_DATA, D_HTTP_MEDIA_XML, D_HTTP_MEDIA_TEXT_PLAIN,
    D_HTTP_MEDIA_TEXT_HTML, D_HTTP_MEDIA_EVENT_STREAM
};

/**
 * @brief A view of a C string.
 *
 * @param[in] _text  the string.
 * @return the view.
 */
static
struct dj_pack_text
d_tests_http_text(
    const char* _text
)
{
    const struct dj_pack_text view = { _text,
                                      strlen(_text) };

    return view;
}

/*
d_tests_http_methods
  Methods.
  Tests the following:
  - every case of dj_internal_method_cases: registered names, case-sensitivity,
    extension methods, and refusals
  - each registered name round-trips; D_HTTP_METHOD_OTHER has none
  - safe and idempotent, method by method, as RFC 9110 lists them
*/
bool
d_tests_http_methods(
    struct dj_test_suite* _suite
)
{
    const size_t count  = sizeof(dj_internal_method_cases) /
                          sizeof(dj_internal_method_cases[0]);
    size_t       right  = 0u;
    bool         result = true;

    // each case, error and method both
    for (size_t i = 0u; i < count; ++i)
    {
        enum dj_http_method      method = D_HTTP_METHOD_OTHER;
        const enum dj_http_error found  =
            d_http_method_parse(
                d_tests_http_text(dj_internal_method_cases[i].text),
                &method);

        // the error, and on success the method and its name
        if ( (found == dj_internal_method_cases[i].error) &&
             ( (found != D_HTTP_OK) ||
               ( (method == dj_internal_method_cases[i].method) &&
                 ( (method == D_HTTP_METHOD_OTHER) ||
                   (strcmp(d_http_method_name(method),
                           dj_internal_method_cases[i].text) == 0) ) ) ) )
        {
            right += 1u;
        }
    }

    result = D_TESTS_NET_ASSERT(right == count,
                                "d_http_method_parse",
                                "every method case parses as listed",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_http_method_name(D_HTTP_METHOD_OTHER) == NULL)      &&
                 (d_http_method_name((enum dj_http_method)99) == NULL)  &&
                 (d_http_method_parse(d_tests_http_text("GET"),
                                      NULL) == D_HTTP_ERROR_INVALID_ARGUMENT),
                 "d_http_method_name",
                 "extension methods have no name; NULL is refused",
                 _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (d_http_method_is_safe(D_HTTP_METHOD_HEAD))          &&
                 (d_http_method_is_safe(D_HTTP_METHOD_TRACE))         &&
                 (!d_http_method_is_safe(D_HTTP_METHOD_PUT))          &&
                 (d_http_method_is_idempotent(D_HTTP_METHOD_PUT))     &&
                 (d_http_method_is_idempotent(D_HTTP_METHOD_DELETE))  &&
                 (!d_http_method_is_idempotent(D_HTTP_METHOD_POST))   &&
                 (!d_http_method_is_idempotent(D_HTTP_METHOD_PATCH))  &&
                 (!d_http_method_is_idempotent(D_HTTP_METHOD_OTHER)),
                 "d_http_method_is_safe",
                 "safety and idempotence as RFC 9110 lists them",
                 _suite) && result;

    return result;
}

/*
d_tests_http_versions
  Versions.
  Tests the following:
  - every case of dj_internal_version_cases, the higher-minor rule included
  - each version's name, and none for unknown
*/
bool
d_tests_http_versions(
    struct dj_test_suite* _suite
)
{
    const size_t count  = sizeof(dj_internal_version_cases) /
                          sizeof(dj_internal_version_cases[0]);
    size_t       right  = 0u;
    bool         result = true;

    // each case, error and version both
    for (size_t i = 0u; i < count; ++i)
    {
        enum dj_http_version     version = D_HTTP_VERSION_UNKNOWN;
        const enum dj_http_error found   =
            d_http_version_parse(
                d_tests_http_text(dj_internal_version_cases[i].text),
                &version);

        // the error, and on success the version
        if ( (found == dj_internal_version_cases[i].error) &&
             ( (found != D_HTTP_OK)                        ||
               (version == dj_internal_version_cases[i].version) ) )
        {
            right += 1u;
        }
    }

    result = D_TESTS_NET_ASSERT(right == count,
                                "d_http_version_parse",
                                "every version case parses as listed",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 (strcmp(d_http_version_name(D_HTTP_VERSION_1_1),
                         "HTTP/1.1") == 0)                              &&
                 (strcmp(d_http_version_name(D_HTTP_VERSION_3),
                         "HTTP/3") == 0)                                &&
                 (d_http_version_name(D_HTTP_VERSION_UNKNOWN) == NULL)  &&
                 (d_http_version_name((enum dj_http_version)99) == NULL),
                 "d_http_version_name",
                 "each version's name; none for unknown",
                 _suite) && result;

    return result;
}

/**
 * @brief How many of dj_internal_status_cases parse as listed.
 *
 * @return how many did.
 */
static
size_t
d_tests_http_status_parses(void)
{
    const size_t count = sizeof(dj_internal_status_cases) /
                         sizeof(dj_internal_status_cases[0]);
    size_t       right = 0u;

    // each case, error and code both
    for (size_t i = 0u; i < count; ++i)
    {
        unsigned int             status = 0u;
        const enum dj_http_error found  =
            d_http_status_parse(
                d_tests_http_text(dj_internal_status_cases[i].text),
                &status);

        // the error, and on success the code
        if ( (found == dj_internal_status_cases[i].error) &&
             ( (found != D_HTTP_OK)                       ||
               (status == dj_internal_status_cases[i].status) ) )
        {
            right += 1u;
        }
    }

    return right;
}

/*
d_tests_http_status
  Status codes.
  Tests the following:
  - every case of dj_internal_status_cases
  - validity and class at every boundary
  - which codes allow content, and which redirect
*/
bool
d_tests_http_status(
    struct dj_test_suite* _suite
)
{
    const size_t count  = sizeof(dj_internal_status_cases) /
                          sizeof(dj_internal_status_cases[0]);
    bool         result = true;

    result = D_TESTS_NET_ASSERT(d_tests_http_status_parses() == count,
                                "d_http_status_parse",
                                "every status case parses as listed",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT((d_http_status_class_of(99u) ==
                                 D_HTTP_STATUS_CLASS_NONE)           &&
                                (d_http_status_class_of(100u) ==
                                 D_HTTP_STATUS_CLASS_INFORMATIONAL)  &&
                                (d_http_status_class_of(199u) ==
                                 D_HTTP_STATUS_CLASS_INFORMATIONAL)  &&
                                (d_http_status_class_of(200u) ==
                                 D_HTTP_STATUS_CLASS_SUCCESSFUL)     &&
                                (d_http_status_class_of(399u) ==
                                 D_HTTP_STATUS_CLASS_REDIRECTION)    &&
                                (d_http_status_class_of(404u) ==
                                 D_HTTP_STATUS_CLASS_CLIENT_ERROR)   &&
                                (d_http_status_class_of(599u) ==
                                 D_HTTP_STATUS_CLASS_SERVER_ERROR)   &&
                                (d_http_status_class_of(600u) ==
                                 D_HTTP_STATUS_CLASS_NONE),
                                "d_http_status_class_of",
                                "classes at every boundary",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT((!d_http_status_allows_content(101u))  &&
                                (!d_http_status_allows_content(204u))  &&
                                (!d_http_status_allows_content(304u))  &&
                                (!d_http_status_allows_content(600u))  &&
                                (d_http_status_allows_content(200u))   &&
                                (d_http_status_allows_content(404u))   &&
                                (d_http_status_is_redirect(301u))      &&
                                (d_http_status_is_redirect(308u))      &&
                                (!d_http_status_is_redirect(300u))     &&
                                (!d_http_status_is_redirect(304u))     &&
                                (!d_http_status_is_redirect(306u)),
                                "d_http_status_allows_content",
                                "content and redirects, code by code",
                                _suite) && result;

    return result;
}

/*
d_tests_http_reasons
  Reason phrases.
  Tests the following:
  - every registered code has a phrase, the first and last included
  - phrases RFC 9110 renamed read as it names them
  - codes with none registered get "", never NULL
*/
bool
d_tests_http_reasons(
    struct dj_test_suite* _suite
)
{
    const size_t count  = sizeof(dj_internal_registered) /
                          sizeof(dj_internal_registered[0]);
    size_t       named  = 0u;
    bool         result = true;

    // each registered code has a phrase
    for (size_t i = 0u; i < count; ++i)
    {
        // a non-empty phrase
        if (d_http_status_reason(dj_internal_registered[i])[0] != '\0')
        {
            named += 1u;
        }
    }

    result = D_TESTS_NET_ASSERT(named == count,
                                "d_http_status_reason",
                                "every registered code has a phrase",
                                _suite) && result;
    result =
        D_TESTS_NET_ASSERT((strcmp(d_http_status_reason(100u),
                                   "Continue") == 0)               &&
                           (strcmp(d_http_status_reason(404u),
                                   "Not Found") == 0)              &&
                           (strcmp(d_http_status_reason(413u),
                                   "Content Too Large") == 0)      &&
                           (strcmp(d_http_status_reason(422u),
                                   "Unprocessable Content") == 0)  &&
                           (strcmp(d_http_status_reason(511u),
                                   "Network Authentication Required") == 0),
                           "d_http_status_reason",
                           "phrases as RFC 9110 names them",
                           _suite) && result;
    result = D_TESTS_NET_ASSERT((d_http_status_reason(299u)[0] == '\0')  &&
                                (d_http_status_reason(306u)[0] == '\0')  &&
                                (d_http_status_reason(0u)[0] == '\0')    &&
                                (d_http_status_reason(600u)[0] == '\0'),
                                "d_http_status_reason",
                                "unregistered codes get an empty phrase",
                                _suite) && result;

    return result;
}

/**
 * @brief How many of dj_internal_value_cases are judged as listed.
 *
 * @return how many were.
 */
static
size_t
d_tests_http_values_right(void)
{
    const size_t count = sizeof(dj_internal_value_cases) /
                         sizeof(dj_internal_value_cases[0]);
    size_t       right = 0u;

    // each case judged
    for (size_t i = 0u; i < count; ++i)
    {
        const struct dj_pack_text value = { dj_internal_value_cases[i].data,
                                           dj_internal_value_cases[i].length };

        // judged as listed
        if (d_http_is_field_value(value) == dj_internal_value_cases[i].valid)
        {
            right += 1u;
        }
    }

    return right;
}

/*
d_tests_http_syntax
  Field syntax.
  Tests the following:
  - tokens: every tchar, and the bytes no token holds
  - every case of dj_internal_value_cases: CR, LF, NUL, DEL, and edge
    whitespace refused
  - trimming, and field names compared without case
*/
bool
d_tests_http_syntax(
    struct dj_test_suite* _suite
)
{
    const size_t              count   = sizeof(dj_internal_value_cases) /
                                        sizeof(dj_internal_value_cases[0]);
    const struct dj_pack_text trimmed =
        d_http_trim_whitespace(d_tests_http_text("  a b \t"));
    const struct dj_pack_text blank   =
        d_http_trim_whitespace(d_tests_http_text("\t "));
    bool                      result  = true;

    result =
        D_TESTS_NET_ASSERT((d_http_is_token(d_tests_http_text(
                                                "!#$%&'*+-.^_`|~09AZaz")))  &&
                           (d_http_is_token(d_tests_http_text("a")))        &&
                           (!d_http_is_token(d_tests_http_text("")))        &&
                           (!d_http_is_token(d_tests_http_text("a b")))     &&
                           (!d_http_is_token(d_tests_http_text("a:b")))     &&
                           (!d_http_is_token(d_tests_http_text("(a)")))     &&
                           (!d_http_is_token(d_tests_http_text("\"a\"")))   &&
                           (!d_http_is_token(d_tests_http_text("a\x80"))),
                           "d_http_is_token",
                           "every tchar, and nothing else",
                           _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_http_values_right() == count,
                                "d_http_is_field_value",
                                "every value case judged as listed",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT((trimmed.length == 3u)                      &&
                                (trimmed.data[0] == 'a')                    &&
                                (blank.length == 0u)                        &&
                                (d_http_field_name_equal(
                                     d_tests_http_text("Content-Length"),
                                     d_tests_http_text("content-LENGTH")))  &&
                                (!d_http_field_name_equal(
                                      d_tests_http_text("Host"),
                                      d_tests_http_text("Hos")))            &&
                                (!d_http_field_name_equal(
                                      d_tests_http_text("TE"),
                                      d_tests_http_text("TF"))),
                                "d_http_field_name_equal",
                                "trimming, and names compared without case",
                                _suite) && result;

    return result;
}

/**
 * @brief Whether a media type is a token, '/', and a token.
 *
 * @param[in] _media  the media type.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_http_media_is_type(
    const char* _media
)
{
    const char* const slash = strchr(_media,
                                     '/');

    // no slash, no type
    if (!slash)
    {
        return false;
    }

    const struct dj_pack_text type    = { _media,
                                         (size_t)(slash - _media) };
    const struct dj_pack_text subtype = d_tests_http_text(slash + 1);

    return ( (d_http_is_token(type)) &&
             (d_http_is_token(subtype)) );
}

/*
d_tests_http_names
  Common names.
  Tests the following:
  - every field-name constant is a token
  - every media-type constant is a token, '/', and a token
*/
bool
d_tests_http_names(
    struct dj_test_suite* _suite
)
{
    const size_t fields = sizeof(dj_internal_field_names) /
                          sizeof(dj_internal_field_names[0]);
    const size_t media  = sizeof(dj_internal_media_types) /
                          sizeof(dj_internal_media_types[0]);
    size_t       tokens = 0u;
    size_t       types  = 0u;
    bool         result = true;

    // each field name, a token
    for (size_t i = 0u; i < fields; ++i)
    {
        tokens +=
            (d_http_is_token(d_tests_http_text(dj_internal_field_names[i])))
            ? 1u
            : 0u;
    }

    // each media type, well-formed
    for (size_t i = 0u; i < media; ++i)
    {
        types += (d_tests_http_media_is_type(dj_internal_media_types[i])) ? 1u
                                                                          : 0u;
    }

    result = D_TESTS_NET_ASSERT(tokens == fields,
                                "D_HTTP_FIELD_*",
                                "every field-name constant is a token",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(types == media,
                                "D_HTTP_MEDIA_*",
                                "every media type is type/subtype",
                                _suite) && result;

    return result;
}

/*
d_tests_http_errors
  Error names.
  Tests the following:
  - every error has a name, and no two share one
  - an unknown value is named as unknown
*/
bool
d_tests_http_errors(
    struct dj_test_suite* _suite
)
{
    const enum dj_http_error errors[] =
    {
        D_HTTP_OK,
        D_HTTP_ERROR_INVALID_ARGUMENT,
        D_HTTP_ERROR_METHOD,
        D_HTTP_ERROR_VERSION,
        D_HTTP_ERROR_STATUS,
        D_HTTP_ERROR_FIELD_NAME,
        D_HTTP_ERROR_FIELD_VALUE,
        D_HTTP_ERROR_INCOMPLETE,
        D_HTTP_ERROR_START_LINE,
        D_HTTP_ERROR_START_LINE_TOO_LONG,
        D_HTTP_ERROR_HEAD_TOO_LARGE,
        D_HTTP_ERROR_LINE_ENDING,
        D_HTTP_ERROR_OBS_FOLD,
        D_HTTP_ERROR_TOO_MANY_FIELDS,
        D_HTTP_ERROR_TARGET,
        D_HTTP_ERROR_HOST
    };
    const size_t             count    = sizeof(errors) / sizeof(errors[0]);
    size_t                   distinct = 0u;

    // each name, against every later one
    for (size_t i = 0u; i < count; ++i)
    {
        bool unique = (strcmp(d_http_error_name(errors[i]),
                              "unknown error") != 0);

        // no later name the same
        for (size_t j = i + 1u; j < count; ++j)
        {
            unique = ( (unique)                                    &&
                       (strcmp(d_http_error_name(errors[i]),
                               d_http_error_name(errors[j])) != 0) );
        }

        distinct += (unique) ? 1u
                             : 0u;
    }

    return D_TESTS_NET_ASSERT((distinct == count) &&
                              (strcmp(d_http_error_name((enum dj_http_error)99),
                                      "unknown error") == 0),
                              "d_http_error_name",
                              "every error named, and uniquely",
                              _suite);
}

// dj_tests_http_mapping
//   struct: an error, and the dj_net_error it maps to.
struct dj_tests_http_mapping
{
    enum dj_http_error error;
    enum dj_net_error  net;
};

/*
d_tests_http_errors_to_net
  Errors to net.
  Tests the following:
  - each error maps onto the dj_net_error net.h's rules give it
  - a value outside the enum maps to D_NET_ERROR_UNKNOWN
*/
bool
d_tests_http_errors_to_net(
    struct dj_test_suite* _suite
)
{
    const struct dj_tests_http_mapping MAP[]  =
    {
        { D_HTTP_OK,                        D_NET_OK                      },
        { D_HTTP_ERROR_INVALID_ARGUMENT,    D_NET_ERROR_INVALID_ARGUMENT  },
        { D_HTTP_ERROR_METHOD,              D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_VERSION,             D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_STATUS,              D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_FIELD_NAME,          D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_FIELD_VALUE,         D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_INCOMPLETE,          D_NET_ERROR_WOULD_BLOCK       },
        { D_HTTP_ERROR_START_LINE,          D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_START_LINE_TOO_LONG, D_NET_ERROR_MESSAGE_TOO_LARGE },
        { D_HTTP_ERROR_HEAD_TOO_LARGE,      D_NET_ERROR_MESSAGE_TOO_LARGE },
        { D_HTTP_ERROR_LINE_ENDING,         D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_OBS_FOLD,            D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_TOO_MANY_FIELDS,     D_NET_ERROR_MESSAGE_TOO_LARGE },
        { D_HTTP_ERROR_TARGET,              D_NET_ERROR_PROTOCOL          },
        { D_HTTP_ERROR_HOST,                D_NET_ERROR_PROTOCOL          }
    };
    const size_t                       count  = sizeof(MAP) / sizeof(MAP[0]);
    bool                               mapped = true;
    bool                               result = true;

    // each error against the table
    for (size_t i = 0u; i < count; ++i)
    {
        mapped = ( (mapped) &&
                   (d_http_error_to_net(MAP[i].error) == MAP[i].net) );
    }

    const bool outside =
        (d_http_error_to_net((enum dj_http_error)99) ==
         D_NET_ERROR_UNKNOWN);

    result = D_TESTS_NET_ASSERT(mapped,
                                "d_http_error_to_net",
                                "each error maps by net.h's rules",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(outside,
                                "d_http_error_to_net",
                                "a value outside the enum is unknown",
                                _suite) && result;

    return result;
}
