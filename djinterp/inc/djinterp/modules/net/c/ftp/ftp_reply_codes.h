/*******************************************************************************
* djinterp [net]                                               ftp_reply_codes.h
*
* The values of ftp_reply.h's enums, as #defines: dj_ftp_reply_class,
* dj_ftp_reply_category, dj_ftp_reply_code. Each value is defined and commented
* here and nowhere else: ftp_reply.h's enums take their values from these names.
* This file includes nothing and defines nothing but these names, each ending in
* _V, so a program can take every value without the module, and any value works
* in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_reply_codes.h"
*     if (value == D_FTP_REPLY_CLASS_INVALID_V)
*         ...
*   or include ftp_reply.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_reply_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_ftp_reply_class
    ------------------
    1.  D_FTP_REPLY_CLASS_INVALID_V
    2.  D_FTP_REPLY_CLASS_PRELIMINARY_V
    3.  D_FTP_REPLY_CLASS_COMPLETION_V
    4.  D_FTP_REPLY_CLASS_INTERMEDIATE_V
    5.  D_FTP_REPLY_CLASS_TRANSIENT_V
    6.  D_FTP_REPLY_CLASS_PERMANENT_V
    7.  D_FTP_REPLY_CLASS_PROTECTED_V
2.  dj_ftp_reply_category
    ---------------------
    1.  D_FTP_REPLY_CATEGORY_SYNTAX_V
    2.  D_FTP_REPLY_CATEGORY_INFORMATION_V
    3.  D_FTP_REPLY_CATEGORY_CONNECTIONS_V
    4.  D_FTP_REPLY_CATEGORY_AUTHENTICATION_V
    5.  D_FTP_REPLY_CATEGORY_UNSPECIFIED_V
    6.  D_FTP_REPLY_CATEGORY_FILE_SYSTEM_V
    7.  D_FTP_REPLY_CATEGORY_INVALID_V
3.  dj_ftp_reply_code
    -----------------
    1.  D_FTP_REPLY_RESTART_MARKER_V
    2.  D_FTP_REPLY_SERVICE_READY_IN_V
    3.  D_FTP_REPLY_TRANSFER_STARTING_V
    4.  D_FTP_REPLY_OPENING_DATA_V
    5.  D_FTP_REPLY_COMMAND_OK_V
    6.  D_FTP_REPLY_SUPERFLUOUS_V
    7.  D_FTP_REPLY_SYSTEM_STATUS_V
    8.  D_FTP_REPLY_DIRECTORY_STATUS_V
    9.  D_FTP_REPLY_FILE_STATUS_V
    10. D_FTP_REPLY_HELP_V
    11. D_FTP_REPLY_SYSTEM_TYPE_V
    12. D_FTP_REPLY_SERVICE_READY_V
    13. D_FTP_REPLY_CLOSING_CONTROL_V
    14. D_FTP_REPLY_DATA_OPEN_V
    15. D_FTP_REPLY_CLOSING_DATA_V
    16. D_FTP_REPLY_PASSIVE_V
    17. D_FTP_REPLY_LONG_PASSIVE_V
    18. D_FTP_REPLY_EXTENDED_PASSIVE_V
    19. D_FTP_REPLY_LOGGED_IN_V
    20. D_FTP_REPLY_SECURITY_LOGGED_IN_V
    21. D_FTP_REPLY_SECURITY_ACCEPTED_V
    22. D_FTP_REPLY_SECURITY_DATA_DONE_V
    23. D_FTP_REPLY_FILE_ACTION_OK_V
    24. D_FTP_REPLY_PATHNAME_V
    25. D_FTP_REPLY_NEED_PASSWORD_V
    26. D_FTP_REPLY_NEED_ACCOUNT_V
    27. D_FTP_REPLY_SECURITY_MECHANISM_OK_V
    28. D_FTP_REPLY_SECURITY_DATA_MORE_V
    29. D_FTP_REPLY_NEED_PASSWORD_CHALLENGE_V
    30. D_FTP_REPLY_FILE_ACTION_PENDING_V
    31. D_FTP_REPLY_SERVICE_UNAVAILABLE_V
    32. D_FTP_REPLY_CANNOT_OPEN_DATA_V
    33. D_FTP_REPLY_TRANSFER_ABORTED_V
    34. D_FTP_REPLY_SECURITY_RESOURCE_V
    35. D_FTP_REPLY_FILE_BUSY_V
    36. D_FTP_REPLY_LOCAL_ERROR_V
    37. D_FTP_REPLY_INSUFFICIENT_STORAGE_V
    38. D_FTP_REPLY_SYNTAX_ERROR_V
    39. D_FTP_REPLY_ARGUMENT_ERROR_V
    40. D_FTP_REPLY_NOT_IMPLEMENTED_V
    41. D_FTP_REPLY_BAD_SEQUENCE_V
    42. D_FTP_REPLY_PARAMETER_UNSUPPORTED_V
    43. D_FTP_REPLY_PROTOCOL_UNSUPPORTED_V
    44. D_FTP_REPLY_NOT_LOGGED_IN_V
    45. D_FTP_REPLY_NEED_ACCOUNT_TO_STORE_V
    46. D_FTP_REPLY_PROTECTION_DENIED_V
    47. D_FTP_REPLY_POLICY_DENIED_V
    48. D_FTP_REPLY_SECURITY_CHECK_FAILED_V
    49. D_FTP_REPLY_PROT_UNSUPPORTED_V
    50. D_FTP_REPLY_COMMAND_PROT_UNSUPPORTED_V
    51. D_FTP_REPLY_FILE_UNAVAILABLE_V
    52. D_FTP_REPLY_PAGE_TYPE_UNKNOWN_V
    53. D_FTP_REPLY_STORAGE_EXCEEDED_V
    54. D_FTP_REPLY_NAME_NOT_ALLOWED_V
    55. D_FTP_REPLY_INTEGRITY_PROTECTED_V
    56. D_FTP_REPLY_PRIVATE_PROTECTED_V
    57. D_FTP_REPLY_CONFIDENTIAL_PROTECTED_V
*/

#ifndef DJINTERP_C_NET_FTP_REPLY_CODES_H
#define DJINTERP_C_NET_FTP_REPLY_CODES_H 1


//==============================================================================
// 1.  dj_ftp_reply_class
//==============================================================================
// dj_ftp_reply_class's values (ftp_reply.h, 1.1.1).

// 1.1
// D_FTP_REPLY_CLASS_INVALID_V
//   value: not a reply code.
#define D_FTP_REPLY_CLASS_INVALID_V       0

// 1.2
// D_FTP_REPLY_CLASS_PRELIMINARY_V
//   value: 1yz: another reply will follow.
#define D_FTP_REPLY_CLASS_PRELIMINARY_V   1

// 1.3
// D_FTP_REPLY_CLASS_COMPLETION_V
//   value: 2yz: the action succeeded.
#define D_FTP_REPLY_CLASS_COMPLETION_V    2

// 1.4
// D_FTP_REPLY_CLASS_INTERMEDIATE_V
//   value: 3yz: send the next command.
#define D_FTP_REPLY_CLASS_INTERMEDIATE_V  3

// 1.5
// D_FTP_REPLY_CLASS_TRANSIENT_V
//   value: 4yz: failed; may succeed later.
#define D_FTP_REPLY_CLASS_TRANSIENT_V     4

// 1.6
// D_FTP_REPLY_CLASS_PERMANENT_V
//   value: 5yz: failed; do not just retry.
#define D_FTP_REPLY_CLASS_PERMANENT_V     5

// 1.7
// D_FTP_REPLY_CLASS_PROTECTED_V
//   value: 6yz: an RFC 2228 wrapped reply.
#define D_FTP_REPLY_CLASS_PROTECTED_V     6


//==============================================================================
// 2.  dj_ftp_reply_category
//==============================================================================
// dj_ftp_reply_category's values (ftp_reply.h, 1.1.2).

// 2.1
// D_FTP_REPLY_CATEGORY_SYNTAX_V
//   value: x0z: syntax (RFC 959, 4.2).
#define D_FTP_REPLY_CATEGORY_SYNTAX_V          0

// 2.2
// D_FTP_REPLY_CATEGORY_INFORMATION_V
//   value: x1z: information (RFC 959, 4.2).
#define D_FTP_REPLY_CATEGORY_INFORMATION_V     1

// 2.3
// D_FTP_REPLY_CATEGORY_CONNECTIONS_V
//   value: x2z: the control and data connections (RFC 959, 4.2).
#define D_FTP_REPLY_CATEGORY_CONNECTIONS_V     2

// 2.4
// D_FTP_REPLY_CATEGORY_AUTHENTICATION_V
//   value: x3z: authentication and accounting (RFC 959, 4.2).
#define D_FTP_REPLY_CATEGORY_AUTHENTICATION_V  3

// 2.5
// D_FTP_REPLY_CATEGORY_UNSPECIFIED_V
//   value: x4z: unspecified (RFC 959, 4.2).
#define D_FTP_REPLY_CATEGORY_UNSPECIFIED_V     4

// 2.6
// D_FTP_REPLY_CATEGORY_FILE_SYSTEM_V
//   value: x5z: the file system (RFC 959, 4.2).
#define D_FTP_REPLY_CATEGORY_FILE_SYSTEM_V     5

// 2.7
// D_FTP_REPLY_CATEGORY_INVALID_V
//   value: not a reply code.
#define D_FTP_REPLY_CATEGORY_INVALID_V         15


//==============================================================================
// 3.  dj_ftp_reply_code
//==============================================================================
// dj_ftp_reply_code's values (ftp_reply.h, 1.1.3).

// 3.1
// D_FTP_REPLY_RESTART_MARKER_V
//   value: 110 Restart marker reply (RFC 959, 4.2).
#define D_FTP_REPLY_RESTART_MARKER_V            110

// 3.2
// D_FTP_REPLY_SERVICE_READY_IN_V
//   value: 120 Service ready in a few minutes (RFC 959, 4.2).
#define D_FTP_REPLY_SERVICE_READY_IN_V          120

// 3.3
// D_FTP_REPLY_TRANSFER_STARTING_V
//   value: 125 Data connection already open; transfer starting (RFC 959, 4.2).
#define D_FTP_REPLY_TRANSFER_STARTING_V         125

// 3.4
// D_FTP_REPLY_OPENING_DATA_V
//   value: 150 File status okay; about to open data connection (RFC 959, 4.2).
#define D_FTP_REPLY_OPENING_DATA_V              150

// 3.5
// D_FTP_REPLY_COMMAND_OK_V
//   value: 200 Command okay (RFC 959, 4.2).
#define D_FTP_REPLY_COMMAND_OK_V                200

// 3.6
// D_FTP_REPLY_SUPERFLUOUS_V
//   value: 202 Command not implemented, superfluous at this site (RFC 959,
// 4.2).
#define D_FTP_REPLY_SUPERFLUOUS_V               202

// 3.7
// D_FTP_REPLY_SYSTEM_STATUS_V
//   value: 211 System status (RFC 959, 4.2).
#define D_FTP_REPLY_SYSTEM_STATUS_V             211

// 3.8
// D_FTP_REPLY_DIRECTORY_STATUS_V
//   value: 212 Directory status (RFC 959, 4.2).
#define D_FTP_REPLY_DIRECTORY_STATUS_V          212

// 3.9
// D_FTP_REPLY_FILE_STATUS_V
//   value: 213 File status (RFC 959, 4.2).
#define D_FTP_REPLY_FILE_STATUS_V               213

// 3.10
// D_FTP_REPLY_HELP_V
//   value: 214 Help message (RFC 959, 4.2).
#define D_FTP_REPLY_HELP_V                      214

// 3.11
// D_FTP_REPLY_SYSTEM_TYPE_V
//   value: 215 System type (RFC 959, 4.2).
#define D_FTP_REPLY_SYSTEM_TYPE_V               215

// 3.12
// D_FTP_REPLY_SERVICE_READY_V
//   value: 220 Service ready for new user (RFC 959, 4.2).
#define D_FTP_REPLY_SERVICE_READY_V             220

// 3.13
// D_FTP_REPLY_CLOSING_CONTROL_V
//   value: 221 Service closing control connection (RFC 959, 4.2).
#define D_FTP_REPLY_CLOSING_CONTROL_V           221

// 3.14
// D_FTP_REPLY_DATA_OPEN_V
//   value: 225 Data connection open; no transfer in progress (RFC 959, 4.2).
#define D_FTP_REPLY_DATA_OPEN_V                 225

// 3.15
// D_FTP_REPLY_CLOSING_DATA_V
//   value: 226 Closing data connection (RFC 959, 4.2).
#define D_FTP_REPLY_CLOSING_DATA_V              226

// 3.16
// D_FTP_REPLY_PASSIVE_V
//   value: 227 Entering Passive Mode (RFC 959, 4.2).
#define D_FTP_REPLY_PASSIVE_V                   227

// 3.17
// D_FTP_REPLY_LONG_PASSIVE_V
//   value: 228 Entering Long Passive Mode (RFC 1639, experimental).
#define D_FTP_REPLY_LONG_PASSIVE_V              228

// 3.18
// D_FTP_REPLY_EXTENDED_PASSIVE_V
//   value: 229 Entering Extended Passive Mode (RFC 2428).
#define D_FTP_REPLY_EXTENDED_PASSIVE_V          229

// 3.19
// D_FTP_REPLY_LOGGED_IN_V
//   value: 230 User logged in, proceed (RFC 959, 4.2).
#define D_FTP_REPLY_LOGGED_IN_V                 230

// 3.20
// D_FTP_REPLY_SECURITY_LOGGED_IN_V
//   value: 232 User logged in, authorized by security data exchange (RFC 2228,
// 5.1).
#define D_FTP_REPLY_SECURITY_LOGGED_IN_V        232

// 3.21
// D_FTP_REPLY_SECURITY_ACCEPTED_V
//   value: 234 Security data exchange complete (RFC 2228, 5.1).
#define D_FTP_REPLY_SECURITY_ACCEPTED_V         234

// 3.22
// D_FTP_REPLY_SECURITY_DATA_DONE_V
//   value: 235 Security data exchange completed successfully (RFC 2228, 5.1).
#define D_FTP_REPLY_SECURITY_DATA_DONE_V        235

// 3.23
// D_FTP_REPLY_FILE_ACTION_OK_V
//   value: 250 Requested file action okay, completed (RFC 959, 4.2).
#define D_FTP_REPLY_FILE_ACTION_OK_V            250

// 3.24
// D_FTP_REPLY_PATHNAME_V
//   value: 257 Pathname created (RFC 959, 4.2).
#define D_FTP_REPLY_PATHNAME_V                  257

// 3.25
// D_FTP_REPLY_NEED_PASSWORD_V
//   value: 331 User name okay, need password (RFC 959, 4.2).
#define D_FTP_REPLY_NEED_PASSWORD_V             331

// 3.26
// D_FTP_REPLY_NEED_ACCOUNT_V
//   value: 332 Need account for login (RFC 959, 4.2).
#define D_FTP_REPLY_NEED_ACCOUNT_V              332

// 3.27
// D_FTP_REPLY_SECURITY_MECHANISM_OK_V
//   value: 334 Security mechanism accepted; send security data (RFC 2228,
// 5.1).
#define D_FTP_REPLY_SECURITY_MECHANISM_OK_V     334

// 3.28
// D_FTP_REPLY_SECURITY_DATA_MORE_V
//   value: 335 Security data acceptable; more is required (RFC 2228, 5.1).
#define D_FTP_REPLY_SECURITY_DATA_MORE_V        335

// 3.29
// D_FTP_REPLY_NEED_PASSWORD_CHALLENGE_V
//   value: 336 User name okay, need password; challenge follows (RFC 2228,
// 5.1).
#define D_FTP_REPLY_NEED_PASSWORD_CHALLENGE_V   336

// 3.30
// D_FTP_REPLY_FILE_ACTION_PENDING_V
//   value: 350 Requested file action pending further information (RFC 959,
// 4.2).
#define D_FTP_REPLY_FILE_ACTION_PENDING_V       350

// 3.31
// D_FTP_REPLY_SERVICE_UNAVAILABLE_V
//   value: 421 Service not available, closing control connection (RFC 959,
// 4.2).
#define D_FTP_REPLY_SERVICE_UNAVAILABLE_V       421

// 3.32
// D_FTP_REPLY_CANNOT_OPEN_DATA_V
//   value: 425 Can't open data connection (RFC 959, 4.2).
#define D_FTP_REPLY_CANNOT_OPEN_DATA_V          425

// 3.33
// D_FTP_REPLY_TRANSFER_ABORTED_V
//   value: 426 Connection closed; transfer aborted (RFC 959, 4.2).
#define D_FTP_REPLY_TRANSFER_ABORTED_V          426

// 3.34
// D_FTP_REPLY_SECURITY_RESOURCE_V
//   value: 431 Need some unavailable resource to process security (RFC 2228,
// 5.1).
#define D_FTP_REPLY_SECURITY_RESOURCE_V         431

// 3.35
// D_FTP_REPLY_FILE_BUSY_V
//   value: 450 Requested file action not taken; file unavailable (RFC 959,
// 4.2).
#define D_FTP_REPLY_FILE_BUSY_V                 450

// 3.36
// D_FTP_REPLY_LOCAL_ERROR_V
//   value: 451 Requested action aborted: local error in processing (RFC 959,
// 4.2).
#define D_FTP_REPLY_LOCAL_ERROR_V               451

// 3.37
// D_FTP_REPLY_INSUFFICIENT_STORAGE_V
//   value: 452 Requested action not taken; insufficient storage (RFC 959,
// 4.2).
#define D_FTP_REPLY_INSUFFICIENT_STORAGE_V      452

// 3.38
// D_FTP_REPLY_SYNTAX_ERROR_V
//   value: 500 Syntax error, command unrecognized (RFC 959, 4.2).
#define D_FTP_REPLY_SYNTAX_ERROR_V              500

// 3.39
// D_FTP_REPLY_ARGUMENT_ERROR_V
//   value: 501 Syntax error in parameters or arguments (RFC 959, 4.2).
#define D_FTP_REPLY_ARGUMENT_ERROR_V            501

// 3.40
// D_FTP_REPLY_NOT_IMPLEMENTED_V
//   value: 502 Command not implemented (RFC 959, 4.2).
#define D_FTP_REPLY_NOT_IMPLEMENTED_V           502

// 3.41
// D_FTP_REPLY_BAD_SEQUENCE_V
//   value: 503 Bad sequence of commands (RFC 959, 4.2).
#define D_FTP_REPLY_BAD_SEQUENCE_V              503

// 3.42
// D_FTP_REPLY_PARAMETER_UNSUPPORTED_V
//   value: 504 Command not implemented for that parameter (RFC 959, 4.2).
#define D_FTP_REPLY_PARAMETER_UNSUPPORTED_V     504

// 3.43
// D_FTP_REPLY_PROTOCOL_UNSUPPORTED_V
//   value: 522 Network protocol not supported (RFC 2428).
#define D_FTP_REPLY_PROTOCOL_UNSUPPORTED_V      522

// 3.44
// D_FTP_REPLY_NOT_LOGGED_IN_V
//   value: 530 Not logged in (RFC 959, 4.2).
#define D_FTP_REPLY_NOT_LOGGED_IN_V             530

// 3.45
// D_FTP_REPLY_NEED_ACCOUNT_TO_STORE_V
//   value: 532 Need account for storing files (RFC 959, 4.2).
#define D_FTP_REPLY_NEED_ACCOUNT_TO_STORE_V     532

// 3.46
// D_FTP_REPLY_PROTECTION_DENIED_V
//   value: 533 Command protection level denied for policy reasons (RFC 2228,
// 5.1).
#define D_FTP_REPLY_PROTECTION_DENIED_V         533

// 3.47
// D_FTP_REPLY_POLICY_DENIED_V
//   value: 534 Request denied for policy reasons (RFC 2228, 5.1).
#define D_FTP_REPLY_POLICY_DENIED_V             534

// 3.48
// D_FTP_REPLY_SECURITY_CHECK_FAILED_V
//   value: 535 Failed security check (RFC 2228, 5.1).
#define D_FTP_REPLY_SECURITY_CHECK_FAILED_V     535

// 3.49
// D_FTP_REPLY_PROT_UNSUPPORTED_V
//   value: 536 Requested PROT level not supported by mechanism (RFC 2228,
// 5.1).
#define D_FTP_REPLY_PROT_UNSUPPORTED_V          536

// 3.50
// D_FTP_REPLY_COMMAND_PROT_UNSUPPORTED_V
//   value: 537 Command protection level not supported (RFC 2228, 5.1).
#define D_FTP_REPLY_COMMAND_PROT_UNSUPPORTED_V  537

// 3.51
// D_FTP_REPLY_FILE_UNAVAILABLE_V
//   value: 550 Requested action not taken; file unavailable (RFC 959, 4.2).
#define D_FTP_REPLY_FILE_UNAVAILABLE_V          550

// 3.52
// D_FTP_REPLY_PAGE_TYPE_UNKNOWN_V
//   value: 551 Requested action aborted: page type unknown (RFC 959, 4.2).
#define D_FTP_REPLY_PAGE_TYPE_UNKNOWN_V         551

// 3.53
// D_FTP_REPLY_STORAGE_EXCEEDED_V
//   value: 552 Requested file action aborted: storage exceeded (RFC 959, 4.2).
#define D_FTP_REPLY_STORAGE_EXCEEDED_V          552

// 3.54
// D_FTP_REPLY_NAME_NOT_ALLOWED_V
//   value: 553 Requested action not taken; file name not allowed (RFC 959,
// 4.2).
#define D_FTP_REPLY_NAME_NOT_ALLOWED_V          553

// 3.55
// D_FTP_REPLY_INTEGRITY_PROTECTED_V
//   value: 631 Integrity protected reply (RFC 2228, 5.2).
#define D_FTP_REPLY_INTEGRITY_PROTECTED_V       631

// 3.56
// D_FTP_REPLY_PRIVATE_PROTECTED_V
//   value: 632 Confidentiality and integrity protected reply (RFC 2228, 5.2).
#define D_FTP_REPLY_PRIVATE_PROTECTED_V         632

// 3.57
// D_FTP_REPLY_CONFIDENTIAL_PROTECTED_V
//   value: 633 Confidentiality protected reply (RFC 2228, 5.2).
#define D_FTP_REPLY_CONFIDENTIAL_PROTECTED_V    633


#endif  // DJINTERP_C_NET_FTP_REPLY_CODES_H
