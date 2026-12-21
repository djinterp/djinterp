/*******************************************************************************
* djinterp [net]                                                      ftp_fact.h
*
* FTP file facts: modification times and sizes (RFC 3659).
*   The YYYYMMDDHHMMSS[.sss] timestamps of MDTM, MFMT, and MLSx, with calendar
* validation and Unix-time conversion, and the decimal sizes SIZE reports.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_fact.h"
*     struct dj_ftp_time t;
*     int64_t            seconds;
*     if (d_ftp_time_parse(text, length, &t) == D_FTP_OK)
*         d_ftp_time_to_unix(&t, &seconds);
*   and d_ftp_parse_size for SIZE. Nothing here performs I/O or allocates:
* parsers return spans into the caller's memory, and writers fill a
* dj_ftp_buffer the caller set up with d_ftp_buffer_init, unchanged on failure.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_fact.h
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
         1.  D_FTP_TIME_SIZE
2.  TYPES
    -----
    1.  Timestamps
         1.  dj_ftp_time
3.  TIMESTAMPS AND SIZES
    --------------------
    1.  Timestamps
    2.  Sizes
*/

#ifndef DJINTERP_C_NET_FTP_FACT_H
#define DJINTERP_C_NET_FTP_FACT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ftp_common.h"            // dj_ftp_error, dj_ftp_buffer
#include "../net_common.h"           // D_INTERNAL_NET_HAS_INT64
#include "../../config/c/cfg_net.h"  // D_INTERNAL_NET_REQUIRE_BACKENDS
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t,
                                                      // uint16_t, uint64_t


// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_fact.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Buffer sizes
//------------------------------------------------------------------------------
// 1.1.1
// D_FTP_TIME_SIZE
//   constant: bytes for a timestamp with milliseconds, "YYYYMMDDHHMMSS.sss",
// and its terminator.
#define D_FTP_TIME_SIZE          19


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Timestamps
//------------------------------------------------------------------------------
// 2.1.1
// dj_ftp_time
//   struct: a calendar time as FTP writes it (RFC 3659 time-val). MDTM and
// MLSx times are UTC; times read from LIST output are the server's local
// time, which it does not name.
struct dj_ftp_time
{
    uint16_t year;         // 1-9999
    uint8_t  month;        // 1-12
    uint8_t  day;          // 1-31, as the month allows
    uint8_t  hour;         // 0-23
    uint8_t  minute;       // 0-59
    uint8_t  second;       // 0-60, allowing a leap second
    uint16_t millisecond;  // 0-999
};


//==============================================================================
// 3.  TIMESTAMPS AND SIZES
//==============================================================================

// 3.1    Timestamps
//------------------------------------------------------------------------------
/**
 * @brief Reports whether every field of a time is in range, the day checked
 *        against its month and year.
 *
 * @param[in] _time the time; NULL is invalid.
 * @return true if valid.
 */
bool
d_ftp_time_is_valid(
    const struct dj_ftp_time* _time
);

/**
 * @brief Parses an RFC 3659 time-val, "YYYYMMDDHHMMSS[.sss]", as MDTM and
 *        MLSx write it; surrounding blanks are ignored and fractions past
 *        milliseconds are truncated.
 *
 * @param[in]  _text   the text.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    the time.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or D_FTP_ERROR_MALFORMED.
 */
enum dj_ftp_error
d_ftp_time_parse(
    const char*         _text,
    size_t              _length,
    struct dj_ftp_time* _out
);

/**
 * @brief Appends a time-val, with or without milliseconds.
 *
 * @param[in]     _time             the time; must be valid.
 * @param[in]     _with_millisecond true to append ".sss".
 * @param[in,out] _out              the buffer to append to.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or
 *         D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_time_format(
    const struct dj_ftp_time* _time,
    bool                      _with_millisecond,
    struct dj_ftp_buffer*     _out
);

/**
 * @brief Converts a UTC time to seconds since 1970-01-01T00:00:00Z,
 *        milliseconds dropped.
 *
 * @param[in]  _time        the time; must be valid.
 * @param[out] _out_seconds the count; negative before 1970.
 * @return D_FTP_OK or D_FTP_ERROR_INVALID_ARGUMENT.
 */
enum dj_ftp_error
d_ftp_time_to_unix(
    const struct dj_ftp_time* _time,
    int64_t*                  _out_seconds
);

/**
 * @brief Converts seconds since 1970-01-01T00:00:00Z to a UTC time.
 *
 * @param[in]  _seconds the count.
 * @param[out] _out     the time, milliseconds zero.
 * @return D_FTP_OK, or D_FTP_ERROR_INVALID_ARGUMENT for a NULL `_out` or a
 *         date outside years 1 to 9999.
 */
enum dj_ftp_error
d_ftp_time_from_unix(
    int64_t             _seconds,
    struct dj_ftp_time* _out
);

// 3.2    Sizes
//------------------------------------------------------------------------------
/**
 * @brief Parses the text of a 213 reply to SIZE: a decimal byte count,
 *        surrounding blanks ignored.
 *
 * @param[in]  _text     the text.
 * @param[in]  _length   its length in bytes.
 * @param[out] _out_size the count.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or D_FTP_ERROR_MALFORMED,
 *         overflow included.
 */
enum dj_ftp_error
d_ftp_parse_size(
    const char* _text,
    size_t      _length,
    uint64_t*   _out_size
);

D_EXTERN_C_END

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "ftp_fact.h: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_FTP_FACT_H
