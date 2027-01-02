/*******************************************************************************
* djinterp [net]                                                   ftp_listing.h
*
* FTP directory listings: Unix, DOS, MLSx, and bare names.
*   Detects the dialect of a listing line and parses it into an entry - type,
* size, modification time, permissions, owner, group, and link target, as far
* as the dialect provides them - as spans into the line.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_listing.h"
*     struct dj_ftp_entry entry;
*     if (d_ftp_listing_parse(line, length, D_FTP_LISTING_AUTO, &now,
*                             &entry) == D_FTP_LINE_ENTRY)
*         ...
*   once per line. `now` dates a Unix listing's year-less times. The entry's
* fields are spans into the line.
*
* OPTIONS
* -------
*   Each call's dialect: D_FTP_LISTING_AUTO detects it per line, or the caller
* names one, as from d_ftp_listing_detect.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_listing.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Entries
         1.  dj_ftp_entry_type
         2.  dj_ftp_entry_known
         3.  dj_ftp_entry
    2.  Dialects and results
         1.  dj_ftp_listing_format
         2.  dj_ftp_line_result
2.  DIRECTORY LISTINGS
    ------------------
    1.  Detection and parsing
*/

#ifndef DJINTERP_C_NET_FTP_LISTING_H
#define DJINTERP_C_NET_FTP_LISTING_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text
#include "./ftp_fact.h"                      // dj_ftp_time
#include "../net_common.h"                   // D_INTERNAL_NET_HAS_INT64
#include "../../config/c/cfg_net.h"          // D_INTERNAL_NET_REQUIRE_BACKENDS
#include "./ftp_listing_codes.h"             // its enum's values
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_listing.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Entries
//------------------------------------------------------------------------------
// 1.1.1
// dj_ftp_entry_type
//   enum: what a listing entry names.
enum dj_ftp_entry_type
{
    D_FTP_ENTRY_UNKNOWN = 0,        // the listing did not say
    D_FTP_ENTRY_FILE,               // a regular file
    D_FTP_ENTRY_DIRECTORY,          // a directory
    D_FTP_ENTRY_SYMLINK,            // a symbolic link
    D_FTP_ENTRY_CURRENT_DIRECTORY,  // MLSx "cdir": the listed directory
    D_FTP_ENTRY_PARENT_DIRECTORY,   // MLSx "pdir": its parent
    D_FTP_ENTRY_OTHER               // a device, pipe, socket, or OS type
};

// 1.1.2
// dj_ftp_entry_known
//   enum: bit flags recording which dj_ftp_entry fields a line supplied;
// fields whose bit is clear hold zero and mean nothing.
// Values: ftp_listing_codes.h, 1.
enum dj_ftp_entry_known
{
    D_FTP_ENTRY_KNOWN_NONE        = D_FTP_ENTRY_KNOWN_NONE_V,
    D_FTP_ENTRY_KNOWN_SIZE        = D_FTP_ENTRY_KNOWN_SIZE_V,
    D_FTP_ENTRY_KNOWN_MODIFIED    = D_FTP_ENTRY_KNOWN_MODIFIED_V,
    D_FTP_ENTRY_KNOWN_TIME        = D_FTP_ENTRY_KNOWN_TIME_V,
    D_FTP_ENTRY_KNOWN_UTC         = D_FTP_ENTRY_KNOWN_UTC_V,
    D_FTP_ENTRY_KNOWN_MODE        = D_FTP_ENTRY_KNOWN_MODE_V,
    D_FTP_ENTRY_KNOWN_OWNER       = D_FTP_ENTRY_KNOWN_OWNER_V,
    D_FTP_ENTRY_KNOWN_GROUP       = D_FTP_ENTRY_KNOWN_GROUP_V,
    D_FTP_ENTRY_KNOWN_UNIQUE      = D_FTP_ENTRY_KNOWN_UNIQUE_V,
    D_FTP_ENTRY_KNOWN_PERMISSIONS = D_FTP_ENTRY_KNOWN_PERMISSIONS_V,
    D_FTP_ENTRY_KNOWN_LINK_TARGET = D_FTP_ENTRY_KNOWN_LINK_TARGET_V
};

// 1.1.3
// dj_ftp_entry
//   struct: one parsed listing line. Every span points into that line.
struct dj_ftp_entry
{
    struct dj_pack_text    name;         // the entry's name; never empty
    struct dj_pack_text    link_target;  // a symbolic link's target
    struct dj_pack_text    owner;        // owning user
    struct dj_pack_text    group;        // owning group
    struct dj_pack_text    unique;       // MLSx "unique" fact
    struct dj_pack_text    permissions;  // MLSx "perm" fact, e.g. "adfrw"
    enum dj_ftp_entry_type type;         // what the entry names
    uint64_t               size;         // size in bytes
    struct dj_ftp_time     modified;     // last modification time
    uint32_t               mode;         // Unix mode bits, e.g. 0755
    unsigned               known;        // D_FTP_ENTRY_KNOWN_* bits
};

// 1.2    Dialects and results
//------------------------------------------------------------------------------
// 1.2.1
// dj_ftp_listing_format
//   enum: the dialect of a directory listing line.
enum dj_ftp_listing_format
{
    D_FTP_LISTING_AUTO = 0,  // detect per line
    D_FTP_LISTING_UNIX,      // "ls -l" style LIST output
    D_FTP_LISTING_DOS,       // Windows / IIS style LIST output
    D_FTP_LISTING_MLSX,      // RFC 3659 MLSD and MLST output
    D_FTP_LISTING_NAMES      // NLST output: one bare name per line
};

// 1.2.2
// dj_ftp_line_result
//   enum: what parsing one listing line produced.
enum dj_ftp_line_result
{
    D_FTP_LINE_ENTRY = 0,  // an entry was parsed
    D_FTP_LINE_SKIP,       // a line that names nothing, e.g. "total 48"
    D_FTP_LINE_MALFORMED   // a line in no recognized form
};


//==============================================================================
// 2.  DIRECTORY LISTINGS
//==============================================================================
// LIST output is unstandardized; it is parsed here as the two dialects that
// cover nearly every server. Prefer MLSD, whose machine-readable form
// (RFC 3659 7) carries exact sizes and UTC times.

// 2.1    Detection and parsing
//------------------------------------------------------------------------------
/**
 * @brief Guesses the dialect of one listing line from its shape.
 *
 * @param[in] _line   the line.
 * @param[in] _length its length in bytes.
 * @return the dialect, or D_FTP_LISTING_AUTO when the line matches none.
 */
enum dj_ftp_listing_format
d_ftp_listing_detect(
    const char* _line,
    size_t      _length
);

/**
 * @brief Parses one line of a directory listing.
 *
 * Unix lines accept "ls -l" dates ("Sep 25 12:34", "Sep 25  2024") and ISO
 * dates ("2024-09-25 12:34"); a date without a year takes the latest year
 * that does not put it more than a day after `_now`. Symbolic link names are
 * split at " -> ". DOS lines accept two- and four-digit years and 12- or
 * 24-hour times. Only CR and LF are trimmed from the end: trailing spaces
 * belong to the name.
 *
 * @param[in]  _line   the line.
 * @param[in]  _length its length in bytes.
 * @param[in]  _format the dialect, or D_FTP_LISTING_AUTO to detect it.
 * @param[in]  _now    the current time, to date Unix entries without a year;
 *                     NULL leaves such dates unknown.
 * @param[out] _out    the entry; its spans point into `_line`.
 * @return D_FTP_LINE_ENTRY, D_FTP_LINE_SKIP, or D_FTP_LINE_MALFORMED
 *         (including for a NULL argument).
 */
enum dj_ftp_line_result
d_ftp_listing_parse(
    const char*                _line,
    size_t                     _length,
    enum dj_ftp_listing_format _format,
    const struct dj_ftp_time*  _now,
    struct dj_ftp_entry*       _out
);

D_EXTERN_C_END

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "ftp_listing.h: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_FTP_LISTING_H
