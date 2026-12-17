/*******************************************************************************
* djinterp [utility]                                           compress_common.h
*
* The shared compression kernel: tier 0.
*   One definition of every codec identity, every option layout, and every
* transform, compiled by both C and C++. compress.h (the C face) and
* compress.hpp (the C++ face) are notation over this file and add no semantics
* of their own.
*
*   The three-file split:
*     compress_common.h / .c   this kernel, compiled by both languages.
*     compress.h               the C face      - macros, _Generic, builders.
*     compress.hpp / .cpp      the C++ face    - byte_blob, tags, try_*.
*   A header that must compile in both languages includes this file. Only
* language-specific code reaches for a face, and a face never computes anything
* the other language cannot: if a change to a face would move an output byte,
* the change belongs here instead.
*
*   compress_common.c is compiled once and linked by both, which is what
* D_EXTERN_C_BEGIN below is for - see cfg_qualifiers.h on D_CFG_EXTERN_C_LINKAGE
* for the one case where that is not what you want.
*
*   What lives here. The boundary criterion applied to compression puts the
* codec set, the knob set, the status set, and the four transforms (bound,
* compress, decompress, signature) in the core. Tag types, fluent builders,
* `byte_blob`, and the try_* templates are C++ notation and live in the C++
* face; _Generic dispatch and the option macros are C notation and live in the C
* face.
*
*   No allocation, ever. Nothing here allocates. The C fork has no growable byte
* buffer yet (no dj_string, no dj_vector), and inventing one inside a codec
* facade would put an allocator in tier 0 where every other module would then
* inherit it. Instead every transform writes into caller-owned memory under the
* two-call protocol below, or streams through a sink. When dj_string arrives it
* becomes one more sink, and nothing in this header changes.
*
*   The two-call buffer protocol. Every buffer-form transform takes (_out,
* _out_capacity, _out_size):
*     - MEASURE: pass _out == NULL and _out_capacity == 0.  *_out_size receives
*       the exact byte count the transform would write; nothing is written; the
*       status is D_PACK_STATUS_OK.
*     - PRODUCE: pass a buffer of at least that many bytes.
*     - A buffer that is too small yields D_PACK_STATUS_BUFFER_TOO_SMALL and
*       still sets *_out_size to the required count, so a caller may grow and
*       retry without a separate measuring pass.
*   The failure carries its own remedy; that is deliberate, and it is the only
* status in this header that a caller is expected to recover from in place.
*
*   The sink form. A measure pass costs a full encode for most codecs. A
* consumer that can grow (the C++ face appending to a byte_blob, a FILE*, a
* socket) therefore drives the sink form instead and pays one pass. The buffer
* form is defined as the sink form against a bounded-array sink, so there is one
* algorithm per codec and not two.
*
*   Why not fn_write. djinterp.h's fn_write is `size_t (*)(char* const,
* size_t)`, with no context pointer, so it cannot drive a growable buffer or a
* file handle without global mutable state. struct dj_pack_sink carries a
* context and is otherwise the same idea.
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
*   Portability. C99 / C++11 and upward, per the framework floors. Presence-only
* codec detection lives in env_compress.h, which compress.h includes and this
* header deliberately does not, so a module that shares this kernel does not pay
* for the codec probes. This header includes no third-party header and adds no
* link dependency.
*
* HOW TO USE
* ----------
*   Include this header where C and C++ must agree; C code includes compress.h,
* C++ compress.hpp. Compress with d_compress into a caller's buffer, measured
* first by passing none, or with d_compress_to_sink into any sink; decompress
* with d_decompress or d_decompress_to_sink. d_codec_is_available says whether
* this build has a codec, and d_pack_status_name and d_pack_status_message
* describe a status.
*
* OPTIONS
* -------
*   Each call's struct dj_compress_options, pristine from
* D_COMPRESS_OPTIONS_INIT or d_compress_options_init: the generic level and
* every codec's own knobs, as members or by name through
* d_compress_knob_from_name and d_compress_options_knob_set. A knob left UNSET
* resolves to the core's pinned default. A gzip header's name, time and OS byte
* go through d_compress_gzip_to_sink.
*
* CONFIGURATION
* -------------
*   D_CFG_COMPRESS_ALL and the D_CFG_COMPRESS_CODEC_* knobs, which codecs are
* compiled in; D_CFG_COMPRESS_PIN_THREADS and D_CFG_COMPRESS_PIN_DEFAULTS,
* determinism; D_CFG_COMPRESS_CHUNK, D_CFG_COMPRESS_DEFAULT_LEVEL and
* D_CFG_COMPRESS_GZIP_OS, sizes and defaults; and D_CFG_COMPRESS_VALIDATE, the
* range checks. All are in config/c/util/compress/cfg_compress.h.
*
*
* path:      /inc/djinterp/c/util/compress/compress_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.29
*                                                            revised: 2026.12.12
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUS
    ------
    1.  Status codes
         1.  dj_pack_status
         2.  D_PACK_STATUS_MECHANICAL_FLOOR
         3.  D_PACK_STATUS_IS_FORMAL
         4.  D_PACK_STATUS_IS_MECHANICAL
         5.  D_COMPRESS_LOG_CODES
    2.  Status descriptions
2.  CODEC IDENTITY
    --------------
    1.  Codec identifiers
         1.  dj_codec_id
         2.  D_CODEC_ID_COUNT
         3.  D_CODEC_ID_IS_VALID
    2.  Codec names and suffixes
3.  KNOB CONSTANT SETS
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
4.  OPTION LAYOUT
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
5.  THE KNOB TABLE
    --------------
    1.  Knob index
         1.  dj_compress_knob
         2.  D_COMPRESS_KNOB_COUNT
    2.  Knob access
6.  OPTION OPERATIONS
    -----------------
    1.  Option-set operations
7.  AVAILABILITY
    ------------
    1.  Codec availability
8.  STREAM SIGNATURES
    -----------------
    1.  Signatures and checksums
9.  TRANSFORM LEAVES
    ----------------
    1.  Bound, compress, and decompress
    2.  gzip's header
*/

#ifndef DJINTERP_C_UTIL_COMPRESS_COMMON_H
#define DJINTERP_C_UTIL_COMPRESS_COMMON_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../djinterp.h"  // framework root
#include "../../../config/c/util/compress/cfg_compress.h"  // D_INTERNAL_COMPRESS_*
#include "../sink_common.h"  // dj_pack_sink, dj_pack_text/bytes
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t,
                                                   // INT32_MIN


//   cfg_qualifiers.h lets a project take ownership of the D_EXTERN_C family by
// setting D_CFG_DEFINE_EXTERN_C to 0.  This header needs it - every
// declaration below must carry C linkage so one compiled object serves both
// languages - so say so in one sentence rather than failing as a cascade of
// syntax errors fifty lines further down.
#if !defined(D_EXTERN_C_BEGIN)
    #error "compress_common.h needs D_EXTERN_C_BEGIN; \
define it or set D_CFG_DEFINE_EXTERN_C to 1"
#endif

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  STATUS
//==============================================================================
//   Two kinds of failure, kept apart on purpose.  A formal failure says the
// operation is not defined - this codec was not compiled in, this stream is
// not what it claims to be.  A mechanical failure says the operation is
// defined and the machinery ran short - the buffer was small, the backend
// could not allocate.  Reporting them identically reads as correct behaviour
// and is not, so they occupy disjoint numeric ranges: formal below 0x100,
// mechanical at or above it.  A caller that only wants to know "can I retry
// with more room?" tests the range, not the enumerator.

// 1.1    Status codes
//------------------------------------------------------------------------------
// 1.1.1
// dj_pack_status
//   enum: the result of any compress or archive operation.  Shared with
// archive_common.h, which builds on this header.
enum dj_pack_status
{
    // - success ------------------------------------------------------------
    D_PACK_STATUS_OK                = 0,

    // - formal: the operation is not defined -------------------------------
    D_PACK_STATUS_UNAVAILABLE       = 0x001,
    D_PACK_STATUS_UNSUPPORTED       = 0x002,
    D_PACK_STATUS_INVALID_ARGUMENT  = 0x003,
    D_PACK_STATUS_CORRUPT_INPUT     = 0x004,
    D_PACK_STATUS_TRUNCATED_INPUT   = 0x005,
    D_PACK_STATUS_WRONG_PASSWORD    = 0x006,

    // - mechanical: the operation is defined, the machinery ran short ------
    D_PACK_STATUS_BUFFER_TOO_SMALL  = 0x100,
    D_PACK_STATUS_NO_MEMORY         = 0x101,
    D_PACK_STATUS_SINK_ERROR        = 0x102,
    D_PACK_STATUS_BACKEND_ERROR     = 0x103
};

// 1.1.2
// D_PACK_STATUS_MECHANICAL_FLOOR
//   constant: the first mechanical status.  A status at or above this value
// describes the machinery; below it, the request itself.
#define D_PACK_STATUS_MECHANICAL_FLOOR  0x100

// 1.1.3
// D_PACK_STATUS_IS_FORMAL
//   macro: 1 when _s reports that the operation is not defined.
#define D_PACK_STATUS_IS_FORMAL(_s)                                            \
    ( ((_s) != D_PACK_STATUS_OK) &&                                            \
      ((int)(_s) < D_PACK_STATUS_MECHANICAL_FLOOR) )

// 1.1.4
// D_PACK_STATUS_IS_MECHANICAL
//   macro: 1 when _s reports that the machinery ran short.
#define D_PACK_STATUS_IS_MECHANICAL(_s)                                        \
    ( (int)(_s) >= D_PACK_STATUS_MECHANICAL_FLOOR )

// 1.1.5
// D_COMPRESS_LOG_CODES
//   table: compress's codes for the log, the module "compress", numbered as
// dj_pack_status numbers them; D_PACK_STATUS_OK has no row. Each row is a
// number, a name, a class, a grade, a template and the facts it names
// (log.h, 2.4). compress is below the log and never logs (the log's decision
// 67): these are only the rows, which include nothing of the log's, and the
// log declares and registers the table itself (log_codes.h). archive's
// table, D_ARCHIVE_LOG_CODES, numbers the same statuses in its own words.
//   Facts: `codec`, its name ("gzip", d_codec_id_name); `needed`, the bytes a
// result needs; `native`, the backend's own code. Grades: rejected for a
// request refused before any byte was made; failed for one that ran and
// could not finish, a buffer that proved too small included.
#define D_COMPRESS_LOG_CODES(X, m)                                                                                                                                                     \
    X(m, 1, unavailable, OPERATION_UNSUPPORTED, REJECTED, "{?codec}{codec}: {/}this build was compiled without the codec", (codec))                                                    \
    X(m, 2, unsupported, OPERATION_UNSUPPORTED, REJECTED, "{?codec}{codec}: {/}the codec is present but cannot do that", (codec))                                                      \
    X(m, 3, invalid_argument, ARGUMENT_INVALID, REJECTED, "{?codec}{codec}: {/}the request is malformed", (codec))                                                                     \
    X(m, 4, corrupt_input, FORMAT_MALFORMED, FAILED, "{?codec}{codec}: {/}the input is not a valid stream of that kind", (codec))                                                      \
    X(m, 5, truncated_input, FORMAT_TRUNCATED, FAILED, "{?codec}{codec}: {/}the input ends before the stream does", (codec))                                                           \
    X(m, 6, wrong_password, ACCESS_UNAUTHENTICATED, FAILED, "{?codec}{codec}: {/}the passphrase does not decrypt it", (codec))                                                         \
    X(m, 256, buffer_too_small, QUANTITY_SIZE, FAILED, "{?codec}{codec}: {/}the output buffer is smaller than the result" "{?needed}, which needs {needed} bytes{/}", (codec, needed)) \
    X(m, 257, no_memory, RESOURCE_MEMORY, FAILED, "{?codec}{codec}: {/}the backend could not allocate", (codec))                                                                       \
    X(m, 258, sink_error, IO_FAILED, FAILED, "{?codec}{codec}: {/}the sink refused bytes", (codec))                                                                                    \
    X(m, 259, backend_error, GENERIC_CALLEE, FAILED, "{?codec}{codec}: {/}the codec's library failed" "{?native} (its code {native}){/}", (codec, native))

// 1.2    Status descriptions
//------------------------------------------------------------------------------
/**
 * @brief The enumerator's own spelling, for a diagnostic that must be greppable
 *        back to the source. Distinct from d_pack_status_message, which is
 *        prose.
 *
 * @param[in] _status  the status to name.
 * @return a static, NUL-terminated name, or "unknown" for a value outside the
 *         enum.
 */
const char*
d_pack_status_name(
    enum dj_pack_status _status
);

/**
 * @brief A one-line explanation. The formal statuses say what is not defined;
 *        the mechanical ones say what ran short. Keeping the two readable apart
 *        in prose is the same discipline the disjoint numeric ranges enforce in
 *        code.
 *
 * @param[in] _status  the status to describe.
 * @return a static, NUL-terminated sentence.
 */
const char*
d_pack_status_message(
    enum dj_pack_status _status
);


//==============================================================================
// 2.  CODEC IDENTITY
//==============================================================================
//   Values are pinned explicitly and must not be reordered: document_bundle,
// output_packaging and the DTest bridge all pass a dj_codec_id by value, and
// test_packaging.hpp records that the neighbouring format enum already differs
// in order from DTest's own.  An implicit ordering is one insertion away from
// silently selecting the wrong codec.

// 2.1    Codec identifiers
//------------------------------------------------------------------------------
// 2.1.1
// dj_codec_id
//   enum: the stream codecs this framework names.  `store` is the identity
// transform and is always available, which is what keeps a store-only path
// working on a build with no third-party codec at all.
enum dj_codec_id
{
    D_CODEC_ID_STORE    = 0,
    D_CODEC_ID_DEFLATE  = 1,
    D_CODEC_ID_ZLIB     = 2,
    D_CODEC_ID_GZIP     = 3,
    D_CODEC_ID_BZIP2    = 4,
    D_CODEC_ID_XZ       = 5,
    D_CODEC_ID_ZSTD     = 6,
    D_CODEC_ID_LZ4      = 7,
    D_CODEC_ID_BROTLI   = 8
};

// 2.1.2
// D_CODEC_ID_COUNT
//   constant: the number of enumerators in dj_codec_id.
#define D_CODEC_ID_COUNT    9

// 2.1.3
// D_CODEC_ID_IS_VALID
//   macro: 1 when _c names a codec this framework knows.  Says nothing about
// whether the build can perform it - that is d_codec_is_available.
#define D_CODEC_ID_IS_VALID(_c)                                                \
    ( ((int)(_c) >= 0) &&                                                      \
      ((int)(_c) < D_CODEC_ID_COUNT) )

// 2.2    Codec names and suffixes
//------------------------------------------------------------------------------
/**
 * @brief The codec's canonical name.
 *
 * @param[in] _codec  the codec to name.
 * @return a static, NUL-terminated name, or "unknown" for a value outside the
 *         enum.
 */
const char*
d_codec_id_name(
    enum dj_codec_id _codec
);

/**
 * @brief The conventional file suffix, leading dot included.
 *
 * @param[in] _codec  the codec to describe.
 * @return a static, NUL-terminated suffix, or "" when the codec has none.
 */
const char*
d_codec_suffix(
    enum dj_codec_id _codec
);

/**
 * @brief Resolve a codec name. Accepts the canonical name and the common
 *        aliases a command line or config file is likely to carry, so that a
 *        caller does not have to normalise before asking. Matching is exact and
 *        case-sensitive: a case-insensitive match would need a
 *        locale-independent fold, and quietly accepting "GZIP" on one platform
 *        and not another is a parity break.
 *
 * @param[in]  _name       the name to resolve; may be null, which never
 *                         matches.
 * @param[out] _out_codec  receives the codec on success; untouched on failure.
 * @return 1 when the name resolved, 0 otherwise.
 */
int
d_codec_id_from_name(
    const char*       _name,
    enum dj_codec_id* _out_codec
);


//==============================================================================
// 3.  KNOB CONSTANT SETS
//==============================================================================
//   Named values for the knobs whose domain is an enumeration.  These are
// constant sets, not member types: see "Every knob is an int32_t" in the
// banner for why no option member is declared with one of these types.

// 3.1    Generic knob values
//------------------------------------------------------------------------------
// 3.1.1
// D_COMPRESS_KNOB_UNSET
//   constant: the pristine value of every knob.  Chosen as INT32_MIN because
// no codec parameter can legitimately take it, so it can never collide with a
// caller's intent - unlike 0 or -1, both of which are meaningful to several
// codecs.  d_compress_options_resolve replaces it with the pinned default.
#define D_COMPRESS_KNOB_UNSET       INT32_MIN

// 3.1.2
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

// 3.2    Per-codec knob enumerations
//------------------------------------------------------------------------------
// 3.2.1
// dj_deflate_strategy
//   enum: DEFLATE strategy constants; values match zlib's Z_* so the mapping
// to a zlib-family backend is the identity.
enum dj_deflate_strategy
{
    D_DEFLATE_STRATEGY_DEFAULT      = 0,
    D_DEFLATE_STRATEGY_FILTERED     = 1,
    D_DEFLATE_STRATEGY_HUFFMAN_ONLY = 2,
    D_DEFLATE_STRATEGY_RLE          = 3,
    D_DEFLATE_STRATEGY_FIXED        = 4
};

// 3.2.2
// dj_lzma_check
//   enum: the integrity check an .xz container carries; values match liblzma's
// LZMA_CHECK_*.
enum dj_lzma_check
{
    D_LZMA_CHECK_NONE   = 0,
    D_LZMA_CHECK_CRC32  = 1,
    D_LZMA_CHECK_CRC64  = 4,
    D_LZMA_CHECK_SHA256 = 10
};

// 3.2.3
// dj_lzma_mode
//   enum: LZMA match-finder mode; values match liblzma's LZMA_MODE_*.
enum dj_lzma_mode
{
    D_LZMA_MODE_FAST   = 1,
    D_LZMA_MODE_NORMAL = 2
};

// 3.2.4
// dj_lzma_mf
//   enum: LZMA match finder; values match liblzma's LZMA_MF_*.
enum dj_lzma_mf
{
    D_LZMA_MF_HC3 = 0x03,
    D_LZMA_MF_HC4 = 0x04,
    D_LZMA_MF_BT2 = 0x12,
    D_LZMA_MF_BT3 = 0x13,
    D_LZMA_MF_BT4 = 0x14
};

// 3.2.5
// dj_zstd_strategy
//   enum: Zstandard strategy; values match ZSTD_strategy.
enum dj_zstd_strategy
{
    D_ZSTD_STRATEGY_FAST     = 1,
    D_ZSTD_STRATEGY_DFAST    = 2,
    D_ZSTD_STRATEGY_GREEDY   = 3,
    D_ZSTD_STRATEGY_LAZY     = 4,
    D_ZSTD_STRATEGY_LAZY2    = 5,
    D_ZSTD_STRATEGY_BTLAZY2  = 6,
    D_ZSTD_STRATEGY_BTOPT    = 7,
    D_ZSTD_STRATEGY_BTULTRA  = 8,
    D_ZSTD_STRATEGY_BTULTRA2 = 9
};

// 3.2.6
// dj_lz4_block_size
//   enum: LZ4 frame block-size selector; values match LZ4F_blockSizeID_t.
enum dj_lz4_block_size
{
    D_LZ4_BLOCK_SIZE_DEFAULT = 0,
    D_LZ4_BLOCK_SIZE_64KB    = 4,
    D_LZ4_BLOCK_SIZE_256KB   = 5,
    D_LZ4_BLOCK_SIZE_1MB     = 6,
    D_LZ4_BLOCK_SIZE_4MB     = 7
};

// 3.2.7
// dj_lz4_block_mode
//   enum: whether LZ4 frame blocks may reference their predecessors; values
// match LZ4F_blockMode_t.
enum dj_lz4_block_mode
{
    D_LZ4_BLOCK_MODE_LINKED      = 0,
    D_LZ4_BLOCK_MODE_INDEPENDENT = 1
};

// 3.2.8
// dj_brotli_mode
//   enum: Brotli's input hint; values match BROTLI_MODE_*.
enum dj_brotli_mode
{
    D_BROTLI_MODE_GENERIC = 0,
    D_BROTLI_MODE_TEXT    = 1,
    D_BROTLI_MODE_FONT    = 2
};

// 3.2.9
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
// 4.  OPTION LAYOUT
//==============================================================================
//   Fifty-one knobs: one generic effort plus seven per-codec blocks of 3, 4,
// 11, 19, 7, 5 and 1.  Declaration order is normative - it is the knob-table
// order, the diff-report order, and the serialisation order, and the C++
// face's field list must match it member for member.

// 4.1    Option blocks
//------------------------------------------------------------------------------
// 4.1.1
// dj_deflate_options
//   struct: the DEFLATE tuning block (3 knobs).  `strategy` takes a
// dj_deflate_strategy value.
struct dj_deflate_options
{
    int32_t window_bits;
    int32_t mem_level;
    int32_t strategy;
};

// 4.1.2
// dj_bzip2_options
//   struct: the bzip2 tuning block (4 knobs).  `small_decompress` is a flag.
struct dj_bzip2_options
{
    int32_t block_size_100k;
    int32_t work_factor;
    int32_t verbosity;
    int32_t small_decompress;
};

// 4.1.3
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

// 4.1.4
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

// 4.1.5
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

// 4.1.6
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

// 4.1.7
// dj_gzip_options
//   struct: the gzip framing block (1 knob), read only by the GZIP codec.
// `os` is the header's OS byte: 0 to 255, or a D_GZIP_OS_* choice.  It comes
// last so that every knob before it kept its index when it was added.
struct dj_gzip_options
{
    int32_t os;
};

// 4.1.8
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

// 4.1.9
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

// 4.2    Layout assertions
//------------------------------------------------------------------------------
//   The Layout law: one declaration, size and offset asserted in both
// dialects.  Because every knob is an int32_t, these are exact and portable -
// they hold on every data model rather than only on LP64, so there is no tier
// on which they have to be relaxed.
//
//   The density assertion on dj_compress_options is load-bearing beyond drift
// detection: it is the proof that the knob table in section 5 can be a dense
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
// 5.  THE KNOB TABLE
//==============================================================================
//   A dense index over the flat option set.  It exists so that comparison,
// "is this pristine?", diff reporting, serialisation and CLI binding are each
// One loop over fifty-one entries instead of fifty-one hand-written cases -
// the field-by-field walk test_compress_options.hpp records as re-derived by
// hand at every boundary.  A diff is a fold over this table.
//
//   Enumerator order must match declaration order in section 4.1; the layout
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
// the struct; the density assertion in 4.2 is what makes that safe to
// rely on, and if a member of another type is ever added the assertion fires
// before the arithmetic goes wrong.

// 5.1    Knob index
//------------------------------------------------------------------------------
// 5.1.1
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

// 5.1.2
// D_COMPRESS_KNOB_COUNT
//   constant: the number of knobs in a dj_compress_options.  Asserted against
// the struct's size in 4.2.
#define D_COMPRESS_KNOB_COUNT   51

D_STATIC_ASSERT((D_COMPRESS_KNOB_GZIP_OS + 1) ==
                D_COMPRESS_KNOB_COUNT,
                "dj_compress_knob: index set is not dense");

// 5.2    Knob access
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
 * @brief Which codec a knob tunes.
 *
 * @param[in] _knob  the knob to classify.
 * @return the owning codec, or D_CODEC_ID_STORE for the generic effort and for
 *         an out-of-range index.
 */
enum dj_codec_id
d_compress_knob_codec(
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
// 6.  OPTION OPERATIONS
//==============================================================================
//   d_compress_options_init and D_COMPRESS_OPTIONS_INIT produce the same
// bytes; the macro is for static storage, the function for a set already in
// hand.
//
//   d_compress_options_resolve is the parity-critical one.  It takes a set
// that may carry UNSET knobs and writes one in which every knob relevant to
// _codec holds a concrete value from the core's pinned default table.  Both
// language faces call it before dispatching to a backend, so the backend's own
// defaults are never consulted and cannot introduce an environmental
// divergence.  Knobs belonging to other codecs are left as they are: resolving
// them would report spurious differences from a set the caller never touched.
//
//   d_compress_options_diff walks the knob table and writes the index of each
// differing knob into _out_knobs, returning the count.  Pass _out_knobs ==
// NULL to count only.  Rendering those indices as text ("zstd.window_log") is
// d_compress_knob_name's job, and formatting the list is the caller's - the
// core reports the difference, it does not choose a presentation.

// 6.1    Option-set operations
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

/**
 * @brief Produce a fully specified option set from one that may carry UNSET
 *        knobs.
 *
 * @param[in]  _codec  the codec the set is being resolved for.
 * @param[in]  _in     the set to resolve; may be null, which resolves as fully
 *                     pristine.
 * @param[out] _out    receives the resolved set; must not be null and may alias
 *                     _in.
 * @return D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT for a null _out
 *         or an unknown codec.
 */
enum dj_pack_status
d_compress_options_resolve(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _in,
    struct dj_compress_options*       _out
);

/**
 * @brief Whether every knob relevant to a codec is inside its permitted range.
 *
 * @param[in]  _codec         the codec whose ranges apply.
 * @param[in]  _options       the set to check; may be null, which is trivially
 *                            valid.
 * @param[out] _out_offender  receives the first out-of-range knob; may be null.
 * @return D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT naming the
 *         offender.
 */
enum dj_pack_status
d_compress_options_validate(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _options,
    enum dj_compress_knob*            _out_offender
);

/**
 * @brief Map the generic effort onto a codec's own scale.
 *
 * @param[in] _codec          the codec whose scale is wanted.
 * @param[in] _generic_level  a value on the 0-9 generic scale, or UNSET for the
 *                            default.
 * @return the level to hand that codec, clamped into its native range.
 */
int32_t
d_compress_resolve_level(
    enum dj_codec_id _codec,
    int32_t          _generic_level
);


//==============================================================================
// 7.  AVAILABILITY
//==============================================================================
//   Availability is a build fact, and a codec that is merely absent is a
// Formal condition (D_PACK_STATUS_UNAVAILABLE), not an error: a correct caller
// either round-trips or is told the codec is not there.  test_compress.hpp's
// facade_roundtrip_ok already encodes exactly that contract.
//
//   d_codec_is_available is a function and not a macro because a build may
// gain a codec through a runtime-loaded backend, and because a caller
// switching over a runtime dj_codec_id cannot use a preprocessor answer.  The
// compile-time roll-ups in env_compress.h, which compress.h includes, remain
// available for a caller that wants to omit code entirely rather than branch.

// 7.1    Codec availability
//------------------------------------------------------------------------------
/**
 * @brief Whether this build can both compress and decompress with a codec.
 *
 * @param[in] _codec  the codec to query.
 * @return 1 when the codec is fully usable, 0 otherwise. Store is always 1.
 */
int
d_codec_is_available(
    enum dj_codec_id _codec
);

/**
 * @brief Whether this build can produce a stream in a codec.
 *
 * @param[in] _codec  the codec to query.
 * @return 1 when compression is possible, 0 otherwise.
 */
int
d_codec_can_compress(
    enum dj_codec_id _codec
);

/**
 * @brief Whether this build can consume a stream in a codec.
 *
 * @param[in] _codec  the codec to query.
 * @return 1 when decompression is possible, 0 otherwise.
 */
int
d_codec_can_decompress(
    enum dj_codec_id _codec
);

/**
 * @brief Which library provides a codec on this build.
 *
 * @param[in] _codec  the codec to query.
 * @return a D_ENV_COMPRESSION_CODEC_* constant, or
 *         D_ENV_COMPRESSION_CODEC_NONE.
 */
int
d_codec_backend_id(
    enum dj_codec_id _codec
);

/**
 * @brief The name of the library providing a codec.
 *
 * @param[in] _codec  the codec to query.
 * @return a static, NUL-terminated backend name. "builtin" for store, which
 *         needs no library, and "none" for a codec this build cannot perform.
 */
const char*
d_codec_backend_name(
    enum dj_codec_id _codec
);

/**
 * @brief The codecs this build can perform, in enumeration order.
 *
 * @param[out] _out_codecs    receives the codecs; may be null to count only.
 * @param[in]  _out_capacity  how many entries _out_codecs holds.
 * @return the total number available, which may exceed _out_capacity.
 */
size_t
d_codec_available_list(
    enum dj_codec_id* _out_codecs,
    size_t            _out_capacity
);


//==============================================================================
// 8.  STREAM SIGNATURES
//==============================================================================
//   Magic-byte recognition, lifted out of test_compress.hpp so that the
// framing rules live in the core with the codecs rather than in the test
// layer.  The C++ predicates (has_gzip_magic, has_zstd_magic, ...) and the
// tag-dispatched has_expected_signature<Codec> become wrappers over these.
//
//   store, raw DEFLATE and brotli carry no fixed magic, so
// d_codec_signature_matches answers 1 for them unconditionally.  That is a
// property of the formats, not a shortcut, and a conformance test should
// assert it rather than treat it as a gap.
//
//   d_pack_crc32 is here rather than in archive_common.h because both layers
// need it - the gzip trailer carries a CRC32 of the uncompressed data, and
// every ZIP local header and central-directory record carries one per entry.
// Defining it once in the lower layer is what stops the two from becoming two
// implementations of one formal object.  It is the standard IEEE 802.3
// polynomial (reflected 0xEDB88320); seed a fresh run with 0.

// 8.1    Signatures and checksums
//------------------------------------------------------------------------------
/**
 * @brief Whether a buffer opens with a codec's framing.
 *
 * @param[in] _codec  the framing to test for.
 * @param[in] _data   the buffer; may be null, which never matches.
 * @param[in] _size   the buffer's length.
 * @return 1 when the buffer opens with that framing, 0 otherwise.
 */
int
d_codec_signature_matches(
    enum dj_codec_id _codec,
    const void*      _data,
    size_t           _size
);

/**
 * @brief How many leading bytes are needed to recognise a codec's framing.
 *
 * @param[in] _codec  the codec to query.
 * @return the byte count, or 0 for a codec with no fixed magic.
 */
int
d_codec_signature_length(
    enum dj_codec_id _codec
);

/**
 * @brief Identify a stream from its opening bytes.
 *
 * @param[in]  _data       the buffer to inspect.
 * @param[in]  _size       its length.
 * @param[out] _out_codec  receives the codec on success; untouched on failure.
 * @return 1 when a framing was recognised, 0 otherwise.
 */
int
d_codec_detect(
    const void*       _data,
    size_t            _size,
    enum dj_codec_id* _out_codec
);

/**
 * @brief The IEEE 802.3 CRC-32 the gzip trailer and every ZIP record carry.
 *
 * @param[in] _seed  0 to begin, or the previous result to continue.
 * @param[in] _data  the bytes to fold in; may be null when _size is 0.
 * @param[in] _size  how many bytes.
 * @return the running CRC-32.
 */
uint32_t
d_pack_crc32(
    uint32_t    _seed,
    const void* _data,
    size_t      _size
);


//==============================================================================
// 9.  TRANSFORM LEAVES
//==============================================================================
//   The four transforms, each in a buffer form and a sink form.  The buffer
// form is defined as the sink form against a dj_pack_buffer_sink, so there is
// one algorithm per codec.
//
//   Buffer form contract, restated because it is the one thing a caller gets
// wrong: _out == NULL with _out_capacity == 0 measures; a too-small buffer
// returns D_PACK_STATUS_BUFFER_TOO_SMALL with *_out_size set to the required
// count.  _out_size is never NULL.
//
//   d_compress_bound is an upper bound computed from _in_size alone and is
// cheap; it always exceeds the true output for an incompressible input, which
// is the case that makes compressed output larger than its input.  A caller
// sizing a buffer once should use it.  A caller that needs the exact size
// should MEASURE instead, and pay the extra pass knowingly.
//
//   Decompression has no bound: the expansion ratio is a property of the
// stream, not of its length.  d_decompress therefore has no _bound companion,
// and a caller either measures, reads a size the container recorded, or drives
// the sink form.  This asymmetry is real and is not an omission.

// 9.1    Bound, compress, and decompress
//------------------------------------------------------------------------------
/**
 * @brief An upper bound on the compressed size of an input of _in_size bytes.
 *
 * @param[in]  _codec      the codec to bound.
 * @param[in]  _in_size    the input length.
 * @param[in]  _options    the tuning; may be null.
 * @param[out] _out_bound  receives the bound; must not be null.
 * @return D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT.
 */
enum dj_pack_status
d_compress_bound(
    enum dj_codec_id                  _codec,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    size_t*                           _out_bound
);

/**
 * @brief Compress into a caller-owned buffer under the two-call protocol.
 *
 * @param[in]  _codec         the codec to use.
 * @param[in]  _in            the input bytes.
 * @param[in]  _in_size       how many.
 * @param[in]  _options       the tuning; null requests the core's pinned
 *                            defaults.
 * @param[out] _out           the destination; null with _out_capacity 0
 *                            measures.
 * @param[in]  _out_capacity  how many bytes _out holds.
 * @param[out] _out_size      receives the produced or required size.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL with the requirement
 *         in *_out_size, or a status describing the failure.
 */
enum dj_pack_status
d_compress(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    void*                             _out,
    size_t                            _out_capacity,
    size_t*                           _out_size
);

/**
 * @brief Decompress into a caller-owned buffer under the two-call protocol.
 *
 * @param[in]  _codec         the codec the stream is in.
 * @param[in]  _in            the compressed bytes.
 * @param[in]  _in_size       how many.
 * @param[out] _out           the destination; null with _out_capacity 0
 *                            measures.
 * @param[in]  _out_capacity  how many bytes _out holds.
 * @param[out] _out_size      receives the produced or required size.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL with the requirement
 *         in *_out_size, or a status describing the failure.
 */
enum dj_pack_status
d_decompress(
    enum dj_codec_id _codec,
    const void*      _in,
    size_t           _in_size,
    void*            _out,
    size_t           _out_capacity,
    size_t*          _out_size
);

/**
 * @brief Compress _in into _sink under _codec.
 *
 * @param[in]  _codec     the codec to use.
 * @param[in]  _in        the input bytes; may be null when _in_size is 0.
 * @param[in]  _in_size   how many.
 * @param[in]  _options   the tuning; null requests the core's pinned defaults.
 * @param[in]  _sink      the destination.
 * @param[out] _out_size  receives the number of bytes produced; may be null.
 * @return D_PACK_STATUS_OK, or a status describing the failure. A codec this
 *         build cannot perform yields D_PACK_STATUS_UNAVAILABLE, which is a
 *         formal answer and not an error - see facade_roundtrip_ok in
 *         test_compress.hpp.
 */
enum dj_pack_status
d_compress_to_sink(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    size_t*                           _out_size
);

/**
 * @brief Decompress _in into _sink under _codec.
 *
 * @param[in]  _codec     the codec the stream is in.
 * @param[in]  _in        the compressed bytes; may be null when _in_size is 0.
 * @param[in]  _in_size   how many.
 * @param[in]  _sink      the destination.
 * @param[out] _out_size  receives the number of bytes produced; may be null.
 * @return D_PACK_STATUS_OK, or a status describing the failure.
 */
enum dj_pack_status
d_decompress_to_sink(
    enum dj_codec_id    _codec,
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink,
    size_t*             _out_size
);

// 9.2    gzip's header
//------------------------------------------------------------------------------
//   RFC 1952 lets a gzip stream carry the original file's name (FNAME), its
// modification time (MTIME) and the system that wrote it (OS).  The GZIP codec
// above writes no name and no time, and the OS byte its gzip.os knob gives,
// 255 ("unknown") by default; it reads past all three.  That is what makes its
// output the same bytes on every machine.  These two functions write and read
// them, through zlib's own header support.
//
//   Writing with a null header is exactly d_compress_to_sink under GZIP, byte
// for byte.  A header's name is written as the bytes given: RFC 1952 calls the
// field ISO 8859-1, and like GNU gzip this writes UTF-8 or anything else
// unchanged.  A name can't hold a NUL, since the field ends at one.
//
//   Reading fills the header, and the name goes into the caller's buffer;
// header->name then points into it.  A name that doesn't fit is cut, ends in a
// NUL all the same, and sets name_truncated.  Only the first member of a
// multi-member stream is read, as d_decompress_to_sink does.

// dj_gzip_header
//   struct: the parts of a gzip header a caller can choose and read back.
// `name` is FNAME, empty for none; `mtime` is MTIME, seconds since 1970-01-01
// UTC, 0 for none; `os` is the OS byte, 0 to 255, or when writing a
// D_GZIP_OS_* choice (3.2.9), D_GZIP_OS_DEFAULT taking the option set's.
// `name_truncated` is set by reading only.
struct dj_gzip_header
{
    struct dj_pack_text name;
    uint32_t            mtime;
    int32_t             os;
    int32_t             name_truncated;
};

// D_GZIP_HEADER_NONE
//   constant: a header with no name and no time, as a brace initialiser.
#define D_GZIP_HEADER_NONE  { { NULL, 0u }, 0u, D_GZIP_OS_DEFAULT, 0 }

/**
 * @brief Compress _in into _sink as gzip, with the header given: its name, its
 *        time, and its OS byte. With a null header, exactly d_compress_to_sink
 *        under GZIP.
 *
 * @param[in]  _in        the bytes; may be null when _in_size is 0.
 * @param[in]  _in_size   how many.
 * @param[in]  _options   the tuning; may be null.
 * @param[in]  _header    the header to write; may be null. Its name is written
 *                        as the bytes given, and may not hold a NUL.
 * @param[in]  _sink      the destination.
 * @param[out] _out_size  receives the number of bytes produced; may be null.
 * @return D_PACK_STATUS_OK; D_PACK_STATUS_INVALID_ARGUMENT for a name with a
 *         NUL, or an OS byte outside 0 to 255 that isn't a D_GZIP_OS_* choice;
 *         otherwise as d_compress_to_sink.
 */
enum dj_pack_status
d_compress_gzip_to_sink(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    const struct dj_gzip_header*      _header,
    struct dj_pack_sink               _sink,
    size_t*                           _out_size
);

/**
 * @brief Decompress a gzip stream into _sink, and read its header: the name
 *        into _name, and the time and OS byte into _header. With a null header,
 *        exactly d_decompress_to_sink under GZIP.
 *
 * @param[in]  _in             the compressed bytes; may be null when _in_size
 *                             is 0.
 * @param[in]  _in_size        how many.
 * @param[out] _header         receives the header; may be null. On success its
 *                             name points into _name, and is empty when the
 *                             stream has none.
 * @param[out] _name           receives FNAME, NUL-terminated; may be null.
 * @param[in]  _name_capacity  _name's size, NUL included. A longer name is cut,
 *                             and sets name_truncated, as does any name when
 *                             _name is null.
 * @param[in]  _sink           the destination.
 * @param[out] _out_size       receives the number of bytes produced; may be
 *                             null.
 * @return As d_decompress_to_sink. The header is filled only on success;
 *         otherwise it is left as D_GZIP_HEADER_NONE.
 */
enum dj_pack_status
d_decompress_gzip_to_sink(
    const void*            _in,
    size_t                 _in_size,
    struct dj_gzip_header* _header,
    char*                  _name,
    size_t                 _name_capacity,
    struct dj_pack_sink    _sink,
    size_t*                _out_size
);

D_EXTERN_C_END

#endif  // DJINTERP_C_UTIL_COMPRESS_COMMON_H
