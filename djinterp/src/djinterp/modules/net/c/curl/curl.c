/*******************************************************************************
* djinterp [net]                                                          curl.c
*
*   Definitions for curl.h: the libcurl binding, over libcurl's easy
* interface, one handle per transfer.
*   Four mechanisms carry it. A write callback is always installed, because
* libcurl without one writes the body to stdout; a sink without a body
* callback discards instead. The header callback parses each field as the
* C++ layer always has - split at the first colon, the value's blanks
* trimmed - and skips status lines by their "HTTP/" prefix, which no field
* name can begin with. Request header fields are checked for colons and line
* breaks before libcurl sees them, so no field can smuggle in another. And
* CURLOPT_NOSIGNAL is always set, so libcurl never installs a SIGALRM
* handler for its timeouts, which a multi-threaded program cannot survive.
*   Everything that needs libcurl is selected per function: a build without
* it gets stubs reporting D_CURL_ERROR_UNSUPPORTED, after the same argument
* checks, so the two builds agree on every call that libcurl never sees.
*   An HTTP version is asked for only when the options name one, so DEFAULT
* leaves libcurl's choice untouched; one the headers predate fails as an
* unsupported protocol, as libcurl fails one it lacks.
*
*
* path:      /src/djinterp/modules/net/c/curl/curl.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.10
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/curl/curl.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // malloc, free
#include <string.h>   // memchr, memcpy, strcmp, strncmp
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/net/config/c/curl/cfg_curl.h"  // D_INTERNAL_CURL
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // d_net_ascii_trim
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_line.h"  // d_net_line_chomp
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t,
                                                             // SIZE_MAX

#if (D_INTERNAL_CURL == 1)
    // libcurl
    #include <curl/curl.h>  // CURL, curl_easy_*, curl_slist_*
#endif  // D_INTERNAL_CURL


/*
d_curl_error_string
  A switch over every status; the default catches values the enum does not
list.
*/
const char*
d_curl_error_string(
    enum dj_curl_error _error
)
{
    switch (_error)
    {
        case D_CURL_OK:
            return "ok";

        case D_CURL_ERROR_INVALID_ARGUMENT:
            return "invalid argument";

        case D_CURL_ERROR_UNSUPPORTED:
            return "unsupported";

        case D_CURL_ERROR_UNSUPPORTED_PROTOCOL:
            return "unsupported protocol";

        case D_CURL_ERROR_URL_MALFORMED:
            return "malformed URL";

        case D_CURL_ERROR_RESOLVE:
            return "could not resolve host";

        case D_CURL_ERROR_CONNECT:
            return "could not connect";

        case D_CURL_ERROR_TIMED_OUT:
            return "timed out";

        case D_CURL_ERROR_TLS:
            return "TLS error";

        case D_CURL_ERROR_TOO_MANY_REDIRECTS:
            return "too many redirects";

        case D_CURL_ERROR_SINK:
            return "write error";

        case D_CURL_ERROR_SOURCE:
            return "read error";

        case D_CURL_ERROR_CANCELED:
            return "canceled";

        case D_CURL_ERROR_OUT_OF_MEMORY:
            return "out of memory";

        case D_CURL_ERROR_UNKNOWN:
            return "unknown";

        default:
            return "invalid status";
    }
}

/*
d_curl_error_to_net
  One case per enumerator and no default, so the compiler reports a missing
case; the groups follow net.h's rules. A value outside the enum is UNKNOWN.
*/
enum dj_net_error
d_curl_error_to_net(
    enum dj_curl_error _error
)
{
    switch (_error)
    {
        case D_CURL_OK:
            return D_NET_OK;
        case D_CURL_ERROR_INVALID_ARGUMENT:
            return D_NET_ERROR_INVALID_ARGUMENT;
        case D_CURL_ERROR_TLS:
            return D_NET_ERROR_PROTOCOL;
        case D_CURL_ERROR_UNSUPPORTED_PROTOCOL:
            return D_NET_ERROR_UNSUPPORTED;
        case D_CURL_ERROR_URL_MALFORMED:
            return D_NET_ERROR_ADDRESS_INVALID;
        case D_CURL_ERROR_RESOLVE:
            return D_NET_ERROR_HOST_NOT_FOUND;
        case D_CURL_ERROR_CONNECT:
            return D_NET_ERROR_CONNECTION_REFUSED;
        case D_CURL_ERROR_TIMED_OUT:
            return D_NET_ERROR_TIMED_OUT;
        case D_CURL_ERROR_OUT_OF_MEMORY:
            return D_NET_ERROR_OUT_OF_MEMORY;
        case D_CURL_ERROR_UNSUPPORTED:
        case D_CURL_ERROR_TOO_MANY_REDIRECTS:
        case D_CURL_ERROR_SINK:
        case D_CURL_ERROR_SOURCE:
        case D_CURL_ERROR_CANCELED:
        case D_CURL_ERROR_UNKNOWN:
            return D_NET_ERROR_UNKNOWN;
    }

    return D_NET_ERROR_UNKNOWN;
}

/*
d_curl_options_init
  The defaults curl.h lists, each assigned explicitly.
*/
void
d_curl_options_init(
    struct dj_curl_options* _options
)
{
    // nothing to fill
    if (_options == NULL)
    {
        return;
    }

    _options->timeout_ms         = 0;
    _options->connect_timeout_ms = 0;
    _options->follow_redirects   = true;
    _options->max_redirects      = D_CURL_MAX_REDIRECTS_DEFAULT;
    _options->verify_tls         = true;
    _options->verbose            = false;
    _options->accept_encoding    = "";
    _options->user_agent         = NULL;
    _options->proxy              = NULL;
    _options->http_version       = D_CURL_HTTP_DEFAULT;

    return;
}

/**
 * @brief Whether a span is well-formed: its pointer set, or its length zero.
 *
 * @param[in] _data    the span's bytes.
 * @param[in] _length  its length.
 * @return true if it is; false otherwise.
 */
static
bool
d_internal_curl_span_ok(
    const void* _data,
    size_t      _length
)
{
    return ( (_data != NULL) ||
             (_length == 0) );
}

/**
 * @brief Whether a text holds none of the banned bytes, nor a NUL.
 *
 * @param[in] _text    the text.
 * @param[in] _banned  the bytes it may not hold, NUL-terminated.
 * @return true if it holds none; false otherwise.
 *
 * A NUL would end the field early in the copy libcurl keeps.
 */
static
bool
d_internal_curl_clean(
    struct dj_pack_text _text,
    const char*         _banned
)
{
    // empty text holds nothing
    if (_text.length == 0)
    {
        return true;
    }

    // a NUL would cut the field short
    if (memchr(_text.data,
               '\0',
               _text.length) != NULL)
    {
        return false;
    }

    // each banned byte in turn
    for (const char* ban = _banned; *ban != '\0'; ban++)
    {
        if (memchr(_text.data,
                   *ban,
                   _text.length) != NULL)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Whether a request header field is safe to send.
 *
 * @param[in] _field  the field.
 * @return true if its name is non-empty and holds no colon, and neither part
 *         holds a line break or a NUL; false otherwise.
 *
 * Each refusal is a field that would end early and smuggle in another, or be
 * cut short.
 */
static
bool
d_internal_curl_field_ok(
    const struct dj_curl_header* _field
)
{
    return ( (_field->name.length > 0)                              &&
             (_field->name.data != NULL)                            &&
             (d_internal_curl_span_ok(_field->value.data,
                                      _field->value.length))        &&
             (d_internal_curl_clean(_field->name,
                                    ":\r\n"))                        &&
             (d_internal_curl_clean(_field->value,
                                    "\r\n")) );
}

/**
 * @brief Checks a request as d_curl_perform() documents, before any library
 *        call.
 *
 * @param[in] _request  the request.
 * @return true if it may be sent; false otherwise.
 *
 * Run first, so builds with and without libcurl reject the same requests.
 */
static
bool
d_internal_curl_request_ok(
    const struct dj_curl_request* _request
)
{
    // the request, its URL, and its spans
    if ( (_request == NULL)                                   ||
         (_request->url == NULL)                              ||
         (!d_internal_curl_span_ok(_request->headers,
                                   _request->header_count))   ||
         (!d_internal_curl_span_ok(_request->body.data,
                                   _request->body.size)) )
    {
        return false;
    }

    // every header field
    for (size_t i = 0; i < _request->header_count; i++)
    {
        if (!d_internal_curl_field_ok(&_request->headers[i]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Checks options as d_curl_perform() documents: their HTTP version is
 *        one dj_curl_http_version lists.
 *
 * @param[in] _options  the options; NULL stands for d_curl_options_init()'s,
 *                      and passes.
 * @return true if they pass; false otherwise.
 */
static
bool
d_internal_curl_options_ok(
    const struct dj_curl_options* _options
)
{
    // the defaults pass
    if (_options == NULL)
    {
        return true;
    }

    switch (_options->http_version)
    {
        case D_CURL_HTTP_DEFAULT:
        case D_CURL_HTTP_1_0:
        case D_CURL_HTTP_1_1:
        case D_CURL_HTTP_2:
        case D_CURL_HTTP_2_TLS:
        case D_CURL_HTTP_2_PRIOR_KNOWLEDGE:
        case D_CURL_HTTP_3:
        case D_CURL_HTTP_3_ONLY:
            return true;

        default:
            return false;
    }
}

/**
 * @brief Stores a result where the caller asked for one, and returns its
 *        status.
 *
 * @param[out] _out     takes a copy of the result; may be NULL.
 * @param[in]  _result  the result.
 * @return the result's status.
 *
 * Stores a result where the caller asked for one, and returns its status.
 */
static
enum dj_curl_error
d_internal_curl_report(
    struct dj_curl_result*       _out,
    const struct dj_curl_result* _result
)
{
    // the caller may not want the details
    if (_out != NULL)
    {
        *_out = *_result;
    }

    return _result->status;
}

#if (D_INTERNAL_CURL == 1)

// D_INTERNAL_CURL_BIT_<FEATURE>
//   macro: libcurl's feature bit for each dj_curl_feature its headers may
// predate: the bit where the headers name it, 0 where they do not, which
// d_curl_supports reads as unsupported. The rest date from before the
// binding's 7.21.6 floor.
#if defined(CURL_VERSION_HTTP2)
    #define D_INTERNAL_CURL_BIT_HTTP2      CURL_VERSION_HTTP2
#else
    #define D_INTERNAL_CURL_BIT_HTTP2      0
#endif  // CURL_VERSION_HTTP2
// D_INTERNAL_CURL_BIT_HTTP3
//   constant: libcurl's bit for HTTP/3, or 0.
#if defined(CURL_VERSION_HTTP3)
    #define D_INTERNAL_CURL_BIT_HTTP3      CURL_VERSION_HTTP3
#else
    #define D_INTERNAL_CURL_BIT_HTTP3      0
#endif  // CURL_VERSION_HTTP3
// D_INTERNAL_CURL_BIT_BROTLI
//   constant: libcurl's bit for brotli decoding, or 0.
#if defined(CURL_VERSION_BROTLI)
    #define D_INTERNAL_CURL_BIT_BROTLI     CURL_VERSION_BROTLI
#else
    #define D_INTERNAL_CURL_BIT_BROTLI     0
#endif  // CURL_VERSION_BROTLI
// D_INTERNAL_CURL_BIT_ZSTD
//   constant: libcurl's bit for zstd decoding, or 0.
#if defined(CURL_VERSION_ZSTD)
    #define D_INTERNAL_CURL_BIT_ZSTD       CURL_VERSION_ZSTD
#else
    #define D_INTERNAL_CURL_BIT_ZSTD       0
#endif  // CURL_VERSION_ZSTD
// D_INTERNAL_CURL_BIT_THREADSAFE
//   constant: libcurl's bit for a thread-safe global initialization, or 0.
#if defined(CURL_VERSION_THREADSAFE)
    #define D_INTERNAL_CURL_BIT_THREADSAFE CURL_VERSION_THREADSAFE
#else
    #define D_INTERNAL_CURL_BIT_THREADSAFE 0
#endif  // CURL_VERSION_THREADSAFE

/**
 * @brief Maps a libcurl code to the binding's category.
 *
 * @param[in] _code  libcurl's code.
 * @return D_CURL_OK for CURLE_OK, else the category the code falls in,
 *         D_CURL_ERROR_UNKNOWN for one it does not name.
 *
 * Maps libcurl's codes to the binding's categories exactly as the C++ layer's
 * to_transport_error does, so a failure reads the same through either.
 */
static
enum dj_curl_error
d_internal_curl_status(
    CURLcode _code
)
{
    switch (_code)
    {
        case CURLE_OK:
            return D_CURL_OK;

        case CURLE_UNSUPPORTED_PROTOCOL:
            return D_CURL_ERROR_UNSUPPORTED_PROTOCOL;

        case CURLE_URL_MALFORMAT:
            return D_CURL_ERROR_URL_MALFORMED;

        case CURLE_COULDNT_RESOLVE_HOST:
        case CURLE_COULDNT_RESOLVE_PROXY:
            return D_CURL_ERROR_RESOLVE;

        case CURLE_COULDNT_CONNECT:
            return D_CURL_ERROR_CONNECT;

        case CURLE_OPERATION_TIMEDOUT:
            return D_CURL_ERROR_TIMED_OUT;

        case CURLE_SSL_CONNECT_ERROR:
        case CURLE_PEER_FAILED_VERIFICATION:
        case CURLE_SSL_CERTPROBLEM:
        case CURLE_SSL_CIPHER:
        case CURLE_USE_SSL_FAILED:
            return D_CURL_ERROR_TLS;

        case CURLE_TOO_MANY_REDIRECTS:
            return D_CURL_ERROR_TOO_MANY_REDIRECTS;

        case CURLE_WRITE_ERROR:
            return D_CURL_ERROR_SINK;

        case CURLE_READ_ERROR:
            return D_CURL_ERROR_SOURCE;

        case CURLE_ABORTED_BY_CALLBACK:
            return D_CURL_ERROR_CANCELED;

        case CURLE_OUT_OF_MEMORY:
            return D_CURL_ERROR_OUT_OF_MEMORY;

        default:
            return D_CURL_ERROR_UNKNOWN;
    }
}

/**
 * @brief libcurl's write callback: hands a piece of the body to the sink.
 *
 * @param[in]     _data   the piece.
 * @param[in]     _size   the size of an item.
 * @param[in]     _count  how many items.
 * @param[in,out] _sink   the dj_curl_sink, as CURLOPT_WRITEDATA passed it.
 * @return the bytes taken: all of them, or 0 when the sink refuses, which
 *         libcurl turns into CURLE_WRITE_ERROR.
 *
 * A sink without a body callback takes the piece and drops it.
 */
static
size_t
d_internal_curl_on_body(
    char*  _data,
    size_t _size,
    size_t _count,
    void*  _sink
)
{
    const struct dj_curl_sink* const sink  = _sink;
    const size_t                     total = _size * _count;

    // nothing to deliver, or no one to deliver it to
    if ( (total == 0)        ||
         (sink == NULL)      ||
         (sink->body == NULL) )
    {
        return total;
    }

    return (sink->body(sink->context,
                       _data,
                       total)) ? total : 0;
}

/**
 * @brief Splits a header line into a field's name and value.
 *
 * @param[in]  _line    the line, with its ending.
 * @param[in]  _length  its length.
 * @param[out] _name    everything before the first colon, as sent.
 * @param[out] _value   everything after it, without the line ending or the
 *                      blanks around it.
 * @return true for a field; false for a line without a colon, as the blank line
 *         ending a block, and for a status line.
 *
 * A status line begins "HTTP/", as no field name can: "/" is not a token
 * character.
 */
static
bool
d_internal_curl_split(
    const char*          _line,
    size_t               _length,
    struct dj_pack_text* _name,
    struct dj_pack_text* _value
)
{
    const struct dj_pack_text whole = { _line,
                                       _length };
    const struct dj_pack_text line  = d_net_line_chomp(whole);
    const char* const         colon = memchr(line.data,
                                             ':',
                                             line.length);

    // a status line, or no field at all
    if ( (colon == NULL) ||
         ( (line.length >= 5) &&
           (strncmp(_line,
                    "HTTP/",
                    5) == 0) ) )
    {
        return false;
    }

    const size_t              name  = (size_t)(colon - _line);
    const struct dj_pack_text value = { colon + 1,
                                       line.length - name - 1 };

    // the value without the blanks around it
    _name->data   = _line;
    _name->length = name;
    *_value       = d_net_ascii_trim(value);

    return true;
}

/**
 * @brief libcurl's header callback: hands each field to the sink.
 *
 * @param[in]     _line   one line.
 * @param[in]     _size   the size of an item.
 * @param[in]     _count  how many items.
 * @param[in,out] _sink   the dj_curl_sink, as CURLOPT_HEADERDATA passed it.
 * @return the bytes taken: all of them, or 0 when the sink refuses, which
 *         libcurl turns into CURLE_WRITE_ERROR.
 *
 * Lines that are not fields pass without a call; the rest are parsed by
 * d_internal_curl_split().
 */
static
size_t
d_internal_curl_on_header(
    char*  _line,
    size_t _size,
    size_t _count,
    void*  _sink
)
{
    const struct dj_curl_sink* const sink  = _sink;
    const size_t                     total = _size * _count;
    struct dj_pack_text              name  = { NULL, 0 };
    struct dj_pack_text              value = { NULL, 0 };

    // no one to deliver to, or nothing that is a field
    if ( (sink == NULL)                       ||
         (sink->header == NULL)               ||
         (!d_internal_curl_split(_line,
                                 total,
                                 &name,
                                 &value)) )
    {
        return total;
    }

    return (sink->header(sink->context,
                         name,
                         value)) ? total : 0;
}

/**
 * @brief Appends a field to a list as "Name: value", the form libcurl takes.
 *
 * @param[in] _list   the list; NULL starts one.
 * @param[in] _field  the field.
 * @return the list's new head; NULL if an allocation fails, the list then
 *         untouched for the caller to free.
 *
 * libcurl copies the line, so the line built here is freed at once.
 */
static
struct curl_slist*
d_internal_curl_append(
    struct curl_slist*           _list,
    const struct dj_curl_header* _field
)
{
    const size_t name_length  = _field->name.length;
    const size_t value_length = _field->value.length;

    // a line too long to measure
    if (value_length > (SIZE_MAX - 3 - name_length))
    {
        return NULL;
    }

    char* const line = malloc(name_length + value_length + 3);

    // no memory for the line
    if (line == NULL)
    {
        return NULL;
    }

    memcpy(line,
           _field->name.data,
           name_length);
    line[name_length]     = ':';
    line[name_length + 1] = ' ';

    // an empty value has no bytes to copy
    if (value_length > 0)
    {
        memcpy(line + name_length + 2,
               _field->value.data,
               value_length);
    }

    line[name_length + 2 + value_length] = '\0';

    struct curl_slist* const next = curl_slist_append(_list,
                                                      line);

    free(line);

    return next;
}

/**
 * @brief Builds libcurl's list of a request's header fields.
 *
 * @param[in]  _request     the request.
 * @param[out] _out_status  D_CURL_OK, or D_CURL_ERROR_OUT_OF_MEMORY.
 * @return the list, which the caller frees; NULL for a request without fields
 *         and after a failed allocation, which `_out_status` tells apart.
 */
static
struct curl_slist*
d_internal_curl_fields(
    const struct dj_curl_request* _request,
    enum dj_curl_error*           _out_status
)
{
    struct curl_slist* list = NULL;

    *_out_status = D_CURL_OK;

    // each field in order
    for (size_t i = 0; i < _request->header_count; i++)
    {
        struct curl_slist* const next =
            d_internal_curl_append(list,
                                   &_request->headers[i]);

        // a failed append leaves the list for this function to free
        if (next == NULL)
        {
            curl_slist_free_all(list);
            *_out_status = D_CURL_ERROR_OUT_OF_MEMORY;

            return NULL;
        }

        list = next;
    }

    return list;
}

/**
 * @brief Sets a long option unless an earlier setting failed.
 *
 * @param[in] _easy    the easy handle.
 * @param[in] _prior   the chain's result so far.
 * @param[in] _option  the option.
 * @param[in] _value   its value.
 * @return `_prior` if it failed; libcurl's answer otherwise.
 *
 * So a chain of settings reports its first failure.
 */
static
CURLcode
d_internal_curl_then_long(
    CURL*      _easy,
    CURLcode   _prior,
    CURLoption _option,
    long       _value
)
{
    return (_prior != CURLE_OK) ? _prior
                                : curl_easy_setopt(_easy,
                                                   _option,
                                                   _value);
}

/**
 * @brief Sets a text option unless an earlier setting failed; libcurl copies
 *        the text.
 *
 * @param[in] _easy    the easy handle.
 * @param[in] _prior   the chain's result so far.
 * @param[in] _option  the option.
 * @param[in] _text    its value.
 * @return `_prior` if it failed; libcurl's answer otherwise.
 */
static
CURLcode
d_internal_curl_then_text(
    CURL*       _easy,
    CURLcode    _prior,
    CURLoption  _option,
    const char* _text
)
{
    return (_prior != CURLE_OK) ? _prior
                                : curl_easy_setopt(_easy,
                                                   _option,
                                                   _text);
}

// D_INTERNAL_CURL_HTTP_<VERSION>
//   constant: libcurl's value for each HTTP version its headers may predate:
// the CURL_HTTP_VERSION_* value where the headers name it, -1 where they do
// not, which d_internal_curl_http_version gives back as unsupported. Chosen
// here, whole, so that the function's switch has every case in every build.
// D_INTERNAL_CURL_HTTP_2
//   constant: libcurl's value for HTTP/2, or -1.
#if (LIBCURL_VERSION_NUM >= 0x072100)
    #define D_INTERNAL_CURL_HTTP_2       CURL_HTTP_VERSION_2_0
#else
    #define D_INTERNAL_CURL_HTTP_2       (-1)
#endif  // 7.33.0
// D_INTERNAL_CURL_HTTP_2_TLS
//   constant: libcurl's value for HTTP/2 over TLS alone, or -1.
#if (LIBCURL_VERSION_NUM >= 0x072F00)
    #define D_INTERNAL_CURL_HTTP_2_TLS   CURL_HTTP_VERSION_2TLS
#else
    #define D_INTERNAL_CURL_HTTP_2_TLS   (-1)
#endif  // 7.47.0
// D_INTERNAL_CURL_HTTP_2_PRIOR
//   constant: libcurl's value for HTTP/2 with prior knowledge, or -1.
#if (LIBCURL_VERSION_NUM >= 0x073100)
    #define D_INTERNAL_CURL_HTTP_2_PRIOR CURL_HTTP_VERSION_2_PRIOR_KNOWLEDGE
#else
    #define D_INTERNAL_CURL_HTTP_2_PRIOR (-1)
#endif  // 7.49.0
// D_INTERNAL_CURL_HTTP_3
//   constant: libcurl's value for HTTP/3, or -1.
#if (LIBCURL_VERSION_NUM >= 0x074200)
    #define D_INTERNAL_CURL_HTTP_3       CURL_HTTP_VERSION_3
#else
    #define D_INTERNAL_CURL_HTTP_3       (-1)
#endif  // 7.66.0
// D_INTERNAL_CURL_HTTP_3_ONLY
//   constant: libcurl's value for HTTP/3 alone, or -1.
#if (LIBCURL_VERSION_NUM >= 0x075800)
    #define D_INTERNAL_CURL_HTTP_3_ONLY  CURL_HTTP_VERSION_3ONLY
#else
    #define D_INTERNAL_CURL_HTTP_3_ONLY  (-1)
#endif  // 7.88.0

/**
 * @brief Gives libcurl's value for an HTTP version the options ask for.
 *
 * @param[in] _version  the version; never DEFAULT.
 * @return the CURL_HTTP_VERSION_* value; -1 for one these headers predate.
 *
 * HTTP/2 arrived in 7.33, its TLS-only form in 7.47, prior knowledge in 7.49,
 * HTTP/3 in 7.66 and HTTP/3 alone in 7.88.
 */
static
long
d_internal_curl_http_version(
    enum dj_curl_http_version _version
)
{
    switch (_version)
    {
        case D_CURL_HTTP_1_0:
            return (long)CURL_HTTP_VERSION_1_0;

        case D_CURL_HTTP_1_1:
            return (long)CURL_HTTP_VERSION_1_1;

        case D_CURL_HTTP_2:
            return (long)D_INTERNAL_CURL_HTTP_2;

        case D_CURL_HTTP_2_TLS:
            return (long)D_INTERNAL_CURL_HTTP_2_TLS;

        case D_CURL_HTTP_2_PRIOR_KNOWLEDGE:
            return (long)D_INTERNAL_CURL_HTTP_2_PRIOR;

        case D_CURL_HTTP_3:
            return (long)D_INTERNAL_CURL_HTTP_3;

        case D_CURL_HTTP_3_ONLY:
            return (long)D_INTERNAL_CURL_HTTP_3_ONLY;

        default:
            return -1;
    }
}

/**
 * @brief Gives the dj_http_version of libcurl's CURLINFO_HTTP_VERSION answer.
 *
 * @param[in] _version  the answer: 1 for HTTP/1.0, 2 for HTTP/1.1, 3 for
 *                      HTTP/2, 30 for HTTP/3, 0 for none.
 * @return the version; D_HTTP_VERSION_UNKNOWN for 0 and anything else.
 */
static
enum dj_http_version
d_internal_curl_version_used(
    long _version
)
{
    switch (_version)
    {
        case 1:
            return D_HTTP_VERSION_1_0;

        case 2:
            return D_HTTP_VERSION_1_1;

        case 3:
            return D_HTTP_VERSION_2;

        case 30:
            return D_HTTP_VERSION_3;

        default:
            return D_HTTP_VERSION_UNKNOWN;
    }
}

/**
 * @brief Sets how the connection behaves: no signals, the two timeouts,
 *        verbosity, the proxy and the HTTP version.
 *
 * @param[in] _easy     the easy handle.
 * @param[in] _options  the options; a 0 timeout keeps libcurl's.
 * @return CURLE_OK, or the first setting's failure.
 */
static
CURLcode
d_internal_curl_configure_connection(
    CURL*                         _easy,
    const struct dj_curl_options* _options
)
{
    CURLcode code = curl_easy_setopt(_easy,
                                     CURLOPT_NOSIGNAL,
                                     1L);

    code = d_internal_curl_then_long(_easy,
                                     code,
                                     CURLOPT_TIMEOUT_MS,
                                     _options->timeout_ms);
    code = d_internal_curl_then_long(_easy,
                                     code,
                                     CURLOPT_CONNECTTIMEOUT_MS,
                                     _options->connect_timeout_ms);
    code = d_internal_curl_then_long(_easy,
                                     code,
                                     CURLOPT_VERBOSE,
                                     (_options->verbose) ? 1L : 0L);

    // "" disables proxies, whatever the environment says; NULL keeps it
    if (_options->proxy != NULL)
    {
        code = d_internal_curl_then_text(_easy,
                                         code,
                                         CURLOPT_PROXY,
                                         _options->proxy);
    }

    // an HTTP version asked for; one these headers predate is unsupported
    if (_options->http_version != D_CURL_HTTP_DEFAULT)
    {
        const long version =
            d_internal_curl_http_version(_options->http_version);

        code = (version >= 0)
                   ? d_internal_curl_then_long(_easy,
                                               code,
                                               CURLOPT_HTTP_VERSION,
                                               version)
                   : ( (code != CURLE_OK) ? code
                                          : CURLE_UNSUPPORTED_PROTOCOL );
    }

    return code;
}

/**
 * @brief Sets what the transfer accepts: redirects, TLS verification of the
 *        peer and its name, the User-Agent and the codings to decode.
 *
 * @param[in] _easy     the easy handle.
 * @param[in] _options  the options.
 * @return CURLE_OK, or the first setting's failure.
 */
static
CURLcode
d_internal_curl_configure_policy(
    CURL*                         _easy,
    const struct dj_curl_options* _options
)
{
    const char* const agent = (_options->user_agent != NULL)
                                  ? _options->user_agent
                                  : D_CURL_USER_AGENT_DEFAULT;
    CURLcode          code  = curl_easy_setopt(
                                  _easy,
                                  CURLOPT_FOLLOWLOCATION,
                                  (_options->follow_redirects) ? 1L : 0L);

    code = d_internal_curl_then_long(_easy,
                                     code,
                                     CURLOPT_MAXREDIRS,
                                     _options->max_redirects);
    code = d_internal_curl_then_long(_easy,
                                     code,
                                     CURLOPT_SSL_VERIFYPEER,
                                     (_options->verify_tls) ? 1L : 0L);
    code = d_internal_curl_then_long(_easy,
                                     code,
                                     CURLOPT_SSL_VERIFYHOST,
                                     (_options->verify_tls) ? 2L : 0L);
    code = d_internal_curl_then_text(_easy,
                                     code,
                                     CURLOPT_USERAGENT,
                                     agent);

    // NULL leaves decoding off; "" accepts every coding libcurl knows
    if (_options->accept_encoding != NULL)
    {
        code = d_internal_curl_then_text(_easy,
                                         code,
                                         CURLOPT_ACCEPT_ENCODING,
                                         _options->accept_encoding);
    }

    return code;
}

/**
 * @brief Sets what to send: the URL, the method, the body and the header
 *        fields.
 *
 * @param[in] _easy     the easy handle.
 * @param[in] _request  the request.
 * @param[in] _fields   its header fields, as libcurl's list; kept by the caller
 *                      until the transfer ends.
 * @return CURLE_OK, or the first setting's failure.
 *
 * HEAD goes through CURLOPT_NOBODY, as libcurl asks, so it waits for no body;
 * any other named method is sent as given. A body is copied, its size set first
 * so that binary bodies survive.
 */
static
CURLcode
d_internal_curl_configure_request(
    CURL*                         _easy,
    const struct dj_curl_request* _request,
    struct curl_slist*            _fields
)
{
    const char* const method = _request->method;
    CURLcode          code   = curl_easy_setopt(_easy,
                                                CURLOPT_URL,
                                                _request->url);

    // HEAD asks for no body; other methods go as named
    if ( (method != NULL) &&
         (strcmp(method,
                 "HEAD") == 0) )
    {
        code = d_internal_curl_then_long(_easy,
                                         code,
                                         CURLOPT_NOBODY,
                                         1L);
    }
    else if (method != NULL)
    {
        code = d_internal_curl_then_text(_easy,
                                         code,
                                         CURLOPT_CUSTOMREQUEST,
                                         method);
    }

    // the body, copied
    if ( (code == CURLE_OK) &&
         (_request->body.size > 0) )
    {
        code = curl_easy_setopt(_easy,
                                CURLOPT_POSTFIELDSIZE_LARGE,
                                (curl_off_t)_request->body.size);
        code = (code == CURLE_OK) ? curl_easy_setopt(_easy,
                                                     CURLOPT_COPYPOSTFIELDS,
                                                     _request->body.data)
                                  : code;
    }

    // the fields, when there are any
    if ( (code == CURLE_OK) &&
         (_fields != NULL) )
    {
        code = curl_easy_setopt(_easy,
                                CURLOPT_HTTPHEADER,
                                _fields);
    }

    return code;
}

/**
 * @brief Sets where the response goes: both callbacks, always.
 *
 * @param[in] _easy  the easy handle.
 * @param[in] _sink  the sink; NULL drops the response.
 * @return CURLE_OK, or the first setting's failure.
 *
 * Without a write callback libcurl would print the body to stdout.
 */
static
CURLcode
d_internal_curl_configure_sink(
    CURL*                      _easy,
    const struct dj_curl_sink* _sink
)
{
    CURLcode code = curl_easy_setopt(_easy,
                                     CURLOPT_WRITEFUNCTION,
                                     d_internal_curl_on_body);

    code = (code == CURLE_OK) ? curl_easy_setopt(_easy,
                                                 CURLOPT_WRITEDATA,
                                                 _sink)
                              : code;
    code = (code == CURLE_OK) ? curl_easy_setopt(_easy,
                                                 CURLOPT_HEADERFUNCTION,
                                                 d_internal_curl_on_header)
                              : code;
    code = (code == CURLE_OK) ? curl_easy_setopt(_easy,
                                                 CURLOPT_HEADERDATA,
                                                 _sink)
                              : code;

    return code;
}

/**
 * @brief Runs one validated request on a fresh easy handle.
 *
 * @param[in]  _request  the request.
 * @param[in]  _options  the options.
 * @param[in]  _sink     where the response goes.
 * @param[out] _result   the outcome.
 *
 * The response code is read even after a failure, since a sink may end a
 * transfer whose response had already begun.
 */
static
void
d_internal_curl_transfer(
    const struct dj_curl_request* _request,
    const struct dj_curl_options* _options,
    const struct dj_curl_sink*    _sink,
    struct dj_curl_result*        _result
)
{
    CURL* const easy = curl_easy_init();

    // libcurl could not allocate a handle
    if (easy == NULL)
    {
        _result->status = D_CURL_ERROR_OUT_OF_MEMORY;

        return;
    }

    enum dj_curl_error       status = D_CURL_OK;
    struct curl_slist* const fields = d_internal_curl_fields(_request,
                                                             &status);
    CURLcode                 code   =
        d_internal_curl_configure_connection(easy,
                                             _options);

    code = (code == CURLE_OK) ? d_internal_curl_configure_policy(easy,
                                                                 _options)
                              : code;
    code = (code == CURLE_OK) ? d_internal_curl_configure_request(easy,
                                                                  _request,
                                                                  fields)
                              : code;
    code = (code == CURLE_OK) ? d_internal_curl_configure_sink(easy,
                                                               _sink)
                              : code;

    // a transfer only when every setting took and the fields were built
    if ( (code == CURLE_OK) &&
         (status == D_CURL_OK) )
    {
        code = curl_easy_perform(easy);
    }

    long http_status  = 0;
    long http_version = 0;

    (void)curl_easy_getinfo(easy,
                            CURLINFO_RESPONSE_CODE,
                            &http_status);
#if (LIBCURL_VERSION_NUM >= 0x073200)
    (void)curl_easy_getinfo(easy,
                            CURLINFO_HTTP_VERSION,
                            &http_version);
#endif  // 7.50.0
    _result->status       = (status != D_CURL_OK)
                                ? status
                                : d_internal_curl_status(code);
    _result->code         = (int)code;
    _result->http_status  = http_status;
    _result->http_version = d_internal_curl_version_used(http_version);
    curl_slist_free_all(fields);
    curl_easy_cleanup(easy);

    return;
}

/**
 * @brief Gives libcurl's bit for a feature.
 *
 * @param[in] _feature  the feature.
 * @return the bit; 0 for one the headers predate or the enum does not list.
 */
static
int
d_internal_curl_feature_bit(
    enum dj_curl_feature _feature
)
{
    switch (_feature)
    {
        case D_CURL_FEATURE_SSL:
            return CURL_VERSION_SSL;

        case D_CURL_FEATURE_HTTP2:
            return D_INTERNAL_CURL_BIT_HTTP2;

        case D_CURL_FEATURE_HTTP3:
            return D_INTERNAL_CURL_BIT_HTTP3;

        case D_CURL_FEATURE_IPV6:
            return CURL_VERSION_IPV6;

        case D_CURL_FEATURE_LIBZ:
            return CURL_VERSION_LIBZ;

        case D_CURL_FEATURE_BROTLI:
            return D_INTERNAL_CURL_BIT_BROTLI;

        case D_CURL_FEATURE_ZSTD:
            return D_INTERNAL_CURL_BIT_ZSTD;

        case D_CURL_FEATURE_ASYNCH_DNS:
            return CURL_VERSION_ASYNCHDNS;

        case D_CURL_FEATURE_THREADSAFE:
            return D_INTERNAL_CURL_BIT_THREADSAFE;

        default:
            return 0;
    }
}

/*
d_curl_code_message
  libcurl's own text for its code.
*/
const char*
d_curl_code_message(
    int _code
)
{
    return curl_easy_strerror((CURLcode)_code);
}

/*
d_curl_version
  The version text of the libcurl loaded at run time, which may be newer than
the headers the build used.
*/
const char*
d_curl_version(void)
{
    const curl_version_info_data* const info =
        curl_version_info(CURLVERSION_NOW);

    return (info != NULL) ? info->version : NULL;
}

/*
d_curl_version_number
  The loaded libcurl's version as 0xMMmmpp.
*/
uint32_t
d_curl_version_number(void)
{
    const curl_version_info_data* const info =
        curl_version_info(CURLVERSION_NOW);

    return (info != NULL) ? (uint32_t)info->version_num : 0;
}

/*
d_curl_supports
  Tests the loaded libcurl's feature bits. A feature without a bit in these
headers reads as unsupported, however new the loaded library is.
*/
bool
d_curl_supports(
    enum dj_curl_feature _feature
)
{
    const int                           bit  =
        d_internal_curl_feature_bit(_feature);
    const curl_version_info_data* const info =
        curl_version_info(CURLVERSION_NOW);

    return ( (bit != 0)     &&
             (info != NULL) &&
             ((info->features & bit) != 0) );
}

/*
d_curl_global_init
  libcurl counts its own initializations, so each call is simply passed on.
*/
enum dj_curl_error
d_curl_global_init(void)
{
    return d_internal_curl_status(curl_global_init(CURL_GLOBAL_ALL));
}

/*
d_curl_global_cleanup
  Balances one d_curl_global_init.
*/
void
d_curl_global_cleanup(void)
{
    curl_global_cleanup();

    return;
}

/*
d_curl_perform
  Validates, fills in the default options where none are given, and runs the
transfer.
*/
enum dj_curl_error
d_curl_perform(
    const struct dj_curl_request* _request,
    const struct dj_curl_options* _options,
    const struct dj_curl_sink*    _sink,
    struct dj_curl_result*        _out
)
{
    // parameter validation
    if ( (!d_internal_curl_request_ok(_request)) ||
         (!d_internal_curl_options_ok(_options)) )
    {
        const struct dj_curl_result refused =
        {
            D_CURL_ERROR_INVALID_ARGUMENT,
            0,
            0,
            D_HTTP_VERSION_UNKNOWN
        };

        return d_internal_curl_report(_out,
                                      &refused);
    }

    struct dj_curl_options defaults = { .timeout_ms = 0 };
    struct dj_curl_result  result   =
    {
        D_CURL_OK,
        0,
        0,
        D_HTTP_VERSION_UNKNOWN
    };

    d_curl_options_init(&defaults);
    d_internal_curl_transfer(_request,
                             (_options != NULL) ? _options : &defaults,
                             _sink,
                             &result);

    return d_internal_curl_report(_out,
                                  &result);
}

#else

/*
d_curl_code_message
  Without libcurl there is no text to give.
*/
const char*
d_curl_code_message(
    int _code
)
{
    (void)_code;

    return NULL;
}

/*
d_curl_version
  Without libcurl there is no version.
*/
const char*
d_curl_version(void)
{
    return NULL;
}

/*
d_curl_version_number
  Without libcurl the version is 0.
*/
uint32_t
d_curl_version_number(void)
{
    return 0;
}

/*
d_curl_supports
  Without libcurl nothing is supported.
*/
bool
d_curl_supports(
    enum dj_curl_feature _feature
)
{
    (void)_feature;

    return false;
}

/*
d_curl_global_init
  Without libcurl there is nothing to initialize.
*/
enum dj_curl_error
d_curl_global_init(void)
{
    return D_CURL_ERROR_UNSUPPORTED;
}

/*
d_curl_global_cleanup
  Without libcurl there is nothing to release.
*/
void
d_curl_global_cleanup(void)
{
    return;
}

/*
d_curl_perform
  Checks the arguments as the libcurl build does, then reports UNSUPPORTED.
*/
enum dj_curl_error
d_curl_perform(
    const struct dj_curl_request* _request,
    const struct dj_curl_options* _options,
    const struct dj_curl_sink*    _sink,
    struct dj_curl_result*        _out
)
{
    const struct dj_curl_result result =
    {
        ( (d_internal_curl_request_ok(_request)) &&
          (d_internal_curl_options_ok(_options)) )
            ? D_CURL_ERROR_UNSUPPORTED
            : D_CURL_ERROR_INVALID_ARGUMENT,
        0,
        0,
        D_HTTP_VERSION_UNKNOWN
    };

    (void)_sink;

    return d_internal_curl_report(_out,
                                  &result);
}

#endif  // D_INTERNAL_CURL
