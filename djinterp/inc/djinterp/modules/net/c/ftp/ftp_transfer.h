/*******************************************************************************
* djinterp [net]                                                  ftp_transfer.h
*
* FTP transfer parameters and ASCII line-ending conversion.
*   TYPE, STRU, and MODE arguments (RFC 959 3.1 and 3.4) in both directions,
* and the incremental CR LF conversion an ASCII-type transfer needs between
* local text and the network's NVT form.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_transfer.h"
*     struct dj_ftp_ascii_state st;
*     d_ftp_ascii_init(&st);
*     d_ftp_ascii_to_network(&st, data, length, &used, &out);
*     ...
*     d_ftp_ascii_finish(&st, &out);
*   for an ASCII transfer; d_ftp_type_format and its kin write and read TYPE,
* STRU and MODE. Nothing here performs I/O or allocates: parsers return spans
* into the caller's memory, and writers fill a dj_ftp_buffer the caller set up
* with d_ftp_buffer_init, unchanged on failure.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_transfer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Buffer sizes
         1.  D_FTP_TYPE_ARGUMENT_SIZE
2.  TYPES
    -----
    1.  Transfer parameters
         1.  dj_ftp_data_type
         2.  dj_ftp_format_control
         3.  dj_ftp_type
         4.  dj_ftp_structure
         5.  dj_ftp_transfer_mode
    2.  ASCII conversion
         1.  dj_ftp_ascii_state
3.  TRANSFER PARAMETERS
    -------------------
    1.  Representation type
    2.  Parameter codes
4.  ASCII TRANSFERS
    ---------------
    1.  Line-ending conversion
*/

#ifndef DJINTERP_C_NET_FTP_TRANSFER_H
#define DJINTERP_C_NET_FTP_TRANSFER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ftp_common.h"            // dj_ftp_error, dj_ftp_buffer
#include "./ftp_transfer_codes.h"    // its enums' values


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_transfer.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Buffer sizes
//------------------------------------------------------------------------------
// 1.1.1
// D_FTP_TYPE_ARGUMENT_SIZE
//   constant: bytes for the longest TYPE argument, "L 255", and its
// terminator.
#define D_FTP_TYPE_ARGUMENT_SIZE 6


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Transfer parameters
//------------------------------------------------------------------------------
// 2.1.1
// dj_ftp_data_type
//   enum: the representation type named by TYPE; the values are the codes.
// Values: ftp_transfer_codes.h, 1.
enum dj_ftp_data_type
{
    D_FTP_TYPE_ASCII  = D_FTP_TYPE_ASCII_V,
    D_FTP_TYPE_EBCDIC = D_FTP_TYPE_EBCDIC_V,
    D_FTP_TYPE_IMAGE  = D_FTP_TYPE_IMAGE_V,
    D_FTP_TYPE_LOCAL  = D_FTP_TYPE_LOCAL_V
};

// 2.1.2
// dj_ftp_format_control
//   enum: the format control that may follow the ASCII and EBCDIC types.
// Values: ftp_transfer_codes.h, 2.
enum dj_ftp_format_control
{
    D_FTP_FORMAT_NONE             = D_FTP_FORMAT_NONE_V,
    D_FTP_FORMAT_NON_PRINT        = D_FTP_FORMAT_NON_PRINT_V,
    D_FTP_FORMAT_TELNET           = D_FTP_FORMAT_TELNET_V,
    D_FTP_FORMAT_CARRIAGE_CONTROL = D_FTP_FORMAT_CARRIAGE_CONTROL_V
};

// 2.1.3
// dj_ftp_type
//   struct: a complete TYPE argument.
struct dj_ftp_type
{
    enum dj_ftp_data_type      data_type;  // A, E, I, or L
    enum dj_ftp_format_control format;     // A and E only; NONE omits it
    unsigned                   byte_size;  // L only: bits per byte, 1-255
};

// 2.1.4
// dj_ftp_structure
//   enum: the file structure named by STRU; the values are the codes.
// Values: ftp_transfer_codes.h, 3.
enum dj_ftp_structure
{
    D_FTP_STRUCTURE_FILE   = D_FTP_STRUCTURE_FILE_V,
    D_FTP_STRUCTURE_RECORD = D_FTP_STRUCTURE_RECORD_V,
    D_FTP_STRUCTURE_PAGE   = D_FTP_STRUCTURE_PAGE_V
};

// 2.1.5
// dj_ftp_transfer_mode
//   enum: the transmission mode named by MODE; the values are the codes.
// Values: ftp_transfer_codes.h, 4.
enum dj_ftp_transfer_mode
{
    D_FTP_MODE_STREAM     = D_FTP_MODE_STREAM_V,
    D_FTP_MODE_BLOCK      = D_FTP_MODE_BLOCK_V,
    D_FTP_MODE_COMPRESSED = D_FTP_MODE_COMPRESSED_V,
    D_FTP_MODE_DEFLATE    = D_FTP_MODE_DEFLATE_V
};

// 2.2    ASCII conversion
//------------------------------------------------------------------------------
// 2.2.1
// dj_ftp_ascii_state
//   struct: the state an ASCII-mode conversion carries between chunks, so a
// CR LF split across two reads is still recognized. Prepare it with
// d_ftp_ascii_init().
struct dj_ftp_ascii_state
{
    bool pending_cr;  // the previous chunk ended in CR
};


//==============================================================================
// 3.  TRANSFER PARAMETERS
//==============================================================================

// 3.1    Representation type
//------------------------------------------------------------------------------
/**
 * @brief Appends a TYPE argument, such as "I", "A N", or "L 8".
 *
 * @param[in]     _type the type; L needs a byte size of 1 to 255.
 * @param[in,out] _out  the buffer to append to.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or
 *         D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_type_format(
    const struct dj_ftp_type* _type,
    struct dj_ftp_buffer*     _out
);

/**
 * @brief Parses a TYPE argument, case-insensitively.
 *
 * An A or E type without a format control reads as NON_PRINT, the RFC 959
 * default; types other than L read with a byte size of 8.
 *
 * @param[in]  _text   the argument.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    the parsed type.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, D_FTP_ERROR_MALFORMED, or
 *         D_FTP_ERROR_UNSUPPORTED for an unknown type code (reply 504).
 */
enum dj_ftp_error
d_ftp_type_parse(
    const char*         _text,
    size_t              _length,
    struct dj_ftp_type* _out
);

// 3.2    Parameter codes
//------------------------------------------------------------------------------
// single-letter STRU and MODE arguments, read case-insensitively. Each
// returns false, leaving `_out` untouched, for an unknown code.
/**
 * @brief Reads a STRU argument, in any case.
 *
 * @param[in]  _code  the single-letter code.
 * @param[out] _out   the structure, written only on success.
 * @return true if the code is known; false, leaving `_out` untouched,
 *         otherwise.
 */
bool
d_ftp_structure_from_code(
    char                   _code,
    enum dj_ftp_structure* _out
);

/**
 * @brief Reads a MODE argument, in any case.
 *
 * @param[in]  _code  the single-letter code.
 * @param[out] _out   the transfer mode, written only on success.
 * @return true if the code is known; false, leaving `_out` untouched,
 *         otherwise.
 */
bool
d_ftp_mode_from_code(
    char                       _code,
    enum dj_ftp_transfer_mode* _out
);


//==============================================================================
// 4.  ASCII TRANSFERS
//==============================================================================
// TYPE A transfers carry text with CR LF line endings (RFC 959 3.1.1.1). The
// converters are incremental: each converts as much of its input as fits,
// reports how much it consumed, and carries a split CR LF across calls in
// its state.

// 4.1    Line-ending conversion
//------------------------------------------------------------------------------
/**
 * @brief Prepares conversion state for a new transfer.
 *
 * @param[out] _state the state.
 */
void
d_ftp_ascii_init(
    struct dj_ftp_ascii_state* _state
);

/**
 * @brief Converts local text for sending: each LF not already preceded by
 *        CR becomes CR LF.
 *
 * @param[in,out] _state        the transfer's state.
 * @param[in]     _data         the local text; NULL only if `_length` is 0.
 * @param[in]     _length       its length in bytes.
 * @param[out]    _out_used     input bytes converted.
 * @param[in,out] _out          the buffer to append to.
 * @return D_FTP_OK, or D_FTP_ERROR_INVALID_ARGUMENT. A full buffer is not an
 *         error: `_out_used` falls short of `_length`.
 */
enum dj_ftp_error
d_ftp_ascii_to_network(
    struct dj_ftp_ascii_state* _state,
    const char*                _data,
    size_t                     _length,
    size_t*                    _out_used,
    struct dj_ftp_buffer*      _out
);

/**
 * @brief Converts received text to local form: CR LF becomes LF, and the
 *        Telnet CR NUL becomes a bare CR.
 *
 * @param[in,out] _state        the transfer's state.
 * @param[in]     _data         the received text; NULL only if `_length`
 *                              is 0.
 * @param[in]     _length       its length in bytes.
 * @param[out]    _out_used     input bytes converted.
 * @param[in,out] _out          the buffer to append to.
 * @return D_FTP_OK, or D_FTP_ERROR_INVALID_ARGUMENT. A full buffer is not an
 *         error: `_out_used` falls short of `_length`.
 */
enum dj_ftp_error
d_ftp_ascii_from_network(
    struct dj_ftp_ascii_state* _state,
    const char*                _data,
    size_t                     _length,
    size_t*                    _out_used,
    struct dj_ftp_buffer*      _out
);

/**
 * @brief Ends a received transfer, emitting the CR that a final chunk may
 *        have left pending.
 *
 * @param[in,out] _state the transfer's state.
 * @param[in,out] _out   the buffer to append to.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or
 *         D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_ascii_finish(
    struct dj_ftp_ascii_state* _state,
    struct dj_ftp_buffer*      _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_FTP_TRANSFER_H
