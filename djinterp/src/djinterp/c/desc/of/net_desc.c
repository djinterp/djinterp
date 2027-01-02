/*******************************************************************************
* djinterp [desc]                                                     net_desc.c
*
*   desc's describers of net's common types: an endpoint, an I/O result, a
* parsed URL and a pipe's byte ring. For each, its units and its field list;
* and the layout rows as this library was built. A describer reads fields
* only, so this unit calls none of net's functions; what it shows of a URL's
* password and query is D_CFG_DESC_OF_NET_SECRETS's to say.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/net_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/net_desc.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

#if D_INTERNAL_DESC_OF_NET


//==============================================================================
// 1.  COMMON
//==============================================================================

// D_NET_DESC_SECRETS
//   constant: how much of a secret these describers show: 0 whether it is
// set, 1 the URL masked and its query in full, 2 everything.
#define D_NET_DESC_SECRETS  D_CFG_DESC_OF_NET_SECRETS

// D_NET_DESC_SEEN
//   macro: a field list's row of a record's state now.
// A macro, so that it can stand in a static table's initialiser.
#define D_NET_DESC_SEEN(key_, label_, layer_, importance_)                     \
    D_DESC_FIELD((key_),                                                       \
                 (label_),                                                     \
                 (layer_),                                                     \
                 (importance_),                                                \
                 D_DESC_TRUTH_OBSERVED)

/**
 * @brief A span's text, none where it is empty or has no bytes.
 *
 * @param[in] _data    the span's bytes.
 * @param[in] _length  their count.
 * @return the text, by its length; none for an empty span.
 */
static
struct dj_ostream_value
d_internal_net_desc_span(
    const char* _data,
    size_t      _length
)
{
    return ( (_data != NULL) &&
             (_length != 0u) ) ? d_ostream_value_text_n(_data,
                                                        _length)
                               : d_ostream_value_none();
}


//==============================================================================
// 2.  AN ENDPOINT
//==============================================================================

// D_NET_DESC_EP_HOST
//   constant: an endpoint's host, field 0 of its field list.
#define D_NET_DESC_EP_HOST  0u

// D_NET_DESC_EP_PORT
//   constant: an endpoint's port, field 1.
#define D_NET_DESC_EP_PORT  1u

// D_NET_DESC_EP_PROTOCOL
//   constant: an endpoint's protocol, field 2.
#define D_NET_DESC_EP_PROTOCOL  2u

// D_NET_DESC_EP_IF_TCP
//   constant: an endpoint's plan bit for TCP, its noun.
#define D_NET_DESC_EP_IF_TCP  (1u << 0)

// D_NET_DESC_EP_IF_UDP
//   constant: an endpoint's plan bit for UDP, its noun.
#define D_NET_DESC_EP_IF_UDP  (1u << 1)

// D_NET_DESC_EP_IF_UNIX
//   constant: an endpoint's plan bit for a Unix socket, its noun.
#define D_NET_DESC_EP_IF_UNIX  (1u << 2)

// D_NET_DESC_EP_IF_OTHER
//   constant: an endpoint's plan bit for a protocol net does not name.
#define D_NET_DESC_EP_IF_OTHER  (1u << 3)

// D_NET_DESC_EP_IF_HOST
//   constant: an endpoint's plan bit for a host, at the line.
#define D_NET_DESC_EP_IF_HOST  (1u << 4)

// D_NET_DESC_EP_IF_PORT
//   constant: an endpoint's plan bit for a port, at the line; a Unix
// socket has none.
#define D_NET_DESC_EP_IF_PORT  (1u << 5)

/**
 * @brief How long an endpoint's host is, read no further than its array.
 *
 * @param[in] _endpoint  the endpoint.
 * @return the bytes before its terminator, or the array's size without one.
 */
static
size_t
d_internal_net_desc_host_length(
    const struct dj_net_endpoint* _endpoint
)
{
    size_t length = 0u;

    // up to the terminator, within the array
    while ( (length < sizeof(_endpoint->host)) &&
            (_endpoint->host[length] != '\0') )
    {
        ++length;
    }

    return length;
}

/**
 * @brief An endpoint's plan: its noun by its protocol; its host and port at
 *        the line.
 *
 * @param[in] _object  the endpoint described, a struct dj_net_endpoint.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_desc_endpoint_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_net_endpoint* endpoint =
        (const struct dj_net_endpoint*)_object;
    uint32_t                      bits     = 0u;

    // the noun, by the protocol
    switch (endpoint->protocol)
    {
        case D_NET_PROTOCOL_TCP:
            bits |= D_NET_DESC_EP_IF_TCP;
            break;
        case D_NET_PROTOCOL_UDP:
            bits |= D_NET_DESC_EP_IF_UDP;
            break;
        case D_NET_PROTOCOL_UNIX:
            bits |= D_NET_DESC_EP_IF_UNIX;
            break;
        default:
            bits |= D_NET_DESC_EP_IF_OTHER;
            break;
    }

    // at the line: where, and on which port
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (d_internal_net_desc_host_length(endpoint) != 0u)
                    ? D_NET_DESC_EP_IF_HOST
                    : 0u;
        bits |= ( (endpoint->protocol != D_NET_PROTOCOL_UNIX) &&
                  (endpoint->port != 0u) ) ? D_NET_DESC_EP_IF_PORT
                                           : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of an endpoint's fields; no host and port 0 are none.
 *
 * @param[in] _object  the endpoint described, a struct dj_net_endpoint.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_net_desc_endpoint_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_net_endpoint* endpoint =
        (const struct dj_net_endpoint*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_NET_DESC_EP_HOST:
            return d_internal_net_desc_span(
                       endpoint->host,
                       d_internal_net_desc_host_length(endpoint));
        case D_NET_DESC_EP_PORT:
            return (endpoint->port != 0u)
                       ? d_ostream_value_ulong((unsigned long)endpoint->port)
                       : d_ostream_value_none();
        case D_NET_DESC_EP_PROTOCOL:
            return d_ostream_value_text(
                       (endpoint->protocol == D_NET_PROTOCOL_TCP)
                           ? "tcp"
                           : (endpoint->protocol == D_NET_PROTOCOL_UDP)
                                 ? "udp"
                                 : (endpoint->protocol ==
                                    D_NET_PROTOCOL_UNIX) ? "unix"
                                                         : "unknown");
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_desc_ops_tcp[] =
    { D_DESC_T("TCP endpoint"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_udp[] =
    { D_DESC_T("UDP endpoint"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_unix[] =
    { D_DESC_T("Unix socket endpoint"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_endpoint[] =
    { D_DESC_T("network endpoint"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_net_desc_ops_at[] =
    { D_DESC_T("at "), D_DESC_F(D_NET_DESC_EP_HOST), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_port[] =
    { D_DESC_T("port "), D_DESC_F(D_NET_DESC_EP_PORT), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_desc_endpoint_units[] =
{
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        D_NET_DESC_EP_IF_TCP,
                        0u,
                        dj_internal_net_desc_ops_tcp,
                        D_DESC_ARTICLE_A),
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        D_NET_DESC_EP_IF_UDP,
                        0u,
                        dj_internal_net_desc_ops_udp,
                        D_DESC_ARTICLE_A),
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        D_NET_DESC_EP_IF_UNIX,
                        0u,
                        dj_internal_net_desc_ops_unix,
                        D_DESC_ARTICLE_A),
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                D_NET_DESC_EP_IF_OTHER,
                0u,
                dj_internal_net_desc_ops_endpoint),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_DESC_EP_IF_HOST,
                0u,
                dj_internal_net_desc_ops_at),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_WITH,
                D_NET_DESC_EP_IF_PORT,
                0u,
                dj_internal_net_desc_ops_port),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_desc_endpoint_fields[] =
{
    D_NET_DESC_SEEN("host", "host", D_DESC_LAYER_IDENTITY, 0u),
    D_NET_DESC_SEEN("port", "port", D_DESC_LAYER_IDENTITY, 0u),
    D_NET_DESC_SEEN("protocol", "protocol", D_DESC_LAYER_TYPE, 0u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_net_endpoint =
{
    "net_endpoint",
    "network endpoint",
    D_DESC_UNITS_TABLE(dj_internal_net_desc_endpoint_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_desc_endpoint_fields),
    d_internal_net_desc_endpoint_plan,
    d_internal_net_desc_endpoint_read,
    NULL
};


//==============================================================================
// 3.  AN I/O RESULT
//==============================================================================

// D_NET_DESC_ERROR_COUNT
//   constant: the errors net names, D_NET_OK to D_NET_ERROR_HOST_NOT_FOUND;
// an error past them reads as unknown.
#define D_NET_DESC_ERROR_COUNT  22u

// D_NET_DESC_IO_COUNT
//   constant: an I/O result's count of bytes, field 0 of its field list.
#define D_NET_DESC_IO_COUNT  0u

// D_NET_DESC_IO_ERROR
//   constant: an I/O result's error, as d_net_error_string phrases it,
// field 1.
#define D_NET_DESC_IO_ERROR  1u

// D_NET_DESC_IO_OK
//   constant: whether an I/O result carries no error, field 2.
#define D_NET_DESC_IO_OK  2u

// D_NET_DESC_IO_EOF
//   constant: whether an I/O result is a clean end of stream, field 3.
#define D_NET_DESC_IO_EOF  3u

// D_NET_DESC_IO_IF_FAILED
//   constant: an I/O result's plan bit for an error, at the line.
#define D_NET_DESC_IO_IF_FAILED  (1u << 0)

// D_NET_DESC_IO_IF_BYTES
//   constant: an I/O result's plan bit for bytes moved, at the line.
#define D_NET_DESC_IO_IF_BYTES  (1u << 1)

// D_NET_DESC_IO_IF_EOF
//   constant: an I/O result's plan bit for the end of the stream, at the
// line.
#define D_NET_DESC_IO_IF_EOF  (1u << 2)

// the errors' phrases, as d_net_error_string gives them, enum dj_net_error's
// order
static const char* const dj_internal_net_desc_errors[] =
{
    "none", "closed", "would block", "timed out", "interrupted",
    "connection reset", "connection refused", "connection aborted",
    "address in use", "address invalid", "host unreachable", "network down",
    "access denied", "invalid argument", "message too large",
    "too many open files", "out of memory", "unknown error",
    "protocol violation", "unsupported", "address unavailable",
    "host not found"
};

/**
 * @brief An I/O result's plan: failed or not, and what it moved or that
 *        the stream ended, at the line.
 *
 * @param[in] _object  the result described, a struct dj_net_io_result.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_desc_io_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_net_io_result* result =
        (const struct dj_net_io_result*)_object;
    uint32_t                       bits   = 0u;

    // at the line: failed, bytes, or the end
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (result->error != D_NET_OK) ? D_NET_DESC_IO_IF_FAILED : 0u;
        bits |= (result->count != 0u) ? D_NET_DESC_IO_IF_BYTES : 0u;
        bits |= ( (result->count == 0u) &&
                  (result->error == D_NET_OK) ) ? D_NET_DESC_IO_IF_EOF
                                                : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of an I/O result's fields.
 *
 * @param[in] _object  the result described, a struct dj_net_io_result.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_net_desc_io_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_net_io_result* result =
        (const struct dj_net_io_result*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_NET_DESC_IO_COUNT:
            return d_ostream_value_size(result->count);
        case D_NET_DESC_IO_ERROR:
            return d_ostream_value_text(
                       ((unsigned)result->error < D_NET_DESC_ERROR_COUNT)
                           ? dj_internal_net_desc_errors[
                                 (unsigned)result->error]
                           : "unknown error");
        case D_NET_DESC_IO_OK:
            return d_ostream_value_bool((result->error == D_NET_OK) ? 1 : 0);
        case D_NET_DESC_IO_EOF:
            return d_ostream_value_bool( ( (result->count == 0u) &&
                                           (result->error == D_NET_OK) )
                                             ? 1
                                             : 0);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_desc_ops_io[] =
    { D_DESC_T("I/O result"), D_DESC_END };
#if D_DESC_BUILT(LINE, HEALTH)
static const struct dj_desc_op dj_internal_net_desc_ops_failed[] =
    { D_DESC_T("failed"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_error[] =
    { D_DESC_T("the error "), D_DESC_F(D_NET_DESC_IO_ERROR), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_net_desc_ops_moved[] =
    { D_DESC_T("of "), D_DESC_F(D_NET_DESC_IO_COUNT), D_DESC_T(" byte"),
      D_DESC_PL, D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_eof[] =
    { D_DESC_T("at the end of the stream"), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_desc_io_units[] =
{
#if D_DESC_BUILT(LINE, HEALTH)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_HEALTH,
                D_DESC_SLOT_CONDITION,
                D_NET_DESC_IO_IF_FAILED,
                0u,
                dj_internal_net_desc_ops_failed),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_net_desc_ops_io),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_DESC_IO_IF_BYTES,
                0u,
                dj_internal_net_desc_ops_moved),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_DESC_IO_IF_EOF,
                0u,
                dj_internal_net_desc_ops_eof),
#endif
#if D_DESC_BUILT(LINE, HEALTH)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_HEALTH,
                D_DESC_SLOT_WITH,
                D_NET_DESC_IO_IF_FAILED,
                0u,
                dj_internal_net_desc_ops_error),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_desc_io_fields[] =
{
    D_NET_DESC_SEEN("count", "bytes moved", D_DESC_LAYER_STATE, 0u),
    D_NET_DESC_SEEN("error", "error", D_DESC_LAYER_HEALTH, 0u),
    D_NET_DESC_SEEN("ok", "carries no error", D_DESC_LAYER_HEALTH, 1u),
    D_NET_DESC_SEEN("eof", "end of stream", D_DESC_LAYER_STATE, 1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_net_io_result =
{
    "net_io_result",
    "I/O result",
    D_DESC_UNITS_TABLE(dj_internal_net_desc_io_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_desc_io_fields),
    d_internal_net_desc_io_plan,
    d_internal_net_desc_io_read,
    NULL
};


//==============================================================================
// 4.  A URL
//==============================================================================

// D_NET_DESC_URL_SCHEME
//   constant: a URL's scheme, field 0 of its field list.
#define D_NET_DESC_URL_SCHEME  0u

// D_NET_DESC_URL_HOST
//   constant: a URL's host, field 1.
#define D_NET_DESC_URL_HOST  1u

// D_NET_DESC_URL_HOST_KIND
//   constant: what a URL's host is, field 2.
#define D_NET_DESC_URL_HOST_KIND  2u

// D_NET_DESC_URL_PORT
//   constant: a URL's explicit port, field 3.
#define D_NET_DESC_URL_PORT  3u

// D_NET_DESC_URL_PATH
//   constant: a URL's path, field 4.
#define D_NET_DESC_URL_PATH  4u

// D_NET_DESC_URL_QUERY_SET
//   constant: whether a URL has a query, field 5.
#define D_NET_DESC_URL_QUERY_SET  5u

// D_NET_DESC_URL_QUERY
//   constant: a URL's query, field 6, from secrets setting 1.
#define D_NET_DESC_URL_QUERY  6u

// D_NET_DESC_URL_FRAGMENT
//   constant: a URL's fragment, field 7.
#define D_NET_DESC_URL_FRAGMENT  7u

// D_NET_DESC_URL_USER
//   constant: a URL's user, its userinfo before the first ':', field 8.
#define D_NET_DESC_URL_USER  8u

// D_NET_DESC_URL_PASSWORD_SET
//   constant: whether a URL has a password, field 9.
#define D_NET_DESC_URL_PASSWORD_SET  9u

// D_NET_DESC_URL_PASSWORD
//   constant: a URL's password, its userinfo after the first ':', field 10,
// at secrets setting 2.
#define D_NET_DESC_URL_PASSWORD  10u

// D_NET_DESC_URL_TEXT
//   constant: a URL's whole text, field 11: at secrets setting 2, and at 1
// where it holds no password.
#define D_NET_DESC_URL_TEXT  11u

// D_NET_DESC_URL_TEXT_HEAD
//   constant: a URL's text up to its password's ':', past the field list;
// the units read it, to mask the password.
#define D_NET_DESC_URL_TEXT_HEAD  12u

// D_NET_DESC_URL_TEXT_REST
//   constant: a URL's text after its userinfo's '@', past the field list.
#define D_NET_DESC_URL_TEXT_REST  13u

// D_NET_DESC_URL_IF_RELATIVE
//   constant: a URL's plan bit for a reference without a scheme, at the
// line.
#define D_NET_DESC_URL_IF_RELATIVE  (1u << 0)

// D_NET_DESC_URL_IF_HOST
//   constant: a URL's plan bit for a host, at the line.
#define D_NET_DESC_URL_IF_HOST  (1u << 1)

// D_NET_DESC_URL_IF_USER
//   constant: a URL's plan bit for a user, at the line.
#define D_NET_DESC_URL_IF_USER  (1u << 2)

// D_NET_DESC_URL_IF_PASSWORD
//   constant: a URL's plan bit for a password given, at the line.
#define D_NET_DESC_URL_IF_PASSWORD  (1u << 3)

// D_NET_DESC_URL_IF_QUERY_GIVEN
//   constant: a URL's plan bit for a query withheld, at the line.
#define D_NET_DESC_URL_IF_QUERY_GIVEN  (1u << 4)

// D_NET_DESC_URL_IF_SCHEME
//   constant: a URL's plan bit for its scheme, at the sentence.
#define D_NET_DESC_URL_IF_SCHEME  (1u << 5)

// D_NET_DESC_URL_IF_PORT
//   constant: a URL's plan bit for an explicit port, at the sentence.
#define D_NET_DESC_URL_IF_PORT  (1u << 6)

// D_NET_DESC_URL_IF_PATH
//   constant: a URL's plan bit for a path, at the sentence.
#define D_NET_DESC_URL_IF_PATH  (1u << 7)

// D_NET_DESC_URL_IF_QUERY
//   constant: a URL's plan bit for a query shown, at the sentence.
#define D_NET_DESC_URL_IF_QUERY  (1u << 8)

// D_NET_DESC_URL_IF_FRAGMENT
//   constant: a URL's plan bit for a fragment, at the sentence.
#define D_NET_DESC_URL_IF_FRAGMENT  (1u << 9)

// D_NET_DESC_URL_IF_TEXT_MASKED
//   constant: a URL's plan bit for its text with the password masked, at
// the sentence.
#define D_NET_DESC_URL_IF_TEXT_MASKED  (1u << 10)

// D_NET_DESC_URL_IF_TEXT_PLAIN
//   constant: a URL's plan bit for its text in full, at the sentence.
#define D_NET_DESC_URL_IF_TEXT_PLAIN  (1u << 11)

// D_NET_DESC_URL_IF_PASSWORD_SHOWN
//   constant: a URL's plan bit for its password, in detail.
#define D_NET_DESC_URL_IF_PASSWORD_SHOWN  (1u << 12)

// dj_net_desc_userinfo
//   struct: a URL's userinfo, split at its first ':'.
struct dj_net_desc_userinfo
{
    const char* user;           // the user; NULL for no userinfo
    size_t      user_length;    // its length
    const char* password;       // after the ':'; NULL for no ':'
    size_t      password_length;
};

// dj_net_desc_text
//   struct: a URL's text, split by itself around a password: the text up
// to the password's ':' and the text after the userinfo's '@'.
struct dj_net_desc_text
{
    bool   password;     // the text's authority holds a ':' before an '@'
    size_t head_length;  // the text before that ':'
    size_t rest_start;   // where the text after the '@' starts
};

/**
 * @brief A URL's userinfo split at its first ':'.
 *
 * @param[in]  _url   the URL.
 * @param[out] _info  its user and password; all zero without userinfo.
 */
static
void
d_internal_net_desc_userinfo(
    const struct dj_net_url*     _url,
    struct dj_net_desc_userinfo* _info
)
{
    size_t colon = 0u;

    _info->user            = NULL;
    _info->user_length     = 0u;
    _info->password        = NULL;
    _info->password_length = 0u;

    // no userinfo
    if ( (!_url->has_userinfo) ||
         (_url->userinfo.data == NULL) )
    {
        return;
    }

    // up to the first ':'
    while ( (colon < _url->userinfo.length) &&
            (_url->userinfo.data[colon] != ':') )
    {
        ++colon;
    }

    _info->user        = _url->userinfo.data;
    _info->user_length = colon;

    // a ':' and what follows it
    if (colon < _url->userinfo.length)
    {
        _info->password        = _url->userinfo.data + colon + 1u;
        _info->password_length = _url->userinfo.length - colon - 1u;
    }

    return;
}

/**
 * @brief Whether a byte may stand in a scheme after its first letter.
 *
 * @param[in] _byte  the byte.
 * @return true for a letter, a digit, '+', '-' or '.'.
 */
static
bool
d_internal_net_desc_scheme_byte(
    char _byte
)
{
    return ( ( (_byte >= 'a') && (_byte <= 'z') )  ||
             ( (_byte >= 'A') && (_byte <= 'Z') )  ||
             ( (_byte >= '0') && (_byte <= '9') )  ||
             (_byte == '+')                        ||
             (_byte == '-')                        ||
             (_byte == '.') );
}

/**
 * @brief Splits a URL's text by itself around a password: its scheme, then
 *        "//" and the authority up to '/', '?' or '#'; in it, the last '@'
 *        and the first ':' before it. The masked text is built from the
 *        text alone, so no part of it relies on the other spans.
 *
 * @param[in]  _text  the text.
 * @param[out] _out   where a password lies; password false for none.
 */
static
void
d_internal_net_desc_text_split(
    struct dj_pack_text      _text,
    struct dj_net_desc_text* _out
)
{
    const char* text   = _text.data;
    size_t      length = (text != NULL) ? _text.length : 0u;
    size_t      cursor = 0u;
    size_t      start  = 0u;
    size_t      end    = 0u;
    size_t      at     = 0u;
    size_t      colon  = 0u;
    bool        found  = false;

    _out->password    = false;
    _out->head_length = 0u;
    _out->rest_start  = 0u;

    // a scheme: bytes a scheme may hold, then ':'
    while ( (cursor < length) &&
            (d_internal_net_desc_scheme_byte(text[cursor])) )
    {
        ++cursor;
    }

    cursor = ( (cursor < length) &&
               (text[cursor] == ':') ) ? (cursor + 1u)
                                       : 0u;

    // an authority starts with "//"
    if ( (cursor + 1u >= length)  ||
         (text[cursor] != '/')    ||
         (text[cursor + 1u] != '/') )
    {
        return;
    }

    start = cursor + 2u;
    end   = start;

    // the authority ends at '/', '?' or '#'
    while ( (end < length)      &&
            (text[end] != '/')  &&
            (text[end] != '?')  &&
            (text[end] != '#') )
    {
        // the last '@' in it ends the userinfo
        if (text[end] == '@')
        {
            at    = end;
            found = true;
        }

        ++end;
    }

    // no userinfo
    if (!found)
    {
        return;
    }

    // the first ':' in the userinfo
    colon = start;

    while ( (colon < at) &&
            (text[colon] != ':') )
    {
        ++colon;
    }

    // a ':' before the '@' starts a password
    if (colon < at)
    {
        _out->password    = true;
        _out->head_length = colon;
        _out->rest_start  = at + 1u;
    }

    return;
}

/**
 * @brief A URL's plan: relative or not, its host, user, password and query
 *        given at the line; its scheme, port, path, query, fragment and
 *        text at the sentence; its password in detail, each as the build's
 *        secrets setting allows.
 *
 * @param[in] _object  the URL described, a struct dj_net_url.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_desc_url_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_net_url*    url  = (const struct dj_net_url*)_object;
    struct dj_net_desc_userinfo info = { NULL, 0u, NULL, 0u };
    struct dj_net_desc_text     text = { false, 0u, 0u };
    uint32_t                    bits = 0u;

    d_internal_net_desc_userinfo(url,
                                 &info);
    d_internal_net_desc_text_split(url->text,
                                   &text);

    // at the line: what it is and who it is for
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (url->scheme.length == 0u) ? D_NET_DESC_URL_IF_RELATIVE
                                           : 0u;
        bits |= ( (url->has_authority) &&
                  (url->host.length != 0u) ) ? D_NET_DESC_URL_IF_HOST
                                             : 0u;
        bits |= (info.user_length != 0u) ? D_NET_DESC_URL_IF_USER : 0u;
        bits |= (info.password != NULL) ? D_NET_DESC_URL_IF_PASSWORD : 0u;
        bits |= ( (D_NET_DESC_SECRETS == 0) &&
                  (url->has_query) ) ? D_NET_DESC_URL_IF_QUERY_GIVEN
                                     : 0u;
    }

    // at the sentence: its parts, and its text as the build allows
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (url->scheme.length != 0u) ? D_NET_DESC_URL_IF_SCHEME : 0u;
        bits |= ( (url->has_port) &&
                  (url->port != 0u) ) ? D_NET_DESC_URL_IF_PORT
                                      : 0u;
        bits |= (url->path.length != 0u) ? D_NET_DESC_URL_IF_PATH : 0u;
        bits |= ( (D_NET_DESC_SECRETS >= 1)  &&
                  (url->has_query)           &&
                  (url->query.length != 0u) ) ? D_NET_DESC_URL_IF_QUERY
                                              : 0u;
        bits |= (url->fragment.length != 0u) ? D_NET_DESC_URL_IF_FRAGMENT
                                             : 0u;

        // the text: masked at 1 where it holds a password
        if ( (D_NET_DESC_SECRETS >= 1)  &&
             (url->text.data != NULL)   &&
             (url->text.length != 0u) )
        {
            bits |= ( (text.password) &&
                      (D_NET_DESC_SECRETS == 1) )
                        ? D_NET_DESC_URL_IF_TEXT_MASKED
                        : D_NET_DESC_URL_IF_TEXT_PLAIN;
        }
    }

    // in detail: the password, at 2
    if ( (_ring >= D_DESC_RING_DETAILED)  &&
         (D_NET_DESC_SECRETS == 2)        &&
         (info.password_length != 0u) )
    {
        bits |= D_NET_DESC_URL_IF_PASSWORD_SHOWN;
    }

    return bits;
}

/**
 * @brief Reads one of a URL's fields: its parts by their spans, its query,
 *        password and text as the build's secrets setting allows.
 *
 * @param[in] _object  the URL described, a struct dj_net_url.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a part it lacks or withholds.
 */
static
struct dj_ostream_value
d_internal_net_desc_url_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_net_url*    url  = (const struct dj_net_url*)_object;
    struct dj_net_desc_userinfo info = { NULL, 0u, NULL, 0u };
    struct dj_net_desc_text     text = { false, 0u, 0u };

    d_internal_net_desc_userinfo(url,
                                 &info);
    d_internal_net_desc_text_split(url->text,
                                   &text);

    // the field, by its number
    switch (_field)
    {
        case D_NET_DESC_URL_SCHEME:
            return d_internal_net_desc_span(url->scheme.data,
                                            url->scheme.length);
        case D_NET_DESC_URL_HOST:
            return (url->has_authority)
                       ? d_internal_net_desc_span(url->host.data,
                                                  url->host.length)
                       : d_ostream_value_none();
        case D_NET_DESC_URL_HOST_KIND:
            return d_ostream_value_text(
                       (url->host_kind == D_NET_URL_HOST_NAME)
                           ? "name"
                           : (url->host_kind == D_NET_URL_HOST_IPV4)
                                 ? "ipv4"
                                 : (url->host_kind == D_NET_URL_HOST_IPV6)
                                       ? "ipv6"
                                       : (url->host_kind ==
                                          D_NET_URL_HOST_IPVFUTURE)
                                             ? "ipvfuture"
                                             : "none");
        case D_NET_DESC_URL_PORT:
            return ( (url->has_port) &&
                     (url->port != 0u) )
                       ? d_ostream_value_ulong((unsigned long)url->port)
                       : d_ostream_value_none();
        case D_NET_DESC_URL_PATH:
            return d_internal_net_desc_span(url->path.data,
                                            url->path.length);
        case D_NET_DESC_URL_QUERY_SET:
            return d_ostream_value_bool((url->has_query) ? 1 : 0);
        case D_NET_DESC_URL_QUERY:
            return (D_NET_DESC_SECRETS >= 1)
                       ? d_internal_net_desc_span(url->query.data,
                                                  url->query.length)
                       : d_ostream_value_none();
        case D_NET_DESC_URL_FRAGMENT:
            return d_internal_net_desc_span(url->fragment.data,
                                            url->fragment.length);
        case D_NET_DESC_URL_USER:
            return d_internal_net_desc_span(info.user,
                                            info.user_length);
        case D_NET_DESC_URL_PASSWORD_SET:
            return d_ostream_value_bool((info.password != NULL) ? 1 : 0);
        case D_NET_DESC_URL_PASSWORD:
            return (D_NET_DESC_SECRETS == 2)
                       ? d_internal_net_desc_span(info.password,
                                                  info.password_length)
                       : d_ostream_value_none();
        case D_NET_DESC_URL_TEXT:
            return ( (D_NET_DESC_SECRETS == 2) ||
                     ( (D_NET_DESC_SECRETS == 1) &&
                       (!text.password) ) )
                       ? d_internal_net_desc_span(url->text.data,
                                                  url->text.length)
                       : d_ostream_value_none();
        case D_NET_DESC_URL_TEXT_HEAD:
            return ( (D_NET_DESC_SECRETS >= 1) &&
                     (text.password) )
                       ? d_internal_net_desc_span(url->text.data,
                                                  text.head_length)
                       : d_ostream_value_none();
        case D_NET_DESC_URL_TEXT_REST:
            return ( (D_NET_DESC_SECRETS >= 1) &&
                     (text.password) )
                       ? d_internal_net_desc_span(
                             url->text.data + text.rest_start,
                             url->text.length - text.rest_start)
                       : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_desc_ops_url[] =
    { D_DESC_T("URL"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_net_desc_ops_relative[] =
    { D_DESC_T("relative"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_for[] =
    { D_DESC_T("for "), D_DESC_F(D_NET_DESC_URL_HOST), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_user[] =
    { D_DESC_T("user "), D_DESC_F(D_NET_DESC_URL_USER), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_net_desc_ops_password[] =
    { D_DESC_T("a password"), D_DESC_END };
#endif
#if ( (D_NET_DESC_SECRETS == 0) &&                                             \
      (D_DESC_BUILT(LINE, POLICY)) )
static const struct dj_desc_op dj_internal_net_desc_ops_query_given[] =
    { D_DESC_T("a query"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_net_desc_ops_scheme[] =
    { D_DESC_T("Its scheme is "), D_DESC_F(D_NET_DESC_URL_SCHEME),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_url_port[] =
    { D_DESC_T("Its port is "), D_DESC_F(D_NET_DESC_URL_PORT),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_path[] =
    { D_DESC_T("Its path is "), D_DESC_F(D_NET_DESC_URL_PATH),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_fragment[] =
    { D_DESC_T("Its fragment is "), D_DESC_F(D_NET_DESC_URL_FRAGMENT),
      D_DESC_T("."), D_DESC_END };
#endif
#if ( (D_NET_DESC_SECRETS >= 1) &&                                             \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
static const struct dj_desc_op dj_internal_net_desc_ops_query[] =
    { D_DESC_T("Its query is "), D_DESC_F(D_NET_DESC_URL_QUERY),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_text_masked[] =
    { D_DESC_T("Its text is "), D_DESC_F(D_NET_DESC_URL_TEXT_HEAD),
      D_DESC_T(":****@"), D_DESC_F(D_NET_DESC_URL_TEXT_REST), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_text_plain[] =
    { D_DESC_T("Its text is "), D_DESC_F(D_NET_DESC_URL_TEXT),
      D_DESC_T("."), D_DESC_END };
#endif
#if ( (D_NET_DESC_SECRETS == 2) &&                                             \
      (D_DESC_BUILT(DETAILED, POLICY)) )
static const struct dj_desc_op dj_internal_net_desc_ops_password_shown[] =
    { D_DESC_T("Its password is "), D_DESC_F(D_NET_DESC_URL_PASSWORD),
      D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_desc_url_units[] =
{
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_QUALITY,
                D_NET_DESC_URL_IF_RELATIVE,
                0u,
                dj_internal_net_desc_ops_relative),
#endif
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        0u,
                        0u,
                        dj_internal_net_desc_ops_url,
                        D_DESC_ARTICLE_A),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_DESC_URL_IF_HOST,
                0u,
                dj_internal_net_desc_ops_for),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_WITH,
                D_NET_DESC_URL_IF_USER,
                0u,
                dj_internal_net_desc_ops_user),
#endif
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_DESC_URL_IF_PASSWORD,
                0u,
                dj_internal_net_desc_ops_password),
#endif
#if ( (D_NET_DESC_SECRETS == 0) &&                                             \
      (D_DESC_BUILT(LINE, POLICY)) )
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_DESC_URL_IF_QUERY_GIVEN,
                0u,
                dj_internal_net_desc_ops_query_given),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_SCHEME,
                0u,
                dj_internal_net_desc_ops_scheme),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_PORT,
                0u,
                dj_internal_net_desc_ops_url_port),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_PATH,
                0u,
                dj_internal_net_desc_ops_path),
#endif
#if ( (D_NET_DESC_SECRETS >= 1) &&                                             \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_QUERY,
                0u,
                dj_internal_net_desc_ops_query),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_FRAGMENT,
                0u,
                dj_internal_net_desc_ops_fragment),
#endif
#if ( (D_NET_DESC_SECRETS >= 1) &&                                             \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_TEXT_MASKED,
                0u,
                dj_internal_net_desc_ops_text_masked),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_TEXT_PLAIN,
                0u,
                dj_internal_net_desc_ops_text_plain),
#endif
#if ( (D_NET_DESC_SECRETS == 2) &&                                             \
      (D_DESC_BUILT(DETAILED, POLICY)) )
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_URL_IF_PASSWORD_SHOWN,
                0u,
                dj_internal_net_desc_ops_password_shown),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_desc_url_fields[] =
{
    D_NET_DESC_SEEN("scheme", "scheme", D_DESC_LAYER_IDENTITY, 0u),
    D_NET_DESC_SEEN("host", "host", D_DESC_LAYER_IDENTITY, 0u),
    D_NET_DESC_SEEN("host_kind", "host's kind", D_DESC_LAYER_IDENTITY, 2u),
    D_NET_DESC_SEEN("port", "port", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_DESC_SEEN("path", "path", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_DESC_SEEN("query_set", "has a query", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_DESC_SEEN("query", "query", D_DESC_LAYER_IDENTITY, 2u),
    D_NET_DESC_SEEN("fragment", "fragment", D_DESC_LAYER_IDENTITY, 2u),
    D_NET_DESC_SEEN("user", "user", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_DESC_SEEN("password_set", "has a password", D_DESC_LAYER_POLICY,
                    1u),
    D_NET_DESC_SEEN("password", "password", D_DESC_LAYER_POLICY, 3u),
    D_NET_DESC_SEEN("text", "text", D_DESC_LAYER_IDENTITY, 2u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_net_url =
{
    "net_url",
    "URL",
    D_DESC_UNITS_TABLE(dj_internal_net_desc_url_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_desc_url_fields),
    d_internal_net_desc_url_plan,
    d_internal_net_desc_url_read,
    NULL
};


//==============================================================================
// 5.  A RING
//==============================================================================

// D_NET_DESC_RING_CAPACITY
//   constant: a ring's capacity, field 0 of its field list.
#define D_NET_DESC_RING_CAPACITY  0u

// D_NET_DESC_RING_SIZE
//   constant: the bytes waiting in a ring, field 1.
#define D_NET_DESC_RING_SIZE  1u

// D_NET_DESC_RING_HEAD
//   constant: where a ring's next byte is read, field 2.
#define D_NET_DESC_RING_HEAD  2u

// D_NET_DESC_RING_CLOSED
//   constant: whether a ring's writer is finished, field 3.
#define D_NET_DESC_RING_CLOSED  3u

// D_NET_DESC_RING_ABANDONED
//   constant: whether a ring's reader is gone, field 4.
#define D_NET_DESC_RING_ABANDONED  4u

// D_NET_DESC_RING_STORAGE
//   constant: whether a ring has storage, field 5.
#define D_NET_DESC_RING_STORAGE  5u

// D_NET_DESC_RING_IF_CLOSED
//   constant: a ring's plan bit for a finished writer, at the line.
#define D_NET_DESC_RING_IF_CLOSED  (1u << 0)

// D_NET_DESC_RING_IF_ABANDONED
//   constant: a ring's plan bit for a reader gone, at the line.
#define D_NET_DESC_RING_IF_ABANDONED  (1u << 1)

// D_NET_DESC_RING_IF_EMPTY
//   constant: a ring's plan bit for nothing waiting, at the line.
#define D_NET_DESC_RING_IF_EMPTY  (1u << 2)

// D_NET_DESC_RING_IF_FULL
//   constant: a ring's plan bit for no room left, at the line.
#define D_NET_DESC_RING_IF_FULL  (1u << 3)

// D_NET_DESC_RING_IF_CAPACITY
//   constant: a ring's plan bit for its capacity, at the line.
#define D_NET_DESC_RING_IF_CAPACITY  (1u << 4)

// D_NET_DESC_RING_IF_WAITING
//   constant: a ring's plan bit for bytes waiting in a ring neither empty
// nor full, at the line.
#define D_NET_DESC_RING_IF_WAITING  (1u << 5)

// D_NET_DESC_RING_IF_HEAD
//   constant: a ring's plan bit for where its next byte is read, in detail.
#define D_NET_DESC_RING_IF_HEAD  (1u << 6)

// D_NET_DESC_RING_IF_NO_STORAGE
//   constant: a ring's plan bit for no storage, in detail.
#define D_NET_DESC_RING_IF_NO_STORAGE  (1u << 7)

/**
 * @brief A ring's plan: closed, abandoned, empty or full, its capacity and
 *        what waits at the line; where the next byte is read, and missing
 *        storage, in detail.
 *
 * @param[in] _object  the ring described, a struct dj_net_ring.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_desc_ring_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_net_ring* ring = (const struct dj_net_ring*)_object;
    uint32_t                  bits = 0u;

    // at the line: its state, its size and what waits
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (ring->closed) ? D_NET_DESC_RING_IF_CLOSED : 0u;
        bits |= (ring->abandoned) ? D_NET_DESC_RING_IF_ABANDONED : 0u;
        bits |= (ring->size == 0u) ? D_NET_DESC_RING_IF_EMPTY : 0u;
        bits |= ( (ring->size != 0u) &&
                  (ring->size >= ring->capacity) ) ? D_NET_DESC_RING_IF_FULL
                                                   : 0u;
        bits |= (ring->capacity != 0u) ? D_NET_DESC_RING_IF_CAPACITY : 0u;
        bits |= ( (ring->size != 0u) &&
                  (ring->size < ring->capacity) ) ? D_NET_DESC_RING_IF_WAITING
                                                  : 0u;
    }

    // in detail: where the next byte is read, and missing storage
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (ring->size != 0u) ? D_NET_DESC_RING_IF_HEAD : 0u;
        bits |= (ring->data == NULL) ? D_NET_DESC_RING_IF_NO_STORAGE : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a ring's fields; its storage only as set or not.
 *
 * @param[in] _object  the ring described, a struct dj_net_ring.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_net_desc_ring_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_net_ring* ring = (const struct dj_net_ring*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_NET_DESC_RING_CAPACITY:
            return d_ostream_value_size(ring->capacity);
        case D_NET_DESC_RING_SIZE:
            return d_ostream_value_size(ring->size);
        case D_NET_DESC_RING_HEAD:
            return d_ostream_value_size(ring->head);
        case D_NET_DESC_RING_CLOSED:
            return d_ostream_value_bool((ring->closed) ? 1 : 0);
        case D_NET_DESC_RING_ABANDONED:
            return d_ostream_value_bool((ring->abandoned) ? 1 : 0);
        case D_NET_DESC_RING_STORAGE:
            return d_ostream_value_bool((ring->data != NULL) ? 1 : 0);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_desc_ops_ring[] =
    { D_DESC_T("byte ring"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_net_desc_ops_closed[] =
    { D_DESC_T("closed"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_abandoned[] =
    { D_DESC_T("abandoned"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_empty[] =
    { D_DESC_T("empty"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_full[] =
    { D_DESC_T("full"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_waiting[] =
    { D_DESC_F(D_NET_DESC_RING_SIZE), D_DESC_T(" byte"), D_DESC_PL,
      D_DESC_T(" waiting"), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, COST)
static const struct dj_desc_op dj_internal_net_desc_ops_capacity[] =
    { D_DESC_T("of "), D_DESC_F(D_NET_DESC_RING_CAPACITY), D_DESC_T(" byte"),
      D_DESC_PL, D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, STATE)
static const struct dj_desc_op dj_internal_net_desc_ops_head[] =
    { D_DESC_T("Its next byte is read at offset "),
      D_DESC_F(D_NET_DESC_RING_HEAD), D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_desc_ops_no_storage[] =
    { D_DESC_T("It has no storage."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_desc_ring_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_NET_DESC_RING_IF_CLOSED,
                0u,
                dj_internal_net_desc_ops_closed),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_NET_DESC_RING_IF_ABANDONED,
                0u,
                dj_internal_net_desc_ops_abandoned),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_NET_DESC_RING_IF_EMPTY,
                0u,
                dj_internal_net_desc_ops_empty),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_NET_DESC_RING_IF_FULL,
                0u,
                dj_internal_net_desc_ops_full),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_net_desc_ops_ring),
#if D_DESC_BUILT(LINE, COST)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_DESC_RING_IF_CAPACITY,
                0u,
                dj_internal_net_desc_ops_capacity),
#endif
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                D_NET_DESC_RING_IF_WAITING,
                0u,
                dj_internal_net_desc_ops_waiting),
#endif
#if D_DESC_BUILT(DETAILED, STATE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_RING_IF_HEAD,
                0u,
                dj_internal_net_desc_ops_head),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_NET_DESC_RING_IF_NO_STORAGE,
                0u,
                dj_internal_net_desc_ops_no_storage),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_desc_ring_fields[] =
{
    D_NET_DESC_SEEN("capacity", "capacity in bytes", D_DESC_LAYER_COST, 0u),
    D_NET_DESC_SEEN("size", "bytes waiting", D_DESC_LAYER_STATE, 0u),
    D_NET_DESC_SEEN("head", "next byte's offset", D_DESC_LAYER_STATE, 2u),
    D_NET_DESC_SEEN("closed", "writer finished", D_DESC_LAYER_STATE, 0u),
    D_NET_DESC_SEEN("abandoned", "reader gone", D_DESC_LAYER_STATE, 0u),
    D_NET_DESC_SEEN("storage", "has storage", D_DESC_LAYER_STATE, 2u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_net_ring =
{
    "net_ring",
    "byte ring",
    D_DESC_UNITS_TABLE(dj_internal_net_desc_ring_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_desc_ring_fields),
    d_internal_net_desc_ring_plan,
    d_internal_net_desc_ring_read,
    NULL
};

#endif  // D_INTERNAL_DESC_OF_NET


//==============================================================================
// 6.  LAYOUT
//==============================================================================

/*
d_desc_of_net_layout
  net's layout rows as this library was built: the header's table, compiled
with the library's knobs.
*/
size_t
d_desc_of_net_layout(
    const struct dj_desc_of_layout** _rows
)
{
    return d_desc_of_net_layout_here(_rows);
}
