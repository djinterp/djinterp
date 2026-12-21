/*******************************************************************************
* djinterp [net]                                                     ftp_reply.h
*
* FTP replies (RFC 959 4.2): codes, parsing, and formatting.
*   Classifies reply codes; parses control-connection bytes, in chunks of any
* size, into complete replies, multi-line replies and Telnet sequences
* included; formats replies so that no text can forge a closing line; and maps
* reply codes onto errors.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_reply.h"
*     char                       text[1024];
*     struct dj_ftp_reply_parser p;
*     d_ftp_reply_parser_init(&p, text, sizeof(text));
*     st = d_ftp_reply_parser_feed(&p, data, length, &used, &reply);
*   D_FTP_STATUS_PENDING asks for more bytes; on D_FTP_STATUS_COMPLETE, feed
* what follows `used` again. d_ftp_reply_format writes a reply that no text can
* close early.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_reply.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Reply codes
         1.  dj_ftp_reply_class
         2.  dj_ftp_reply_category
         3.  dj_ftp_reply_code
    2.  Replies and parsing
         1.  dj_ftp_reply
         2.  dj_ftp_status
         3.  dj_ftp_reply_parser
2.  REPLIES
    -------
    1.  Classification
    2.  Parsing
    3.  Formatting
    4.  Errors
*/

#ifndef DJINTERP_C_NET_FTP_REPLY_H
#define DJINTERP_C_NET_FTP_REPLY_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text
#include "./ftp_common.h"                    // dj_ftp_error, dj_ftp_buffer
#include "./ftp_reply_codes.h"               // its enums' values


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_reply.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Reply codes
//------------------------------------------------------------------------------
// 1.1.1
// dj_ftp_reply_class
//   enum: the first digit of a reply code (RFC 959 4.2.1), which alone decides
// how a client proceeds; PROTECTED is RFC 2228's class for wrapped replies.
// Values: ftp_reply_codes.h, 1.
enum dj_ftp_reply_class
{
    D_FTP_REPLY_CLASS_INVALID      = D_FTP_REPLY_CLASS_INVALID_V,
    D_FTP_REPLY_CLASS_PRELIMINARY  = D_FTP_REPLY_CLASS_PRELIMINARY_V,
    D_FTP_REPLY_CLASS_COMPLETION   = D_FTP_REPLY_CLASS_COMPLETION_V,
    D_FTP_REPLY_CLASS_INTERMEDIATE = D_FTP_REPLY_CLASS_INTERMEDIATE_V,
    D_FTP_REPLY_CLASS_TRANSIENT    = D_FTP_REPLY_CLASS_TRANSIENT_V,
    D_FTP_REPLY_CLASS_PERMANENT    = D_FTP_REPLY_CLASS_PERMANENT_V,
    D_FTP_REPLY_CLASS_PROTECTED    = D_FTP_REPLY_CLASS_PROTECTED_V
};

// 1.1.2
// dj_ftp_reply_category
//   enum: the second digit of a reply code, naming what the reply concerns.
// Values: ftp_reply_codes.h, 2.
enum dj_ftp_reply_category
{
    D_FTP_REPLY_CATEGORY_SYNTAX         = D_FTP_REPLY_CATEGORY_SYNTAX_V,
    D_FTP_REPLY_CATEGORY_INFORMATION    = D_FTP_REPLY_CATEGORY_INFORMATION_V,
    D_FTP_REPLY_CATEGORY_CONNECTIONS    = D_FTP_REPLY_CATEGORY_CONNECTIONS_V,
    D_FTP_REPLY_CATEGORY_AUTHENTICATION = D_FTP_REPLY_CATEGORY_AUTHENTICATION_V,
    D_FTP_REPLY_CATEGORY_UNSPECIFIED    = D_FTP_REPLY_CATEGORY_UNSPECIFIED_V,
    D_FTP_REPLY_CATEGORY_FILE_SYSTEM    = D_FTP_REPLY_CATEGORY_FILE_SYSTEM_V,
    D_FTP_REPLY_CATEGORY_INVALID        = D_FTP_REPLY_CATEGORY_INVALID_V
};

// 1.1.3
// dj_ftp_reply_code
//   enum: the reply codes of RFC 959 and of the extensions this module
// covers (RFC 2228, 2428, 1639), named so code can say what it means.
// Values: ftp_reply_codes.h, 3.
enum dj_ftp_reply_code
{
    D_FTP_REPLY_RESTART_MARKER           = D_FTP_REPLY_RESTART_MARKER_V,
    D_FTP_REPLY_SERVICE_READY_IN         = D_FTP_REPLY_SERVICE_READY_IN_V,
    D_FTP_REPLY_TRANSFER_STARTING        = D_FTP_REPLY_TRANSFER_STARTING_V,
    D_FTP_REPLY_OPENING_DATA             = D_FTP_REPLY_OPENING_DATA_V,
    D_FTP_REPLY_COMMAND_OK               = D_FTP_REPLY_COMMAND_OK_V,
    D_FTP_REPLY_SUPERFLUOUS              = D_FTP_REPLY_SUPERFLUOUS_V,
    D_FTP_REPLY_SYSTEM_STATUS            = D_FTP_REPLY_SYSTEM_STATUS_V,
    D_FTP_REPLY_DIRECTORY_STATUS         = D_FTP_REPLY_DIRECTORY_STATUS_V,
    D_FTP_REPLY_FILE_STATUS              = D_FTP_REPLY_FILE_STATUS_V,
    D_FTP_REPLY_HELP                     = D_FTP_REPLY_HELP_V,
    D_FTP_REPLY_SYSTEM_TYPE              = D_FTP_REPLY_SYSTEM_TYPE_V,
    D_FTP_REPLY_SERVICE_READY            = D_FTP_REPLY_SERVICE_READY_V,
    D_FTP_REPLY_CLOSING_CONTROL          = D_FTP_REPLY_CLOSING_CONTROL_V,
    D_FTP_REPLY_DATA_OPEN                = D_FTP_REPLY_DATA_OPEN_V,
    D_FTP_REPLY_CLOSING_DATA             = D_FTP_REPLY_CLOSING_DATA_V,
    D_FTP_REPLY_PASSIVE                  = D_FTP_REPLY_PASSIVE_V,
    D_FTP_REPLY_LONG_PASSIVE             = D_FTP_REPLY_LONG_PASSIVE_V,
    D_FTP_REPLY_EXTENDED_PASSIVE         = D_FTP_REPLY_EXTENDED_PASSIVE_V,
    D_FTP_REPLY_LOGGED_IN                = D_FTP_REPLY_LOGGED_IN_V,
    D_FTP_REPLY_SECURITY_LOGGED_IN       = D_FTP_REPLY_SECURITY_LOGGED_IN_V,
    D_FTP_REPLY_SECURITY_ACCEPTED        = D_FTP_REPLY_SECURITY_ACCEPTED_V,
    D_FTP_REPLY_SECURITY_DATA_DONE       = D_FTP_REPLY_SECURITY_DATA_DONE_V,
    D_FTP_REPLY_FILE_ACTION_OK           = D_FTP_REPLY_FILE_ACTION_OK_V,
    D_FTP_REPLY_PATHNAME                 = D_FTP_REPLY_PATHNAME_V,
    D_FTP_REPLY_NEED_PASSWORD            = D_FTP_REPLY_NEED_PASSWORD_V,
    D_FTP_REPLY_NEED_ACCOUNT             = D_FTP_REPLY_NEED_ACCOUNT_V,
    D_FTP_REPLY_SECURITY_MECHANISM_OK    = D_FTP_REPLY_SECURITY_MECHANISM_OK_V,
    D_FTP_REPLY_SECURITY_DATA_MORE       = D_FTP_REPLY_SECURITY_DATA_MORE_V,
    D_FTP_REPLY_NEED_PASSWORD_CHALLENGE =
        D_FTP_REPLY_NEED_PASSWORD_CHALLENGE_V,
    D_FTP_REPLY_FILE_ACTION_PENDING      = D_FTP_REPLY_FILE_ACTION_PENDING_V,
    D_FTP_REPLY_SERVICE_UNAVAILABLE      = D_FTP_REPLY_SERVICE_UNAVAILABLE_V,
    D_FTP_REPLY_CANNOT_OPEN_DATA         = D_FTP_REPLY_CANNOT_OPEN_DATA_V,
    D_FTP_REPLY_TRANSFER_ABORTED         = D_FTP_REPLY_TRANSFER_ABORTED_V,
    D_FTP_REPLY_SECURITY_RESOURCE        = D_FTP_REPLY_SECURITY_RESOURCE_V,
    D_FTP_REPLY_FILE_BUSY                = D_FTP_REPLY_FILE_BUSY_V,
    D_FTP_REPLY_LOCAL_ERROR              = D_FTP_REPLY_LOCAL_ERROR_V,
    D_FTP_REPLY_INSUFFICIENT_STORAGE     = D_FTP_REPLY_INSUFFICIENT_STORAGE_V,
    D_FTP_REPLY_SYNTAX_ERROR             = D_FTP_REPLY_SYNTAX_ERROR_V,
    D_FTP_REPLY_ARGUMENT_ERROR           = D_FTP_REPLY_ARGUMENT_ERROR_V,
    D_FTP_REPLY_NOT_IMPLEMENTED          = D_FTP_REPLY_NOT_IMPLEMENTED_V,
    D_FTP_REPLY_BAD_SEQUENCE             = D_FTP_REPLY_BAD_SEQUENCE_V,
    D_FTP_REPLY_PARAMETER_UNSUPPORTED    = D_FTP_REPLY_PARAMETER_UNSUPPORTED_V,
    D_FTP_REPLY_PROTOCOL_UNSUPPORTED     = D_FTP_REPLY_PROTOCOL_UNSUPPORTED_V,
    D_FTP_REPLY_NOT_LOGGED_IN            = D_FTP_REPLY_NOT_LOGGED_IN_V,
    D_FTP_REPLY_NEED_ACCOUNT_TO_STORE    = D_FTP_REPLY_NEED_ACCOUNT_TO_STORE_V,
    D_FTP_REPLY_PROTECTION_DENIED        = D_FTP_REPLY_PROTECTION_DENIED_V,
    D_FTP_REPLY_POLICY_DENIED            = D_FTP_REPLY_POLICY_DENIED_V,
    D_FTP_REPLY_SECURITY_CHECK_FAILED    = D_FTP_REPLY_SECURITY_CHECK_FAILED_V,
    D_FTP_REPLY_PROT_UNSUPPORTED         = D_FTP_REPLY_PROT_UNSUPPORTED_V,
    D_FTP_REPLY_COMMAND_PROT_UNSUPPORTED =
        D_FTP_REPLY_COMMAND_PROT_UNSUPPORTED_V,
    D_FTP_REPLY_FILE_UNAVAILABLE         = D_FTP_REPLY_FILE_UNAVAILABLE_V,
    D_FTP_REPLY_PAGE_TYPE_UNKNOWN        = D_FTP_REPLY_PAGE_TYPE_UNKNOWN_V,
    D_FTP_REPLY_STORAGE_EXCEEDED         = D_FTP_REPLY_STORAGE_EXCEEDED_V,
    D_FTP_REPLY_NAME_NOT_ALLOWED         = D_FTP_REPLY_NAME_NOT_ALLOWED_V,
    D_FTP_REPLY_INTEGRITY_PROTECTED      = D_FTP_REPLY_INTEGRITY_PROTECTED_V,
    D_FTP_REPLY_PRIVATE_PROTECTED        = D_FTP_REPLY_PRIVATE_PROTECTED_V,
    D_FTP_REPLY_CONFIDENTIAL_PROTECTED   = D_FTP_REPLY_CONFIDENTIAL_PROTECTED_V
};

// 1.2    Replies and parsing
//------------------------------------------------------------------------------
// 1.2.1
// dj_ftp_reply
//   struct: one complete reply. The code prefixes are removed from every line
// that carried one, and the lines are joined by single '\n' bytes, so the
// text of "211-Features:\r\n EPSV\r\n211 End\r\n" is "Features:\n EPSV\nEnd".
struct dj_ftp_reply
{
    unsigned            code;        // the three-digit reply code
    size_t              line_count;  // 1 for a single-line reply
    struct dj_pack_text text;        // the lines, codes removed, '\n'-joined
    bool                truncated;   // text was cut short to fit the storage
};

// 1.2.2
// dj_ftp_status
//   enum: the state of an incremental parse after it consumes input.
enum dj_ftp_status
{
    D_FTP_STATUS_PENDING = 0,  // all input consumed; the item is incomplete
    D_FTP_STATUS_COMPLETE,     // an item completed; input may remain
    D_FTP_STATUS_FAILED        // the input is not well-formed
};

// 1.2.3
// dj_ftp_reply_parser
//   struct: an incremental reply parser. It accepts control-connection bytes
// in chunks of any size, filters Telnet command sequences, and completes one
// reply at a time into caller-provided text storage. Its fields are private;
// use the functions in section 2.2.
struct dj_ftp_reply_parser
{
    char*         storage;       // caller's text storage
    size_t        capacity;      // size of `storage` in bytes
    size_t        length;        // text held for the current reply
    size_t        line_length;   // bytes seen on the current line
    size_t        line_count;    // lines finished in the current reply
    unsigned      code;          // the current reply's code; 0 before it
    char          code_text[3];  // the code's digits as received
    char          prefix[4];     // the current line's first four bytes
    unsigned char telnet;        // Telnet filter state
    bool          truncated;     // the text outgrew `storage`
    bool          failed;        // a malformed line was seen
};


//==============================================================================
// 2.  REPLIES
//==============================================================================

// 2.1    Classification
//------------------------------------------------------------------------------
// pure functions of a reply code. A code is valid when its first digit is 1
// through 6 and its second 0 through 5; the parser is more lenient and
// accepts any second digit, as servers occasionally send one.
/**
 * @brief Whether a reply code is valid.
 *
 * @param[in] _code  the code.
 * @return true if its first digit is 1 to 6 and its second 0 to 5; false
 *         otherwise.
 */
bool
d_ftp_reply_is_valid(
    unsigned _code
);

/**
 * @brief Gives a reply code's class, its first digit.
 *
 * @param[in] _code  the code.
 * @return the class; D_FTP_REPLY_CLASS_INVALID for a code outside 100 to 699.
 */
enum dj_ftp_reply_class
d_ftp_reply_class_of(
    unsigned _code
);

/**
 * @brief Gives a reply code's category, its second digit.
 *
 * @param[in] _code  the code.
 * @return the category; D_FTP_REPLY_CATEGORY_INVALID for a digit past 5 or an
 *         invalid code.
 */
enum dj_ftp_reply_category
d_ftp_reply_category_of(
    unsigned _code
);

/**
 * @brief Returns RFC 959's standard text for a reply code.
 *
 * @param[in] _code the reply code.
 * @return a static string, or NULL for a code with no standard text.
 */
const char*
d_ftp_reply_text(
    unsigned _code
);

// 2.2    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Prepares a reply parser over caller-provided text storage.
 *
 * Text beyond `_capacity - 1` bytes is dropped and the reply is marked
 * truncated; the code and completion are unaffected, so zero capacity (and a
 * NULL `_storage`) gives a parser that reads codes alone.
 *
 * @param[out] _parser   the parser to prepare.
 * @param[in]  _storage  text storage; must outlive the parser's use.
 * @param[in]  _capacity the size of `_storage` in bytes.
 */
void
d_ftp_reply_parser_init(
    struct dj_ftp_reply_parser* _parser,
    char*                       _storage,
    size_t                      _capacity
);

/**
 * @brief Discards any partial reply and clears a failure.
 *
 * @param[in,out] _parser the parser.
 */
void
d_ftp_reply_parser_reset(
    struct dj_ftp_reply_parser* _parser
);

/**
 * @brief Consumes control-connection bytes until a reply completes.
 *
 * Accepts CR LF or a bare LF as the line end, drops stray CR and NUL bytes,
 * and filters Telnet command sequences, so chunks may split anywhere, even
 * inside one. Parsing stops at the end of a reply so pipelined replies are
 * returned one per call; feed the unconsumed rest again.
 *
 * @pre     `_parser` was prepared with d_ftp_reply_parser_init().
 * @post    on D_FTP_STATUS_COMPLETE, `_out->text` points into the
 *          parser's storage and stays valid until the next feed or reset.
 *          After D_FTP_STATUS_FAILED, every feed fails until a reset.
 *
 * @param[in,out] _parser       the parser.
 * @param[in]     _data         received bytes; NULL only if `_length` is 0.
 * @param[in]     _length       their count.
 * @param[out]    _out_used     bytes consumed before returning.
 * @param[out]    _out          the reply, on D_FTP_STATUS_COMPLETE.
 * @return D_FTP_STATUS_COMPLETE when a reply completed,
 *         D_FTP_STATUS_PENDING when more input is needed, or
 *         D_FTP_STATUS_FAILED for a line that cannot begin a reply or for a
 *         NULL argument.
 */
enum dj_ftp_status
d_ftp_reply_parser_feed(
    struct dj_ftp_reply_parser* _parser,
    const char*                 _data,
    size_t                      _length,
    size_t*                     _out_used,
    struct dj_ftp_reply*        _out
);

// 2.3    Formatting
//------------------------------------------------------------------------------
/**
 * @brief Appends a reply, single- or multi-line, ready to send.
 *
 * Each line of `_text` (split at CR, LF, or CR LF) becomes one reply line:
 * the first carries "ddd-" when more follow, the last "ddd ", and any line
 * between that begins with a digit gains a leading space so a client cannot
 * mistake it for the end (RFC 959 4.2). Line breaks in `_text` therefore
 * never inject a reply of their own.
 *
 * @param[in]     _code the reply code; must satisfy d_ftp_reply_is_valid().
 * @param[in]     _text the text; NULL uses d_ftp_reply_text(), or "".
 * @param[in,out] _out  the buffer to append to.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or
 *         D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_reply_format(
    unsigned              _code,
    const char*           _text,
    struct dj_ftp_buffer* _out
);

// 2.4    Errors
//------------------------------------------------------------------------------
/**
 * @brief Maps a reply code onto the error a failed exchange should report.
 *
 * Positive replies (1yz, 2yz, 3yz) map to D_FTP_OK. RFC 2228 protected
 * replies map to D_FTP_ERROR_UNSUPPORTED: they must be unwrapped by the
 * security mechanism before they mean anything.
 *
 * @param[in] _code the reply code.
 * @return the matching error; D_FTP_ERROR_MALFORMED for a non-code.
 */
enum dj_ftp_error
d_ftp_error_from_reply(
    unsigned _code
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_FTP_REPLY_H
