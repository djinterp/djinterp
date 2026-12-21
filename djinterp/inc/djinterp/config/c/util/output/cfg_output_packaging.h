/*******************************************************************************
* djinterp [utility]                                      cfg_output_packaging.h
*
*   Build-time defaults for output packaging: what an output configuration
* does with a document when its caller does not say - write it as it is,
* compress it, or put it in a container - and with which codec and container.
*   Every knob here is a DEFAULT. A configuration's members are the runtime
* options and always win; these choose only what a new one holds, C's
* d_output_config_init and C++'s default output_config alike (the owner's
* ruling of 2026-11-09: complete configurability when the user decides,
* sensible defaults when not). How a container compresses its entries is
* cfg_archive.h's, and a codec's tuning is cfg_compress.h's. The C++'s
* config/cpp/util/output/cfg_output_packaging.h includes this one.
*
*   targets:  c/util/output/output_packaging.h and
*             cpp/util/output/output_packaging.hpp -> D_INTERNAL_OUTPUT_*
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   Define any of the three knobs before djinterp's headers, on the command
* line or in a user configuration, to change what a new output configuration
* holds; c/util/output/output_packaging.h and its C++ counterpart include
* this.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_OUTPUT_PACK, D_CFG_OUTPUT_CODEC and D_CFG_OUTPUT_FORMAT, below.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/util/output/cfg_output_packaging.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_CONFIG_C_UTIL_OUTPUT_CFG_OUTPUT_PACKAGING_H
#define DJINTERP_CONFIG_C_UTIL_OUTPUT_CFG_OUTPUT_PACKAGING_H 1

// djinterp
#include "../../../cfg_common.h"  // D_CFG_* helpers, user overrides


/*
TABLE OF CONTENTS
=================
0.  OUTPUT PACKAGING CONFIGURATION
    ------------------------------
    1.    Defaults                     (D_CFG_OUTPUT_PACK, _CODEC, _FORMAT)
    2.    Validation of the knobs
    3.    Derived values               (D_INTERNAL_OUTPUT_*)
*/


//==============================================================================
// 0.  OUTPUT PACKAGING CONFIGURATION
//==============================================================================

// --- 0.1  Defaults ---

// D_CFG_OUTPUT_PACK
//   brief: what a document becomes on its way to the sink: 0 itself (the
// default), 1 compressed with D_CFG_OUTPUT_CODEC, 2 an entry of one container
// in D_CFG_OUTPUT_FORMAT. enum dj_pack_mode's order, and pack_mode's: none,
// compress, archive.
#ifndef D_CFG_OUTPUT_PACK
#   define D_CFG_OUTPUT_PACK 0
#endif  // D_CFG_OUTPUT_PACK

// D_CFG_OUTPUT_CODEC
//   brief: the codec compress mode uses, by its dj_codec_id number: 0 store,
// 1 deflate, 2 zlib, 3 gzip (the default), 4 bzip2, 5 xz, 6 zstd, 7 lz4,
// 8 brotli.
#ifndef D_CFG_OUTPUT_CODEC
#   define D_CFG_OUTPUT_CODEC 3
#endif  // D_CFG_OUTPUT_CODEC

// D_CFG_OUTPUT_FORMAT
//   brief: the container archive mode uses, by its dj_format_id number: 0 zip
// (the default), 1 tar, 2 gz, 3 tar.gz, 4 7z, 5 rar.
//   Whether the container's entries are stored or compressed is cfg_archive.h's
// D_CFG_ARCHIVE_STORE_ONLY, and the method its _ZIP_METHOD and
// _SEVENZIP_METHOD.
#ifndef D_CFG_OUTPUT_FORMAT
#   define D_CFG_OUTPUT_FORMAT 0
#endif  // D_CFG_OUTPUT_FORMAT

// --- 0.2  Validation of the knobs ---

#if ( (D_CFG_NORM(D_CFG_OUTPUT_PACK) < 0) ||                                  \
      (D_CFG_NORM(D_CFG_OUTPUT_PACK) > 2) )
#   error "D_CFG_OUTPUT_PACK must be 0 (none), 1 (compress) or 2 (archive)"
#endif
#if ( (D_CFG_NORM(D_CFG_OUTPUT_CODEC) < 0) ||                                 \
      (D_CFG_NORM(D_CFG_OUTPUT_CODEC) > 8) )
#   error "D_CFG_OUTPUT_CODEC must be a dj_codec_id number, 0 to 8"
#endif
#if ( (D_CFG_NORM(D_CFG_OUTPUT_FORMAT) < 0) ||                                \
      (D_CFG_NORM(D_CFG_OUTPUT_FORMAT) > 5) )
#   error "D_CFG_OUTPUT_FORMAT must be a dj_format_id number, 0 to 5"
#endif

// --- 0.3  Derived values (D_INTERNAL_*) ---

// D_INTERNAL_OUTPUT_PACK
//   brief: D_CFG_OUTPUT_PACK as the integer a new configuration holds: C's
// enum dj_pack_mode, and what output_config's constructor converts to
// pack_mode.
#define D_INTERNAL_OUTPUT_PACK  D_CFG_NORM(D_CFG_OUTPUT_PACK)

// D_INTERNAL_OUTPUT_CODEC
//   brief: D_CFG_OUTPUT_CODEC as the integer a new configuration holds: C's
// enum dj_codec_id, and what output_config's constructor converts to
// DCodecId.
#define D_INTERNAL_OUTPUT_CODEC  D_CFG_NORM(D_CFG_OUTPUT_CODEC)

// D_INTERNAL_OUTPUT_FORMAT
//   brief: D_CFG_OUTPUT_FORMAT as the integer a new configuration holds: C's
// enum dj_format_id, and what output_config's constructor converts to
// format_id.
#define D_INTERNAL_OUTPUT_FORMAT  D_CFG_NORM(D_CFG_OUTPUT_FORMAT)


#endif  // DJINTERP_CONFIG_C_UTIL_OUTPUT_CFG_OUTPUT_PACKAGING_H
