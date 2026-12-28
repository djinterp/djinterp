/*******************************************************************************
* djinterp [utility]                                          compress_options.h
*
* The compression kernel's options: one layout of every codec's knobs,
* compiled by both C and C++, with the knob table over it and the operations
* that need no codec (compress_common.h).
*   One struct dj_compress_options carries the generic effort and a block for
* each codec - deflate, bzip2, lzma, zstd, lz4, brotli and gzip. The C++
* face's DCompressOptions derives from it (cpp/util/compress/
* compress_options.hpp), so the two languages hand a backend the same bytes.
*
*   Every knob is an int32_t. A struct member whose type is an enum, or `bool`,
* has a size the standard leaves to the implementation, and C and C++ compilers
* are free to disagree about it for the same declaration. That is a byte-level
* determinacy break at the root of the layout, so no option member is an enum or
* a bool: every knob is an int32_t, and the enums below are named constant sets
* that populate them. Existing C++ call sites (`opt.zstd.strategy =
* zstd_strategy_btlazy2`, `opt.store_only = true`) continue to compile unchanged
* through the ordinary integral conversion.
*
*   Consequently struct dj_compress_options is exactly int32_t[51] with no
* padding, which is asserted below and is what lets the knob table be a dense
* offset table rather than fifty-one hand-written cases.
*
*   Pristine means unset, and the core resolves it. Every knob defaults to
* D_COMPRESS_KNOB_UNSET rather than to a number. A backend's own default differs
* between libraries and between versions of one library, so letting the backend
* choose would break parity for environmental reasons - the same defect already
* recorded against the BUILTIN backend. d_compress_options_resolve substitutes
* the core's pinned default for every UNSET knob, and both faces call it before
* dispatching, so C and C++ hand the backend byte-identical parameters.
*
*   What is not here. Resolving a set for a codec, validating it against a
* codec's ranges, mapping the generic effort onto a codec's scale and naming
* a knob's codec need the kernel's codec identity and status, so they are in
* compress_common.h, which includes this file.
*
* HOW TO USE
* ----------
*     struct dj_compress_options options = D_COMPRESS_OPTIONS_INIT;
*     options.level         = D_COMPRESS_LEVEL_BEST;
*     options.zstd.strategy = D_ZSTD_STRATEGY_BTULTRA2;
*   or set a knob by name, d_compress_knob_from_name then
* d_compress_options_knob_set; d_compress_options_diff says what two sets do
* not share.
*
* OPTIONS
* -------
*   struct dj_compress_options: the generic level and a block for each
* codec, dj_deflate_options to dj_gzip_options (section 2). A knob left
* UNSET resolves to the core's pinned default.
*
* CONFIGURATION
* -------------
*   D_CFG_COMPRESS_DEFAULT_LEVEL, the generic effort's default, which
* D_COMPRESS_LEVEL_DEFAULT names; the other compression knobs are in
* config/c/util/compress/cfg_compress.h.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/compress/compress_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOB CONSTANT SETS
    ------------------
    1.  Generic knob values
         1.  D_COMPRESS_KNOB_UNSET
         2.  D_COMPRESS_LEVEL_*
    2.  Per-codec knob enumerations
         1.  dj_deflate_strategy
         2.  dj_lzma_check
         3.  dj_lzma_mode
         4.  dj_lzma_mf
         5.  dj_zstd_strategy
         6.  dj_lz4_block_size
         7.  dj_lz4_block_mode
         8.  dj_brotli_mode
         9.  D_GZIP_OS_*
2.  OPTION LAYOUT
    -------------
    1.  Option blocks
         1.  dj_deflate_options
         2.  dj_bzip2_options
         3.  dj_lzma_options
         4.  dj_zstd_options
         5.  dj_lz4_options
         6.  dj_brotli_options
         7.  dj_gzip_options
         8.  dj_compress_options
         9.  D_COMPRESS_OPTIONS_INIT
    2.  Layout assertions
3.  THE KNOB TABLE
    --------------
    1.  Knob index
         1.  dj_compress_knob
         2.  D_COMPRESS_KNOB_COUNT
    2.  Knob access
4.  OPTION OPERATIONS
    -----------------
    1.  Option-set operations
*/

#ifndef DJINTERP_C_UTIL_COMPRESS_OPTIONS_H
#define DJINTERP_C_UTIL_COMPRESS_OPTIONS_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../djinterp.h"            // framework root
#include "../../../config/c/util/compress/cfg_compress.h"  // D_INTERNAL_COMPRESS_*
#include "./compress_options_codes.h"  // its enums' values
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, INT32_MIN


//   cfg_qualifiers.h lets a project take ownership of the D_EXTERN_C family by
// setting D_CFG_DEFINE_EXTERN_C to 0.  This header needs it - every
// declaration below must carry C linkage so one compiled object serves both
// languages - so say so in one sentence rather than failing as a cascade of
// syntax errors fifty lines further down.
#if !defined(D_EXTERN_C_BEGIN)
    #error "compress_options.h needs D_EXTERN_C_BEGIN; \
define it or set D_CFG_DEFINE_EXTERN_C to 1"
#endif

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  KNOB CONSTANT SETS
//==============================================================================
//   Named values for the knobs whose domain is an enumeration.  These are
// constant sets, not member types: see "Every knob is an int32_t" in the
// banner for why no option member is declared with one of these types.

// 1.1    Generic knob values
//------------------------------------------------------------------------------
// 1.1.1
// D_COMPRESS_KNOB_UNSET
//   constant: the pristine value of every knob.  Chosen as INT32_MIN because
// no codec parameter can legitimately take it, so it can never collide with a
// caller's intent - unlike 0 or -1, both of which are meaningful to several
// codecs.  d_compress_options_resolve replaces it with the pinned default.
#define D_COMPRESS_KNOB_UNSET       INT32_MIN

// 1.1.2
// D_COMPRESS_LEVEL_*
//   constant: the generic effort scale, normalised across codecs.  A codec
// whose native scale differs (brotli 0-11, zstd -7-22) is mapped onto it by
// d_compress_resolve_level rather than by each call site. The default is
// D_CFG_COMPRESS_DEFAULT_LEVEL's, resolved in cfg_compress.h (6 unless set).

// D_COMPRESS_LEVEL_NONE
//   constant: the scale's 0, the least effort.
#define D_COMPRESS_LEVEL_NONE       0

// D_COMPRESS_LEVEL_FASTEST
//   constant: 1, the fastest that still compresses.
#define D_COMPRESS_LEVEL_FASTEST    1

// D_COMPRESS_LEVEL_FAST
//   constant: 3, fast.
#define D_COMPRESS_LEVEL_FAST       3

// D_COMPRESS_LEVEL_DEFAULT
//   constant: the build's default, D_CFG_COMPRESS_DEFAULT_LEVEL (6 unless set).
#define D_COMPRESS_LEVEL_DEFAULT    D_INTERNAL_COMPRESS_DEFAULT_LEVEL

// D_COMPRESS_LEVEL_BEST
//   constant: 9, the scale's smallest output.
#define D_COMPRESS_LEVEL_BEST       9

// 1.2    Per-codec knob enumerations
//------------------------------------------------------------------------------
// 1.2.1
// dj_deflate_strategy
//   enum: DEFLATE strategy constants; values match zlib's Z_* so the mapping to
// a zlib-family backend is the identity. Values: compress_options_codes.h, 1.
enum dj_deflate_strategy
{
    D_DEFLATE_STRATEGY_DEFAULT      = D_DEFLATE_STRATEGY_DEFAULT_V,
    D_DEFLATE_STRATEGY_FILTERED     = D_DEFLATE_STRATEGY_FILTERED_V,
    D_DEFLATE_STRATEGY_HUFFMAN_ONLY = D_DEFLATE_STRATEGY_HUFFMAN_ONLY_V,
    D_DEFLATE_STRATEGY_RLE          = D_DEFLATE_STRATEGY_RLE_V,
    D_DEFLATE_STRATEGY_FIXED        = D_DEFLATE_STRATEGY_FIXED_V
};

// 1.2.2
// dj_lzma_check
//   enum: the integrity check an .xz container carries; values match liblzma's
// LZMA_CHECK_*. Values: compress_options_codes.h, 2.
enum dj_lzma_check
{
    D_LZMA_CHECK_NONE   = D_LZMA_CHECK_NONE_V,
    D_LZMA_CHECK_CRC32  = D_LZMA_CHECK_CRC32_V,
    D_LZMA_CHECK_CRC64  = D_LZMA_CHECK_CRC64_V,
    D_LZMA_CHECK_SHA256 = D_LZMA_CHECK_SHA256_V
};

// 1.2.3
// dj_lzma_mode
//   enum: LZMA match-finder mode; values match liblzma's LZMA_MODE_*. Values:
// compress_options_codes.h, 3.
enum dj_lzma_mode
{
    D_LZMA_MODE_FAST   = D_LZMA_MODE_FAST_V,
    D_LZMA_MODE_NORMAL = D_LZMA_MODE_NORMAL_V
};

// 1.2.4
// dj_lzma_mf
//   enum: LZMA match finder; values match liblzma's LZMA_MF_*. Values:
// compress_options_codes.h, 4.
enum dj_lzma_mf
{
    D_LZMA_MF_HC3 = D_LZMA_MF_HC3_V,
    D_LZMA_MF_HC4 = D_LZMA_MF_HC4_V,
    D_LZMA_MF_BT2 = D_LZMA_MF_BT2_V,
    D_LZMA_MF_BT3 = D_LZMA_MF_BT3_V,
    D_LZMA_MF_BT4 = D_LZMA_MF_BT4_V
};

// 1.2.5
// dj_zstd_strategy
//   enum: Zstandard strategy; values match ZSTD_strategy. Values:
// compress_options_codes.h, 5.
enum dj_zstd_strategy
{
    D_ZSTD_STRATEGY_FAST     = D_ZSTD_STRATEGY_FAST_V,
    D_ZSTD_STRATEGY_DFAST    = D_ZSTD_STRATEGY_DFAST_V,
    D_ZSTD_STRATEGY_GREEDY   = D_ZSTD_STRATEGY_GREEDY_V,
    D_ZSTD_STRATEGY_LAZY     = D_ZSTD_STRATEGY_LAZY_V,
    D_ZSTD_STRATEGY_LAZY2    = D_ZSTD_STRATEGY_LAZY2_V,
    D_ZSTD_STRATEGY_BTLAZY2  = D_ZSTD_STRATEGY_BTLAZY2_V,
    D_ZSTD_STRATEGY_BTOPT    = D_ZSTD_STRATEGY_BTOPT_V,
    D_ZSTD_STRATEGY_BTULTRA  = D_ZSTD_STRATEGY_BTULTRA_V,
    D_ZSTD_STRATEGY_BTULTRA2 = D_ZSTD_STRATEGY_BTULTRA2_V
};

// 1.2.6
// dj_lz4_block_size
//   enum: LZ4 frame block-size selector; values match LZ4F_blockSizeID_t.
// Values: compress_options_codes.h, 6.
enum dj_lz4_block_size
{
    D_LZ4_BLOCK_SIZE_DEFAULT = D_LZ4_BLOCK_SIZE_DEFAULT_V,
    D_LZ4_BLOCK_SIZE_64KB    = D_LZ4_BLOCK_SIZE_64KB_V,
    D_LZ4_BLOCK_SIZE_256KB   = D_LZ4_BLOCK_SIZE_256KB_V,
    D_LZ4_BLOCK_SIZE_1MB     = D_LZ4_BLOCK_SIZE_1MB_V,
    D_LZ4_BLOCK_SIZE_4MB     = D_LZ4_BLOCK_SIZE_4MB_V
};

// 1.2.7
// dj_lz4_block_mode
//   enum: whether LZ4 frame blocks may reference their predecessors; values
// match LZ4F_blockMode_t. Values: compress_options_codes.h, 7.
enum dj_lz4_block_mode
{
    D_LZ4_BLOCK_MODE_LINKED      = D_LZ4_BLOCK_MODE_LINKED_V,
    D_LZ4_BLOCK_MODE_INDEPENDENT = D_LZ4_BLOCK_MODE_INDEPENDENT_V
};

// 1.2.8
// dj_brotli_mode
//   enum: Brotli's input hint; values match BROTLI_MODE_*. Values:
// compress_options_codes.h, 8.
enum dj_brotli_mode
{
    D_BROTLI_MODE_GENERIC = D_BROTLI_MODE_GENERIC_V,
    D_BROTLI_MODE_TEXT    = D_BROTLI_MODE_TEXT_V,
    D_BROTLI_MODE_FONT    = D_BROTLI_MODE_FONT_V
};

// 1.2.9
// D_GZIP_OS_*
//   constant: values of the gzip OS byte (RFC 1952's OS), for the gzip.os
// knob and for dj_gzip_header's os.  Any byte 0 to 255 is written as given;
// RFC 1952 lists them (3 is Unix, 11 NTFS).  The two negatives choose rather
// than name a byte:
//     D_GZIP_OS_DEFAULT  in a header, the option set's gzip.os; in an option
//                        set, the build's D_CFG_COMPRESS_GZIP_OS.
//     D_GZIP_OS_ZLIB     the byte zlib writes on this platform when it writes
//                        a header of its own: 3 on Unix, other values on
//                        Windows and macOS that have changed between zlib
//                        versions.
//   The build's default is D_GZIP_OS_UNKNOWN, so the same input gives the same
// bytes on every machine.

// D_GZIP_OS_DEFAULT
//   constant: in a header, the option set's gzip.os; in an option set, the
// build's D_CFG_COMPRESS_GZIP_OS.
#define D_GZIP_OS_DEFAULT  (-1)

// D_GZIP_OS_ZLIB
//   constant: the byte zlib writes on this platform in a header of its own.
#define D_GZIP_OS_ZLIB     (-2)

// D_GZIP_OS_UNKNOWN
//   constant: 255, RFC 1952's unknown, the build's default.
#define D_GZIP_OS_UNKNOWN  255


//==============================================================================
// 2.  OPTION LAYOUT
//==============================================================================
//   Fifty-one knobs: one generic effort plus seven per-codec blocks of 3, 4,
// 11, 19, 7, 5 and 1.  Declaration order is normative - it is the knob-table
// order, the diff-report order, and the serialisation order, and the C++
// face's field list must match it member for member.

// 2.1    Option blocks
//------------------------------------------------------------------------------
// 2.1.1
// dj_deflate_options
//   struct: the DEFLATE tuning block (3 knobs).  `strategy` takes a
// dj_deflate_strategy value.
struct dj_deflate_options
{
    int32_t window_bits;
    int32_t mem_level;
    int32_t strategy;
};

// 2.1.2
// dj_bzip2_options
//   struct: the bzip2 tuning block (4 knobs).  `small_decompress` is a flag.
struct dj_bzip2_options
{
    int32_t block_size_100k;
    int32_t work_factor;
    int32_t verbosity;
    int32_t small_decompress;
};

// 2.1.3
// dj_lzma_options
//   struct: the lzma / xz tuning block (11 knobs).  `check` takes a
// dj_lzma_check value, `mode` a dj_lzma_mode, `mf` a dj_lzma_mf; `extreme` is a
// flag.
struct dj_lzma_options
{
    int32_t extreme;
    int32_t check;
    int32_t dict_size;
    int32_t lc;
    int32_t lp;
    int32_t pb;
    int32_t mode;
    int32_t nice_len;
    int32_t mf;
    int32_t depth;
    int32_t threads;
};

// 2.1.4
// dj_zstd_options
//   struct: the Zstandard tuning block (19 knobs).  `level` is zstd's own
// level and is distinct from the generic effort in dj_compress_options;
// `strategy` takes a dj_zstd_strategy value; the three *_flag members and
// `long_distance_matching` are flags.
struct dj_zstd_options
{
    int32_t level;
    int32_t window_log;
    int32_t hash_log;
    int32_t chain_log;
    int32_t search_log;
    int32_t min_match;
    int32_t target_length;
    int32_t strategy;
    int32_t long_distance_matching;
    int32_t ldm_hash_log;
    int32_t ldm_min_match;
    int32_t ldm_bucket_size_log;
    int32_t ldm_hash_rate_log;
    int32_t content_size_flag;
    int32_t checksum_flag;
    int32_t dict_id_flag;
    int32_t workers;
    int32_t job_size;
    int32_t overlap_log;
};

// 2.1.5
// dj_lz4_options
//   struct: the LZ4 frame tuning block (7 knobs).  `block_size` takes a
// dj_lz4_block_size value and `block_mode` a dj_lz4_block_mode; the remaining
// four are flags.
struct dj_lz4_options
{
    int32_t level;
    int32_t block_size;
    int32_t block_mode;
    int32_t content_checksum;
    int32_t block_checksum;
    int32_t store_content_size;
    int32_t favor_dec_speed;
};

// 2.1.6
// dj_brotli_options
//   struct: the Brotli tuning block (5 knobs).  `mode` takes a dj_brotli_mode
// value; `large_window` is a flag.
struct dj_brotli_options
{
    int32_t quality;
    int32_t window_bits;
    int32_t block_bits;
    int32_t mode;
    int32_t large_window;
};

// 2.1.7
// dj_gzip_options
//   struct: the gzip framing block (1 knob), read only by the GZIP codec.
// `os` is the header's OS byte: 0 to 255, or a D_GZIP_OS_* choice.  It comes
// last so that every knob before it kept its index when it was added.
struct dj_gzip_options
{
    int32_t os;
};

// 2.1.8
// dj_compress_options
//   struct: the whole codec-tuning surface - the generic effort plus every
// per-codec block.  Plain data, no allocation, trivially copyable, and
// byte-identical under C and C++.  A pristine set has every knob at
// D_COMPRESS_KNOB_UNSET; see D_COMPRESS_OPTIONS_INIT.
struct dj_compress_options
{
    int32_t                     level;
    struct dj_deflate_options   deflate;
    struct dj_bzip2_options     bzip2;
    struct dj_lzma_options      lzma;
    struct dj_zstd_options      zstd;
    struct dj_lz4_options       lz4;
    struct dj_brotli_options    brotli;
    struct dj_gzip_options      gzip;
};

// 2.1.9
// D_COMPRESS_OPTIONS_INIT
//   macro: the pristine initialiser - every knob UNSET.  Written as a nested
// brace initialiser so a caller may declare a const option set at file scope
// with no runtime step:
//     static const struct dj_compress_options k_opt = D_COMPRESS_OPTIONS_INIT;
#define D_COMPRESS_OPTIONS_INIT                                                \
{                                                                              \
    D_COMPRESS_KNOB_UNSET,                                                     \
    { D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET },   \
    { D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET },                                                 \
    { D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET },                          \
    { D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET },                                                 \
    { D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET },                                                 \
    { D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,     \
      D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET },                          \
    { D_COMPRESS_KNOB_UNSET }                                                  \
}

// 2.2    Layout assertions
//------------------------------------------------------------------------------
//   The Layout law: one declaration, size and offset asserted in both
// dialects.  Because every knob is an int32_t, these are exact and portable -
// they hold on every data model rather than only on LP64, so there is no tier
// on which they have to be relaxed.
//
//   The density assertion on dj_compress_options is load-bearing beyond drift
// detection: it is the proof that the knob table in section 3 can be a dense
// offset table.  If a member of another type is ever added, the assertion
// fires here rather than the table silently going stale.

D_STATIC_ASSERT(sizeof(struct dj_deflate_options) == (3 * sizeof(int32_t)),
                "dj_deflate_options: layout drift");

D_STATIC_ASSERT(sizeof(struct dj_bzip2_options) == (4 * sizeof(int32_t)),
                "dj_bzip2_options: layout drift");

D_STATIC_ASSERT(sizeof(struct dj_lzma_options) == (11 * sizeof(int32_t)),
                "dj_lzma_options: layout drift");

D_STATIC_ASSERT(sizeof(struct dj_zstd_options) == (19 * sizeof(int32_t)),
                "dj_zstd_options: layout drift");

D_STATIC_ASSERT(sizeof(struct dj_lz4_options) == (7 * sizeof(int32_t)),
                "dj_lz4_options: layout drift");

D_STATIC_ASSERT(sizeof(struct dj_brotli_options) == (5 * sizeof(int32_t)),
                "dj_brotli_options: layout drift");

D_STATIC_ASSERT(sizeof(struct dj_gzip_options) == (1 * sizeof(int32_t)),
                "dj_gzip_options: layout drift");

D_STATIC_ASSERT(sizeof(struct dj_compress_options) == (51 * sizeof(int32_t)),
                "dj_compress_options: not densely packed; knob table is stale");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         level) == 0,
                "dj_compress_options: field drift at level");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         deflate) ==
                (1 * sizeof(int32_t)),
                "dj_compress_options: field drift at deflate");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         bzip2) ==
                (4 * sizeof(int32_t)),
                "dj_compress_options: field drift at bzip2");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         lzma) ==
                (8 * sizeof(int32_t)),
                "dj_compress_options: field drift at lzma");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         zstd) ==
                (19 * sizeof(int32_t)),
                "dj_compress_options: field drift at zstd");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         lz4) ==
                (38 * sizeof(int32_t)),
                "dj_compress_options: field drift at lz4");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         brotli) ==
                (45 * sizeof(int32_t)),
                "dj_compress_options: field drift at brotli");

D_STATIC_ASSERT(offsetof(struct dj_compress_options,
                         gzip) ==
                (50 * sizeof(int32_t)),
                "dj_compress_options: field drift at gzip");


//==============================================================================
// 3.  THE KNOB TABLE
//==============================================================================
//   A dense index over the flat option set.  It exists so that comparison,
// "is this pristine?", diff reporting, serialisation and CLI binding are each
// One loop over fifty-one entries instead of fifty-one hand-written cases -
// the field-by-field walk test_compress_options.hpp records as re-derived by
// hand at every boundary.  A diff is a fold over this table.
//
//   Enumerator order must match declaration order in section 2.1; the layout
// assertions above are what guarantee the correspondence is dense.
//
//   Access goes through d_compress_options_knob_get / _set, which resolve an
// index to a byte offset and memcpy.  That is deliberate: it is well defined in
// both languages, whereas casting the struct to int32_t* and indexing relies on
// an aliasing guarantee C++ does not give.
//
//   Because the struct is asserted to be exactly fifty-one int32_t with no
// padding,
// the offset table is the identity - knob k lives at byte offset
// k * sizeof(int32_t), verified: D_COMPRESS_KNOB_ZSTD_WINDOW_LOG is 20 and
// offsetof(struct dj_compress_options, zstd.window_log) is 80.  So
// d_compress_knob_offset needs no stored table and cannot fall out of step with
// the struct; the density assertion in 2.2 is what makes that safe to
// rely on, and if a member of another type is ever added the assertion fires
// before the arithmetic goes wrong.

// 3.1    Knob index
//------------------------------------------------------------------------------
// 3.1.1
// dj_compress_knob
//   enum: a dense index over every knob of a dj_compress_options, in
// declaration order.
enum dj_compress_knob
{
    D_COMPRESS_KNOB_LEVEL                       = 0,

    D_COMPRESS_KNOB_DEFLATE_WINDOW_BITS         = 1,
    D_COMPRESS_KNOB_DEFLATE_MEM_LEVEL           = 2,
    D_COMPRESS_KNOB_DEFLATE_STRATEGY            = 3,

    D_COMPRESS_KNOB_BZIP2_BLOCK_SIZE_100K       = 4,
    D_COMPRESS_KNOB_BZIP2_WORK_FACTOR           = 5,
    D_COMPRESS_KNOB_BZIP2_VERBOSITY             = 6,
    D_COMPRESS_KNOB_BZIP2_SMALL_DECOMPRESS      = 7,

    D_COMPRESS_KNOB_LZMA_EXTREME                = 8,
    D_COMPRESS_KNOB_LZMA_CHECK                  = 9,
    D_COMPRESS_KNOB_LZMA_DICT_SIZE              = 10,
    D_COMPRESS_KNOB_LZMA_LC                     = 11,
    D_COMPRESS_KNOB_LZMA_LP                     = 12,
    D_COMPRESS_KNOB_LZMA_PB                     = 13,
    D_COMPRESS_KNOB_LZMA_MODE                   = 14,
    D_COMPRESS_KNOB_LZMA_NICE_LEN               = 15,
    D_COMPRESS_KNOB_LZMA_MF                     = 16,
    D_COMPRESS_KNOB_LZMA_DEPTH                  = 17,
    D_COMPRESS_KNOB_LZMA_THREADS                = 18,

    D_COMPRESS_KNOB_ZSTD_LEVEL                  = 19,
    D_COMPRESS_KNOB_ZSTD_WINDOW_LOG             = 20,
    D_COMPRESS_KNOB_ZSTD_HASH_LOG               = 21,
    D_COMPRESS_KNOB_ZSTD_CHAIN_LOG              = 22,
    D_COMPRESS_KNOB_ZSTD_SEARCH_LOG             = 23,
    D_COMPRESS_KNOB_ZSTD_MIN_MATCH              = 24,
    D_COMPRESS_KNOB_ZSTD_TARGET_LENGTH          = 25,
    D_COMPRESS_KNOB_ZSTD_STRATEGY               = 26,
    D_COMPRESS_KNOB_ZSTD_LONG_DISTANCE_MATCHING = 27,
    D_COMPRESS_KNOB_ZSTD_LDM_HASH_LOG           = 28,
    D_COMPRESS_KNOB_ZSTD_LDM_MIN_MATCH          = 29,
    D_COMPRESS_KNOB_ZSTD_LDM_BUCKET_SIZE_LOG    = 30,
    D_COMPRESS_KNOB_ZSTD_LDM_HASH_RATE_LOG      = 31,
    D_COMPRESS_KNOB_ZSTD_CONTENT_SIZE_FLAG      = 32,
    D_COMPRESS_KNOB_ZSTD_CHECKSUM_FLAG          = 33,
    D_COMPRESS_KNOB_ZSTD_DICT_ID_FLAG           = 34,
    D_COMPRESS_KNOB_ZSTD_WORKERS                = 35,
    D_COMPRESS_KNOB_ZSTD_JOB_SIZE               = 36,
    D_COMPRESS_KNOB_ZSTD_OVERLAP_LOG            = 37,

    D_COMPRESS_KNOB_LZ4_LEVEL                   = 38,
    D_COMPRESS_KNOB_LZ4_BLOCK_SIZE              = 39,
    D_COMPRESS_KNOB_LZ4_BLOCK_MODE              = 40,
    D_COMPRESS_KNOB_LZ4_CONTENT_CHECKSUM        = 41,
    D_COMPRESS_KNOB_LZ4_BLOCK_CHECKSUM          = 42,
    D_COMPRESS_KNOB_LZ4_STORE_CONTENT_SIZE      = 43,
    D_COMPRESS_KNOB_LZ4_FAVOR_DEC_SPEED         = 44,

    D_COMPRESS_KNOB_BROTLI_QUALITY              = 45,
    D_COMPRESS_KNOB_BROTLI_WINDOW_BITS          = 46,
    D_COMPRESS_KNOB_BROTLI_BLOCK_BITS           = 47,
    D_COMPRESS_KNOB_BROTLI_MODE                 = 48,
    D_COMPRESS_KNOB_BROTLI_LARGE_WINDOW         = 49,

    D_COMPRESS_KNOB_GZIP_OS                     = 50
};

// 3.1.2
// D_COMPRESS_KNOB_COUNT
//   constant: the number of knobs in a dj_compress_options.  Asserted against
// the struct's size in 2.2.
#define D_COMPRESS_KNOB_COUNT   51

D_STATIC_ASSERT((D_COMPRESS_KNOB_GZIP_OS + 1) ==
                D_COMPRESS_KNOB_COUNT,
                "dj_compress_knob: index set is not dense");

// 3.2    Knob access
//------------------------------------------------------------------------------
/**
 * @brief The knob's qualified name.
 *
 * @param[in] _knob  the knob to name.
 * @return a static, NUL-terminated name, or "unknown" for an out-of-range
 *         index.
 */
const char*
d_compress_knob_name(
    enum dj_compress_knob _knob
);

/**
 * @brief The knob's byte offset within a dj_compress_options.
 *
 * @param[in] _knob  the knob to locate.
 * @return the byte offset, or 0 for an out-of-range index.
 */
size_t
d_compress_knob_offset(
    enum dj_compress_knob _knob
);

/**
 * @brief Resolve a qualified knob name ("zstd.window_log") to its index. The
 *        reverse of d_compress_knob_name over the same table, which is what a
 *        config file, a CLI, and the interpreter's `djinterp` addressing all
 *        need.
 *
 * @param[in]  _name      the qualified name; may be null, which never matches.
 * @param[out] _out_knob  receives the index on success; untouched on failure.
 * @return 1 when the name resolved, 0 otherwise.
 */
int
d_compress_knob_from_name(
    const char*            _name,
    enum dj_compress_knob* _out_knob
);

/**
 * @brief Read one knob by index.
 *
 * @param[in] _options  the set to read; may be null, which reads as UNSET.
 * @param[in] _knob     the knob to read.
 * @return the knob's value, or D_COMPRESS_KNOB_UNSET for a null set or an
 *         out-of-range index.
 */
int32_t
d_compress_options_knob_get(
    const struct dj_compress_options* _options,
    enum dj_compress_knob             _knob
);

/**
 * @brief Write one knob by index.
 *
 * @param[in,out] _options  the set to modify; may be null, which does nothing.
 * @param[in]     _knob     the knob to write.
 * @param[in]     _value    the value to store; D_COMPRESS_KNOB_UNSET restores
 *                          it to pristine.
 * @return 1 when the write happened, 0 for a null set or an out-of-range index.
 */
int
d_compress_options_knob_set(
    struct dj_compress_options* _options,
    enum dj_compress_knob       _knob,
    int32_t                     _value
);


//==============================================================================
// 4.  OPTION OPERATIONS
//==============================================================================
//   d_compress_options_init and D_COMPRESS_OPTIONS_INIT produce the same
// bytes; the macro is for static storage, the function for a set already in
// hand.
//
//   d_compress_options_diff walks the knob table and writes the index of each
// differing knob into _out_knobs, returning the count.  Pass _out_knobs ==
// NULL to count only.  Rendering those indices as text ("zstd.window_log") is
// d_compress_knob_name's job, and formatting the list is the caller's - the
// core reports the difference, it does not choose a presentation.

// 4.1    Option-set operations
//------------------------------------------------------------------------------
/**
 * @brief Set every knob to UNSET. Produces the same bytes as
 *        D_COMPRESS_OPTIONS_INIT; the macro is for static storage, this is for
 *        a set already in hand.
 *
 * @param[out] _options  the set to reset; may be null, which does nothing.
 */
void
d_compress_options_init(
    struct dj_compress_options* _options
);

/**
 * @brief Whether two sets are knob-for-knob identical.
 *
 * @param[in] _a  the first set; may be null.
 * @param[in] _b  the second set; may be null.
 * @return 1 when both are null or every knob matches, 0 otherwise. A null set
 *         never equals a non-null one, even a pristine one - absence and
 *         pristine are different answers.
 */
int
d_compress_options_equal(
    const struct dj_compress_options* _a,
    const struct dj_compress_options* _b
);

/**
 * @brief Whether nothing anywhere in the set has been touched.
 *
 * @param[in] _options  the set to inspect; may be null, which is not pristine.
 * @return 1 when every knob is still UNSET, 0 otherwise.
 */
int
d_compress_options_are_default(
    const struct dj_compress_options* _options
);

/**
 * @brief The knobs that differ between two sets.
 *
 * @param[in]  _a             the first set.
 * @param[in]  _b             the second set.
 * @param[out] _out_knobs     receives the differing indices; may be null to
 *                            count only.
 * @param[in]  _out_capacity  how many indices _out_knobs holds.
 * @return the total number of differing knobs, which may exceed _out_capacity.
 */
size_t
d_compress_options_diff(
    const struct dj_compress_options* _a,
    const struct dj_compress_options* _b,
    enum dj_compress_knob*            _out_knobs,
    size_t                            _out_capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COMPRESS_OPTIONS_H
