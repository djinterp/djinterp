/*******************************************************************************
* djinterp [desc]                                             net_options_desc.c
*
*   desc's describers of net's protocols' options: an SMTP client's options
* and its attach options, an IMAP client's options, an FTP client's options
* and curl's transfer options. For each, its units and its field list; and
* the layout rows as this library was built. A describer reads fields only,
* so this unit calls none of net's functions; what it shows of a password,
* a token or a proxy's credentials is D_CFG_DESC_OF_NET_SECRETS's to say.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/net_options_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/net_options_desc.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

#if D_INTERNAL_DESC_OF_NET_OPTIONS


//==============================================================================
// 1.  COMMON
//==============================================================================

// D_NET_OPTIONS_DESC_SECRETS
//   constant: how much of a secret these describers show: 0 whether it is
// set, 1 a proxy's text masked, 2 everything.
#define D_NET_OPTIONS_DESC_SECRETS  D_CFG_DESC_OF_NET_SECRETS

// D_NET_OPTIONS_DESC_SEEN
//   macro: a field list's row of a record's state now.
// A macro, so that it can stand in a static table's initialiser.
#define D_NET_OPTIONS_DESC_SEEN(key_, label_, layer_, importance_)             \
    D_DESC_FIELD((key_),                                                       \
                 (label_),                                                     \
                 (layer_),                                                     \
                 (importance_),                                                \
                 D_DESC_TRUTH_OBSERVED)

/**
 * @brief A string's text, none where it is null or empty.
 *
 * @param[in] _text  the string.
 * @return the text; none for a null or empty string.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_text(
    const char* _text
)
{
    return ( (_text != NULL) &&
             (_text[0] != '\0') ) ? d_ostream_value_text(_text)
                                  : d_ostream_value_none();
}

/**
 * @brief Whether a string is set: not null, and not empty.
 *
 * @param[in] _text  the string.
 * @return true when it is.
 */
static
bool
d_internal_net_options_desc_set(
    const char* _text
)
{
    return ( (_text != NULL) &&
             (_text[0] != '\0') );
}

/**
 * @brief A count of milliseconds, none where it is not above 0.
 *
 * @param[in] _ms  the count.
 * @return the count; none for 0 or less.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_ms(
    long _ms
)
{
    return (_ms > 0L) ? d_ostream_value_long(_ms)
                      : d_ostream_value_none();
}

// the phrases more than one type's units say
#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_no_tls[] =
    { D_DESC_T("no TLS"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_offered[] =
    { D_DESC_T("STARTTLS when offered"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_starttls[] =
    { D_DESC_T("STARTTLS"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_implicit[] =
    { D_DESC_T("implicit TLS"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_password[] =
    { D_DESC_T("a password"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_insecure[] =
    { D_DESC_T("It allows authentication without TLS."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_no_peer[] =
    { D_DESC_T("It does not verify the server's certificate."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_no_host[] =
    { D_DESC_T("It does not verify the server's name."), D_DESC_END };
#endif
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS


//==============================================================================
// 2.  AN SMTP CLIENT'S OPTIONS
//==============================================================================

// D_NET_OPTIONS_DESC_SMTP_<FIELD>
//   constants: an SMTP client's options' fields, in its field list's order.
#define D_NET_OPTIONS_DESC_SMTP_HOST         0u
#define D_NET_OPTIONS_DESC_SMTP_PORT         1u
#define D_NET_OPTIONS_DESC_SMTP_SECURITY     2u
#define D_NET_OPTIONS_DESC_SMTP_TLS_SET      3u
#define D_NET_OPTIONS_DESC_SMTP_SERVER_NAME  4u
#define D_NET_OPTIONS_DESC_SMTP_HELO         5u
#define D_NET_OPTIONS_DESC_SMTP_CONNECT_MS   6u
#define D_NET_OPTIONS_DESC_SMTP_IO_MS        7u
#define D_NET_OPTIONS_DESC_SMTP_INSECURE     8u
#define D_NET_OPTIONS_DESC_SMTP_DIALECT      9u
#define D_NET_OPTIONS_DESC_SMTP_LOCAL        10u

// D_NET_OPTIONS_DESC_SMTP_IF_<UNIT>
//   constants: an SMTP client's options' plan bits.
#define D_NET_OPTIONS_DESC_SMTP_IF_SMTP         (1u << 0)
#define D_NET_OPTIONS_DESC_SMTP_IF_LMTP         (1u << 1)
#define D_NET_OPTIONS_DESC_SMTP_IF_HOST         (1u << 2)
#define D_NET_OPTIONS_DESC_SMTP_IF_LOCAL        (1u << 3)
#define D_NET_OPTIONS_DESC_SMTP_IF_PORT         (1u << 4)
#define D_NET_OPTIONS_DESC_SMTP_IF_NONE         (1u << 5)
#define D_NET_OPTIONS_DESC_SMTP_IF_OPTIONAL     (1u << 6)
#define D_NET_OPTIONS_DESC_SMTP_IF_STARTTLS     (1u << 7)
#define D_NET_OPTIONS_DESC_SMTP_IF_TLS          (1u << 8)
#define D_NET_OPTIONS_DESC_SMTP_IF_SERVER_NAME  (1u << 9)
#define D_NET_OPTIONS_DESC_SMTP_IF_HELO         (1u << 10)
#define D_NET_OPTIONS_DESC_SMTP_IF_INSECURE     (1u << 11)
#define D_NET_OPTIONS_DESC_SMTP_IF_NO_CONTEXT   (1u << 12)
#define D_NET_OPTIONS_DESC_SMTP_IF_CONNECT_MS   (1u << 13)
#define D_NET_OPTIONS_DESC_SMTP_IF_IO_MS        (1u << 14)

/**
 * @brief The plan bit of a security mode, at the line.
 *
 * @param[in] _security  the mode.
 * @return the bit; 0 for a mode SMTP does not name.
 */
static
uint32_t
d_internal_net_options_desc_smtp_security_bit(
    enum dj_smtp_security _security
)
{
    // the mode, by its phrase
    switch (_security)
    {
        case D_SMTP_SECURITY_NONE:
            return D_NET_OPTIONS_DESC_SMTP_IF_NONE;
        case D_SMTP_SECURITY_STARTTLS_OPTIONAL:
            return D_NET_OPTIONS_DESC_SMTP_IF_OPTIONAL;
        case D_SMTP_SECURITY_STARTTLS:
            return D_NET_OPTIONS_DESC_SMTP_IF_STARTTLS;
        case D_SMTP_SECURITY_TLS:
            return D_NET_OPTIONS_DESC_SMTP_IF_TLS;
        default:
            return 0u;
    }
}

/**
 * @brief An SMTP client's options' plan: its noun by its dialect; its host,
 *        port and security at the line; its names, insecure authentication
 *        and a missing TLS context at the sentence; its timeouts in detail.
 *
 * @param[in] _object  the options described, a dj_smtp_client_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_options_desc_smtp_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_smtp_client_options* options =
        (const struct dj_smtp_client_options*)_object;
    uint32_t                             bits    =
        (options->dialect == D_SMTP_DIALECT_LMTP)
            ? D_NET_OPTIONS_DESC_SMTP_IF_LMTP
            : D_NET_OPTIONS_DESC_SMTP_IF_SMTP;

    // at the line: where, on which port, and how secured
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (d_internal_net_options_desc_set(options->host))
                    ? D_NET_OPTIONS_DESC_SMTP_IF_HOST
                    : 0u;
        bits |= (options->local) ? D_NET_OPTIONS_DESC_SMTP_IF_LOCAL : 0u;
        bits |= ( (!options->local) &&
                  (options->port != 0u) ) ? D_NET_OPTIONS_DESC_SMTP_IF_PORT
                                          : 0u;
        bits |= d_internal_net_options_desc_smtp_security_bit(
                    options->security);
    }

    // at the sentence: its names, and what weakens it
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (d_internal_net_options_desc_set(options->server_name))
                    ? D_NET_OPTIONS_DESC_SMTP_IF_SERVER_NAME
                    : 0u;
        bits |= (d_internal_net_options_desc_set(options->helo_domain))
                    ? D_NET_OPTIONS_DESC_SMTP_IF_HELO
                    : 0u;
        bits |= (options->allow_insecure_auth)
                    ? D_NET_OPTIONS_DESC_SMTP_IF_INSECURE
                    : 0u;
        bits |= ( (options->tls == NULL) &&
                  (options->security != D_SMTP_SECURITY_NONE) )
                    ? D_NET_OPTIONS_DESC_SMTP_IF_NO_CONTEXT
                    : 0u;
    }

    // in detail: its timeouts
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (options->connect_timeout_ms > 0L)
                    ? D_NET_OPTIONS_DESC_SMTP_IF_CONNECT_MS
                    : 0u;
        bits |= (options->io_timeout_ms > 0L)
                    ? D_NET_OPTIONS_DESC_SMTP_IF_IO_MS
                    : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of an SMTP client's options' fields; an unset text, port
 *        0 and a timeout not above 0 are none.
 *
 * @param[in] _object  the options described, a dj_smtp_client_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_smtp_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_smtp_client_options* options =
        (const struct dj_smtp_client_options*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_NET_OPTIONS_DESC_SMTP_HOST:
            return d_internal_net_options_desc_text(options->host);
        case D_NET_OPTIONS_DESC_SMTP_PORT:
            return (options->port != 0u)
                       ? d_ostream_value_ulong((unsigned long)options->port)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_SMTP_SECURITY:
            return d_ostream_value_text(
                       (options->security == D_SMTP_SECURITY_NONE)
                           ? "none"
                       : (options->security ==
                          D_SMTP_SECURITY_STARTTLS_OPTIONAL)
                           ? "starttls_optional"
                       : (options->security == D_SMTP_SECURITY_STARTTLS)
                           ? "starttls"
                       : (options->security == D_SMTP_SECURITY_TLS)
                           ? "tls"
                           : "unknown");
        case D_NET_OPTIONS_DESC_SMTP_TLS_SET:
            return d_ostream_value_bool((options->tls != NULL) ? 1 : 0);
        case D_NET_OPTIONS_DESC_SMTP_SERVER_NAME:
            return d_internal_net_options_desc_text(options->server_name);
        case D_NET_OPTIONS_DESC_SMTP_HELO:
            return d_internal_net_options_desc_text(options->helo_domain);
        case D_NET_OPTIONS_DESC_SMTP_CONNECT_MS:
            return d_internal_net_options_desc_ms(
                       options->connect_timeout_ms);
        case D_NET_OPTIONS_DESC_SMTP_IO_MS:
            return d_internal_net_options_desc_ms(options->io_timeout_ms);
        case D_NET_OPTIONS_DESC_SMTP_INSECURE:
            return d_ostream_value_bool((options->allow_insecure_auth) ? 1
                                                                       : 0);
        case D_NET_OPTIONS_DESC_SMTP_DIALECT:
            return d_ostream_value_text(
                       (options->dialect == D_SMTP_DIALECT_LMTP) ? "lmtp"
                                                                 : "smtp");
        case D_NET_OPTIONS_DESC_SMTP_LOCAL:
            return d_ostream_value_bool((options->local) ? 1 : 0);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_smtp[] =
    { D_DESC_T("SMTP connection"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_lmtp[] =
    { D_DESC_T("LMTP connection"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_smtp_to[] =
    { D_DESC_T("to "), D_DESC_F(D_NET_OPTIONS_DESC_SMTP_HOST), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_smtp_at[] =
    { D_DESC_T("at "), D_DESC_F(D_NET_OPTIONS_DESC_SMTP_HOST), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_smtp_port[] =
    { D_DESC_T("port "), D_DESC_F(D_NET_OPTIONS_DESC_SMTP_PORT),
      D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_server[] =
    { D_DESC_T("Its server name is "),
      D_DESC_F(D_NET_OPTIONS_DESC_SMTP_SERVER_NAME), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_smtp_helo[] =
    { D_DESC_T("Its HELO domain is "), D_DESC_F(D_NET_OPTIONS_DESC_SMTP_HELO),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_no_context[] =
    { D_DESC_T("It has no TLS context, so it can speak only plaintext."),
      D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_smtp_cms[] =
    { D_DESC_T("Its connect timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_SMTP_CONNECT_MS), D_DESC_T(" ms."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_smtp_ioms[] =
    { D_DESC_T("Its I/O timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_SMTP_IO_MS), D_DESC_T(" ms."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_options_desc_smtp_units[] =
{
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        D_NET_OPTIONS_DESC_SMTP_IF_SMTP,
                        0u,
                        dj_internal_net_options_desc_ops_smtp,
                        D_DESC_ARTICLE_AN),
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        D_NET_OPTIONS_DESC_SMTP_IF_LMTP,
                        0u,
                        dj_internal_net_options_desc_ops_lmtp,
                        D_DESC_ARTICLE_AN),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_OPTIONS_DESC_SMTP_IF_HOST,
                D_NET_OPTIONS_DESC_SMTP_IF_LOCAL,
                dj_internal_net_options_desc_ops_smtp_to),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                (D_NET_OPTIONS_DESC_SMTP_IF_HOST |
                 D_NET_OPTIONS_DESC_SMTP_IF_LOCAL),
                0u,
                dj_internal_net_options_desc_ops_smtp_at),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_SMTP_IF_PORT,
                0u,
                dj_internal_net_options_desc_ops_smtp_port),
#endif
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_SMTP_IF_NONE,
                0u,
                dj_internal_net_options_desc_ops_no_tls),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_SMTP_IF_OPTIONAL,
                0u,
                dj_internal_net_options_desc_ops_offered),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_SMTP_IF_STARTTLS,
                0u,
                dj_internal_net_options_desc_ops_starttls),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_SMTP_IF_TLS,
                0u,
                dj_internal_net_options_desc_ops_implicit),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_SMTP_IF_SERVER_NAME,
                0u,
                dj_internal_net_options_desc_ops_server),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_SMTP_IF_HELO,
                0u,
                dj_internal_net_options_desc_ops_smtp_helo),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_SMTP_IF_NO_CONTEXT,
                0u,
                dj_internal_net_options_desc_ops_no_context),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_SMTP_IF_INSECURE,
                0u,
                dj_internal_net_options_desc_ops_insecure),
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_SMTP_IF_CONNECT_MS,
                0u,
                dj_internal_net_options_desc_ops_smtp_cms),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_SMTP_IF_IO_MS,
                0u,
                dj_internal_net_options_desc_ops_smtp_ioms),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_options_desc_smtp_fields[] =
{
    D_NET_OPTIONS_DESC_SEEN("host", "host", D_DESC_LAYER_IDENTITY, 0u),
    D_NET_OPTIONS_DESC_SEEN("port", "port", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_OPTIONS_DESC_SEEN("security", "security", D_DESC_LAYER_POLICY, 0u),
    D_NET_OPTIONS_DESC_SEEN("tls_set", "has a TLS context",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("server_name", "server name",
                            D_DESC_LAYER_IDENTITY, 2u),
    D_NET_OPTIONS_DESC_SEEN("helo_domain", "HELO domain",
                            D_DESC_LAYER_IDENTITY, 2u),
    D_NET_OPTIONS_DESC_SEEN("connect_timeout_ms", "connect timeout",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("io_timeout_ms", "I/O timeout",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("allow_insecure_auth",
                            "allows authentication without TLS",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("dialect", "dialect", D_DESC_LAYER_TYPE, 0u),
    D_NET_OPTIONS_DESC_SEEN("local", "a local socket", D_DESC_LAYER_IDENTITY,
                            1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_smtp_client_options =
{
    "smtp_client_options",
    "SMTP client options",
    D_DESC_UNITS_TABLE(dj_internal_net_options_desc_smtp_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_options_desc_smtp_fields),
    d_internal_net_options_desc_smtp_plan,
    d_internal_net_options_desc_smtp_read,
    NULL
};


//==============================================================================
// 3.  AN SMTP CLIENT'S ATTACH OPTIONS
//==============================================================================

// D_NET_OPTIONS_DESC_ATTACH_<FIELD>
//   constants: an SMTP client's attach options' fields, in its field list's
// order.
#define D_NET_OPTIONS_DESC_ATTACH_SECURE    0u
#define D_NET_OPTIONS_DESC_ATTACH_HELO      1u
#define D_NET_OPTIONS_DESC_ATTACH_INSECURE  2u
#define D_NET_OPTIONS_DESC_ATTACH_DIALECT   3u

// D_NET_OPTIONS_DESC_ATTACH_IF_<UNIT>
//   constants: an SMTP client's attach options' plan bits.
#define D_NET_OPTIONS_DESC_ATTACH_IF_SMTP      (1u << 0)
#define D_NET_OPTIONS_DESC_ATTACH_IF_LMTP      (1u << 1)
#define D_NET_OPTIONS_DESC_ATTACH_IF_SECURE    (1u << 2)
#define D_NET_OPTIONS_DESC_ATTACH_IF_PLAIN     (1u << 3)
#define D_NET_OPTIONS_DESC_ATTACH_IF_HELO      (1u << 4)
#define D_NET_OPTIONS_DESC_ATTACH_IF_INSECURE  (1u << 5)

/**
 * @brief An SMTP client's attach options' plan: its noun by its dialect;
 *        the stream's encryption at the line; its HELO domain and insecure
 *        authentication at the sentence.
 *
 * @param[in] _object  the options, a dj_smtp_client_attach_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_options_desc_attach_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_smtp_client_attach_options* options =
        (const struct dj_smtp_client_attach_options*)_object;
    uint32_t                                    bits    =
        (options->dialect == D_SMTP_DIALECT_LMTP)
            ? D_NET_OPTIONS_DESC_ATTACH_IF_LMTP
            : D_NET_OPTIONS_DESC_ATTACH_IF_SMTP;

    // at the line: the stream it is given
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (options->secure) ? D_NET_OPTIONS_DESC_ATTACH_IF_SECURE
                                  : D_NET_OPTIONS_DESC_ATTACH_IF_PLAIN;
    }

    // at the sentence: its HELO domain, and what weakens it
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (d_internal_net_options_desc_set(options->helo_domain))
                    ? D_NET_OPTIONS_DESC_ATTACH_IF_HELO
                    : 0u;
        bits |= (options->allow_insecure_auth)
                    ? D_NET_OPTIONS_DESC_ATTACH_IF_INSECURE
                    : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of an SMTP client's attach options' fields.
 *
 * @param[in] _object  the options, a dj_smtp_client_attach_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_attach_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_smtp_client_attach_options* options =
        (const struct dj_smtp_client_attach_options*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_NET_OPTIONS_DESC_ATTACH_SECURE:
            return d_ostream_value_bool((options->secure) ? 1 : 0);
        case D_NET_OPTIONS_DESC_ATTACH_HELO:
            return d_internal_net_options_desc_text(options->helo_domain);
        case D_NET_OPTIONS_DESC_ATTACH_INSECURE:
            return d_ostream_value_bool((options->allow_insecure_auth) ? 1
                                                                       : 0);
        case D_NET_OPTIONS_DESC_ATTACH_DIALECT:
            return d_ostream_value_text(
                       (options->dialect == D_SMTP_DIALECT_LMTP) ? "lmtp"
                                                                 : "smtp");
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_session[] =
    { D_DESC_T("SMTP session"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_lsession[] =
    { D_DESC_T("LMTP session"), D_DESC_END };
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_encrypted[] =
    { D_DESC_T("on an encrypted stream"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_plaintext[] =
    { D_DESC_T("on a plaintext stream"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_attach_helo[] =
    { D_DESC_T("Its HELO domain is "),
      D_DESC_F(D_NET_OPTIONS_DESC_ATTACH_HELO), D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_options_desc_attach_units[] =
{
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        D_NET_OPTIONS_DESC_ATTACH_IF_SMTP,
                        0u,
                        dj_internal_net_options_desc_ops_session,
                        D_DESC_ARTICLE_AN),
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        D_NET_OPTIONS_DESC_ATTACH_IF_LMTP,
                        0u,
                        dj_internal_net_options_desc_ops_lsession,
                        D_DESC_ARTICLE_AN),
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_OPTIONS_DESC_ATTACH_IF_SECURE,
                0u,
                dj_internal_net_options_desc_ops_encrypted),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_OPTIONS_DESC_ATTACH_IF_PLAIN,
                0u,
                dj_internal_net_options_desc_ops_plaintext),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_ATTACH_IF_HELO,
                0u,
                dj_internal_net_options_desc_ops_attach_helo),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_ATTACH_IF_INSECURE,
                0u,
                dj_internal_net_options_desc_ops_insecure),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field
dj_internal_net_options_desc_attach_fields[] =
{
    D_NET_OPTIONS_DESC_SEEN("secure", "an encrypted stream",
                            D_DESC_LAYER_POLICY, 0u),
    D_NET_OPTIONS_DESC_SEEN("helo_domain", "HELO domain",
                            D_DESC_LAYER_IDENTITY, 1u),
    D_NET_OPTIONS_DESC_SEEN("allow_insecure_auth",
                            "allows authentication without TLS",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("dialect", "dialect", D_DESC_LAYER_TYPE, 0u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_smtp_client_attach_options =
{
    "smtp_client_attach_options",
    "SMTP attach options",
    D_DESC_UNITS_TABLE(dj_internal_net_options_desc_attach_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_options_desc_attach_fields),
    d_internal_net_options_desc_attach_plan,
    d_internal_net_options_desc_attach_read,
    NULL
};


//==============================================================================
// 4.  AN IMAP CLIENT'S OPTIONS
//==============================================================================

#if D_INTERNAL_DESC_OF_NET_IMAP

// D_NET_OPTIONS_DESC_IMAP_<FIELD>
//   constants: an IMAP client's options' fields, in its field list's order.
#define D_NET_OPTIONS_DESC_IMAP_HOST           0u
#define D_NET_OPTIONS_DESC_IMAP_PORT           1u
#define D_NET_OPTIONS_DESC_IMAP_SECURITY       2u
#define D_NET_OPTIONS_DESC_IMAP_MECHANISMS     3u
#define D_NET_OPTIONS_DESC_IMAP_AUTH_DEFAULT   4u
#define D_NET_OPTIONS_DESC_IMAP_VERIFY_PEER    5u
#define D_NET_OPTIONS_DESC_IMAP_VERIFY_HOST    6u
#define D_NET_OPTIONS_DESC_IMAP_CLEARTEXT      7u
#define D_NET_OPTIONS_DESC_IMAP_CONNECT_MS     8u
#define D_NET_OPTIONS_DESC_IMAP_IO_MS          9u
#define D_NET_OPTIONS_DESC_IMAP_LINE_LIMIT     10u
#define D_NET_OPTIONS_DESC_IMAP_LITERAL_LIMIT  11u
#define D_NET_OPTIONS_DESC_IMAP_USER           12u
#define D_NET_OPTIONS_DESC_IMAP_PASSWORD_SET   13u
#define D_NET_OPTIONS_DESC_IMAP_PASSWORD       14u
#define D_NET_OPTIONS_DESC_IMAP_TOKEN_SET      15u
#define D_NET_OPTIONS_DESC_IMAP_TOKEN          16u
#define D_NET_OPTIONS_DESC_IMAP_AUTHZID        17u

// D_NET_OPTIONS_DESC_IMAP_IF_<UNIT>
//   constants: an IMAP client's options' plan bits.
#define D_NET_OPTIONS_DESC_IMAP_IF_HOST            (1u << 0)
#define D_NET_OPTIONS_DESC_IMAP_IF_PORT            (1u << 1)
#define D_NET_OPTIONS_DESC_IMAP_IF_TLS             (1u << 2)
#define D_NET_OPTIONS_DESC_IMAP_IF_STARTTLS        (1u << 3)
#define D_NET_OPTIONS_DESC_IMAP_IF_OPPORTUNISTIC   (1u << 4)
#define D_NET_OPTIONS_DESC_IMAP_IF_NONE            (1u << 5)
#define D_NET_OPTIONS_DESC_IMAP_IF_USER            (1u << 6)
#define D_NET_OPTIONS_DESC_IMAP_IF_PASSWORD        (1u << 7)
#define D_NET_OPTIONS_DESC_IMAP_IF_TOKEN           (1u << 8)
#define D_NET_OPTIONS_DESC_IMAP_IF_NO_PEER         (1u << 9)
#define D_NET_OPTIONS_DESC_IMAP_IF_NO_HOST         (1u << 10)
#define D_NET_OPTIONS_DESC_IMAP_IF_CLEARTEXT       (1u << 11)
#define D_NET_OPTIONS_DESC_IMAP_IF_AUTHZID         (1u << 12)
#define D_NET_OPTIONS_DESC_IMAP_IF_CONNECT_MS      (1u << 13)
#define D_NET_OPTIONS_DESC_IMAP_IF_IO_MS           (1u << 14)
#define D_NET_OPTIONS_DESC_IMAP_IF_PASSWORD_SHOWN  (1u << 15)
#define D_NET_OPTIONS_DESC_IMAP_IF_TOKEN_SHOWN     (1u << 16)

/**
 * @brief A span's text, none where it is empty or has no bytes.
 *
 * @param[in] _text  the span.
 * @return the text, by its length; none for an empty span.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_span(
    struct dj_pack_text _text
)
{
    return ( (_text.data != NULL) &&
             (_text.length != 0u) ) ? d_ostream_value_text_n(_text.data,
                                                             _text.length)
                                    : d_ostream_value_none();
}

/**
 * @brief Whether a span is set: bytes, and at least one of them.
 *
 * @param[in] _text  the span.
 * @return true when it is.
 */
static
bool
d_internal_net_options_desc_span_set(
    struct dj_pack_text _text
)
{
    return ( (_text.data != NULL) &&
             (_text.length != 0u) );
}

/**
 * @brief An IMAP client's options' plan: its host, port, security, user,
 *        password and token at the line; what it does not verify, cleartext
 *        authentication and its authorization identity at the sentence;
 *        its timeouts and, at secrets setting 2, its password and token in
 *        detail.
 *
 * @param[in] _object  the options described, a struct dj_imap_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_options_desc_imap_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_imap_options* options =
        (const struct dj_imap_options*)_object;
    uint32_t                      bits    = 0u;

    // at the line: where, how secured, and who
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (d_internal_net_options_desc_span_set(options->host))
                    ? D_NET_OPTIONS_DESC_IMAP_IF_HOST
                    : 0u;
        bits |= (options->port != 0u) ? D_NET_OPTIONS_DESC_IMAP_IF_PORT
                                      : 0u;
        bits |= (options->security == (int32_t)D_IMAP_SECURITY_TLS)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_TLS
                : (options->security == (int32_t)D_IMAP_SECURITY_STARTTLS)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_STARTTLS
                : (options->security ==
                   (int32_t)D_IMAP_SECURITY_OPPORTUNISTIC)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_OPPORTUNISTIC
                : (options->security == (int32_t)D_IMAP_SECURITY_NONE)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_NONE
                    : 0u;
        bits |= (d_internal_net_options_desc_span_set(options->username))
                    ? D_NET_OPTIONS_DESC_IMAP_IF_USER
                    : 0u;
        bits |= (d_internal_net_options_desc_span_set(options->password))
                    ? D_NET_OPTIONS_DESC_IMAP_IF_PASSWORD
                    : 0u;
        bits |= (d_internal_net_options_desc_span_set(options->token))
                    ? D_NET_OPTIONS_DESC_IMAP_IF_TOKEN
                    : 0u;
    }

    // at the sentence: what weakens it, and whom it acts for
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= ((options->flags & D_IMAP_OPTION_NO_VERIFY_PEER) != 0u)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_NO_PEER
                    : 0u;
        bits |= ((options->flags & D_IMAP_OPTION_NO_VERIFY_HOST) != 0u)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_NO_HOST
                    : 0u;
        bits |= ((options->flags & D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH) != 0u)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_CLEARTEXT
                    : 0u;
        bits |= (d_internal_net_options_desc_span_set(options->authzid))
                    ? D_NET_OPTIONS_DESC_IMAP_IF_AUTHZID
                    : 0u;
    }

    // in detail: its timeouts, and its secrets at 2
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (options->connect_timeout_ms != 0u)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_CONNECT_MS
                    : 0u;
        bits |= (options->io_timeout_ms != 0u)
                    ? D_NET_OPTIONS_DESC_IMAP_IF_IO_MS
                    : 0u;
        bits |= ( (D_NET_OPTIONS_DESC_SECRETS == 2) &&
                  (d_internal_net_options_desc_span_set(options->password)) )
                    ? D_NET_OPTIONS_DESC_IMAP_IF_PASSWORD_SHOWN
                    : 0u;
        bits |= ( (D_NET_OPTIONS_DESC_SECRETS == 2) &&
                  (d_internal_net_options_desc_span_set(options->token)) )
                    ? D_NET_OPTIONS_DESC_IMAP_IF_TOKEN_SHOWN
                    : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of an IMAP client's options' fields: a limit or a set of
 *        mechanisms the options leave at 0 as the default it stands for, a
 *        timeout at 0 as none, and the password and token as the build's
 *        secrets setting allows.
 *
 * @param[in] _object  the options described, a struct dj_imap_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a part it lacks or withholds.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_imap_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_imap_options* options =
        (const struct dj_imap_options*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_NET_OPTIONS_DESC_IMAP_HOST:
            return d_internal_net_options_desc_span(options->host);
        case D_NET_OPTIONS_DESC_IMAP_PORT:
            return (options->port != 0u)
                       ? d_ostream_value_ulong((unsigned long)options->port)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_IMAP_SECURITY:
            return d_ostream_value_text(
                       (options->security == (int32_t)D_IMAP_SECURITY_TLS)
                           ? "tls"
                       : (options->security ==
                          (int32_t)D_IMAP_SECURITY_STARTTLS)
                           ? "starttls"
                       : (options->security ==
                          (int32_t)D_IMAP_SECURITY_OPPORTUNISTIC)
                           ? "opportunistic"
                       : (options->security ==
                          (int32_t)D_IMAP_SECURITY_NONE)
                           ? "none"
                           : "unknown");
        case D_NET_OPTIONS_DESC_IMAP_MECHANISMS:
            return d_ostream_value_ulong(
                       (unsigned long)((options->auth_mechanisms != 0u)
                                           ? options->auth_mechanisms
                                           : (uint32_t)
                                             D_IMAP_AUTH_DEFAULT_SET));
        case D_NET_OPTIONS_DESC_IMAP_AUTH_DEFAULT:
            return d_ostream_value_bool((options->auth_mechanisms == 0u) ? 1
                                                                         : 0);
        case D_NET_OPTIONS_DESC_IMAP_VERIFY_PEER:
            return d_ostream_value_bool(
                       ((options->flags & D_IMAP_OPTION_NO_VERIFY_PEER) == 0u)
                           ? 1
                           : 0);
        case D_NET_OPTIONS_DESC_IMAP_VERIFY_HOST:
            return d_ostream_value_bool(
                       ((options->flags & D_IMAP_OPTION_NO_VERIFY_HOST) == 0u)
                           ? 1
                           : 0);
        case D_NET_OPTIONS_DESC_IMAP_CLEARTEXT:
            return d_ostream_value_bool(
                       ((options->flags &
                         D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH) != 0u) ? 1 : 0);
        case D_NET_OPTIONS_DESC_IMAP_CONNECT_MS:
            return d_internal_net_options_desc_ms(
                       (long)options->connect_timeout_ms);
        case D_NET_OPTIONS_DESC_IMAP_IO_MS:
            return d_internal_net_options_desc_ms(
                       (long)options->io_timeout_ms);
        case D_NET_OPTIONS_DESC_IMAP_LINE_LIMIT:
            return (options->line_limit != 0u)
                       ? d_ostream_value_ulong(
                             (unsigned long)options->line_limit)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_IMAP_LITERAL_LIMIT:
            return d_ostream_value_uint64(
                       (options->literal_limit != 0u)
                           ? options->literal_limit
                           : (uint64_t)D_IMAP_LITERAL_LIMIT_DEFAULT);
        case D_NET_OPTIONS_DESC_IMAP_USER:
            return d_internal_net_options_desc_span(options->username);
        case D_NET_OPTIONS_DESC_IMAP_PASSWORD_SET:
            return d_ostream_value_bool(
                       (d_internal_net_options_desc_span_set(
                            options->password)) ? 1 : 0);
        case D_NET_OPTIONS_DESC_IMAP_PASSWORD:
            return (D_NET_OPTIONS_DESC_SECRETS == 2)
                       ? d_internal_net_options_desc_span(options->password)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_IMAP_TOKEN_SET:
            return d_ostream_value_bool(
                       (d_internal_net_options_desc_span_set(options->token))
                           ? 1
                           : 0);
        case D_NET_OPTIONS_DESC_IMAP_TOKEN:
            return (D_NET_OPTIONS_DESC_SECRETS == 2)
                       ? d_internal_net_options_desc_span(options->token)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_IMAP_AUTHZID:
            return d_internal_net_options_desc_span(options->authzid);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap[] =
    { D_DESC_T("IMAP connection"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap_to[] =
    { D_DESC_T("to "), D_DESC_F(D_NET_OPTIONS_DESC_IMAP_HOST), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap_port[] =
    { D_DESC_T("port "), D_DESC_F(D_NET_OPTIONS_DESC_IMAP_PORT),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap_user[] =
    { D_DESC_T("user "), D_DESC_F(D_NET_OPTIONS_DESC_IMAP_USER),
      D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_token[] =
    { D_DESC_T("a token"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_authzid[] =
    { D_DESC_T("It acts for "), D_DESC_F(D_NET_OPTIONS_DESC_IMAP_AUTHZID),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap_cms[] =
    { D_DESC_T("Its connect timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_IMAP_CONNECT_MS), D_DESC_T(" ms."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap_ioms[] =
    { D_DESC_T("Its I/O timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_IMAP_IO_MS), D_DESC_T(" ms."), D_DESC_END };
#endif
#if ( (D_NET_OPTIONS_DESC_SECRETS == 2) &&                                     \
      (D_DESC_BUILT(DETAILED, POLICY)) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap_pw[] =
    { D_DESC_T("Its password is "),
      D_DESC_F(D_NET_OPTIONS_DESC_IMAP_PASSWORD), D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_imap_tok[] =
    { D_DESC_T("Its token is "), D_DESC_F(D_NET_OPTIONS_DESC_IMAP_TOKEN),
      D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_options_desc_imap_units[] =
{
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        0u,
                        0u,
                        dj_internal_net_options_desc_ops_imap,
                        D_DESC_ARTICLE_AN),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_OPTIONS_DESC_IMAP_IF_HOST,
                0u,
                dj_internal_net_options_desc_ops_imap_to),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_PORT,
                0u,
                dj_internal_net_options_desc_ops_imap_port),
#endif
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_TLS,
                0u,
                dj_internal_net_options_desc_ops_implicit),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_STARTTLS,
                0u,
                dj_internal_net_options_desc_ops_starttls),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_OPPORTUNISTIC,
                0u,
                dj_internal_net_options_desc_ops_offered),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_NONE,
                0u,
                dj_internal_net_options_desc_ops_no_tls),
#endif
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_USER,
                0u,
                dj_internal_net_options_desc_ops_imap_user),
#endif
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_PASSWORD,
                0u,
                dj_internal_net_options_desc_ops_password),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_IMAP_IF_TOKEN,
                0u,
                dj_internal_net_options_desc_ops_token),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_AUTHZID,
                0u,
                dj_internal_net_options_desc_ops_authzid),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_NO_PEER,
                0u,
                dj_internal_net_options_desc_ops_no_peer),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_NO_HOST,
                0u,
                dj_internal_net_options_desc_ops_no_host),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_CLEARTEXT,
                0u,
                dj_internal_net_options_desc_ops_insecure),
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_CONNECT_MS,
                0u,
                dj_internal_net_options_desc_ops_imap_cms),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_IO_MS,
                0u,
                dj_internal_net_options_desc_ops_imap_ioms),
#endif
#if ( (D_NET_OPTIONS_DESC_SECRETS == 2) &&                                     \
      (D_DESC_BUILT(DETAILED, POLICY)) )
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_PASSWORD_SHOWN,
                0u,
                dj_internal_net_options_desc_ops_imap_pw),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_IMAP_IF_TOKEN_SHOWN,
                0u,
                dj_internal_net_options_desc_ops_imap_tok),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_options_desc_imap_fields[] =
{
    D_NET_OPTIONS_DESC_SEEN("host", "host", D_DESC_LAYER_IDENTITY, 0u),
    D_NET_OPTIONS_DESC_SEEN("port", "port", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_OPTIONS_DESC_SEEN("security", "security", D_DESC_LAYER_POLICY, 0u),
    D_NET_OPTIONS_DESC_SEEN("auth_mechanisms", "authentication mechanisms",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("auth_default", "the default mechanisms",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("verify_peer", "verifies the certificate",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("verify_host", "verifies the name",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("allow_cleartext_auth",
                            "allows authentication without TLS",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("connect_timeout_ms", "connect timeout",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("io_timeout_ms", "I/O timeout",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("line_limit", "line limit", D_DESC_LAYER_POLICY,
                            3u),
    D_NET_OPTIONS_DESC_SEEN("literal_limit", "literal limit",
                            D_DESC_LAYER_POLICY, 3u),
    D_NET_OPTIONS_DESC_SEEN("user", "user", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_OPTIONS_DESC_SEEN("password_set", "has a password",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("password", "password", D_DESC_LAYER_POLICY, 3u),
    D_NET_OPTIONS_DESC_SEEN("token_set", "has a token", D_DESC_LAYER_POLICY,
                            1u),
    D_NET_OPTIONS_DESC_SEEN("token", "token", D_DESC_LAYER_POLICY, 3u),
    D_NET_OPTIONS_DESC_SEEN("authzid", "authorization identity",
                            D_DESC_LAYER_IDENTITY, 2u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_imap_options =
{
    "imap_options",
    "IMAP client options",
    D_DESC_UNITS_TABLE(dj_internal_net_options_desc_imap_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_options_desc_imap_fields),
    d_internal_net_options_desc_imap_plan,
    d_internal_net_options_desc_imap_read,
    NULL
};

#endif  // D_INTERNAL_DESC_OF_NET_IMAP


//==============================================================================
// 5.  AN FTP CLIENT'S OPTIONS
//==============================================================================

// D_NET_OPTIONS_DESC_FTP_<FIELD>
//   constants: an FTP client's options' fields, in its field list's order;
// then two past it, the prose's phrases for its data mode and its type.
#define D_NET_OPTIONS_DESC_FTP_USER          0u
#define D_NET_OPTIONS_DESC_FTP_ANONYMOUS     1u
#define D_NET_OPTIONS_DESC_FTP_PASSWORD_SET  2u
#define D_NET_OPTIONS_DESC_FTP_PASSWORD      3u
#define D_NET_OPTIONS_DESC_FTP_ACCOUNT       4u
#define D_NET_OPTIONS_DESC_FTP_SECURITY      5u
#define D_NET_OPTIONS_DESC_FTP_REQUIRE       6u
#define D_NET_OPTIONS_DESC_FTP_PROTECTION    7u
#define D_NET_OPTIONS_DESC_FTP_CCC           8u
#define D_NET_OPTIONS_DESC_FTP_DATA_MODE     9u
#define D_NET_OPTIONS_DESC_FTP_TYPE          10u
#define D_NET_OPTIONS_DESC_FTP_BYTE_SIZE     11u
#define D_NET_OPTIONS_DESC_FTP_FORMAT        12u
#define D_NET_OPTIONS_DESC_FTP_IGNORE_PASV   13u
#define D_NET_OPTIONS_DESC_FTP_VERIFY_PEER   14u
#define D_NET_OPTIONS_DESC_FTP_VERIFY_HOST   15u
#define D_NET_OPTIONS_DESC_FTP_UTF8          16u
#define D_NET_OPTIONS_DESC_FTP_MKD           17u
#define D_NET_OPTIONS_DESC_FTP_CONNECT_MS    18u
#define D_NET_OPTIONS_DESC_FTP_RESPONSE_MS   19u
#define D_NET_OPTIONS_DESC_FTP_IDLE_MS       20u
#define D_NET_OPTIONS_DESC_FTP_MODE_PHRASE   21u
#define D_NET_OPTIONS_DESC_FTP_TYPE_PHRASE   22u

// D_NET_OPTIONS_DESC_FTP_IF_<UNIT>
//   constants: an FTP client's options' plan bits.
#define D_NET_OPTIONS_DESC_FTP_IF_PASSWORD        (1u << 0)
#define D_NET_OPTIONS_DESC_FTP_IF_NONE            (1u << 1)
#define D_NET_OPTIONS_DESC_FTP_IF_EXPLICIT        (1u << 2)
#define D_NET_OPTIONS_DESC_FTP_IF_IMPLICIT        (1u << 3)
#define D_NET_OPTIONS_DESC_FTP_IF_ACCOUNT         (1u << 4)
#define D_NET_OPTIONS_DESC_FTP_IF_REQUIRE         (1u << 5)
#define D_NET_OPTIONS_DESC_FTP_IF_MODE            (1u << 6)
#define D_NET_OPTIONS_DESC_FTP_IF_TYPE            (1u << 7)
#define D_NET_OPTIONS_DESC_FTP_IF_PROTECTION      (1u << 8)
#define D_NET_OPTIONS_DESC_FTP_IF_NO_PEER         (1u << 9)
#define D_NET_OPTIONS_DESC_FTP_IF_NO_HOST         (1u << 10)
#define D_NET_OPTIONS_DESC_FTP_IF_CCC             (1u << 11)
#define D_NET_OPTIONS_DESC_FTP_IF_IGNORE_PASV     (1u << 12)
#define D_NET_OPTIONS_DESC_FTP_IF_UTF8            (1u << 13)
#define D_NET_OPTIONS_DESC_FTP_IF_MKD             (1u << 14)
#define D_NET_OPTIONS_DESC_FTP_IF_CONNECT_MS      (1u << 15)
#define D_NET_OPTIONS_DESC_FTP_IF_RESPONSE_MS     (1u << 16)
#define D_NET_OPTIONS_DESC_FTP_IF_IDLE_MS         (1u << 17)
#define D_NET_OPTIONS_DESC_FTP_IF_PASSWORD_SHOWN  (1u << 18)

// the data modes' names and phrases, enum dj_ftp_data_mode's order
static const char* const dj_internal_net_options_desc_ftp_modes[6][2] =
{
    { "passive_auto",     "passive, by EPSV, else PASV" },
    { "passive",          "passive, by PASV" },
    { "extended_passive", "passive, by EPSV" },
    { "active_auto",      "active, by EPRT, else PORT" },
    { "active",           "active, by PORT" },
    { "extended_active",  "active, by EPRT" }
};

/**
 * @brief A data mode's name or phrase.
 *
 * @param[in] _mode    the mode.
 * @param[in] _phrase  1 for its phrase, 0 for its name.
 * @return the text; "unknown" for a mode FTP does not name.
 */
static
const char*
d_internal_net_options_desc_ftp_mode(
    enum dj_ftp_data_mode _mode,
    int                   _phrase
)
{
    return ((unsigned)_mode < 6u)
               ? dj_internal_net_options_desc_ftp_modes[(unsigned)_mode]
                                                       [_phrase]
               : "unknown";
}

/**
 * @brief A representation type's name or phrase.
 *
 * @param[in] _type    the type's code.
 * @param[in] _phrase  1 for its phrase, 0 for its name.
 * @return the text; "unknown" for a code FTP does not name.
 */
static
const char*
d_internal_net_options_desc_ftp_type(
    enum dj_ftp_data_type _type,
    int                   _phrase
)
{
    // the type, by its code
    switch (_type)
    {
        case D_FTP_TYPE_ASCII:
            return (_phrase != 0) ? "ASCII" : "ascii";
        case D_FTP_TYPE_EBCDIC:
            return (_phrase != 0) ? "EBCDIC" : "ebcdic";
        case D_FTP_TYPE_IMAGE:
            return (_phrase != 0) ? "binary (image)" : "image";
        case D_FTP_TYPE_LOCAL:
            return (_phrase != 0) ? "local bytes" : "local";
        default:
            return "unknown";
    }
}

/**
 * @brief A security mode's name.
 *
 * @param[in] _security  the mode.
 * @return the name; "unknown" for a mode FTP does not name.
 */
static
const char*
d_internal_net_options_desc_ftp_security(
    enum dj_ftp_security _security
)
{
    return (_security == D_FTP_SECURITY_NONE)     ? "none"
         : (_security == D_FTP_SECURITY_EXPLICIT) ? "explicit"
         : (_security == D_FTP_SECURITY_IMPLICIT) ? "implicit"
                                                  : "unknown";
}

/**
 * @brief A data channel's protection level's name.
 *
 * @param[in] _protection  the level.
 * @return the name; "unknown" for a level FTP does not name.
 */
static
const char*
d_internal_net_options_desc_ftp_protection(
    enum dj_ftp_protection _protection
)
{
    return (_protection == D_FTP_PROTECTION_CLEAR)        ? "clear"
         : (_protection == D_FTP_PROTECTION_SAFE)         ? "safe"
         : (_protection == D_FTP_PROTECTION_CONFIDENTIAL) ? "confidential"
         : (_protection == D_FTP_PROTECTION_PRIVATE)      ? "private"
                                                          : "unknown";
}

/**
 * @brief A format control's name.
 *
 * @param[in] _format  the format control.
 * @return the name; "unknown" for one FTP does not name.
 */
static
const char*
d_internal_net_options_desc_ftp_format(
    enum dj_ftp_format_control _format
)
{
    return (_format == D_FTP_FORMAT_NONE)             ? "none"
         : (_format == D_FTP_FORMAT_NON_PRINT)        ? "non_print"
         : (_format == D_FTP_FORMAT_TELNET)           ? "telnet"
         : (_format == D_FTP_FORMAT_CARRIAGE_CONTROL) ? "carriage_control"
                                                      : "unknown";
}

/**
 * @brief An FTP client's options' plan: its password and security at the
 *        line; its account, data connections, type, protection and what
 *        weakens it at the sentence; its switches, timeouts and, at secrets
 *        setting 2, its password in detail.
 *
 * @param[in] _object  the options described, a struct dj_ftp_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_options_desc_ftp_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_ftp_options* options =
        (const struct dj_ftp_options*)_object;
    const bool                   secured =
        (options->security != D_FTP_SECURITY_NONE);
    uint32_t                     bits    = 0u;

    // at the line: its password, and how secured
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (d_internal_net_options_desc_set(options->password))
                    ? D_NET_OPTIONS_DESC_FTP_IF_PASSWORD
                    : 0u;
        bits |= (options->security == D_FTP_SECURITY_NONE)
                    ? D_NET_OPTIONS_DESC_FTP_IF_NONE
                : (options->security == D_FTP_SECURITY_EXPLICIT)
                    ? D_NET_OPTIONS_DESC_FTP_IF_EXPLICIT
                : (options->security == D_FTP_SECURITY_IMPLICIT)
                    ? D_NET_OPTIONS_DESC_FTP_IF_IMPLICIT
                    : 0u;
    }

    // at the sentence: its account, how data moves, and what weakens it
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (d_internal_net_options_desc_set(options->account))
                    ? D_NET_OPTIONS_DESC_FTP_IF_ACCOUNT
                    : 0u;
        bits |= ( (secured) &&
                  (options->require_security) )
                    ? D_NET_OPTIONS_DESC_FTP_IF_REQUIRE
                    : 0u;
        bits |= D_NET_OPTIONS_DESC_FTP_IF_MODE;
        bits |= D_NET_OPTIONS_DESC_FTP_IF_TYPE;
        bits |= (secured) ? D_NET_OPTIONS_DESC_FTP_IF_PROTECTION : 0u;
        bits |= ( (secured) &&
                  (!options->verify_peer) ) ? D_NET_OPTIONS_DESC_FTP_IF_NO_PEER
                                            : 0u;
        bits |= ( (secured) &&
                  (!options->verify_host) ) ? D_NET_OPTIONS_DESC_FTP_IF_NO_HOST
                                            : 0u;
        bits |= ( (secured) &&
                  (options->clear_control) ) ? D_NET_OPTIONS_DESC_FTP_IF_CCC
                                             : 0u;
    }

    // in detail: its switches, timeouts, and its password at 2
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (options->ignore_pasv_address)
                    ? D_NET_OPTIONS_DESC_FTP_IF_IGNORE_PASV
                    : 0u;
        bits |= (options->use_utf8) ? D_NET_OPTIONS_DESC_FTP_IF_UTF8 : 0u;
        bits |= (options->create_directories) ? D_NET_OPTIONS_DESC_FTP_IF_MKD
                                              : 0u;
        bits |= (options->connect_timeout_ms != 0u)
                    ? D_NET_OPTIONS_DESC_FTP_IF_CONNECT_MS
                    : 0u;
        bits |= (options->response_timeout_ms != 0u)
                    ? D_NET_OPTIONS_DESC_FTP_IF_RESPONSE_MS
                    : 0u;
        bits |= (options->idle_timeout_ms != 0u)
                    ? D_NET_OPTIONS_DESC_FTP_IF_IDLE_MS
                    : 0u;
        bits |= ( (D_NET_OPTIONS_DESC_SECRETS == 2) &&
                  (d_internal_net_options_desc_set(options->password)) )
                    ? D_NET_OPTIONS_DESC_FTP_IF_PASSWORD_SHOWN
                    : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of an FTP client's options' fields: no user as
 *        "anonymous", which it logs in as; a timeout at 0, no limit, as
 *        none; the password as the build's secrets setting allows.
 *
 * @param[in] _object  the options described, a struct dj_ftp_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a part it lacks or withholds.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_ftp_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_ftp_options* options =
        (const struct dj_ftp_options*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_NET_OPTIONS_DESC_FTP_USER:
            return d_ostream_value_text(
                       (d_internal_net_options_desc_set(options->user))
                           ? options->user
                           : "anonymous");
        case D_NET_OPTIONS_DESC_FTP_ANONYMOUS:
            return d_ostream_value_bool(
                       (d_internal_net_options_desc_set(options->user)) ? 0
                                                                        : 1);
        case D_NET_OPTIONS_DESC_FTP_PASSWORD_SET:
            return d_ostream_value_bool(
                       (d_internal_net_options_desc_set(options->password))
                           ? 1
                           : 0);
        case D_NET_OPTIONS_DESC_FTP_PASSWORD:
            return (D_NET_OPTIONS_DESC_SECRETS == 2)
                       ? d_internal_net_options_desc_text(options->password)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_FTP_ACCOUNT:
            return d_internal_net_options_desc_text(options->account);
        case D_NET_OPTIONS_DESC_FTP_SECURITY:
            return d_ostream_value_text(
                       d_internal_net_options_desc_ftp_security(
                           options->security));
        case D_NET_OPTIONS_DESC_FTP_REQUIRE:
            return d_ostream_value_bool((options->require_security) ? 1 : 0);
        case D_NET_OPTIONS_DESC_FTP_PROTECTION:
            return d_ostream_value_text(
                       d_internal_net_options_desc_ftp_protection(
                           options->data_protection));
        case D_NET_OPTIONS_DESC_FTP_CCC:
            return d_ostream_value_bool((options->clear_control) ? 1 : 0);
        case D_NET_OPTIONS_DESC_FTP_DATA_MODE:
            return d_ostream_value_text(
                       d_internal_net_options_desc_ftp_mode(options->data_mode,
                                                            0));
        case D_NET_OPTIONS_DESC_FTP_TYPE:
            return d_ostream_value_text(
                       d_internal_net_options_desc_ftp_type(
                           options->type.data_type,
                           0));
        case D_NET_OPTIONS_DESC_FTP_BYTE_SIZE:
            return (options->type.data_type == D_FTP_TYPE_LOCAL)
                       ? d_ostream_value_ulong(
                             (unsigned long)options->type.byte_size)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_FTP_FORMAT:
            return d_ostream_value_text(
                       d_internal_net_options_desc_ftp_format(
                           options->type.format));
        case D_NET_OPTIONS_DESC_FTP_IGNORE_PASV:
            return d_ostream_value_bool((options->ignore_pasv_address) ? 1
                                                                       : 0);
        case D_NET_OPTIONS_DESC_FTP_VERIFY_PEER:
            return d_ostream_value_bool((options->verify_peer) ? 1 : 0);
        case D_NET_OPTIONS_DESC_FTP_VERIFY_HOST:
            return d_ostream_value_bool((options->verify_host) ? 1 : 0);
        case D_NET_OPTIONS_DESC_FTP_UTF8:
            return d_ostream_value_bool((options->use_utf8) ? 1 : 0);
        case D_NET_OPTIONS_DESC_FTP_MKD:
            return d_ostream_value_bool((options->create_directories) ? 1
                                                                      : 0);
        case D_NET_OPTIONS_DESC_FTP_CONNECT_MS:
            return d_internal_net_options_desc_ms(
                       (long)options->connect_timeout_ms);
        case D_NET_OPTIONS_DESC_FTP_RESPONSE_MS:
            return d_internal_net_options_desc_ms(
                       (long)options->response_timeout_ms);
        case D_NET_OPTIONS_DESC_FTP_IDLE_MS:
            return d_internal_net_options_desc_ms(
                       (long)options->idle_timeout_ms);
        case D_NET_OPTIONS_DESC_FTP_MODE_PHRASE:
            return d_ostream_value_text(
                       d_internal_net_options_desc_ftp_mode(options->data_mode,
                                                            1));
        case D_NET_OPTIONS_DESC_FTP_TYPE_PHRASE:
            return d_ostream_value_text(
                       d_internal_net_options_desc_ftp_type(
                           options->type.data_type,
                           1));
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_ftp[] =
    { D_DESC_T("FTP connection"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_ftp_user[] =
    { D_DESC_T("user "), D_DESC_F(D_NET_OPTIONS_DESC_FTP_USER), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_explicit[] =
    { D_DESC_T("explicit TLS"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_account[] =
    { D_DESC_T("Its account is "), D_DESC_F(D_NET_OPTIONS_DESC_FTP_ACCOUNT),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_require[] =
    { D_DESC_T("It never falls back to plain FTP."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_mode[] =
    { D_DESC_T("Its data connections are "),
      D_DESC_F(D_NET_OPTIONS_DESC_FTP_MODE_PHRASE), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_type[] =
    { D_DESC_T("It transfers "), D_DESC_F(D_NET_OPTIONS_DESC_FTP_TYPE_PHRASE),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_protection[] =
    { D_DESC_T("Its data channel's protection is "),
      D_DESC_F(D_NET_OPTIONS_DESC_FTP_PROTECTION), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_ccc[] =
    { D_DESC_T("It clears the control channel after logging in."),
      D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_pasv[] =
    { D_DESC_T("It ignores the address in a PASV reply."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_utf8[] =
    { D_DESC_T("It asks for UTF-8 paths."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_mkd[] =
    { D_DESC_T("It makes missing directories."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_ftp_cms[] =
    { D_DESC_T("Its connect timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_FTP_CONNECT_MS), D_DESC_T(" ms."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_ftp_rms[] =
    { D_DESC_T("Its response timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_FTP_RESPONSE_MS), D_DESC_T(" ms."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_ftp_ims[] =
    { D_DESC_T("Its idle timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_FTP_IDLE_MS), D_DESC_T(" ms."),
      D_DESC_END };
#endif
#if ( (D_NET_OPTIONS_DESC_SECRETS == 2) &&                                     \
      (D_DESC_BUILT(DETAILED, POLICY)) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_ftp_pw[] =
    { D_DESC_T("Its password is "),
      D_DESC_F(D_NET_OPTIONS_DESC_FTP_PASSWORD), D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_options_desc_ftp_units[] =
{
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        0u,
                        0u,
                        dj_internal_net_options_desc_ops_ftp,
                        D_DESC_ARTICLE_AN),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_WITH,
                0u,
                0u,
                dj_internal_net_options_desc_ops_ftp_user),
#endif
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_FTP_IF_PASSWORD,
                0u,
                dj_internal_net_options_desc_ops_password),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_FTP_IF_NONE,
                0u,
                dj_internal_net_options_desc_ops_no_tls),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_FTP_IF_EXPLICIT,
                0u,
                dj_internal_net_options_desc_ops_explicit),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_FTP_IF_IMPLICIT,
                0u,
                dj_internal_net_options_desc_ops_implicit),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_ACCOUNT,
                0u,
                dj_internal_net_options_desc_ops_account),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_REQUIRE,
                0u,
                dj_internal_net_options_desc_ops_require),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_MODE,
                0u,
                dj_internal_net_options_desc_ops_mode),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_TYPE,
                0u,
                dj_internal_net_options_desc_ops_type),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_PROTECTION,
                0u,
                dj_internal_net_options_desc_ops_protection),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_NO_PEER,
                0u,
                dj_internal_net_options_desc_ops_no_peer),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_NO_HOST,
                0u,
                dj_internal_net_options_desc_ops_no_host),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_CCC,
                0u,
                dj_internal_net_options_desc_ops_ccc),
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_IGNORE_PASV,
                0u,
                dj_internal_net_options_desc_ops_pasv),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_UTF8,
                0u,
                dj_internal_net_options_desc_ops_utf8),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_MKD,
                0u,
                dj_internal_net_options_desc_ops_mkd),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_CONNECT_MS,
                0u,
                dj_internal_net_options_desc_ops_ftp_cms),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_RESPONSE_MS,
                0u,
                dj_internal_net_options_desc_ops_ftp_rms),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_IDLE_MS,
                0u,
                dj_internal_net_options_desc_ops_ftp_ims),
#endif
#if ( (D_NET_OPTIONS_DESC_SECRETS == 2) &&                                     \
      (D_DESC_BUILT(DETAILED, POLICY)) )
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_FTP_IF_PASSWORD_SHOWN,
                0u,
                dj_internal_net_options_desc_ops_ftp_pw),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_options_desc_ftp_fields[] =
{
    D_NET_OPTIONS_DESC_SEEN("user", "user", D_DESC_LAYER_IDENTITY, 0u),
    D_NET_OPTIONS_DESC_SEEN("anonymous", "anonymous", D_DESC_LAYER_IDENTITY,
                            1u),
    D_NET_OPTIONS_DESC_SEEN("password_set", "has a password",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("password", "password", D_DESC_LAYER_POLICY, 3u),
    D_NET_OPTIONS_DESC_SEEN("account", "account", D_DESC_LAYER_IDENTITY, 2u),
    D_NET_OPTIONS_DESC_SEEN("security", "security", D_DESC_LAYER_POLICY, 0u),
    D_NET_OPTIONS_DESC_SEEN("require_security", "requires TLS",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("data_protection", "data channel's protection",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("clear_control", "clears the control channel",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("data_mode", "data mode", D_DESC_LAYER_POLICY,
                            1u),
    D_NET_OPTIONS_DESC_SEEN("transfer_type", "transfer type",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("byte_size", "bits a byte", D_DESC_LAYER_POLICY,
                            3u),
    D_NET_OPTIONS_DESC_SEEN("format", "format control", D_DESC_LAYER_POLICY,
                            3u),
    D_NET_OPTIONS_DESC_SEEN("ignore_pasv_address",
                            "ignores a PASV reply's address",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("verify_peer", "verifies the certificate",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("verify_host", "verifies the name",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("use_utf8", "asks for UTF-8",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("create_directories", "makes directories",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("connect_timeout_ms", "connect timeout",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("response_timeout_ms", "response timeout",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("idle_timeout_ms", "idle timeout",
                            D_DESC_LAYER_POLICY, 2u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_ftp_options =
{
    "ftp_options",
    "FTP client options",
    D_DESC_UNITS_TABLE(dj_internal_net_options_desc_ftp_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_options_desc_ftp_fields),
    d_internal_net_options_desc_ftp_plan,
    d_internal_net_options_desc_ftp_read,
    NULL
};


//==============================================================================
// 6.  CURL'S OPTIONS
//==============================================================================

// D_NET_OPTIONS_DESC_CURL_<FIELD>
//   constants: curl's options' fields, in its field list's order; then three
// past it, the prose's: its HTTP version's phrase, and its proxy's text up
// to the password's ':' and from past its '@'.
#define D_NET_OPTIONS_DESC_CURL_TIMEOUT_MS      0u
#define D_NET_OPTIONS_DESC_CURL_CONNECT_MS      1u
#define D_NET_OPTIONS_DESC_CURL_FOLLOW          2u
#define D_NET_OPTIONS_DESC_CURL_MAX_REDIRECTS   3u
#define D_NET_OPTIONS_DESC_CURL_VERIFY_TLS      4u
#define D_NET_OPTIONS_DESC_CURL_VERBOSE         5u
#define D_NET_OPTIONS_DESC_CURL_ENCODING        6u
#define D_NET_OPTIONS_DESC_CURL_USER_AGENT      7u
#define D_NET_OPTIONS_DESC_CURL_HTTP_VERSION    8u
#define D_NET_OPTIONS_DESC_CURL_PROXY_HOST      9u
#define D_NET_OPTIONS_DESC_CURL_PROXY_USER      10u
#define D_NET_OPTIONS_DESC_CURL_PROXY_PW_SET    11u
#define D_NET_OPTIONS_DESC_CURL_PROXY           12u
#define D_NET_OPTIONS_DESC_CURL_VERSION_PHRASE  13u
#define D_NET_OPTIONS_DESC_CURL_PROXY_HEAD      14u
#define D_NET_OPTIONS_DESC_CURL_PROXY_REST      15u

// D_NET_OPTIONS_DESC_CURL_IF_<UNIT>
//   constants: curl's options' plan bits.
#define D_NET_OPTIONS_DESC_CURL_IF_PROXY         (1u << 0)
#define D_NET_OPTIONS_DESC_CURL_IF_TIMEOUT       (1u << 1)
#define D_NET_OPTIONS_DESC_CURL_IF_FOLLOW        (1u << 2)
#define D_NET_OPTIONS_DESC_CURL_IF_NO_VERIFY     (1u << 3)
#define D_NET_OPTIONS_DESC_CURL_IF_PROXY_MASKED  (1u << 4)
#define D_NET_OPTIONS_DESC_CURL_IF_PROXY_PLAIN   (1u << 5)
#define D_NET_OPTIONS_DESC_CURL_IF_PROXY_USER    (1u << 6)
#define D_NET_OPTIONS_DESC_CURL_IF_USER_AGENT    (1u << 7)
#define D_NET_OPTIONS_DESC_CURL_IF_VERSION       (1u << 8)
#define D_NET_OPTIONS_DESC_CURL_IF_ENCODING      (1u << 9)
#define D_NET_OPTIONS_DESC_CURL_IF_REDIRECTS     (1u << 10)
#define D_NET_OPTIONS_DESC_CURL_IF_CONNECT_MS    (1u << 11)
#define D_NET_OPTIONS_DESC_CURL_IF_VERBOSE       (1u << 12)

// the HTTP versions' names and phrases, enum dj_curl_http_version's order
static const char* const dj_internal_net_options_desc_curl_versions[8][2] =
{
    { "default",           "curl's default" },
    { "1.0",               "HTTP/1.0" },
    { "1.1",               "HTTP/1.1" },
    { "2",                 "HTTP/2" },
    { "2_tls",             "HTTP/2 over TLS" },
    { "2_prior_knowledge", "HTTP/2 with prior knowledge" },
    { "3",                 "HTTP/3" },
    { "3_only",            "HTTP/3 only" }
};

// dj_net_options_desc_proxy
//   struct: where a proxy's parts lie in its text: its host, its user, and
// a password, the masked text's head ending at the password's ':' and its
// rest starting past the '@'.
struct dj_net_options_desc_proxy
{
    size_t length;       // the text's
    size_t host_start;
    size_t host_length;  // 0 for none
    size_t user_start;
    size_t user_length;  // 0 for none
    size_t head_length;  // up to the password's ':'
    size_t rest_start;   // past the userinfo's '@'
    bool   password;     // the userinfo has a ':'
    bool   unsure;       // not a proxy curl takes, and it may hold a password
                         // that no part above marks
};

/**
 * @brief Where a proxy's authority starts: past "scheme://", where the text
 *        begins with one; else at its start.
 *
 * @param[in] _proxy   the proxy's text.
 * @param[in] _length  its length.
 * @return the authority's first byte.
 */
static
size_t
d_internal_net_options_desc_proxy_start(
    const char* _proxy,
    size_t      _length
)
{
    size_t index = 0u;

    // the bytes a scheme may hold
    while ( (index < _length) &&
            ( ( (_proxy[index] >= 'a') && (_proxy[index] <= 'z') )  ||
              ( (_proxy[index] >= 'A') && (_proxy[index] <= 'Z') )  ||
              ( (_proxy[index] >= '0') && (_proxy[index] <= '9') )  ||
              (_proxy[index] == '+')                                ||
              (_proxy[index] == '-')                                ||
              (_proxy[index] == '.') ) )
    {
        ++index;
    }

    return ( (index != 0u)                &&
             ((_length - index) >= 3u)    &&
             (_proxy[index] == ':')       &&
             (_proxy[index + 1u] == '/')  &&
             (_proxy[index + 2u] == '/') )
               ? (index + 3u)
               : 0u;
}

/**
 * @brief Where a proxy's host ends: past a bracketed host's ']', or at a
 *        port's ':', or at the authority's end.
 *
 * @param[in] _proxy  the proxy's text.
 * @param[in] _host   the host's first byte.
 * @param[in] _end    the authority's end.
 * @return the byte past the host.
 */
static
size_t
d_internal_net_options_desc_proxy_host_end(
    const char* _proxy,
    size_t      _host,
    size_t      _end
)
{
    size_t stop = _host;

    // a bracketed host, to its ']'
    if ( (stop < _end) &&
         (_proxy[stop] == '[') )
    {
        while ( (stop < _end) &&
                (_proxy[stop] != ']') )
        {
            ++stop;
        }

        return (stop < _end) ? (stop + 1u) : stop;
    }

    // else up to a port's ':'
    while ( (stop < _end) &&
            (_proxy[stop] != ':') )
    {
        ++stop;
    }

    return stop;
}

/**
 * @brief Splits a proxy's text by itself: an optional scheme and "://",
 *        then the authority up to '/', '?' or '#'; in it, the last '@' ends
 *        the userinfo, whose first ':' starts a password; after it, the
 *        host, bracketed or up to a port's ':'.
 *
 * @param[in]  _proxy  the proxy; null for none.
 * @param[out] _out    its parts.
 *
 * A password written with a '/', a '?' or a '#' as it is ends the authority
 * early, and curl refuses the proxy; its text has a ':' in what is then the
 * authority and an '@' only later. It is marked unsure, for a build that
 * masks to show none of it.
 */
static
void
d_internal_net_options_desc_proxy_split(
    const char*                       _proxy,
    struct dj_net_options_desc_proxy* _out
)
{
    size_t length = 0u;
    size_t start  = 0u;
    size_t end    = 0u;
    size_t at     = 0u;
    size_t host   = 0u;
    bool   found  = false;
    bool   colons = false;

    _out->length      = 0u;
    _out->host_start  = 0u;
    _out->host_length = 0u;
    _out->user_start  = 0u;
    _out->user_length = 0u;
    _out->head_length = 0u;
    _out->rest_start  = 0u;
    _out->password    = false;
    _out->unsure      = false;

    // no proxy
    if (_proxy == NULL)
    {
        return;
    }

    while (_proxy[length] != '\0')
    {
        ++length;
    }

    _out->length = length;
    start        = d_internal_net_options_desc_proxy_start(_proxy,
                                                           length);

    // the authority ends at '/', '?' or '#'; its last '@' ends the userinfo
    end = start;

    while ( (end < length)        &&
            (_proxy[end] != '/')  &&
            (_proxy[end] != '?')  &&
            (_proxy[end] != '#') )
    {
        if (_proxy[end] == '@')
        {
            at    = end;
            found = true;
        }

        colons = ( (colons) ||
                   (_proxy[end] == ':') );
        ++end;
    }

    // an '@' past an authority with a ':' and none
    for (size_t past = end; past < length; ++past)
    {
        _out->unsure = ( (_out->unsure) ||
                         ( (_proxy[past] == '@')  &&
                           (colons)               &&
                           (!found) ) );
    }

    host = start;

    // a userinfo: its user, and a password after its first ':'
    if (found)
    {
        size_t colon = start;

        while ( (colon < at) &&
                (_proxy[colon] != ':') )
        {
            ++colon;
        }

        _out->user_start  = start;
        _out->user_length = colon - start;

        if (colon < at)
        {
            _out->password    = true;
            _out->head_length = colon;
            _out->rest_start  = at + 1u;
        }

        host = at + 1u;
    }

    // the host: bracketed, or up to a port's ':'
    _out->host_start  = host;
    _out->host_length = d_internal_net_options_desc_proxy_host_end(_proxy,
                                                                   host,
                                                                   end) -
                        host;

    return;
}

/**
 * @brief An HTTP version's name or phrase.
 *
 * @param[in] _version  the version.
 * @param[in] _phrase   1 for its phrase, 0 for its name.
 * @return the text; "unknown" for a version curl's options do not name.
 */
static
const char*
d_internal_net_options_desc_curl_version(
    enum dj_curl_http_version _version,
    int                       _phrase
)
{
    return ((unsigned)_version < 8u)
               ? dj_internal_net_options_desc_curl_versions[(unsigned)_version]
                                                           [_phrase]
               : "unknown";
}

/**
 * @brief curl's options' plan: its proxy's host, timeout, redirects and
 *        verification at the line; its proxy's text and user, user agent,
 *        HTTP version, encodings, redirect limit and connect timeout at the
 *        sentence; verbosity in detail.
 *
 * @param[in] _object  the options described, a struct dj_curl_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_net_options_desc_curl_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_curl_options*    options =
        (const struct dj_curl_options*)_object;
    struct dj_net_options_desc_proxy proxy   = { 0 };
    uint32_t                         bits    = 0u;

    d_internal_net_options_desc_proxy_split(options->proxy,
                                            &proxy);

    // at the line: through what, how long, and how trusting
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (proxy.host_length != 0u) ? D_NET_OPTIONS_DESC_CURL_IF_PROXY
                                          : 0u;
        bits |= (options->timeout_ms > 0L) ? D_NET_OPTIONS_DESC_CURL_IF_TIMEOUT
                                           : 0u;
        bits |= (options->follow_redirects) ? D_NET_OPTIONS_DESC_CURL_IF_FOLLOW
                                            : 0u;
        bits |= (!options->verify_tls) ? D_NET_OPTIONS_DESC_CURL_IF_NO_VERIFY
                                       : 0u;
    }

    // at the sentence: the proxy as the build allows, and the rest
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        // masked, a text that may hold a password no part marks is left out
        if ( (proxy.length != 0u) &&
             ( (D_NET_OPTIONS_DESC_SECRETS == 2) ||
               ( (D_NET_OPTIONS_DESC_SECRETS == 1) &&
                 (!proxy.unsure) ) ) )
        {
            bits |= ( (proxy.password) &&
                      (D_NET_OPTIONS_DESC_SECRETS == 1) )
                        ? D_NET_OPTIONS_DESC_CURL_IF_PROXY_MASKED
                        : D_NET_OPTIONS_DESC_CURL_IF_PROXY_PLAIN;
        }

        bits |= (proxy.user_length != 0u)
                    ? D_NET_OPTIONS_DESC_CURL_IF_PROXY_USER
                    : 0u;
        bits |= (d_internal_net_options_desc_set(options->user_agent))
                    ? D_NET_OPTIONS_DESC_CURL_IF_USER_AGENT
                    : 0u;
        bits |= (options->http_version != D_CURL_HTTP_DEFAULT)
                    ? D_NET_OPTIONS_DESC_CURL_IF_VERSION
                    : 0u;
        bits |= (d_internal_net_options_desc_set(options->accept_encoding))
                    ? D_NET_OPTIONS_DESC_CURL_IF_ENCODING
                    : 0u;
        bits |= ( (options->follow_redirects) &&
                  (options->max_redirects >= 0L) )
                    ? D_NET_OPTIONS_DESC_CURL_IF_REDIRECTS
                    : 0u;
        bits |= (options->connect_timeout_ms > 0L)
                    ? D_NET_OPTIONS_DESC_CURL_IF_CONNECT_MS
                    : 0u;
    }

    // in detail: whether it talks
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (options->verbose) ? D_NET_OPTIONS_DESC_CURL_IF_VERBOSE : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of curl's options' fields: a timeout not above 0 as
 *        none; the proxy's host and user at every setting, its text as the
 *        build's secrets setting allows.
 *
 * @param[in] _object  the options described, a struct dj_curl_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a part it lacks or withholds.
 */
static
struct dj_ostream_value
d_internal_net_options_desc_curl_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_curl_options*    options =
        (const struct dj_curl_options*)_object;
    struct dj_net_options_desc_proxy proxy   = { 0 };

    d_internal_net_options_desc_proxy_split(options->proxy,
                                            &proxy);

    // the field, by its number
    switch (_field)
    {
        case D_NET_OPTIONS_DESC_CURL_TIMEOUT_MS:
            return d_internal_net_options_desc_ms(options->timeout_ms);
        case D_NET_OPTIONS_DESC_CURL_CONNECT_MS:
            return d_internal_net_options_desc_ms(
                       options->connect_timeout_ms);
        case D_NET_OPTIONS_DESC_CURL_FOLLOW:
            return d_ostream_value_bool((options->follow_redirects) ? 1 : 0);
        case D_NET_OPTIONS_DESC_CURL_MAX_REDIRECTS:
            return d_ostream_value_long(options->max_redirects);
        case D_NET_OPTIONS_DESC_CURL_VERIFY_TLS:
            return d_ostream_value_bool((options->verify_tls) ? 1 : 0);
        case D_NET_OPTIONS_DESC_CURL_VERBOSE:
            return d_ostream_value_bool((options->verbose) ? 1 : 0);
        case D_NET_OPTIONS_DESC_CURL_ENCODING:
            return d_internal_net_options_desc_text(
                       options->accept_encoding);
        case D_NET_OPTIONS_DESC_CURL_USER_AGENT:
            return d_internal_net_options_desc_text(options->user_agent);
        case D_NET_OPTIONS_DESC_CURL_HTTP_VERSION:
            return d_ostream_value_text(
                       d_internal_net_options_desc_curl_version(
                           options->http_version,
                           0));
        case D_NET_OPTIONS_DESC_CURL_PROXY_HOST:
            return (proxy.host_length != 0u)
                       ? d_ostream_value_text_n(
                             options->proxy + proxy.host_start,
                             proxy.host_length)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_CURL_PROXY_USER:
            return (proxy.user_length != 0u)
                       ? d_ostream_value_text_n(
                             options->proxy + proxy.user_start,
                             proxy.user_length)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_CURL_PROXY_PW_SET:
            return d_ostream_value_bool((proxy.password) ? 1 : 0);
        case D_NET_OPTIONS_DESC_CURL_PROXY:
            return ( (proxy.length != 0u) &&
                     ( (D_NET_OPTIONS_DESC_SECRETS == 2) ||
                       ( (D_NET_OPTIONS_DESC_SECRETS == 1)  &&
                         (!proxy.password)                  &&
                         (!proxy.unsure) ) ) )
                       ? d_ostream_value_text_n(options->proxy,
                                                proxy.length)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_CURL_VERSION_PHRASE:
            return d_ostream_value_text(
                       d_internal_net_options_desc_curl_version(
                           options->http_version,
                           1));
        case D_NET_OPTIONS_DESC_CURL_PROXY_HEAD:
            return ( (D_NET_OPTIONS_DESC_SECRETS >= 1) &&
                     (proxy.password) )
                       ? d_ostream_value_text_n(options->proxy,
                                                proxy.head_length)
                       : d_ostream_value_none();
        case D_NET_OPTIONS_DESC_CURL_PROXY_REST:
            return ( (D_NET_OPTIONS_DESC_SECRETS >= 1) &&
                     (proxy.password) )
                       ? d_ostream_value_text_n(
                             options->proxy + proxy.rest_start,
                             proxy.length - proxy.rest_start)
                       : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_curl[] =
    { D_DESC_T("curl transfer"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_through[] =
    { D_DESC_T("through proxy "),
      D_DESC_F(D_NET_OPTIONS_DESC_CURL_PROXY_HOST), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_timeout[] =
    { D_DESC_T("a timeout of "), D_DESC_F(D_NET_OPTIONS_DESC_CURL_TIMEOUT_MS),
      D_DESC_T(" ms"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_follow[] =
    { D_DESC_T("redirects followed"), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_no_verify[] =
    { D_DESC_T("no TLS verification"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_puser[] =
    { D_DESC_T("Its proxy's user is "),
      D_DESC_F(D_NET_OPTIONS_DESC_CURL_PROXY_USER), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_agent[] =
    { D_DESC_T("Its user agent is "),
      D_DESC_F(D_NET_OPTIONS_DESC_CURL_USER_AGENT), D_DESC_T("."),
      D_DESC_END };
#endif
#if ( (D_NET_OPTIONS_DESC_SECRETS >= 1) &&                                     \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
static const struct dj_desc_op dj_internal_net_options_desc_ops_pmasked[] =
    { D_DESC_T("Its proxy is "), D_DESC_F(D_NET_OPTIONS_DESC_CURL_PROXY_HEAD),
      D_DESC_T(":****@"), D_DESC_F(D_NET_OPTIONS_DESC_CURL_PROXY_REST),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_pplain[] =
    { D_DESC_T("Its proxy is "), D_DESC_F(D_NET_OPTIONS_DESC_CURL_PROXY),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_version[] =
    { D_DESC_T("It speaks "),
      D_DESC_F(D_NET_OPTIONS_DESC_CURL_VERSION_PHRASE), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_encoding[] =
    { D_DESC_T("It accepts the encodings "),
      D_DESC_F(D_NET_OPTIONS_DESC_CURL_ENCODING), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_redirects[] =
    { D_DESC_T("It follows at most "),
      D_DESC_F(D_NET_OPTIONS_DESC_CURL_MAX_REDIRECTS), D_DESC_T(" redirect"),
      D_DESC_PL, D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_net_options_desc_ops_curl_cms[] =
    { D_DESC_T("Its connect timeout is "),
      D_DESC_F(D_NET_OPTIONS_DESC_CURL_CONNECT_MS), D_DESC_T(" ms."),
      D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
static const struct dj_desc_op dj_internal_net_options_desc_ops_verbose[] =
    { D_DESC_T("It writes verbose output."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_net_options_desc_curl_units[] =
{
    D_DESC_UNIT_ARTICLE(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        0u,
                        0u,
                        dj_internal_net_options_desc_ops_curl,
                        D_DESC_ARTICLE_A),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_NET_OPTIONS_DESC_CURL_IF_PROXY,
                0u,
                dj_internal_net_options_desc_ops_through),
#endif
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_CURL_IF_TIMEOUT,
                0u,
                dj_internal_net_options_desc_ops_timeout),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_CURL_IF_FOLLOW,
                0u,
                dj_internal_net_options_desc_ops_follow),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_NET_OPTIONS_DESC_CURL_IF_NO_VERIFY,
                0u,
                dj_internal_net_options_desc_ops_no_verify),
#endif
#if ( (D_NET_OPTIONS_DESC_SECRETS >= 1) &&                                     \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_PROXY_MASKED,
                0u,
                dj_internal_net_options_desc_ops_pmasked),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_PROXY_PLAIN,
                0u,
                dj_internal_net_options_desc_ops_pplain),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_PROXY_USER,
                0u,
                dj_internal_net_options_desc_ops_puser),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_USER_AGENT,
                0u,
                dj_internal_net_options_desc_ops_agent),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_VERSION,
                0u,
                dj_internal_net_options_desc_ops_version),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_ENCODING,
                0u,
                dj_internal_net_options_desc_ops_encoding),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_REDIRECTS,
                0u,
                dj_internal_net_options_desc_ops_redirects),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_CONNECT_MS,
                0u,
                dj_internal_net_options_desc_ops_curl_cms),
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_NET_OPTIONS_DESC_CURL_IF_VERBOSE,
                0u,
                dj_internal_net_options_desc_ops_verbose),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_net_options_desc_curl_fields[] =
{
    D_NET_OPTIONS_DESC_SEEN("timeout_ms", "timeout", D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("connect_timeout_ms", "connect timeout",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("follow_redirects", "follows redirects",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("max_redirects", "redirects at most",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("verify_tls", "verifies TLS",
                            D_DESC_LAYER_POLICY, 1u),
    D_NET_OPTIONS_DESC_SEEN("verbose", "verbose", D_DESC_LAYER_POLICY, 3u),
    D_NET_OPTIONS_DESC_SEEN("accept_encoding", "encodings accepted",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("user_agent", "user agent",
                            D_DESC_LAYER_IDENTITY, 2u),
    D_NET_OPTIONS_DESC_SEEN("http_version", "HTTP version",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("proxy_host", "proxy", D_DESC_LAYER_IDENTITY, 1u),
    D_NET_OPTIONS_DESC_SEEN("proxy_user", "proxy's user",
                            D_DESC_LAYER_IDENTITY, 2u),
    D_NET_OPTIONS_DESC_SEEN("proxy_password_set", "proxy has a password",
                            D_DESC_LAYER_POLICY, 2u),
    D_NET_OPTIONS_DESC_SEEN("proxy", "proxy's text", D_DESC_LAYER_IDENTITY,
                            3u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_curl_options =
{
    "curl_options",
    "curl options",
    D_DESC_UNITS_TABLE(dj_internal_net_options_desc_curl_units),
    D_DESC_FIELDS_TABLE(dj_internal_net_options_desc_curl_fields),
    d_internal_net_options_desc_curl_plan,
    d_internal_net_options_desc_curl_read,
    NULL
};

#endif  // D_INTERNAL_DESC_OF_NET_OPTIONS


//==============================================================================
// 7.  LAYOUT
//==============================================================================

/*
d_desc_of_net_options_layout
  The layout rows of net's protocols' options as this library was built: the
header's table, compiled with the library's knobs.
*/
size_t
d_desc_of_net_options_layout(
    const struct dj_desc_of_layout** _rows
)
{
    return d_desc_of_net_options_layout_here(_rows);
}
