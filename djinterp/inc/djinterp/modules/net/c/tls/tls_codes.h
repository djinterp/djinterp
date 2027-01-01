/*******************************************************************************
* djinterp [net]                                                     tls_codes.h
*
* The values of tls.h's enums, as #defines: dj_tls_version, dj_tls_content_type,
* dj_tls_alert, dj_tls_error, dj_tls_backend, dj_tls_verify_flag,
* dj_tls_engine_feature. Each value is defined and commented here and nowhere
* else: tls.h's enums take their values from these names, and tls.hpp's mirror
* them. This file includes nothing and defines nothing but these names, each
* ending in _V, so a program can take every value without the module, and any
* value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/tls/tls_codes.h"
*     if (value == D_TLS_VERSION_NONE_V)
*         ...
*   or include tls.h, which includes this file.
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/tls/tls_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_tls_version
    --------------
    1.  D_TLS_VERSION_NONE_V
    2.  D_TLS_VERSION_SSL3_V
    3.  D_TLS_VERSION_TLS1_0_V
    4.  D_TLS_VERSION_TLS1_1_V
    5.  D_TLS_VERSION_TLS1_2_V
    6.  D_TLS_VERSION_TLS1_3_V
2.  dj_tls_content_type
    -------------------
    1.  D_TLS_CONTENT_CHANGE_CIPHER_SPEC_V
    2.  D_TLS_CONTENT_ALERT_V
    3.  D_TLS_CONTENT_HANDSHAKE_V
    4.  D_TLS_CONTENT_APPLICATION_DATA_V
    5.  D_TLS_CONTENT_HEARTBEAT_V
3.  dj_tls_alert
    ------------
    1.  D_TLS_ALERT_CLOSE_NOTIFY_V
    2.  D_TLS_ALERT_UNEXPECTED_MESSAGE_V
    3.  D_TLS_ALERT_BAD_RECORD_MAC_V
    4.  D_TLS_ALERT_DECRYPTION_FAILED_V
    5.  D_TLS_ALERT_RECORD_OVERFLOW_V
    6.  D_TLS_ALERT_DECOMPRESSION_FAILURE_V
    7.  D_TLS_ALERT_HANDSHAKE_FAILURE_V
    8.  D_TLS_ALERT_NO_CERTIFICATE_V
    9.  D_TLS_ALERT_BAD_CERTIFICATE_V
    10. D_TLS_ALERT_UNSUPPORTED_CERTIFICATE_V
    11. D_TLS_ALERT_CERTIFICATE_REVOKED_V
    12. D_TLS_ALERT_CERTIFICATE_EXPIRED_V
    13. D_TLS_ALERT_CERTIFICATE_UNKNOWN_V
    14. D_TLS_ALERT_ILLEGAL_PARAMETER_V
    15. D_TLS_ALERT_UNKNOWN_CA_V
    16. D_TLS_ALERT_ACCESS_DENIED_V
    17. D_TLS_ALERT_DECODE_ERROR_V
    18. D_TLS_ALERT_DECRYPT_ERROR_V
    19. D_TLS_ALERT_EXPORT_RESTRICTION_V
    20. D_TLS_ALERT_PROTOCOL_VERSION_V
    21. D_TLS_ALERT_INSUFFICIENT_SECURITY_V
    22. D_TLS_ALERT_INTERNAL_ERROR_V
    23. D_TLS_ALERT_INAPPROPRIATE_FALLBACK_V
    24. D_TLS_ALERT_USER_CANCELED_V
    25. D_TLS_ALERT_NO_RENEGOTIATION_V
    26. D_TLS_ALERT_MISSING_EXTENSION_V
    27. D_TLS_ALERT_UNSUPPORTED_EXTENSION_V
    28. D_TLS_ALERT_CERTIFICATE_UNOBTAINABLE_V
    29. D_TLS_ALERT_UNRECOGNIZED_NAME_V
    30. D_TLS_ALERT_BAD_CERTIFICATE_STATUS_RESPONSE_V
    31. D_TLS_ALERT_BAD_CERTIFICATE_HASH_VALUE_V
    32. D_TLS_ALERT_UNKNOWN_PSK_IDENTITY_V
    33. D_TLS_ALERT_CERTIFICATE_REQUIRED_V
    34. D_TLS_ALERT_GENERAL_ERROR_V
    35. D_TLS_ALERT_NO_APPLICATION_PROTOCOL_V
4.  dj_tls_error
    ------------
    1.  D_TLS_OK_V
    2.  D_TLS_ERROR_INVALID_ARGUMENT_V
    3.  D_TLS_ERROR_MALFORMED_V
    4.  D_TLS_ERROR_NOT_FOUND_V
    5.  D_TLS_ERROR_UNSUPPORTED_V
    6.  D_TLS_ERROR_CONFIG_V
    7.  D_TLS_ERROR_STATE_V
    8.  D_TLS_ERROR_NOT_TLS_V
    9.  D_TLS_ERROR_HANDSHAKE_V
    10. D_TLS_ERROR_VERIFY_V
    11. D_TLS_ERROR_PROTOCOL_V
    12. D_TLS_ERROR_TRUNCATED_V
    13. D_TLS_ERROR_INSECURE_V
    14. D_TLS_ERROR_BUFFER_TOO_SMALL_V
    15. D_TLS_ERROR_WOULD_BLOCK_V
    16. D_TLS_ERROR_TRANSPORT_V
    17. D_TLS_ERROR_CLOSED_V
    18. D_TLS_ERROR_WANT_READ_V
    19. D_TLS_ERROR_OUT_OF_MEMORY_V
    20. D_TLS_ERROR_BACKEND_V
5.  dj_tls_backend
    --------------
    1.  D_TLS_BACKEND_NONE_V
    2.  D_TLS_BACKEND_OPENSSL_V
    3.  D_TLS_BACKEND_MBEDTLS_V
    4.  D_TLS_BACKEND_GNUTLS_V
    5.  D_TLS_BACKEND_WOLFSSL_V
    6.  D_TLS_BACKEND_SCHANNEL_V
    7.  D_TLS_BACKEND_SECURETRANSPORT_V
    8.  D_TLS_BACKEND_OTHER_V
6.  dj_tls_verify_flag
    ------------------
    1.  D_TLS_VERIFY_FLAG_NONE_V
    2.  D_TLS_VERIFY_FLAG_NOT_PERFORMED_V
    3.  D_TLS_VERIFY_FLAG_NO_CERTIFICATE_V
    4.  D_TLS_VERIFY_FLAG_UNTRUSTED_V
    5.  D_TLS_VERIFY_FLAG_SELF_SIGNED_V
    6.  D_TLS_VERIFY_FLAG_EXPIRED_V
    7.  D_TLS_VERIFY_FLAG_NOT_YET_VALID_V
    8.  D_TLS_VERIFY_FLAG_REVOKED_V
    9.  D_TLS_VERIFY_FLAG_BAD_SIGNATURE_V
    10. D_TLS_VERIFY_FLAG_WRONG_PURPOSE_V
    11. D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH_V
    12. D_TLS_VERIFY_FLAG_PIN_MISMATCH_V
    13. D_TLS_VERIFY_FLAG_OTHER_V
7.  dj_tls_engine_feature
    ---------------------
    1.  D_TLS_ENGINE_TLS1_3_V
    2.  D_TLS_ENGINE_ALPN_V
    3.  D_TLS_ENGINE_SYSTEM_TRUST_V
    4.  D_TLS_ENGINE_MEMORY_PEM_V
    5.  D_TLS_ENGINE_CLIENT_AUTH_V
    6.  D_TLS_ENGINE_KEYLOG_V
    7.  D_TLS_ENGINE_HOSTNAME_V
    8.  D_TLS_ENGINE_LEGACY_V
*/

#ifndef DJINTERP_C_NET_TLS_CODES_H
#define DJINTERP_C_NET_TLS_CODES_H 1


//==============================================================================
// 1.  dj_tls_version
//==============================================================================
// dj_tls_version's values (tls.h, 3.1.1).

// 1.1
// D_TLS_VERSION_NONE_V
//   value: no version: none negotiated, or none known.
#define D_TLS_VERSION_NONE_V    0

// 1.2
// D_TLS_VERSION_SSL3_V
//   value: SSL 3.0 (RFC 6101), 0x0300: named to be reported and refused, never
// negotiated (RFC 7568).
#define D_TLS_VERSION_SSL3_V    0x0300

// 1.3
// D_TLS_VERSION_TLS1_0_V
//   value: TLS 1.0 (RFC 2246), 0x0301: refused unless D_CFG_TLS_ALLOW_LEGACY
// (RFC 8996).
#define D_TLS_VERSION_TLS1_0_V  0x0301

// 1.4
// D_TLS_VERSION_TLS1_1_V
//   value: TLS 1.1 (RFC 4346), 0x0302: refused unless D_CFG_TLS_ALLOW_LEGACY
// (RFC 8996).
#define D_TLS_VERSION_TLS1_1_V  0x0302

// 1.5
// D_TLS_VERSION_TLS1_2_V
//   value: TLS 1.2 (RFC 5246, which RFC 9846 obsoletes), 0x0303.
#define D_TLS_VERSION_TLS1_2_V  0x0303

// 1.6
// D_TLS_VERSION_TLS1_3_V
//   value: TLS 1.3 (RFC 9846, which obsoletes RFC 8446), 0x0304.
#define D_TLS_VERSION_TLS1_3_V  0x0304


//==============================================================================
// 2.  dj_tls_content_type
//==============================================================================
// dj_tls_content_type's values (tls.h, 3.3.1).

// 2.1
// D_TLS_CONTENT_CHANGE_CIPHER_SPEC_V
//   value: change_cipher_spec (RFC 9846, 5.1).
#define D_TLS_CONTENT_CHANGE_CIPHER_SPEC_V  20

// 2.2
// D_TLS_CONTENT_ALERT_V
//   value: alert (RFC 9846, 5.1).
#define D_TLS_CONTENT_ALERT_V               21

// 2.3
// D_TLS_CONTENT_HANDSHAKE_V
//   value: handshake (RFC 9846, 5.1).
#define D_TLS_CONTENT_HANDSHAKE_V           22

// 2.4
// D_TLS_CONTENT_APPLICATION_DATA_V
//   value: application_data (RFC 9846, 5.1).
#define D_TLS_CONTENT_APPLICATION_DATA_V    23

// 2.5
// D_TLS_CONTENT_HEARTBEAT_V
//   value: heartbeat (RFC 6520).
#define D_TLS_CONTENT_HEARTBEAT_V           24


//==============================================================================
// 3.  dj_tls_alert
//==============================================================================
// dj_tls_alert's values (tls.h, 3.3.2).

// 3.1
// D_TLS_ALERT_CLOSE_NOTIFY_V
//   value: close_notify: the sender will send no more on this connection (RFC
// 9846, 6.1).
#define D_TLS_ALERT_CLOSE_NOTIFY_V                     0

// 3.2
// D_TLS_ALERT_UNEXPECTED_MESSAGE_V
//   value: unexpected_message: an inappropriate message arrived (RFC 9846,
// 6.2).
#define D_TLS_ALERT_UNEXPECTED_MESSAGE_V               10

// 3.3
// D_TLS_ALERT_BAD_RECORD_MAC_V
//   value: bad_record_mac: a record could not be deprotected (RFC 9846, 6.2).
#define D_TLS_ALERT_BAD_RECORD_MAC_V                   20

// 3.4
// D_TLS_ALERT_DECRYPTION_FAILED_V
//   value: decryption_failed: retired: a record decrypted wrongly; reserved
// now (RFC 5246, 7.2.2).
#define D_TLS_ALERT_DECRYPTION_FAILED_V                21

// 3.5
// D_TLS_ALERT_RECORD_OVERFLOW_V
//   value: record_overflow: a record was longer than allowed (RFC 9846, 6.2).
#define D_TLS_ALERT_RECORD_OVERFLOW_V                  22

// 3.6
// D_TLS_ALERT_DECOMPRESSION_FAILURE_V
//   value: decompression_failure: retired: decompression got improper input;
// reserved now (RFC 5246, 7.2.2).
#define D_TLS_ALERT_DECOMPRESSION_FAILURE_V            30

// 3.7
// D_TLS_ALERT_HANDSHAKE_FAILURE_V
//   value: handshake_failure: no acceptable set of security parameters could
// be agreed (RFC 9846, 6.2).
#define D_TLS_ALERT_HANDSHAKE_FAILURE_V                40

// 3.8
// D_TLS_ALERT_NO_CERTIFICATE_V
//   value: no_certificate: retired: SSL 3.0's; reserved now (RFC 5246, 7.2.2).
#define D_TLS_ALERT_NO_CERTIFICATE_V                   41

// 3.9
// D_TLS_ALERT_BAD_CERTIFICATE_V
//   value: bad_certificate: a certificate was corrupt, or its signatures did
// not verify (RFC 9846, 6.2).
#define D_TLS_ALERT_BAD_CERTIFICATE_V                  42

// 3.10
// D_TLS_ALERT_UNSUPPORTED_CERTIFICATE_V
//   value: unsupported_certificate: a certificate of an unsupported type (RFC
// 9846, 6.2).
#define D_TLS_ALERT_UNSUPPORTED_CERTIFICATE_V          43

// 3.11
// D_TLS_ALERT_CERTIFICATE_REVOKED_V
//   value: certificate_revoked: its signer revoked the certificate (RFC 9846,
// 6.2).
#define D_TLS_ALERT_CERTIFICATE_REVOKED_V              44

// 3.12
// D_TLS_ALERT_CERTIFICATE_EXPIRED_V
//   value: certificate_expired: the certificate has expired or is not yet
// valid (RFC 9846, 6.2).
#define D_TLS_ALERT_CERTIFICATE_EXPIRED_V              45

// 3.13
// D_TLS_ALERT_CERTIFICATE_UNKNOWN_V
//   value: certificate_unknown: some other problem made the certificate
// unacceptable (RFC 9846, 6.2).
#define D_TLS_ALERT_CERTIFICATE_UNKNOWN_V              46

// 3.14
// D_TLS_ALERT_ILLEGAL_PARAMETER_V
//   value: illegal_parameter: a handshake field was out of range or
// inconsistent with others (RFC 9846, 6.2).
#define D_TLS_ALERT_ILLEGAL_PARAMETER_V                47

// 3.15
// D_TLS_ALERT_UNKNOWN_CA_V
//   value: unknown_ca: the CA could not be found or matched to a trust anchor
// (RFC 9846, 6.2).
#define D_TLS_ALERT_UNKNOWN_CA_V                       48

// 3.16
// D_TLS_ALERT_ACCESS_DENIED_V
//   value: access_denied: access control refused to go on (RFC 9846, 6.2).
#define D_TLS_ALERT_ACCESS_DENIED_V                    49

// 3.17
// D_TLS_ALERT_DECODE_ERROR_V
//   value: decode_error: a message was malformed, or a field or length out of
// range (RFC 9846, 6.2).
#define D_TLS_ALERT_DECODE_ERROR_V                     50

// 3.18
// D_TLS_ALERT_DECRYPT_ERROR_V
//   value: decrypt_error: a handshake's cryptography failed, as a signature or
// the Finished check (RFC 9846, 6.2).
#define D_TLS_ALERT_DECRYPT_ERROR_V                    51

// 3.19
// D_TLS_ALERT_EXPORT_RESTRICTION_V
//   value: export_restriction: retired: TLS 1.0's, for export ciphers;
// reserved now (RFC 5246, 7.2.2).
#define D_TLS_ALERT_EXPORT_RESTRICTION_V               60

// 3.20
// D_TLS_ALERT_PROTOCOL_VERSION_V
//   value: protocol_version: the version asked for is known but not supported
// (RFC 9846, 6.2).
#define D_TLS_ALERT_PROTOCOL_VERSION_V                 70

// 3.21
// D_TLS_ALERT_INSUFFICIENT_SECURITY_V
//   value: insufficient_security: the server needs stronger parameters than
// the client offers (RFC 9846, 6.2).
#define D_TLS_ALERT_INSUFFICIENT_SECURITY_V            71

// 3.22
// D_TLS_ALERT_INTERNAL_ERROR_V
//   value: internal_error: a fault of the sender's own, not the peer's (RFC
// 9846, 6.2).
#define D_TLS_ALERT_INTERNAL_ERROR_V                   80

// 3.23
// D_TLS_ALERT_INAPPROPRIATE_FALLBACK_V
//   value: inappropriate_fallback: the server refused a client's fallback to a
// lower version (RFC 7507; RFC 9846, 6.2).
#define D_TLS_ALERT_INAPPROPRIATE_FALLBACK_V           86

// 3.24
// D_TLS_ALERT_USER_CANCELED_V
//   value: user_canceled: the sender canceled the handshake, not for a
// protocol failure (RFC 9846, 6.1).
#define D_TLS_ALERT_USER_CANCELED_V                    90

// 3.25
// D_TLS_ALERT_NO_RENEGOTIATION_V
//   value: no_renegotiation: retired: the sender declined to renegotiate;
// reserved now (RFC 5246, 7.2.2).
#define D_TLS_ALERT_NO_RENEGOTIATION_V                 100

// 3.26
// D_TLS_ALERT_MISSING_EXTENSION_V
//   value: missing_extension: a required extension was missing (RFC 9846,
// 6.2).
#define D_TLS_ALERT_MISSING_EXTENSION_V                109

// 3.27
// D_TLS_ALERT_UNSUPPORTED_EXTENSION_V
//   value: unsupported_extension: an extension the client had not offered (RFC
// 9846, 6.2).
#define D_TLS_ALERT_UNSUPPORTED_EXTENSION_V            110

// 3.28
// D_TLS_ALERT_CERTIFICATE_UNOBTAINABLE_V
//   value: certificate_unobtainable: retired: a certificate could not be
// fetched from the client's URL; reserved now (RFC 6066).
#define D_TLS_ALERT_CERTIFICATE_UNOBTAINABLE_V         111

// 3.29
// D_TLS_ALERT_UNRECOGNIZED_NAME_V
//   value: unrecognized_name: no server by the name in server_name (RFC 6066;
// RFC 9846, 6.2).
#define D_TLS_ALERT_UNRECOGNIZED_NAME_V                112

// 3.30
// D_TLS_ALERT_BAD_CERTIFICATE_STATUS_RESPONSE_V
//   value: bad_certificate_status_response: an invalid or unacceptable OCSP
// response (RFC 6066; RFC 9846, 6.2).
#define D_TLS_ALERT_BAD_CERTIFICATE_STATUS_RESPONSE_V  113

// 3.31
// D_TLS_ALERT_BAD_CERTIFICATE_HASH_VALUE_V
//   value: bad_certificate_hash_value: retired: a fetched certificate did not
// match its hash; reserved now (RFC 6066).
#define D_TLS_ALERT_BAD_CERTIFICATE_HASH_VALUE_V       114

// 3.32
// D_TLS_ALERT_UNKNOWN_PSK_IDENTITY_V
//   value: unknown_psk_identity: no acceptable PSK identity was given (RFC
// 4279; RFC 9846, 6.2).
#define D_TLS_ALERT_UNKNOWN_PSK_IDENTITY_V             115

// 3.33
// D_TLS_ALERT_CERTIFICATE_REQUIRED_V
//   value: certificate_required: the server wanted a client certificate and
// none came (RFC 9846, 6.2).
#define D_TLS_ALERT_CERTIFICATE_REQUIRED_V             116

// 3.34
// D_TLS_ALERT_GENERAL_ERROR_V
//   value: general_error: an error no more specific alert covers, or one the
// sender chooses not to name (RFC 9846, 6.2).
#define D_TLS_ALERT_GENERAL_ERROR_V                    117

// 3.35
// D_TLS_ALERT_NO_APPLICATION_PROTOCOL_V
//   value: no_application_protocol: the server supports none of the ALPN
// protocols offered (RFC 7301; RFC 9846, 6.2).
#define D_TLS_ALERT_NO_APPLICATION_PROTOCOL_V          120


//==============================================================================
// 4.  dj_tls_error
//==============================================================================
// dj_tls_error's values (tls.h, 2.1.1).

// 4.1
// D_TLS_OK_V
//   value: success.
#define D_TLS_OK_V                      0

// 4.2
// D_TLS_ERROR_INVALID_ARGUMENT_V
//   value: an argument is unusable.
#define D_TLS_ERROR_INVALID_ARGUMENT_V  0x001

// 4.3
// D_TLS_ERROR_MALFORMED_V
//   value: data that is not what its format says it is.
#define D_TLS_ERROR_MALFORMED_V         0x002

// 4.4
// D_TLS_ERROR_NOT_FOUND_V
//   value: a search came up empty.
#define D_TLS_ERROR_NOT_FOUND_V         0x003

// 4.5
// D_TLS_ERROR_UNSUPPORTED_V
//   value: the library in use, or this build, cannot do it.
#define D_TLS_ERROR_UNSUPPORTED_V       0x004

// 4.6
// D_TLS_ERROR_CONFIG_V
//   value: a configuration that cannot be used as it stands.
#define D_TLS_ERROR_CONFIG_V            0x005

// 4.7
// D_TLS_ERROR_STATE_V
//   value: a call the session's state does not allow.
#define D_TLS_ERROR_STATE_V             0x006

// 4.8
// D_TLS_ERROR_NOT_TLS_V
//   value: the peer's first bytes are not a TLS record.
#define D_TLS_ERROR_NOT_TLS_V           0x007

// 4.9
// D_TLS_ERROR_HANDSHAKE_V
//   value: the handshake failed.
#define D_TLS_ERROR_HANDSHAKE_V         0x008

// 4.10
// D_TLS_ERROR_VERIFY_V
//   value: the peer's certificate was not accepted.
#define D_TLS_ERROR_VERIFY_V            0x009

// 4.11
// D_TLS_ERROR_PROTOCOL_V
//   value: the peer broke the protocol, or refused after the handshake.
#define D_TLS_ERROR_PROTOCOL_V          0x00A

// 4.12
// D_TLS_ERROR_TRUNCATED_V
//   value: the transport ended before the TLS stream did.
#define D_TLS_ERROR_TRUNCATED_V         0x00B

// 4.13
// D_TLS_ERROR_INSECURE_V
//   value: a protocol version this build refuses as insecure.
#define D_TLS_ERROR_INSECURE_V          0x00C

// 4.14
// D_TLS_ERROR_BUFFER_TOO_SMALL_V
//   value: the buffer given cannot hold the result.
#define D_TLS_ERROR_BUFFER_TOO_SMALL_V  0x100

// 4.15
// D_TLS_ERROR_WOULD_BLOCK_V
//   value: the transport is not ready: call again when it is.
#define D_TLS_ERROR_WOULD_BLOCK_V       0x101

// 4.16
// D_TLS_ERROR_TRANSPORT_V
//   value: the transport failed.
#define D_TLS_ERROR_TRANSPORT_V         0x102

// 4.17
// D_TLS_ERROR_CLOSED_V
//   value: the orderly end: the peer sent close_notify.
#define D_TLS_ERROR_CLOSED_V            0x103

// 4.18
// D_TLS_ERROR_WANT_READ_V
//   value: an engine needs more ciphertext; the kernel's to answer.
#define D_TLS_ERROR_WANT_READ_V         0x104

// 4.19
// D_TLS_ERROR_OUT_OF_MEMORY_V
//   value: an allocation failed.
#define D_TLS_ERROR_OUT_OF_MEMORY_V     0x105

// 4.20
// D_TLS_ERROR_BACKEND_V
//   value: the TLS library failed in a way of its own.
#define D_TLS_ERROR_BACKEND_V           0x106


//==============================================================================
// 5.  dj_tls_backend
//==============================================================================
// dj_tls_backend's values (tls.h, 3.2.2).

// 5.1
// D_TLS_BACKEND_NONE_V
//   value: no library.
#define D_TLS_BACKEND_NONE_V             0

// 5.2
// D_TLS_BACKEND_OPENSSL_V
//   value: OpenSSL, or a library with its interface.
#define D_TLS_BACKEND_OPENSSL_V          1

// 5.3
// D_TLS_BACKEND_MBEDTLS_V
//   value: Mbed TLS.
#define D_TLS_BACKEND_MBEDTLS_V          2

// 5.4
// D_TLS_BACKEND_GNUTLS_V
//   value: GnuTLS.
#define D_TLS_BACKEND_GNUTLS_V           3

// 5.5
// D_TLS_BACKEND_WOLFSSL_V
//   value: wolfSSL.
#define D_TLS_BACKEND_WOLFSSL_V          4

// 5.6
// D_TLS_BACKEND_SCHANNEL_V
//   value: Schannel, Windows' own.
#define D_TLS_BACKEND_SCHANNEL_V         5

// 5.7
// D_TLS_BACKEND_SECURETRANSPORT_V
//   value: Secure Transport, Apple's older one.
#define D_TLS_BACKEND_SECURETRANSPORT_V  6

// 5.8
// D_TLS_BACKEND_OTHER_V
//   value: a test's double, or an engine from outside the tree.
#define D_TLS_BACKEND_OTHER_V            0x7F


//==============================================================================
// 6.  dj_tls_verify_flag
//==============================================================================
// dj_tls_verify_flag's values (tls.h, 4.1.2).

// 6.1
// D_TLS_VERIFY_FLAG_NONE_V
//   value: every check performed passed.
#define D_TLS_VERIFY_FLAG_NONE_V               0x0000

// 6.2
// D_TLS_VERIFY_FLAG_NOT_PERFORMED_V
//   value: the peer was never authenticated.
#define D_TLS_VERIFY_FLAG_NOT_PERFORMED_V      0x0001

// 6.3
// D_TLS_VERIFY_FLAG_NO_CERTIFICATE_V
//   value: the peer sent no certificate.
#define D_TLS_VERIFY_FLAG_NO_CERTIFICATE_V     0x0002

// 6.4
// D_TLS_VERIFY_FLAG_UNTRUSTED_V
//   value: no trusted authority vouches for the chain.
#define D_TLS_VERIFY_FLAG_UNTRUSTED_V          0x0004

// 6.5
// D_TLS_VERIFY_FLAG_SELF_SIGNED_V
//   value: a certificate signed by its own key, and not trusted.
#define D_TLS_VERIFY_FLAG_SELF_SIGNED_V        0x0008

// 6.6
// D_TLS_VERIFY_FLAG_EXPIRED_V
//   value: a certificate past its last day.
#define D_TLS_VERIFY_FLAG_EXPIRED_V            0x0010

// 6.7
// D_TLS_VERIFY_FLAG_NOT_YET_VALID_V
//   value: a certificate before its first day.
#define D_TLS_VERIFY_FLAG_NOT_YET_VALID_V      0x0020

// 6.8
// D_TLS_VERIFY_FLAG_REVOKED_V
//   value: a certificate its authority has revoked.
#define D_TLS_VERIFY_FLAG_REVOKED_V            0x0040

// 6.9
// D_TLS_VERIFY_FLAG_BAD_SIGNATURE_V
//   value: a signature that does not verify.
#define D_TLS_VERIFY_FLAG_BAD_SIGNATURE_V      0x0080

// 6.10
// D_TLS_VERIFY_FLAG_WRONG_PURPOSE_V
//   value: a certificate not meant for this use.
#define D_TLS_VERIFY_FLAG_WRONG_PURPOSE_V      0x0100

// 6.11
// D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH_V
//   value: a certificate for another name.
#define D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH_V  0x0200

// 6.12
// D_TLS_VERIFY_FLAG_PIN_MISMATCH_V
//   value: no pinned key in the chain.
#define D_TLS_VERIFY_FLAG_PIN_MISMATCH_V       0x0400

// 6.13
// D_TLS_VERIFY_FLAG_OTHER_V
//   value: a reason of the library's with no flag of its own.
#define D_TLS_VERIFY_FLAG_OTHER_V              0x8000


//==============================================================================
// 7.  dj_tls_engine_feature
//==============================================================================
// dj_tls_engine_feature's values (tls.h, 9.1.1).

// 7.1
// D_TLS_ENGINE_TLS1_3_V
//   value: can negotiate TLS 1.3.
#define D_TLS_ENGINE_TLS1_3_V        0x0001

// 7.2
// D_TLS_ENGINE_ALPN_V
//   value: can offer and select ALPN protocols.
#define D_TLS_ENGINE_ALPN_V          0x0002

// 7.3
// D_TLS_ENGINE_SYSTEM_TRUST_V
//   value: can load the platform's trust store.
#define D_TLS_ENGINE_SYSTEM_TRUST_V  0x0004

// 7.4
// D_TLS_ENGINE_MEMORY_PEM_V
//   value: can load certificates, keys and CAs from memory.
#define D_TLS_ENGINE_MEMORY_PEM_V    0x0008

// 7.5
// D_TLS_ENGINE_CLIENT_AUTH_V
//   value: can present and request client certificates.
#define D_TLS_ENGINE_CLIENT_AUTH_V   0x0010

// 7.6
// D_TLS_ENGINE_KEYLOG_V
//   value: can report key-log lines.
#define D_TLS_ENGINE_KEYLOG_V        0x0020

// 7.7
// D_TLS_ENGINE_HOSTNAME_V
//   value: checks the peer's name itself during the handshake.
#define D_TLS_ENGINE_HOSTNAME_V      0x0040

// 7.8
// D_TLS_ENGINE_LEGACY_V
//   value: can negotiate TLS 1.0 and 1.1.
#define D_TLS_ENGINE_LEGACY_V        0x0080


#endif  // DJINTERP_C_NET_TLS_CODES_H
