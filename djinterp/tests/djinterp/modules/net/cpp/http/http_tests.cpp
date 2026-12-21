/*******************************************************************************
* djinterp [net]                                                  http_tests.cpp
*
* Tests of net/http/http.hpp, HTTP's C++ layer.
*   The C suite checks the semantics against RFC 9110; these check what the C++
* layer adds: enumerators equal to their C counterparts, results written only
* on success, negative status ints refused, NULs inside std::string refused,
* and the constants equal to http.h's literals.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/http/http_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./http_tests.hpp"  // corresponding header
// std
#include <cstring>  // std::strcmp
#include <string>   // std::string


// D_TESTS_NET_CHECK
//   macro: records one check in the test DTest is running, with what a
// failure means, at the place it was made; its value is the check's.
#define D_TESTS_NET_CHECK(_condition, _message)                                \
    d_test_suite_require(((_condition) ? true : false),                        \
                         (_message),                                           \
                         __FILE__,                                             \
                         __LINE__)

NS_DJINTERP
NS_TESTING

namespace net = ::djinterp::net;

NS_INTERNAL

    /**
     * @brief Whether a C string, possibly null, holds a text.
     *
     * @param[in] _text      the text; NULL is no text.
     * @param[in] _expected  the text expected.
     * @return true when it does.
     */
    static
    bool
    same(
        const char* _text,
        const char* _expected
    )
    {
        return ( (_text != D_NULLPTR) &&
                 (std::strcmp(_text,
                              _expected) == 0) );
    }

NS_END  // internal

/*
tests_http_vocabulary
  Tests the following:
  - each enumeration's enumerators equal their C counterparts, both ways
  - http_error_to_net is d_http_error_to_net, error for error
*/
bool
tests_http_vocabulary()
{
    bool mapped = true;
    bool result = true;

    // each error through the C++ face and the C one
    for (int i = 0; i <= static_cast<int>(D_HTTP_ERROR_HOST); ++i)
    {
        const ::dj_http_error error = static_cast< ::dj_http_error>(i);

        mapped = ( (mapped) &&
                   (net::to_c(net::http_error_to_net(net::from_c(error))) ==
                    ::d_http_error_to_net(error)) );
    }

    result =
        D_TESTS_NET_CHECK(( (net::to_c(net::DHttpMethod::other) ==
                             D_HTTP_METHOD_OTHER)                 &&
                            (net::from_c(D_HTTP_METHOD_PATCH) ==
                             net::DHttpMethod::patch)             &&
                            (net::to_c(net::DHttpVersion::http_3) ==
                             D_HTTP_VERSION_3)                    &&
                            (net::from_c(D_HTTP_STATUS_CLASS_REDIRECTION) ==
                             net::DHttpStatusClass::redirection)  &&
                            (net::to_c(net::DHttpError::field_value) ==
                             D_HTTP_ERROR_FIELD_VALUE)            &&
                            (net::to_c(net::DHttpError::host) ==
                             D_HTTP_ERROR_HOST)                   &&
                            (static_cast<int>(net::DHttpStatus::im_a_teapot) ==
                             D_HTTP_STATUS_IM_A_TEAPOT) ),
                          "enumerators equal their C counterparts") && result;
    result = D_TESTS_NET_CHECK(mapped,
                               "errors map onto DIoError as onto dj_net_error")
             && result;

    return result;
}

/*
tests_http_methods
  Tests the following:
  - names, and none for an extension method
  - parsing: a registered name, an extension method, a refusal that leaves
    the output as it was
  - safety and idempotence
*/
bool
tests_http_methods()
{
    net::DHttpMethod::value patch     = net::DHttpMethod::get;
    net::DHttpMethod::value extension = net::DHttpMethod::get;
    net::DHttpMethod::value untouched = net::DHttpMethod::trace;
    bool                    result    = true;

    const net::DHttpError::value parsed  = net::parse_http_method("PATCH",
                                                                  patch);
    const net::DHttpError::value other   = net::parse_http_method("get",
                                                                  extension);
    const net::DHttpError::value refused = net::parse_http_method("G T",
                                                                  untouched);

    result =
        D_TESTS_NET_CHECK(( (internal::same(net::http_method_name(
                                                net::DHttpMethod::delete_),
                                            "DELETE")) &&
                            (net::http_method_name(net::DHttpMethod::other) ==
                             D_NULLPTR) ),
                          "method names, and none for an extension") && result;
    result = D_TESTS_NET_CHECK(
                 ( (parsed == net::DHttpError::none)       &&
                   (patch == net::DHttpMethod::patch)      &&
                   (other == net::DHttpError::none)        &&
                   (extension == net::DHttpMethod::other)  &&
                   (refused == net::DHttpError::method)    &&
                   (untouched == net::DHttpMethod::trace) ),
                 "parsing; a refusal leaves the output alone") && result;
    result = D_TESTS_NET_CHECK(
                 ( (net::http_method_is_safe(net::DHttpMethod::head))       &&
                   (!net::http_method_is_safe(net::DHttpMethod::post))      &&
                   (net::http_method_is_idempotent(net::DHttpMethod::put))  &&
                   (!net::http_method_is_idempotent(net::DHttpMethod::other)) ),
                 "safety and idempotence") && result;

    return result;
}

/*
tests_http_versions
  Tests the following:
  - names, and none for unknown
  - parsing, the higher-minor rule, and a refusal that leaves the output
*/
bool
tests_http_versions()
{
    net::DHttpVersion::value minor     = net::DHttpVersion::unknown;
    net::DHttpVersion::value untouched = net::DHttpVersion::http_2;
    bool                     result    = true;

    const net::DHttpError::value higher  = net::parse_http_version("HTTP/1.7",
                                                                   minor);
    const net::DHttpError::value refused = net::parse_http_version("HTTP/2.0",
                                                                   untouched);

    result = D_TESTS_NET_CHECK(
                 ( (internal::same(net::http_version_name(
                                       net::DHttpVersion::http_1_0),
                                   "HTTP/1.0")) &&
                   (net::http_version_name(net::DHttpVersion::unknown) ==
                    D_NULLPTR) ),
                 "version names, and none for unknown") && result;
    result = D_TESTS_NET_CHECK(
                 ( (higher == net::DHttpError::none)       &&
                   (minor == net::DHttpVersion::http_1_1)  &&
                   (refused == net::DHttpError::version)   &&
                   (untouched == net::DHttpVersion::http_2) ),
                 "parsing; a refusal leaves the output alone") && result;

    return result;
}

/*
tests_http_status
  Tests the following:
  - parsing a code, and a refusal that leaves the output
  - reasons, classes, content, and redirects, by int and by name
  - a negative int is no status code
*/
bool
tests_http_status()
{
    int  found     = 0;
    int  untouched = 7;
    bool result    = true;

    const net::DHttpError::value parsed  = net::parse_http_status("404",
                                                                  found);
    const net::DHttpError::value refused = net::parse_http_status("600",
                                                                  untouched);

    result = D_TESTS_NET_CHECK(
                 ( (parsed == net::DHttpError::none)     &&
                   (found == 404)                        &&
                   (refused == net::DHttpError::status)  &&
                   (untouched == 7) ),
                 "parsing; a refusal leaves the output alone") && result;
    result = D_TESTS_NET_CHECK(
                 ( (internal::same(net::http_status_reason(413),
                                   "Content Too Large"))  &&
                   (internal::same(net::http_status_reason(
                                       net::DHttpStatus::ok),
                                   "OK"))                 &&
                   (net::http_status_class_of(net::DHttpStatus::found) ==
                    net::DHttpStatusClass::redirection)   &&
                   (!net::http_status_allows_content(
                         net::DHttpStatus::no_content))   &&
                   (net::http_status_is_redirect(
                        net::DHttpStatus::see_other)) ),
                 "reasons, classes, content, and redirects") && result;
    result = D_TESTS_NET_CHECK(( (!net::http_status_is_valid(-200))  &&
                                 (net::http_status_class_of(-404) ==
                                  net::DHttpStatusClass::none)       &&
                                 (internal::same(net::http_status_reason(-1),
                                                 "")) ),
                               "a negative int is no status code") && result;

    return result;
}

/*
tests_http_syntax
  Tests the following:
  - tokens and field values, a NUL inside a std::string refused
  - trimming, and field names compared without case
  - error names
*/
bool
tests_http_syntax()
{
    const std::string with_nul("a\0b",
                               3u);
    bool              result = true;

    result = D_TESTS_NET_CHECK(( (net::http_is_token("Content-Type"))   &&
                                 (!net::http_is_token("Content Type"))  &&
                                 (net::http_is_field_value("a b"))      &&
                                 (!net::http_is_field_value(with_nul)) ),
                               "tokens and values, NULs refused") && result;
    result = D_TESTS_NET_CHECK(
                 ( (net::http_trim_whitespace(" \tx y\t ") == "x y")  &&
                   (net::http_trim_whitespace(" \t").empty())         &&
                   (net::http_field_name_equal("ETag",
                                               "etag"))               &&
                   (!net::http_field_name_equal("ETag",
                                                "Tag")) ),
                 "trimming, and names without case") && result;
    result = D_TESTS_NET_CHECK(
                 internal::same(net::http_error_name(net::DHttpError::status),
                                ::d_http_error_name(D_HTTP_ERROR_STATUS)),
                 "error names are the C foundation's") && result;

    return result;
}

/*
tests_http_names
  Tests the following:
  - the field and media constants are http.h's literals
*/
bool
tests_http_names()
{
    return D_TESTS_NET_CHECK(
               ( (internal::same(net::http_field::content_length,
                                 D_HTTP_FIELD_CONTENT_LENGTH))  &&
                 (internal::same(net::http_field::www_authenticate,
                                 "WWW-Authenticate"))           &&
                 (internal::same(net::http_field::te,
                                 "TE"))                         &&
                 (internal::same(net::http_media::event_stream,
                                 D_HTTP_MEDIA_EVENT_STREAM)) ),
               "the constants are http.h's literals");
}

/*
tests_http_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_http_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_http_vocabulary,
                    "vocabulary"),
        D_TEST_CASE(tests_http_methods,
                    "methods"),
        D_TEST_CASE(tests_http_versions,
                    "versions"),
        D_TEST_CASE(tests_http_status,
                    "status"),
        D_TEST_CASE(tests_http_syntax,
                    "syntax"),
        D_TEST_CASE(tests_http_names,
                    "names")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "http",
          "methods, versions, status, syntax and header names",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_http",
        "net/http/http.hpp: HTTP's vocabulary",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp
