/*******************************************************************************
* djinterp [net]                                                           tls.h
*
* The shared TLS kernel: tier 0 of the TLS modules.
*   Everything TLS clients, servers, and test doubles share that needs no
* TLS library, plus the contract through which a library is plugged in:
*     - error codes, and the protocol vocabulary as data            [2, 3]
*     - peer-verification policy and results                           [4]
*     - RFC 9525 identity matching, IP literals, and SNI               [5]
*     - ALPN lists, and telling TLS from plaintext by its first bytes  [6]
*     - PEM, base64, and SHA-256 certificate fingerprints              [7]
*     - configuration, validated and resolved into a plan              [8]
*     - the sans-I/O engine interface a TLS library is bound through   [9]
*     - contexts and sessions: the pump, the kernel's own checks, and a
*       session as a net.h connection over any other                  [10]
*   THE KERNEL LINKS NO TLS LIBRARY AND NEVER OPENS A SOCKET. An engine - a
* derived module wrapping OpenSSL or another library - turns ciphertext
* into plaintext and back. The kernel moves every byte between it and the
* net.h connection a session runs over, and checks names, pins, versions,
* and ALPN itself, so a session behaves the same under every engine. The
* kernel allocates nothing; engines allocate.
*   A session is itself a net.h connection, over its plaintext, so whatever
* runs over a socket runs over TLS unchanged - and over a session, another
* session. TLS may begin on a connection that has already carried
* plaintext, which is what STARTTLS-style upgrades build on; the upgrade
* commands themselves belong to the protocol modules that speak them.
*   Text spans are dj_pack_text and byte spans dj_pack_bytes, from
* sink_common.h. Every declaration has C linkage.
*   Build configuration comes from cfg_tls.h; environment detection for the
* engines from env_ssl.h.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/tls/tls.h"
*     #include "djinterp/modules/net/c/tls/tls_openssl.h"
*     struct dj_tls_config  cfg;
*     d_tls_config_init(&cfg, D_TLS_ROLE_CLIENT);
*     d_tls_context_init(&ctx, d_tls_engine_openssl(), &cfg);
*     d_tls_session_init(&s, &ctx, transport,
*                        d_pack_text_from_cstr("example.com"));
*     d_tls_session_handshake(&s);
*     d_net_write_all(&s.base, data, size, &written);
*   The session is itself a net.h connection over its transport. A NULL engine
* reports D_TLS_ERROR_UNSUPPORTED rather than failing to compile.
*
* OPTIONS
* -------
*   Each context's dj_tls_config: verification, trust, identity, pins, versions,
* ALPN and the rest, validated by d_tls_config_plan. d_tls_config_init's
* defaults verify the peer.
*
* CONFIGURATION
* -------------
*   cfg_tls.h's: D_CFG_TLS_IO_BUFFER, D_CFG_TLS_PINS_MAX, D_CFG_TLS_ALLOW_LEGACY
* and D_CFG_TLS_KEYLOG bound what a configuration may ask. Where
* D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it compiles to
* nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of
* the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/tls/tls.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROTOCOL CONSTANTS
    ------------------
    1.  Record layer
         1.  D_TLS_RECORD_HEADER_SIZE
         2.  D_TLS_RECORD_PLAINTEXT_MAX
         3.  D_TLS_RECORD_CIPHERTEXT_MAX
    2.  Names and identities
         1.  D_TLS_HOSTNAME_MAX
         2.  D_TLS_LABEL_MAX
         3.  D_TLS_IP_TEXT_MAX
         4.  D_TLS_IP_MAX
         5.  D_TLS_ALPN_PROTOCOL_MAX
         6.  D_TLS_ALPN_LIST_MAX
    3.  Fingerprints and pins
         1.  D_TLS_FINGERPRINT_LENGTH
         2.  D_TLS_FINGERPRINT_TEXT_LENGTH
         3.  D_TLS_PINS_MAX
    4.  Kernel buffers
         1.  D_TLS_IO_CAPACITY
         2.  D_TLS_CIPHER_NAME_MAX
2.  ERRORS
    ------
    1.  Error codes
         1.  dj_tls_error
         2.  D_TLS_ERROR_MECHANICAL_FLOOR
    2.  Error queries
3.  PROTOCOL VOCABULARY
    -------------------
    1.  Versions
         1.  dj_tls_version
         2.  D_TLS_VERSION_NEWEST
         3.  D_TLS_VERSION_FLOOR
    2.  Roles and backends
         1.  dj_tls_role
         2.  dj_tls_backend
    3.  Records and alerts
         1.  dj_tls_content_type
         2.  dj_tls_alert
         3.  D_TLS_ALERT_NONE
    4.  Vocabulary operations
4.  PEER VERIFICATION
    -----------------
    1.  Policy and results
         1.  dj_tls_verify_mode
         2.  dj_tls_verify_flag
    2.  Verification operations
5.  IDENTITIES
    ----------
    1.  Presented identifiers
         1.  dj_tls_name_kind
         2.  dj_tls_peer_name
    2.  Host names and addresses
    3.  Identity matching
6.  WIRE HELPERS
    ------------
    1.  Application-layer protocol negotiation
    2.  Stream sniffing
         1.  dj_tls_sniff_result
         2.  dj_tls_record_header
    3.  Sniffing operations
7.  CERTIFICATES AND TRUST
    ----------------------
    1.  PEM
         1.  dj_tls_pem_block
    2.  PEM operations
    3.  Fingerprints
    4.  Platform trust stores
8.  CONFIGURATION
    -------------
    1.  Configuration records
         1.  dj_tls_keylog_fn
         2.  dj_tls_config
         3.  dj_tls_plan
    2.  Configuration operations
9.  ENGINES
    -------
    1.  Engine vocabulary
         1.  dj_tls_engine_feature
         2.  dj_tls_info
    2.  Engine operations
         1.  dj_tls_engine_context_create_fn
         2.  dj_tls_engine_context_destroy_fn
         3.  dj_tls_engine_session_create_fn
         4.  dj_tls_engine_session_destroy_fn
         5.  dj_tls_engine_feed_fn
         6.  dj_tls_engine_drain_fn
         7.  dj_tls_engine_step_fn
         8.  dj_tls_engine_read_fn
         9.  dj_tls_engine_write_fn
         10. dj_tls_engine_describe_fn
         11. dj_tls_engine_peer_name_fn
         12. dj_tls_engine_peer_certificate_fn
         13. dj_tls_engine_session_resume_fn
    3.  The engine interface
         1.  dj_tls_engine
10. CONTEXTS AND SESSIONS
    ---------------------
    1.  Contexts
         1.  dj_tls_context
    2.  Context operations
    3.  Sessions
         1.  dj_tls_state
         2.  dj_tls_want
         3.  dj_tls_session
    4.  Session operations
    5.  Sessions as connections
*/

#ifndef DJINTERP_C_NET_TLS_H
#define DJINTERP_C_NET_TLS_H 1

// std
#include <stddef.h>                        // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text, dj_pack_bytes
#include "../../config/c/tls/cfg_tls.h"      // D_INTERNAL_TLS_*
#include "../net_common.h"                   // dj_net_error
#include "../../config/c/cfg_net.h"          // D_INTERNAL_NET_REQUIRE_BACKENDS
#include "./tls_codes.h"                     // its enums' values
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint8_t,
                                                      // uint16_t, uint32_t,
                                                      // uint64_t


// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

#if !defined(D_EXTERN_C_BEGIN) || !defined(D_EXTERN_C_END)
    #error "tls.h requires D_EXTERN_C_BEGIN/D_EXTERN_C_END from djinterp.h"
#endif

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PROTOCOL CONSTANTS
//==============================================================================
// numbers the specifications fix - RFC 9846 (TLS 1.3), RFC 5246 (TLS 1.2),
// RFC 1035 (host names), RFC 7301 (ALPN) - and the two sizes cfg_tls.h
// chooses. None depends on a TLS library.

// 1.1    Record layer
//------------------------------------------------------------------------------
// 1.1.1
// D_TLS_RECORD_HEADER_SIZE
//   constant: the size of a TLS record header: type, version, and length.
#define D_TLS_RECORD_HEADER_SIZE      5

// 1.1.2
// D_TLS_RECORD_PLAINTEXT_MAX
//   constant: the most plaintext one record carries, 2^14 (RFC 9846 section
// 5.1).
#define D_TLS_RECORD_PLAINTEXT_MAX    16384

// 1.1.3
// D_TLS_RECORD_CIPHERTEXT_MAX
//   constant: the longest record body any version permits, 2^14 + 2048 (RFC
// 5246 section 6.2.3). TLS 1.3 narrows it to 2^14 + 256.
#define D_TLS_RECORD_CIPHERTEXT_MAX   18432

// 1.2    Names and identities
//------------------------------------------------------------------------------
// 1.2.1
// D_TLS_HOSTNAME_MAX
//   constant: the longest host name in characters, excluding a trailing dot
// (RFC 1035 section 2.3.4).
#define D_TLS_HOSTNAME_MAX            253

// 1.2.2
// D_TLS_LABEL_MAX
//   constant: the longest label of a host name.
#define D_TLS_LABEL_MAX               63

// 1.2.3
// D_TLS_IP_TEXT_MAX
//   constant: the longest IP address literal: an IPv6 address with an IPv4
// tail, "ffff:ffff:ffff:ffff:ffff:ffff:255.255.255.255".
#define D_TLS_IP_TEXT_MAX             45

// 1.2.4
// D_TLS_IP_MAX
//   constant: the size of a binary IP address - 16 octets for IPv6; IPv4
// uses 4.
#define D_TLS_IP_MAX                  16

// 1.2.5
// D_TLS_ALPN_PROTOCOL_MAX
//   constant: the longest ALPN protocol name, in octets (RFC 7301 section
// 3.1).
#define D_TLS_ALPN_PROTOCOL_MAX       255

// 1.2.6
// D_TLS_ALPN_LIST_MAX
//   constant: the longest encoded ALPN protocol list, in octets.
#define D_TLS_ALPN_LIST_MAX           65535

// 1.3    Fingerprints and pins
//------------------------------------------------------------------------------
// 1.3.1
// D_TLS_FINGERPRINT_LENGTH
//   constant: the size of a certificate fingerprint, a SHA-256 digest.
#define D_TLS_FINGERPRINT_LENGTH      32

// 1.3.2
// D_TLS_FINGERPRINT_TEXT_LENGTH
//   constant: the length of a formatted fingerprint, "AB:CD:...:EF",
// excluding its NUL.
#define D_TLS_FINGERPRINT_TEXT_LENGTH 95

// 1.3.3
// D_TLS_PINS_MAX
//   constant: how many fingerprints one configuration may pin (cfg_tls.h).
#define D_TLS_PINS_MAX                D_INTERNAL_TLS_PINS_MAX

// 1.4    Kernel buffers
//------------------------------------------------------------------------------
// 1.4.1
// D_TLS_IO_CAPACITY
//   constant: the size of a session's outbound staging buffer, and of the
// stack buffer each transport read goes through (cfg_tls.h).
#define D_TLS_IO_CAPACITY             D_INTERNAL_TLS_IO_BUFFER

// 1.4.2
// D_TLS_CIPHER_NAME_MAX
//   constant: the capacity of dj_tls_info's cipher-suite name, NUL included.
// The longest registered suite name is well under it.
#define D_TLS_CIPHER_NAME_MAX         64


//==============================================================================
// 2.  ERRORS
//==============================================================================
// two kinds of failure, kept apart as in the other kernels. A FORMAL failure
// says the TLS exchange, the peer, or the configuration is at fault: the same
// call fails the same way again. A MECHANICAL failure says the machinery ran
// short - a buffer, a transport that would block or broke, memory, the
// library itself - and the exchange may be sound. The ranges are disjoint,
// so "may I retry?" is a range test.

// 2.1    Error codes
//------------------------------------------------------------------------------
// 2.1.1
// dj_tls_error
//   enum: the result of every fallible operation in this module. Values are
// pinned. The less obvious ones:
//     NOT_FOUND          a search came up empty: no further PEM block, no ALPN
//                        protocol in common, no server name for an address.
//     NOT_TLS            the peer's first bytes are not a TLS record: it is
//                        speaking something else, usually plaintext.
//     TRUNCATED          the transport ended before the TLS stream did: the
//                        peer hung up mid-handshake, or data may be missing.
//     CLOSED             the orderly end: the peer sent close_notify.
//     INSECURE           the configuration asks for a protocol version this
//                        build refuses as insecure: SSL 3.0 always (RFC 7568),
//                        TLS 1.0 and 1.1 unless D_CFG_TLS_ALLOW_LEGACY
//                        (RFC 8996). Added 2026.10.31; it was UNSUPPORTED.
//     WANT_READ          an engine needs more ciphertext. It passes only from
//                        an engine to the kernel; no session call returns it.
// Values: tls_codes.h, 4.
enum dj_tls_error
{
    D_TLS_OK                     = D_TLS_OK_V,

    // formal: the exchange, the peer, or the configuration is at fault
    D_TLS_ERROR_INVALID_ARGUMENT = D_TLS_ERROR_INVALID_ARGUMENT_V,
    D_TLS_ERROR_MALFORMED        = D_TLS_ERROR_MALFORMED_V,
    D_TLS_ERROR_NOT_FOUND        = D_TLS_ERROR_NOT_FOUND_V,
    D_TLS_ERROR_UNSUPPORTED      = D_TLS_ERROR_UNSUPPORTED_V,
    D_TLS_ERROR_CONFIG           = D_TLS_ERROR_CONFIG_V,
    D_TLS_ERROR_STATE            = D_TLS_ERROR_STATE_V,
    D_TLS_ERROR_NOT_TLS          = D_TLS_ERROR_NOT_TLS_V,
    D_TLS_ERROR_HANDSHAKE        = D_TLS_ERROR_HANDSHAKE_V,
    D_TLS_ERROR_VERIFY           = D_TLS_ERROR_VERIFY_V,
    D_TLS_ERROR_PROTOCOL         = D_TLS_ERROR_PROTOCOL_V,
    D_TLS_ERROR_TRUNCATED        = D_TLS_ERROR_TRUNCATED_V,
    D_TLS_ERROR_INSECURE         = D_TLS_ERROR_INSECURE_V,

    // mechanical: the machinery ran short
    D_TLS_ERROR_BUFFER_TOO_SMALL = D_TLS_ERROR_BUFFER_TOO_SMALL_V,
    D_TLS_ERROR_WOULD_BLOCK      = D_TLS_ERROR_WOULD_BLOCK_V,
    D_TLS_ERROR_TRANSPORT        = D_TLS_ERROR_TRANSPORT_V,
    D_TLS_ERROR_CLOSED           = D_TLS_ERROR_CLOSED_V,
    D_TLS_ERROR_WANT_READ        = D_TLS_ERROR_WANT_READ_V,
    D_TLS_ERROR_OUT_OF_MEMORY    = D_TLS_ERROR_OUT_OF_MEMORY_V,
    D_TLS_ERROR_BACKEND          = D_TLS_ERROR_BACKEND_V
};

// 2.1.2
// D_TLS_ERROR_MECHANICAL_FLOOR
//   constant: the lowest mechanical error value.
#define D_TLS_ERROR_MECHANICAL_FLOOR 0x100

// 2.2    Error queries
//------------------------------------------------------------------------------
// pure lookups; they never fail. d_tls_error_name returns the enumerator's
// name without its prefix ("VERIFY"), or NULL for a value outside the
// enum. The two predicates classify a value by range; OK is neither.
// d_tls_error_to_net gives the dj_net_error an error maps to, by the rules
// net.h gives with it; D_NET_ERROR_UNKNOWN for a value outside the enum.
/**
 * @brief Gives an error's enumerator name without its prefix, as "VERIFY".
 *
 * @param[in] _error  the error.
 * @return the name, static; NULL for a value outside the enum.
 */
const char*
d_tls_error_name(
    enum dj_tls_error _error
);

/**
 * @brief Whether a failure is formal: the TLS protocol's, not the transport's
 *        or the caller's.
 *
 * @param[in] _error  the error.
 * @return true above D_TLS_OK and below the mechanical floor; false otherwise,
 *         OK included.
 */
bool
d_tls_error_is_formal(
    enum dj_tls_error _error
);

/**
 * @brief Whether a failure is mechanical: the transport's, the caller's or the
 *        backend's.
 *
 * @param[in] _error  the error.
 * @return true from D_TLS_ERROR_MECHANICAL_FLOOR on; false otherwise.
 */
bool
d_tls_error_is_mechanical(
    enum dj_tls_error _error
);

/**
 * @brief Maps an error to the dj_net_error net.h's rules give it.
 *
 * @param[in] _error  the error.
 * @return the error; D_NET_ERROR_UNKNOWN for a value outside the enum.
 */
enum dj_net_error
d_tls_error_to_net(
    enum dj_tls_error _error
);


//==============================================================================
// 3.  PROTOCOL VOCABULARY
//==============================================================================
// the names TLS gives things: protocol versions (as their wire code points),
// the two roles, the libraries an engine may wrap, record content types, and
// alerts. Engines translate their library's constants into these, so an
// application reads one vocabulary whichever library runs underneath.

// 3.1    Versions
//------------------------------------------------------------------------------
// 3.1.1
// dj_tls_version
//   enum: a protocol version, valued by its wire code point. SSL 3.0 is named
// so it can be reported and refused; it is never negotiated (RFC 7568), and
// SSL 2.0 is not named at all. Values: tls_codes.h, 1.
enum dj_tls_version
{
    D_TLS_VERSION_NONE   = D_TLS_VERSION_NONE_V,
    D_TLS_VERSION_SSL3   = D_TLS_VERSION_SSL3_V,
    D_TLS_VERSION_TLS1_0 = D_TLS_VERSION_TLS1_0_V,
    D_TLS_VERSION_TLS1_1 = D_TLS_VERSION_TLS1_1_V,
    D_TLS_VERSION_TLS1_2 = D_TLS_VERSION_TLS1_2_V,
    D_TLS_VERSION_TLS1_3 = D_TLS_VERSION_TLS1_3_V
};

// 3.1.2
// D_TLS_VERSION_NEWEST
//   constant: the newest version the kernel knows. A configuration whose
// maximum is D_TLS_VERSION_NONE resolves to it, and engines may lower it.
#define D_TLS_VERSION_NEWEST D_TLS_VERSION_TLS1_3

// 3.1.3
// D_TLS_VERSION_FLOOR
//   constant: the default minimum version, TLS 1.2, per RFC 8996 and
// RFC 9325.
#define D_TLS_VERSION_FLOOR  D_TLS_VERSION_TLS1_2

// 3.2    Roles and backends
//------------------------------------------------------------------------------
// 3.2.1
// dj_tls_role
//   enum: which end of the handshake a context plays. Zero is not a role, so
// a configuration left zeroed fails validation instead of guessing.
enum dj_tls_role
{
    D_TLS_ROLE_CLIENT = 1,
    D_TLS_ROLE_SERVER = 2
};

// 3.2.2
// dj_tls_backend
//   enum: the TLS library behind an engine. Values equal env_tls.h's
// D_ENV_TLS_BACKEND_* identifiers, so a run-time answer compares with a
// compile-time one; OTHER covers test doubles and out-of-tree engines.
// Values: tls_codes.h, 5.
enum dj_tls_backend
{
    D_TLS_BACKEND_NONE            = D_TLS_BACKEND_NONE_V,
    D_TLS_BACKEND_OPENSSL         = D_TLS_BACKEND_OPENSSL_V,
    D_TLS_BACKEND_MBEDTLS         = D_TLS_BACKEND_MBEDTLS_V,
    D_TLS_BACKEND_GNUTLS          = D_TLS_BACKEND_GNUTLS_V,
    D_TLS_BACKEND_WOLFSSL         = D_TLS_BACKEND_WOLFSSL_V,
    D_TLS_BACKEND_SCHANNEL        = D_TLS_BACKEND_SCHANNEL_V,
    D_TLS_BACKEND_SECURETRANSPORT = D_TLS_BACKEND_SECURETRANSPORT_V,
    D_TLS_BACKEND_OTHER           = D_TLS_BACKEND_OTHER_V
};

// 3.3    Records and alerts
//------------------------------------------------------------------------------
// 3.3.1
// dj_tls_content_type
//   enum: the content type in a record header (RFC 9846 section 5.1).
// Values: tls_codes.h, 2.
enum dj_tls_content_type
{
    D_TLS_CONTENT_CHANGE_CIPHER_SPEC = D_TLS_CONTENT_CHANGE_CIPHER_SPEC_V,
    D_TLS_CONTENT_ALERT              = D_TLS_CONTENT_ALERT_V,
    D_TLS_CONTENT_HANDSHAKE          = D_TLS_CONTENT_HANDSHAKE_V,
    D_TLS_CONTENT_APPLICATION_DATA   = D_TLS_CONTENT_APPLICATION_DATA_V,
    D_TLS_CONTENT_HEARTBEAT          = D_TLS_CONTENT_HEARTBEAT_V
};

// 3.3.2
// dj_tls_alert
//   enum: alert descriptions (RFC 9846 section 6). Values retired by TLS 1.3
// are kept, since a TLS 1.2 peer may still send them; tls_codes.h, 3, where
// the values are, marks them.
enum dj_tls_alert
{
    D_TLS_ALERT_CLOSE_NOTIFY             = D_TLS_ALERT_CLOSE_NOTIFY_V,
    D_TLS_ALERT_UNEXPECTED_MESSAGE       = D_TLS_ALERT_UNEXPECTED_MESSAGE_V,
    D_TLS_ALERT_BAD_RECORD_MAC           = D_TLS_ALERT_BAD_RECORD_MAC_V,
    D_TLS_ALERT_DECRYPTION_FAILED        = D_TLS_ALERT_DECRYPTION_FAILED_V,
    D_TLS_ALERT_RECORD_OVERFLOW          = D_TLS_ALERT_RECORD_OVERFLOW_V,
    D_TLS_ALERT_DECOMPRESSION_FAILURE    = D_TLS_ALERT_DECOMPRESSION_FAILURE_V,
    D_TLS_ALERT_HANDSHAKE_FAILURE        = D_TLS_ALERT_HANDSHAKE_FAILURE_V,
    D_TLS_ALERT_NO_CERTIFICATE           = D_TLS_ALERT_NO_CERTIFICATE_V,
    D_TLS_ALERT_BAD_CERTIFICATE          = D_TLS_ALERT_BAD_CERTIFICATE_V,
    D_TLS_ALERT_UNSUPPORTED_CERTIFICATE =
        D_TLS_ALERT_UNSUPPORTED_CERTIFICATE_V,
    D_TLS_ALERT_CERTIFICATE_REVOKED      = D_TLS_ALERT_CERTIFICATE_REVOKED_V,
    D_TLS_ALERT_CERTIFICATE_EXPIRED      = D_TLS_ALERT_CERTIFICATE_EXPIRED_V,
    D_TLS_ALERT_CERTIFICATE_UNKNOWN      = D_TLS_ALERT_CERTIFICATE_UNKNOWN_V,
    D_TLS_ALERT_ILLEGAL_PARAMETER        = D_TLS_ALERT_ILLEGAL_PARAMETER_V,
    D_TLS_ALERT_UNKNOWN_CA               = D_TLS_ALERT_UNKNOWN_CA_V,
    D_TLS_ALERT_ACCESS_DENIED            = D_TLS_ALERT_ACCESS_DENIED_V,
    D_TLS_ALERT_DECODE_ERROR             = D_TLS_ALERT_DECODE_ERROR_V,
    D_TLS_ALERT_DECRYPT_ERROR            = D_TLS_ALERT_DECRYPT_ERROR_V,
    D_TLS_ALERT_EXPORT_RESTRICTION       = D_TLS_ALERT_EXPORT_RESTRICTION_V,
    D_TLS_ALERT_PROTOCOL_VERSION         = D_TLS_ALERT_PROTOCOL_VERSION_V,
    D_TLS_ALERT_INSUFFICIENT_SECURITY    = D_TLS_ALERT_INSUFFICIENT_SECURITY_V,
    D_TLS_ALERT_INTERNAL_ERROR           = D_TLS_ALERT_INTERNAL_ERROR_V,
    D_TLS_ALERT_INAPPROPRIATE_FALLBACK   = D_TLS_ALERT_INAPPROPRIATE_FALLBACK_V,
    D_TLS_ALERT_USER_CANCELED            = D_TLS_ALERT_USER_CANCELED_V,
    D_TLS_ALERT_NO_RENEGOTIATION         = D_TLS_ALERT_NO_RENEGOTIATION_V,
    D_TLS_ALERT_MISSING_EXTENSION        = D_TLS_ALERT_MISSING_EXTENSION_V,
    D_TLS_ALERT_UNSUPPORTED_EXTENSION    = D_TLS_ALERT_UNSUPPORTED_EXTENSION_V,
    D_TLS_ALERT_CERTIFICATE_UNOBTAINABLE =
        D_TLS_ALERT_CERTIFICATE_UNOBTAINABLE_V,
    D_TLS_ALERT_UNRECOGNIZED_NAME        = D_TLS_ALERT_UNRECOGNIZED_NAME_V,
    D_TLS_ALERT_BAD_CERTIFICATE_STATUS_RESPONSE =
        D_TLS_ALERT_BAD_CERTIFICATE_STATUS_RESPONSE_V,
    D_TLS_ALERT_BAD_CERTIFICATE_HASH_VALUE =
        D_TLS_ALERT_BAD_CERTIFICATE_HASH_VALUE_V,
    D_TLS_ALERT_UNKNOWN_PSK_IDENTITY     = D_TLS_ALERT_UNKNOWN_PSK_IDENTITY_V,
    D_TLS_ALERT_CERTIFICATE_REQUIRED     = D_TLS_ALERT_CERTIFICATE_REQUIRED_V,
    D_TLS_ALERT_GENERAL_ERROR            = D_TLS_ALERT_GENERAL_ERROR_V,
    D_TLS_ALERT_NO_APPLICATION_PROTOCOL  = D_TLS_ALERT_NO_APPLICATION_PROTOCOL_V
};

// 3.3.3
// D_TLS_ALERT_NONE
//   constant: "no alert", for the alert fields of dj_tls_info. Alert values
// are carried as int32_t there so this can sit outside the 0..255 range.
#define D_TLS_ALERT_NONE (-1)

// 3.4    Vocabulary operations
//------------------------------------------------------------------------------
// pure lookups; they never fail.
//   d_tls_version_name gives the conventional log spelling - "TLSv1.3",
// "SSLv3" - or NULL for NONE or an unknown value. d_tls_version_is_known is
// true for SSL3 through TLS1_3; d_tls_version_is_deprecated is true for SSL3,
// TLS1_0, and TLS1_1 (RFC 8996). d_tls_version_from_name reads the spellings
// found in configuration files, case-insensitively - "TLSv1.2", "TLS1.2",
// "tls 1.2", "TLS_1_2", "1.2", "SSLv3" - and returns NONE for anything else.
//   d_tls_alert_name gives the RFC name ("close_notify"), or NULL for an
// unassigned value or D_TLS_ALERT_NONE. d_tls_alert_error says what an alert
// means for a session: close_notify is CLOSED; certificate
// complaints are VERIFY; failures to agree on parameters are
// HANDSHAKE; internal_error is BACKEND; the rest, unknown values
// included, are PROTOCOL. D_TLS_ALERT_NONE maps to OK.
/**
 * @brief Gives a version's conventional log spelling, as "TLSv1.3".
 *
 * @param[in] _version  the version.
 * @return the spelling, static; NULL for NONE and an unknown value.
 */
const char*
d_tls_version_name(
    enum dj_tls_version _version
);

/**
 * @brief Whether a version is one the kernel can name, SSL 3.0 through TLS 1.3.
 *
 * @param[in] _version  the version.
 * @return true if it is; false otherwise.
 */
bool
d_tls_version_is_known(
    enum dj_tls_version _version
);

/**
 * @brief Whether a version is retired: SSL 3.0 (RFC 7568), TLS 1.0 and 1.1 (RFC
 *        8996).
 *
 * @param[in] _version  the version.
 * @return true if it is; false otherwise.
 */
bool
d_tls_version_is_deprecated(
    enum dj_tls_version _version
);

/**
 * @brief Reads a version as configuration files spell it, in any case:
 *        "TLSv1.2", "TLS1.2", "tls 1.2", "TLS_1_2", "1.2", "SSLv3".
 *
 * @param[in] _name  the spelling.
 * @return the version; D_TLS_VERSION_NONE for anything else.
 */
enum dj_tls_version
d_tls_version_from_name(
    struct dj_pack_text _name
);

/**
 * @brief Names a role.
 *
 * @param[in] _role  the role.
 * @return "client" or "server", static; NULL for a value outside the enum.
 */
const char*
d_tls_role_name(
    enum dj_tls_role _role
);

/**
 * @brief Names a backend, as env_tls.h's D_ENV_TLS_BACKEND_NAME does.
 *
 * @param[in] _backend  the backend.
 * @return the name, static; NULL for a value outside the enum.
 */
const char*
d_tls_backend_name(
    enum dj_tls_backend _backend
);

/**
 * @brief Gives an alert's RFC name, as "close_notify".
 *
 * @param[in] _alert  the alert's number.
 * @return the name, static; NULL for an unassigned value and D_TLS_ALERT_NONE.
 */
const char*
d_tls_alert_name(
    int32_t _alert
);

/**
 * @brief Gives what an alert means for a session.
 *
 * @param[in] _alert  the alert's number.
 * @return D_TLS_OK for D_TLS_ALERT_NONE; CLOSED for close_notify; VERIFY for
 *         complaints about a certificate; HANDSHAKE for failures to agree on
 *         parameters; BACKEND for internal_error; PROTOCOL for the rest,
 *         unknown values included.
 */
enum dj_tls_error
d_tls_alert_error(
    int32_t _alert
);


//==============================================================================
// 4.  PEER VERIFICATION
//==============================================================================
// what a configuration asks of the peer, and what the session learned. The
// policy is one of three modes. The result is a set of flags, one per reason
// a peer can fail: the engine reports what its library found in the chain,
// and the kernel adds what it checks itself - the host name, pinned
// fingerprints, certificate presence - so a result reads the same whichever
// library produced it.

// 4.1    Policy and results
//------------------------------------------------------------------------------
// 4.1.1
// dj_tls_verify_mode
//   enum: how hard to check the peer.
//     NONE      accept any peer, unauthenticated. Servers default to this, as
//               they seldom ask clients for certificates.
//     OPTIONAL  server only: ask for a client certificate and verify it if
//               one arrives, but proceed without one.
//     REQUIRED  verify the peer, failing the handshake without a valid
//               certificate. Clients default to this.
enum dj_tls_verify_mode
{
    D_TLS_VERIFY_NONE     = 0,
    D_TLS_VERIFY_OPTIONAL = 1,
    D_TLS_VERIFY_REQUIRED = 2
};

// 4.1.2
// dj_tls_verify_flag
//   enum: bits of a verification result (dj_tls_info.verify). A result of
// D_TLS_VERIFY_FLAG_NONE means every check performed passed. NOT_PERFORMED
// marks a peer that was never authenticated - verification off, or an
// optional client certificate that did not arrive - and is not a failure by
// itself. OTHER stands for any library reason without a flag of its own.
// Values: tls_codes.h, 6.
enum dj_tls_verify_flag
{
    D_TLS_VERIFY_FLAG_NONE              = D_TLS_VERIFY_FLAG_NONE_V,
    D_TLS_VERIFY_FLAG_NOT_PERFORMED     = D_TLS_VERIFY_FLAG_NOT_PERFORMED_V,
    D_TLS_VERIFY_FLAG_NO_CERTIFICATE    = D_TLS_VERIFY_FLAG_NO_CERTIFICATE_V,
    D_TLS_VERIFY_FLAG_UNTRUSTED         = D_TLS_VERIFY_FLAG_UNTRUSTED_V,
    D_TLS_VERIFY_FLAG_SELF_SIGNED       = D_TLS_VERIFY_FLAG_SELF_SIGNED_V,
    D_TLS_VERIFY_FLAG_EXPIRED           = D_TLS_VERIFY_FLAG_EXPIRED_V,
    D_TLS_VERIFY_FLAG_NOT_YET_VALID     = D_TLS_VERIFY_FLAG_NOT_YET_VALID_V,
    D_TLS_VERIFY_FLAG_REVOKED           = D_TLS_VERIFY_FLAG_REVOKED_V,
    D_TLS_VERIFY_FLAG_BAD_SIGNATURE     = D_TLS_VERIFY_FLAG_BAD_SIGNATURE_V,
    D_TLS_VERIFY_FLAG_WRONG_PURPOSE     = D_TLS_VERIFY_FLAG_WRONG_PURPOSE_V,
    D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH = D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH_V,
    D_TLS_VERIFY_FLAG_PIN_MISMATCH      = D_TLS_VERIFY_FLAG_PIN_MISMATCH_V,
    D_TLS_VERIFY_FLAG_OTHER             = D_TLS_VERIFY_FLAG_OTHER_V
};

// 4.2    Verification operations
//------------------------------------------------------------------------------
// pure lookups; they never fail. d_tls_verify_mode_name gives "none",
// "optional", or "required". d_tls_verify_flag_name gives a short phrase for
// a single flag ("hostname mismatch"), or NULL for zero, several bits, or an
// unassigned bit.
/**
 * @brief Names a verification mode.
 *
 * @param[in] _mode  the mode.
 * @return "none", "optional" or "required", static; NULL for a value outside
 *         the enum.
 */
const char*
d_tls_verify_mode_name(
    enum dj_tls_verify_mode _mode
);

/**
 * @brief Gives a short phrase for one verification flag, as "hostname
 *        mismatch".
 *
 * @param[in] _flag  the flag, one bit.
 * @return the phrase, static; NULL for zero, several bits, or an unassigned
 *         bit.
 */
const char*
d_tls_verify_flag_name(
    uint32_t _flag
);

/**
 * @brief Renders a verification result as a comma-separated list of phrases.
 *
 * @note Flags are listed lowest bit first - "untrusted issuer, hostname
 *       mismatch" - and a result of zero renders as "ok". Unassigned bits
 *       render once, as "other". The text is NUL-terminated for logging.
 *       Two-call protocol: with `_out` NULL and `_capacity` 0, only the
 *       length is stored.
 *
 * @param[in]  _flags     the result, a set of dj_tls_verify_flag bits.
 * @param[out] _out       the destination, or NULL to measure.
 * @param[in]  _capacity  the size of `_out` in bytes; it must exceed the
 *                        text length.
 * @param[out] _out_size  receives the text length, excluding the NUL.
 * @return D_TLS_OK; D_TLS_ERROR_BUFFER_TOO_SMALL, with `*_out_size`
 *         set, if the text and its NUL do not fit; or
 *         D_TLS_ERROR_INVALID_ARGUMENT for a NULL `_out_size`, or a NULL
 *         `_out` with a nonzero `_capacity`.
 */
enum dj_tls_error
d_tls_verify_describe(
    uint32_t _flags,
    char*    _out,
    size_t   _capacity,
    size_t*  _out_size
);


//==============================================================================
// 5.  IDENTITIES
//==============================================================================
// whether a certificate names the host the client meant to reach - the check
// that makes a verified chain mean anything - done once, here, by the rules
// of RFC 9525 (which replaces RFC 6125):
//     - DNS names compare case-insensitively, ignoring one trailing dot.
//     - A wildcard counts only as the entire left-most label, as in
//       "*.example.com". It matches exactly one non-empty label and needs
//       at least two labels after it, so "*.com" matches nothing. Partial
//       wildcards ("w*.example.com") and wildcards elsewhere never match.
//     - An IP address literal matches only an IP address entry, octet for
//       octet, and never a DNS name.
//     - The subject common name is not consulted.
// Engines hand the kernel the peer certificate's subjectAltName entries as
// dj_tls_peer_name values, so every engine enforces the same rules. Host names
// are ASCII: an internationalized name must be converted to A-labels first.

// 5.1    Presented identifiers
//------------------------------------------------------------------------------
// 5.1.1
// dj_tls_name_kind
//   enum: the kind of a subjectAltName entry the kernel understands.
enum dj_tls_name_kind
{
    D_TLS_NAME_DNS = 1,
    D_TLS_NAME_IP  = 2
};

// 5.1.2
// dj_tls_peer_name
//   struct: one subjectAltName entry of a peer certificate, borrowed. For
// D_TLS_NAME_DNS, value holds the dNSName's ASCII characters; for
// D_TLS_NAME_IP, the 4 or 16 octets of the iPAddress.
struct dj_tls_peer_name
{
    enum dj_tls_name_kind kind;
    struct dj_pack_bytes  value;
};

// 5.2    Host names and addresses
//------------------------------------------------------------------------------
// d_tls_hostname_is_valid tests a reference host name: 1 to 253 characters
// in dot-separated labels of 1 to 63 letters, digits, hyphens, and
// underscores, no label beginning or ending with a hyphen, and at most one
// trailing dot. Underscores, invalid in host names proper, are accepted
// because deployed names use them. d_tls_host_is_ip is true when the text is
// an IPv4 or IPv6 address literal as d_tls_ip_parse reads it.
/**
 * @brief Whether a text is a valid reference host name.
 *
 * @note Underscores, invalid in host names proper, are accepted because
 *       deployed names use them.
 *
 * @param[in] _host  the text.
 * @return true for 1 to 253 characters in dot-separated labels of 1 to 63
 *         letters, digits, hyphens and underscores, none beginning or ending
 *         with a hyphen, and at most one trailing dot; false otherwise.
 */
bool
d_tls_hostname_is_valid(
    struct dj_pack_text _host
);

/**
 * @brief Whether a text is an IPv4 or IPv6 address literal, as d_tls_ip_parse()
 *        reads it.
 *
 * @param[in] _host  the text.
 * @return true if it is; false otherwise.
 */
bool
d_tls_host_is_ip(
    struct dj_pack_text _host
);

/**
 * @brief Parses an IP address literal into its binary form.
 *
 * @note IPv4 is strict dotted-quad: four decimal fields of 0 to 255 without
 *       leading zeros, which some libraries read as octal. IPv6 follows RFC
 *       4291 section 2.2: eight groups of one to four hex digits, one "::"
 *       standing for at least one zero group, and an optional dotted-quad
 *       tail. Brackets and zone suffixes ("%eth0") are not accepted; strip
 *       them first.
 *
 * @param[in]  _text        the literal.
 * @param[out] _out         receives the address, 4 octets for IPv4 and 16
 *                          for IPv6; untouched on failure.
 * @param[out] _out_length  receives 4 or 16.
 * @return D_TLS_OK; D_TLS_ERROR_MALFORMED if `_text` is not an
 *         address literal; or D_TLS_ERROR_INVALID_ARGUMENT for NULL
 *         arguments.
 */
enum dj_tls_error
d_tls_ip_parse(
    struct dj_pack_text _text,
    uint8_t             _out[D_TLS_IP_MAX],
    size_t*             _out_length
);

/**
 * @brief Derives the Server Name Indication a client sends for a host.
 *
 * @note RFC 6066 section 3: the name goes without its trailing dot, and
 *       address literals are not permitted, so for them there is no name to
 *       send.
 *
 * @param[in]  _host     the host the client is connecting to.
 * @param[out] _out_sni  receives the name to send, borrowed from `_host`.
 * @return D_TLS_OK; D_TLS_ERROR_NOT_FOUND if `_host` is an address
 *         literal (send no SNI); D_TLS_ERROR_MALFORMED if it is not a valid
 *         host name; or D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_tls_error
d_tls_sni_from_host(
    struct dj_pack_text  _host,
    struct dj_pack_text* _out_sni
);

// 5.3    Identity matching
//------------------------------------------------------------------------------
// pure predicates, by the rules at the head of this section; a malformed
// input on either side never matches. d_tls_hostname_match compares one
// presented DNS name (_pattern, possibly a wildcard) with the reference host.
// d_tls_ip_match compares one presented iPAddress (4 or 16 octets) with a
// reference address literal. d_tls_identity_match is true if any of _count
// presented names matches _host, choosing IP or DNS matching by what _host
// is; _names may be NULL when _count is 0.
/**
 * @brief Whether a presented DNS name, possibly a wildcard, matches a reference
 *        host (RFC 9525, section 6.3).
 *
 * @param[in] _pattern  the presented name.
 * @param[in] _host     the reference host, a host name, never an address.
 * @return true if they are equal, case ignored, or the pattern is "*." over a
 *         suffix of two or more labels equal to all after the host's first
 *         label; false otherwise, and for a malformed input on either side.
 */
bool
d_tls_hostname_match(
    struct dj_pack_text _pattern,
    struct dj_pack_text _host
);

/**
 * @brief Whether a presented iPAddress matches a reference address literal,
 *        octet for octet.
 *
 * @param[in] _presented  the presented address, 4 or 16 octets.
 * @param[in] _host       the reference address literal.
 * @return true if they match, the lengths agreeing; false otherwise, and for a
 *         malformed input on either side.
 */
bool
d_tls_ip_match(
    struct dj_pack_bytes _presented,
    struct dj_pack_text  _host
);

/**
 * @brief Whether any presented name matches a reference host, by IP or DNS
 *        matching as the host is.
 *
 * @param[in] _names  the presented names; NULL when `_count` is 0.
 * @param[in] _count  how many.
 * @param[in] _host   the reference host.
 * @return true if one matches; false otherwise.
 */
bool
d_tls_identity_match(
    const struct dj_tls_peer_name* _names,
    size_t                         _count,
    struct dj_pack_text            _host
);


//==============================================================================
// 6.  WIRE HELPERS
//==============================================================================
// two pieces of TLS wire format worth handling outside any library. ALPN
// lists are built by applications, checked by clients, and chosen from by
// servers, and one library's own selection routine has been the source of a
// memory disclosure (CVE-2024-5535). Stream sniffing tells a TLS record from
// anything else by its first bytes, which turns a plaintext peer on a TLS
// port into D_TLS_ERROR_NOT_TLS instead of a library's "wrong version
// number", and lets a server share one port between TLS and plaintext.

// 6.1    Application-layer protocol negotiation
//------------------------------------------------------------------------------
// an ALPN list travels as its wire encoding (RFC 7301 section 3.1): each
// protocol name as one length octet and 1 to 255 octets, concatenated. It is
// a dj_pack_bytes throughout; protocol names are dj_pack_text, since the
// registered ones ("http/1.1", "h2", "imap", "pop3") are ASCII.
//   d_tls_alpn_is_valid is true for a non-empty list of well-formed entries
// that exactly fills its span, at most D_TLS_ALPN_LIST_MAX octets.
// d_tls_alpn_contains is true if a valid list holds _protocol exactly.
/**
 * @brief Whether an ALPN list in its wire encoding is valid (RFC 7301, section
 *        3.1).
 *
 * @param[in] _list  the list: each name as one length octet and 1 to 255
 *                   octets.
 * @return true for a non-empty list of well-formed entries that exactly fills
 *         its span, at most D_TLS_ALPN_LIST_MAX octets; false otherwise.
 */
bool
d_tls_alpn_is_valid(
    struct dj_pack_bytes _list
);

/**
 * @brief Whether a valid ALPN list holds a protocol name exactly.
 *
 * @param[in] _list      the list, in its wire encoding.
 * @param[in] _protocol  the name, compared case-sensitively.
 * @return true if it does; false otherwise, and for an invalid list.
 */
bool
d_tls_alpn_contains(
    struct dj_pack_bytes _list,
    struct dj_pack_text  _protocol
);

/**
 * @brief Encodes protocol names as an ALPN wire list, in order of preference.
 *
 * @note Two-call protocol: with `_out` NULL and `_capacity` 0, only the
 *       encoded size is stored.
 *
 * @param[in]  _protocols  the protocol names, each 1 to 255 octets.
 * @param[in]  _count      how many; at least one.
 * @param[out] _out        the destination, or NULL to measure.
 * @param[in]  _capacity   the size of `_out` in bytes.
 * @param[out] _out_size   receives the encoded size.
 * @return D_TLS_OK; D_TLS_ERROR_BUFFER_TOO_SMALL, with `*_out_size`
 *         set; D_TLS_ERROR_MALFORMED if a name is empty or too long, or the
 *         list would exceed D_TLS_ALPN_LIST_MAX; or
 *         D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments or a zero
 *         `_count`.
 */
enum dj_tls_error
d_tls_alpn_encode(
    const struct dj_pack_text* _protocols,
    size_t                     _count,
    void*                      _out,
    size_t                     _capacity,
    size_t*                    _out_size
);

/**
 * @brief Steps through an ALPN wire list, one protocol per call.
 *
 * @param[in]     _list          the wire list.
 * @param[in,out] _offset        the cursor, 0 to start; advanced past each
 *                               entry read.
 * @param[out]    _out_protocol  receives the next name, borrowed from
 *                               `_list`.
 * @return D_TLS_OK with a name; D_TLS_ERROR_NOT_FOUND at the end of
 *         the list; D_TLS_ERROR_MALFORMED if the entry at `*_offset` is
 *         empty or overruns the list; or D_TLS_ERROR_INVALID_ARGUMENT for
 *         NULL arguments or an offset past the end.
 */
enum dj_tls_error
d_tls_alpn_next(
    struct dj_pack_bytes _list,
    size_t*              _offset,
    struct dj_pack_text* _out_protocol
);

/**
 * @brief Chooses the protocol a server answers an ALPN offer with.
 *
 * @note The first of the server's protocols that the client also offered
 *       wins (RFC 7301 section 3.2). The result points into `_offered`,
 *       which is where library selection callbacks expect it.
 *
 * @param[in]  _preferred     the server's list, most preferred first.
 * @param[in]  _offered       the list from the client's ClientHello.
 * @param[out] _out_protocol  receives the choice, borrowed from `_offered`.
 * @return D_TLS_OK with a choice; D_TLS_ERROR_NOT_FOUND if the lists
 *         share nothing, which a server answers with no_application_protocol;
 *         D_TLS_ERROR_MALFORMED if either list is invalid; or
 *         D_TLS_ERROR_INVALID_ARGUMENT for a NULL `_out_protocol`.
 */
enum dj_tls_error
d_tls_alpn_select(
    struct dj_pack_bytes _preferred,
    struct dj_pack_bytes _offered,
    struct dj_pack_text* _out_protocol
);

// 6.2    Stream sniffing
//------------------------------------------------------------------------------
// 6.2.1
// dj_tls_sniff_result
//   enum: what the first bytes of a stream are.
//     NEED_MORE  every byte so far fits a TLS stream, but there are too few
//                to be sure; call again with more.
//     TLS        a TLS record header opening a stream: a handshake or an
//                alert record, version 3.x, with a plausible length.
//     SSL2       an SSL 2.0-format ClientHello, which old clients sent to
//                offer newer versions. Engines today refuse it; it is still
//                a TLS peer rather than a plaintext one.
//     NOT_TLS    the bytes cannot open a TLS stream.
enum dj_tls_sniff_result
{
    D_TLS_SNIFF_NEED_MORE = 0,
    D_TLS_SNIFF_TLS       = 1,
    D_TLS_SNIFF_SSL2      = 2,
    D_TLS_SNIFF_NOT_TLS   = 3
};

// 6.2.2
// dj_tls_record_header
//   struct: the decoded header of a TLS record.
struct dj_tls_record_header
{
    uint8_t  content_type;
    uint16_t version;
    uint16_t length;
};

// 6.3    Sniffing operations
//------------------------------------------------------------------------------
// d_tls_sniff judges the first bytes a peer sent, deciding NOT_TLS from as
// little as one byte when that byte already rules TLS out. On TLS, and when
// _out_header is non-NULL, it stores the header of the opening record.
// Given an empty prefix it returns NEED_MORE; it never fails.
/**
 * @brief Judges whether the first bytes a peer sent begin TLS.
 *
 * @param[in]  _prefix      the bytes so far.
 * @param[out] _out_header  on TLS, the opening record's header; may be NULL.
 * @return D_TLS_SNIFF_TLS, D_TLS_SNIFF_NOT_TLS - from one byte when it already
 *         rules TLS out - or D_TLS_SNIFF_NEED_MORE, for an empty prefix too; it
 *         never fails.
 */
enum dj_tls_sniff_result
d_tls_sniff(
    struct dj_pack_bytes         _prefix,
    struct dj_tls_record_header* _out_header
);


//==============================================================================
// 7.  CERTIFICATES AND TRUST
//==============================================================================
// library-independent certificate handling: PEM framing (RFC 7468) and its
// base64 body, SHA-256 fingerprints of DER certificates, and where the
// platform keeps its trusted authorities. Libraries that take only DER -
// the OS-provided ones among them - get it from PEM here, and fingerprints
// are computed by the kernel from the DER an engine hands it, so pins and
// displayed fingerprints mean the same thing under every engine. The
// fingerprint is SHA-256 over the whole certificate, as `openssl x509
// -fingerprint -sha256` prints it.

// 7.1    PEM
//------------------------------------------------------------------------------
// 7.1.1
// dj_tls_pem_block
//   struct: one PEM block, borrowed from the text it was found in: its label
// ("CERTIFICATE", "PRIVATE KEY") and its base64 body, line breaks included.
struct dj_tls_pem_block
{
    struct dj_pack_text label;
    struct dj_pack_text body;
};

// 7.2    PEM operations
//------------------------------------------------------------------------------
/**
 * @brief Finds the next PEM block at or after a cursor.
 *
 * @note A block is a "-----BEGIN <label>-----" line and the matching
 *       "-----END <label>-----" line. Text between blocks, such as the
 *       explanatory lines some tools write, is skipped. Call until
 *       D_TLS_ERROR_NOT_FOUND.
 *
 * @param[in]     _text    the PEM text, such as a whole CA bundle.
 * @param[in,out] _offset  the cursor, 0 to start; advanced past each block,
 *                         or to the end of `_text` on MALFORMED.
 * @param[out]    _out     receives the block, borrowed from `_text`.
 * @return D_TLS_OK with a block; D_TLS_ERROR_NOT_FOUND when no
 *         further BEGIN line exists; D_TLS_ERROR_MALFORMED for a BEGIN line
 *         without its END, as in a truncated file; or
 *         D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments or an offset past
 *         the end.
 */
enum dj_tls_error
d_tls_pem_next(
    struct dj_pack_text      _text,
    size_t*                  _offset,
    struct dj_tls_pem_block* _out
);

/**
 * @brief Decodes a PEM body from base64: to DER, for a certificate.
 *
 * @note Spaces, tabs, and line breaks are skipped; any other character
 *       outside the base64 alphabet is an error, so the header lines of
 *       legacy encrypted keys ("Proc-Type:") are refused rather than
 *       misread. Padding must be complete. Two-call protocol: with `_out`
 *       NULL and `_capacity` 0, only the decoded size is stored.
 *
 * @param[in]  _body      the base64 text, from dj_tls_pem_block.body.
 * @param[out] _out       the destination, or NULL to measure.
 * @param[in]  _capacity  the size of `_out` in bytes.
 * @param[out] _out_size  receives the decoded size.
 * @return D_TLS_OK; D_TLS_ERROR_BUFFER_TOO_SMALL, with `*_out_size`
 *         set; D_TLS_ERROR_MALFORMED for invalid base64; or
 *         D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_tls_error
d_tls_pem_decode(
    struct dj_pack_text _body,
    void*               _out,
    size_t              _capacity,
    size_t*             _out_size
);

// 7.3    Fingerprints
//------------------------------------------------------------------------------
// d_tls_fingerprint_equal compares two fingerprints in constant time, so a
// pin check leaks nothing through timing.
/**
 * @brief Compares two fingerprints in constant time, so a pin check leaks
 *        nothing through timing.
 *
 * @param[in] _a  one fingerprint.
 * @param[in] _b  the other.
 * @return true if they are equal; false otherwise.
 */
bool
d_tls_fingerprint_equal(
    const uint8_t _a[D_TLS_FINGERPRINT_LENGTH],
    const uint8_t _b[D_TLS_FINGERPRINT_LENGTH]
);

/**
 * @brief Computes a certificate's fingerprint: the SHA-256 digest of its DER.
 *
 * @param[in]  _der  the DER-encoded certificate.
 * @param[out] _out  receives the 32-octet digest.
 * @return D_TLS_OK, or D_TLS_ERROR_INVALID_ARGUMENT if `_out` is NULL
 *         or `_der` has a NULL pointer with a nonzero size.
 */
enum dj_tls_error
d_tls_fingerprint_compute(
    struct dj_pack_bytes _der,
    uint8_t              _out[D_TLS_FINGERPRINT_LENGTH]
);

/**
 * @brief Writes a fingerprint as colon-joined uppercase hex, "AB:CD:...:EF".
 *
 * @param[in]  _fingerprint  the 32-octet digest.
 * @param[out] _out          receives the text and a NUL.
 * @return D_TLS_OK, or D_TLS_ERROR_INVALID_ARGUMENT for NULL
 *         arguments.
 */
enum dj_tls_error
d_tls_fingerprint_format(
    const uint8_t _fingerprint[D_TLS_FINGERPRINT_LENGTH],
    char          _out[D_TLS_FINGERPRINT_TEXT_LENGTH + 1]
);

/**
 * @brief Reads a fingerprint as users supply it.
 *
 * @note Accepts 64 hex digits of either case, contiguous or as 32 pairs
 *       joined by colons. Tool output such as "sha256 Fingerprint=AB:CD:..."
 *       is accepted too: when the text holds an '=', only what follows the
 *       last one is read. Surrounding blanks are ignored.
 *
 * @param[in]  _text  the fingerprint text.
 * @param[out] _out   receives the 32-octet digest; untouched on failure.
 * @return D_TLS_OK; D_TLS_ERROR_MALFORMED if `_text` is not a SHA-256
 *         fingerprint; or D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_tls_error
d_tls_fingerprint_parse(
    struct dj_pack_text _text,
    uint8_t             _out[D_TLS_FINGERPRINT_LENGTH]
);

// 7.4    Platform trust stores
//------------------------------------------------------------------------------
// the CA bundle files and certificate directories env_ssl.h lists for this
// platform (D_ENV_SSL_CA_FILES, D_ENV_SSL_CA_DIRS), most likely first, for an
// engine whose library cannot find the platform store itself. They are
// candidates: the kernel opens nothing, and an engine uses the first that
// exists. Each returns a static, NULL-terminated array and stores its length
// in *_out_count when that is non-NULL; the array is empty on platforms with
// an OS store. The conventional overrides are the environment variables
// SSL_CERT_FILE and SSL_CERT_DIR, which an engine consults first.
/**
 * @brief Gives the CA bundle files env_ssl.h lists for this platform, most
 *        likely first.
 *
 * @note They are candidates: the kernel opens nothing, and an engine uses the
 *       first that exists, after SSL_CERT_FILE.
 *
 * @param[out] _out_count  their count, the terminating NULL excluded; may be
 *                         NULL.
 * @return a static, NULL-terminated array; empty on platforms with an OS store.
 */
const char* const*
d_tls_ca_file_candidates(
    size_t* _out_count
);

/**
 * @brief Gives the certificate directories env_ssl.h lists for this platform,
 *        most likely first.
 *
 * @note They are candidates: the kernel opens nothing, and an engine uses the
 *       first that exists, after SSL_CERT_DIR.
 *
 * @param[out] _out_count  their count, the terminating NULL excluded; may be
 *                         NULL.
 * @return a static, NULL-terminated array; empty on platforms with an OS store.
 */
const char* const*
d_tls_ca_dir_candidates(
    size_t* _out_count
);


//==============================================================================
// 8.  CONFIGURATION
//==============================================================================
// everything a context needs to know, in one plain record the caller fills
// and owns. Its pointers are borrowed only for the duration of
// d_tls_context_init - the engine loads files and copies text while creating
// its context - so a configuration may live on the stack.
//   d_tls_config_init gives the safe defaults: TLS 1.2 or newer, a client
// that verifies the server's chain and name against the system's trusted
// authorities, a server that asks nothing of its clients. Weakening any of
// that is an explicit assignment. d_tls_config_validate enforces the rules
// that hold whatever engine runs the configuration, and d_tls_config_plan
// reduces the record to the decisions a handshake acts on, so every engine
// reads the same answers from the same inputs.

// 8.1    Configuration records
//------------------------------------------------------------------------------
// 8.1.1
// dj_tls_keylog_fn
//   function pointer: receives one line of NSS key-log format per secret a
// session derives, for a packet analyzer to decrypt a capture with. The line
// is NUL-terminated and has no newline. Only builds with D_CFG_TLS_KEYLOG
// honour it.
typedef void (*dj_tls_keylog_fn)(void*       _context,
                                 const char* _line);

// 8.1.2
// dj_tls_config
//   struct: a TLS configuration. By group:
//     role, versions     the end this is, and the version window; a maximum
//                        of NONE means the newest the engine supports.
//     verification       the mode, and whether a client also checks the
//                        server's name (the reference host comes from each
//                        session, not from here).
//     trust anchors      the platform store, a PEM bundle file, an OpenSSL
//                        hashed directory, in-memory PEM, or any mix. A
//                        configuration that verifies needs at least one,
//                        unless it trusts pins alone.
//     local identity     a certificate chain (leaf first) and its private
//                        key, each from a file or from memory. Servers need
//                        one; a client supplies one for client
//                        authentication. The key is secret: the kernel never
//                        copies it, and the caller should wipe memory copies
//                        once the context exists.
//     negotiation        cipher strings in the engine's own syntax (NULL for
//                        its defaults) - cipher_list for TLS 1.2 and older,
//                        cipher_suites for TLS 1.3 - and an ALPN wire list,
//                        which a client offers and a server chooses from.
//                        alpn_required fails a handshake that settles on no
//                        protocol.
//     pinning            SHA-256 fingerprints of acceptable peer
//                        certificates. With pin_only false they add a check
//                        to chain verification; with pin_only true they
//                        replace it, which is how a self-signed server is
//                        trusted.
//     diagnostics        the key-log callback and its context.
struct dj_tls_config
{
    enum dj_tls_role        role;
    enum dj_tls_version     min_version;
    enum dj_tls_version     max_version;

    enum dj_tls_verify_mode verify;
    bool                    verify_hostname;

    bool                use_system_trust;
    const char*         ca_file;
    const char*         ca_path;
    struct dj_pack_text ca_pem;

    const char*         certificate_file;
    const char*         private_key_file;
    struct dj_pack_text certificate_pem;
    struct dj_pack_text private_key_pem;

    const char*          cipher_list;
    const char*          cipher_suites;
    struct dj_pack_bytes alpn;
    bool                 alpn_required;

    size_t                 pin_count;
    uint8_t                pins[D_TLS_PINS_MAX][D_TLS_FINGERPRINT_LENGTH];
    bool                   pin_only;

    dj_tls_keylog_fn keylog;
    void*            keylog_context;
};

// 8.1.3
// dj_tls_plan
//   struct: the handshake decisions a configuration implies, resolved once.
// Engines act on these rather than re-deriving them from the configuration:
//     max_version          never NONE; D_TLS_VERSION_NEWEST unless capped,
//                          and lowered by d_tls_context_init to what the
//                          engine supports.
//     verify_chain         validate the peer's chain against the trust
//                          anchors, failing the handshake if it does not
//                          validate. False for NONE, and for pin_only.
//     request_certificate  server: ask the client for a certificate.
//     require_certificate  the peer must present a certificate.
//     verify_hostname      client: the peer must be named for the host.
//     check_pins           the peer certificate must match a pin.
//     offer_alpn           an ALPN list was configured: a client offers it, a
//                          server selects from it.
//     require_alpn         a handshake without an agreed protocol fails.
struct dj_tls_plan
{
    enum dj_tls_role    role;
    enum dj_tls_version min_version;
    enum dj_tls_version max_version;
    bool                verify_chain;
    bool                request_certificate;
    bool                require_certificate;
    bool                verify_hostname;
    bool                check_pins;
    bool                offer_alpn;
    bool                require_alpn;
};

// 8.2    Configuration operations
//------------------------------------------------------------------------------
// d_tls_config_init fills _config with the defaults for _role, clearing
// everything else; a NULL _config is ignored. The defaults are: versions
// D_TLS_VERSION_FLOOR through NONE (newest); for a client, verify REQUIRED
// with verify_hostname; for a server, verify NONE; use_system_trust true.
/**
 * @brief Fills a configuration with a role's defaults, clearing everything
 *        else.
 *
 * @note The defaults: versions D_TLS_VERSION_FLOOR through the newest; for a
 *       client, verification REQUIRED with verify_hostname; for a server, none;
 *       use_system_trust true.
 *
 * @param[out] _config  the configuration; NULL is ignored.
 * @param[in]  _role    the role.
 */
void
d_tls_config_init(
    struct dj_tls_config* _config,
    enum dj_tls_role      _role
);

/**
 * @brief Appends a fingerprint to a configuration's pins.
 *
 * @param[in,out] _config       the configuration.
 * @param[in]     _fingerprint  a 32-octet SHA-256 certificate fingerprint.
 * @return D_TLS_OK; D_TLS_ERROR_BUFFER_TOO_SMALL if D_TLS_PINS_MAX
 *         pins are already set; or D_TLS_ERROR_INVALID_ARGUMENT for NULL
 *         arguments.
 */
enum dj_tls_error
d_tls_config_add_pin(
    struct dj_tls_config* _config,
    const uint8_t         _fingerprint[D_TLS_FINGERPRINT_LENGTH]
);

/**
 * @brief Checks a configuration against the rules every engine shares.
 *
 * @note The rules:
 *       - the role is CLIENT or SERVER;
 *       - the minimum is TLS 1.0 through 1.3, and the maximum NONE or no
 *         lower; SSL 3.0 anywhere, or a minimum below TLS 1.2 in a build
 *         without D_CFG_TLS_ALLOW_LEGACY, is UNSUPPORTED;
 *       - OPTIONAL verification is for servers only;
 *       - a configuration that verifies, other than by pins alone, names a
 *         trust anchor;
 *       - a certificate and its key come together, each from a file or from
 *         memory but not both, and a server has them;
 *       - an ALPN list, if any, is valid, and alpn_required has one;
 *       - pins fit, pin_only has at least one, and pins are not set on a
 *         configuration that does not verify;
 *       - a key-log callback needs a D_CFG_TLS_KEYLOG build;
 *       - paths are non-empty, and cipher strings are printable ASCII.
 *
 * @param[in] _config  the configuration.
 * @return D_TLS_OK if valid; D_TLS_ERROR_INSECURE for a protocol
 *         version this build refuses as insecure; D_TLS_ERROR_UNSUPPORTED
 *         for another request it refuses; D_TLS_ERROR_CONFIG for an
 *         inconsistent one; or D_TLS_ERROR_INVALID_ARGUMENT for a NULL
 *         `_config`, or a span in it with a NULL pointer and a nonzero size.
 */
enum dj_tls_error
d_tls_config_validate(
    const struct dj_tls_config* _config
);

/**
 * @brief Validates a configuration and resolves it into a dj_tls_plan.
 *
 * @param[in]  _config    the configuration.
 * @param[out] _out_plan  receives the plan; untouched on failure.
 * @return D_TLS_OK; a status of d_tls_config_validate if the
 *         configuration is invalid; or D_TLS_ERROR_INVALID_ARGUMENT for NULL
 *         arguments.
 */
enum dj_tls_error
d_tls_config_plan(
    const struct dj_tls_config* _config,
    struct dj_tls_plan*         _out_plan
);


//==============================================================================
// 9.  ENGINES
//==============================================================================
// an engine binds the kernel to one TLS library. It is a table of functions
// - struct dj_tls_engine - that a derived module fills in and exports, and
// that an application hands to d_tls_context_init. The kernel names no
// engine and links against no library; which engines exist is a matter of
// which derived modules a build compiles (cfg_tls.h).
//   ENGINES ARE SANS-I/O. An engine never touches a transport: the kernel
// feeds it the ciphertext it reads, drains the ciphertext it must send, and
// drives it with handshake, read, write, and close steps. Every library can
// be run this way - OpenSSL through memory BIOs, the others through their
// buffer or I/O-callback interfaces - and in return the kernel implements
// once what would otherwise be written per library: blocking and
// non-blocking pumping, short reads and writes, WOULD_BLOCK resumption,
// truncation detection, and the identity, pin, and ALPN checks.
//   The contract, beyond each operation's own:
//     - Every operation of one session is called from one thread at a time.
//       Contexts may be shared across threads only if the engine says so.
//     - A step returns OK, WANT_READ (feed me more ciphertext, then call
//       again), or a failure. Engines never return WOULD_BLOCK or
//       TRANSPORT; the kernel treats either as BACKEND.
//     - Output is never refused: whatever a step produces is buffered inside
//       the engine until drained. The kernel drains before every step.
//     - On failure, an engine queues the alert it sends, if any, for the
//       kernel to deliver, and reports it through describe.
//     - An engine enforces the plan it was given at context creation -
//       versions, chain verification, certificate requests, ALPN - inside
//       the handshake, where a failure can alert the peer. The kernel checks
//       the outcome again afterwards, and checks names and pins itself.

// 9.1    Engine vocabulary
//------------------------------------------------------------------------------
// 9.1.1
// dj_tls_engine_feature
//   enum: bits of dj_tls_engine.features, declaring what an engine can do.
// d_tls_context_init refuses, with UNSUPPORTED, a configuration needing a
// feature its engine lacks.
//     TLS1_3        can negotiate TLS 1.3; without it, maxima are capped at
//                   TLS 1.2.
//     ALPN          can offer and select ALPN protocols.
//     SYSTEM_TRUST  can load the platform's trust store.
//     MEMORY_PEM    can load certificates, keys, and CAs from memory.
//     CLIENT_AUTH   can present and request client certificates.
//     KEYLOG        can report key-log lines.
//     HOSTNAME      checks the peer's name itself during the handshake. An
//                   engine without peer_name must have it; one with both is
//                   checked by the kernel as well.
//     LEGACY        can negotiate TLS 1.0 and 1.1. Values: tls_codes.h, 7.
enum dj_tls_engine_feature
{
    D_TLS_ENGINE_TLS1_3       = D_TLS_ENGINE_TLS1_3_V,
    D_TLS_ENGINE_ALPN         = D_TLS_ENGINE_ALPN_V,
    D_TLS_ENGINE_SYSTEM_TRUST = D_TLS_ENGINE_SYSTEM_TRUST_V,
    D_TLS_ENGINE_MEMORY_PEM   = D_TLS_ENGINE_MEMORY_PEM_V,
    D_TLS_ENGINE_CLIENT_AUTH  = D_TLS_ENGINE_CLIENT_AUTH_V,
    D_TLS_ENGINE_KEYLOG       = D_TLS_ENGINE_KEYLOG_V,
    D_TLS_ENGINE_HOSTNAME     = D_TLS_ENGINE_HOSTNAME_V,
    D_TLS_ENGINE_LEGACY       = D_TLS_ENGINE_LEGACY_V
};

// 9.1.2
// dj_tls_info
//   struct: what a session negotiated and learned, as far as it got:
//     version         the negotiated version, NONE until known.
//     cipher_id       the suite's IANA code point, 0 if unknown.
//     cipher          the suite's name, IANA spelling where the engine knows
//                     it, NUL-terminated; empty if unknown.
//     alpn            the agreed ALPN protocol, alpn_length octets, also
//                     NUL-terminated; empty if none.
//     verify          dj_tls_verify_flag bits; see section 4.
//     alert_sent      the last alert this end sent, or D_TLS_ALERT_NONE.
//     alert_received  the last alert the peer sent, or D_TLS_ALERT_NONE.
//     resumed         the handshake resumed an earlier session.
//     fingerprint     the SHA-256 fingerprint of the peer's certificate,
//                     valid when has_peer_certificate is true.
// Engines fill everything but has_peer_certificate and fingerprint, which
// the kernel computes, and the kernel's own verify bits, which it adds.
struct dj_tls_info
{
    enum dj_tls_version version;
    uint16_t            cipher_id;
    char                cipher[D_TLS_CIPHER_NAME_MAX];
    size_t              alpn_length;
    char                alpn[D_TLS_ALPN_PROTOCOL_MAX + 1];
    uint32_t            verify;
    int32_t             alert_sent;
    int32_t             alert_received;
    bool                resumed;
    bool                has_peer_certificate;
    uint8_t             fingerprint[D_TLS_FINGERPRINT_LENGTH];
};

// 9.2    Engine operations
//------------------------------------------------------------------------------
// 9.2.1
// dj_tls_engine_context_create_fn
//   function pointer: creates the engine's context from a validated
// configuration and its plan, loading trust anchors, the local identity,
// cipher settings, and the ALPN list. It must copy whatever it keeps, since
// neither argument outlives the call. Stores the context in *_out_context and
// returns OK, or returns UNSUPPORTED, CONFIG (a file that does not
// load, a key that does not match its certificate, a cipher string the
// library rejects), OUT_OF_MEMORY, or BACKEND.
typedef enum dj_tls_error (*dj_tls_engine_context_create_fn)(
    const struct dj_tls_config* _config,
    const struct dj_tls_plan*   _plan,
    void**                     _out_context);

// 9.2.2
// dj_tls_engine_context_destroy_fn
//   function pointer: frees a context. Every session made from it has been
// destroyed first.
typedef void (*dj_tls_engine_context_destroy_fn)(void* _context);

// 9.2.3
// dj_tls_engine_session_create_fn
//   function pointer: creates a session in a context. For a client, _host is
// the reference identity to check the peer against, or NULL when the plan
// does not verify host names, and _sni the server name to send, or NULL for
// none; servers receive NULL for both. Both are NUL-terminated and must be
// copied. Stores the session in *_out_session and returns OK, OUT_OF_MEMORY,
// or BACKEND.
typedef enum dj_tls_error (*dj_tls_engine_session_create_fn)(
    void*       _context,
    const char* _host,
    const char* _sni,
    void**      _out_session);

// 9.2.4
// dj_tls_engine_session_destroy_fn
//   function pointer: frees a session, in whatever state it was left.
typedef void (*dj_tls_engine_session_destroy_fn)(void* _session);

// 9.2.5
// dj_tls_engine_feed_fn
//   function pointer: hands the engine ciphertext read from the peer. It must
// take all _size bytes (at least 1), buffering what its next step does not
// consume. Returns OK, OUT_OF_MEMORY, or BACKEND.
typedef enum dj_tls_error (*dj_tls_engine_feed_fn)(void*       _session,
                                                   const void* _data,
                                                   size_t      _size);

// 9.2.6
// dj_tls_engine_drain_fn
//   function pointer: moves up to _capacity bytes of pending outbound
// ciphertext into _buffer, removing them from the engine, and stores the
// count in *_out_size - 0 when nothing is pending. Returns OK or
// BACKEND.
typedef enum dj_tls_error (*dj_tls_engine_drain_fn)(void*   _session,
                                                    void*   _buffer,
                                                    size_t  _capacity,
                                                    size_t* _out_size);

// 9.2.7
// dj_tls_engine_step_fn
//   function pointer: advances the handshake, or queues close_notify. As
// handshake: returns OK once the handshake is complete (and on every call
// after), WANT_READ while it awaits the peer, or a failure. As close: queues
// close_notify and returns OK; calling it twice is harmless.
typedef enum dj_tls_error (*dj_tls_engine_step_fn)(void* _session);

// 9.2.8
// dj_tls_engine_read_fn
//   function pointer: decrypts up to _capacity (at least 1) bytes of
// application data into _buffer. Returns OK with *_out_read at least 1,
// WANT_READ when no complete record is buffered, CLOSED once the
// peer's close_notify arrives, or a failure. Handshake messages that arrive
// after the handshake (session tickets, key updates) are absorbed here.
typedef enum dj_tls_error (*dj_tls_engine_read_fn)(void*   _session,
                                                   void*   _buffer,
                                                   size_t  _capacity,
                                                   size_t* _out_read);

// 9.2.9
// dj_tls_engine_write_fn
//   function pointer: encrypts application data. Returns OK having taken at
// least 1 of _size (at least 1) bytes, storing the count in *_out_written;
// WANT_READ if the engine must hear from the peer first; or a failure.
typedef enum dj_tls_error (*dj_tls_engine_write_fn)(void*       _session,
                                                    const void* _data,
                                                    size_t      _size,
                                                    size_t*     _out_written);

// 9.2.10
// dj_tls_engine_describe_fn
//   function pointer: fills the engine's part of a dj_tls_info (see 9.1.2)
// with what the session knows so far. The kernel resets the record first -
// version NONE, no alerts, verify NOT_PERFORMED - so fields the engine
// cannot tell may be left alone. The verify bits are the chain result alone:
// NONE if the chain validated, NOT_PERFORMED if it was not checked.
typedef void (*dj_tls_engine_describe_fn)(void*              _session,
                                          struct dj_tls_info* _out);

// 9.2.11
// dj_tls_engine_peer_name_fn
//   function pointer: stores the _index-th DNS or IP subjectAltName entry of
// the peer's certificate in *_out, borrowed until the next call into the
// engine, and returns true; returns false past the last entry, or when no
// certificate was presented. Entries of other kinds are skipped.
typedef bool (*dj_tls_engine_peer_name_fn)(void*                   _session,
                                           size_t                  _index,
                                           struct dj_tls_peer_name* _out);

// 9.2.12
// dj_tls_engine_peer_certificate_fn
//   function pointer: stores the DER encoding of the peer's certificate in
// *_out_der, borrowed until the next call into the engine, and returns true;
// returns false when the peer presented none.
typedef bool (*dj_tls_engine_peer_certificate_fn)(
    void*                _session,
    struct dj_pack_bytes* _out_der);

// 9.2.13
// dj_tls_engine_session_resume_fn
//   function pointer: offers a client session, before its handshake, the
// session `_from` - another of the context's, established - to resume, and
// returns OK whether or not the server will take it: the handshake decides,
// and dj_tls_info's resumed reports it. Returns BACKEND when the library
// refuses the offer outright.
typedef enum dj_tls_error (*dj_tls_engine_session_resume_fn)(
    void* _session,
    void* _from);

// 9.3    The engine interface
//------------------------------------------------------------------------------
// 9.3.1
// dj_tls_engine
//   struct: an engine: its name, its library, its features, and its
// operations. Engines are immutable static data. Every operation is required
// except peer_name, which an engine with D_TLS_ENGINE_HOSTNAME may omit;
// peer_certificate, without which pins cannot be checked and fingerprints
// stay unknown; and session_resume, without which d_tls_session_resume offers
// nothing and a session resumes only as the engine itself arranges.
struct dj_tls_engine
{
    const char*                       name;
    enum dj_tls_backend               backend;
    uint32_t                          features;
    dj_tls_engine_context_create_fn   context_create;
    dj_tls_engine_context_destroy_fn  context_destroy;
    dj_tls_engine_session_create_fn   session_create;
    dj_tls_engine_session_destroy_fn  session_destroy;
    dj_tls_engine_feed_fn             feed;
    dj_tls_engine_drain_fn            drain;
    dj_tls_engine_step_fn             handshake;
    dj_tls_engine_read_fn             read;
    dj_tls_engine_write_fn            write;
    dj_tls_engine_step_fn             close;
    dj_tls_engine_describe_fn         describe;
    dj_tls_engine_peer_name_fn        peer_name;
    dj_tls_engine_peer_certificate_fn peer_certificate;
    dj_tls_engine_session_resume_fn   session_resume;
};


//==============================================================================
// 10. CONTEXTS AND SESSIONS
//==============================================================================
// A context is a configuration made live in an engine: trust loaded, keys
// parsed, the plan fixed. A session is one TLS connection over one
// transport - any net.h connection: a socket, a pipe, a proxy tunnel, or
// another session - made from a context; many sessions share a context.
// The kernel owns the session's pump - moving ciphertext between the engine
// and the transport - and its policy checks, so an application sees the
// same behaviour under every engine:
//     - Operations on a blocking transport complete or fail. On a
//       non-blocking one, any may return WOULD_BLOCK; retry the same call,
//       with the same arguments, once d_tls_session_wants says the transport
//       is ready.
//     - A transport may already have carried plaintext: TLS can begin at
//       any point in a stream, which is what STARTTLS-style upgrades need.
//       The caller must ensure no bytes the peer sent before the upgrade
//       are still buffered on its side, or they would be mistaken for the
//       first bytes of the handshake.
//     - Reads and writes perform the handshake first if it is not done.
//     - A handshake is complete only once its last flight is on the wire,
//       and only after the kernel has checked the version, ALPN, the peer
//       certificate, pins, and the host name. A failed check discards that
//       last flight unsent.
//     - The first bytes from the peer are sniffed; a peer not speaking TLS
//       fails with NOT_TLS before the engine sees anything.
//     - A transport that ends before close_notify fails with TRUNCATED,
//       not CLOSED, so truncation cannot pass for a clean end: a read that
//       finds the end of its stream, or a write the peer no longer takes,
//       its connection closed, reset, or aborted. Protocols that frame
//       their own messages (POP3 after QUIT, say) may treat it as benign.
//       Any other transport failure is TRANSPORT, and
//       d_tls_session_transport_error tells which.
//     - Failures are sticky: once a session fails, every later operation
//       returns the same status.
// Neither contexts nor sessions allocate in the kernel; engines allocate.
// Initialized contexts and sessions must not be copied.

// 10.1   Contexts
//------------------------------------------------------------------------------
// 10.1.1
// dj_tls_context
//   struct: a live configuration: the engine, its context handle, the plan,
// and the pins the kernel checks. Read-only once initialized.
struct dj_tls_context
{
    const struct dj_tls_engine* engine;
    void*                       handle;
    struct dj_tls_plan          plan;
    size_t                      pin_count;
    uint8_t                     pins[D_TLS_PINS_MAX][D_TLS_FINGERPRINT_LENGTH];
};

// 10.2   Context operations
//------------------------------------------------------------------------------
/**
 * @brief Makes a configuration live in an engine.
 *
 * @note Validates the configuration, resolves its plan, caps the maximum
 *       version at what the engine supports, refuses what the engine's
 *       features cannot honour, and has the engine create its context,
 *       which loads every file and PEM text the configuration names.
 *
 * @param[out] _context  the context to initialize.
 * @param[in]  _engine   the engine, with every required operation.
 * @param[in]  _config   the configuration; borrowed for this call only.
 * @post   On success the context owns the engine's context; release it with
 *         d_tls_context_destroy, after every session made from it. On
 *         failure the context is left empty and need not be destroyed.
 * @return D_TLS_OK; D_TLS_ERROR_UNSUPPORTED if the build or the
 *         engine cannot honour the configuration; a status of
 *         d_tls_config_validate; the engine's failure from creating its
 *         context; or D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments or an
 *         engine missing a required operation.
 */
enum dj_tls_error
d_tls_context_init(
    struct dj_tls_context*      _context,
    const struct dj_tls_engine* _engine,
    const struct dj_tls_config* _config
);

/**
 * @brief Releases a context's engine context and clears the record.
 *
 * @param[in,out] _context  the context; NULL is ignored.
 * @pre    Every session made from the context has been destroyed.
 * @post   The context is empty; destroying it again is harmless.
 */
void
d_tls_context_destroy(
    struct dj_tls_context* _context
);

// 10.3   Sessions
//------------------------------------------------------------------------------
// 10.3.1
// dj_tls_state
//   enum: where a session is.
//     IDLE         initialized; no bytes exchanged.
//     HANDSHAKING  the handshake is under way.
//     ESTABLISHED  application data may flow. A shutdown in progress, or a
//                  close_notify received, is tracked alongside.
//     CLOSED       both ends have said close_notify, or the session was
//                  shut down before it was established.
//     FAILED       a failure ended the session; see dj_tls_session.failure.
enum dj_tls_state
{
    D_TLS_STATE_IDLE        = 0,
    D_TLS_STATE_HANDSHAKING = 1,
    D_TLS_STATE_ESTABLISHED = 2,
    D_TLS_STATE_CLOSED      = 3,
    D_TLS_STATE_FAILED      = 4
};

// 10.3.2
// dj_tls_want
//   enum: what a session waits on after returning WOULD_BLOCK: the transport
// becoming readable, or writable. WRITE also follows an OK write whose
// ciphertext could not all be sent; see d_tls_session_write.
enum dj_tls_want
{
    D_TLS_WANT_NOTHING = 0,
    D_TLS_WANT_READ    = 1,
    D_TLS_WANT_WRITE   = 2
};

// 10.3.3
// dj_tls_session
//   struct: one TLS connection. base comes first, so &session->base is a
// dj_net_connection* over the session's plaintext that every net.h function
// accepts (10.5); the other fields are the kernel's, read through the
// accessors below. transport is the connection the ciphertext moves over,
// and transport_error what its last call reported. stage holds ciphertext
// drained from the engine but not yet accepted by the transport.
// engine_done marks an engine handshake that has finished, and checked the
// kernel's checks passing, while the last flight may still be pending.
// sniff collects the peer's first bytes until they are judged. bytes_in and
// bytes_out count the ciphertext moved through the transport. view_closed
// marks a session whose connection view was closed.
struct dj_tls_session
{
    struct dj_net_connection     base;
    const struct dj_tls_context* context;
    void*                        handle;
    struct dj_net_connection*    transport;
    enum dj_net_error            transport_error;
    enum dj_tls_state            state;
    enum dj_tls_error            failure;
    enum dj_tls_want             want;
    bool                         owns_transport;
    bool                         view_closed;
    bool                         engine_done;
    bool                         checked;
    bool                         sniffed;
    bool                         sent_close;
    bool                         received_close;
    bool                         host_is_ip;
    size_t                       sniff_length;
    uint8_t                      sniff[D_TLS_RECORD_HEADER_SIZE];
    char                         host[D_TLS_HOSTNAME_MAX + 2];
    struct dj_tls_info           info;
    uint64_t                     bytes_in;
    uint64_t                     bytes_out;
    size_t                       stage_start;
    size_t                       stage_end;
    unsigned char                stage[D_TLS_IO_CAPACITY];
};

// 10.4   Session operations
//------------------------------------------------------------------------------
/**
 * @brief Creates a session over a transport.
 *
 * @note A client names the host it is connecting to: a host name or an IP
 *       address literal. It becomes the reference identity the certificate
 *       is checked against and, for a name, the SNI sent. One trailing dot
 *       is dropped. A server passes an empty `_host`.
 *
 * @param[out] _session    the session to initialize.
 * @param[in]  _context    an initialized context; it must outlive the
 *                         session.
 * @param[in]  _transport  the connection the ciphertext moves over, with
 *                         net.h's four required operations. The session
 *                         borrows it, and it must outlive the session; see
 *                         d_tls_session_own_transport.
 * @param[in]  _host       client: the host, empty only if the plan does not
 *                         verify host names. Server: empty.
 * @post   On success the session owns the engine's session; release it with
 *         d_tls_session_destroy. On failure it holds nothing, and destroying
 *         it is harmless. Either way its base is a connection, closed after
 *         a failure.
 * @return D_TLS_OK; D_TLS_ERROR_MALFORMED if `_host` is neither a
 *         valid host name nor an address literal;
 *         D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments, an empty
 *         context, a transport without the four required operations, a
 *         client that verifies names given no host, or a server given one;
 *         or the engine's failure from creating its session.
 */
enum dj_tls_error
d_tls_session_init(
    struct dj_tls_session*       _session,
    const struct dj_tls_context* _context,
    struct dj_net_connection*    _transport,
    struct dj_pack_text          _host
);

/**
 * @brief Offers a client session, before its handshake, an established
 *        session of the same context to resume.
 *
 * @note  FTPS needs it: a server may require a data connection to resume the
 *        control connection's session, as vsftpd does by default. Whether
 *        the server takes the offer is the handshake's to say:
 *        d_tls_session_info's resumed reports it.
 *
 * @param[in,out] _session  a client session, initialized, not yet past
 *                          D_TLS_STATE_IDLE.
 * @param[in]     _from     an established session of the same context.
 * @return D_TLS_OK, also when the engine has no session_resume and offers
 *         nothing; D_TLS_ERROR_INVALID_ARGUMENT for a NULL argument, a
 *         server's session, sessions of different contexts, `_session` past
 *         IDLE, or `_from` not established; or the engine's failure.
 */
enum dj_tls_error
d_tls_session_resume(
    struct dj_tls_session*       _session,
    const struct dj_tls_session* _from
);

/**
 * @brief Releases a session's engine session and clears the record.
 *
 * @note Nothing is sent: shut the session down first for an orderly close.
 *
 * @param[in,out] _session  the session; NULL is ignored.
 * @post   The session is empty and its base a closed connection;
 *         destroying it again is harmless. Its transport is left as it was,
 *         owned or not: destroying is not closing.
 */
void
d_tls_session_destroy(
    struct dj_tls_session* _session
);

/**
 * @brief Runs the handshake to completion.
 *
 * @note Flights are pumped both ways. Before the last one is sent, the result
 *       is checked against the plan: the version window, ALPN, certificate
 *       presence, pins, the host name, and the engine's chain verdict.
 *       Whatever the engine emits as it completes, such as a TLS 1.3
 *       server's session tickets, counts as the last flight. On an
 *       established session this only flushes.
 *
 * @param[in,out] _session  the session.
 * @return D_TLS_OK once established; D_TLS_ERROR_WOULD_BLOCK, to be
 *         retried; D_TLS_ERROR_NOT_TLS, _HANDSHAKE, _VERIFY
 *         (d_tls_session_info gives the flags), _PROTOCOL, or _TRUNCATED for
 *         a failed handshake; a transport or engine failure;
 *         D_TLS_ERROR_STATE on a closed session; or the sticky failure of a
 *         failed one.
 */
enum dj_tls_error
d_tls_session_handshake(
    struct dj_tls_session* _session
);

/**
 * @brief Reads application data, handshaking first if needed.
 *
 * @param[in,out] _session   the session.
 * @param[out]    _buffer    the destination.
 * @param[in]     _capacity  its size; at least 1.
 * @param[out]    _out_read  receives the count: at least 1 on success, 0
 *                           otherwise.
 * @return D_TLS_OK with data; D_TLS_ERROR_CLOSED once the
 *         peer has sent close_notify, and on every read after;
 *         D_TLS_ERROR_WOULD_BLOCK; D_TLS_ERROR_TRUNCATED if the
 *         transport ended first; a handshake, protocol, transport, or engine
 *         failure; or D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments or a
 *         zero `_capacity`.
 */
enum dj_tls_error
d_tls_session_read(
    struct dj_tls_session* _session,
    void*                  _buffer,
    size_t                 _capacity,
    size_t*                _out_read
);

/**
 * @brief Encrypts and sends application data, handshaking first if needed.
 *
 * @note Ciphertext pending from earlier calls is flushed first, and new data
 *       is taken only once it has gone, which bounds what a session buffers.
 *       Data taken is committed: if the transport then blocks, the call
 *       still returns OK with the count, d_tls_session_wants reports
 *       D_TLS_WANT_WRITE, and the rest leaves with the next operation or
 *       d_tls_session_flush.
 *
 * @param[in,out] _session      the session.
 * @param[in]     _data         the bytes.
 * @param[in]     _size         how many; at least 1.
 * @param[out]    _out_written  receives how many were taken: at least 1 on
 *                              success, 0 otherwise.
 * @return D_TLS_OK with a count; D_TLS_ERROR_WOULD_BLOCK before
 *         anything was taken; D_TLS_ERROR_STATE after this end's
 *         close_notify; a handshake, transport, or engine failure; or
 *         D_TLS_ERROR_INVALID_ARGUMENT for NULL arguments or a zero
 *         `_size`.
 */
enum dj_tls_error
d_tls_session_write(
    struct dj_tls_session* _session,
    const void*            _data,
    size_t                 _size,
    size_t*                _out_written
);

/**
 * @brief Writes all of `_data` and flushes it.
 *
 * @note d_tls_session_write in a loop, then d_tls_session_flush. On a
 *       blocking transport it returns with everything on the wire.
 *
 * @param[in,out] _session      the session.
 * @param[in]     _data         the bytes; may be NULL when `_size` is 0.
 * @param[in]     _size         how many.
 * @param[out]    _out_written  receives how many were taken; may be NULL.
 * @return D_TLS_OK once all are taken and sent;
 *         D_TLS_ERROR_WOULD_BLOCK, after which a caller resumes with the
 *         remainder, or with d_tls_session_flush once `*_out_written`
 *         equals `_size`; or a failure of d_tls_session_write.
 */
enum dj_tls_error
d_tls_session_write_all(
    struct dj_tls_session* _session,
    const void*            _data,
    size_t                 _size,
    size_t*                _out_written
);

/**
 * @brief Sends the ciphertext a session still holds.
 *
 * @note Staged bytes go first, then whatever the engine has pending. Only
 *       this session's ciphertext moves: when its transport is itself a
 *       session, that one is flushed separately.
 *
 * @param[in,out] _session  the session.
 * @return D_TLS_OK once nothing is pending; D_TLS_ERROR_WOULD_BLOCK
 *         if the transport stopped taking bytes; D_TLS_ERROR_TRUNCATED
 *         if the peer stopped reading; a transport or engine failure; or the
 *         sticky failure of a failed session.
 */
enum dj_tls_error
d_tls_session_flush(
    struct dj_tls_session* _session
);

/**
 * @brief Closes this end of a session: queues close_notify and flushes it.
 *
 * @note It does not wait for the peer's close_notify, which RFC 9846 section
 *       6.1 does not require, but reads remain possible until it arrives;
 *       the session is CLOSED once both have been seen. A session not yet
 *       established is simply marked CLOSED, sending nothing.
 *
 * @param[in,out] _session  the session.
 * @return D_TLS_OK once close_notify is on the wire, or the session
 *         was already closed; D_TLS_ERROR_WOULD_BLOCK, to be retried; a
 *         transport or engine failure; or the sticky failure of a failed
 *         session.
 */
enum dj_tls_error
d_tls_session_shutdown(
    struct dj_tls_session* _session
);

/**
 * @brief Makes closing the session's connection view close its transport
 *        too, or stop doing so.
 *
 * @note A session borrows its transport by default, as a protocol upgraded
 *       in place needs: it goes on with the plaintext connection after TLS,
 *       or closes it itself. A caller handing the session's base to code
 *       that closes what it is given, and expects the socket gone, makes the
 *       session own the transport instead.
 *
 * @param[in,out] _session  the session; NULL is ignored.
 * @param[in]     _owns     whether closing the view closes the transport.
 */
void
d_tls_session_own_transport(
    struct dj_tls_session* _session,
    bool                   _owns
);

// session accessors; they never fail. d_tls_session_state and
// d_tls_session_wants report where the session is and what it waits on (a
// NULL or destroyed session reads as FAILED and NOTHING).
// d_tls_session_failure reports the sticky failure of a FAILED session, and
// D_TLS_OK otherwise. d_tls_session_transport_error reports what the
// transport's last call returned: D_NET_OK when it succeeded or there was
// none, and its dj_net_error behind a TRANSPORT failure.
// d_tls_session_info copies what the session negotiated and learned into
// *_out, and returns false (leaving *_out alone) for NULL arguments or a
// destroyed session.
/**
 * @brief Gives where a session is.
 *
 * @param[in] _session  the session.
 * @return the state; D_TLS_STATE_FAILED for a NULL or destroyed session.
 */
enum dj_tls_state
d_tls_session_state(
    const struct dj_tls_session* _session
);

/**
 * @brief Gives what a session waits on.
 *
 * @param[in] _session  the session.
 * @return what it waits on; D_TLS_WANT_NOTHING for a NULL or destroyed session.
 */
enum dj_tls_want
d_tls_session_wants(
    const struct dj_tls_session* _session
);

/**
 * @brief Gives a failed session's sticky failure.
 *
 * @param[in] _session  the session.
 * @return the failure of a FAILED session; D_TLS_OK otherwise.
 */
enum dj_tls_error
d_tls_session_failure(
    const struct dj_tls_session* _session
);

/**
 * @brief Gives what the transport's last call returned.
 *
 * @param[in] _session  the session.
 * @return the call's dj_net_error, behind a TRANSPORT failure; D_NET_OK when it
 *         succeeded or there was none.
 */
enum dj_net_error
d_tls_session_transport_error(
    const struct dj_tls_session* _session
);

/**
 * @brief Copies what a session negotiated and learned.
 *
 * @param[in]  _session  the session.
 * @param[out] _out      the copy, which stays stable while the session moves
 *                       on.
 * @return true if copied; false, leaving `_out` alone, for NULL arguments or a
 *         destroyed session.
 */
bool
d_tls_session_info(
    const struct dj_tls_session* _session,
    struct dj_tls_info*          _out
);

// 10.5   Sessions as connections
//------------------------------------------------------------------------------
// A session's base is a net.h connection over its plaintext, ready from
// d_tls_session_init: HTTP's reader, net.h's framing, a protocol module, or
// another session runs over it as over a socket. Each operation is the
// session call of the same name, its outcome told in net.h's terms:
//     - read: data; the peer's close_notify is the end of the stream, a
//       count of 0 with D_NET_OK, and so is every read after it;
//       WOULD_BLOCK stays WOULD_BLOCK; truncation is D_NET_ERROR_CLOSED;
//       a transport failure is the transport's own dj_net_error; any other
//       failure maps through d_tls_error_to_net.
//     - write: as read, and after this end's close_notify,
//       D_NET_ERROR_CLOSED. Ciphertext a non-blocking transport would not
//       take waits in the session, as d_tls_session_write explains.
//     - is_open: until the session fails, ends with both close_notifies,
//       or its view is closed.
//     - close: close_notify when the session is established, unless the
//       transport will not take it at once; then the view is closed, its
//       reads, writes and shutdowns reporting D_NET_ERROR_CLOSED, and the
//       transport is closed too when the session owns it. Closing again
//       does nothing.
//     - shutdown: WRITE and BOTH send close_notify first; then the
//       transport is shut down the same way, as it is for READ alone.
//     - remote_endpoint and local_endpoint: the transport's.
// The detail behind a failure stays with the session: d_tls_session_failure,
// d_tls_session_transport_error, and d_tls_session_info say what net.h's
// error cannot.

D_EXTERN_C_END

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "tls.h: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_TLS_H
