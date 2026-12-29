/*******************************************************************************
* djinterp [utility]                                        compress_options.hpp
*
* Codec tuning knobs for the C++ facade - re-based onto the shared kernel.
*
*   What changed, and why it had to. This header used to define the knob set
* itself, in parallel with the C fork's own copy. Two definitions of one formal
* object make parity a coincidence: nothing stops one side gaining a knob,
* reordering a block, or choosing a different default. The struct now derives
* from dj_compress_options, so there is exactly one definition and the C++ type
* is notation over it.
*
*   The derivation costs nothing, and that is asserted below. DCompressOptions
* adds no data member - only a constructor and comparison operators, neither of
* which occupies storage. sizeof(DCompressOptions) ==
* sizeof(dj_compress_options) is checked at compile time rather than assumed,
* because "the wrapper is free" is exactly the kind of claim that quietly stops
* being true.
*
*   This works only because every knob in the core is an int32_t. Had the core
* declared its enum-valued members with enum types, or its flags with bool,
* their sizes would be implementation-defined and C and C++ would be free to
* disagree about the layout of one declaration - so the derivation would have
* been a gamble rather than a guarantee.
*
*   Every existing call site still compiles. `opt.level = 9`,
* `opt.zstd.workers = 4`, `opt.deflate.strategy =
* deflate_strategy_rle` and `a.deflate.window_bits == b.deflate.window_bits` all
* work unchanged: the member names and nesting are identical, and assigning an
* enumerator to an int32_t is an ordinary integral conversion.
*
*   One behavioural change, deliberate. A default-constructed set is pristine
* (every knob D_COMPRESS_KNOB_UNSET), not zero. It has to be: 0 is a meaningful
* value for most of these knobs - level 0 means "no compression" - so a
* zero-filled set is a fully-specified request masquerading as an untouched one.
* The core resolves unset knobs to its own pinned defaults at dispatch, which is
* what keeps C and C++ sending a backend identical parameters.
*
*   Portability. Target floor is C++98. The effective floor today is C++11, and
* not because of anything in this header - djinterp.hpp gates below it outright
* ("djinterp requires C++11 or later"), so no header that includes it can
* compile at C++98 regardless of what it uses. Nothing here needs C++11 in its
* own right, so this returns to the target floor the day the gate moves.
* Verified building at C++11, C++17 and C++20.
*
*   The C++98-era style constraints are kept for now - D_STATIC_ASSERT with its
* fallback, no constexpr, no nullptr - so that returning to the target floor
* stays a gate change rather than a rewrite.
*
* HOW TO USE
* ----------
*   Default-construct a set, change what matters, and pass it to a call:
*
*     DCompressOptions opt;
*     byte_blob        packed;
*
*     opt.level        = 9;
*     opt.zstd.workers = 4;
*     status s         = try_compress<codecs::zstd>(data, packed, opt);
*
* OPTIONS
* -------
*   Every knob of DCompressOptions, at run time; a knob left unset resolves to
* the kernel's default.
*
* CONFIGURATION
* -------------
*   The compression kernel's D_CFG_COMPRESS_* knobs
* (config/c/util/compress/cfg_compress.h) reach it through compress_common.h:
* which codecs are compiled in, determinism, sizes and defaults, and the range
* checks.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/compress/compress_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOB CONSTANT SETS
    ------------------
2.  THE OPTION SET
    --------------
3.  COMPARISON
    ----------
4.  PER-CODEC BLOCK COMPARISON
    --------------------------
5.  DIFF DESCRIPTION
    ----------------
6.  OPTION BUILDERS
    ---------------
*/

#ifndef DJINTERP_UTIL_COMPRESS_OPTIONS_HPP
#define DJINTERP_UTIL_COMPRESS_OPTIONS_HPP 1

// std
#include <cstddef>  // size_t
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "../../../c/util/compress/compress_common.h"  // the one definition of the knob set


NS_DJINTERP


//==============================================================================
// 1.  KNOB CONSTANT SETS
//==============================================================================
//   The enums keep their C++ spellings and are typedefs of the core's, not
// second declarations.  Named constants rather than enumerators of a fresh
// enum: one enum, two vocabularies.

// DDeflateStrategy
//   type: the kernel's dj_deflate_strategy, with its constants below.
typedef enum dj_deflate_strategy DDeflateStrategy;
D_CONSTEXPR_INLINE_VAR DDeflateStrategy deflate_strategy_default      =
    D_DEFLATE_STRATEGY_DEFAULT;
D_CONSTEXPR_INLINE_VAR DDeflateStrategy deflate_strategy_filtered     =
    D_DEFLATE_STRATEGY_FILTERED;
D_CONSTEXPR_INLINE_VAR DDeflateStrategy deflate_strategy_huffman_only =
    D_DEFLATE_STRATEGY_HUFFMAN_ONLY;
D_CONSTEXPR_INLINE_VAR DDeflateStrategy deflate_strategy_rle          =
    D_DEFLATE_STRATEGY_RLE;
D_CONSTEXPR_INLINE_VAR DDeflateStrategy deflate_strategy_fixed        =
    D_DEFLATE_STRATEGY_FIXED;

// DLzmaCheck
//   type: the kernel's dj_lzma_check, with its constants below.
typedef enum dj_lzma_check DLzmaCheck;
D_CONSTEXPR_INLINE_VAR DLzmaCheck lzma_check_none   = D_LZMA_CHECK_NONE;
D_CONSTEXPR_INLINE_VAR DLzmaCheck lzma_check_crc32  = D_LZMA_CHECK_CRC32;
D_CONSTEXPR_INLINE_VAR DLzmaCheck lzma_check_crc64  = D_LZMA_CHECK_CRC64;
D_CONSTEXPR_INLINE_VAR DLzmaCheck lzma_check_sha256 = D_LZMA_CHECK_SHA256;

// DLzmaMode
//   type: the kernel's dj_lzma_mode, with its constants below.
typedef enum dj_lzma_mode DLzmaMode;
D_CONSTEXPR_INLINE_VAR DLzmaMode lzma_mode_fast   = D_LZMA_MODE_FAST;
D_CONSTEXPR_INLINE_VAR DLzmaMode lzma_mode_normal = D_LZMA_MODE_NORMAL;

// DLzmaMf
//   type: the kernel's dj_lzma_mf, with its constants below.
typedef enum dj_lzma_mf DLzmaMf;
D_CONSTEXPR_INLINE_VAR DLzmaMf lzma_mf_hc3 = D_LZMA_MF_HC3;
D_CONSTEXPR_INLINE_VAR DLzmaMf lzma_mf_hc4 = D_LZMA_MF_HC4;
D_CONSTEXPR_INLINE_VAR DLzmaMf lzma_mf_bt2 = D_LZMA_MF_BT2;
D_CONSTEXPR_INLINE_VAR DLzmaMf lzma_mf_bt3 = D_LZMA_MF_BT3;
D_CONSTEXPR_INLINE_VAR DLzmaMf lzma_mf_bt4 = D_LZMA_MF_BT4;

// DZstdStrategy
//   type: the kernel's dj_zstd_strategy, with its constants below.
typedef enum dj_zstd_strategy DZstdStrategy;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_fast     =
    D_ZSTD_STRATEGY_FAST;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_dfast    =
    D_ZSTD_STRATEGY_DFAST;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_greedy   =
    D_ZSTD_STRATEGY_GREEDY;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_lazy     =
    D_ZSTD_STRATEGY_LAZY;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_lazy2    =
    D_ZSTD_STRATEGY_LAZY2;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_btlazy2  =
    D_ZSTD_STRATEGY_BTLAZY2;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_btopt    =
    D_ZSTD_STRATEGY_BTOPT;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_btultra  =
    D_ZSTD_STRATEGY_BTULTRA;
D_CONSTEXPR_INLINE_VAR DZstdStrategy zstd_strategy_btultra2 =
    D_ZSTD_STRATEGY_BTULTRA2;

// DLz4BlockSize
//   type: the kernel's dj_lz4_block_size, with its constants below.
typedef enum dj_lz4_block_size DLz4BlockSize;
D_CONSTEXPR_INLINE_VAR DLz4BlockSize lz4_block_size_default =
    D_LZ4_BLOCK_SIZE_DEFAULT;
D_CONSTEXPR_INLINE_VAR DLz4BlockSize lz4_block_size_64kb    =
    D_LZ4_BLOCK_SIZE_64KB;
D_CONSTEXPR_INLINE_VAR DLz4BlockSize lz4_block_size_256kb   =
    D_LZ4_BLOCK_SIZE_256KB;
D_CONSTEXPR_INLINE_VAR DLz4BlockSize lz4_block_size_1mb     =
    D_LZ4_BLOCK_SIZE_1MB;
D_CONSTEXPR_INLINE_VAR DLz4BlockSize lz4_block_size_4mb     =
    D_LZ4_BLOCK_SIZE_4MB;

// DLz4BlockMode
//   type: the kernel's dj_lz4_block_mode, with its constants below.
typedef enum dj_lz4_block_mode DLz4BlockMode;
D_CONSTEXPR_INLINE_VAR DLz4BlockMode lz4_block_mode_linked      =
    D_LZ4_BLOCK_MODE_LINKED;
D_CONSTEXPR_INLINE_VAR DLz4BlockMode lz4_block_mode_independent =
    D_LZ4_BLOCK_MODE_INDEPENDENT;

// gzip_os_*
//   constant: the OS byte's choices beside a byte 0 to 255 (D_GZIP_OS_* in
// compress_common.h): defer to the next level (a header to the option set,
// the option set to the build), zlib's own byte, and "unknown", which the
// build gives unless it was changed.
D_CONSTEXPR_INLINE_VAR int32_t gzip_os_default = D_GZIP_OS_DEFAULT;
D_CONSTEXPR_INLINE_VAR int32_t gzip_os_zlib    = D_GZIP_OS_ZLIB;
D_CONSTEXPR_INLINE_VAR int32_t gzip_os_unknown = D_GZIP_OS_UNKNOWN;

// DBrotliMode
//   type: the kernel's dj_brotli_mode, with its constants below.
typedef enum dj_brotli_mode DBrotliMode;
D_CONSTEXPR_INLINE_VAR DBrotliMode brotli_mode_generic = D_BROTLI_MODE_GENERIC;
D_CONSTEXPR_INLINE_VAR DBrotliMode brotli_mode_text    = D_BROTLI_MODE_TEXT;
D_CONSTEXPR_INLINE_VAR DBrotliMode brotli_mode_font    = D_BROTLI_MODE_FONT;


//==============================================================================
// 2.  THE OPTION SET
//==============================================================================

// DDeflateOptions / DBzip2Options / ...
//   type: the per-codec knob blocks, aliased from the core.  Aliases and not
// re-declarations, so a knob cannot be added to one language and not the other.
typedef struct dj_deflate_options DDeflateOptions;
typedef struct dj_bzip2_options   DBzip2Options;
typedef struct dj_lzma_options    DLzmaOptions;
typedef struct dj_zstd_options    DZstdOptions;
typedef struct dj_lz4_options     DLz4Options;
typedef struct dj_brotli_options  DBrotliOptions;
typedef struct dj_gzip_options    DGzipOptions;

// DCompressOptions
//   struct: the whole codec-tuning surface.  Derives from the core struct and
// adds no data member, so it IS the core struct with C++ notation attached.
// A default-constructed set is pristine - see the header banner.
struct DCompressOptions : dj_compress_options
{
    /**
     * @brief Constructs a pristine option set, as d_compress_options_init makes
     *        one.
     */
    DCompressOptions()
    {
        d_compress_options_init(this);
    }

    /**
     * @brief Tells whether nothing anywhere has been touched.
     *
     * @return true if the set is pristine.
     */
    bool is_default() const
    {
        return (d_compress_options_are_default(this) != 0);
    }
};

//   The Cost law, checked rather than trusted.  If a data member is ever added
// here this fires immediately, at the point of the mistake, rather than
// surfacing later as a layout mismatch across the language boundary.
D_STATIC_ASSERT(sizeof(DCompressOptions) == sizeof(struct dj_compress_options),
                "DCompressOptions must cost nothing over dj_compress_options");


//==============================================================================
// 3.  COMPARISON
//==============================================================================
//   Both operators forward to the core's knob-table walk, so "equal" means the
// same thing in both languages by construction rather than by review.

/**
 * @brief Compares two option sets knob by knob, through the kernel.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return true if every knob holds the same value.
 */
inline
bool
operator==(
    const DCompressOptions& _a,
    const DCompressOptions& _b
)
{
    return (d_compress_options_equal(&_a,
                                     &_b) != 0);
}

/**
 * @brief Compares two option sets for inequality.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return true if any knob differs.
 */
inline
bool
operator!=(
    const DCompressOptions& _a,
    const DCompressOptions& _b
)
{
    return (d_compress_options_equal(&_a,
                                     &_b) == 0);
}


//==============================================================================
// 4.  PER-CODEC BLOCK COMPARISON
//==============================================================================
//   One comparator per codec block, for a caller that wants to prove a single
// block moved (or did not) rather than asking about the whole set.
//
//   Each is defined by embedding the two blocks in otherwise-pristine option
// sets and asking the kernel.  That costs two stack structs and buys the
// property that matters: there is still exactly ONE knob walk in the codebase,
// so a knob added to dj_compress_options is covered here the day it lands,
// without an edit.  A hand-written field chain would silently stop covering it.

/**
 * @brief Tells whether two DEFLATE blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
deflate_options_equal(
    const DDeflateOptions& _a,
    const DDeflateOptions& _b
)
{
    DCompressOptions ca;
    DCompressOptions cb;

    ca.deflate = _a;
    cb.deflate = _b;

    return (d_compress_options_equal(&ca,
                                     &cb) != 0);
}

/**
 * @brief Tells whether two bzip2 blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
bzip2_options_equal(
    const DBzip2Options& _a,
    const DBzip2Options& _b
)
{
    DCompressOptions ca;
    DCompressOptions cb;

    ca.bzip2 = _a;
    cb.bzip2 = _b;

    return (d_compress_options_equal(&ca,
                                     &cb) != 0);
}

/**
 * @brief Tells whether two LZMA blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
lzma_options_equal(
    const DLzmaOptions& _a,
    const DLzmaOptions& _b
)
{
    DCompressOptions ca;
    DCompressOptions cb;

    ca.lzma = _a;
    cb.lzma = _b;

    return (d_compress_options_equal(&ca,
                                     &cb) != 0);
}

/**
 * @brief Tells whether two zstd blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
zstd_options_equal(
    const DZstdOptions& _a,
    const DZstdOptions& _b
)
{
    DCompressOptions ca;
    DCompressOptions cb;

    ca.zstd = _a;
    cb.zstd = _b;

    return (d_compress_options_equal(&ca,
                                     &cb) != 0);
}

/**
 * @brief Tells whether two LZ4 blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
lz4_options_equal(
    const DLz4Options& _a,
    const DLz4Options& _b
)
{
    DCompressOptions ca;
    DCompressOptions cb;

    ca.lz4 = _a;
    cb.lz4 = _b;

    return (d_compress_options_equal(&ca,
                                     &cb) != 0);
}

/**
 * @brief Tells whether two Brotli blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
brotli_options_equal(
    const DBrotliOptions& _a,
    const DBrotliOptions& _b
)
{
    DCompressOptions ca;
    DCompressOptions cb;

    ca.brotli = _a;
    cb.brotli = _b;

    return (d_compress_options_equal(&ca,
                                     &cb) != 0);
}

/**
 * @brief Tells whether two gzip blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
gzip_options_equal(
    const DGzipOptions& _a,
    const DGzipOptions& _b
)
{
    DCompressOptions ca;
    DCompressOptions cb;

    ca.gzip = _a;
    cb.gzip = _b;

    return (d_compress_options_equal(&ca,
                                     &cb) != 0);
}

/**
 * @brief Compares two option sets: operator== by name, kept so a chain of block
 *        comparisons reads the same way for the whole set.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return true if every knob holds the same value.
 */
inline
bool
compress_options_equal(
    const DCompressOptions& _a,
    const DCompressOptions& _b
)
{
    return (d_compress_options_equal(&_a,
                                     &_b) != 0);
}

/**
 * @brief Makes a pristine option set; named, so "compare against pristine"
 *        reads as one expression.
 *
 * @return the set.
 */
inline
DCompressOptions
default_compress_options()
{
    return DCompressOptions();
}

/**
 * @brief Tells whether nothing anywhere has been touched.
 *
 * @param[in] _opt  the option set.
 * @return true if it is pristine.
 */
inline
bool
compress_options_are_default(
    const DCompressOptions& _opt
)
{
    return (d_compress_options_are_default(&_opt) != 0);
}


//==============================================================================
// 5.  DIFF DESCRIPTION
//==============================================================================
//   The kernel answers WHICH knobs moved, as a dense index list; naming them
// is d_compress_knob_name's job and formatting the list is the caller's.  This
// is that caller, for the one presentation everyone wanted: a comma-separated
// field list.  Naming is FIELD-level here ("zstd.window_log"), which is the
// granularity a caller tuning a codec is asking about.

/**
 * @brief Lists every knob that differs between two option sets, each named with
 *        its block.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return the knobs, comma-separated; empty if the sets are identical.
 */
inline
std::string
describe_compress_option_diff(
    const DCompressOptions& _a,
    const DCompressOptions& _b
)
{
    std::string           out;

    // filled before it is read
    enum dj_compress_knob moved[D_COMPRESS_KNOB_COUNT];
    size_t n = d_compress_options_diff(&_a,
                                       &_b,
                                       moved,
                                       (size_t)D_COMPRESS_KNOB_COUNT);

    for (size_t i = 0; i < n; ++i)
    {
        if (!out.empty())
        {
            out += ", ";
        }

        out += d_compress_knob_name(moved[i]);
    }

    return out;
}

/**
 * @brief Lists every knob an option set has changed from pristine.
 *
 * @param[in] _opt  the option set.
 * @return the knobs, comma-separated; empty if it is pristine.
 */
inline
std::string
describe_compress_diff_from_default(
    const DCompressOptions& _opt
)
{
    const DCompressOptions fresh;

    return describe_compress_option_diff(_opt,
                                         fresh);
}


//==============================================================================
// 6.  OPTION BUILDERS
//==============================================================================
//   Small presets.  Each starts from a pristine set and moves exactly one
// thing, so a caller can assert both the intended change and that nothing else
// drifted.

/**
 * @brief Makes a pristine option set with the generic effort set.
 *
 * @param[in] _level  the effort.
 * @return the set.
 */
inline
DCompressOptions
compress_level_options(
    int _level
)
{
    DCompressOptions opt;

    opt.level = _level;

    return opt;
}

/**
 * @brief Makes a pristine option set with the DEFLATE block tuned: window_bits
 *        and mem_level are the two knobs a DEFLATE caller most often varies
 *        together.
 *
 * @param[in] _window_bits  the window, in bits.
 * @param[in] _mem_level    the memory level.
 * @param[in] _strategy     the strategy.
 * @return the set.
 */
inline
DCompressOptions
deflate_tuned_options(
    int              _window_bits,
    int              _mem_level,
    DDeflateStrategy _strategy
)
{
    DCompressOptions opt;

    opt.deflate.window_bits = _window_bits;
    opt.deflate.mem_level   = _mem_level;
    opt.deflate.strategy    = _strategy;

    return opt;
}

/**
 * @brief Makes a pristine option set with the zstd block's own level set, the
 *        generic level untouched; with compress_level_options, it tests which
 *        of the two a call site reads.
 *
 * @param[in] _level  zstd's level.
 * @return the set.
 */
inline
DCompressOptions
zstd_level_options(
    int _level
)
{
    DCompressOptions opt;

    opt.zstd.level = _level;

    return opt;
}

NS_END  // djinterp


#endif  // DJINTERP_UTIL_COMPRESS_OPTIONS_HPP
