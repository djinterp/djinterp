/*******************************************************************************
* djinterp [test]                                              cfg_test_output.h
*
* Build-time defaults for how DTest packs its report, for both faces.
*   Whether the report file is written as it is, compressed or put in a
* container; with which codec and container; and whether the container's
* entries are stored or compressed.
*
*   Every knob here is a default. A C builder's packaging
* (d_test_report_builder_set_packaging) and a DTestOptionSet's slots (pack,
* compressor, archive_format, compress_opts and archive_opts) are the run-time
* options and always win; these choose only what a new builder or
* default_test_options() holds (the owner's ruling of 2026-11-09: complete
* configurability when the user decides, sensible defaults when not).
*
*   Each knob falls back to the library's own, so a build that sets only the
* library's knobs (cfg_output_packaging.h, cfg_archive.h) gets the same
* packing from DTest, and one that sets these gets DTest's report packed one
* way and everything else another. The knobs speak the library's numbers:
* dj_codec_id's and dj_format_id's.
*
*   targets:  modules/test/c/output/test_packaging.h and, through
*             cfg_test_options.h, modules/test/cpp/test_options.hpp
*             -> D_INTERNAL_TEST_OUTPUT_*
*   requires: cfg_common.h; the C library's cfg_output_packaging.h, which
*             these fall back to
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h includes this file through
* cfg_test_options.h, and test_packaging.h includes it. Define a knob before
* that, or pass it with -D, to change its default.
*
*     cc -DD_CFG_TEST_OUTPUT_PACK=2 -DD_CFG_TEST_OUTPUT_FORMAT=3 ...
*
* OPTIONS
* -------
*   Each knob is only a default; the run-time options always win.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_OUTPUT_PACK, D_CFG_TEST_OUTPUT_CODEC, D_CFG_TEST_OUTPUT_FORMAT,
* D_CFG_TEST_OUTPUT_LEVEL and D_CFG_TEST_OUTPUT_STORE_ONLY; each falls back to
* the library's own (D_CFG_OUTPUT_PACK, D_CFG_OUTPUT_CODEC, D_CFG_OUTPUT_FORMAT,
* D_CFG_ARCHIVE_LEVEL, D_CFG_ARCHIVE_STORE_ONLY).
*
*
* path:      /inc/djinterp/modules/test/config/c/cfg_test_output.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.13
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  USER KNOBS
    ----------
    1.  Packing
    2.  Compressing the entries
2.  VALIDATION
    ----------
3.  RESOLVED
    --------
*/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_OUTPUT_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_OUTPUT_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // root first
#include "../../../../config/c/util/output/cfg_output_packaging.h"  // the library's defaults


//==============================================================================
// 1.  USER KNOBS
//==============================================================================

// 1.1    Packing
//------------------------------------------------------------------------------

// D_CFG_TEST_OUTPUT_PACK
//   knob: what DTest's report file becomes: 0 itself, 1 compressed with
// D_CFG_TEST_OUTPUT_CODEC, 2 an entry of one container in
// D_CFG_TEST_OUTPUT_FORMAT. Default: D_CFG_OUTPUT_PACK, which is 0.
#ifndef D_CFG_TEST_OUTPUT_PACK
    #define D_CFG_TEST_OUTPUT_PACK D_CFG_OUTPUT_PACK
#endif  // D_CFG_TEST_OUTPUT_PACK

// D_CFG_TEST_OUTPUT_CODEC
//   knob: the codec the report is compressed with, by its dj_codec_id number,
// which is DTestCompressor's order too: 0 store, 1 deflate, 2 zlib, 3 gzip,
// 4 bzip2, 5 xz, 6 zstd, 7 lz4, 8 brotli. Default: D_CFG_OUTPUT_CODEC, which
// is 3.
#ifndef D_CFG_TEST_OUTPUT_CODEC
    #define D_CFG_TEST_OUTPUT_CODEC D_CFG_OUTPUT_CODEC
#endif  // D_CFG_TEST_OUTPUT_CODEC

// D_CFG_TEST_OUTPUT_FORMAT
//   knob: the container the report is put in, by its dj_format_id number: 0
// zip, 1 tar, 2 gz, 3 tar.gz, 4 7z, 5 rar. Default: D_CFG_OUTPUT_FORMAT, which
// is 0.
//   DTestArchiveFormat, the C++ face's, orders gz and tar.gz the other way
// round; cfg_test_options.h converts for it, so the knob speaks the
// library's numbers.
#ifndef D_CFG_TEST_OUTPUT_FORMAT
    #define D_CFG_TEST_OUTPUT_FORMAT D_CFG_OUTPUT_FORMAT
#endif  // D_CFG_TEST_OUTPUT_FORMAT

// 1.2    Compressing the entries
//------------------------------------------------------------------------------

// D_CFG_TEST_OUTPUT_STORE_ONLY
//   knob: whether the report's entries in a ZIP or 7z container are stored
// (1) or compressed (0); -1, the default, leaves the archive options'
// store_only as the archive makes it, so the container follows cfg_archive.h's
// D_CFG_ARCHIVE_STORE_ONLY.
//   A stored report can be searched inside the container without a codec; a
// compressed one is much smaller, since DTest's PDFs are not compressed
// within.
#ifndef D_CFG_TEST_OUTPUT_STORE_ONLY
    #define D_CFG_TEST_OUTPUT_STORE_ONLY -1
#endif  // D_CFG_TEST_OUTPUT_STORE_ONLY

// D_CFG_TEST_OUTPUT_LEVEL
//   knob: the container's compression effort for the report, 0-9; -1, the
// default, leaves the archive options' level as the archive makes it, so the
// container follows cfg_archive.h's D_CFG_ARCHIVE_LEVEL.
#ifndef D_CFG_TEST_OUTPUT_LEVEL
    #define D_CFG_TEST_OUTPUT_LEVEL -1
#endif  // D_CFG_TEST_OUTPUT_LEVEL


//==============================================================================
// 2.  VALIDATION
//==============================================================================

#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_PACK) < 0) ||                             \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_PACK) > 2) )
    #error "D_CFG_TEST_OUTPUT_PACK must be 0, 1 or 2 (none, compress, archive)"
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_CODEC) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_CODEC) > 8) )
    #error "D_CFG_TEST_OUTPUT_CODEC must be a dj_codec_id number, 0 to 8"
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_FORMAT) < 0) ||                           \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_FORMAT) > 5) )
    #error "D_CFG_TEST_OUTPUT_FORMAT must be a dj_format_id number, 0 to 5"
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_STORE_ONLY) < -1) ||                      \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_STORE_ONLY) > 1) )
    #error "D_CFG_TEST_OUTPUT_STORE_ONLY must be -1, 0 or 1"
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_LEVEL) < -1) ||                           \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_LEVEL) > 9) )
    #error "D_CFG_TEST_OUTPUT_LEVEL must be -1 or on the 0-9 generic scale"
#endif


//==============================================================================
// 3.  RESOLVED
//==============================================================================

// D_INTERNAL_TEST_OUTPUT_PACK
//   macro: D_CFG_TEST_OUTPUT_PACK, normalized: enum dj_pack_mode's number,
// and DTestOutputPack's order too.
#define D_INTERNAL_TEST_OUTPUT_PACK D_CFG_NORM(D_CFG_TEST_OUTPUT_PACK)

// D_INTERNAL_TEST_OUTPUT_CODEC
//   macro: D_CFG_TEST_OUTPUT_CODEC, normalized: enum dj_codec_id's number,
// and DTestCompressor's order too.
#define D_INTERNAL_TEST_OUTPUT_CODEC D_CFG_NORM(D_CFG_TEST_OUTPUT_CODEC)

// D_INTERNAL_TEST_OUTPUT_FORMAT_ID
//   macro: D_CFG_TEST_OUTPUT_FORMAT, normalized: enum dj_format_id's number.
// cfg_test_options.h gives the C++ face its own order, as
// D_INTERNAL_TEST_OUTPUT_FORMAT.
#define D_INTERNAL_TEST_OUTPUT_FORMAT_ID D_CFG_NORM(D_CFG_TEST_OUTPUT_FORMAT)

// D_INTERNAL_TEST_OUTPUT_STORE_ONLY
//   macro: D_CFG_TEST_OUTPUT_STORE_ONLY, normalized; -1 means the archive
// options keep their own.
#define D_INTERNAL_TEST_OUTPUT_STORE_ONLY                                     \
    D_CFG_NORM(D_CFG_TEST_OUTPUT_STORE_ONLY)

// D_INTERNAL_TEST_OUTPUT_LEVEL
//   macro: D_CFG_TEST_OUTPUT_LEVEL, normalized; -1 means the archive options
// keep their own.
#define D_INTERNAL_TEST_OUTPUT_LEVEL D_CFG_NORM(D_CFG_TEST_OUTPUT_LEVEL)

#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_OUTPUT_H
