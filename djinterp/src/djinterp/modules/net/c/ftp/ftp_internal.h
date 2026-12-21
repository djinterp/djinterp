/*******************************************************************************
* djinterp [net]                                                  ftp_internal.h
*
* Private helpers shared by the net/ftp/ sources.
*   Bounded number parsing, span trimming, all-or-nothing buffer appends, the
* Telnet byte filter, and civil calendar arithmetic. ASCII classes and
* case-insensitive comparison are net's codec's (codec_ascii.h). Not
* installed, and not part of the public interface.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/ftp/ftp_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Telnet
         1.  dj_ftp_internal_telnet
         2.  dj_ftp_internal_telnet_state
2.  HELPERS
    -------
    1.  Spans
    2.  Numbers
    3.  Buffers
    4.  Telnet
    5.  Calendar
*/

#ifndef DJINTERP_NET_FTP_FTP_INTERNAL_H
#define DJINTERP_NET_FTP_FTP_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_common.h"  // dj_ftp_buffer, dj_ftp_error
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t,
                                                             // uint64_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_internal.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Telnet
//------------------------------------------------------------------------------
// 1.1.1
// dj_ftp_internal_telnet
//   enum: the Telnet bytes (RFC 854) that the control connection may carry.
enum dj_ftp_internal_telnet
{
    D_FTP_INTERNAL_TELNET_WILL = 251,  // negotiation: an option follows
    D_FTP_INTERNAL_TELNET_WONT = 252,  // negotiation: an option follows
    D_FTP_INTERNAL_TELNET_DO   = 253,  // negotiation: an option follows
    D_FTP_INTERNAL_TELNET_DONT = 254,  // negotiation: an option follows
    D_FTP_INTERNAL_TELNET_IAC  = 255   // "interpret as command"
};

// 1.1.2
// dj_ftp_internal_telnet_state
//   enum: the states of the incremental Telnet filter.
enum dj_ftp_internal_telnet_state
{
    D_FTP_INTERNAL_TELNET_STATE_DATA = 0,  // reading data
    D_FTP_INTERNAL_TELNET_STATE_COMMAND,   // an IAC was just read
    D_FTP_INTERNAL_TELNET_STATE_OPTION     // a negotiation awaits its option
};


//==============================================================================
// 2.  HELPERS
//==============================================================================

// 2.1    Spans
//------------------------------------------------------------------------------
// d_ftp_internal_trim() drops leading blanks and trailing blanks, CR, and LF.
// What drops only a line's ending, and what finds a line break, is net's
// codec_line.h.
/**
 * @brief Gives a span without its leading blanks, nor its trailing blanks, CR
 *        and LF.
 *
 * @param[in] _text    the bytes.
 * @param[in] _length  how many.
 * @return the trimmed span, inside `_text`.
 */
struct dj_pack_text
d_ftp_internal_trim(
    const char* _text,
    size_t      _length
);

// 2.2    Numbers
//------------------------------------------------------------------------------
// d_ftp_internal_is_number() reports whether a span is one or more decimal
// digits; d_ftp_internal_digits_value() reads digits the caller has already
// checked, four at most, so the value cannot overflow.
/**
 * @brief Whether a span is one or more decimal digits.
 *
 * @param[in] _span  the span.
 * @return true if it is; false otherwise.
 */
bool
d_ftp_internal_is_number(
    struct dj_pack_text _span
);

/**
 * @brief Reads digits the caller has checked.
 *
 * @param[in] _text   the digits.
 * @param[in] _count  how many, four at most, so the value cannot overflow.
 * @return the value.
 */
unsigned
d_ftp_internal_digits_value(
    const char* _text,
    size_t      _count
);

/**
 * @brief Parses a run of decimal digits into a bounded value.
 *
 * @param[in]  _text      the digits; every byte must be one.
 * @param[in]  _length    their count; zero fails.
 * @param[in]  _max       the largest value accepted, up to UINT64_MAX.
 * @param[out] _out_value the value, written only on success.
 * @return true on success; false for an empty field, a non-digit, or a value
 *         above `_max`, which is refused before it could overflow.
 */
bool
d_ftp_internal_parse_uint(
    const char* _text,
    size_t      _length,
    uint64_t    _max,
    uint64_t*   _out_value
);

// 2.3    Buffers
//------------------------------------------------------------------------------
// every writer requires a buffer d_ftp_internal_buffer_ok() accepts: storage
// present, and the length inside it with room left for the terminator, which
// is always kept. d_ftp_internal_room() is the number of bytes such a buffer
// can still take; d_ftp_internal_rollback() truncates it to an earlier
// length, undoing a partial write.
/**
 * @brief Whether a buffer meets every writer's invariants.
 *
 * @param[in] _buffer  the buffer.
 * @return true if its storage is present and its length inside it, with room
 *         for the terminator always kept; false otherwise, and for NULL.
 */
bool
d_ftp_internal_buffer_ok(
    const struct dj_ftp_buffer* _buffer
);

/**
 * @brief Counts the bytes a valid buffer can still take, its terminator
 *        reserved.
 *
 * @param[in] _buffer  the buffer, one d_ftp_internal_buffer_ok() accepts.
 * @return the count.
 */
size_t
d_ftp_internal_room(
    const struct dj_ftp_buffer* _buffer
);

/**
 * @brief Truncates a buffer back to a mark, undoing a partial write.
 *
 * @param[in,out] _out   the buffer.
 * @param[in]     _mark  the length to go back to.
 */
void
d_ftp_internal_rollback(
    struct dj_ftp_buffer* _out,
    size_t                _mark
);

/**
 * @brief Appends bytes and re-terminates the buffer, all or nothing.
 *
 * @param[in,out] _out    the buffer.
 * @param[in]     _data   the bytes; may be NULL when `_length` is 0.
 * @param[in]     _length their count.
 * @return true if the bytes and the terminator fit; false, having appended
 *         nothing, otherwise.
 */
bool
d_ftp_internal_append(
    struct dj_ftp_buffer* _out,
    const char*           _data,
    size_t                _length
);

/**
 * @brief Appends one byte, all or nothing.
 *
 * @param[in,out] _out the buffer.
 * @param[in]     _c   the byte.
 * @return true if it fit; false, having appended nothing, otherwise.
 */
bool
d_ftp_internal_append_char(
    struct dj_ftp_buffer* _out,
    char                  _c
);

/**
 * @brief Appends a NUL-terminated string, all or nothing.
 *
 * @param[in,out] _out  the buffer.
 * @param[in]     _text the string.
 * @return true if it fit; false, having appended nothing, otherwise.
 */
bool
d_ftp_internal_append_text(
    struct dj_ftp_buffer* _out,
    const char*           _text
);

/**
 * @brief Appends a value in decimal, zero-padded to a minimum width.
 *
 * @param[in,out] _out   the buffer.
 * @param[in]     _value the value.
 * @param[in]     _width the minimum number of digits; 0 for no padding.
 * @return true if the whole field fit; false, having appended nothing,
 *         otherwise.
 */
bool
d_ftp_internal_append_uint(
    struct dj_ftp_buffer* _out,
    uint64_t              _value,
    size_t                _width
);

/**
 * @brief Appends text composed in a scratch buffer, all or nothing.
 *
 * @param[in,out] _out   the buffer.
 * @param[in]     _local the composed text.
 * @return D_FTP_OK, or D_FTP_ERROR_BUFFER_TOO_SMALL with `_out` unchanged.
 */
enum dj_ftp_error
d_ftp_internal_commit(
    struct dj_ftp_buffer*       _out,
    const struct dj_ftp_buffer* _local
);

// 2.4    Telnet
//------------------------------------------------------------------------------
/**
 * @brief Advances the Telnet filter by one byte.
 *
 * IAC IAC yields one data byte 0xFF; IAC WILL, WONT, DO, or DONT swallows the
 * option byte after it; any other IAC command is two bytes long.
 *
 * @param[in,out] _state the filter state, which starts at
 *                       D_FTP_INTERNAL_TELNET_STATE_DATA.
 * @param[in]     _byte  the next byte received.
 * @return true if the byte is data; false if it belongs to a command.
 */
bool
d_ftp_internal_telnet_accept(
    unsigned char* _state,
    unsigned char  _byte
);

// 2.5    Calendar
//------------------------------------------------------------------------------
// days from 1970-01-01 to a proleptic Gregorian date, negative before it, and
// back again; `_month` is 1 through 12 and `_day` 1 through 31.
/**
 * @brief Counts the days from 1970-01-01 to a proleptic Gregorian date.
 *
 * @param[in] _year   the year.
 * @param[in] _month  the month, 1 to 12.
 * @param[in] _day    the day, 1 to 31.
 * @return the days, negative before 1970-01-01.
 */
int64_t
d_ftp_internal_days_from_civil(
    int64_t  _year,
    unsigned _month,
    unsigned _day
);

/**
 * @brief Gives the proleptic Gregorian date some days from 1970-01-01.
 *
 * @param[in]  _days       the days, negative before 1970-01-01.
 * @param[out] _out_year   the year.
 * @param[out] _out_month  the month, 1 to 12.
 * @param[out] _out_day    the day, 1 to 31.
 */
void
d_ftp_internal_civil_from_days(
    int64_t   _days,
    int64_t*  _out_year,
    unsigned* _out_month,
    unsigned* _out_day
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_FTP_FTP_INTERNAL_H
