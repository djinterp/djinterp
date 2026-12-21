/*******************************************************************************
* djinterp [net]                                                        http.hpp
*
* HTTP's semantics in C++, over net/http/http.h.
*   Enumerations defined from the C ones and scoped in structs (decision 3.4:
* the type of a DHttpStatus is DHttpStatus::value), common field names and
* media types as constants, constexpr from C++11, and each operation a thin
* call into the C foundation. It supplies
*     - the method, version, status code, class, and error enumerations    [1]
*     - common field names and media types, from http.h's literals         [2]
*     - methods, versions, status codes, field syntax, and error names     [3]
*   C++98 and later, over the standard library and net.hpp, so any header may
* include it.
*   Transfers go through libcurl (curl.hpp) for now. Someday djinterp's HTTP
* will hold a native implementation as well: the successor of the native
* client this path held, which is retired to _retired/relay94_net_http.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/http/http.hpp"
*     net::DRequest req;
*     req.method = net::DHttpMethod::get;
*     req.url    = "https://example.com/";
*     req.set_header(net::http_field::accept, "text/html");
*   then a transport performs it: curl.hpp, or server.hpp on the other side. The
* enumerations' operations are thin calls into http.h.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/http/http.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Enumerations
         1.  DHttpMethod
         2.  DHttpVersion
         3.  DHttpStatus
         4.  DHttpStatusClass
         5.  DHttpError
    2.  Conversions
2.  NAMES
    -----
    1.  Field names
         1.  http_field
    2.  Media types
         1.  http_media
3.  OPERATIONS
    ----------
    1.  Methods
    2.  Versions
    3.  Status codes
    4.  Field syntax
    5.  Errors
4.  MESSAGES
    --------
    1.  Transport errors
         1.  DTransportError
         2.  to_string(DTransportError)
    2.  Methods, versions and status codes
         1.  to_string(DHttpMethod)
         2.  to_string(DHttpVersion)
         3.  method_from_string
         4.  is_informational
         5.  is_success
         6.  is_redirection
         7.  is_client_error
         8.  is_server_error
         9.  is_error
         10.  classify
         11.  reason_phrase
         12.  reason_phrase(DHttpStatus)
    3.  Headers
         1.  DHeaderField
         2.  DHeaderList
         3.  DHeaders
         4.  find_header
         5.  has_header
         6.  header_value
         7.  set_header
    4.  Requests and responses
         1.  D_NET_HTTP_DEFAULT_USER_AGENT
         2.  DRequest
         3.  DResponse
*/

#ifndef DJINTERP_NET_HTTP_HPP
#define DJINTERP_NET_HTTP_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"             // NS_NET, the net C++ layer
#include "../../c/http/http.h"           // the C vocabulary


NS_DJINTERP
NS_NET


//==============================================================================
// 1.  VOCABULARY
//==============================================================================
// the C vocabulary under C++ names. Each enumerator is defined as its C
// counterpart, so the two cannot disagree.

// 1.1    Enumerations
//------------------------------------------------------------------------------
// 1.1.1
// DHttpMethod
//   enum: a request method; other is an extension method, whose name the
// caller keeps.
struct DHttpMethod
{
    enum value
    {
        get     = D_HTTP_METHOD_GET,
        head    = D_HTTP_METHOD_HEAD,
        post    = D_HTTP_METHOD_POST,
        put     = D_HTTP_METHOD_PUT,
        delete_ = D_HTTP_METHOD_DELETE,
        patch   = D_HTTP_METHOD_PATCH,
        options = D_HTTP_METHOD_OPTIONS,
        trace   = D_HTTP_METHOD_TRACE,
        connect = D_HTTP_METHOD_CONNECT,
        other   = D_HTTP_METHOD_OTHER
    };
};

// 1.1.2
// DHttpVersion
//   enum: a protocol version.
struct DHttpVersion
{
    enum value
    {
        unknown  = D_HTTP_VERSION_UNKNOWN,
        http_1_0 = D_HTTP_VERSION_1_0,
        http_1_1 = D_HTTP_VERSION_1_1,
        http_2   = D_HTTP_VERSION_2,
        http_3   = D_HTTP_VERSION_3
    };
};

// 1.1.3
// DHttpStatus
//   enum: every registered status code, by name. Any int from 100 to 599 is
// a status code, and the operations take the int.
struct DHttpStatus
{
    enum value
    {
        continue_                     = D_HTTP_STATUS_CONTINUE,
        switching_protocols           = D_HTTP_STATUS_SWITCHING_PROTOCOLS,
        processing                    = D_HTTP_STATUS_PROCESSING,
        early_hints                   = D_HTTP_STATUS_EARLY_HINTS,
        ok                            = D_HTTP_STATUS_OK,
        created                       = D_HTTP_STATUS_CREATED,
        accepted                      = D_HTTP_STATUS_ACCEPTED,
        non_authoritative_information =
            D_HTTP_STATUS_NON_AUTHORITATIVE_INFORMATION,
        no_content                    = D_HTTP_STATUS_NO_CONTENT,
        reset_content                 = D_HTTP_STATUS_RESET_CONTENT,
        partial_content               = D_HTTP_STATUS_PARTIAL_CONTENT,
        multi_status                  = D_HTTP_STATUS_MULTI_STATUS,
        already_reported              = D_HTTP_STATUS_ALREADY_REPORTED,
        im_used                       = D_HTTP_STATUS_IM_USED,
        multiple_choices              = D_HTTP_STATUS_MULTIPLE_CHOICES,
        moved_permanently             = D_HTTP_STATUS_MOVED_PERMANENTLY,
        found                         = D_HTTP_STATUS_FOUND,
        see_other                     = D_HTTP_STATUS_SEE_OTHER,
        not_modified                  = D_HTTP_STATUS_NOT_MODIFIED,
        use_proxy                     = D_HTTP_STATUS_USE_PROXY,
        temporary_redirect            = D_HTTP_STATUS_TEMPORARY_REDIRECT,
        permanent_redirect            = D_HTTP_STATUS_PERMANENT_REDIRECT,
        bad_request                   = D_HTTP_STATUS_BAD_REQUEST,
        unauthorized                  = D_HTTP_STATUS_UNAUTHORIZED,
        payment_required              = D_HTTP_STATUS_PAYMENT_REQUIRED,
        forbidden                     = D_HTTP_STATUS_FORBIDDEN,
        not_found                     = D_HTTP_STATUS_NOT_FOUND,
        method_not_allowed            = D_HTTP_STATUS_METHOD_NOT_ALLOWED,
        not_acceptable                = D_HTTP_STATUS_NOT_ACCEPTABLE,
        proxy_authentication_required =
            D_HTTP_STATUS_PROXY_AUTHENTICATION_REQUIRED,
        request_timeout               = D_HTTP_STATUS_REQUEST_TIMEOUT,
        conflict                      = D_HTTP_STATUS_CONFLICT,
        gone                          = D_HTTP_STATUS_GONE,
        length_required               = D_HTTP_STATUS_LENGTH_REQUIRED,
        precondition_failed           = D_HTTP_STATUS_PRECONDITION_FAILED,
        content_too_large             = D_HTTP_STATUS_CONTENT_TOO_LARGE,
        uri_too_long                  = D_HTTP_STATUS_URI_TOO_LONG,
        unsupported_media_type        = D_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE,
        range_not_satisfiable         = D_HTTP_STATUS_RANGE_NOT_SATISFIABLE,
        expectation_failed            = D_HTTP_STATUS_EXPECTATION_FAILED,
        im_a_teapot                   = D_HTTP_STATUS_IM_A_TEAPOT,
        misdirected_request           = D_HTTP_STATUS_MISDIRECTED_REQUEST,
        unprocessable_content         = D_HTTP_STATUS_UNPROCESSABLE_CONTENT,
        locked                        = D_HTTP_STATUS_LOCKED,
        failed_dependency             = D_HTTP_STATUS_FAILED_DEPENDENCY,
        too_early                     = D_HTTP_STATUS_TOO_EARLY,
        upgrade_required              = D_HTTP_STATUS_UPGRADE_REQUIRED,
        precondition_required         = D_HTTP_STATUS_PRECONDITION_REQUIRED,
        too_many_requests             = D_HTTP_STATUS_TOO_MANY_REQUESTS,
        request_header_fields_too_large =
            D_HTTP_STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE,
        unavailable_for_legal_reasons =
            D_HTTP_STATUS_UNAVAILABLE_FOR_LEGAL_REASONS,
        internal_server_error         = D_HTTP_STATUS_INTERNAL_SERVER_ERROR,
        not_implemented               = D_HTTP_STATUS_NOT_IMPLEMENTED,
        bad_gateway                   = D_HTTP_STATUS_BAD_GATEWAY,
        service_unavailable           = D_HTTP_STATUS_SERVICE_UNAVAILABLE,
        gateway_timeout               = D_HTTP_STATUS_GATEWAY_TIMEOUT,
        http_version_not_supported    =
            D_HTTP_STATUS_HTTP_VERSION_NOT_SUPPORTED,
        variant_also_negotiates       = D_HTTP_STATUS_VARIANT_ALSO_NEGOTIATES,
        insufficient_storage          = D_HTTP_STATUS_INSUFFICIENT_STORAGE,
        loop_detected                 = D_HTTP_STATUS_LOOP_DETECTED,
        not_extended                  = D_HTTP_STATUS_NOT_EXTENDED,
        network_authentication_required =
        D_HTTP_STATUS_NETWORK_AUTHENTICATION_REQUIRED
    };
};

// 1.1.4
// DHttpStatusClass
//   enum: a status code's class.
struct DHttpStatusClass
{
    enum value
    {
        none          = D_HTTP_STATUS_CLASS_NONE,
        informational = D_HTTP_STATUS_CLASS_INFORMATIONAL,
        successful    = D_HTTP_STATUS_CLASS_SUCCESSFUL,
        redirection   = D_HTTP_STATUS_CLASS_REDIRECTION,
        client_error  = D_HTTP_STATUS_CLASS_CLIENT_ERROR,
        server_error  = D_HTTP_STATUS_CLASS_SERVER_ERROR
    };
};

// 1.1.5
// DHttpError
//   enum: why HTTP text was refused.
struct DHttpError
{
    enum value
    {
        none                = D_HTTP_OK,
        invalid_argument    = D_HTTP_ERROR_INVALID_ARGUMENT,
        method              = D_HTTP_ERROR_METHOD,
        version             = D_HTTP_ERROR_VERSION,
        status              = D_HTTP_ERROR_STATUS,
        field_name          = D_HTTP_ERROR_FIELD_NAME,
        field_value         = D_HTTP_ERROR_FIELD_VALUE,
        incomplete          = D_HTTP_ERROR_INCOMPLETE,
        start_line          = D_HTTP_ERROR_START_LINE,
        start_line_too_long = D_HTTP_ERROR_START_LINE_TOO_LONG,
        head_too_large      = D_HTTP_ERROR_HEAD_TOO_LARGE,
        line_ending         = D_HTTP_ERROR_LINE_ENDING,
        obs_fold            = D_HTTP_ERROR_OBS_FOLD,
        too_many_fields     = D_HTTP_ERROR_TOO_MANY_FIELDS,
        target              = D_HTTP_ERROR_TARGET,
        host                = D_HTTP_ERROR_HOST
    };
};

// 1.2    Conversions
//------------------------------------------------------------------------------
// to_c / from_c - the same values under the other language's names; the
// enumerators are defined as each other, so these are casts
/**
 * @brief A method under its C name.
 *
 * @param[in] _method  the method.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_http_method
to_c(
    DHttpMethod::value _method
) D_NOEXCEPT
{
    return static_cast<dj_http_method>(_method);
}

/**
 * @brief A C method under its C++ name.
 *
 * @param[in] _method  the method.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DHttpMethod::value
from_c(
    dj_http_method _method
) D_NOEXCEPT
{
    return static_cast<DHttpMethod::value>(_method);
}

/**
 * @brief A version under its C name.
 *
 * @param[in] _version  the version.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_http_version
to_c(
    DHttpVersion::value _version
) D_NOEXCEPT
{
    return static_cast<dj_http_version>(_version);
}

/**
 * @brief A C version under its C++ name.
 *
 * @param[in] _version  the version.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DHttpVersion::value
from_c(
    dj_http_version _version
) D_NOEXCEPT
{
    return static_cast<DHttpVersion::value>(_version);
}

/**
 * @brief A status class under its C name.
 *
 * @param[in] _class  the class.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_http_status_class
to_c(
    DHttpStatusClass::value _class
) D_NOEXCEPT
{
    return static_cast<dj_http_status_class>(_class);
}

/**
 * @brief A C status class under its C++ name.
 *
 * @param[in] _class  the class.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DHttpStatusClass::value
from_c(
    dj_http_status_class _class
) D_NOEXCEPT
{
    return static_cast<DHttpStatusClass::value>(_class);
}

/**
 * @brief An HTTP error under its C name.
 *
 * @param[in] _error  the error.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_http_error
to_c(
    DHttpError::value _error
) D_NOEXCEPT
{
    return static_cast<dj_http_error>(_error);
}

/**
 * @brief A C HTTP error under its C++ name.
 *
 * @param[in] _error  the error.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DHttpError::value
from_c(
    dj_http_error _error
) D_NOEXCEPT
{
    return static_cast<DHttpError::value>(_error);
}

NS_INTERNAL

    /**
     * @brief A C view of a string's characters.
     *
     * @param[in] _text  the string.
     * @return the view, valid while `_text` is unchanged.
     */
    D_NODISCARD inline
    ::dj_pack_text
    http_pack(
        const std::string& _text
    ) D_NOEXCEPT
    {
        const ::dj_pack_text text = { _text.data(),
                                     _text.size() };

        return text;
    }

    /**
     * @brief A status int as the C foundation takes it.
     *
     * @param[in] _status  the status.
     * @return the status; 0, which is no status code either, for a negative
     *         one.
     */
    D_NODISCARD inline
    unsigned int
    http_code(
        int _status
    ) D_NOEXCEPT
    {
        return (_status < 0) ? 0u
                             : static_cast<unsigned int>(_status);
    }

NS_END  // internal


//==============================================================================
// 2.  NAMES
//==============================================================================
// http.h's literals as constexpr constants.

// 2.1    Field names
//------------------------------------------------------------------------------
// 2.1.1
// http_field
//   namespace: the canonical spellings of common field names.
D_NAMESPACE(http_field)

    D_CONSTEXPR const char* const accept         = D_HTTP_FIELD_ACCEPT;
    D_CONSTEXPR const char* const accept_encoding =
                                      D_HTTP_FIELD_ACCEPT_ENCODING;
    D_CONSTEXPR const char* const authorization  = D_HTTP_FIELD_AUTHORIZATION;
    D_CONSTEXPR const char* const cache_control  = D_HTTP_FIELD_CACHE_CONTROL;
    D_CONSTEXPR const char* const connection     = D_HTTP_FIELD_CONNECTION;
    D_CONSTEXPR const char* const content_encoding =
                                      D_HTTP_FIELD_CONTENT_ENCODING;
    D_CONSTEXPR const char* const content_length = D_HTTP_FIELD_CONTENT_LENGTH;
    D_CONSTEXPR const char* const content_type   = D_HTTP_FIELD_CONTENT_TYPE;
    D_CONSTEXPR const char* const cookie         = D_HTTP_FIELD_COOKIE;
    D_CONSTEXPR const char* const date           = D_HTTP_FIELD_DATE;
    D_CONSTEXPR const char* const expect         = D_HTTP_FIELD_EXPECT;
    D_CONSTEXPR const char* const host           = D_HTTP_FIELD_HOST;
    D_CONSTEXPR const char* const location       = D_HTTP_FIELD_LOCATION;
    D_CONSTEXPR const char* const proxy_authenticate =
                                      D_HTTP_FIELD_PROXY_AUTHENTICATE;
    D_CONSTEXPR const char* const proxy_authorization =
                                      D_HTTP_FIELD_PROXY_AUTHORIZATION;
    D_CONSTEXPR const char* const retry_after    = D_HTTP_FIELD_RETRY_AFTER;
    D_CONSTEXPR const char* const server         = D_HTTP_FIELD_SERVER;
    D_CONSTEXPR const char* const set_cookie     = D_HTTP_FIELD_SET_COOKIE;
    D_CONSTEXPR const char* const te             = D_HTTP_FIELD_TE;
    D_CONSTEXPR const char* const trailer        = D_HTTP_FIELD_TRAILER;
    D_CONSTEXPR const char* const transfer_encoding =
                                      D_HTTP_FIELD_TRANSFER_ENCODING;
    D_CONSTEXPR const char* const upgrade        = D_HTTP_FIELD_UPGRADE;
    D_CONSTEXPR const char* const user_agent     = D_HTTP_FIELD_USER_AGENT;
    D_CONSTEXPR const char* const www_authenticate =
                                      D_HTTP_FIELD_WWW_AUTHENTICATE;

NS_END  // http_field

// 2.2    Media types
//------------------------------------------------------------------------------
// 2.2.1
// http_media
//   namespace: common media types.
D_NAMESPACE(http_media)

    D_CONSTEXPR const char* const json         = D_HTTP_MEDIA_JSON;
    D_CONSTEXPR const char* const octet_stream = D_HTTP_MEDIA_OCTET_STREAM;
    D_CONSTEXPR const char* const form_urlencoded =
                                      D_HTTP_MEDIA_FORM_URLENCODED;
    D_CONSTEXPR const char* const multipart_form_data =
                                      D_HTTP_MEDIA_MULTIPART_FORM_DATA;
    D_CONSTEXPR const char* const xml          = D_HTTP_MEDIA_XML;
    D_CONSTEXPR const char* const text_plain   = D_HTTP_MEDIA_TEXT_PLAIN;
    D_CONSTEXPR const char* const text_html    = D_HTTP_MEDIA_TEXT_HTML;
    D_CONSTEXPR const char* const event_stream = D_HTTP_MEDIA_EVENT_STREAM;

NS_END  // http_media


//==============================================================================
// 3.  OPERATIONS
//==============================================================================
// each a thin call into the C foundation.

// 3.1    Methods
//------------------------------------------------------------------------------
/**
 * @brief A method's name.
 *
 * @param[in] _method  the method.
 * @return the name, such as "GET"; NULL for other.
 */
D_NODISCARD inline
const char*
http_method_name(
    DHttpMethod::value _method
) D_NOEXCEPT
{
    return ::d_http_method_name(to_c(_method));
}

/**
 * @brief Whether a method is safe, as RFC 9110 defines it.
 *
 * @param[in] _method  the method.
 * @return true for GET, HEAD, OPTIONS and TRACE; false otherwise, other
 *         included.
 */
D_NODISCARD inline
bool
http_method_is_safe(
    DHttpMethod::value _method
) D_NOEXCEPT
{
    return ::d_http_method_is_safe(to_c(_method));
}

/**
 * @brief Whether a method is idempotent, as RFC 9110 defines it.
 *
 * @param[in] _method  the method.
 * @return true for the safe methods, PUT and DELETE; false otherwise, other
 *         included.
 */
D_NODISCARD inline
bool
http_method_is_idempotent(
    DHttpMethod::value _method
) D_NOEXCEPT
{
    return ::d_http_method_is_idempotent(to_c(_method));
}

/**
 * @brief Recognizes a method name, which is case-sensitive.
 *
 * @param[in]  _text  the name.
 * @param[out] _out   receives the method, other for an extension method;
 *                    untouched on failure.
 * @return DHttpError::none, or DHttpError::method when the text is not a
 *         token.
 */
D_NODISCARD inline
DHttpError::value
parse_http_method(
    const std::string&  _text,
    DHttpMethod::value& _out
) D_NOEXCEPT
{
    ::dj_http_method         method = D_HTTP_METHOD_OTHER;
    const DHttpError::value found = from_c(::d_http_method_parse(
                                                 internal::http_pack(_text),
                                                 &method));

    // only a recognized method is written out
    if (found == DHttpError::none)
    {
        _out = from_c(method);
    }

    return found;
}

// 3.2    Versions
//------------------------------------------------------------------------------
/**
 * @brief A version's name.
 *
 * @param[in] _version  the version.
 * @return the name, such as "HTTP/1.1"; NULL for unknown.
 */
D_NODISCARD inline
const char*
http_version_name(
    DHttpVersion::value _version
) D_NOEXCEPT
{
    return ::d_http_version_name(to_c(_version));
}

/**
 * @brief Recognizes an HTTP/1.x version as a start line writes it; a higher
 *        1.x minor version is taken as 1.1.
 *
 * @param[in]  _text  the version.
 * @param[out] _out   receives the version; untouched on failure.
 * @return DHttpError::none, or DHttpError::version for any other text.
 */
D_NODISCARD inline
DHttpError::value
parse_http_version(
    const std::string&   _text,
    DHttpVersion::value& _out
) D_NOEXCEPT
{
    ::dj_http_version        version = D_HTTP_VERSION_UNKNOWN;
    const DHttpError::value found = from_c(::d_http_version_parse(
                                                 internal::http_pack(_text),
                                                 &version));

    // only a recognized version is written out
    if (found == DHttpError::none)
    {
        _out = from_c(version);
    }

    return found;
}

// 3.3    Status codes
//------------------------------------------------------------------------------
// each takes a status int, or an http_status: validity (100 to 599), class,
// the registered reason phrase ("" if none, never null), whether a
// response may carry content, and whether it is one a client may follow
/**
 * @brief Whether a status is valid.
 *
 * @param[in] _status  the status.
 * @return true from 100 to 599.
 */
D_NODISCARD inline
bool
http_status_is_valid(
    int _status
) D_NOEXCEPT
{
    return ::d_http_status_is_valid(internal::http_code(_status));
}

/**
 * @brief The class a status falls in.
 *
 * @param[in] _status  the status.
 * @return the class; none for an invalid status.
 */
D_NODISCARD inline
DHttpStatusClass::value
http_status_class_of(
    int _status
) D_NOEXCEPT
{
    return from_c(::d_http_status_class_of(internal::http_code(_status)));
}

/**
 * @brief The class a status falls in.
 *
 * @param[in] _status  the status.
 * @return the class.
 */
D_NODISCARD inline
DHttpStatusClass::value
http_status_class_of(
    DHttpStatus::value _status
) D_NOEXCEPT
{
    return http_status_class_of(static_cast<int>(_status));
}

/**
 * @brief A status's registered reason phrase.
 *
 * @param[in] _status  the status.
 * @return the phrase; "" for none, never NULL.
 */
D_NODISCARD inline
const char*
http_status_reason(
    int _status
) D_NOEXCEPT
{
    return ::d_http_status_reason(internal::http_code(_status));
}

/**
 * @brief A status's registered reason phrase.
 *
 * @param[in] _status  the status.
 * @return the phrase; "" for none, never NULL.
 */
D_NODISCARD inline
const char*
http_status_reason(
    DHttpStatus::value _status
) D_NOEXCEPT
{
    return http_status_reason(static_cast<int>(_status));
}

/**
 * @brief Whether a response with this status may carry content.
 *
 * @param[in] _status  the status.
 * @return false for 1xx, 204, 304 and a number that is no status code; true
 *         otherwise.
 */
D_NODISCARD inline
bool
http_status_allows_content(
    int _status
) D_NOEXCEPT
{
    return ::d_http_status_allows_content(internal::http_code(_status));
}

/**
 * @brief Whether a response with this status may carry content.
 *
 * @param[in] _status  the status.
 * @return false for 1xx, 204 and 304; true otherwise.
 */
D_NODISCARD inline
bool
http_status_allows_content(
    DHttpStatus::value _status
) D_NOEXCEPT
{
    return http_status_allows_content(static_cast<int>(_status));
}

/**
 * @brief Whether a status is a redirect a client may follow.
 *
 * @param[in] _status  the status.
 * @return true for 301, 302, 303, 307 and 308.
 */
D_NODISCARD inline
bool
http_status_is_redirect(
    int _status
) D_NOEXCEPT
{
    return ::d_http_status_is_redirect(internal::http_code(_status));
}

/**
 * @brief Whether a status is a redirect a client may follow.
 *
 * @param[in] _status  the status.
 * @return true for 301, 302, 303, 307 and 308.
 */
D_NODISCARD inline
bool
http_status_is_redirect(
    DHttpStatus::value _status
) D_NOEXCEPT
{
    return http_status_is_redirect(static_cast<int>(_status));
}

/**
 * @brief Recognizes a status code as a status line writes it: exactly three
 *        digits, from 100 to 599.
 *
 * @param[in]  _text  the digits.
 * @param[out] _out   receives the code; untouched on failure.
 * @return DHttpError::none, or DHttpError::status.
 */
D_NODISCARD inline
DHttpError::value
parse_http_status(
    const std::string& _text,
    int&               _out
) D_NOEXCEPT
{
    unsigned int            status = 0u;
    const DHttpError::value found  = from_c(::d_http_status_parse(
                                                  internal::http_pack(_text),
                                                  &status));

    // only a recognized code is written out
    if (found == DHttpError::none)
    {
        _out = static_cast<int>(status);
    }

    return found;
}

// 3.4    Field syntax
//------------------------------------------------------------------------------
// token and field-value syntax (RFC 9110, 5.6.2 and 5.5); a value holding a
// NUL is refused, as C++ strings may hold one; trimming drops the SP and
// HTAB at both ends; field names compare without ASCII case
/**
 * @brief Whether a string is a token, as RFC 9110 5.6.2 defines one.
 *
 * @param[in] _text  the string.
 * @return true for one or more tchar; false otherwise.
 */
D_NODISCARD inline
bool
http_is_token(
    const std::string& _text
) D_NOEXCEPT
{
    return ::d_http_is_token(internal::http_pack(_text));
}

/**
 * @brief Whether a string is a field value, as RFC 9110 5.5 defines one.
 *
 * @param[in] _text  the string.
 * @return true when it is; false for one holding a NUL, as a C++ string may.
 */
D_NODISCARD inline
bool
http_is_field_value(
    const std::string& _text
) D_NOEXCEPT
{
    return ::d_http_is_field_value(internal::http_pack(_text));
}

/**
 * @brief A string without the SP and HTAB at both ends.
 *
 * @param[in] _text  the string.
 * @return the trimmed copy.
 */
D_NODISCARD inline
std::string
http_trim_whitespace(
    const std::string& _text
)
{
    const ::dj_pack_text trimmed = ::d_http_trim_whitespace(
                                         internal::http_pack(_text));

    return std::string(trimmed.data,
                       trimmed.length);
}

/**
 * @brief Whether two field names are equal, compared without ASCII case.
 *
 * @param[in] _name   one name.
 * @param[in] _other  the other.
 * @return true when they are.
 */
D_NODISCARD inline
bool
http_field_name_equal(
    const std::string& _name,
    const std::string& _other
) D_NOEXCEPT
{
    return ::d_http_field_name_equal(internal::http_pack(_name),
                                     internal::http_pack(_other));
}

// 3.5    Errors
//------------------------------------------------------------------------------
/**
 * @brief A short phrase for an error, for messages.
 *
 * @param[in] _error  the error.
 * @return the phrase; never NULL.
 */
D_NODISCARD inline
const char*
http_error_name(
    DHttpError::value _error
) D_NOEXCEPT
{
    return ::d_http_error_name(to_c(_error));
}

/**
 * @brief The DIoError an error maps to, by the rules net.h gives with
 *        dj_net_error.
 *
 * @param[in] _error  the error.
 * @return the DIoError.
 */
D_NODISCARD inline
DIoError::value
http_error_to_net(
    DHttpError::value _error
) D_NOEXCEPT
{
    return from_c(::d_http_error_to_net(to_c(_error)));
}


//==============================================================================
// 4.  MESSAGES
//==============================================================================
// transport errors; names and classes of methods, versions and status codes;
// header lists; and the neutral request and response a client sends and
// receives.

// 4.1    Transport errors
//------------------------------------------------------------------------------
// 4.1.1
// DTransportError
//   enum: a library-neutral classification of transport-level failures, onto
// which each backend maps its native error codes so higher layers can reason
// about failures without depending on any specific client library.
struct DTransportError
{
    enum value
    {
        none = 0,
        unsupported_protocol,
        malformed_url,
        could_not_resolve_host,
        could_not_connect,
        timed_out,
        tls_error,
        too_many_redirects,
        write_error,
        read_error,
        canceled,
        out_of_memory,
        unknown
    };
};

// 4.1.2
/**
 * @brief A short, readable label for a transport error.
 *
 * @param[in] _error  the error.
 * @return the label; "unknown error" for a value it does not name.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
const char*
to_string(
    DTransportError::value _error
)
{
    // each transport error by its name, as a message would read it
    switch (_error)
    {
        case DTransportError::none:
            return "none";
        case DTransportError::unsupported_protocol:
            return "unsupported protocol";
        case DTransportError::malformed_url:
            return "malformed URL";
        case DTransportError::could_not_resolve_host:
            return "could not resolve host";
        case DTransportError::could_not_connect:
            return "could not connect";
        case DTransportError::timed_out:
            return "timed out";
        case DTransportError::tls_error:
            return "TLS error";
        case DTransportError::too_many_redirects:
            return "too many redirects";
        case DTransportError::write_error:
            return "write error";
        case DTransportError::read_error:
            return "read error";
        case DTransportError::canceled:
            return "canceled";
        case DTransportError::out_of_memory:
            return "out of memory";
        case DTransportError::unknown:
            return "unknown error";
    }

    return "unknown error";
}

// 4.2    Methods, versions and status codes
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief A method's canonical upper-case wire token.
 *
 * @param[in] _method  the method.
 * @return the token, such as "GET"; "" for other.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
const char*
to_string(
    net::DHttpMethod::value _method
)
{
    // each method by its token, as a request line spells it
    switch (_method)
    {
        case net::DHttpMethod::get:     return "GET";
        case net::DHttpMethod::head:    return "HEAD";
        case net::DHttpMethod::post:    return "POST";
        case net::DHttpMethod::put:     return "PUT";
        case net::DHttpMethod::delete_: return "DELETE";
        case net::DHttpMethod::patch:   return "PATCH";
        case net::DHttpMethod::options: return "OPTIONS";
        case net::DHttpMethod::trace:   return "TRACE";
        case net::DHttpMethod::connect: return "CONNECT";
        case net::DHttpMethod::other:   return "";
    }

    return "";
}

// 4.2.2
/**
 * @brief The HTTP version's token.
 *
 * @param[in] _version  the version.
 * @return the token, such as "HTTP/1.1"; "" when unknown.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
const char*
to_string(
    net::DHttpVersion::value _version
)
{
    // each version by its token, as a status line spells it
    switch (_version)
    {
        case net::DHttpVersion::http_1_0: return "HTTP/1.0";
        case net::DHttpVersion::http_1_1: return "HTTP/1.1";
        case net::DHttpVersion::http_2:   return "HTTP/2";
        case net::DHttpVersion::http_3:   return "HTTP/3";
        case net::DHttpVersion::unknown:  return "";
    }

    return "";
}

// 4.2.3
/**
 * @brief Maps a method token, compared without case, to a DHttpMethod.
 *
 * @param[in]  _token  the token.
 * @param[out] _out    receives the method; unchanged when the token is not one.
 * @return true when the token named a method; false otherwise.
 */
D_NODISCARD inline
bool
method_from_string(
    const std::string&       _token,
    net::DHttpMethod::value& _out
)
{
    static const struct
    {
        const char*             token;
        net::DHttpMethod::value method;
    } methods[] =
    {
        { "GET",     net::DHttpMethod::get     },
        { "HEAD",    net::DHttpMethod::head    },
        { "POST",    net::DHttpMethod::post    },
        { "PUT",     net::DHttpMethod::put     },
        { "DELETE",  net::DHttpMethod::delete_ },
        { "PATCH",   net::DHttpMethod::patch   },
        { "OPTIONS", net::DHttpMethod::options },
        { "TRACE",   net::DHttpMethod::trace   },
        { "CONNECT", net::DHttpMethod::connect }
    };
    const ::dj_pack_text token = { _token.data(),
                                  _token.size() };

    // the first token that matches names the method
    for (std::size_t i = 0; i < (sizeof(methods) / sizeof(methods[0])); ++i)
    {
        if (::d_net_ascii_ieq_cstr(token,
                                   methods[i].token))
        {
            _out = methods[i].method;

            return true;
        }
    }

    return false;
}

// 4.2.4
/**
 * @brief Whether a status code is 1xx: the request was received, and goes on.
 *
 * @param[in] _code  the code.
 * @return true from 100 to 199.
 */
D_NODISCARD inline D_CONSTEXPR
bool
is_informational(
    int _code
)
{
    return ( (_code >= 100) &&
             (_code < 200) );
}

// 4.2.5
/**
 * @brief Whether a status code is 2xx: the request was received and accepted.
 *
 * @param[in] _code  the code.
 * @return true from 200 to 299.
 */
D_NODISCARD inline D_CONSTEXPR
bool
is_success(
    int _code
)
{
    return ( (_code >= 200) &&
             (_code < 300) );
}

// 4.2.6
/**
 * @brief Whether a status code is 3xx: further action is needed to complete the
 *        request.
 *
 * @param[in] _code  the code.
 * @return true from 300 to 399.
 */
D_NODISCARD inline D_CONSTEXPR
bool
is_redirection(
    int _code
)
{
    return ( (_code >= 300) &&
             (_code < 400) );
}

// 4.2.7
/**
 * @brief Whether a status code is 4xx: the request has bad syntax or cannot be
 *        fulfilled.
 *
 * @param[in] _code  the code.
 * @return true from 400 to 499.
 */
D_NODISCARD inline D_CONSTEXPR
bool
is_client_error(
    int _code
)
{
    return ( (_code >= 400) &&
             (_code < 500) );
}

// 4.2.8
/**
 * @brief Whether a status code is 5xx: the server failed to fulfil a valid
 *        request.
 *
 * @param[in] _code  the code.
 * @return true from 500 to 599.
 */
D_NODISCARD inline D_CONSTEXPR
bool
is_server_error(
    int _code
)
{
    return ( (_code >= 500) &&
             (_code < 600) );
}

// 4.2.9
/**
 * @brief Whether a status code is a client or server error.
 *
 * @param[in] _code  the code.
 * @return true from 400 to 599.
 */
D_NODISCARD inline D_CONSTEXPR
bool
is_error(
    int _code
)
{
    return ( (_code >= 400) &&
             (_code < 600) );
}

// 4.2.10
/**
 * @brief The class a status code falls into.
 *
 * @param[in] _code  the code.
 * @return the class; none for a code outside 100 to 599.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
net::DHttpStatusClass::value
classify(
    int _code
)
{
    if (is_informational(_code))
    {
        return net::DHttpStatusClass::informational;
    }

    if (is_success(_code))
    {
        return net::DHttpStatusClass::successful;
    }

    if (is_redirection(_code))
    {
        return net::DHttpStatusClass::redirection;
    }

    if (is_client_error(_code))
    {
        return net::DHttpStatusClass::client_error;
    }

    if (is_server_error(_code))
    {
        return net::DHttpStatusClass::server_error;
    }

    return net::DHttpStatusClass::none;
}

// 4.2.11
/**
 * @brief A status code's standard reason phrase.
 *
 * @param[in] _code  the code.
 * @return the phrase, such as "Not Found" for 404; "" for a code without one
 *         here.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
const char*
reason_phrase(
    int _code
)
{
    switch (_code)
    {
        case 100: return "Continue";
        case 101: return "Switching Protocols";
        case 200: return "OK";
        case 201: return "Created";
        case 202: return "Accepted";
        case 204: return "No Content";
        case 206: return "Partial Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 303: return "See Other";
        case 304: return "Not Modified";
        case 307: return "Temporary Redirect";
        case 308: return "Permanent Redirect";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 406: return "Not Acceptable";
        case 408: return "Request Timeout";
        case 409: return "Conflict";
        case 410: return "Gone";
        case 411: return "Length Required";
        case 413: return "Payload Too Large";
        case 414: return "URI Too Long";
        case 415: return "Unsupported Media Type";
        case 418: return "I'm a Teapot";
        case 422: return "Unprocessable Entity";
        case 429: return "Too Many Requests";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 502: return "Bad Gateway";
        case 503: return "Service Unavailable";
        case 504: return "Gateway Timeout";
        case 505: return "HTTP Version Not Supported";
        default:  return "";
    }
}

// 4.2.12
/**
 * @brief A status's standard reason phrase.
 *
 * @param[in] _status  the status.
 * @return the phrase; "" for a code without one here.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
const char*
reason_phrase(
    net::DHttpStatus::value _status
)
{
    return reason_phrase(static_cast<int>(_status));
}

// 4.3    Headers
//------------------------------------------------------------------------------
// 4.3.1
// DHeaderField
//   type: a single HTTP header as an ordered (name, value) pair. Field names
// are case-insensitive on the wire; the lookup helpers below honor that.
typedef std::pair<std::string, std::string> DHeaderField;

// 4.3.2
// DHeaderList
//   type: an ordered collection of header fields (duplicates permitted, as the
// protocol allows).
typedef std::vector<DHeaderField> DHeaderList;

// 4.3.3
// DHeaders
//   type: convenience alias for DHeaderList.
typedef DHeaderList DHeaders;

// 4.3.4
/**
 * @brief The first field whose name matches, compared without ASCII case.
 *
 * @param[in] _headers  the fields.
 * @param[in] _name     the name.
 * @return the field; NULL when there is none.
 */
D_NODISCARD inline
const DHeaderField*
find_header(
    const DHeaderList& _headers,
    const std::string& _name
)
{
    // linear scan honoring case-insensitive field names
    for (std::size_t i = 0; i < _headers.size(); ++i)
    {
        // the first match is the one
        if (::djinterp::net::http_field_name_equal(_headers[i].first,
                                                   _name))
        {
            return &_headers[i];
        }
    }

    return D_NULLPTR;
}

// 4.3.5
/**
 * @brief Whether a field of the name is present, compared without ASCII case.
 *
 * @param[in] _headers  the fields.
 * @param[in] _name     the name.
 * @return true when one is.
 */
D_NODISCARD inline
bool
has_header(
    const DHeaderList& _headers,
    const std::string& _name
)
{
    return (find_header(_headers,
                        _name) != D_NULLPTR);
}

// 4.3.6
/**
 * @brief The value of the first field of the name, compared without ASCII case.
 *
 * @param[in] _headers   the fields.
 * @param[in] _name      the name.
 * @param[in] _fallback  what to give when there is none.
 * @return the field's value; `_fallback` when there is none.
 */
D_NODISCARD inline
std::string
header_value(
    const DHeaderList& _headers,
    const std::string& _name,
    const std::string& _fallback = std::string()
)
{
    const DHeaderField* field = find_header(_headers,
                                            _name);

    return field ? field->second : _fallback;
}

// 4.3.7
/**
 * @brief Sets a field: replaces the first field of the name, compared without
 *        ASCII case, in place, or appends one when there is none.
 *
 * @param[in,out] _headers  the fields.
 * @param[in]     _name     the name.
 * @param[in]     _value    the value.
 */
inline
void
set_header(
    DHeaderList&       _headers,
    const std::string& _name,
    const std::string& _value
)
{
    // replace the first case-insensitive match, if any
    for (std::size_t i = 0; i < _headers.size(); ++i)
    {
        // the first match takes the value
        if (::djinterp::net::http_field_name_equal(_headers[i].first,
                                                   _name))
        {
            _headers[i].second = _value;

            return;
        }
    }

    // no existing field - append
    _headers.push_back(DHeaderField(_name,
                                    _value));

    return;
}

// 4.4    Requests and responses
//------------------------------------------------------------------------------
// 4.4.1
// D_NET_HTTP_DEFAULT_USER_AGENT
//   macro: the User-Agent net's HTTP clients advertise unless told
// otherwise; pre-define it to change it.
#ifndef D_NET_HTTP_DEFAULT_USER_AGENT
    #define D_NET_HTTP_DEFAULT_USER_AGENT "djinterp-net/" D_NET_VERSION_STRING
#endif  // D_NET_HTTP_DEFAULT_USER_AGENT

// 4.4.2
// DRequest
//   struct: a library-neutral HTTP request. Backends translate it into their
// own native calls; higher layers populate it without knowing the backend.
struct DRequest
{
    /**
     * @brief Makes a GET of no url, with no fields and no body, preferring no
     *        HTTP version.
     */
    DRequest()
        : method(net::DHttpMethod::get),
          url(),
          headers(),
          body(),
          preferred_version(net::DHttpVersion::unknown)
    {}

    /**
     * @brief Sets a field on this request, replacing the first of the name or
     *        appending one.
     *
     * @param[in] _name   the name.
     * @param[in] _value  the value.
     * @return *this, for chaining.
     */
    DRequest& set_header(
        const std::string& _name,
        const std::string& _value
    )
    {
        ::djinterp::net::set_header(headers,
                                    _name,
                                    _value);

        return *this;
    }

    /**
     * @brief The value of one of this request's fields.
     *
     * @param[in] _name      the name, compared without ASCII case.
     * @param[in] _fallback  what to give when there is none.
     * @return the field's value; `_fallback` when there is none.
     */
    D_NODISCARD
    std::string header(
        const std::string& _name,
        const std::string& _fallback = std::string()
    ) const
    {
        return header_value(headers,
                            _name,
                            _fallback);
    }

    net::DHttpMethod::value  method;
    std::string              url;
    DHeaderList              headers;
    std::string              body;
    net::DHttpVersion::value preferred_version;
};

// 4.4.3
// DResponse
//   struct: a library-neutral HTTP response, as filled in by a backend.
// `status` is the HTTP status code (0 when the exchange never produced one);
// `version` the HTTP version it came in (unknown when none came, or the
// backend can't say); `error` records any transport-level failure in
// neutral terms.
struct DResponse
{
    /**
     * @brief Makes an empty response: status 0, the version unknown, no fields,
     *        no body, no transport error.
     */
    DResponse()
        : status(0),
          version(DHttpVersion::unknown),
          headers(),
          body(),
          error(DTransportError::none)
    {}

    /**
     * @brief Whether the status is 2xx.
     *
     * @return true when it is.
     */
    D_NODISCARD
    bool ok() const
    {
        return is_success(status);
    }

    /**
     * @brief The class of the response's status.
     *
     * @return the class.
     */
    D_NODISCARD
    net::DHttpStatusClass::value category() const
    {
        return classify(status);
    }

    /**
     * @brief The value of one of this response's fields.
     *
     * @param[in] _name      the name, compared without ASCII case.
     * @param[in] _fallback  what to give when there is none.
     * @return the field's value; `_fallback` when there is none.
     */
    D_NODISCARD
    std::string header(
        const std::string& _name,
        const std::string& _fallback = std::string()
    ) const
    {
        return header_value(headers,
                            _name,
                            _fallback);
    }

    int                    status;
    DHttpVersion::value    version;
    DHeaderList            headers;
    std::string            body;
    DTransportError::value error;
};

NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_HTTP_HPP
