/*******************************************************************************
* djinterp [net]                                                     tls_codes.h
*
* The values of tls.h's enums, as #defines: dj_tls_version, dj_tls_content_type,
* dj_tls_alert. Each value is defined and commented here and nowhere else:
* tls.h's enums take their values from these names, and tls.hpp's mirror them.
* This file includes nothing and defines nothing but these names, each ending in
* _V, so a program can take every value without the module, and any value works
* in #if.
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
*                                                            revised: 2026.12.21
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


#endif  // DJINTERP_C_NET_TLS_CODES_H
