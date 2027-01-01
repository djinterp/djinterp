/*******************************************************************************
* djinterp [net]                                                   smtp_common.h
*
* djinterp SMTP protocol vocabulary.
*   The transport-independent half of the SMTP kernel: the ports and limits of
* RFC 5321, the error codes every SMTP module reports through, reply parsing
* (multiline replies and RFC 3463 enhanced status codes) and reply formatting,
* EHLO capability discovery, mailbox and domain validation, command parsing,
* base64 (RFC 4648), and the message-data transparency procedure of RFC 5321
* section 4.5.2.
*   Nothing here performs I/O or allocates. Every function works on
* caller-owned memory, which is what lets one implementation serve the client,
* the server, and the C++ facade in net/smtp/smtp.hpp.
*   The kernel speaks two dialects: SMTP, and LMTP (RFC 2033), which net/lmtp
* presents as a module of its own. They differ in three places: LMTP's LHLO
* takes the place of EHLO and HELO, its DATA draws one final reply for each
* recipient accepted, and DATA with no recipient accepted fails with 503.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/smtp/smtp_common.h"
*     struct dj_smtp_reply r;
*     d_smtp_reply_clear(&r);
*     d_smtp_reply_feed(&r, line, length);  // once per line
*   and d_smtp_capabilities_parse over an EHLO reply. Nothing here performs I/O
* or allocates; every function works on the caller's memory.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Where D_INTERNAL_NET_HAS_INT64 is 0,
* with no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/smtp/smtp_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Ports
    2.  Protocol limits
    3.  Kernel limits
    4.  Dialects
         1.  dj_smtp_dialect
2.  ERRORS AND BUFFERS
    ------------------
    1.  Error codes
         1.  dj_smtp_error
    2.  Buffers
         1.  dj_smtp_buffer
3.  REPLIES
    -------
    1.  Reply types
         1.  dj_smtp_status
         2.  dj_smtp_reply
    2.  Reply parsing
    3.  Reply codes
    4.  Reply formatting
4.  CAPABILITIES
    ------------
    1.  Capability types
         1.  dj_smtp_extension
         2.  dj_smtp_auth
         3.  dj_smtp_capabilities
    2.  Capability discovery
5.  ADDRESSES AND COMMANDS
    ----------------------
    1.  Validation
    2.  Command types
         1.  dj_smtp_verb
         2.  dj_smtp_command
         3.  dj_smtp_path
         4.  dj_smtp_parameter
    3.  Command parsing
6.  ENCODINGS
    ---------
    1.  Base64
    2.  Message data
         1.  dj_smtp_data_encoder
*/

#ifndef DJINTERP_C_NET_SMTP_COMMON_H
#define DJINTERP_C_NET_SMTP_COMMON_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../net_common.h"           // dj_net_error
#include "../tls/tls.h"              // dj_tls_error
#include "./smtp_common_codes.h"     // its enums' values


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================
// numbers the RFCs fix, and the sizes of the kernel's own fixed buffers.

// 1.1    Ports
//------------------------------------------------------------------------------
// D_SMTP_PORT
//   constant: the relay port, for server-to-server transfer (RFC 5321).
#define D_SMTP_PORT                 25u

// D_SMTP_PORT_SUBMISSION
//   constant: the message-submission port, upgraded with STARTTLS (RFC 6409).
#define D_SMTP_PORT_SUBMISSION      587u

// D_SMTP_PORT_SUBMISSIONS
//   constant: message submission over implicit TLS (RFC 8314).
#define D_SMTP_PORT_SUBMISSIONS     465u

// 1.2    Protocol limits
//------------------------------------------------------------------------------
// D_SMTP_COMMAND_LINE_MAX
//   constant: the longest command line, CRLF included, that every server must
// accept (RFC 5321 section 4.5.3.1.4).
#define D_SMTP_COMMAND_LINE_MAX     512u

// D_SMTP_TEXT_LINE_MAX
//   constant: the longest line of message data, CRLF included (RFC 5321
// section 4.5.3.1.6).
#define D_SMTP_TEXT_LINE_MAX        1000u

// D_SMTP_LOCAL_PART_MAX
//   constant: the longest local-part of a mailbox (section 4.5.3.1.1).
#define D_SMTP_LOCAL_PART_MAX       64u

// D_SMTP_DOMAIN_MAX
//   constant: the longest domain name or address literal (4.5.3.1.2).
#define D_SMTP_DOMAIN_MAX           255u

// D_SMTP_PATH_MAX
//   constant: the longest path, angle brackets included (4.5.3.1.3). A mailbox
// is therefore at most D_SMTP_PATH_MAX - 2 bytes.
#define D_SMTP_PATH_MAX             256u

// 1.3    Kernel limits
//------------------------------------------------------------------------------
// D_SMTP_REPLY_TEXT_MAX
//   constant: bytes of reply text a dj_smtp_reply keeps, NUL included. Longer
// replies keep their code and status and are marked truncated.
#define D_SMTP_REPLY_TEXT_MAX       4096u

// D_SMTP_LINE_MAX
//   constant: the longest line the kernel reads intact, NUL included. It is
// deliberately above the RFC minima: AUTH exchanges may reach 12288 bytes
// under RFC 4954, and lenient peers exceed the 512-byte reply limit. Longer
// lines are reported as D_SMTP_ERROR_LINE_TOO_LONG without losing stream sync.
#define D_SMTP_LINE_MAX             4096u

// 1.4    Dialects
//------------------------------------------------------------------------------
// 1.4.1
// dj_smtp_dialect
//   enum: the protocol a session speaks. LMTP (RFC 2033) is SMTP but in
// three things: LHLO in place of EHLO and HELO, one final reply to the data
// for each recipient accepted, in the order of their RCPTs, and 503 for DATA
// with no recipient accepted. It is never spoken on port 25 (RFC 2033
// section 5).
enum dj_smtp_dialect
{
    D_SMTP_DIALECT_SMTP = 0,  // RFC 5321
    D_SMTP_DIALECT_LMTP       // RFC 2033
};


//==============================================================================
// 2.  ERRORS AND BUFFERS
//==============================================================================
// the error vocabulary shared by every SMTP module, and the caller-owned
// buffer the kernel writes into.

// 2.1    Error codes
//------------------------------------------------------------------------------
// 2.1.1
// dj_smtp_error
//   enum: the outcome of every SMTP kernel operation. D_SMTP_OK is success.
// D_SMTP_ERROR_REJECTED means the peer answered with a negative reply, which
// the session keeps for inspection; every other value is local or transport
// failure.
enum dj_smtp_error
{
    D_SMTP_OK = 0,
    D_SMTP_ERROR_INVALID_ARGUMENT,  // an argument is missing or malformed
    D_SMTP_ERROR_STATE,             // the call is out of order for the session
    D_SMTP_ERROR_OUT_OF_MEMORY,     // an allocation failed
    D_SMTP_ERROR_RESOLVE,           // the host could not be found
    D_SMTP_ERROR_CONNECT,           // no address accepted the connection
    D_SMTP_ERROR_TIMED_OUT,         // an I/O deadline passed
    D_SMTP_ERROR_TRANSPORT,         // the transport failed
    D_SMTP_ERROR_CLOSED,            // the peer closed the connection
    D_SMTP_ERROR_TLS,               // the handshake or certificate check failed
    D_SMTP_ERROR_PROTOCOL,          // the peer broke the protocol
    D_SMTP_ERROR_LINE_TOO_LONG,     // a line, reply or message passed its limit
    D_SMTP_ERROR_REJECTED,          // the peer answered with a negative reply
    D_SMTP_ERROR_UNSUPPORTED,       // not offered by the peer, or not built in
    D_SMTP_ERROR_AUTH,              // the peer refused the credentials
    D_SMTP_ERROR_INSECURE           // credentials would cross in the clear
};

/**
 * @brief Gives a short label for an error.
 *
 * @param[in] _error  the error.
 * @return the label, static; "unknown error" for a value outside the enum;
 *         never NULL.
 */
const char*
d_smtp_error_string(
    enum dj_smtp_error _error
);

/**
 * @brief Maps an error to the dj_net_error net.h's rules give it.
 *
 * @param[in] _error  the error.
 * @return the error; D_NET_ERROR_UNKNOWN for a value outside the enum.
 */
enum dj_net_error
d_smtp_error_to_net(
    enum dj_smtp_error _error
);

/**
 * @brief Gives the error a connection's dj_net_error is here, by the rules
 *        net.h gives the other way.
 *
 * @note D_NET_OK is D_SMTP_OK; INVALID_ARGUMENT, OUT_OF_MEMORY, TIMED_OUT,
 *       and PROTOCOL are their namesakes; a stream that ended or a
 *       connection lost - CLOSED, CONNECTION_RESET, CONNECTION_ABORTED -
 *       is CLOSED; anything else is TRANSPORT. It is how what a session
 *       reads and writes is judged; opening a connection is judged apart,
 *       by d_smtp_client_connect.
 *
 * @param[in] _error  the connection's error.
 * @return the SMTP error; D_SMTP_ERROR_TRANSPORT for a value outside the
 *         enumeration.
 */
enum dj_smtp_error
d_smtp_error_from_net(
    enum dj_net_error _error
);

// the TLS kernel's own types: the two judgments below exist where the
// kernel does, which needs a 64-bit integer type, and are absent where the
// build has none - ISO strict C++98 wherever int64_t is `long long`: a 32-bit
// target, 64-bit Windows or macOS (the owner's ruling of 2026.10.03 on round
// 3's question 1, (a)) - as tls.h is
#if (D_INTERNAL_NET_HAS_INT64 == 1)

/**
 * @brief Gives the error a failed TLS session of the TLS kernel is here.
 *
 * @note A connection that failed beneath TLS by its own error - a
 *       timeout, a reset - is that error, by d_smtp_error_from_net; a
 *       peer that hung up, with close_notify or without, is CLOSED; a lack
 *       of memory is OUT_OF_MEMORY; and anything else - a certificate
 *       refused, a negotiation failed, a peer not speaking TLS, an engine
 *       that failed - is TLS.
 *
 * @param[in] _status  the session's status.
 * @param[in] _cause   what its connection last reported, as
 *                     d_tls_session_transport_error gives it.
 * @return the SMTP error; D_SMTP_OK for D_TLS_OK.
 */
enum dj_smtp_error
d_smtp_error_from_tls(
    enum dj_tls_error _status,
    enum dj_net_error _cause
);

/**
 * @brief Gives the error a failed read or write is when a TLS session of
 *        the TLS kernel carries the stream: the session's own failure, by
 *        d_smtp_error_from_tls, once it has failed - so a TLS failure after
 *        the handshake is TLS, as one during it is - and otherwise
 *        `_result`, the stream's own judgment.
 *
 * @param[in]     _tls     the TLS session beneath the stream, or NULL.
 * @param[in]     _result  what the stream's failure was judged to be.
 * @param[out]    _status  receives the session's failure when there is
 *                         one, and is left alone otherwise; may be NULL.
 * @param[in,out] _cause   receives what the session's connection reported
 *                         when that failed it, and is left alone
 *                         otherwise; may be NULL.
 * @return the SMTP error; `_result` when it is D_SMTP_OK, or `_tls` is
 *         NULL or has not failed.
 */
enum dj_smtp_error
d_smtp_error_from_tls_session(
    const struct dj_tls_session* _tls,
    enum dj_smtp_error           _result,
    enum dj_tls_error*           _status,
    enum dj_net_error*           _cause
);

#endif  // D_INTERNAL_NET_HAS_INT64

// 2.2    Buffers
//------------------------------------------------------------------------------
// 2.2.1
// dj_smtp_buffer
//   struct: a caller-owned byte region the kernel appends into. One byte is
// always held back for a terminating NUL, so `length` stays below `capacity`
// and the contents are a C string as well as a counted span.
struct dj_smtp_buffer
{
    char*  data;      // caller-owned storage
    size_t capacity;  // bytes of storage
    size_t length;    // bytes in use, excluding the NUL
};

/**
 * @brief Points a buffer at its storage and empties it.
 *
 * @param[out] _buffer    the buffer; NULL is ignored.
 * @param[in]  _data      the storage, borrowed; NULL gives a 0-byte buffer, on
 *                        which every append fails.
 * @param[in]  _capacity  its size, in bytes.
 */
void
d_smtp_buffer_init(
    struct dj_smtp_buffer* _buffer,
    char*                  _data,
    size_t                 _capacity
);

/**
 * @brief Appends bytes, keeping the contents NUL-terminated.
 *
 * @param[in,out] _buffer  the buffer to append to.
 * @param[in]     _data    the bytes; may be NULL when `_length` is 0.
 * @param[in]     _length  number of bytes to append.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL buffer or data;
 *         or D_SMTP_ERROR_LINE_TOO_LONG when the bytes do not fit, in which
 *         case the buffer is unchanged.
 */
enum dj_smtp_error
d_smtp_buffer_append(
    struct dj_smtp_buffer* _buffer,
    const void*            _data,
    size_t                 _length
);

/**
 * @brief Appends a NUL-terminated string.
 *
 * @param[in,out] _buffer  the buffer to append to.
 * @param[in]     _text    the string to append.
 * @return as d_smtp_buffer_append().
 */
enum dj_smtp_error
d_smtp_buffer_append_text(
    struct dj_smtp_buffer* _buffer,
    const char*            _text
);

/**
 * @brief Appends the decimal form of a number.
 *
 * @param[in,out] _buffer  the buffer to append to.
 * @param[in]     _value   the number.
 * @return as d_smtp_buffer_append().
 */
enum dj_smtp_error
d_smtp_buffer_append_number(
    struct dj_smtp_buffer* _buffer,
    size_t                 _value
);


//==============================================================================
// 3.  REPLIES
//==============================================================================
// A reply is a three-digit code and one or more lines of text (RFC 5321
// section 4.2); with ENHANCEDSTATUSCODES each line also opens with a
// class.subject.detail status (RFC 2034, RFC 3463).

// 3.1    Reply types
//------------------------------------------------------------------------------
// 3.1.1
// dj_smtp_status
//   struct: an RFC 3463 enhanced status code. A class of 0 means the reply
// carried none.
struct dj_smtp_status
{
    unsigned int status_class;  // 2, 4 or 5; 0 when absent
    unsigned int subject;       // 0 to 999
    unsigned int detail;        // 0 to 999
};

// 3.1.2
// dj_smtp_reply
//   struct: one reply, assembled a line at a time. `text` holds each line's
// text - what follows the code and its separator - joined by '\n' and
// NUL-terminated.
struct dj_smtp_reply
{
    unsigned int          code;                        // 0 before any line
    struct dj_smtp_status status;                      // from the first line
    size_t                line_count;                  // lines parsed
    size_t                length;                      // bytes held in text
    bool                  complete;                    // final line parsed
    bool                  truncated;                   // text overflowed
    char                  text[D_SMTP_REPLY_TEXT_MAX];
};

// 3.2    Reply parsing
//------------------------------------------------------------------------------
// d_smtp_reply_clear - empties a reply for reuse; a NULL reply is ignored
/**
 * @brief Empties a reply for reuse.
 *
 * @param[in,out] _reply  the reply; NULL is ignored.
 */
void
d_smtp_reply_clear(
    struct dj_smtp_reply* _reply
);

/**
 * @brief Parses one reply line into a reply under construction.
 *
 * @param[in,out] _reply   the reply being assembled; must not be complete.
 * @param[in]     _line    the line, without its CRLF.
 * @param[in]     _length  length of `_line`.
 * @post On success, `_reply->complete` records whether this was the final
 *       line. Text beyond D_SMTP_REPLY_TEXT_MAX is dropped and flagged.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument or a
 *         complete reply; D_SMTP_ERROR_PROTOCOL when the line is not a reply
 *         line, or carries a different code from the reply's first line.
 */
enum dj_smtp_error
d_smtp_reply_feed(
    struct dj_smtp_reply* _reply,
    const char*           _line,
    size_t                _length
);

/**
 * @brief Gives one line of a reply's stored text.
 *
 * @param[in]  _reply   the reply.
 * @param[in]  _index   the line, from 0.
 * @param[out] _length  the line's length; may be NULL.
 * @return the line, not NUL-terminated, inside the reply's storage; NULL past
 *         the last line kept.
 */
const char*
d_smtp_reply_line(
    const struct dj_smtp_reply* _reply,
    size_t                      _index,
    size_t*                     _length
);

// 3.3    Reply codes
//------------------------------------------------------------------------------
// classification by first digit - all O(1), none fail
/**
 * @brief Whether a reply code is positive completion, 2yz.
 *
 * @param[in] _code  the code.
 * @return true if it is; false otherwise.
 */
bool
d_smtp_code_is_positive(
    unsigned int _code
);

/**
 * @brief Whether a reply code is positive intermediate, 3yz.
 *
 * @param[in] _code  the code.
 * @return true if it is; false otherwise.
 */
bool
d_smtp_code_is_intermediate(
    unsigned int _code
);

/**
 * @brief Whether a reply code is transient negative completion, 4yz.
 *
 * @param[in] _code  the code.
 * @return true if it is; false otherwise.
 */
bool
d_smtp_code_is_transient(
    unsigned int _code
);

/**
 * @brief Whether a reply code is permanent negative completion, 5yz.
 *
 * @param[in] _code  the code.
 * @return true if it is; false otherwise.
 */
bool
d_smtp_code_is_permanent(
    unsigned int _code
);

// 3.4    Reply formatting
//------------------------------------------------------------------------------
/**
 * @brief Appends a complete reply, CRLFs included, ready for a server to send.
 *
 * @param[in,out] _buffer  receives the reply.
 * @param[in]     _code    the reply code, 200 to 599.
 * @param[in]     _status  enhanced status for every line, or NULL for none.
 * @param[in]     _text    the text; each '\n' starts another reply line, and
 *                         every line but the last is sent with a hyphen.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument, a code
 *         out of range, or text containing CR; D_SMTP_ERROR_LINE_TOO_LONG when
 *         the buffer is too small, in which case it is unchanged.
 */
enum dj_smtp_error
d_smtp_reply_format(
    struct dj_smtp_buffer*       _buffer,
    unsigned int                 _code,
    const struct dj_smtp_status* _status,
    const char*                  _text
);


//==============================================================================
// 4.  CAPABILITIES
//==============================================================================
// what a server offers, as discovered from its EHLO reply.

// 4.1    Capability types
//------------------------------------------------------------------------------
// 4.1.1
// dj_smtp_extension
//   enum: service extensions the kernel recognizes, as combinable bits.
// Values: smtp_common_codes.h, 1.
enum dj_smtp_extension
{
    D_SMTP_EXTENSION_NONE                = D_SMTP_EXTENSION_NONE_V,
    D_SMTP_EXTENSION_PIPELINING          = D_SMTP_EXTENSION_PIPELINING_V,
    D_SMTP_EXTENSION_SIZE                = D_SMTP_EXTENSION_SIZE_V,
    D_SMTP_EXTENSION_8BITMIME            = D_SMTP_EXTENSION_8BITMIME_V,
    D_SMTP_EXTENSION_STARTTLS            = D_SMTP_EXTENSION_STARTTLS_V,
    D_SMTP_EXTENSION_AUTH                = D_SMTP_EXTENSION_AUTH_V,
    D_SMTP_EXTENSION_ENHANCEDSTATUSCODES = D_SMTP_EXTENSION_ENHANCEDSTATUSCODES_V,
    D_SMTP_EXTENSION_SMTPUTF8            = D_SMTP_EXTENSION_SMTPUTF8_V,
    D_SMTP_EXTENSION_CHUNKING            = D_SMTP_EXTENSION_CHUNKING_V,
    D_SMTP_EXTENSION_DSN                 = D_SMTP_EXTENSION_DSN_V
};

// 4.1.2
// dj_smtp_auth
//   enum: SASL mechanisms, as combinable bits. D_SMTP_AUTH_NONE doubles as
// "choose the best one offered" where a mechanism is requested.
// Values: smtp_common_codes.h, 2.
enum dj_smtp_auth
{
    D_SMTP_AUTH_NONE     = D_SMTP_AUTH_NONE_V,
    D_SMTP_AUTH_PLAIN    = D_SMTP_AUTH_PLAIN_V,
    D_SMTP_AUTH_LOGIN    = D_SMTP_AUTH_LOGIN_V,
    D_SMTP_AUTH_CRAM_MD5 = D_SMTP_AUTH_CRAM_MD5_V,
    D_SMTP_AUTH_XOAUTH2  = D_SMTP_AUTH_XOAUTH2_V
};

// 4.1.3
// dj_smtp_capabilities
//   struct: the extensions and mechanisms a server offered in its EHLO reply.
struct dj_smtp_capabilities
{
    unsigned int extensions;  // D_SMTP_EXTENSION_* bits
    unsigned int auth;        // D_SMTP_AUTH_* bits offered
    size_t       size_limit;  // declared SIZE; 0 when absent or unlimited
    bool         extended;    // EHLO succeeded (false after a HELO fallback)
};

// 4.2    Capability discovery
//------------------------------------------------------------------------------
// d_smtp_capabilities_clear - forgets every capability; NULL is ignored
/**
 * @brief Forgets every capability.
 *
 * @param[in,out] _capabilities  the capabilities; NULL is ignored.
 */
void
d_smtp_capabilities_clear(
    struct dj_smtp_capabilities* _capabilities
);

/**
 * @brief Reads the extensions and SASL mechanisms from an EHLO reply.
 *
 * @param[out] _capabilities  receives the capabilities; cleared first.
 * @param[in]  _reply         a complete 250 reply to EHLO.
 * @return D_SMTP_OK, or D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument or a
 *         reply that is not a complete 250.
 */
enum dj_smtp_error
d_smtp_capabilities_parse(
    struct dj_smtp_capabilities* _capabilities,
    const struct dj_smtp_reply*  _reply
);

// name lookups for SASL mechanisms - O(1), none fail; an unknown mechanism
// has no name (NULL) and an unknown name maps to D_SMTP_AUTH_NONE
/**
 * @brief Gives a SASL mechanism's name.
 *
 * @param[in] _mechanism  the mechanism.
 * @return the name, static; NULL for a mechanism the table does not hold.
 */
const char*
d_smtp_auth_name(
    enum dj_smtp_auth _mechanism
);

/**
 * @brief Finds the SASL mechanism a name gives, in any case.
 *
 * @param[in] _name    the name; it need not end in NUL.
 * @param[in] _length  its length.
 * @return the mechanism; D_SMTP_AUTH_NONE for a name no mechanism has, and for
 *         NULL.
 */
enum dj_smtp_auth
d_smtp_auth_from_name(
    const char* _name,
    size_t      _length
);


//==============================================================================
// 5.  ADDRESSES AND COMMANDS
//==============================================================================
// validation keeps malformed or injected text off the wire; parsing is what a
// server needs to read commands. Validation also rejects CR, LF and NUL
// everywhere, which is the kernel's defence against command injection.

// 5.1    Validation
//------------------------------------------------------------------------------
// predicates - none fail, a NULL argument is simply invalid:
//   address  a Mailbox (RFC 5321 section 4.1.2): dot-string or quoted
//            local-part, "@", and a domain or address literal
//   domain   a domain name or address literal, as EHLO takes
// `_allow_utf8` admits UTF-8 in local-parts and domain labels (RFC 6531).
// Whether free text may join a command line - no CR, LF or NUL - is
// codec_line.h's d_net_line_is_clean.
/**
 * @brief Whether a text is a Mailbox (RFC 5321, section 4.1.2): a dot-string or
 *        quoted local-part, "@", and a domain or address literal.
 *
 * @param[in] _address     the text; it need not end in NUL.
 * @param[in] _length      its length, within the path's limit.
 * @param[in] _allow_utf8  whether UTF-8 is admitted in the local-part and the
 *                         domain's labels (RFC 6531).
 * @return true if it is; false otherwise, and for NULL.
 */
bool
d_smtp_address_is_valid(
    const char* _address,
    size_t      _length,
    bool        _allow_utf8
);

/**
 * @brief Whether a text is a domain name or address literal, as EHLO takes.
 *
 * @param[in] _domain      the text; it need not end in NUL.
 * @param[in] _length      its length.
 * @param[in] _allow_utf8  whether bytes from 0x80 count as letters, the whole
 *                         name being valid UTF-8.
 * @return true if it is; false otherwise, and for NULL.
 */
bool
d_smtp_domain_is_valid(
    const char* _domain,
    size_t      _length,
    bool        _allow_utf8
);

// 5.2    Command types
//------------------------------------------------------------------------------
// 5.2.1
// dj_smtp_verb
//   enum: the commands a server recognizes, LMTP's LHLO among them.
enum dj_smtp_verb
{
    D_SMTP_VERB_UNKNOWN = 0,
    D_SMTP_VERB_HELO,
    D_SMTP_VERB_EHLO,
    D_SMTP_VERB_MAIL,
    D_SMTP_VERB_RCPT,
    D_SMTP_VERB_DATA,
    D_SMTP_VERB_RSET,
    D_SMTP_VERB_NOOP,
    D_SMTP_VERB_QUIT,
    D_SMTP_VERB_VRFY,
    D_SMTP_VERB_HELP,
    D_SMTP_VERB_STARTTLS,
    D_SMTP_VERB_AUTH,
    D_SMTP_VERB_LHLO      // LMTP's (RFC 2033 section 4.1)
};

// 5.2.2
// dj_smtp_command
//   struct: a parsed command line. `argument` points into the parsed line and
// is not NUL-terminated.
struct dj_smtp_command
{
    enum dj_smtp_verb verb;
    const char*       argument;
    size_t            argument_length;
};

// 5.2.3
// dj_smtp_path
//   struct: the path argument of MAIL or RCPT. Both members point into the
// parsed argument; `address` may be empty (the null reverse-path), and
// `parameters` is NULL when no ESMTP parameters follow.
struct dj_smtp_path
{
    const char* address;
    size_t      address_length;
    const char* parameters;
    size_t      parameters_length;
};

// 5.2.4
// dj_smtp_parameter
//   struct: one ESMTP parameter, "keyword[=value]"; `value` is NULL when the
// parameter carries none.
struct dj_smtp_parameter
{
    const char* keyword;
    size_t      keyword_length;
    const char* value;
    size_t      value_length;
};

// 5.3    Command parsing
//------------------------------------------------------------------------------
/**
 * @brief Splits a command line into its verb and argument.
 *
 * @param[in]  _line     the line, without its CRLF.
 * @param[in]  _length   length of `_line`.
 * @param[out] _command  receives the verb (D_SMTP_VERB_UNKNOWN when it is not
 *                       recognized) and the trimmed argument.
 * @return D_SMTP_OK, or D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument.
 */
enum dj_smtp_error
d_smtp_command_parse(
    const char*             _line,
    size_t                  _length,
    struct dj_smtp_command* _command
);

/**
 * @brief Parses "FROM:<path> parameters" or "TO:<path> parameters".
 *
 * @note A source route ("@a,@b:user@c") is accepted and ignored, as RFC 5321
 *       section 4.1.1.3 requires; a space after the colon is tolerated.
 *
 * @param[in]  _argument  the command's argument.
 * @param[in]  _length    length of `_argument`.
 * @param[in]  _keyword   "FROM:" or "TO:", matched without regard to case.
 * @param[out] _path      receives the address and parameters.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument; or
 *         D_SMTP_ERROR_PROTOCOL when the argument is malformed.
 */
enum dj_smtp_error
d_smtp_path_parse(
    const char*          _argument,
    size_t               _length,
    const char*          _keyword,
    struct dj_smtp_path* _path
);

/**
 * @brief Reads the parameter at a cursor and advances past it.
 *
 * @param[in,out] _cursor     where to read; left after the word read.
 * @param[in]     _end        the end of the parameters.
 * @param[out]    _parameter  the keyword and any value, views into the text.
 * @return true if a parameter was read; false once none is left. It never
 *         fails.
 */
bool
d_smtp_parameter_next(
    const char**              _cursor,
    const char*               _end,
    struct dj_smtp_parameter* _parameter
);


//==============================================================================
// 6.  ENCODINGS
//==============================================================================
// base64 carries SASL exchanges; the data encoder applies transparency (dot
// doubling) and normalizes every line ending to CRLF, since RFC 5321 forbids
// bare CR and bare LF on the wire.

// 6.1    Base64
//------------------------------------------------------------------------------
// SASL's base64, into a buffer: the encoding itself is net's
// (net/codec/codec_base64.h), padded and strict as RFC 4648 section 4 has it.
/**
 * @brief Appends the base64 encoding of a byte range.
 *
 * @param[in,out] _buffer  receives the encoding.
 * @param[in]     _data    the bytes; may be NULL when `_length` is 0.
 * @param[in]     _length  number of bytes.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument; or
 *         D_SMTP_ERROR_LINE_TOO_LONG when the encoding does not fit, in which
 *         case the buffer is unchanged.
 */
enum dj_smtp_error
d_smtp_buffer_append_base64(
    struct dj_smtp_buffer* _buffer,
    const void*            _data,
    size_t                 _length
);

/**
 * @brief Appends the bytes a base64 text decodes to.
 *
 * @note Decoding is strict: no whitespace, and padding exactly as RFC 4648
 *       section 4 specifies.
 *
 * @param[in,out] _buffer  receives the decoded bytes, NUL-terminated.
 * @param[in]     _text    the base64 text.
 * @param[in]     _length  length of `_text`.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument;
 *         D_SMTP_ERROR_PROTOCOL for malformed text; or
 *         D_SMTP_ERROR_LINE_TOO_LONG when the result does not fit. The buffer
 *         is unchanged unless the call succeeds.
 */
enum dj_smtp_error
d_smtp_buffer_append_from_base64(
    struct dj_smtp_buffer* _buffer,
    const char*            _text,
    size_t                 _length
);

// 6.2    Message data
//------------------------------------------------------------------------------
// 6.2.1
// dj_smtp_data_encoder
//   struct: streaming state of the DATA encoder, carried across calls so a
// message can be encoded in chunks of any size.
struct dj_smtp_data_encoder
{
    bool line_start;  // the next byte begins a line
    bool after_cr;    // the last byte was a CR already sent as CRLF
};

/**
 * @brief Resets an encoder to the start of a message.
 *
 * @param[out] _encoder  the encoder.
 */
void
d_smtp_data_encoder_init(
    struct dj_smtp_data_encoder* _encoder
);

/**
 * @brief Encodes as much of a message as fits in a buffer, dots stuffed and
 *        lines ended in CRLF.
 *
 * @param[in,out] _encoder  the encoder, whose state carries line starts across
 *                          calls.
 * @param[in]     _input    the message's bytes.
 * @param[in]     _length   how many.
 * @param[in,out] _buffer   the buffer; each input byte needs at most two output
 *                          bytes.
 * @return how many input bytes it consumed; what is left is for the next call;
 *         0 for a NULL argument.
 */
size_t
d_smtp_data_encode(
    struct dj_smtp_data_encoder* _encoder,
    const char*                  _input,
    size_t                       _length,
    struct dj_smtp_buffer*       _buffer
);

/**
 * @brief Appends the end-of-data marker, ending an unterminated last line.
 *
 * @param[in,out] _encoder  the encoder; reset on success.
 * @param[in,out] _buffer   receives at most five bytes.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument; or
 *         D_SMTP_ERROR_LINE_TOO_LONG when the marker does not fit.
 */
enum dj_smtp_error
d_smtp_data_finish(
    struct dj_smtp_data_encoder* _encoder,
    struct dj_smtp_buffer*       _buffer
);

/**
 * @brief Reads a line of DATA, for a server.
 *
 * @note Every pointer is required.
 *
 * @param[in]  _line            the line, without its CRLF.
 * @param[in]  _length          its length.
 * @param[out] _payload         the payload, a leading transparency dot removed;
 *                              a view into the line.
 * @param[out] _payload_length  its length.
 * @return true if the line is the end-of-data marker; false otherwise, with the
 *         payload given.
 */
bool
d_smtp_data_unstuff(
    const char*  _line,
    size_t       _length,
    const char** _payload,
    size_t*      _payload_length
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_SMTP_COMMON_H
