/*******************************************************************************
* djinterp [net]                                                    http_codes.h
*
* The values of http.h's enums, as #defines: dj_http_status,
* dj_http_status_class. Each value is defined and commented here and nowhere
* else: http.h's enums take their values from these names, and http.hpp's mirror
* them. This file includes nothing and defines nothing but these names, each
* ending in _V, so a program can take every value without the module, and any
* value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/http/http_codes.h"
*     if (value == D_HTTP_STATUS_CONTINUE_V)
*         ...
*   or include http.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/http/http_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_http_status
    --------------
    1.  D_HTTP_STATUS_CONTINUE_V
    2.  D_HTTP_STATUS_SWITCHING_PROTOCOLS_V
    3.  D_HTTP_STATUS_PROCESSING_V
    4.  D_HTTP_STATUS_EARLY_HINTS_V
    5.  D_HTTP_STATUS_OK_V
    6.  D_HTTP_STATUS_CREATED_V
    7.  D_HTTP_STATUS_ACCEPTED_V
    8.  D_HTTP_STATUS_NON_AUTHORITATIVE_INFORMATION_V
    9.  D_HTTP_STATUS_NO_CONTENT_V
    10. D_HTTP_STATUS_RESET_CONTENT_V
    11. D_HTTP_STATUS_PARTIAL_CONTENT_V
    12. D_HTTP_STATUS_MULTI_STATUS_V
    13. D_HTTP_STATUS_ALREADY_REPORTED_V
    14. D_HTTP_STATUS_IM_USED_V
    15. D_HTTP_STATUS_MULTIPLE_CHOICES_V
    16. D_HTTP_STATUS_MOVED_PERMANENTLY_V
    17. D_HTTP_STATUS_FOUND_V
    18. D_HTTP_STATUS_SEE_OTHER_V
    19. D_HTTP_STATUS_NOT_MODIFIED_V
    20. D_HTTP_STATUS_USE_PROXY_V
    21. D_HTTP_STATUS_TEMPORARY_REDIRECT_V
    22. D_HTTP_STATUS_PERMANENT_REDIRECT_V
    23. D_HTTP_STATUS_BAD_REQUEST_V
    24. D_HTTP_STATUS_UNAUTHORIZED_V
    25. D_HTTP_STATUS_PAYMENT_REQUIRED_V
    26. D_HTTP_STATUS_FORBIDDEN_V
    27. D_HTTP_STATUS_NOT_FOUND_V
    28. D_HTTP_STATUS_METHOD_NOT_ALLOWED_V
    29. D_HTTP_STATUS_NOT_ACCEPTABLE_V
    30. D_HTTP_STATUS_PROXY_AUTHENTICATION_REQUIRED_V
    31. D_HTTP_STATUS_REQUEST_TIMEOUT_V
    32. D_HTTP_STATUS_CONFLICT_V
    33. D_HTTP_STATUS_GONE_V
    34. D_HTTP_STATUS_LENGTH_REQUIRED_V
    35. D_HTTP_STATUS_PRECONDITION_FAILED_V
    36. D_HTTP_STATUS_CONTENT_TOO_LARGE_V
    37. D_HTTP_STATUS_URI_TOO_LONG_V
    38. D_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE_V
    39. D_HTTP_STATUS_RANGE_NOT_SATISFIABLE_V
    40. D_HTTP_STATUS_EXPECTATION_FAILED_V
    41. D_HTTP_STATUS_IM_A_TEAPOT_V
    42. D_HTTP_STATUS_MISDIRECTED_REQUEST_V
    43. D_HTTP_STATUS_UNPROCESSABLE_CONTENT_V
    44. D_HTTP_STATUS_LOCKED_V
    45. D_HTTP_STATUS_FAILED_DEPENDENCY_V
    46. D_HTTP_STATUS_TOO_EARLY_V
    47. D_HTTP_STATUS_UPGRADE_REQUIRED_V
    48. D_HTTP_STATUS_PRECONDITION_REQUIRED_V
    49. D_HTTP_STATUS_TOO_MANY_REQUESTS_V
    50. D_HTTP_STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE_V
    51. D_HTTP_STATUS_UNAVAILABLE_FOR_LEGAL_REASONS_V
    52. D_HTTP_STATUS_INTERNAL_SERVER_ERROR_V
    53. D_HTTP_STATUS_NOT_IMPLEMENTED_V
    54. D_HTTP_STATUS_BAD_GATEWAY_V
    55. D_HTTP_STATUS_SERVICE_UNAVAILABLE_V
    56. D_HTTP_STATUS_GATEWAY_TIMEOUT_V
    57. D_HTTP_STATUS_HTTP_VERSION_NOT_SUPPORTED_V
    58. D_HTTP_STATUS_VARIANT_ALSO_NEGOTIATES_V
    59. D_HTTP_STATUS_INSUFFICIENT_STORAGE_V
    60. D_HTTP_STATUS_LOOP_DETECTED_V
    61. D_HTTP_STATUS_NOT_EXTENDED_V
    62. D_HTTP_STATUS_NETWORK_AUTHENTICATION_REQUIRED_V
2.  dj_http_status_class
    --------------------
    1.  D_HTTP_STATUS_CLASS_NONE_V
    2.  D_HTTP_STATUS_CLASS_INFORMATIONAL_V
    3.  D_HTTP_STATUS_CLASS_SUCCESSFUL_V
    4.  D_HTTP_STATUS_CLASS_REDIRECTION_V
    5.  D_HTTP_STATUS_CLASS_CLIENT_ERROR_V
    6.  D_HTTP_STATUS_CLASS_SERVER_ERROR_V
*/

#ifndef DJINTERP_C_NET_HTTP_CODES_H
#define DJINTERP_C_NET_HTTP_CODES_H 1


//==============================================================================
// 1.  dj_http_status
//==============================================================================
// dj_http_status's values (http.h, 1.3.1).

// 1.1
// D_HTTP_STATUS_CONTINUE_V
//   value: 100 Continue (RFC 9110, 15.2.1).
#define D_HTTP_STATUS_CONTINUE_V                         100

// 1.2
// D_HTTP_STATUS_SWITCHING_PROTOCOLS_V
//   value: 101 Switching Protocols (RFC 9110, 15.2.2).
#define D_HTTP_STATUS_SWITCHING_PROTOCOLS_V              101

// 1.3
// D_HTTP_STATUS_PROCESSING_V
//   value: 102 Processing (RFC 2518).
#define D_HTTP_STATUS_PROCESSING_V                       102

// 1.4
// D_HTTP_STATUS_EARLY_HINTS_V
//   value: 103 Early Hints (RFC 8297).
#define D_HTTP_STATUS_EARLY_HINTS_V                      103

// 1.5
// D_HTTP_STATUS_OK_V
//   value: 200 OK (RFC 9110, 15.3.1).
#define D_HTTP_STATUS_OK_V                               200

// 1.6
// D_HTTP_STATUS_CREATED_V
//   value: 201 Created (RFC 9110, 15.3.2).
#define D_HTTP_STATUS_CREATED_V                          201

// 1.7
// D_HTTP_STATUS_ACCEPTED_V
//   value: 202 Accepted (RFC 9110, 15.3.3).
#define D_HTTP_STATUS_ACCEPTED_V                         202

// 1.8
// D_HTTP_STATUS_NON_AUTHORITATIVE_INFORMATION_V
//   value: 203 Non-Authoritative Information (RFC 9110, 15.3.4).
#define D_HTTP_STATUS_NON_AUTHORITATIVE_INFORMATION_V    203

// 1.9
// D_HTTP_STATUS_NO_CONTENT_V
//   value: 204 No Content (RFC 9110, 15.3.5).
#define D_HTTP_STATUS_NO_CONTENT_V                       204

// 1.10
// D_HTTP_STATUS_RESET_CONTENT_V
//   value: 205 Reset Content (RFC 9110, 15.3.6).
#define D_HTTP_STATUS_RESET_CONTENT_V                    205

// 1.11
// D_HTTP_STATUS_PARTIAL_CONTENT_V
//   value: 206 Partial Content (RFC 9110, 15.3.7).
#define D_HTTP_STATUS_PARTIAL_CONTENT_V                  206

// 1.12
// D_HTTP_STATUS_MULTI_STATUS_V
//   value: 207 Multi-Status (RFC 4918).
#define D_HTTP_STATUS_MULTI_STATUS_V                     207

// 1.13
// D_HTTP_STATUS_ALREADY_REPORTED_V
//   value: 208 Already Reported (RFC 5842).
#define D_HTTP_STATUS_ALREADY_REPORTED_V                 208

// 1.14
// D_HTTP_STATUS_IM_USED_V
//   value: 226 IM Used (RFC 3229).
#define D_HTTP_STATUS_IM_USED_V                          226

// 1.15
// D_HTTP_STATUS_MULTIPLE_CHOICES_V
//   value: 300 Multiple Choices (RFC 9110, 15.4.1).
#define D_HTTP_STATUS_MULTIPLE_CHOICES_V                 300

// 1.16
// D_HTTP_STATUS_MOVED_PERMANENTLY_V
//   value: 301 Moved Permanently (RFC 9110, 15.4.2).
#define D_HTTP_STATUS_MOVED_PERMANENTLY_V                301

// 1.17
// D_HTTP_STATUS_FOUND_V
//   value: 302 Found (RFC 9110, 15.4.3).
#define D_HTTP_STATUS_FOUND_V                            302

// 1.18
// D_HTTP_STATUS_SEE_OTHER_V
//   value: 303 See Other (RFC 9110, 15.4.4).
#define D_HTTP_STATUS_SEE_OTHER_V                        303

// 1.19
// D_HTTP_STATUS_NOT_MODIFIED_V
//   value: 304 Not Modified (RFC 9110, 15.4.5).
#define D_HTTP_STATUS_NOT_MODIFIED_V                     304

// 1.20
// D_HTTP_STATUS_USE_PROXY_V
//   value: 305 Use Proxy (RFC 9110, 15.4.6).
#define D_HTTP_STATUS_USE_PROXY_V                        305

// 1.21
// D_HTTP_STATUS_TEMPORARY_REDIRECT_V
//   value: 307 Temporary Redirect (RFC 9110, 15.4.8).
#define D_HTTP_STATUS_TEMPORARY_REDIRECT_V               307

// 1.22
// D_HTTP_STATUS_PERMANENT_REDIRECT_V
//   value: 308 Permanent Redirect (RFC 9110, 15.4.9).
#define D_HTTP_STATUS_PERMANENT_REDIRECT_V               308

// 1.23
// D_HTTP_STATUS_BAD_REQUEST_V
//   value: 400 Bad Request (RFC 9110, 15.5.1).
#define D_HTTP_STATUS_BAD_REQUEST_V                      400

// 1.24
// D_HTTP_STATUS_UNAUTHORIZED_V
//   value: 401 Unauthorized (RFC 9110, 15.5.2).
#define D_HTTP_STATUS_UNAUTHORIZED_V                     401

// 1.25
// D_HTTP_STATUS_PAYMENT_REQUIRED_V
//   value: 402 Payment Required (RFC 9110, 15.5.3).
#define D_HTTP_STATUS_PAYMENT_REQUIRED_V                 402

// 1.26
// D_HTTP_STATUS_FORBIDDEN_V
//   value: 403 Forbidden (RFC 9110, 15.5.4).
#define D_HTTP_STATUS_FORBIDDEN_V                        403

// 1.27
// D_HTTP_STATUS_NOT_FOUND_V
//   value: 404 Not Found (RFC 9110, 15.5.5).
#define D_HTTP_STATUS_NOT_FOUND_V                        404

// 1.28
// D_HTTP_STATUS_METHOD_NOT_ALLOWED_V
//   value: 405 Method Not Allowed (RFC 9110, 15.5.6).
#define D_HTTP_STATUS_METHOD_NOT_ALLOWED_V               405

// 1.29
// D_HTTP_STATUS_NOT_ACCEPTABLE_V
//   value: 406 Not Acceptable (RFC 9110, 15.5.7).
#define D_HTTP_STATUS_NOT_ACCEPTABLE_V                   406

// 1.30
// D_HTTP_STATUS_PROXY_AUTHENTICATION_REQUIRED_V
//   value: 407 Proxy Authentication Required (RFC 9110, 15.5.8).
#define D_HTTP_STATUS_PROXY_AUTHENTICATION_REQUIRED_V    407

// 1.31
// D_HTTP_STATUS_REQUEST_TIMEOUT_V
//   value: 408 Request Timeout (RFC 9110, 15.5.9).
#define D_HTTP_STATUS_REQUEST_TIMEOUT_V                  408

// 1.32
// D_HTTP_STATUS_CONFLICT_V
//   value: 409 Conflict (RFC 9110, 15.5.10).
#define D_HTTP_STATUS_CONFLICT_V                         409

// 1.33
// D_HTTP_STATUS_GONE_V
//   value: 410 Gone (RFC 9110, 15.5.11).
#define D_HTTP_STATUS_GONE_V                             410

// 1.34
// D_HTTP_STATUS_LENGTH_REQUIRED_V
//   value: 411 Length Required (RFC 9110, 15.5.12).
#define D_HTTP_STATUS_LENGTH_REQUIRED_V                  411

// 1.35
// D_HTTP_STATUS_PRECONDITION_FAILED_V
//   value: 412 Precondition Failed (RFC 9110, 15.5.13).
#define D_HTTP_STATUS_PRECONDITION_FAILED_V              412

// 1.36
// D_HTTP_STATUS_CONTENT_TOO_LARGE_V
//   value: 413 Content Too Large (RFC 9110, 15.5.14).
#define D_HTTP_STATUS_CONTENT_TOO_LARGE_V                413

// 1.37
// D_HTTP_STATUS_URI_TOO_LONG_V
//   value: 414 URI Too Long (RFC 9110, 15.5.15).
#define D_HTTP_STATUS_URI_TOO_LONG_V                     414

// 1.38
// D_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE_V
//   value: 415 Unsupported Media Type (RFC 9110, 15.5.16).
#define D_HTTP_STATUS_UNSUPPORTED_MEDIA_TYPE_V           415

// 1.39
// D_HTTP_STATUS_RANGE_NOT_SATISFIABLE_V
//   value: 416 Range Not Satisfiable (RFC 9110, 15.5.17).
#define D_HTTP_STATUS_RANGE_NOT_SATISFIABLE_V            416

// 1.40
// D_HTTP_STATUS_EXPECTATION_FAILED_V
//   value: 417 Expectation Failed (RFC 9110, 15.5.18).
#define D_HTTP_STATUS_EXPECTATION_FAILED_V               417

// 1.41
// D_HTTP_STATUS_IM_A_TEAPOT_V
//   value: 418 I'm a teapot (RFC 9110, 15.5.19; reserved and unused, named for
// the joke it began as).
#define D_HTTP_STATUS_IM_A_TEAPOT_V                      418

// 1.42
// D_HTTP_STATUS_MISDIRECTED_REQUEST_V
//   value: 421 Misdirected Request (RFC 9110, 15.5.20).
#define D_HTTP_STATUS_MISDIRECTED_REQUEST_V              421

// 1.43
// D_HTTP_STATUS_UNPROCESSABLE_CONTENT_V
//   value: 422 Unprocessable Content (RFC 9110, 15.5.21).
#define D_HTTP_STATUS_UNPROCESSABLE_CONTENT_V            422

// 1.44
// D_HTTP_STATUS_LOCKED_V
//   value: 423 Locked (RFC 4918).
#define D_HTTP_STATUS_LOCKED_V                           423

// 1.45
// D_HTTP_STATUS_FAILED_DEPENDENCY_V
//   value: 424 Failed Dependency (RFC 4918).
#define D_HTTP_STATUS_FAILED_DEPENDENCY_V                424

// 1.46
// D_HTTP_STATUS_TOO_EARLY_V
//   value: 425 Too Early (RFC 8470).
#define D_HTTP_STATUS_TOO_EARLY_V                        425

// 1.47
// D_HTTP_STATUS_UPGRADE_REQUIRED_V
//   value: 426 Upgrade Required (RFC 9110, 15.5.22).
#define D_HTTP_STATUS_UPGRADE_REQUIRED_V                 426

// 1.48
// D_HTTP_STATUS_PRECONDITION_REQUIRED_V
//   value: 428 Precondition Required (RFC 6585).
#define D_HTTP_STATUS_PRECONDITION_REQUIRED_V            428

// 1.49
// D_HTTP_STATUS_TOO_MANY_REQUESTS_V
//   value: 429 Too Many Requests (RFC 6585).
#define D_HTTP_STATUS_TOO_MANY_REQUESTS_V                429

// 1.50
// D_HTTP_STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE_V
//   value: 431 Request Header Fields Too Large (RFC 6585).
#define D_HTTP_STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE_V  431

// 1.51
// D_HTTP_STATUS_UNAVAILABLE_FOR_LEGAL_REASONS_V
//   value: 451 Unavailable For Legal Reasons (RFC 7725).
#define D_HTTP_STATUS_UNAVAILABLE_FOR_LEGAL_REASONS_V    451

// 1.52
// D_HTTP_STATUS_INTERNAL_SERVER_ERROR_V
//   value: 500 Internal Server Error (RFC 9110, 15.6.1).
#define D_HTTP_STATUS_INTERNAL_SERVER_ERROR_V            500

// 1.53
// D_HTTP_STATUS_NOT_IMPLEMENTED_V
//   value: 501 Not Implemented (RFC 9110, 15.6.2).
#define D_HTTP_STATUS_NOT_IMPLEMENTED_V                  501

// 1.54
// D_HTTP_STATUS_BAD_GATEWAY_V
//   value: 502 Bad Gateway (RFC 9110, 15.6.3).
#define D_HTTP_STATUS_BAD_GATEWAY_V                      502

// 1.55
// D_HTTP_STATUS_SERVICE_UNAVAILABLE_V
//   value: 503 Service Unavailable (RFC 9110, 15.6.4).
#define D_HTTP_STATUS_SERVICE_UNAVAILABLE_V              503

// 1.56
// D_HTTP_STATUS_GATEWAY_TIMEOUT_V
//   value: 504 Gateway Timeout (RFC 9110, 15.6.5).
#define D_HTTP_STATUS_GATEWAY_TIMEOUT_V                  504

// 1.57
// D_HTTP_STATUS_HTTP_VERSION_NOT_SUPPORTED_V
//   value: 505 HTTP Version Not Supported (RFC 9110, 15.6.6).
#define D_HTTP_STATUS_HTTP_VERSION_NOT_SUPPORTED_V       505

// 1.58
// D_HTTP_STATUS_VARIANT_ALSO_NEGOTIATES_V
//   value: 506 Variant Also Negotiates (RFC 2295).
#define D_HTTP_STATUS_VARIANT_ALSO_NEGOTIATES_V          506

// 1.59
// D_HTTP_STATUS_INSUFFICIENT_STORAGE_V
//   value: 507 Insufficient Storage (RFC 4918).
#define D_HTTP_STATUS_INSUFFICIENT_STORAGE_V             507

// 1.60
// D_HTTP_STATUS_LOOP_DETECTED_V
//   value: 508 Loop Detected (RFC 5842).
#define D_HTTP_STATUS_LOOP_DETECTED_V                    508

// 1.61
// D_HTTP_STATUS_NOT_EXTENDED_V
//   value: 510 Not Extended (RFC 2774; obsoleted, the experiment now
// historic).
#define D_HTTP_STATUS_NOT_EXTENDED_V                     510

// 1.62
// D_HTTP_STATUS_NETWORK_AUTHENTICATION_REQUIRED_V
//   value: 511 Network Authentication Required (RFC 6585).
#define D_HTTP_STATUS_NETWORK_AUTHENTICATION_REQUIRED_V  511


//==============================================================================
// 2.  dj_http_status_class
//==============================================================================
// dj_http_status_class's values (http.h, 1.3.2).

// 2.1
// D_HTTP_STATUS_CLASS_NONE_V
//   value: not a status code.
#define D_HTTP_STATUS_CLASS_NONE_V           0

// 2.2
// D_HTTP_STATUS_CLASS_INFORMATIONAL_V
//   value: 1xx, informational.
#define D_HTTP_STATUS_CLASS_INFORMATIONAL_V  1

// 2.3
// D_HTTP_STATUS_CLASS_SUCCESSFUL_V
//   value: 2xx, successful.
#define D_HTTP_STATUS_CLASS_SUCCESSFUL_V     2

// 2.4
// D_HTTP_STATUS_CLASS_REDIRECTION_V
//   value: 3xx, redirection.
#define D_HTTP_STATUS_CLASS_REDIRECTION_V    3

// 2.5
// D_HTTP_STATUS_CLASS_CLIENT_ERROR_V
//   value: 4xx, client error.
#define D_HTTP_STATUS_CLASS_CLIENT_ERROR_V   4

// 2.6
// D_HTTP_STATUS_CLASS_SERVER_ERROR_V
//   value: 5xx, server error.
#define D_HTTP_STATUS_CLASS_SERVER_ERROR_V   5


#endif  // DJINTERP_C_NET_HTTP_CODES_H
