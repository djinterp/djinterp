/*******************************************************************************
* djinterp [net]                                          ftp_listing_internal.h
*
* Private helpers shared by the listing parser's files.
*   ftp_listing.c holds detection, the line dispatcher, and the token scanning
* every dialect uses; ftp_listing_unix.c, ftp_listing_dos.c, and
* ftp_listing_mlsx.c each hold one dialect. What crosses between them is
* declared here. Not installed, and not part of the public interface.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/ftp/ftp_listing_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TOKENS
    ------
    1.  Scanning
    2.  Clocks
2.  DIALECTS
    --------
    1.  Unix
    2.  DOS
    3.  MLSx
*/

#ifndef DJINTERP_NET_FTP_FTP_LISTING_INTERNAL_H
#define DJINTERP_NET_FTP_FTP_LISTING_INTERNAL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_fact.h"  // dj_ftp_time
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_listing.h"  // dj_ftp_entry
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TOKENS
//==============================================================================

// 1.1    Scanning
//------------------------------------------------------------------------------
// A line is read as blank-separated tokens: skip_blanks() returns the first
// position at or after `_position` that is not a space or tab, token_end()
// the first that is, and span_at() the part of `_line` from `_start` to
// `_end`, both clamped to the line.
/**
 * @brief Finds the first position at or after another that is not a space or a
 *        tab.
 *
 * @param[in] _line      the line.
 * @param[in] _position  where to start.
 * @return the position, at most the line's length.
 */
size_t
d_ftp_internal_skip_blanks(
    struct dj_pack_text _line,
    size_t              _position
);

/**
 * @brief Finds the first space or tab at or after a position.
 *
 * @param[in] _line      the line.
 * @param[in] _position  where to start.
 * @return the position; the line's length if there is none.
 */
size_t
d_ftp_internal_token_end(
    struct dj_pack_text _line,
    size_t              _position
);

/**
 * @brief Gives the part of a line between two positions, both clamped to it.
 *
 * @param[in] _line   the line.
 * @param[in] _start  the first position.
 * @param[in] _end    the position after the last.
 * @return the span, inside the line.
 */
struct dj_pack_text
d_ftp_internal_span_at(
    struct dj_pack_text _line,
    size_t              _start,
    size_t              _end
);

// 1.2    Clocks
//------------------------------------------------------------------------------
// d_ftp_internal_read_clock() reads "HH:MM" into `_time`'s hour and minute,
// as both the Unix and the DOS dialects write a time of day.
/**
 * @brief Reads "H:MM" or "HH:MM" into a time's hour and minute, as both the
 *        Unix and DOS dialects write them.
 *
 * @param[in]     _token  the token.
 * @param[in,out] _time   the time; only its hour and minute are written, and
 *                        only on success.
 * @return true if read; false otherwise.
 */
bool
d_ftp_internal_read_clock(
    struct dj_pack_text _token,
    struct dj_ftp_time* _time
);


//==============================================================================
// 2.  DIALECTS
//==============================================================================
// each parse function reads one line of its dialect into `_out`, returning
// D_FTP_LINE_ENTRY, D_FTP_LINE_SKIP for a line that names nothing, or
// D_FTP_LINE_MALFORMED. The recognizers are what detection sniffs with.

// 2.1    Unix
//------------------------------------------------------------------------------
// d_ftp_internal_unix_mode() reads a permission field, "drwxr-xr-x" and
// kin, into an entry type and mode bits; `_now` places year-less dates.
/**
 * @brief Reads an "ls -l" permission field into an entry type and mode bits.
 *
 * @param[in]  _field     the field, as "drwxr-sr-x", with an optional eleventh
 *                        '+', '.' or '@'.
 * @param[out] _out_type  the entry type.
 * @param[out] _out_mode  the mode bits.
 * @return true if read; false for a field of another shape.
 */
bool
d_ftp_internal_unix_mode(
    struct dj_pack_text     _field,
    enum dj_ftp_entry_type* _out_type,
    uint32_t*               _out_mode
);

/**
 * @brief Parses a Unix ls -l line.
 *
 * @param[in]  _line  the line.
 * @param[in]  _now   the time that places a date without a year; NULL leaves
 *                    such a time unknown.
 * @param[out] _out   the entry.
 * @return D_FTP_LINE_ENTRY for an entry, D_FTP_LINE_SKIP for a line that holds
 *         none, or D_FTP_LINE_MALFORMED.
 */
enum dj_ftp_line_result
d_ftp_internal_parse_unix(
    struct dj_pack_text       _line,
    const struct dj_ftp_time* _now,
    struct dj_ftp_entry*      _out
);

// 2.2    DOS
//------------------------------------------------------------------------------
// d_ftp_internal_is_dos_date() recognizes "MM-DD-YY" and "MM-DD-YYYY".
/**
 * @brief Whether a token is a DOS listing's date, "MM-DD-YY" or "MM-DD-YYYY".
 *
 * @param[in] _token  the token.
 * @return true if it is; false otherwise.
 */
bool
d_ftp_internal_is_dos_date(
    struct dj_pack_text _token
);

/**
 * @brief Parses a DOS listing line.
 *
 * @param[in]  _line  the line.
 * @param[out] _out   the entry.
 * @return D_FTP_LINE_ENTRY for an entry, D_FTP_LINE_SKIP for a line that holds
 *         none, or D_FTP_LINE_MALFORMED.
 */
enum dj_ftp_line_result
d_ftp_internal_parse_dos(
    struct dj_pack_text  _line,
    struct dj_ftp_entry* _out
);

// 2.3    MLSx
//------------------------------------------------------------------------------
// d_ftp_internal_mlsx_split() divides a line into its facts and its name at
// the first space after a ';', reporting whether the line had facts.
/**
 * @brief Splits an MLSx line into its facts and its name (RFC 3659, 7.2).
 *
 * @param[in]  _line       the line; an MLST line's extra leading space is
 *                         skipped.
 * @param[out] _out_facts  the facts, to the first space, ending in ';'.
 * @param[out] _out_name   the name after it.
 * @return true if the line had facts; false otherwise.
 */
bool
d_ftp_internal_mlsx_split(
    struct dj_pack_text  _line,
    struct dj_pack_text* _out_facts,
    struct dj_pack_text* _out_name
);

/**
 * @brief Parses an MLSD or MLST line: its facts, then its name.
 *
 * @param[in]  _line  the line.
 * @param[out] _out   the entry.
 * @return D_FTP_LINE_ENTRY for an entry, D_FTP_LINE_SKIP for a line that holds
 *         none, or D_FTP_LINE_MALFORMED.
 */
enum dj_ftp_line_result
d_ftp_internal_parse_mlsx(
    struct dj_pack_text  _line,
    struct dj_ftp_entry* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_FTP_FTP_LISTING_INTERNAL_H
