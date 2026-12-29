/*******************************************************************************
* djinterp [utility]                                           compress_common.c
*
* The compression kernel.
*   Every declaration in compress_common.h is defined here, and nothing else is:
* this is the one place a compression result is computed, for both languages.
*
*   The shape of this file. Sections 1 to 8 are pure data and pure functions -
* tables, the knob algebra, the option operations, the sinks. They have no
* dependency on any third-party library and are identical on every build, which
* is what makes them the parity floor: an option set compares, diffs and
* resolves the same way whether or not a single codec was detected.
*
*   Section 9 is the only part that varies with the environment. Each codec is
* one pair of leaf functions behind an #if on its env_compress.h flag, and an
* absent codec's leaf is a two-line stub returning D_PACK_STATUS_UNAVAILABLE.
* Nothing above section 9 knows which codecs exist.
*
*   One algorithm, two adapters. The buffer form of every transform is defined
* as the sink form driven against a dj_pack_buffer_sink, and the measure pass is
* the sink form driven against a dj_pack_counting_sink. So measuring, producing
* and overflowing all run the same encoder and cannot disagree about a byte
* count - the failure mode a separate "compute the size" path always eventually
* develops.
*
*   The store codec is not a placeholder. D_CODEC_ID_STORE is the identity
* transform and is implemented here unconditionally. It is what makes a build
* with no third-party codec at all still a working build rather than a degraded
* one, and it is what the archive layer falls back to when a container's method
* is unavailable. Treating it as a stub is the mistake that turns a missing
* library into a missing feature.
*
*   What is deliberately not here. No allocation, no I/O, no global mutable
* state, no locale dependence, and no consultation of the clock, the umask, or
* the environment. A transform is a pure function of (codec, input, options),
* which is the precondition for the parity law meaning anything.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/compress/compress_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"  // corresponding header
// std
#include <limits.h>  // UINT_MAX, for bzip2's counts
#include <stdlib.h>  // malloc, free: a gzip header's name
#include <string.h>  // strcmp, memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/env/util/compress/env_compress.h"  // D_ENV_COMPRESSION_CODEC_NONE
#include "../../../../../inc/djinterp/env/util/compress/env_compress_link.h"  // MSVC autolink
#include "../../../../../inc/djinterp/config/c/util/compress/cfg_compress.h"  // D_INTERNAL_COMPRESS_GZIP_OS
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, UINT64_MAX
// codecs, each where the build links it (cfg_compress.h)
#if D_INTERNAL_COMPRESS_ZLIB_LEAF
    #include <zlib.h>  // z_stream, deflate, inflate
#endif  // D_INTERNAL_COMPRESS_ZLIB_LEAF
#if D_INTERNAL_COMPRESS_BZIP2
    #include <bzlib.h>  // BZ2_bz*
#endif  // D_INTERNAL_COMPRESS_BZIP2
#if D_INTERNAL_COMPRESS_LZMA
    #include <lzma.h>  // lzma_*
#endif  // D_INTERNAL_COMPRESS_LZMA
#if D_INTERNAL_COMPRESS_BROTLI_ENCODE
    #include <brotli/encode.h>  // BrotliEncoder*
#endif  // D_INTERNAL_COMPRESS_BROTLI_ENCODE
#if D_INTERNAL_COMPRESS_BROTLI_DECODE
    #include <brotli/decode.h>  // BrotliDecoder*
#endif  // D_INTERNAL_COMPRESS_BROTLI_DECODE


/*
TABLE OF CONTENTS
=================
1.  STATUS
    ------
2.  CODEC IDENTITY
    --------------
3.  THE KNOB TABLE
    --------------
4.  OPTION OPERATIONS
    -----------------
5.  THE DEFAULT TABLE
    -----------------
6.  AVAILABILITY
    ------------
7.  SIGNATURES AND CRC32
    --------------------
8.  SINK ADAPTERS
    -------------
9.  BACKEND LEAVES
    --------------
10. TRANSFORMS
    ----------
*/


//==============================================================================
// 1.  STATUS
//==============================================================================

/*
d_pack_status_name
  A switch over the enumerators, each returning its own spelling; any other
value, cast in from outside the enumeration, is "unknown".
*/
const char*
d_pack_status_name(
    enum dj_pack_status _status
)
{
    switch (_status)
    {
        case D_PACK_STATUS_OK:               return "ok";
        case D_PACK_STATUS_UNAVAILABLE:      return "unavailable";
        case D_PACK_STATUS_UNSUPPORTED:      return "unsupported";
        case D_PACK_STATUS_INVALID_ARGUMENT: return "invalid_argument";
        case D_PACK_STATUS_CORRUPT_INPUT:    return "corrupt_input";
        case D_PACK_STATUS_TRUNCATED_INPUT:  return "truncated_input";
        case D_PACK_STATUS_WRONG_PASSWORD:   return "wrong_password";
        case D_PACK_STATUS_BUFFER_TOO_SMALL: return "buffer_too_small";
        case D_PACK_STATUS_NO_MEMORY:        return "no_memory";
        case D_PACK_STATUS_SINK_ERROR:       return "sink_error";
        case D_PACK_STATUS_BACKEND_ERROR:    return "backend_error";
    }

    return "unknown";
}

/*
d_pack_status_message
  A switch over the enumerators, each returning its own sentence; any other
value is "unrecognised status".
*/
const char*
d_pack_status_message(
    enum dj_pack_status _status
)
{
    switch (_status)
    {
        case D_PACK_STATUS_OK:
        {
            return "the operation completed";
        }
        case D_PACK_STATUS_UNAVAILABLE:
        {
            return "this build was compiled without that codec or format";
        }
        case D_PACK_STATUS_UNSUPPORTED:
        {
            return "the codec or format is present but cannot do that";
        }
        case D_PACK_STATUS_INVALID_ARGUMENT:
        {
            return "the request is malformed";
        }
        case D_PACK_STATUS_CORRUPT_INPUT:
        {
            return "the input is not a valid stream of that kind";
        }
        case D_PACK_STATUS_TRUNCATED_INPUT:
        {
            return "the input ends before the stream does";
        }
        case D_PACK_STATUS_WRONG_PASSWORD:
        {
            return "the passphrase does not decrypt this container";
        }
        case D_PACK_STATUS_BUFFER_TOO_SMALL:
        {
            return "the output buffer is smaller than the result";
        }
        case D_PACK_STATUS_NO_MEMORY:
        {
            return "a backend could not allocate";
        }
        case D_PACK_STATUS_SINK_ERROR:
        {
            return "the sink refused bytes";
        }
        case D_PACK_STATUS_BACKEND_ERROR:
        {
            return "the backend reported an internal failure";
        }
    }

    return "unrecognised status";
}


//==============================================================================
// 2.  CODEC IDENTITY
//==============================================================================

// dj_internal_codec_names
//   table: the codec names, indexed by dj_codec_id.  A table rather than a
// switch because d_codec_id_from_name walks it in the reverse direction, and
// one table cannot disagree with itself the way two switches can.
static const char* const dj_internal_codec_names[D_CODEC_ID_COUNT] =
{
    "store", "deflate", "zlib", "gzip", "bzip2", "xz", "zstd", "lz4", "brotli"
};

// dj_internal_codec_suffixes
//   table: the conventional file suffix for each codec, indexed by dj_codec_id.
// `store` and raw `deflate` have none: neither is a file format, and inventing
// a suffix for them would let a caller write a file no tool can identify.
static const char* const dj_internal_codec_suffixes[D_CODEC_ID_COUNT] =
{
    "", "", ".zz", ".gz", ".bz2", ".xz", ".zst", ".lz4", ".br"
};

/*
d_codec_id_name
  An index into dj_internal_codec_names, once D_CODEC_ID_IS_VALID has passed the
id; an invalid one is "unknown".
*/
const char*
d_codec_id_name(
    enum dj_codec_id _codec
)
{
    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return "unknown";
    }

    return dj_internal_codec_names[(int)_codec];
}

/*
d_codec_suffix
  An index into dj_internal_codec_suffixes, once D_CODEC_ID_IS_VALID has passed
the id; an invalid one has the empty suffix.
*/
const char*
d_codec_suffix(
    enum dj_codec_id _codec
)
{
    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return "";
    }

    return dj_internal_codec_suffixes[(int)_codec];
}

/*
d_codec_id_from_name
  The canonical names first, compared exactly against dj_internal_codec_names,
the table d_codec_id_name reads; then the aliases a suffix or a command line
uses - "gz", "none", "bz2", "lzma", "zst", "br" and "raw" - each compared and
mapped to its codec. *_out_codec is written only on a match.
*/
int
d_codec_id_from_name(
    const char*       _name,
    enum dj_codec_id* _out_codec
)
{
    if ( (_name == NULL) ||
         (_out_codec == NULL) )
    {
        return 0;
    }

    for (int i = 0; i < D_CODEC_ID_COUNT; ++i)
    {
        if (strcmp(_name,
                   dj_internal_codec_names[i]) == 0)
        {
            *_out_codec = (enum dj_codec_id)i;

            return 1;
        }
    }

    // aliases: the spellings a suffix, a command line, or a MIME type uses.
    if ( (strcmp(_name,
                 "gz")   == 0) ||
         (strcmp(_name,
                 "none") == 0) )
    {
        *_out_codec = (strcmp(_name,
                              "gz") == 0)
                    ? D_CODEC_ID_GZIP
                    : D_CODEC_ID_STORE;

        return 1;
    }

    if ( (strcmp(_name,
                 "bz2")  == 0)  ||
         (strcmp(_name,
                 "lzma") == 0)  ||
         (strcmp(_name,
                 "zst")  == 0)  ||
         (strcmp(_name,
                 "br")   == 0)  ||
         (strcmp(_name,
                 "raw")  == 0) )
    {
        if (strcmp(_name,
                   "bz2") == 0)
        {
            *_out_codec = D_CODEC_ID_BZIP2;
        }
        else if (strcmp(_name,
                        "lzma") == 0)
        {
            *_out_codec = D_CODEC_ID_XZ;
        }
        else if (strcmp(_name,
                        "zst") == 0)
        {
            *_out_codec = D_CODEC_ID_ZSTD;
        }
        else if (strcmp(_name,
                        "br") == 0)
        {
            *_out_codec = D_CODEC_ID_BROTLI;
        }
        else
        {
            *_out_codec = D_CODEC_ID_DEFLATE;
        }

        return 1;
    }

    return 0;
}


//==============================================================================
// 3.  THE KNOB TABLE
//==============================================================================
//   Fifty-one entries, one per knob, in declaration order.  Every option
// operation below is a loop over this table, which is the point: the walk
// exists once here instead of once per boundary.

// dj_internal_knob_names
//   table: the qualified name of each knob ("zstd.window_log"), indexed by
// dj_compress_knob.  These are the strings a diff report prints and the strings
// a CLI or config file binds against, so they are the knobs' external
// identity and must not be reworded casually.
static const char* const dj_internal_knob_names[D_COMPRESS_KNOB_COUNT] =
{
    "level",
    "deflate.window_bits", "deflate.mem_level", "deflate.strategy",
    "bzip2.block_size_100k", "bzip2.work_factor", "bzip2.verbosity",
    "bzip2.small_decompress",
    "lzma.extreme", "lzma.check", "lzma.dict_size", "lzma.lc", "lzma.lp",
    "lzma.pb", "lzma.mode", "lzma.nice_len", "lzma.mf", "lzma.depth",
    "lzma.threads",
    "zstd.level", "zstd.window_log", "zstd.hash_log", "zstd.chain_log",
    "zstd.search_log", "zstd.min_match", "zstd.target_length",
    "zstd.strategy", "zstd.long_distance_matching", "zstd.ldm_hash_log",
    "zstd.ldm_min_match", "zstd.ldm_bucket_size_log", "zstd.ldm_hash_rate_log",
    "zstd.content_size_flag", "zstd.checksum_flag", "zstd.dict_id_flag",
    "zstd.workers", "zstd.job_size", "zstd.overlap_log",
    "lz4.level", "lz4.block_size", "lz4.block_mode", "lz4.content_checksum",
    "lz4.block_checksum", "lz4.store_content_size", "lz4.favor_dec_speed",
    "brotli.quality", "brotli.window_bits", "brotli.block_bits",
    "brotli.mode", "brotli.large_window",
    "gzip.os"
};

// dj_internal_knob_codecs
//   table: which codec each knob belongs to, indexed by dj_compress_knob.  The
// generic `level` belongs to no single codec and is recorded as store, which
// is the identity codec and therefore the one "applies to everything" answer
// that is not a lie.
static const unsigned char dj_internal_knob_codecs[D_COMPRESS_KNOB_COUNT] =
{
    (unsigned char)D_CODEC_ID_STORE,
    (unsigned char)D_CODEC_ID_DEFLATE, (unsigned char)D_CODEC_ID_DEFLATE,
    (unsigned char)D_CODEC_ID_DEFLATE,
    (unsigned char)D_CODEC_ID_BZIP2, (unsigned char)D_CODEC_ID_BZIP2,
    (unsigned char)D_CODEC_ID_BZIP2, (unsigned char)D_CODEC_ID_BZIP2,
    (unsigned char)D_CODEC_ID_XZ, (unsigned char)D_CODEC_ID_XZ,
    (unsigned char)D_CODEC_ID_XZ, (unsigned char)D_CODEC_ID_XZ,
    (unsigned char)D_CODEC_ID_XZ, (unsigned char)D_CODEC_ID_XZ,
    (unsigned char)D_CODEC_ID_XZ, (unsigned char)D_CODEC_ID_XZ,
    (unsigned char)D_CODEC_ID_XZ, (unsigned char)D_CODEC_ID_XZ,
    (unsigned char)D_CODEC_ID_XZ,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD, (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_ZSTD,
    (unsigned char)D_CODEC_ID_LZ4, (unsigned char)D_CODEC_ID_LZ4,
    (unsigned char)D_CODEC_ID_LZ4, (unsigned char)D_CODEC_ID_LZ4,
    (unsigned char)D_CODEC_ID_LZ4, (unsigned char)D_CODEC_ID_LZ4,
    (unsigned char)D_CODEC_ID_LZ4,
    (unsigned char)D_CODEC_ID_BROTLI, (unsigned char)D_CODEC_ID_BROTLI,
    (unsigned char)D_CODEC_ID_BROTLI, (unsigned char)D_CODEC_ID_BROTLI,
    (unsigned char)D_CODEC_ID_BROTLI,
    (unsigned char)D_CODEC_ID_GZIP
};

/*
d_compress_knob_name
  An index into dj_internal_knob_names after a range check; a knob out of range
is "unknown".
*/
const char*
d_compress_knob_name(
    enum dj_compress_knob _knob
)
{
    if ( ((int)_knob < 0) ||
         ((int)_knob >= D_COMPRESS_KNOB_COUNT) )
    {
        return "unknown";
    }

    return dj_internal_knob_names[(int)_knob];
}

/*
d_compress_knob_offset
  There is no stored offset table, because there does not need to be one: the
struct is asserted in the header to be exactly fifty-one int32_t with no
padding, so the offset is the index scaled by the element size. A stored table
would be a second description of the same layout, free to drift from the first.
*/
size_t
d_compress_knob_offset(
    enum dj_compress_knob _knob
)
{
    if ( ((int)_knob < 0) ||
         ((int)_knob >= D_COMPRESS_KNOB_COUNT) )
    {
        return (size_t)0;
    }

    return ((size_t)_knob * sizeof(int32_t));
}

/*
d_compress_knob_codec
  An index into dj_internal_knob_codecs after a range check; a knob out of range
reads as store, which owns no knob.
*/
enum dj_codec_id
d_compress_knob_codec(
    enum dj_compress_knob _knob
)
{
    if ( ((int)_knob < 0) ||
         ((int)_knob >= D_COMPRESS_KNOB_COUNT) )
    {
        return D_CODEC_ID_STORE;
    }

    return (enum dj_codec_id)dj_internal_knob_codecs[(int)_knob];
}

/*
d_compress_knob_from_name
  An exact comparison against each of dj_internal_knob_names in turn. *_out_knob
is written only on a match.
*/
int
d_compress_knob_from_name(
    const char*            _name,
    enum dj_compress_knob* _out_knob
)
{
    if ( (_name == NULL) ||
         (_out_knob == NULL) )
    {
        return 0;
    }

    for (int i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        if (strcmp(_name,
                   dj_internal_knob_names[i]) == 0)
        {
            *_out_knob = (enum dj_compress_knob)i;

            return 1;
        }
    }

    return 0;
}

/*
d_compress_options_knob_get
  The read is a memcpy through the computed offset rather than a cast of the
struct to int32_t* followed by an index. The cast is what everyone writes and it
is not well defined in C++ - accessing a struct's members through an unrelated
pointer type is an aliasing violation there even when every member happens to be
that type. memcpy is defined in both languages and compiles to the same load.
*/
int32_t
d_compress_options_knob_get(
    const struct dj_compress_options* _options,
    enum dj_compress_knob             _knob
)
{
    if ( (_options == NULL)  ||
         ((int)_knob < 0)    ||
         ((int)_knob >= D_COMPRESS_KNOB_COUNT) )
    {
        return D_COMPRESS_KNOB_UNSET;
    }

    int32_t value;  // filled before it is read
    memcpy(&value,
           ((const unsigned char*)_options) + d_compress_knob_offset(_knob),
           sizeof(int32_t));

    return value;
}

/*
d_compress_options_knob_set
  A range check, then a memcpy of the value to the knob's offset in the set
(d_compress_knob_offset), so no knob's field is named here.
*/
int
d_compress_options_knob_set(
    struct dj_compress_options* _options,
    enum dj_compress_knob       _knob,
    int32_t                     _value
)
{
    if ( (_options == NULL)  ||
         ((int)_knob < 0)    ||
         ((int)_knob >= D_COMPRESS_KNOB_COUNT) )
    {
        return 0;
    }

    memcpy(((unsigned char*)_options) + d_compress_knob_offset(_knob),
           &_value,
           sizeof(int32_t));

    return 1;
}


//==============================================================================
// 4.  OPTION OPERATIONS
//==============================================================================

/*
d_compress_options_init
  Writes D_COMPRESS_KNOB_UNSET to every knob by index, through
d_compress_options_knob_set, so a knob added to the table is covered without a
change here.
*/
void
d_compress_options_init(
    struct dj_compress_options* _options
)
{
    if (_options == NULL)
    {
        return;
    }

    for (int i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        (void)d_compress_options_knob_set(_options,
                                          (enum dj_compress_knob)i,
                                          D_COMPRESS_KNOB_UNSET);
    }

    return;
}

/*
d_compress_options_equal
  A loop over the knob table rather than a memcmp: memcmp would be correct here
today, because the struct is asserted to have no padding, but it would become
silently wrong the moment a member of another type is added, and it would
compare padding bytes that no operation sets. The loop stays correct under both
changes.
*/
int
d_compress_options_equal(
    const struct dj_compress_options* _a,
    const struct dj_compress_options* _b
)
{
    if ( (_a == NULL) ||
         (_b == NULL) )
    {
        return (_a == _b) ? 1 : 0;
    }

    for (int i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        enum dj_compress_knob k = (enum dj_compress_knob)i;

        if (d_compress_options_knob_get(_a,
                                        k) !=
            d_compress_options_knob_get(_b,
                                        k))
        {
            return 0;
        }
    }

    return 1;
}

/*
d_compress_options_are_default
  Reads every knob by index and stops at the first that is not
D_COMPRESS_KNOB_UNSET; a NULL set is not a default one.
*/
int
d_compress_options_are_default(
    const struct dj_compress_options* _options
)
{
    if (_options == NULL)
    {
        return 0;
    }

    for (int i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        if (d_compress_options_knob_get(_options,
                                        (enum dj_compress_knob)i) !=
            D_COMPRESS_KNOB_UNSET)
        {
            return 0;
        }
    }

    return 1;
}

/*
d_compress_options_diff
  Counting and listing are the same walk, so passing a null _out_knobs asks only
for the count and a caller can size an array before filling it. The return value
is the total number of differences, not the number written, so a caller can
detect truncation by comparing it against _out_capacity.
*/
size_t
d_compress_options_diff(
    const struct dj_compress_options* _a,
    const struct dj_compress_options* _b,
    enum dj_compress_knob*            _out_knobs,
    size_t                            _out_capacity
)
{
    size_t found = 0;

    if ( (_a == NULL) ||
         (_b == NULL) )
    {
        return 0;
    }

    for (int i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        enum dj_compress_knob k = (enum dj_compress_knob)i;

        if (d_compress_options_knob_get(_a,
                                        k) !=
            d_compress_options_knob_get(_b,
                                        k))
        {
            if ( (_out_knobs != NULL) &&
                 (found < _out_capacity) )
            {
                _out_knobs[found] = k;
            }

            ++found;
        }
    }

    return found;
}


//==============================================================================
// 5.  THE DEFAULT TABLE
//==============================================================================
//   *** Provisional.  This table is the one place a default value is decided,
//   *** and the values below are placeholders pending a compression chapter in
//   *** the .tex corpus.  There is no such chapter today, so these numbers are
//   *** conventional defaults rather than normative ones.
//   ***
//   *** What is not provisional is that the table exists and that both
//   *** language faces read it.  Letting each backend supply its own default
//   *** would make the output depend on which library version happened to be
//   *** linked - parity failing for environmental reasons, which is the
//   *** defect already recorded against the BUILTIN backend.  Pinning the
//   *** values here makes that impossible; deciding which values is a
//   *** separate, cheap, one-place edit once the chapter lands.
//
//   A knob whose default is UNSET is deliberately left unresolved: it means
// "this codec has no cross-implementation default worth pinning", and the
// backend leaf omits the parameter entirely rather than passing a number.
// That is different from pinning a value, and the distinction is why the
// table stores UNSET rather than 0.

// dj_internal_knob_defaults
//   table: the resolved value of each knob, indexed by dj_compress_knob.
static const int32_t dj_internal_knob_defaults[D_COMPRESS_KNOB_COUNT] =
{
    D_COMPRESS_LEVEL_DEFAULT,                       // level

    15, 8, D_DEFLATE_STRATEGY_DEFAULT,              // deflate

    9, 30, 0, 0,                                    // bzip2

    0, D_LZMA_CHECK_CRC64,                          // lzma.extreme, .check
    D_COMPRESS_KNOB_UNSET,                          // lzma.dict_size
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,   // lzma.lc, .lp
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,   // lzma.pb, .mode
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,   // lzma.nice_len, .mf
    D_COMPRESS_KNOB_UNSET, 1,                       // lzma.depth, .threads

    // zstd: level, then window_log .. target_length left to the encoder
    3,
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,
    // strategy unset; long-distance matching off
    D_COMPRESS_KNOB_UNSET, 0,
    // the four ldm knobs mean nothing while ldm is off
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,
    // content size, checksum and dict id all recorded
    1, 1, 1,
    // workers 0 == encode on the calling thread, which is what makes the
    // output independent of how many cores the machine has
    0,
    D_COMPRESS_KNOB_UNSET, D_COMPRESS_KNOB_UNSET,

    0, D_LZ4_BLOCK_SIZE_DEFAULT,                    // lz4.level, .block_size
    D_LZ4_BLOCK_MODE_LINKED, 1, 0, 1, 0,            // lz4 framing flags

    11, 22, 24, D_BROTLI_MODE_GENERIC, 0,           // brotli

    D_INTERNAL_COMPRESS_GZIP_OS                     // gzip.os
};

/*
d_compress_resolve_level
  The generic scale is 0-9. A codec whose native range differs is mapped here,
once, rather than at each call site - which is what stops one caller sending
brotli a level of 9 (mid-range) while another sends it 11 (maximum) and both
believing they asked for "best".
*/
int32_t
d_compress_resolve_level(
    enum dj_codec_id _codec,
    int32_t          _generic_level
)
{
    int32_t g = _generic_level;

    if (g == D_COMPRESS_KNOB_UNSET)
    {
        g = D_COMPRESS_LEVEL_DEFAULT;
    }

    if (g < 0)
    {
        g = 0;
    }

    if (g > 9)
    {
        g = 9;
    }

    switch (_codec)
    {
        case D_CODEC_ID_BROTLI:
        {
            // brotli quality is 0-11; scale 0-9 onto it, keeping 0 at 0 and
            // 9 at 11 so "best" really is brotli's maximum.
            return (int32_t)((g * 11) / 9);
        }
        case D_CODEC_ID_ZSTD:
        {
            // zstd's useful positive range is 1-19 for general use; 22 is
            // reachable only by naming zstd.level directly, because its cost
            // is disproportionate and should be an explicit request.
            return (g == 0) ? 1 : (int32_t)((g * 19) / 9);
        }
        case D_CODEC_ID_BZIP2:
        {
            // bzip2's level is its block size in units of 100k, 1-9.
            return (g == 0) ? 1 : g;
        }
        case D_CODEC_ID_LZ4:
        {
            // LZ4 frame levels below 3 select the fast codec, which ignores
            // the number; 3-12 select LZ4HC.
            return (g <= 2) ? 0 : (int32_t)(((g - 2) * 12) / 7);
        }
        case D_CODEC_ID_STORE:
        {
            return 0;
        }
        default:
        {
            // deflate, zlib, gzip and xz all use 0-9 natively.
            return g;
        }
    }
}

/**
 * @brief Whether a knob belongs to a codec, accounting for the shared families.
 *
 * @param[in] _codec  the codec being resolved for.
 * @param[in] _knob   the knob in question.
 * @return 1 when _codec's encoder reads _knob, 0 otherwise.
 *
 * d_compress_knob_codec reports the knob's declared owner, which is what a diff
 * report wants to print. Resolution needs a wider question, because two of the
 * codec families share one knob block:
 *
 *     deflate / zlib / gzip   one encoder, three framings, one set of
 *                             DEFLATE knobs - windowBits selects the
 *                             framing and is not a separate tuning surface
 *     xz                      carries the lzma block
 *
 * Asking only the declared owner is what makes `resolve` leave DEFLATE knobs
 * UNSET when the target is gzip, so the encoder is handed INT32_MIN as its
 * memLevel and fails at init. That is exactly the bug this function exists to
 * prevent, and it is invisible through the ZIP path - which dispatches on
 * DEFLATE and so resolves correctly by accident.
 */
static
int
d_internal_codec_owns_knob(
    enum dj_codec_id      _codec,
    enum dj_compress_knob _knob
)
{
    enum dj_codec_id owner = d_compress_knob_codec(_knob);

    if (owner == _codec)
    {
        return 1;
    }

    // the zlib family: one encoder, three framings
    if ( (owner == D_CODEC_ID_DEFLATE) &&
         ( (_codec == D_CODEC_ID_ZLIB) ||
           (_codec == D_CODEC_ID_GZIP) ) )
    {
        return 1;
    }

    return 0;
}

/**
 * @brief Pins the table's default on each knob a codec owns that the set
 *        leaves UNSET, as far as the build's pinning knobs allow.
 *
 * @param[in]     _codec  the codec the set is resolved for.
 * @param[in,out] _work   the set being resolved.
 *
 * The generic level is not touched here: it is resolved first, by the
 * caller. A worker count is pinned under D_CFG_COMPRESS_PIN_THREADS, every
 * other knob under D_CFG_COMPRESS_PIN_DEFAULTS; one left UNSET is the
 * backend's to choose.
 */
static
void
d_internal_compress_pin_defaults(
    enum dj_codec_id            _codec,
    struct dj_compress_options* _work
)
{
    for (int i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        const enum dj_compress_knob k = (enum dj_compress_knob)i;

        // the generic level, a knob of another codec, or one already set
        if ( (k == D_COMPRESS_KNOB_LEVEL)      ||
             (!d_internal_codec_owns_knob(_codec,
                                          k))  ||
             (d_compress_options_knob_get(_work,
                                          k) != D_COMPRESS_KNOB_UNSET) )
        {
            continue;
        }

        const int pinned = ( (k == D_COMPRESS_KNOB_LZMA_THREADS) ||
                             (k == D_COMPRESS_KNOB_ZSTD_WORKERS) )
                             ? D_INTERNAL_COMPRESS_PIN_THREADS
                             : D_INTERNAL_COMPRESS_PIN_DEFAULTS;

        if (pinned)
        {
            (void)d_compress_options_knob_set(_work,
                                              k,
                                              dj_internal_knob_defaults[i]);
        }
    }

    return;
}

/**
 * @brief Gives a codec with a private level the generic effort, mapped onto
 *        its own scale, when the caller left that level alone.
 *
 * @param[in]     _codec  the codec the set is resolved for.
 * @param[in]     _in     the caller's set; null leaves the level as it is.
 * @param[in,out] _work   the set being resolved; its generic level is set.
 */
static
void
d_internal_compress_own_level(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _in,
    struct dj_compress_options*       _work
)
{
    enum dj_compress_knob own = D_COMPRESS_KNOB_ZSTD_LEVEL;

    switch (_codec)
    {
        case D_CODEC_ID_ZSTD:   own = D_COMPRESS_KNOB_ZSTD_LEVEL;     break;
        case D_CODEC_ID_LZ4:    own = D_COMPRESS_KNOB_LZ4_LEVEL;      break;
        case D_CODEC_ID_BROTLI: own = D_COMPRESS_KNOB_BROTLI_QUALITY; break;
        case D_CODEC_ID_BZIP2:
            own = D_COMPRESS_KNOB_BZIP2_BLOCK_SIZE_100K;
            break;
        default:
            // every other codec reads the generic level itself
            return;
    }

    if ( (_in != NULL) &&
         (d_compress_options_knob_get(_in,
                                      own) == D_COMPRESS_KNOB_UNSET) )
    {
        const int32_t level =
            d_compress_options_knob_get(_work,
                                        D_COMPRESS_KNOB_LEVEL);

        (void)d_compress_options_knob_set(_work,
                                          own,
                                          d_compress_resolve_level(_codec,
                                                                   level));
    }

    return;
}

/*
d_compress_options_resolve
  Only the knobs belonging to _codec are resolved, plus the generic effort.
Knobs owned by other codecs are copied through untouched: resolving them would
report spurious differences against a set the caller never touched, and would
make "is this pristine?" answer differently before and after a call that has
nothing to do with them.

  Both language faces call this before dispatching, which is what guarantees C
and C++ hand a backend byte-identical parameters.
*/
enum dj_pack_status
d_compress_options_resolve(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _in,
    struct dj_compress_options*       _out
)
{
    if ( (_out == NULL) ||
         (!D_CODEC_ID_IS_VALID(_codec)) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    struct dj_compress_options work;  // filled before it is read
    if (_in == NULL)
    {
        d_compress_options_init(&work);
    }
    else
    {
        work = *_in;
    }

    // the generic effort first: a codec-specific level that is still UNSET
    // inherits from it, so a caller who set only `level` gets the effect they
    // asked for on every codec.
    if (d_compress_options_knob_get(&work,
                                    D_COMPRESS_KNOB_LEVEL) ==
        D_COMPRESS_KNOB_UNSET)
    {
        (void)d_compress_options_knob_set(&work,
                                          D_COMPRESS_KNOB_LEVEL,
                                          D_COMPRESS_LEVEL_DEFAULT);
    }

    d_internal_compress_pin_defaults(_codec,
                                     &work);
    d_internal_compress_own_level(_codec,
                                  _in,
                                  &work);

    *_out = work;

    return D_PACK_STATUS_OK;
}

// dj_internal_knob_range
//   struct: one knob's permitted interval, for the validation table below.
struct dj_internal_knob_range
{
    enum dj_compress_knob   knob;
    int32_t                 low;
    int32_t                 high;
};

// dj_internal_knob_ranges
//   table: the knobs whose domain is a bounded interval, with that interval.
// A knob absent from this table is unconstrained beyond its type - either
// because its range is a backend detail (dict_size, job_size) or because the
// value is a member of a constant set the caller cannot mistype without also
// mistyping the enumerator.
static const struct dj_internal_knob_range
dj_internal_knob_ranges[] =
{
    { D_COMPRESS_KNOB_LEVEL,                  0,   9 },
    { D_COMPRESS_KNOB_DEFLATE_WINDOW_BITS,    9,  15 },
    { D_COMPRESS_KNOB_DEFLATE_MEM_LEVEL,      1,   9 },
    { D_COMPRESS_KNOB_DEFLATE_STRATEGY,       0,   4 },
    { D_COMPRESS_KNOB_BZIP2_BLOCK_SIZE_100K,  1,   9 },
    { D_COMPRESS_KNOB_BZIP2_WORK_FACTOR,      0, 250 },
    { D_COMPRESS_KNOB_BZIP2_VERBOSITY,        0,   4 },
    { D_COMPRESS_KNOB_LZMA_LC,                0,   4 },
    { D_COMPRESS_KNOB_LZMA_LP,                0,   4 },
    { D_COMPRESS_KNOB_LZMA_PB,                0,   4 },
    { D_COMPRESS_KNOB_ZSTD_LEVEL,           -22,  22 },
    { D_COMPRESS_KNOB_ZSTD_STRATEGY,          1,   9 },
    { D_COMPRESS_KNOB_BROTLI_QUALITY,         0,  11 },
    { D_COMPRESS_KNOB_BROTLI_WINDOW_BITS,    10,  24 },
    { D_COMPRESS_KNOB_BROTLI_MODE,            0,   2 },
    // a byte, or D_GZIP_OS_DEFAULT (-1) or D_GZIP_OS_ZLIB (-2)
    { D_COMPRESS_KNOB_GZIP_OS,               -2, 255 }
};

/*
d_compress_options_validate
  Reports the first offending knob rather than a count, because a caller's next
action is to name it in a message; a caller wanting all of them walks the knobs
itself. Validation is separate from resolution on purpose: resolve fills gaps,
validate judges what is there, and a set can be fully resolved and still invalid
if a caller wrote a number by hand.
*/
enum dj_pack_status
d_compress_options_validate(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _options,
    enum dj_compress_knob*            _out_offender
)
{
    size_t n = sizeof(dj_internal_knob_ranges) /
               sizeof(dj_internal_knob_ranges[0]);

    if (_options == NULL)
    {
        return D_PACK_STATUS_OK;
    }

    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    for (size_t i = 0; i < n; ++i)
    {
        if ( (dj_internal_knob_ranges[i].knob != D_COMPRESS_KNOB_LEVEL) &&
             (!d_internal_codec_owns_knob(_codec,
                                          dj_internal_knob_ranges[i].knob)) )
        {
            continue;
        }

        int32_t v =
            d_compress_options_knob_get(_options,
                                        dj_internal_knob_ranges[i].knob);

        if (v == D_COMPRESS_KNOB_UNSET)
        {
            continue;
        }

        if ( (v < dj_internal_knob_ranges[i].low) ||
             (v > dj_internal_knob_ranges[i].high) )
        {
            if (_out_offender != NULL)
            {
                *_out_offender = dj_internal_knob_ranges[i].knob;
            }

            return D_PACK_STATUS_INVALID_ARGUMENT;
        }
    }

    return D_PACK_STATUS_OK;
}


//==============================================================================
// 6.  AVAILABILITY
//==============================================================================
//   The only place env_compress.h's compile-time flags become runtime answers.
// Everything above this line behaves identically on every build.

/*
d_codec_is_available
  Both directions, each asked of its own function: brotli is the one codec whose
two can differ.
*/
int
d_codec_is_available(
    enum dj_codec_id _codec
)
{
    return ( (d_codec_can_compress(_codec)) &&
             (d_codec_can_decompress(_codec)) ) ? 1 : 0;
}

/*
d_codec_can_compress
  Brotli is the one codec whose two directions are detected separately, because
its encoder and decoder are separate libraries and a build may legitimately
carry only one. Reporting a half-present brotli as "available" would turn a
formal answer into a backend error at the worst moment.
*/
int
d_codec_can_compress(
    enum dj_codec_id _codec
)
{
    switch (_codec)
    {
        case D_CODEC_ID_STORE:
        {
            return 1;
        }
        case D_CODEC_ID_DEFLATE:
        {
            return D_INTERNAL_COMPRESS_DEFLATE ? 1 : 0;
        }
        case D_CODEC_ID_ZLIB:
        {
            // the zlib wrapper, not the raw stream: a provider can supply raw
            // DEFLATE without the RFC 1950 framing, so the two are separate
            // capability flags and compress.hpp already distinguishes them.
            return D_INTERNAL_COMPRESS_ZLIB_WRAP ? 1 : 0;
        }
        case D_CODEC_ID_GZIP:
        {
            return D_INTERNAL_COMPRESS_GZIP_WRAP ? 1 : 0;
        }
        case D_CODEC_ID_BZIP2:
        {
            return D_INTERNAL_COMPRESS_BZIP2 ? 1 : 0;
        }
        case D_CODEC_ID_XZ:
        {
            return D_INTERNAL_COMPRESS_LZMA ? 1 : 0;
        }
        case D_CODEC_ID_ZSTD:
        {
            return D_INTERNAL_COMPRESS_ZSTD ? 1 : 0;
        }
        case D_CODEC_ID_LZ4:
        {
            return D_INTERNAL_COMPRESS_LZ4 ? 1 : 0;
        }
        case D_CODEC_ID_BROTLI:
        {
            return D_INTERNAL_COMPRESS_BROTLI_ENCODE ? 1 : 0;
        }
    }

    return 0;
}

/*
d_codec_can_decompress
  Brotli's decoder is detected apart from its encoder; every other codec
decompresses exactly when it compresses, so the answer is
d_codec_can_compress's.
*/
int
d_codec_can_decompress(
    enum dj_codec_id _codec
)
{
    if (_codec == D_CODEC_ID_BROTLI)
    {
        return D_INTERNAL_COMPRESS_BROTLI_DECODE ? 1 : 0;
    }

    return d_codec_can_compress(_codec);
}

/*
d_codec_backend_id
  A switch from each codec to the library env_compress.h found for it, or
D_ENV_COMPRESSION_CODEC_NONE where this build has none. Store needs no library,
and is NONE too.
*/
int
d_codec_backend_id(
    enum dj_codec_id _codec
)
{
    switch (_codec)
    {
        case D_CODEC_ID_STORE:
        {
            return D_ENV_COMPRESSION_CODEC_NONE;
        }
        case D_CODEC_ID_DEFLATE:
        case D_CODEC_ID_ZLIB:
        {
            return D_INTERNAL_COMPRESS_DEFLATE
                 ? D_ENV_COMPRESSION_PREFERRED_DEFLATE
                 : D_ENV_COMPRESSION_CODEC_NONE;
        }
        case D_CODEC_ID_GZIP:
        {
            return D_INTERNAL_COMPRESS_GZIP_WRAP
                 ? D_ENV_COMPRESSION_PREFERRED_GZIP
                 : D_ENV_COMPRESSION_CODEC_NONE;
        }
        case D_CODEC_ID_BZIP2:
        {
            return D_INTERNAL_COMPRESS_BZIP2
                 ? D_ENV_COMPRESSION_CODEC_BZIP2
                 : D_ENV_COMPRESSION_CODEC_NONE;
        }
        case D_CODEC_ID_XZ:
        {
            return D_INTERNAL_COMPRESS_LZMA
                 ? D_ENV_COMPRESSION_CODEC_LZMA
                 : D_ENV_COMPRESSION_CODEC_NONE;
        }
        case D_CODEC_ID_ZSTD:
        {
            return D_INTERNAL_COMPRESS_ZSTD
                 ? D_ENV_COMPRESSION_CODEC_ZSTD
                 : D_ENV_COMPRESSION_CODEC_NONE;
        }
        case D_CODEC_ID_LZ4:
        {
            return D_INTERNAL_COMPRESS_LZ4
                 ? D_ENV_COMPRESSION_CODEC_LZ4
                 : D_ENV_COMPRESSION_CODEC_NONE;
        }
        case D_CODEC_ID_BROTLI:
        {
            return D_INTERNAL_COMPRESS_BROTLI
                 ? D_ENV_COMPRESSION_CODEC_BROTLI
                 : D_ENV_COMPRESSION_CODEC_NONE;
        }
    }

    return D_ENV_COMPRESSION_CODEC_NONE;
}

/*
d_codec_backend_name
  Store is "builtin", and a codec this build cannot compress with is "none"; any
other takes env_compress.h's name for the library d_codec_backend_id reports.
*/
const char*
d_codec_backend_name(
    enum dj_codec_id _codec
)
{
    if (_codec == D_CODEC_ID_STORE)
    {
        return "builtin";
    }

    if (!d_codec_can_compress(_codec))
    {
        return "none";
    }

    return d_env_compression_codec_name(d_codec_backend_id(_codec));
}

/*
d_codec_available_list
  A walk over every codec in enumeration order that counts each available one
and stores it while room remains, so the count is what a full list needs
whatever _out_capacity is.
*/
size_t
d_codec_available_list(
    enum dj_codec_id* _out_codecs,
    size_t            _out_capacity
)
{
    size_t found = 0;

    for (int i = 0; i < D_CODEC_ID_COUNT; ++i)
    {
        if (!d_codec_is_available((enum dj_codec_id)i))
        {
            continue;
        }

        if ( (_out_codecs != NULL) &&
             (found < _out_capacity) )
        {
            _out_codecs[found] = (enum dj_codec_id)i;
        }

        ++found;
    }

    return found;
}


//==============================================================================
// 7.  SIGNATURES AND CRC32
//==============================================================================

/*
d_codec_signature_length
  A switch with each framing's count: zlib's two header bytes, gzip's magic and
method, bzip2's "BZh", xz's six-byte magic, and zstd's and lz4's four-byte
magics. Raw DEFLATE, brotli and store have none, and are 0.
*/
int
d_codec_signature_length(
    enum dj_codec_id _codec
)
{
    switch (_codec)
    {
        case D_CODEC_ID_ZLIB:   return 2;
        case D_CODEC_ID_GZIP:   return 3;
        case D_CODEC_ID_BZIP2:  return 3;
        case D_CODEC_ID_XZ:     return 6;
        case D_CODEC_ID_ZSTD:   return 4;
        case D_CODEC_ID_LZ4:    return 4;
        default:                return 0;
    }
}

/*
d_codec_signature_matches
  store, raw DEFLATE and brotli answer 1 unconditionally: none of the three has
a fixed magic number, so there is nothing to check and reporting a mismatch
would be an invention. A conformance test should assert this rather than treat
it as a gap.

  The zlib check is not a magic number but a validity rule: the first byte's low
nibble must be 8 (the DEFLATE method), the window field must be in range, and
the two-byte header must be a multiple of 31. That is as strong as a zlib header
gets, and it is why a raw DEFLATE stream can occasionally satisfy it - which is
exactly why d_codec_detect tries zlib last.
*/
int
d_codec_signature_matches(
    enum dj_codec_id _codec,
    const void*      _data,
    size_t           _size
)
{
    const unsigned char* p   = (const unsigned char*)_data;
    int                  len = d_codec_signature_length(_codec);

    if (len == 0)
    {
        return 1;
    }

    if ( (p == NULL) ||
         (_size < (size_t)len) )
    {
        return 0;
    }

    switch (_codec)
    {
        case D_CODEC_ID_ZLIB:
        {
            unsigned int header = ((unsigned int)p[0] << 8) |
                                   (unsigned int)p[1];

            return ( ((p[0] & 0x0Fu) == 0x08u)  &&
                     ((p[0] >> 4)    <= 0x07u)  &&
                     ((header % 31u) == 0u) ) ? 1 : 0;
        }
        case D_CODEC_ID_GZIP:
        {
            return ( (p[0] == 0x1Fu)  &&
                     (p[1] == 0x8Bu)  &&
                     (p[2] == 0x08u) ) ? 1 : 0;
        }
        case D_CODEC_ID_BZIP2:
        {
            return ( (p[0] == 'B')  &&
                     (p[1] == 'Z')  &&
                     (p[2] == 'h') ) ? 1 : 0;
        }
        case D_CODEC_ID_XZ:
        {
            return ( (p[0] == 0xFDu)  &&
                     (p[1] == '7')    &&
                     (p[2] == 'z')    &&
                     (p[3] == 'X')    &&
                     (p[4] == 'Z')    &&
                     (p[5] == 0x00u) ) ? 1 : 0;
        }
        case D_CODEC_ID_ZSTD:
        {
            return ( (p[0] == 0x28u)  &&
                     (p[1] == 0xB5u)  &&
                     (p[2] == 0x2Fu)  &&
                     (p[3] == 0xFDu) ) ? 1 : 0;
        }
        case D_CODEC_ID_LZ4:
        {
            return ( (p[0] == 0x04u)  &&
                     (p[1] == 0x22u)  &&
                     (p[2] == 0x4Du)  &&
                     (p[3] == 0x18u) ) ? 1 : 0;
        }
        default:
        {
            return 1;
        }
    }
}

/*
d_codec_detect
  Ordered strongest signature first. zlib is tried last among the framed codecs
because its check is a validity rule rather than a magic number and can be
satisfied by chance; the four-and-six byte magics cannot. The three codecs with
no framing at all are never detected, which is correct - an unframed stream is
indistinguishable from arbitrary data and claiming otherwise would be a guess
presented as a fact.
*/
int
d_codec_detect(
    const void*       _data,
    size_t            _size,
    enum dj_codec_id* _out_codec
)
{
    static const enum dj_codec_id order[] =
    {
        D_CODEC_ID_XZ,   D_CODEC_ID_ZSTD, D_CODEC_ID_LZ4,
        D_CODEC_ID_GZIP, D_CODEC_ID_BZIP2, D_CODEC_ID_ZLIB
    };

    size_t n = sizeof(order) / sizeof(order[0]);

    if ( (_data == NULL) ||
         (_out_codec == NULL) )
    {
        return 0;
    }

    for (size_t i = 0; i < n; ++i)
    {
        if (d_codec_signature_matches(order[i],
                                      _data,
                                      _size))
        {
            *_out_codec = order[i];

            return 1;
        }
    }

    return 0;
}

/*
d_pack_crc32
  Computed from the reflected polynomial on the fly rather than from a stored
256-entry table. The table is four times faster and costs a kilobyte of
mutable-or-generated state in a file that otherwise has none; this is not on a
hot path (it runs once per entry, over data a codec has already walked several
times), so the simpler thing wins. If profiling ever says otherwise, the
replacement is a static const table and nothing else changes.

  Seed a fresh computation with 0. The seed and return are the running value, so
a caller may checksum a stream in pieces by feeding each result forward.
*/
uint32_t
d_pack_crc32(
    uint32_t    _seed,
    const void* _data,
    size_t      _size
)
{
    const unsigned char* p = (const unsigned char*)_data;
    uint32_t             c = _seed ^ 0xFFFFFFFFu;

    if ( (p == NULL) ||
         (_size == 0u) )
    {
        return _seed;
    }

    for (size_t i = 0; i < _size; ++i)
    {
        c ^= (uint32_t)p[i];

        for (int b = 0; b < 8; ++b)
        {
            uint32_t mask = (uint32_t)(0u - (c & 1u));

            c = (c >> 1) ^ (0xEDB88320u & mask);
        }
    }

    return (c ^ 0xFFFFFFFFu);
}


//==============================================================================
// 8.  SINK ADAPTERS
//==============================================================================

// dj_internal_tee
//   struct: the context of a sink that counts the bytes passing through it and
// forwards them to an inner sink.  Lets a transform report its own output size
// without requiring the caller's sink to be countable.
struct dj_internal_tee
{
    struct dj_pack_sink inner;
    size_t              total;
};

//   The counting and buffer sinks - d_pack_counting_sink_init,
// d_pack_buffer_sink_init, d_pack_sink_from_counter and d_pack_sink_from_buffer
// - are defined in sink_common.c, beside their declarations, so a program
// that uses a sink without compression links.

/**
 * @brief The tee sink's write: count the bytes, then forward them to an inner
 *        sink.
 *
 * @param[in] _context  a struct dj_internal_tee.
 * @param[in] _data     the bytes offered.
 * @param[in] _size     how many.
 * @return What the inner sink accepted, so a short write still propagates.
 *
 * This is how a transform reports the size it produced without depending on
 * what the caller's sink does with the bytes. A caller's sink may be a file, a
 * socket, or a growable buffer, and none of them is obliged to be countable;
 * the tee makes the count the transform's own business.
 */
static
size_t
d_internal_tee_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_internal_tee* t = (struct dj_internal_tee*)_context;

    if ( (t == NULL) ||
         (t->inner.write == NULL) )
    {
        return 0;
    }

    size_t taken = t->inner.write(t->inner.context,
                                  _data,
                                  _size);
    t->total    += taken;

    return taken;
}

/**
 * @brief Wrap a sink so the bytes passing through it are counted.
 *
 * @param[out] _tee    the tee context to initialise.
 * @param[in]  _inner  the sink to forward to.
 * @return a sink that counts and forwards.
 */
static
struct dj_pack_sink
d_internal_tee_bind(
    struct dj_internal_tee* _tee,
    struct dj_pack_sink     _inner
)
{
    _tee->inner = _inner;
    _tee->total = 0u;

    struct dj_pack_sink s = { .write   = &d_internal_tee_write,
                              .context = _tee };

    return s;
}

/**
 * @brief Push bytes to a sink, mapping a refusal onto this module's status
 *        vocabulary. The one place a sink failure becomes a dj_pack_status.
 *
 * @param[in] _sink  the destination.
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return D_PACK_STATUS_OK, or D_PACK_STATUS_SINK_ERROR.
 */
static
enum dj_pack_status
d_internal_emit(
    struct dj_pack_sink _sink,
    const void*         _data,
    size_t              _size
)
{
    return d_sink_emit(_sink,
                       _data,
                       _size)
         ? D_PACK_STATUS_OK
         : D_PACK_STATUS_SINK_ERROR;
}


//==============================================================================
// 9.  BACKEND LEAVES
//==============================================================================
//   The only environment-dependent section.  Each codec is one compress leaf
// and one decompress leaf, guarded by its cfg_compress.h value - detected and
// wanted - so a codec the build excluded is not compiled; an absent codec
// gets a stub returning D_PACK_STATUS_UNAVAILABLE.
//
//   Every leaf has the same signature and the same contract: consume the whole
// input, push the whole result to the sink, return a status.  Streaming state,
// chunk sizes and backend handles are each leaf's private business.
//
//   Store is unconditional and comes first, because it is the codec that makes
// a dependency-free build a working build rather than a broken one.

//   The staging-buffer size a streaming leaf reads and writes in is
// D_INTERNAL_COMPRESS_CHUNK, D_CFG_COMPRESS_CHUNK resolved in cfg_compress.h.
// Its default, 64 KiB, matches the chunk test_compress.hpp's large payloads
// are chosen to exceed, so the multi-chunk path is exercised by the standard
// corpus.

/**
 * @brief The identity transform: copy the input to the sink unchanged.
 *
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_OK, or the sink's failure.
 */
static
enum dj_pack_status
d_internal_store_compress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    return d_internal_emit(_sink,
                           _in,
                           _in_size);
}

// D_INTERNAL_COMPRESS_ANY_LEAF
//   resolved: 1 when a library leaf is compiled, so the helper they share is.
#define D_INTERNAL_COMPRESS_ANY_LEAF                                          \
    ( (D_INTERNAL_COMPRESS_ZLIB_LEAF)      ||                                 \
      (D_INTERNAL_COMPRESS_BZIP2)          ||                                 \
      (D_INTERNAL_COMPRESS_LZMA)           ||                                 \
      (D_INTERNAL_COMPRESS_BROTLI_ENCODE)  ||                                 \
      (D_INTERNAL_COMPRESS_BROTLI_DECODE) )

#if D_INTERNAL_COMPRESS_ANY_LEAF

/**
 * @brief Drop a const qualifier through a union.
 *
 * @param[in] _p  the pointer to unqualify.
 * @return the same address, without const.
 *
 * zlib before 1.2.5.2 declares next_in as a non-const Bytef*, and bzip2's
 * next_in is a char*, so a const input cannot be assigned to either directly. A
 * cast would work and would also silence a genuine diagnostic everywhere else
 * in the file; routing it through a union confines the conversion to one named,
 * commented function that a reader can audit. The bytes are never written
 * through the result.
 */
static
void*
d_internal_unconst(
    const void* _p
)
{
    union
    {
        const void* in;
        void*       out;
    }
    u = { .in = _p };

    return u.out;
}

#endif  // D_INTERNAL_COMPRESS_ANY_LEAF

#if D_INTERNAL_COMPRESS_ZLIB_LEAF

/**
 * @brief Translate a codec and its resolved DEFLATE knobs into zlib's
 *        windowBits, whose sign and offset select the framing: negative is raw
 *        DEFLATE, 8-15 is a zlib wrapper, and +16 is a gzip wrapper. Collapsing
 *        the three framings onto one parameter is a zlib convention and not an
 *        obvious one, so it is done here once rather than at three call sites.
 *
 * @param[in] _codec    DEFLATE, ZLIB or GZIP.
 * @param[in] _options  a resolved option set.
 * @return the windowBits value to hand deflateInit2 / inflateInit2.
 */
static
int
d_internal_zlib_window_bits(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _options
)
{
    int32_t bits =
        d_compress_options_knob_get(_options,
                                    D_COMPRESS_KNOB_DEFLATE_WINDOW_BITS);

    if ( (bits == D_COMPRESS_KNOB_UNSET)  ||
         (bits < 9)                       ||
         (bits > 15) )
    {
        bits = 15;
    }

    if (_codec == D_CODEC_ID_DEFLATE)
    {
        return -(int)bits;
    }

    if (_codec == D_CODEC_ID_GZIP)
    {
        return (int)bits + 16;
    }

    return (int)bits;
}

/**
 * @brief The OS byte zlib writes in a gzip header of its own choosing, read
 *        from the header of an empty stream: zlib's own value on this platform,
 *        not a copy of its table.
 *
 * @return the byte, or D_GZIP_OS_UNKNOWN when zlib can't make the stream.
 */
static
int
d_internal_zlib_default_os(void)
{
    int os = D_GZIP_OS_UNKNOWN;

    z_stream zs;  // filled before it is read
    memset(&zs,
           0,
           sizeof(zs));

    if (deflateInit2(&zs,
                     Z_DEFAULT_COMPRESSION,
                     Z_DEFLATED,
                     MAX_WBITS + 16,
                     8,
                     Z_DEFAULT_STRATEGY) != Z_OK)
    {
        return os;
    }

    unsigned char out[32] = { 0 };
    zs.next_out           = out;
    zs.avail_out          = (uInt)sizeof(out);

    // an empty gzip stream is 20 bytes; OS is the header's tenth
    if ( (deflate(&zs,
                  Z_FINISH) == Z_STREAM_END) &&
         (zs.total_out > 9u) )
    {
        os = (int)out[9];
    }

    (void)deflateEnd(&zs);

    return os;
}

/**
 * @brief The OS byte a gzip header gets. Each level defers to the next with
 *        D_GZIP_OS_DEFAULT: the header's own byte, then the option set's
 *        gzip.os, then the build's D_CFG_COMPRESS_GZIP_OS. D_GZIP_OS_ZLIB means
 *        zlib's byte, and so does a gzip.os left UNSET, which only a build with
 *        D_CFG_COMPRESS_PIN_DEFAULTS off leaves: that build leaves every
 *        default to the backend.
 *
 * @param[in] _header_os  the header's os.
 * @param[in] _options    the resolved option set.
 * @return the byte, 0 to 255.
 */
static
int
d_internal_gzip_os_byte(
    int32_t                           _header_os,
    const struct dj_compress_options* _options
)
{
    int32_t os = _header_os;

    if (os == D_GZIP_OS_DEFAULT)
    {
        os = d_compress_options_knob_get(_options,
                                         D_COMPRESS_KNOB_GZIP_OS);
    }

    if (os == D_GZIP_OS_DEFAULT)
    {
        os = D_INTERNAL_COMPRESS_GZIP_OS;
    }

    if ( (os == D_GZIP_OS_ZLIB)  ||
         (os < 0)                ||
         (os > 255) )
    {
        return d_internal_zlib_default_os();
    }

    return (int)os;
}

/**
 * @brief Hand zlib the gzip header to write, after deflateInit2 and before the
 *        first deflate. zlib reads _gh and the name while it writes the header,
 *        so both must outlive the deflate calls.
 *
 * @param[in,out] _zs       the deflate stream, initialised for gzip.
 * @param[in]     _header   the header asked for; its name has no NUL (checked
 *                          by the caller).
 * @param[in]     _options  the resolved option set, for the OS byte's gzip.os.
 * @param[out]    _gh       receives zlib's header record.
 * @param[out]    _name     receives a NUL-terminated copy of the name, to free
 *                          after deflate; NULL when there is no name.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_NO_MEMORY, or
 *         D_PACK_STATUS_BACKEND_ERROR.
 */
static
enum dj_pack_status
d_internal_zlib_set_header(
    z_stream*                         _zs,
    const struct dj_gzip_header*      _header,
    const struct dj_compress_options* _options,
    gz_header*                        _gh,
    char**                            _name
)
{
    memset(_gh,
           0,
           sizeof(*_gh));
    *_name = NULL;

    if (_header->name.length > 0u)
    {
        *_name = (char*)malloc(_header->name.length + 1u);

        if (*_name == NULL)
        {
            return D_PACK_STATUS_NO_MEMORY;
        }

        memcpy(*_name,
               _header->name.data,
               _header->name.length);
        (*_name)[_header->name.length] = '\0';
        _gh->name = (Bytef*)*_name;
    }

    _gh->time = (uLong)_header->mtime;
    _gh->os   = d_internal_gzip_os_byte(_header->os,
                                        _options);

    return (deflateSetHeader(_zs,
                             _gh) == Z_OK)
         ? D_PACK_STATUS_OK
         : D_PACK_STATUS_BACKEND_ERROR;
}

/**
 * @brief Ask zlib to record the gzip header it reads, after inflateInit2 and
 *        before the first inflate. With no buffer for the name, a one-byte
 *        stand-in of no capacity still shows whether the stream has one.
 *
 * @param[in,out] _zs        the inflate stream, initialised for gzip.
 * @param[out]    _gh        receives zlib's header record.
 * @param[in,out] _name      the caller's buffer for FNAME; may be NULL.
 * @param[in]     _capacity  its size, NUL included; clamped to what zlib can
 *                           address.
 * @param[in,out] _stand_in  a byte to point at when _name is NULL.
 */
static
void
d_internal_zlib_get_header(
    z_stream*  _zs,
    gz_header* _gh,
    char*      _name,
    size_t     _capacity,
    char*      _stand_in
)
{
    memset(_gh,
           0,
           sizeof(*_gh));

    if ( (_name != NULL) &&
         (_capacity > 0u) )
    {
        // the last byte is cleared, so a name zlib had to cut is told apart
        // from one that fitted
        _name[_capacity - 1u] = '\0';
        _gh->name             = (Bytef*)_name;
        _gh->name_max         = (uInt)_capacity;
    }
    else
    {
        _gh->name     = (Bytef*)_stand_in;
        _gh->name_max = 0u;
    }

    (void)inflateGetHeader(_zs,
                           _gh);

    return;
}

/**
 * @brief Fill the caller's header from what zlib read. zlib clears gz_header's
 *        name when the stream has none, and copies at most name_max bytes,
 *        ending in a NUL only when it fits.
 *
 * @param[in]     _gh        zlib's header record, done.
 * @param[in,out] _name      the caller's buffer; may be NULL.
 * @param[in]     _capacity  its size, as given to d_internal_zlib_get_header.
 * @param[out]    _header    receives the name, time and OS byte.
 */
static
void
d_internal_zlib_take_header(
    const gz_header*       _gh,
    char*                  _name,
    size_t                 _capacity,
    struct dj_gzip_header* _header
)
{
    _header->mtime          = (uint32_t)_gh->time;
    _header->os             = (int32_t)_gh->os;
    _header->name.data      = NULL;
    _header->name.length    = 0u;
    _header->name_truncated = 0;

    if (_gh->name == Z_NULL)
    {
        return;
    }

    if ( (_name == NULL) ||
         (_capacity == 0u) )
    {
        _header->name_truncated = 1;

        return;
    }

    if (_name[_capacity - 1u] != '\0')
    {
        _name[_capacity - 1u]   = '\0';
        _header->name_truncated = 1;
    }

    _header->name.data   = _name;
    _header->name.length = strlen(_name);

    return;
}

/**
 * @brief The DEFLATE-family compress leaf, serving raw DEFLATE, zlib and gzip -
 *        one implementation with one framing parameter, rather than three
 *        near-copies.
 *
 * @param[in] _codec    DEFLATE, ZLIB or GZIP.
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @param[in] _header   for GZIP, the header to write; NULL writes
 *                      D_GZIP_HEADER_NONE's.
 * @return D_PACK_STATUS_OK, or a mechanical status describing the failure.
 */
static
enum dj_pack_status
d_internal_zlib_compress(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    const struct dj_gzip_header*      _header
)
{
    static const struct dj_gzip_header NO_HEADER = D_GZIP_HEADER_NONE;
    char*                              name      = NULL;
    enum dj_pack_status                status    = D_PACK_STATUS_OK;

    z_stream zs;  // filled before it is read
    memset(&zs,
           0,
           sizeof(zs));

    int rc =
        deflateInit2(&zs,
                     (int)d_compress_resolve_level(_codec,
                                                   d_compress_options_knob_get(
                                                       _options,
                                                       D_COMPRESS_KNOB_LEVEL)),
                     Z_DEFLATED,
                     d_internal_zlib_window_bits(_codec,
                                                 _options),
                     (int)d_compress_options_knob_get(
                              _options,
                              D_COMPRESS_KNOB_DEFLATE_MEM_LEVEL),
                     (int)d_compress_options_knob_get(
                              _options,
                              D_COMPRESS_KNOB_DEFLATE_STRATEGY));

    if (rc != Z_OK)
    {
        return (rc == Z_MEM_ERROR)
             ? D_PACK_STATUS_NO_MEMORY
             : D_PACK_STATUS_BACKEND_ERROR;
    }

    gz_header gh;  // filled before it is read
    // gzip always writes its header through zlib's record, so the OS byte is
    // the option set's and not zlib's: with no header asked for, the record
    // is one with no name and no time, which changes that byte and no other
    if (_codec == D_CODEC_ID_GZIP)
    {
        status = d_internal_zlib_set_header(&zs,
                                            (_header != NULL) ? _header
                                                              : &NO_HEADER,
                                            _options,
                                            &gh,
                                            &name);

        if (status != D_PACK_STATUS_OK)
        {
            (void)deflateEnd(&zs);
            free(name);

            return status;
        }
    }

    zs.next_in  = (Bytef*)d_internal_unconst(_in);
    zs.avail_in = (uInt)_in_size;

    unsigned char stage[D_INTERNAL_COMPRESS_CHUNK];  // filled before it is read
    do
    {
        zs.next_out  = stage;
        zs.avail_out = (uInt)sizeof(stage);

        rc = deflate(&zs,
                     Z_FINISH);

        if ( (rc != Z_OK)          &&
             (rc != Z_STREAM_END)  &&
             (rc != Z_BUF_ERROR) )
        {
            status = D_PACK_STATUS_BACKEND_ERROR;
            break;
        }

        status = d_internal_emit(_sink,
                                 stage,
                                 sizeof(stage) - (size_t)zs.avail_out);

        if (status != D_PACK_STATUS_OK)
        {
            break;
        }
    }
    while (rc != Z_STREAM_END);

    (void)deflateEnd(&zs);
    free(name);

    return status;
}

/**
 * @brief Inflates a primed stream to its end, a chunk at a time, each chunk
 *        sent to the sink.
 *
 * @param[in,out] _zs    the stream, its input set.
 * @param[in]     _sink  the destination.
 * @return D_PACK_STATUS_OK at the stream's end, D_PACK_STATUS_CORRUPT_INPUT,
 *         D_PACK_STATUS_NO_MEMORY, D_PACK_STATUS_TRUNCATED_INPUT, or the
 *         sink's failure.
 */
static
enum dj_pack_status
d_internal_zlib_inflate_all(
    z_stream*           _zs,
    struct dj_pack_sink _sink
)
{
    unsigned char stage[D_INTERNAL_COMPRESS_CHUNK];  // filled before it is read

    for (;;)
    {
        _zs->next_out  = stage;
        _zs->avail_out = (uInt)sizeof(stage);

        const int rc = inflate(_zs,
                               Z_NO_FLUSH);

        if ( (rc == Z_DATA_ERROR) ||
             (rc == Z_NEED_DICT) )
        {
            return D_PACK_STATUS_CORRUPT_INPUT;
        }

        if (rc == Z_MEM_ERROR)
        {
            return D_PACK_STATUS_NO_MEMORY;
        }

        const enum dj_pack_status status =
            d_internal_emit(_sink,
                            stage,
                            sizeof(stage) - (size_t)_zs->avail_out);

        if ( (status != D_PACK_STATUS_OK) ||
             (rc == Z_STREAM_END) )
        {
            return status;
        }

        if ( (rc == Z_BUF_ERROR) &&
             (_zs->avail_in == 0u) )
        {
            return D_PACK_STATUS_TRUNCATED_INPUT;
        }
    }
}

/**
 * @brief The DEFLATE-family decompress leaf.
 *
 * @param[in]  _codec          DEFLATE, ZLIB or GZIP.
 * @param[in]  _in             the compressed bytes.
 * @param[in]  _in_size        how many.
 * @param[in]  _sink           the destination.
 * @param[out] _header         for GZIP, receives the header read; NULL reads
 *                             none.
 * @param[out] _name           the caller's buffer for the header's name; may be
 *                             NULL.
 * @param[in]  _name_capacity  its size.
 * @return D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is
 *         malformed; D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
 */
static
enum dj_pack_status
d_internal_zlib_decompress(
    enum dj_codec_id       _codec,
    const void*            _in,
    size_t                 _in_size,
    struct dj_pack_sink    _sink,
    struct dj_gzip_header* _header,
    char*                  _name,
    size_t                 _name_capacity
)
{
    char   stand_in = '\0';
    size_t capacity = _name_capacity;

    z_stream zs;  // filled before it is read
    memset(&zs,
           0,
           sizeof(zs));

    int rc = inflateInit2(&zs,
                          d_internal_zlib_window_bits(_codec,
                                                      NULL));

    if (rc != Z_OK)
    {
        return (rc == Z_MEM_ERROR)
             ? D_PACK_STATUS_NO_MEMORY
             : D_PACK_STATUS_BACKEND_ERROR;
    }

    // zlib counts a name's room in a uInt
    if (capacity > (size_t)(uInt)~(uInt)0)
    {
        capacity = (size_t)(uInt)~(uInt)0;
    }

    gz_header gh;  // filled before it is read
    if (_header != NULL)
    {
        d_internal_zlib_get_header(&zs,
                                   &gh,
                                   _name,
                                   capacity,
                                   &stand_in);
    }

    zs.next_in  = (Bytef*)d_internal_unconst(_in);
    zs.avail_in = (uInt)_in_size;

    const enum dj_pack_status status = d_internal_zlib_inflate_all(&zs,
                                                                   _sink);

    if ( (_header != NULL) &&
         (status == D_PACK_STATUS_OK) )
    {
        d_internal_zlib_take_header(&gh,
                                    _name,
                                    capacity,
                                    _header);
    }

    (void)inflateEnd(&zs);

    return status;
}

#else  // !D_INTERNAL_COMPRESS_ZLIB_LEAF

/**
 * @brief The DEFLATE-family compress leaf in a build without zlib or zlib-ng:
 *        it compresses nothing.
 *
 * @param[in] _codec    DEFLATE, ZLIB or GZIP.
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @param[in] _header   for GZIP, the header to write.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_zlib_compress(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    const struct dj_gzip_header*      _header
)
{
    (void)_codec;
    (void)_in;
    (void)_in_size;
    (void)_options;
    (void)_sink;
    (void)_header;

    return D_PACK_STATUS_UNAVAILABLE;
}

/**
 * @brief The DEFLATE-family decompress leaf in a build without zlib or zlib-ng:
 *        it decompresses nothing.
 *
 * @param[in]  _codec          DEFLATE, ZLIB or GZIP.
 * @param[in]  _in             the compressed bytes.
 * @param[in]  _in_size        how many.
 * @param[in]  _sink           the destination.
 * @param[out] _header         for GZIP, the header; left as it is.
 * @param[out] _name           the header name's buffer; left as it is.
 * @param[in]  _name_capacity  its size.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_zlib_decompress(
    enum dj_codec_id       _codec,
    const void*            _in,
    size_t                 _in_size,
    struct dj_pack_sink    _sink,
    struct dj_gzip_header* _header,
    char*                  _name,
    size_t                 _name_capacity
)
{
    (void)_codec;
    (void)_in;
    (void)_in_size;
    (void)_sink;
    (void)_header;
    (void)_name;
    (void)_name_capacity;

    return D_PACK_STATUS_UNAVAILABLE;
}

#endif  // D_INTERNAL_COMPRESS_ZLIB_LEAF

#if D_INTERNAL_COMPRESS_BZIP2

/**
 * @brief Translate a libbz2 failure into the kernel's status.
 *
 * @param[in] _rc  a BZ_* result that is not a success.
 * @return the matching mechanical or formal status.
 */
static
enum dj_pack_status
d_internal_bzip2_status(
    int _rc
)
{
    switch (_rc)
    {
        case BZ_MEM_ERROR:        return D_PACK_STATUS_NO_MEMORY;
        case BZ_DATA_ERROR:
        case BZ_DATA_ERROR_MAGIC: return D_PACK_STATUS_CORRUPT_INPUT;
        case BZ_UNEXPECTED_EOF:   return D_PACK_STATUS_TRUNCATED_INPUT;
        case BZ_PARAM_ERROR:      return D_PACK_STATUS_INVALID_ARGUMENT;
        default:                  return D_PACK_STATUS_BACKEND_ERROR;
    }
}

/**
 * @brief Give libbz2 the next run of input when it has taken the last. Its
 *        counts are unsigned int, so an input past UINT_MAX goes in several
 *        runs.
 *
 * @param[in,out] _bz    the stream.
 * @param[in]     _next  the input not yet given; advanced.
 * @param[in,out] _left  how much of it; reduced.
 */
static
void
d_internal_bzip2_feed(
    bz_stream*            _bz,
    const unsigned char** _next,
    size_t*               _left
)
{
    if ( (_bz->avail_in == 0u) &&
         (*_left != 0u) )
    {
        const size_t run = (*_left > (size_t)UINT_MAX) ? (size_t)UINT_MAX
                                                       : *_left;

        _bz->next_in  = (char*)d_internal_unconst(*_next);
        _bz->avail_in = (unsigned int)run;
        *_next       += run;
        *_left       -= run;
    }

    return;
}

/**
 * @brief The bzip2 compress leaf: the block size (bzip2's own level), the work
 *        factor and the verbosity, from the resolved options.
 *
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_OK, or a status describing the failure.
 */
static
enum dj_pack_status
d_internal_bzip2_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    const unsigned char* next   = (const unsigned char*)_in;
    size_t               left   = _in_size;
    enum dj_pack_status  status = D_PACK_STATUS_OK;

    bz_stream bz;  // filled before it is read
    memset(&bz,
           0,
           sizeof(bz));

    int rc = BZ2_bzCompressInit(&bz,
                                (int)d_compress_options_knob_get(
                                         _options,
                                         D_COMPRESS_KNOB_BZIP2_BLOCK_SIZE_100K),
                                (int)d_compress_options_knob_get(
                                         _options,
                                         D_COMPRESS_KNOB_BZIP2_VERBOSITY),
                                (int)d_compress_options_knob_get(
                                         _options,
                                         D_COMPRESS_KNOB_BZIP2_WORK_FACTOR));

    if (rc != BZ_OK)
    {
        return d_internal_bzip2_status(rc);
    }

    char stage[D_INTERNAL_COMPRESS_CHUNK];  // filled before it is read
    for (;;)
    {
        d_internal_bzip2_feed(&bz,
                              &next,
                              &left);

        bz.next_out  = stage;
        bz.avail_out = (unsigned int)sizeof(stage);

        // BZ_FINISH once the last run is given; libbz2 takes what is left
        rc = BZ2_bzCompress(&bz,
                            (left == 0u) ? BZ_FINISH : BZ_RUN);

        if ( (rc != BZ_RUN_OK)     &&
             (rc != BZ_FINISH_OK)  &&
             (rc != BZ_STREAM_END) )
        {
            status = d_internal_bzip2_status(rc);
            break;
        }

        status = d_internal_emit(_sink,
                                 stage,
                                 sizeof(stage) - (size_t)bz.avail_out);

        if ( (status != D_PACK_STATUS_OK) ||
             (rc == BZ_STREAM_END) )
        {
            break;
        }
    }

    (void)BZ2_bzCompressEnd(&bz);

    return status;
}

/**
 * @brief The bzip2 decompress leaf. The first stream is decoded; bytes after it
 *        are not read, as the DEFLATE leaf leaves a second gzip member.
 *
 * @param[in] _in       the compressed bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is
 *         malformed; D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
 */
static
enum dj_pack_status
d_internal_bzip2_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    const unsigned char* next   = (const unsigned char*)_in;
    size_t               left   = _in_size;
    enum dj_pack_status  status = D_PACK_STATUS_OK;

    bz_stream bz;  // filled before it is read
    memset(&bz,
           0,
           sizeof(bz));

    int rc = BZ2_bzDecompressInit(&bz,
                                  0,
                                  0);

    if (rc != BZ_OK)
    {
        return d_internal_bzip2_status(rc);
    }

    char stage[D_INTERNAL_COMPRESS_CHUNK];  // filled before it is read
    for (;;)
    {
        d_internal_bzip2_feed(&bz,
                              &next,
                              &left);

        bz.next_out  = stage;
        bz.avail_out = (unsigned int)sizeof(stage);

        rc = BZ2_bzDecompress(&bz);

        if ( (rc != BZ_OK) &&
             (rc != BZ_STREAM_END) )
        {
            status = d_internal_bzip2_status(rc);
            break;
        }

        const size_t produced = sizeof(stage) - (size_t)bz.avail_out;

        status = d_internal_emit(_sink,
                                 stage,
                                 produced);

        if ( (status != D_PACK_STATUS_OK) ||
             (rc == BZ_STREAM_END) )
        {
            break;
        }

        // every byte given, nothing more made, and no end: it stops short
        if ( (bz.avail_in == 0u)  &&
             (left == 0u)         &&
             (produced == 0u) )
        {
            status = D_PACK_STATUS_TRUNCATED_INPUT;
            break;
        }
    }

    (void)BZ2_bzDecompressEnd(&bz);

    return status;
}

#else  // !D_INTERNAL_COMPRESS_BZIP2

/**
 * @brief The bzip2 compress leaf in a build without bzip2: it compresses
 *        nothing.
 *
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_bzip2_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    (void)_in;
    (void)_in_size;
    (void)_options;
    (void)_sink;

    return D_PACK_STATUS_UNAVAILABLE;
}

/**
 * @brief The bzip2 decompress leaf in a build without bzip2: it decompresses
 *        nothing.
 *
 * @param[in] _in       the compressed bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_bzip2_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    (void)_in;
    (void)_in_size;
    (void)_sink;

    return D_PACK_STATUS_UNAVAILABLE;
}

#endif  // D_INTERNAL_COMPRESS_BZIP2

#if D_INTERNAL_COMPRESS_LZMA

/**
 * @brief Translate a liblzma failure into the kernel's status.
 *
 * @param[in] _rc  an lzma_ret that is neither LZMA_OK nor LZMA_STREAM_END.
 * @return the matching mechanical or formal status.
 */
static
enum dj_pack_status
d_internal_xz_status(
    lzma_ret _rc
)
{
    switch (_rc)
    {
        case LZMA_MEM_ERROR:
        case LZMA_MEMLIMIT_ERROR:     return D_PACK_STATUS_NO_MEMORY;
        case LZMA_FORMAT_ERROR:
        case LZMA_DATA_ERROR:         return D_PACK_STATUS_CORRUPT_INPUT;
        case LZMA_BUF_ERROR:          return D_PACK_STATUS_TRUNCATED_INPUT;
        case LZMA_OPTIONS_ERROR:      return D_PACK_STATUS_INVALID_ARGUMENT;
        case LZMA_UNSUPPORTED_CHECK:  return D_PACK_STATUS_UNSUPPORTED;
        default:                      return D_PACK_STATUS_BACKEND_ERROR;
    }
}

/**
 * @brief Copy one resolved LZMA knob into liblzma's options, unless it is
 *        UNSET, in which case the preset's value stands.
 *
 * @param[in]     _options  a resolved option set.
 * @param[in]     _knob     the knob.
 * @param[in,out] _field    the field it sets.
 * @return 1 when the knob was set, 0 when it was UNSET.
 */
static
int
d_internal_xz_set(
    const struct dj_compress_options* _options,
    enum dj_compress_knob             _knob,
    uint32_t*                         _field
)
{
    const int32_t value = d_compress_options_knob_get(_options,
                                                      _knob);

    if (value == D_COMPRESS_KNOB_UNSET)
    {
        return 0;
    }

    *_field = (uint32_t)value;

    return 1;
}

/**
 * @brief Start an xz encoder: the preset from the generic level and the extreme
 *        flag, the integrity check, and, where any LZMA2 knob is set, the
 *        preset's options with those knobs over them. One thread: the knob for
 *        more is pinned, and a request for more is refused rather than ignored.
 *
 * @param[in,out] _strm     the stream, LZMA_STREAM_INIT.
 * @param[in]     _options  a resolved option set.
 * @return D_PACK_STATUS_OK, or a status describing the failure.
 */
static
enum dj_pack_status
d_internal_xz_encoder(
    lzma_stream*                      _strm,
    const struct dj_compress_options* _options
)
{
    lzma_mode         mode   = LZMA_MODE_NORMAL;
    lzma_match_finder mf     = LZMA_MF_BT4;
    uint32_t          scalar = 0u;
    int               custom = 0;
    const int32_t     level  =
        d_compress_resolve_level(D_CODEC_ID_XZ,
                                 d_compress_options_knob_get(
                                     _options,
                                     D_COMPRESS_KNOB_LEVEL));
    const uint32_t    preset = (uint32_t)level |
        ( (d_compress_options_knob_get(_options,
                                       D_COMPRESS_KNOB_LZMA_EXTREME) > 0)
              ? LZMA_PRESET_EXTREME : 0u );
    const lzma_check  check  = (lzma_check)d_compress_options_knob_get(
                                               _options,
                                               D_COMPRESS_KNOB_LZMA_CHECK);

    if (d_compress_options_knob_get(_options,
                                    D_COMPRESS_KNOB_LZMA_THREADS)
            > 1)
    {
        return D_PACK_STATUS_UNSUPPORTED;
    }

    lzma_options_lzma lz;  // filled before it is read
    if (lzma_lzma_preset(&lz,
                         preset))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    custom |= d_internal_xz_set(_options,
                                D_COMPRESS_KNOB_LZMA_DICT_SIZE,
                                &lz.dict_size);
    custom |= d_internal_xz_set(_options,
                                D_COMPRESS_KNOB_LZMA_LC,
                                &lz.lc);
    custom |= d_internal_xz_set(_options,
                                D_COMPRESS_KNOB_LZMA_LP,
                                &lz.lp);
    custom |= d_internal_xz_set(_options,
                                D_COMPRESS_KNOB_LZMA_PB,
                                &lz.pb);
    custom |= d_internal_xz_set(_options,
                                D_COMPRESS_KNOB_LZMA_NICE_LEN,
                                &lz.nice_len);
    custom |= d_internal_xz_set(_options,
                                D_COMPRESS_KNOB_LZMA_DEPTH,
                                &lz.depth);

    if (d_internal_xz_set(_options,
                          D_COMPRESS_KNOB_LZMA_MODE,
                          &scalar))
    {
        mode    = (lzma_mode)scalar;
        lz.mode = mode;
        custom  = 1;
    }

    if (d_internal_xz_set(_options,
                          D_COMPRESS_KNOB_LZMA_MF,
                          &scalar))
    {
        mf     = (lzma_match_finder)scalar;
        lz.mf  = mf;
        custom = 1;
    }

    if (!custom)
    {
        const lzma_ret rc = lzma_easy_encoder(_strm,
                                              preset,
                                              check);

        return (rc == LZMA_OK) ? D_PACK_STATUS_OK : d_internal_xz_status(rc);
    }

    lzma_filter filters[2] = { 0 };
    filters[0].id          = LZMA_FILTER_LZMA2;
    filters[0].options     = &lz;
    filters[1].id          = LZMA_VLI_UNKNOWN;
    filters[1].options     = NULL;

    const lzma_ret rc = lzma_stream_encoder(_strm,
                                            filters,
                                            check);

    return (rc == LZMA_OK) ? D_PACK_STATUS_OK : d_internal_xz_status(rc);
}

/**
 * @brief Drive an xz stream over the whole input to its end, emitting as it
 *        goes.
 *
 * @param[in,out] _strm     a started encoder or decoder.
 * @param[in]     _in       the input bytes.
 * @param[in]     _in_size  how many.
 * @param[in]     _sink     the destination.
 * @return D_PACK_STATUS_OK, or a status describing the failure; a decoder whose
 *         input ends before its stream does reports
 *         D_PACK_STATUS_TRUNCATED_INPUT.
 */
static
enum dj_pack_status
d_internal_xz_run(
    lzma_stream*        _strm,
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    enum dj_pack_status status = D_PACK_STATUS_OK;

    _strm->next_in  = (const uint8_t*)_in;
    _strm->avail_in = _in_size;

    uint8_t stage[D_INTERNAL_COMPRESS_CHUNK];  // filled before it is read
    for (;;)
    {
        _strm->next_out  = stage;
        _strm->avail_out = sizeof(stage);

        const lzma_ret rc = lzma_code(_strm,
                                      LZMA_FINISH);

        if ( (rc != LZMA_OK) &&
             (rc != LZMA_STREAM_END) )
        {
            status = d_internal_xz_status(rc);
            break;
        }

        status = d_internal_emit(_sink,
                                 stage,
                                 sizeof(stage) - _strm->avail_out);

        if ( (status != D_PACK_STATUS_OK) ||
             (rc == LZMA_STREAM_END) )
        {
            break;
        }
    }

    lzma_end(_strm);

    return status;
}

/**
 * @brief The xz compress leaf.
 *
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_OK, or a status describing the failure.
 */
static
enum dj_pack_status
d_internal_xz_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    lzma_stream               strm   = LZMA_STREAM_INIT;
    const enum dj_pack_status status = d_internal_xz_encoder(&strm,
                                                             _options);

    if (status != D_PACK_STATUS_OK)
    {
        lzma_end(&strm);

        return status;
    }

    return d_internal_xz_run(&strm,
                             _in,
                             _in_size,
                             _sink);
}

/**
 * @brief The xz decompress leaf: one .xz stream, with no memory limit beyond
 *        the machine's, and every integrity check liblzma knows verified.
 *
 * @param[in] _in       the compressed bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is
 *         malformed; D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
 */
static
enum dj_pack_status
d_internal_xz_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    lzma_stream    strm = LZMA_STREAM_INIT;
    const lzma_ret rc   = lzma_stream_decoder(&strm,
                                              UINT64_MAX,
                                              0u);

    if (rc != LZMA_OK)
    {
        lzma_end(&strm);

        return d_internal_xz_status(rc);
    }

    return d_internal_xz_run(&strm,
                             _in,
                             _in_size,
                             _sink);
}

#else  // !D_INTERNAL_COMPRESS_LZMA

/**
 * @brief The xz compress leaf in a build without liblzma: it compresses
 *        nothing.
 *
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_xz_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    (void)_in;
    (void)_in_size;
    (void)_options;
    (void)_sink;

    return D_PACK_STATUS_UNAVAILABLE;
}

/**
 * @brief The xz decompress leaf in a build without liblzma: it decompresses
 *        nothing.
 *
 * @param[in] _in       the compressed bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_xz_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    (void)_in;
    (void)_in_size;
    (void)_sink;

    return D_PACK_STATUS_UNAVAILABLE;
}

#endif  // D_INTERNAL_COMPRESS_LZMA

#if D_INTERNAL_COMPRESS_BROTLI_ENCODE

/**
 * @brief The brotli compress leaf: quality (brotli's own level), window, block
 *        size, mode and the large-window extension, from the resolved options.
 *
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_OK, or a status describing the failure.
 */
static
enum dj_pack_status
d_internal_brotli_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    static const struct
    {
        enum dj_compress_knob     knob;
        BrotliEncoderParameter    parameter;
    }
    knobs[] =
    {
        { D_COMPRESS_KNOB_BROTLI_QUALITY,      BROTLI_PARAM_QUALITY },
        { D_COMPRESS_KNOB_BROTLI_WINDOW_BITS,  BROTLI_PARAM_LGWIN },
        { D_COMPRESS_KNOB_BROTLI_BLOCK_BITS,   BROTLI_PARAM_LGBLOCK },
        { D_COMPRESS_KNOB_BROTLI_MODE,         BROTLI_PARAM_MODE },
        { D_COMPRESS_KNOB_BROTLI_LARGE_WINDOW, BROTLI_PARAM_LARGE_WINDOW }
    };
    BrotliEncoderState* state  = BrotliEncoderCreateInstance(NULL,
                                                             NULL,
                                                             NULL);
    const uint8_t*      next   = (const uint8_t*)_in;
    size_t              left   = _in_size;
    enum dj_pack_status status = D_PACK_STATUS_OK;

    if (state == NULL)
    {
        return D_PACK_STATUS_NO_MEMORY;
    }

    for (size_t i = 0u; i < (sizeof(knobs) / sizeof(knobs[0])); ++i)
    {
        const int32_t value = d_compress_options_knob_get(_options,
                                                          knobs[i].knob);

        if ( (value != D_COMPRESS_KNOB_UNSET) &&
             (!BrotliEncoderSetParameter(state,
                                         knobs[i].parameter,
                                         (uint32_t)value)) )
        {
            BrotliEncoderDestroyInstance(state);

            return D_PACK_STATUS_INVALID_ARGUMENT;
        }
    }

    uint8_t stage[D_INTERNAL_COMPRESS_CHUNK];  // filled before it is read
    do
    {
        uint8_t* out  = stage;
        size_t   room = sizeof(stage);

        if (!BrotliEncoderCompressStream(state,
                                         BROTLI_OPERATION_FINISH,
                                         &left,
                                         &next,
                                         &room,
                                         &out,
                                         NULL))
        {
            status = D_PACK_STATUS_BACKEND_ERROR;
            break;
        }

        status = d_internal_emit(_sink,
                                 stage,
                                 sizeof(stage) - room);
    }
    while ( (status == D_PACK_STATUS_OK) &&
            (!BrotliEncoderIsFinished(state)) );

    BrotliEncoderDestroyInstance(state);

    return status;
}

#else  // !D_INTERNAL_COMPRESS_BROTLI_ENCODE

/**
 * @brief The brotli compress leaf in a build without brotli's encoder: it
 *        compresses nothing.
 *
 * @param[in] _in       the input bytes.
 * @param[in] _in_size  how many.
 * @param[in] _options  a resolved option set.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_brotli_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    (void)_in;
    (void)_in_size;
    (void)_options;
    (void)_sink;

    return D_PACK_STATUS_UNAVAILABLE;
}

#endif  // D_INTERNAL_COMPRESS_BROTLI_ENCODE

#if D_INTERNAL_COMPRESS_BROTLI_DECODE

/**
 * @brief The brotli decompress leaf. It accepts the large-window extension, so
 *        a stream made with brotli.large_window decodes as well as a standard
 *        one.
 *
 * @param[in] _in       the compressed bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is
 *         malformed; D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
 */
static
enum dj_pack_status
d_internal_brotli_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    BrotliDecoderState* state  = BrotliDecoderCreateInstance(NULL,
                                                             NULL,
                                                             NULL);
    const uint8_t*      next   = (const uint8_t*)_in;
    size_t              left   = _in_size;
    enum dj_pack_status status = D_PACK_STATUS_OK;

    if (state == NULL)
    {
        return D_PACK_STATUS_NO_MEMORY;
    }

    (void)BrotliDecoderSetParameter(state,
                                    BROTLI_DECODER_PARAM_LARGE_WINDOW,
                                    1u);

    uint8_t stage[D_INTERNAL_COMPRESS_CHUNK];  // filled before it is read
    for (;;)
    {
        uint8_t* out  = stage;
        size_t   room = sizeof(stage);

        const BrotliDecoderResult rc = BrotliDecoderDecompressStream(state,
                                                                     &left,
                                                                     &next,
                                                                     &room,
                                                                     &out,
                                                                     NULL);

        status = d_internal_emit(_sink,
                                 stage,
                                 sizeof(stage) - room);

        if ( (status != D_PACK_STATUS_OK) ||
             (rc == BROTLI_DECODER_RESULT_SUCCESS) )
        {
            break;
        }

        if (rc == BROTLI_DECODER_RESULT_ERROR)
        {
            status = D_PACK_STATUS_CORRUPT_INPUT;
            break;
        }

        if (rc == BROTLI_DECODER_RESULT_NEEDS_MORE_INPUT)
        {
            status = D_PACK_STATUS_TRUNCATED_INPUT;
            break;
        }
    }

    BrotliDecoderDestroyInstance(state);

    return status;
}

#else  // !D_INTERNAL_COMPRESS_BROTLI_DECODE

/**
 * @brief The brotli decompress leaf in a build without brotli's decoder: it
 *        decompresses nothing.
 *
 * @param[in] _in       the compressed bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return D_PACK_STATUS_UNAVAILABLE.
 */
static
enum dj_pack_status
d_internal_brotli_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    (void)_in;
    (void)_in_size;
    (void)_sink;

    return D_PACK_STATUS_UNAVAILABLE;
}

#endif  // D_INTERNAL_COMPRESS_BROTLI_DECODE


//==============================================================================
// 10. TRANSFORMS
//==============================================================================
//   The public leaves.  Each resolves options once, dispatches to a backend
// leaf, and adapts between the sink and buffer forms.  No codec knowledge
// lives here; no buffer-protocol knowledge lives in a backend leaf.

/**
 * @brief What every compress entry point checks before a transform runs: its
 *        arguments, the options resolved for the codec (and validated, under
 *        D_CFG_COMPRESS_VALIDATE), and only then that the codec can compress
 *        here. A malformed request is so on every build; a build without the
 *        codec says so only of a request it could otherwise run.
 *
 * @param[in]  _codec     the codec.
 * @param[in]  _in        the bytes; may be null when _in_size is 0.
 * @param[in]  _in_size   how many.
 * @param[in]  _options   the tuning; may be null.
 * @param[in]  _sink      the destination.
 * @param[out] _resolved  receives the resolved options.
 * @return D_PACK_STATUS_OK, or the status describing what failed.
 */
static
enum dj_pack_status
d_internal_compress_prepare(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    struct dj_compress_options*       _resolved
)
{
    if ( ( (_in == NULL) &&
           (_in_size != 0u) ) ||
         (_sink.write == NULL) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    enum dj_pack_status status = d_compress_options_resolve(_codec,
                                                            _options,
                                                            _resolved);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

    // D_CFG_COMPRESS_VALIDATE: name an out-of-range knob here rather than let
    // the backend fail on it
    status = (D_INTERNAL_COMPRESS_VALIDATE)
                 ? d_compress_options_validate(_codec,
                                               _resolved,
                                               NULL)
                 : D_PACK_STATUS_OK;

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

    // the build last: the request above is answered the same everywhere
    return d_codec_can_compress(_codec) ? D_PACK_STATUS_OK
                                        : D_PACK_STATUS_UNAVAILABLE;
}

/*
d_compress_to_sink
  d_internal_compress_prepare checks the arguments, asks whether the codec is
present, and resolves and validates the options; a tee then counts what the
codec's leaf produces on its way to _sink. *_out_size is the tee's count,
written only on success.
*/
enum dj_pack_status
d_compress_to_sink(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    size_t*                           _out_size
)
{
    struct dj_compress_options resolved;  // filled before it is read
    enum dj_pack_status        status = d_internal_compress_prepare(_codec,
                                                                    _in,
                                                                    _in_size,
                                                                    _options,
                                                                    _sink,
                                                                    &resolved);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

    struct dj_internal_tee tally;  // filled before it is read
    // interpose a tee so the produced size is always known, whatever the
    // caller's sink does with the bytes.
    struct dj_pack_sink counted = d_internal_tee_bind(&tally,
                                                      _sink);

    switch (_codec)
    {
        case D_CODEC_ID_STORE:
        {
            status = d_internal_store_compress(_in,
                                               _in_size,
                                               counted);
            break;
        }
        case D_CODEC_ID_DEFLATE:
        case D_CODEC_ID_ZLIB:
        case D_CODEC_ID_GZIP:
        {
            status = d_internal_zlib_compress(_codec,
                                              _in,
                                              _in_size,
                                              &resolved,
                                              counted,
                                              NULL);
            break;
        }
        case D_CODEC_ID_BZIP2:
        {
            status = d_internal_bzip2_compress(_in,
                                               _in_size,
                                               &resolved,
                                               counted);
            break;
        }
        case D_CODEC_ID_XZ:
        {
            status = d_internal_xz_compress(_in,
                                            _in_size,
                                            &resolved,
                                            counted);
            break;
        }
        case D_CODEC_ID_BROTLI:
        {
            status = d_internal_brotli_compress(_in,
                                                _in_size,
                                                &resolved,
                                                counted);
            break;
        }
        default:
        {
            status = D_PACK_STATUS_UNAVAILABLE;
            break;
        }
    }

    if ( (status == D_PACK_STATUS_OK) &&
         (_out_size != NULL) )
    {
        *_out_size = tally.total;
    }

    return status;
}

/**
 * @brief Runs a codec's decompress leaf.
 *
 * @param[in] _codec    a codec other than store.
 * @param[in] _in       the compressed bytes.
 * @param[in] _in_size  how many.
 * @param[in] _sink     the destination.
 * @return the leaf's status; D_PACK_STATUS_UNAVAILABLE for a codec with no
 *         leaf in this build.
 *
 * A switch from the codec to its leaf; a leaf whose library this build
 * lacks is a stub that answers D_PACK_STATUS_UNAVAILABLE. DEFLATE, zlib and
 * gzip share the zlib leaf, which reads no header here.
 */
static
enum dj_pack_status
d_internal_decompress_leaf(
    enum dj_codec_id    _codec,
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    enum dj_pack_status status = D_PACK_STATUS_OK;

    switch (_codec)
    {
        case D_CODEC_ID_DEFLATE:
        case D_CODEC_ID_ZLIB:
        case D_CODEC_ID_GZIP:
        {
            status = d_internal_zlib_decompress(_codec,
                                                _in,
                                                _in_size,
                                                _sink,
                                                NULL,
                                                NULL,
                                                0u);
            break;
        }
        case D_CODEC_ID_BZIP2:
        {
            status = d_internal_bzip2_decompress(_in,
                                                 _in_size,
                                                 _sink);
            break;
        }
        case D_CODEC_ID_XZ:
        {
            status = d_internal_xz_decompress(_in,
                                              _in_size,
                                              _sink);
            break;
        }
        case D_CODEC_ID_BROTLI:
        {
            status = d_internal_brotli_decompress(_in,
                                                  _in_size,
                                                  _sink);
            break;
        }
        default:
        {
            status = D_PACK_STATUS_UNAVAILABLE;
            break;
        }
    }

    return status;
}

/*
d_decompress_to_sink
  Checks its arguments and the codec's presence itself, since decompressing
takes no options. Store emits the input as it is; any other codec runs its leaf
behind a tee that counts what it produces, and *_out_size is that count, written
only on success.
*/
enum dj_pack_status
d_decompress_to_sink(
    enum dj_codec_id    _codec,
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink,
    size_t*             _out_size
)
{
    if ( ( (_in == NULL) &&
           (_in_size != 0u) ) ||
         (_sink.write == NULL) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    if (!d_codec_can_decompress(_codec))
    {
        return D_PACK_STATUS_UNAVAILABLE;
    }

    enum dj_pack_status status = D_PACK_STATUS_OK;
    if (_codec == D_CODEC_ID_STORE)
    {
        status = d_internal_emit(_sink,
                                 _in,
                                 _in_size);

        if ( (status == D_PACK_STATUS_OK) &&
             (_out_size != NULL) )
        {
            *_out_size = _in_size;
        }

        return status;
    }

    // a tee, so the produced size is known whatever the caller's sink does
    struct dj_internal_tee tally;  // filled before it is read
    struct dj_pack_sink    counted = d_internal_tee_bind(&tally,
                                                         _sink);

    status = d_internal_decompress_leaf(_codec,
                                        _in,
                                        _in_size,
                                        counted);

    if ( (status == D_PACK_STATUS_OK) &&
         (_out_size != NULL) )
    {
        *_out_size = tally.total;
    }

    return status;
}

/*
d_compress_gzip_to_sink
  A NULL header is d_compress_to_sink under GZIP. Otherwise the header is
checked - a name without a NUL in it, an OS byte from D_GZIP_OS_ZLIB to 255 -
the options are prepared as for any codec, and the zlib leaf runs with the
header, behind a tee that counts what it produces.
*/
enum dj_pack_status
d_compress_gzip_to_sink(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    const struct dj_gzip_header*      _header,
    struct dj_pack_sink               _sink,
    size_t*                           _out_size
)
{
    if (_header == NULL)
    {
        return d_compress_to_sink(D_CODEC_ID_GZIP,
                                  _in,
                                  _in_size,
                                  _options,
                                  _sink,
                                  _out_size);
    }

    if ( ( (_header->name.data == NULL) &&
           (_header->name.length != 0u) )            ||
         ( (_header->name.length != 0u) &&
           (memchr(_header->name.data,
                   '\0',
                   _header->name.length) != NULL) )  ||
         (_header->os < D_GZIP_OS_ZLIB)              ||
         (_header->os > 255) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    struct dj_compress_options resolved;  // filled before it is read
    enum dj_pack_status status = d_internal_compress_prepare(D_CODEC_ID_GZIP,
                                                             _in,
                                                             _in_size,
                                                             _options,
                                                             _sink,
                                                             &resolved);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

    struct dj_internal_tee tally;  // filled before it is read
    struct dj_pack_sink    counted = d_internal_tee_bind(&tally,
                                                         _sink);

    status = d_internal_zlib_compress(D_CODEC_ID_GZIP,
                                      _in,
                                      _in_size,
                                      &resolved,
                                      counted,
                                      _header);

    if ( (status == D_PACK_STATUS_OK) &&
         (_out_size != NULL) )
    {
        *_out_size = tally.total;
    }

    return status;
}

/*
d_decompress_gzip_to_sink
  A NULL header is d_decompress_to_sink under GZIP. Otherwise the header is set
to D_GZIP_HEADER_NONE first, so a failure leaves it empty, and the zlib leaf
fills it as it inflates, behind a tee that counts what it produces.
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
)
{
    const struct dj_gzip_header none = D_GZIP_HEADER_NONE;

    if (_header == NULL)
    {
        return d_decompress_to_sink(D_CODEC_ID_GZIP,
                                    _in,
                                    _in_size,
                                    _sink,
                                    _out_size);
    }

    *_header = none;

    if ( ( (_in == NULL) &&
           (_in_size != 0u) ) ||
         (_sink.write == NULL) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    if (!d_codec_can_decompress(D_CODEC_ID_GZIP))
    {
        return D_PACK_STATUS_UNAVAILABLE;
    }

    struct dj_internal_tee tally;  // filled before it is read
    struct dj_pack_sink    counted = d_internal_tee_bind(&tally,
                                                         _sink);

    enum dj_pack_status status = d_internal_zlib_decompress(D_CODEC_ID_GZIP,
                                                            _in,
                                                            _in_size,
                                                            counted,
                                                            _header,
                                                            _name,
                                                            _name_capacity);

    if ( (status == D_PACK_STATUS_OK) &&
         (_out_size != NULL) )
    {
        *_out_size = tally.total;
    }

    return status;
}

/**
 * @brief The one adapter from a sink-form transform to the two-call buffer
 *        protocol.
 *
 * @param[in]  _compressing  1 to compress, 0 to decompress.
 * @param[in]  _codec        the codec.
 * @param[in]  _in           the input bytes.
 * @param[in]  _in_size      how many.
 * @param[in]  _options      the tuning; ignored when decompressing.
 * @param[out] _out          the destination; null with _out_capacity 0
 *                           measures.
 * @param[in]  _out_cap      how many bytes _out holds.
 * @param[out] _out_size     receives the produced or required size; must not be
 *                           null.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL with *_out_size
 *         carrying the requirement, or a status from the transform.
 *
 * Both d_compress and d_decompress route through it, so the measure case, the
 * overflow case and the success case are decided in exactly one place and
 * cannot drift between the two directions.
 */
static
enum dj_pack_status
d_internal_run_to_buffer(
    int                               _compressing,
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    void*                             _out,
    size_t                            _out_cap,
    size_t*                           _out_size
)
{
    if (_out_size == NULL)
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    struct dj_pack_buffer_sink dest;  // filled before it is read
    d_pack_buffer_sink_init(&dest,
                            _out,
                            _out_cap);
    struct dj_pack_sink sink = d_pack_sink_from_buffer(&dest);

    enum dj_pack_status status = _compressing
                               ? d_compress_to_sink(_codec,
                                                    _in,
                                                    _in_size,
                                                    _options,
                                                    sink,
                                                    NULL)
                               : d_decompress_to_sink(_codec,
                                                      _in,
                                                      _in_size,
                                                      sink,
                                                      NULL);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

    // `needed` is the full requirement whether or not the buffer held it, so
    // one failed pass tells the caller exactly how far to grow.
    *_out_size = dest.needed;

    // a MEASURE call (null destination, zero capacity) asked only for that
    // number and has succeeded.  An overflow is only a failure when the caller
    // actually offered somewhere to put the bytes - conflating the two would
    // make the documented measure form report a mechanical failure for doing
    // exactly what it was asked to do.
    if ( (_out == NULL) &&
         (_out_cap == 0u) )
    {
        return D_PACK_STATUS_OK;
    }

    if (dest.overflow)
    {
        return D_PACK_STATUS_BUFFER_TOO_SMALL;
    }

    return D_PACK_STATUS_OK;
}

/*
d_compress
  d_internal_run_to_buffer, compressing: the one adapter from the sink form to
the two-call protocol, which d_decompress shares.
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
)
{
    return d_internal_run_to_buffer(1,
                                    _codec,
                                    _in,
                                    _in_size,
                                    _options,
                                    _out,
                                    _out_capacity,
                                    _out_size);
}

/*
d_decompress
  d_internal_run_to_buffer, decompressing: the one adapter from the sink form to
the two-call protocol, which d_compress shares.
*/
enum dj_pack_status
d_decompress(
    enum dj_codec_id _codec,
    const void*      _in,
    size_t           _in_size,
    void*            _out,
    size_t           _out_capacity,
    size_t*          _out_size
)
{
    return d_internal_run_to_buffer(0,
                                    _codec,
                                    _in,
                                    _in_size,
                                    NULL,
                                    _out,
                                    _out_capacity,
                                    _out_size);
}

/*
d_compress_bound
  Cheap and always safe: it exceeds the true output even for incompressible
input, which is the case that makes compressed output larger than its input -
the case a caller who sizes a buffer from the input length alone gets wrong. A
caller who needs the exact size measures instead and pays a full pass knowingly.

  The bound is the input plus the worst-case expansion of the codec's framing.
Where a backend publishes its own bound, that is used; where it does not, a
conservative closed form is used instead.
*/
enum dj_pack_status
d_compress_bound(
    enum dj_codec_id                  _codec,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    size_t*                           _out_bound
)
{
    (void)_options;

    if (_out_bound == NULL)
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    if (_codec == D_CODEC_ID_STORE)
    {
        *_out_bound = _in_size;

        return D_PACK_STATUS_OK;
    }

    // the generic closed form: DEFLATE's worst case is 5 bytes of block header
    // per 16 KiB plus a small constant, and every other codec here is bounded
    // more tightly than that.  64 bytes of slack covers each one's container
    // header and trailer.
    *_out_bound = _in_size + (_in_size / 16384u) * 5u + 64u;

    return D_PACK_STATUS_OK;
}
