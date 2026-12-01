/*******************************************************************************
* djinterp [c][utility]                                        compress_common.c
*
*   The compression kernel.  Every declaration in compress_common.h is defined
* here, and nothing else is: this is the ONE place a compression result is
* computed, for both languages.
*
*   THE SHAPE OF THIS FILE:
*   Sections I-VIII are pure data and pure functions - tables, the knob
* algebra, the option operations, the sinks.  They have no dependency on any
* third-party library and are identical on every build, which is what makes
* them the parity floor: an option set compares, diffs and resolves the same
* way whether or not a single codec was detected.
*
*   Section IX is the only part that varies with the environment.  Each codec
* is one pair of leaf functions behind an #if on its env_compress.h flag, and
* an absent codec's leaf is a two-line stub returning
* D_PACK_STATUS_UNAVAILABLE.  Nothing above section IX knows which codecs
* exist.
*
*   ONE ALGORITHM, TWO ADAPTERS:
*   The buffer form of every transform is defined as the sink form driven
* against a dj_pack_buffer_sink, and the measure pass is the sink form driven
* against a dj_pack_counting_sink.  So measuring, producing and overflowing all
* run the same encoder and cannot disagree about a byte count - the failure
* mode a separate "compute the size" path always eventually develops.
*
*   THE STORE CODEC IS NOT A PLACEHOLDER:
*   D_CODEC_ID_STORE is the identity transform and is implemented here
* unconditionally.  It is what makes a build with no third-party codec at all
* still a WORKING build rather than a degraded one, and it is what the archive
* layer falls back to when a container's method is unavailable.  Treating it as
* a stub is the mistake that turns a missing library into a missing feature.
*
*   WHAT IS DELIBERATELY NOT HERE:
*   No allocation, no I/O, no global mutable state, no locale dependence, and
* no consultation of the clock, the umask, or the environment.  A transform is
* a pure function of (codec, input, options), which is the precondition for the
* parity law meaning anything.
*
*
* path:      /src/djinterp/c/util/compress/compress_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.11.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    STATUS
      ------

II.   CODEC IDENTITY
      --------------

III.  THE KNOB TABLE
      --------------

IV.   OPTION OPERATIONS
      -----------------

V.    THE DEFAULT TABLE            (PROVISIONAL - see the banner in IV.c)
      --------------------------------------------------------------------

VI.   AVAILABILITY
      ------------

VII.  SIGNATURES AND CRC32
      --------------------

IX.   BACKEND LEAVES               (the only environment-dependent section)
      ---------------------------------------------------------------------

X.    TRANSFORMS
      ----------
*/

// std
// c
#include <string.h>
// djinterp
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"
#include "../../../../../inc/djinterp/env/util/compress/env_compress.h"
#include "../../../../../inc/djinterp/env/util/compress/env_compress_link.h"


// =============================================================================
// I.   STATUS
// =============================================================================

/*
d_pack_status_name
  The enumerator's own spelling, for a diagnostic that must be greppable back
to the source.  Distinct from d_pack_status_message, which is prose.

Parameter(s):
  _status: the status to name.
Return:
  A static, NUL-terminated name, or "unknown" for a value outside the enum.
*/
const char*
d_pack_status_name(
    enum dj_pack_status _status
)
{
    switch (_status)
    {
        case D_PACK_STATUS_OK:               { return "ok"; }
        case D_PACK_STATUS_UNAVAILABLE:      { return "unavailable"; }
        case D_PACK_STATUS_UNSUPPORTED:      { return "unsupported"; }
        case D_PACK_STATUS_INVALID_ARGUMENT: { return "invalid_argument"; }
        case D_PACK_STATUS_CORRUPT_INPUT:    { return "corrupt_input"; }
        case D_PACK_STATUS_TRUNCATED_INPUT:  { return "truncated_input"; }
        case D_PACK_STATUS_WRONG_PASSWORD:   { return "wrong_password"; }
        case D_PACK_STATUS_BUFFER_TOO_SMALL: { return "buffer_too_small"; }
        case D_PACK_STATUS_NO_MEMORY:        { return "no_memory"; }
        case D_PACK_STATUS_SINK_ERROR:       { return "sink_error"; }
        case D_PACK_STATUS_BACKEND_ERROR:    { return "backend_error"; }
    }

    return "unknown";
}

/*
d_pack_status_message
  A one-line explanation.  The formal statuses say what is not defined; the
mechanical ones say what ran short.  Keeping the two readable apart in prose is
the same discipline the disjoint numeric ranges enforce in code.

Parameter(s):
  _status: the status to describe.
Return:
  A static, NUL-terminated sentence.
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


// =============================================================================
// II.  CODEC IDENTITY
// =============================================================================

// d_internal_codec_names
//   table: the codec names, indexed by dj_codec_id.  A table rather than a
// switch because d_codec_id_from_name walks it in the reverse direction, and
// one table cannot disagree with itself the way two switches can.
static const char* const d_internal_codec_names[D_CODEC_ID_COUNT] =
{
    "store", "deflate", "zlib", "gzip", "bzip2", "xz", "zstd", "lz4", "brotli"
};

// d_internal_codec_suffixes
//   table: the conventional file suffix for each codec, indexed by dj_codec_id.
// `store` and raw `deflate` have none: neither is a file format, and inventing
// a suffix for them would let a caller write a file no tool can identify.
static const char* const d_internal_codec_suffixes[D_CODEC_ID_COUNT] =
{
    "", "", ".zz", ".gz", ".bz2", ".xz", ".zst", ".lz4", ".br"
};

/*
d_codec_id_name
  The codec's canonical name.

Parameter(s):
  _codec: the codec to name.
Return:
  A static, NUL-terminated name, or "unknown" for a value outside the enum.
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

    return d_internal_codec_names[(int)_codec];
}

/*
d_codec_suffix
  The conventional file suffix, leading dot included.

Parameter(s):
  _codec: the codec to describe.
Return:
  A static, NUL-terminated suffix, or "" when the codec has none.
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

    return d_internal_codec_suffixes[(int)_codec];
}

/*
d_codec_id_from_name
  Resolve a codec name.  Accepts the canonical name and the common aliases a
command line or config file is likely to carry, so that a caller does not have
to normalise before asking.  Matching is exact and case-sensitive: a
case-insensitive match would need a locale-independent fold, and quietly
accepting "GZIP" on one platform and not another is a parity break.

Parameter(s):
  _name:      the name to resolve; may be null, which never matches.
  _out_codec: receives the codec on success; untouched on failure.
Return:
  1 when the name resolved, 0 otherwise.
*/
int
d_codec_id_from_name(
    const char*      _name,
    enum dj_codec_id* _out_codec
)
{
    int i;

    if ( (_name == NULL) ||
         (_out_codec == NULL) )
    {
        return 0;
    }

    for (i = 0; i < D_CODEC_ID_COUNT; ++i)
    {
        if (strcmp(_name, d_internal_codec_names[i]) == 0)
        {
            *_out_codec = (enum dj_codec_id)i;

            return 1;
        }
    }

    // aliases: the spellings a suffix, a command line, or a MIME type uses.
    if ( (strcmp(_name, "gz")   == 0) ||
         (strcmp(_name, "none") == 0) )
    {
        *_out_codec = (strcmp(_name, "gz") == 0)
                    ? D_CODEC_ID_GZIP
                    : D_CODEC_ID_STORE;

        return 1;
    }
    if ( (strcmp(_name, "bz2")  == 0) ||
         (strcmp(_name, "lzma") == 0) ||
         (strcmp(_name, "zst")  == 0) ||
         (strcmp(_name, "br")   == 0) ||
         (strcmp(_name, "raw")  == 0) )
    {
        if (strcmp(_name, "bz2") == 0)
        {
            *_out_codec = D_CODEC_ID_BZIP2;
        }
        else if (strcmp(_name, "lzma") == 0)
        {
            *_out_codec = D_CODEC_ID_XZ;
        }
        else if (strcmp(_name, "zst") == 0)
        {
            *_out_codec = D_CODEC_ID_ZSTD;
        }
        else if (strcmp(_name, "br") == 0)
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


// =============================================================================
// III. THE KNOB TABLE
// =============================================================================
//   Fifty-one entries, one per knob, in declaration order.  Every option
// operation below is a loop over this table, which is the point: the walk
// exists once here instead of once per boundary.

// d_internal_knob_names
//   table: the qualified name of each knob ("zstd.window_log"), indexed by
// dj_compress_knob.  These are the strings a diff report prints and the strings
// a CLI or config file binds against, so they are the knobs' external
// identity and must not be reworded casually.
static const char* const d_internal_knob_names[D_COMPRESS_KNOB_COUNT] =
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

// d_internal_knob_codecs
//   table: which codec each knob belongs to, indexed by dj_compress_knob.  The
// generic `level` belongs to no single codec and is recorded as STORE, which
// is the identity codec and therefore the one "applies to everything" answer
// that is not a lie.
static const unsigned char d_internal_knob_codecs[D_COMPRESS_KNOB_COUNT] =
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
  The knob's qualified name.

Parameter(s):
  _knob: the knob to name.
Return:
  A static, NUL-terminated name, or "unknown" for an out-of-range index.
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

    return d_internal_knob_names[(int)_knob];
}

/*
d_compress_knob_offset
  The knob's byte offset within a dj_compress_options.

  There is no stored offset table, because there does not need to be one: the
struct is asserted in the header to be exactly fifty-one int32_t with no
padding, so the offset IS the index scaled by the element size.  A stored
table would be a second description of the same layout, free to drift from the
first.

Parameter(s):
  _knob: the knob to locate.
Return:
  The byte offset, or 0 for an out-of-range index.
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
  Which codec a knob tunes.

Parameter(s):
  _knob: the knob to classify.
Return:
  The owning codec, or D_CODEC_ID_STORE for the generic effort and for an
out-of-range index.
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

    return (enum dj_codec_id)d_internal_knob_codecs[(int)_knob];
}

/*
d_compress_knob_from_name
  Resolve a qualified knob name ("zstd.window_log") to its index.  The reverse
of d_compress_knob_name over the same table, which is what a config file, a
CLI, and the interpreter's `djinterp` addressing all need.

Parameter(s):
  _name:     the qualified name; may be null, which never matches.
  _out_knob: receives the index on success; untouched on failure.
Return:
  1 when the name resolved, 0 otherwise.
*/
int
d_compress_knob_from_name(
    const char*           _name,
    enum dj_compress_knob* _out_knob
)
{
    int i;

    if ( (_name == NULL) ||
         (_out_knob == NULL) )
    {
        return 0;
    }

    for (i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        if (strcmp(_name, d_internal_knob_names[i]) == 0)
        {
            *_out_knob = (enum dj_compress_knob)i;

            return 1;
        }
    }

    return 0;
}

/*
d_compress_options_knob_get
  Read one knob by index.

  The read is a memcpy through the computed offset rather than a cast of the
struct to int32_t* followed by an index.  The cast is what everyone writes and
it is not well defined in C++ - accessing a struct's members through an
unrelated pointer type is an aliasing violation there even when every member
happens to be that type.  memcpy is defined in both languages and compiles to
the same load.

Parameter(s):
  _options: the set to read; may be null, which reads as UNSET.
  _knob:    the knob to read.
Return:
  The knob's value, or D_COMPRESS_KNOB_UNSET for a null set or an
out-of-range index.
*/
int32_t
d_compress_options_knob_get(
    const struct dj_compress_options* _options,
    enum dj_compress_knob             _knob
)
{
    int32_t value;

    if ( (_options == NULL) ||
         ((int)_knob < 0)   ||
         ((int)_knob >= D_COMPRESS_KNOB_COUNT) )
    {
        return D_COMPRESS_KNOB_UNSET;
    }

    memcpy(&value,
           ((const unsigned char*)_options) + d_compress_knob_offset(_knob),
           sizeof(int32_t));

    return value;
}

/*
d_compress_options_knob_set
  Write one knob by index.

Parameter(s):
  _options: the set to modify; may be null, which does nothing.
  _knob:    the knob to write.
  _value:   the value to store; D_COMPRESS_KNOB_UNSET restores it to pristine.
Return:
  1 when the write happened, 0 for a null set or an out-of-range index.
*/
int
d_compress_options_knob_set(
    struct dj_compress_options* _options,
    enum dj_compress_knob       _knob,
    int32_t                    _value
)
{
    if ( (_options == NULL) ||
         ((int)_knob < 0)   ||
         ((int)_knob >= D_COMPRESS_KNOB_COUNT) )
    {
        return 0;
    }

    memcpy(((unsigned char*)_options) + d_compress_knob_offset(_knob),
           &_value,
           sizeof(int32_t));

    return 1;
}


// =============================================================================
// IV.  OPTION OPERATIONS
// =============================================================================

/*
d_compress_options_init
  Set every knob to UNSET.  Produces the same bytes as
D_COMPRESS_OPTIONS_INIT; the macro is for static storage, this is for a set
already in hand.

Parameter(s):
  _options: the set to reset; may be null, which does nothing.
Return:
  none.
*/
void d_compress_options_init(
    struct dj_compress_options* _options
)
{
    int i;

    if (_options == NULL)
    {
        return;
    }

    for (i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        (void)d_compress_options_knob_set(_options,
                                          (enum dj_compress_knob)i,
                                          D_COMPRESS_KNOB_UNSET);
    }

    return;
}

/*
d_compress_options_equal
  Whether two sets are knob-for-knob identical.

  A loop over the knob table rather than a memcmp: memcmp would be correct
here today, because the struct is asserted to have no padding, but it would
become silently wrong the moment a member of another type is added, and it
would compare padding bytes that no operation sets.  The loop stays correct
under both changes.

Parameter(s):
  _a: the first set; may be null.
  _b: the second set; may be null.
Return:
  1 when both are null or every knob matches, 0 otherwise.  A null set never
equals a non-null one, even a pristine one - absence and pristine are
different answers.
*/
int d_compress_options_equal(
    const struct dj_compress_options* _a,
    const struct dj_compress_options* _b
)
{
    int i;

    if ( (_a == NULL) ||
         (_b == NULL) )
    {
        return (_a == _b) ? 1 : 0;
    }

    for (i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        enum dj_compress_knob k = (enum dj_compress_knob)i;

        if (d_compress_options_knob_get(_a, k) !=
            d_compress_options_knob_get(_b, k))
        {
            return 0;
        }
    }

    return 1;
}

/*
d_compress_options_are_default
  Whether nothing anywhere in the set has been touched.

Parameter(s):
  _options: the set to inspect; may be null, which is not pristine.
Return:
  1 when every knob is still UNSET, 0 otherwise.
*/
int d_compress_options_are_default(
    const struct dj_compress_options* _options
)
{
    int i;

    if (_options == NULL)
    {
        return 0;
    }

    for (i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        if (d_compress_options_knob_get(_options, (enum dj_compress_knob)i) !=
            D_COMPRESS_KNOB_UNSET)
        {
            return 0;
        }
    }

    return 1;
}

/*
d_compress_options_diff
  The knobs that differ between two sets.

  Counting and listing are the same walk, so passing a null _out_knobs asks
only for the count and a caller can size an array before filling it.  The
return value is the TOTAL number of differences, not the number written, so a
caller can detect truncation by comparing it against _out_capacity.

Parameter(s):
  _a:            the first set.
  _b:            the second set.
  _out_knobs:    receives the differing indices; may be null to count only.
  _out_capacity: how many indices _out_knobs holds.
Return:
  The total number of differing knobs, which may exceed _out_capacity.
*/
size_t
d_compress_options_diff(
    const struct dj_compress_options* _a,
    const struct dj_compress_options* _b,
    enum dj_compress_knob*            _out_knobs,
    size_t                           _out_capacity
)
{
    size_t found = 0;
    int    i;

    if ( (_a == NULL) ||
         (_b == NULL) )
    {
        return 0;
    }

    for (i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        enum dj_compress_knob k = (enum dj_compress_knob)i;

        if (d_compress_options_knob_get(_a, k) !=
            d_compress_options_knob_get(_b, k))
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


// =============================================================================
// V.   THE DEFAULT TABLE
// =============================================================================
//   *** PROVISIONAL.  This table is the ONE place a default value is decided,
//   *** and the values below are placeholders pending a compression chapter in
//   *** the .tex corpus.  There is no such chapter today, so these numbers are
//   *** conventional defaults rather than normative ones.
//   ***
//   *** What is NOT provisional is that the table exists and that both
//   *** language faces read it.  Letting each backend supply its own default
//   *** would make the output depend on which library version happened to be
//   *** linked - parity failing for environmental reasons, which is the
//   *** defect already recorded against the BUILTIN backend.  Pinning the
//   *** values here makes that impossible; deciding WHICH values is a
//   *** separate, cheap, one-place edit once the chapter lands.
//
//   A knob whose default is UNSET is deliberately left unresolved: it means
// "this codec has no cross-implementation default worth pinning", and the
// backend leaf omits the parameter entirely rather than passing a number.
// That is different from pinning a value, and the distinction is why the
// table stores UNSET rather than 0.

// d_internal_knob_defaults
//   table: the resolved value of each knob, indexed by dj_compress_knob.
static const int32_t d_internal_knob_defaults[D_COMPRESS_KNOB_COUNT] =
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
  Map the generic effort onto a codec's own scale.

  The generic scale is 0-9.  A codec whose native range differs is mapped here,
once, rather than at each call site - which is what stops one caller sending
brotli a level of 9 (mid-range) while another sends it 11 (maximum) and both
believing they asked for "best".

Parameter(s):
  _codec:         the codec whose scale is wanted.
  _generic_level: a value on the 0-9 generic scale, or UNSET for the default.
Return:
  The level to hand that codec, clamped into its native range.
*/
int32_t
d_compress_resolve_level(
    enum dj_codec_id _codec,
    int32_t         _generic_level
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
            // bzip2's level IS its block size in units of 100k, 1-9.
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

/*
d_internal_codec_owns_knob
  Whether a knob belongs to a codec, accounting for the shared families.

  d_compress_knob_codec reports the knob's DECLARED owner, which is what a diff
report wants to print.  Resolution needs a wider question, because two of the
codec families share one knob block:

    deflate / zlib / gzip   one encoder, three framings, one set of DEFLATE
                            knobs - windowBits selects the framing and is not
                            a separate tuning surface
    xz                      carries the lzma block

  Asking only the declared owner is what makes `resolve` leave DEFLATE knobs
UNSET when the target is gzip, so the encoder is handed INT32_MIN as its
memLevel and fails at init.  That is exactly the bug this function exists to
prevent, and it is invisible through the ZIP path - which dispatches on
DEFLATE and so resolves correctly by accident.

Parameter(s):
  _codec: the codec being resolved for.
  _knob:  the knob in question.
Return:
  1 when _codec's encoder reads _knob, 0 otherwise.
*/
static int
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
static void
d_internal_compress_pin_defaults(
    enum dj_codec_id            _codec,
    struct dj_compress_options* _work
)
{
    for (int i = 0; i < D_COMPRESS_KNOB_COUNT; ++i)
    {
        const enum dj_compress_knob k = (enum dj_compress_knob)i;

        // the generic level, a knob of another codec, or one already set
        if ( (k == D_COMPRESS_KNOB_LEVEL)                ||
             (!d_internal_codec_owns_knob(_codec, k))    ||
             (d_compress_options_knob_get(_work, k) !=
              D_COMPRESS_KNOB_UNSET) )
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
                                              d_internal_knob_defaults[i]);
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
static void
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
         (d_compress_options_knob_get(_in, own) == D_COMPRESS_KNOB_UNSET) )
    {
        const int32_t level =
            d_compress_options_knob_get(_work, D_COMPRESS_KNOB_LEVEL);

        (void)d_compress_options_knob_set(_work,
                                          own,
                                          d_compress_resolve_level(_codec,
                                                                   level));
    }

    return;
}

/*
d_compress_options_resolve
  Produce a fully specified option set from one that may carry UNSET knobs.

  Only the knobs belonging to _codec are resolved, plus the generic effort.
Knobs owned by other codecs are copied through untouched: resolving them would
report spurious differences against a set the caller never touched, and would
make "is this pristine?" answer differently before and after a call that has
nothing to do with them.

  Both language faces call this before dispatching, which is what guarantees C
and C++ hand a backend byte-identical parameters.

Parameter(s):
  _codec: the codec the set is being resolved for.
  _in:    the set to resolve; may be null, which resolves as fully pristine.
  _out:   receives the resolved set; must not be null and may alias _in.
Return:
  D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT for a null _out or an
unknown codec.
*/
enum dj_pack_status
d_compress_options_resolve(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _in,
    struct dj_compress_options*       _out
)
{
    struct dj_compress_options work;

    if ( (_out == NULL) ||
         (!D_CODEC_ID_IS_VALID(_codec)) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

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
    if (d_compress_options_knob_get(&work, D_COMPRESS_KNOB_LEVEL) ==
        D_COMPRESS_KNOB_UNSET)
    {
        (void)d_compress_options_knob_set(
            &work, D_COMPRESS_KNOB_LEVEL, D_COMPRESS_LEVEL_DEFAULT);
    }

    d_internal_compress_pin_defaults(_codec, &work);
    d_internal_compress_own_level(_codec, _in, &work);

    *_out = work;

    return D_PACK_STATUS_OK;
}

// dj_internal_knob_range
//   struct: one knob's permitted interval, for the validation table below.
struct dj_internal_knob_range
{
    enum dj_compress_knob    knob;
    int32_t                 low;
    int32_t                 high;
};

// d_internal_knob_ranges
//   table: the knobs whose domain is a bounded interval, with that interval.
// A knob absent from this table is unconstrained beyond its type - either
// because its range is a backend detail (dict_size, job_size) or because the
// value is a member of a constant set the caller cannot mistype without also
// mistyping the enumerator.
static const struct dj_internal_knob_range
d_internal_knob_ranges[] =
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
  Whether every knob relevant to a codec is inside its permitted range.

  Reports the FIRST offending knob rather than a count, because a caller's next
action is to name it in a message; a caller wanting all of them walks the knobs
itself. Validation is separate from resolution on purpose: resolve fills gaps,
validate judges what is there, and a set can be fully resolved and still
invalid if a caller wrote a number by hand.

Parameter(s):
  _options:      the set to check; may be null, which is trivially valid.
  _codec:        the codec whose ranges apply.
  _out_offender: receives the first out-of-range knob; may be null.
Return:
  D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT naming the offender.
*/
enum dj_pack_status
d_compress_options_validate(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _options,
    enum dj_compress_knob*            _out_offender
)
{
    size_t n = sizeof(d_internal_knob_ranges) /
               sizeof(d_internal_knob_ranges[0]);
    size_t i;

    if (_options == NULL)
    {
        return D_PACK_STATUS_OK;
    }
    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0; i < n; ++i)
    {
        int32_t v;

        if ( (d_internal_knob_ranges[i].knob != D_COMPRESS_KNOB_LEVEL) &&
             (!d_internal_codec_owns_knob(_codec,
                                          d_internal_knob_ranges[i].knob)) )
        {
            continue;
        }

        v = d_compress_options_knob_get(_options,
                                        d_internal_knob_ranges[i].knob);

        if (v == D_COMPRESS_KNOB_UNSET)
        {
            continue;
        }
        if ( (v < d_internal_knob_ranges[i].low) ||
             (v > d_internal_knob_ranges[i].high) )
        {
            if (_out_offender != NULL)
            {
                *_out_offender = d_internal_knob_ranges[i].knob;
            }

            return D_PACK_STATUS_INVALID_ARGUMENT;
        }
    }

    return D_PACK_STATUS_OK;
}


// =============================================================================
// VI.  AVAILABILITY
// =============================================================================
//   The only place env_compress.h's compile-time flags become runtime answers.
// Everything above this line behaves identically on every build.

/*
d_codec_is_available
  Whether this build can both compress and decompress with a codec.

Parameter(s):
  _codec: the codec to query.
Return:
  1 when the codec is fully usable, 0 otherwise.  STORE is always 1.
*/
int
d_codec_is_available(
    enum dj_codec_id _codec
)
{
    return ( d_codec_can_compress(_codec) &&
             d_codec_can_decompress(_codec) ) ? 1 : 0;
}

/*
d_codec_can_compress
  Whether this build can produce a stream in a codec.

  Brotli is the one codec whose two directions are detected separately, because
its encoder and decoder are separate libraries and a build may legitimately
carry only one.  Reporting a half-present brotli as "available" would turn a
formal answer into a backend error at the worst moment.

Parameter(s):
  _codec: the codec to query.
Return:
  1 when compression is possible, 0 otherwise.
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
            // the zlib WRAPPER, not the raw stream: a provider can supply raw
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
  Whether this build can consume a stream in a codec.

Parameter(s):
  _codec: the codec to query.
Return:
  1 when decompression is possible, 0 otherwise.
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
  Which library provides a codec on this build.

Parameter(s):
  _codec: the codec to query.
Return:
  A D_ENV_COMPRESSION_CODEC_* constant, or D_ENV_COMPRESSION_CODEC_NONE.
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
  The name of the library providing a codec.

Parameter(s):
  _codec: the codec to query.
Return:
  A static, NUL-terminated backend name.  "builtin" for STORE, which needs no
library, and "none" for a codec this build cannot perform.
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
  The codecs this build can perform, in enumeration order.

Parameter(s):
  _out_codecs:   receives the codecs; may be null to count only.
  _out_capacity: how many entries _out_codecs holds.
Return:
  The total number available, which may exceed _out_capacity.
*/
size_t
d_codec_available_list(
    enum dj_codec_id* _out_codecs,
    size_t           _out_capacity
)
{
    size_t found = 0;
    int    i;

    for (i = 0; i < D_CODEC_ID_COUNT; ++i)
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


// =============================================================================
// VII. SIGNATURES AND CRC32
// =============================================================================

/*
d_codec_signature_length
  How many leading bytes are needed to recognise a codec's framing.

Parameter(s):
  _codec: the codec to query.
Return:
  The byte count, or 0 for a codec with no fixed magic.
*/
int
d_codec_signature_length(
    enum dj_codec_id _codec
)
{
    switch (_codec)
    {
        case D_CODEC_ID_ZLIB:   { return 2; }
        case D_CODEC_ID_GZIP:   { return 3; }
        case D_CODEC_ID_BZIP2:  { return 3; }
        case D_CODEC_ID_XZ:     { return 6; }
        case D_CODEC_ID_ZSTD:   { return 4; }
        case D_CODEC_ID_LZ4:    { return 4; }
        default:                { return 0; }
    }
}

/*
d_codec_signature_matches
  Whether a buffer opens with a codec's framing.

  store, raw DEFLATE and brotli answer 1 unconditionally: none of the three has
a fixed magic number, so there is nothing to check and reporting a mismatch
would be an invention.  A conformance test should assert this rather than treat
it as a gap.

  The zlib check is not a magic number but a validity rule: the first byte's
low nibble must be 8 (the DEFLATE method), the window field must be in range,
and the two-byte header must be a multiple of 31.  That is as strong as a zlib
header gets, and it is why a raw DEFLATE stream can occasionally satisfy it -
which is exactly why d_codec_detect tries zlib last.

Parameter(s):
  _codec: the framing to test for.
  _data:  the buffer; may be null, which never matches.
  _size:  the buffer's length.
Return:
  1 when the buffer opens with that framing, 0 otherwise.
*/
int
d_codec_signature_matches(
    enum dj_codec_id _codec,
    const void*     _data,
    size_t          _size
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

            return ( ((p[0] & 0x0Fu) == 0x08u) &&
                     ((p[0] >> 4)    <= 0x07u) &&
                     ((header % 31u) == 0u) ) ? 1 : 0;
        }
        case D_CODEC_ID_GZIP:
        {
            return ( (p[0] == 0x1Fu) &&
                     (p[1] == 0x8Bu) &&
                     (p[2] == 0x08u) ) ? 1 : 0;
        }
        case D_CODEC_ID_BZIP2:
        {
            return ( (p[0] == 'B') &&
                     (p[1] == 'Z') &&
                     (p[2] == 'h') ) ? 1 : 0;
        }
        case D_CODEC_ID_XZ:
        {
            return ( (p[0] == 0xFDu) && (p[1] == '7') && (p[2] == 'z') &&
                     (p[3] == 'X')   && (p[4] == 'Z') && (p[5] == 0x00u) )
                 ? 1 : 0;
        }
        case D_CODEC_ID_ZSTD:
        {
            return ( (p[0] == 0x28u) && (p[1] == 0xB5u) &&
                     (p[2] == 0x2Fu) && (p[3] == 0xFDu) ) ? 1 : 0;
        }
        case D_CODEC_ID_LZ4:
        {
            return ( (p[0] == 0x04u) && (p[1] == 0x22u) &&
                     (p[2] == 0x4Du) && (p[3] == 0x18u) ) ? 1 : 0;
        }
        default:
        {
            return 1;
        }
    }
}

/*
d_codec_detect
  Identify a stream from its opening bytes.

  Ordered strongest signature first.  zlib is tried LAST among the framed
codecs because its check is a validity rule rather than a magic number and can
be satisfied by chance; the four-and-six byte magics cannot.  The three codecs
with no framing at all are never detected, which is correct - an unframed
stream is indistinguishable from arbitrary data and claiming otherwise would be
a guess presented as a fact.

Parameter(s):
  _data:      the buffer to inspect.
  _size:      its length.
  _out_codec: receives the codec on success; untouched on failure.
Return:
  1 when a framing was recognised, 0 otherwise.
*/
int
d_codec_detect(
    const void*      _data,
    size_t           _size,
    enum dj_codec_id* _out_codec
)
{
    static const enum dj_codec_id order[] =
    {
        D_CODEC_ID_XZ,   D_CODEC_ID_ZSTD, D_CODEC_ID_LZ4,
        D_CODEC_ID_GZIP, D_CODEC_ID_BZIP2, D_CODEC_ID_ZLIB
    };

    size_t n = sizeof(order) / sizeof(order[0]);
    size_t i;

    if ( (_data == NULL) ||
         (_out_codec == NULL) )
    {
        return 0;
    }

    for (i = 0; i < n; ++i)
    {
        if (d_codec_signature_matches(order[i], _data, _size))
        {
            *_out_codec = order[i];

            return 1;
        }
    }

    return 0;
}

/*
d_pack_crc32
  The IEEE 802.3 CRC-32 the gzip trailer and every ZIP record carry.

  Computed from the reflected polynomial on the fly rather than from a stored
256-entry table.  The table is four times faster and costs a kilobyte of
mutable-or-generated state in a file that otherwise has none; this is not on a
hot path (it runs once per entry, over data a codec has already walked several
times), so the simpler thing wins.  If profiling ever says otherwise, the
replacement is a static const table and nothing else changes.

  Seed a fresh computation with 0.  The seed and return are the RUNNING value,
so a caller may checksum a stream in pieces by feeding each result forward.

Parameter(s):
  _seed: 0 to begin, or the previous result to continue.
  _data: the bytes to fold in; may be null when _size is 0.
  _size: how many bytes.
Return:
  The running CRC-32.
*/
uint32_t d_pack_crc32(
    uint32_t    _seed,
    const void* _data,
    size_t      _size
)
{
    const unsigned char* p = (const unsigned char*)_data;
    uint32_t             c = _seed ^ 0xFFFFFFFFu;
    size_t               i;
    int                  b;

    if ( (p == NULL) ||
         (_size == 0u) )
    {
        return _seed;
    }

    for (i = 0; i < _size; ++i)
    {
        c ^= (uint32_t)p[i];

        for (b = 0; b < 8; ++b)
        {
            uint32_t mask = (uint32_t)(0u - (c & 1u));

            c = (c >> 1) ^ (0xEDB88320u & mask);
        }
    }

    return (c ^ 0xFFFFFFFFu);
}


// =============================================================================
// VIII. SINK ADAPTERS
// =============================================================================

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

/*
d_internal_tee_write
  The tee sink's write: count the bytes, then forward them to an inner sink.

  This is how a transform reports the size it produced without depending on
what the caller's sink does with the bytes.  A caller's sink may be a file, a
socket, or a growable buffer, and none of them is obliged to be countable; the
tee makes the count the transform's own business.

Parameter(s):
  _context: a struct dj_internal_tee.
  _data:    the bytes offered.
  _size:    how many.
Return:
  What the inner sink accepted, so a short write still propagates.
*/
static
size_t d_internal_tee_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_internal_tee* t = (struct dj_internal_tee*)_context;
    size_t                 taken;

    if ( (t == NULL) ||
         (t->inner.write == NULL) )
    {
        return 0;
    }

    taken = t->inner.write(t->inner.context, _data, _size);
    t->total += taken;

    return taken;
}

/*
d_internal_tee_bind
  Wrap a sink so the bytes passing through it are counted.

Parameter(s):
  _tee:   the tee context to initialise.
  _inner: the sink to forward to.
Return:
  A sink that counts and forwards.
*/
static
struct dj_pack_sink d_internal_tee_bind(
    struct dj_internal_tee* _tee,
    struct dj_pack_sink     _inner
)
{
    struct dj_pack_sink s;

    _tee->inner = _inner;
    _tee->total = 0u;

    s.write   = &d_internal_tee_write;
    s.context = _tee;

    return s;
}

/*
d_internal_emit
  Push bytes to a sink, mapping a refusal onto this module's status vocabulary.
The one place a sink failure becomes a dj_pack_status.

Parameter(s):
  _sink: the destination.
  _data: the bytes.
  _size: how many.
Return:
  D_PACK_STATUS_OK, or D_PACK_STATUS_SINK_ERROR.
*/
static enum dj_pack_status
d_internal_emit(
    struct dj_pack_sink _sink,
    const void*        _data,
    size_t             _size
)
{
    return d_sink_emit(_sink, _data, _size)
         ? D_PACK_STATUS_OK
         : D_PACK_STATUS_SINK_ERROR;
}


// =============================================================================
// IX.  BACKEND LEAVES
// =============================================================================
//   The only environment-dependent section.  Each codec is one compress leaf
// and one decompress leaf, guarded by its cfg_compress.h value - detected AND
// wanted - so a codec the build excluded is not compiled; an absent codec
// gets a stub returning D_PACK_STATUS_UNAVAILABLE.
//
//   Every leaf has the same signature and the same contract: consume the whole
// input, push the whole result to the sink, return a status.  Streaming state,
// chunk sizes and backend handles are each leaf's private business.
//
//   STORE IS UNCONDITIONAL and comes first, because it is the codec that makes
// a dependency-free build a working build rather than a broken one.

//   The staging-buffer size a streaming leaf reads and writes in is
// D_INTERNAL_COMPRESS_CHUNK, D_CFG_COMPRESS_CHUNK resolved in cfg_compress.h.
// Its default, 64 KiB, matches the chunk test_compress.hpp's large payloads
// are chosen to exceed, so the multi-chunk path is exercised by the standard
// corpus.

/*
d_internal_store_compress
  The identity transform: copy the input to the sink unchanged.

Parameter(s):
  _in:      the input bytes.
  _in_size: how many.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK, or the sink's failure.
*/
static enum dj_pack_status
d_internal_store_compress(
    const void*        _in,
    size_t             _in_size,
    struct dj_pack_sink _sink
)
{
    return d_internal_emit(_sink, _in, _in_size);
}

// D_INTERNAL_COMPRESS_ANY_LEAF
//   resolved: 1 when a library leaf is compiled, so the helper they share is.
#define D_INTERNAL_COMPRESS_ANY_LEAF                                          \
    ( D_INTERNAL_COMPRESS_ZLIB_LEAF || D_INTERNAL_COMPRESS_BZIP2 ||           \
      D_INTERNAL_COMPRESS_LZMA || D_INTERNAL_COMPRESS_BROTLI_ENCODE ||        \
      D_INTERNAL_COMPRESS_BROTLI_DECODE )

// D_INTERNAL_COMPRESS_DECODE_LEAF
//   resolved: 1 when a leaf that decodes is compiled, so d_decompress_to_sink
// has a codec to count through; without one it builds no tee.
#define D_INTERNAL_COMPRESS_DECODE_LEAF                                       \
    ( D_INTERNAL_COMPRESS_ZLIB_LEAF || D_INTERNAL_COMPRESS_BZIP2 ||           \
      D_INTERNAL_COMPRESS_LZMA || D_INTERNAL_COMPRESS_BROTLI_DECODE )

#if D_INTERNAL_COMPRESS_ANY_LEAF

/*
d_internal_unconst
  Drop a const qualifier through a union.

  zlib before 1.2.5.2 declares next_in as a non-const Bytef*, and bzip2's
next_in is a char*, so a const input cannot be assigned to either directly.  A
cast would work and would also silence a genuine diagnostic everywhere else in
the file; routing it through a union confines the conversion to one named,
commented function that a reader can audit.  The bytes are never written
through the result.

Parameter(s):
  _p: the pointer to unqualify.
Return:
  The same address, without const.
*/
static
void* d_internal_unconst(
    const void* _p
)
{
    union
    {
        const void* in;
        void*       out;
    }
    u;

    u.in = _p;

    return u.out;
}

#endif  // D_INTERNAL_COMPRESS_ANY_LEAF

#if D_INTERNAL_COMPRESS_ZLIB_LEAF

// std
#include <stdlib.h>  // malloc, free: a gzip header's name
// zlib
#include <zlib.h>

/*
d_internal_zlib_window_bits
  Translate a codec and its resolved DEFLATE knobs into zlib's windowBits,
whose sign and offset select the framing: negative is raw DEFLATE, 8-15 is a
zlib wrapper, and +16 is a gzip wrapper.  Collapsing the three framings onto
one parameter is a zlib convention and not an obvious one, so it is done here
once rather than at three call sites.

Parameter(s):
  _codec:   DEFLATE, ZLIB or GZIP.
  _options: a resolved option set.
Return:
  The windowBits value to hand deflateInit2 / inflateInit2.
*/
static int
d_internal_zlib_window_bits(
    enum dj_codec_id                  _codec,
    const struct dj_compress_options* _options
)
{
    int32_t bits = d_compress_options_knob_get(
        _options, D_COMPRESS_KNOB_DEFLATE_WINDOW_BITS);

    if ( (bits == D_COMPRESS_KNOB_UNSET) ||
         (bits < 9) || (bits > 15) )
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

/*
d_internal_zlib_default_os
  The OS byte zlib writes in a gzip header of its own choosing, read from the
header of an empty stream: zlib's own value on this platform, not a copy of
its table.

Return:
  The byte, or D_GZIP_OS_UNKNOWN when zlib can't make the stream.
*/
static int
d_internal_zlib_default_os(void)
{
    unsigned char out[32];
    z_stream      zs;
    int           os = D_GZIP_OS_UNKNOWN;

    memset(&zs, 0, sizeof(zs));

    if (deflateInit2(&zs, Z_DEFAULT_COMPRESSION, Z_DEFLATED, MAX_WBITS + 16,
                     8, Z_DEFAULT_STRATEGY) != Z_OK)
    {
        return os;
    }

    zs.next_out  = out;
    zs.avail_out = (uInt)sizeof(out);

    // an empty gzip stream is 20 bytes; OS is the header's tenth
    if ( (deflate(&zs, Z_FINISH) == Z_STREAM_END) &&
         (zs.total_out > 9u) )
    {
        os = (int)out[9];
    }

    (void)deflateEnd(&zs);

    return os;
}

/*
d_internal_gzip_os_byte
  The OS byte a gzip header gets.  Each level defers to the next with
D_GZIP_OS_DEFAULT: the header's own byte, then the option set's gzip.os, then
the build's D_CFG_COMPRESS_GZIP_OS.  D_GZIP_OS_ZLIB means zlib's byte, and so
does a gzip.os left UNSET, which only a build with D_CFG_COMPRESS_PIN_DEFAULTS
off leaves: that build leaves every default to the backend.

Parameter(s):
  _header_os: the header's os.
  _options:   the resolved option set.
Return:
  The byte, 0 to 255.
*/
static int
d_internal_gzip_os_byte(
    int32_t                           _header_os,
    const struct dj_compress_options* _options
)
{
    int32_t os = _header_os;

    if (os == D_GZIP_OS_DEFAULT)
    {
        os = d_compress_options_knob_get(_options, D_COMPRESS_KNOB_GZIP_OS);
    }

    if (os == D_GZIP_OS_DEFAULT)
    {
        os = D_INTERNAL_COMPRESS_GZIP_OS;
    }

    if ( (os == D_GZIP_OS_ZLIB) ||
         (os < 0) ||
         (os > 255) )
    {
        return d_internal_zlib_default_os();
    }

    return (int)os;
}

/*
d_internal_zlib_set_header
  Hand zlib the gzip header to write, after deflateInit2 and before the first
deflate.  zlib reads _gh and the name while it writes the header, so both
must outlive the deflate calls.

Parameter(s):
  _zs:      the deflate stream, initialised for gzip.
  _header:  the header asked for; its name has no NUL (checked by the caller).
  _options: the resolved option set, for the OS byte's gzip.os.
  _gh:      receives zlib's header record.
  _name:    receives a NUL-terminated copy of the name, to free after
            deflate; NULL when there is no name.
Return:
  D_PACK_STATUS_OK, D_PACK_STATUS_NO_MEMORY, or D_PACK_STATUS_BACKEND_ERROR.
*/
static enum dj_pack_status
d_internal_zlib_set_header(
    z_stream*                         _zs,
    const struct dj_gzip_header*      _header,
    const struct dj_compress_options* _options,
    gz_header*                        _gh,
    char**                            _name
)
{
    memset(_gh, 0, sizeof(*_gh));
    *_name = NULL;

    if (_header->name.length > 0u)
    {
        *_name = (char*)malloc(_header->name.length + 1u);

        if (*_name == NULL)
        {
            return D_PACK_STATUS_NO_MEMORY;
        }

        memcpy(*_name, _header->name.data, _header->name.length);
        (*_name)[_header->name.length] = '\0';
        _gh->name = (Bytef*)*_name;
    }

    _gh->time = (uLong)_header->mtime;
    _gh->os   = d_internal_gzip_os_byte(_header->os, _options);

    return (deflateSetHeader(_zs, _gh) == Z_OK)
         ? D_PACK_STATUS_OK
         : D_PACK_STATUS_BACKEND_ERROR;
}

/*
d_internal_zlib_get_header
  Ask zlib to record the gzip header it reads, after inflateInit2 and before
the first inflate.  With no buffer for the name, a one-byte stand-in of no
capacity still shows whether the stream has one.

Parameter(s):
  _zs:       the inflate stream, initialised for gzip.
  _gh:       receives zlib's header record.
  _name:     the caller's buffer for FNAME; may be NULL.
  _capacity: its size, NUL included; clamped to what zlib can address.
  _stand_in: a byte to point at when _name is NULL.
*/
static void
d_internal_zlib_get_header(
    z_stream*  _zs,
    gz_header* _gh,
    char*      _name,
    size_t     _capacity,
    char*      _stand_in
)
{
    memset(_gh, 0, sizeof(*_gh));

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

    (void)inflateGetHeader(_zs, _gh);

    return;
}

/*
d_internal_zlib_take_header
  Fill the caller's header from what zlib read.  zlib clears gz_header's name
when the stream has none, and copies at most name_max bytes, ending in a NUL
only when it fits.

Parameter(s):
  _gh:       zlib's header record, done.
  _name:     the caller's buffer; may be NULL.
  _capacity: its size, as given to d_internal_zlib_get_header.
  _header:   receives the name, time and OS byte.
*/
static void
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

/*
d_internal_zlib_compress
  The DEFLATE-family compress leaf, serving raw DEFLATE, zlib and gzip - one
implementation with one framing parameter, rather than three near-copies.

Parameter(s):
  _codec:   DEFLATE, ZLIB or GZIP.
  _in:      the input bytes.
  _in_size: how many.
  _options: a resolved option set.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK, or a mechanical status describing the failure.
*/
static enum dj_pack_status
d_internal_zlib_compress(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    const struct dj_gzip_header*      _header
)
{
    static const struct dj_gzip_header none = D_GZIP_HEADER_NONE;
    unsigned char       stage[D_INTERNAL_COMPRESS_CHUNK];
    z_stream            zs;
    gz_header           gh;
    char*               name   = NULL;
    enum dj_pack_status status = D_PACK_STATUS_OK;
    int                 rc;

    memset(&zs, 0, sizeof(zs));

    rc = deflateInit2(
        &zs,
        (int)d_compress_resolve_level(
            _codec,
            d_compress_options_knob_get(_options, D_COMPRESS_KNOB_LEVEL)),
        Z_DEFLATED,
        d_internal_zlib_window_bits(_codec, _options),
        (int)d_compress_options_knob_get(_options,
                                         D_COMPRESS_KNOB_DEFLATE_MEM_LEVEL),
        (int)d_compress_options_knob_get(_options,
                                         D_COMPRESS_KNOB_DEFLATE_STRATEGY));

    if (rc != Z_OK)
    {
        return (rc == Z_MEM_ERROR)
             ? D_PACK_STATUS_NO_MEMORY
             : D_PACK_STATUS_BACKEND_ERROR;
    }

    // gzip always writes its header through zlib's record, so the OS byte is
    // the option set's and not zlib's: with no header asked for, the record
    // is one with no name and no time, which changes that byte and no other
    if (_codec == D_CODEC_ID_GZIP)
    {
        status = d_internal_zlib_set_header(
            &zs,
            (_header != NULL) ? _header : &none,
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

    do
    {
        zs.next_out  = stage;
        zs.avail_out = (uInt)sizeof(stage);

        rc = deflate(&zs, Z_FINISH);

        if ( (rc != Z_OK)          &&
             (rc != Z_STREAM_END)  &&
             (rc != Z_BUF_ERROR) )
        {
            status = D_PACK_STATUS_BACKEND_ERROR;
            break;
        }

        status = d_internal_emit(_sink, stage,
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

/*
d_internal_zlib_decompress
  The DEFLATE-family decompress leaf.

Parameter(s):
  _codec:   DEFLATE, ZLIB or GZIP.
  _in:      the compressed bytes.
  _in_size: how many.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is malformed;
D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
*/
static enum dj_pack_status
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
    unsigned char       stage[D_INTERNAL_COMPRESS_CHUNK];
    z_stream            zs;
    gz_header           gh;
    char                stand_in = '\0';
    size_t              capacity = _name_capacity;
    enum dj_pack_status status   = D_PACK_STATUS_OK;
    int                 rc;

    memset(&zs, 0, sizeof(zs));

    rc = inflateInit2(&zs, d_internal_zlib_window_bits(_codec, NULL));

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

    if (_header != NULL)
    {
        d_internal_zlib_get_header(&zs, &gh, _name, capacity, &stand_in);
    }

    zs.next_in  = (Bytef*)d_internal_unconst(_in);
    zs.avail_in = (uInt)_in_size;

    for (;;)
    {
        zs.next_out  = stage;
        zs.avail_out = (uInt)sizeof(stage);

        rc = inflate(&zs, Z_NO_FLUSH);

        if ( (rc == Z_DATA_ERROR) ||
             (rc == Z_NEED_DICT) )
        {
            status = D_PACK_STATUS_CORRUPT_INPUT;
            break;
        }
        if (rc == Z_MEM_ERROR)
        {
            status = D_PACK_STATUS_NO_MEMORY;
            break;
        }

        status = d_internal_emit(_sink, stage,
                                 sizeof(stage) - (size_t)zs.avail_out);

        if (status != D_PACK_STATUS_OK)
        {
            break;
        }
        if (rc == Z_STREAM_END)
        {
            break;
        }
        if ( (rc == Z_BUF_ERROR) &&
             (zs.avail_in == 0u) )
        {
            status = D_PACK_STATUS_TRUNCATED_INPUT;
            break;
        }
    }

    if ( (_header != NULL) &&
         (status == D_PACK_STATUS_OK) )
    {
        d_internal_zlib_take_header(&gh, _name, capacity, _header);
    }

    (void)inflateEnd(&zs);

    return status;
}

#endif  // zlib family


#if D_INTERNAL_COMPRESS_BZIP2

// bzip2
#include <bzlib.h>  // BZ2_bz*
#include <limits.h>  // UINT_MAX

/*
d_internal_bzip2_status
  Translate a libbz2 failure into the kernel's status.

Parameter(s):
  _rc: a BZ_* result that is not a success.
Return:
  The matching mechanical or formal status.
*/
static enum dj_pack_status
d_internal_bzip2_status(
    int _rc
)
{
    switch (_rc)
    {
        case BZ_MEM_ERROR:        { return D_PACK_STATUS_NO_MEMORY; }
        case BZ_DATA_ERROR:
        case BZ_DATA_ERROR_MAGIC: { return D_PACK_STATUS_CORRUPT_INPUT; }
        case BZ_UNEXPECTED_EOF:   { return D_PACK_STATUS_TRUNCATED_INPUT; }
        case BZ_PARAM_ERROR:      { return D_PACK_STATUS_INVALID_ARGUMENT; }
        default:                  { return D_PACK_STATUS_BACKEND_ERROR; }
    }
}

/*
d_internal_bzip2_feed
  Give libbz2 the next run of input when it has taken the last. Its counts are
unsigned int, so an input past UINT_MAX goes in several runs.

Parameter(s):
  _bz:   the stream.
  _next: the input not yet given; advanced.
  _left: how much of it; reduced.
*/
static void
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

/*
d_internal_bzip2_compress
  The bzip2 compress leaf: the block size (bzip2's own level), the work factor
and the verbosity, from the resolved options.

Parameter(s):
  _in:      the input bytes.
  _in_size: how many.
  _options: a resolved option set.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK, or a status describing the failure.
*/
static enum dj_pack_status
d_internal_bzip2_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    char                 stage[D_INTERNAL_COMPRESS_CHUNK];
    bz_stream            bz;
    const unsigned char* next   = (const unsigned char*)_in;
    size_t               left   = _in_size;
    enum dj_pack_status  status = D_PACK_STATUS_OK;
    int                  rc;

    memset(&bz, 0, sizeof(bz));

    rc = BZ2_bzCompressInit(
        &bz,
        (int)d_compress_options_knob_get(_options,
                                         D_COMPRESS_KNOB_BZIP2_BLOCK_SIZE_100K),
        (int)d_compress_options_knob_get(_options,
                                         D_COMPRESS_KNOB_BZIP2_VERBOSITY),
        (int)d_compress_options_knob_get(_options,
                                         D_COMPRESS_KNOB_BZIP2_WORK_FACTOR));

    if (rc != BZ_OK)
    {
        return d_internal_bzip2_status(rc);
    }

    for (;;)
    {
        d_internal_bzip2_feed(&bz, &next, &left);

        bz.next_out  = stage;
        bz.avail_out = (unsigned int)sizeof(stage);

        // BZ_FINISH once the last run is given; libbz2 takes what is left
        rc = BZ2_bzCompress(&bz, (left == 0u) ? BZ_FINISH : BZ_RUN);

        if ( (rc != BZ_RUN_OK)    &&
             (rc != BZ_FINISH_OK) &&
             (rc != BZ_STREAM_END) )
        {
            status = d_internal_bzip2_status(rc);
            break;
        }

        status = d_internal_emit(_sink, stage,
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

/*
d_internal_bzip2_decompress
  The bzip2 decompress leaf. The first stream is decoded; bytes after it are
not read, as the DEFLATE leaf leaves a second gzip member.

Parameter(s):
  _in:      the compressed bytes.
  _in_size: how many.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is malformed;
D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
*/
static enum dj_pack_status
d_internal_bzip2_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    char                 stage[D_INTERNAL_COMPRESS_CHUNK];
    bz_stream            bz;
    const unsigned char* next   = (const unsigned char*)_in;
    size_t               left   = _in_size;
    enum dj_pack_status  status = D_PACK_STATUS_OK;
    int                  rc;

    memset(&bz, 0, sizeof(bz));

    rc = BZ2_bzDecompressInit(&bz, 0, 0);

    if (rc != BZ_OK)
    {
        return d_internal_bzip2_status(rc);
    }

    for (;;)
    {
        d_internal_bzip2_feed(&bz, &next, &left);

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

        status = d_internal_emit(_sink, stage, produced);

        if ( (status != D_PACK_STATUS_OK) ||
             (rc == BZ_STREAM_END) )
        {
            break;
        }

        // every byte given, nothing more made, and no end: it stops short
        if ( (bz.avail_in == 0u) &&
             (left == 0u) &&
             (produced == 0u) )
        {
            status = D_PACK_STATUS_TRUNCATED_INPUT;
            break;
        }
    }

    (void)BZ2_bzDecompressEnd(&bz);

    return status;
}

#endif  // bzip2

#if D_INTERNAL_COMPRESS_LZMA

// xz
#include <lzma.h>  // lzma_*

/*
d_internal_xz_status
  Translate a liblzma failure into the kernel's status.

Parameter(s):
  _rc: an lzma_ret that is neither LZMA_OK nor LZMA_STREAM_END.
Return:
  The matching mechanical or formal status.
*/
static enum dj_pack_status
d_internal_xz_status(
    lzma_ret _rc
)
{
    switch (_rc)
    {
        case LZMA_MEM_ERROR:
        case LZMA_MEMLIMIT_ERROR:     { return D_PACK_STATUS_NO_MEMORY; }
        case LZMA_FORMAT_ERROR:
        case LZMA_DATA_ERROR:         { return D_PACK_STATUS_CORRUPT_INPUT; }
        case LZMA_BUF_ERROR:          { return D_PACK_STATUS_TRUNCATED_INPUT; }
        case LZMA_OPTIONS_ERROR:      { return D_PACK_STATUS_INVALID_ARGUMENT; }
        case LZMA_UNSUPPORTED_CHECK:  { return D_PACK_STATUS_UNSUPPORTED; }
        default:                      { return D_PACK_STATUS_BACKEND_ERROR; }
    }
}

/*
d_internal_xz_set
  Copy one resolved LZMA knob into liblzma's options, unless it is UNSET, in
which case the preset's value stands.

Parameter(s):
  _options: a resolved option set.
  _knob:    the knob.
  _field:   the field it sets.
Return:
  1 when the knob was set, 0 when it was UNSET.
*/
static int
d_internal_xz_set(
    const struct dj_compress_options* _options,
    enum dj_compress_knob             _knob,
    uint32_t*                         _field
)
{
    const int32_t value = d_compress_options_knob_get(_options, _knob);

    if (value == D_COMPRESS_KNOB_UNSET)
    {
        return 0;
    }

    *_field = (uint32_t)value;

    return 1;
}

/*
d_internal_xz_encoder
  Start an xz encoder: the preset from the generic level and the extreme flag,
the integrity check, and, where any LZMA2 knob is set, the preset's options
with those knobs over them. One thread: the knob for more is pinned, and a
request for more is refused rather than ignored.

Parameter(s):
  _strm:    the stream, LZMA_STREAM_INIT.
  _options: a resolved option set.
Return:
  D_PACK_STATUS_OK, or a status describing the failure.
*/
static enum dj_pack_status
d_internal_xz_encoder(
    lzma_stream*                      _strm,
    const struct dj_compress_options* _options
)
{
    lzma_options_lzma lz;
    lzma_filter       filters[2];
    lzma_mode         mode   = LZMA_MODE_NORMAL;
    lzma_match_finder mf     = LZMA_MF_BT4;
    uint32_t          scalar = 0u;
    int               custom = 0;
    const int32_t     level  = d_compress_resolve_level(
        D_CODEC_ID_XZ,
        d_compress_options_knob_get(_options, D_COMPRESS_KNOB_LEVEL));
    const uint32_t    preset = (uint32_t)level |
        ( (d_compress_options_knob_get(_options,
                                       D_COMPRESS_KNOB_LZMA_EXTREME) > 0)
              ? LZMA_PRESET_EXTREME : 0u );
    const lzma_check  check  = (lzma_check)d_compress_options_knob_get(
        _options, D_COMPRESS_KNOB_LZMA_CHECK);

    if (d_compress_options_knob_get(_options, D_COMPRESS_KNOB_LZMA_THREADS)
            > 1)
    {
        return D_PACK_STATUS_UNSUPPORTED;
    }
    if (lzma_lzma_preset(&lz, preset))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    custom |= d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_DICT_SIZE,
                                &lz.dict_size);
    custom |= d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_LC, &lz.lc);
    custom |= d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_LP, &lz.lp);
    custom |= d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_PB, &lz.pb);
    custom |= d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_NICE_LEN,
                                &lz.nice_len);
    custom |= d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_DEPTH,
                                &lz.depth);

    if (d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_MODE, &scalar))
    {
        mode    = (lzma_mode)scalar;
        lz.mode = mode;
        custom  = 1;
    }
    if (d_internal_xz_set(_options, D_COMPRESS_KNOB_LZMA_MF, &scalar))
    {
        mf     = (lzma_match_finder)scalar;
        lz.mf  = mf;
        custom = 1;
    }

    if (!custom)
    {
        const lzma_ret rc = lzma_easy_encoder(_strm, preset, check);

        return (rc == LZMA_OK) ? D_PACK_STATUS_OK : d_internal_xz_status(rc);
    }

    filters[0].id      = LZMA_FILTER_LZMA2;
    filters[0].options = &lz;
    filters[1].id      = LZMA_VLI_UNKNOWN;
    filters[1].options = NULL;

    const lzma_ret rc = lzma_stream_encoder(_strm, filters, check);

    return (rc == LZMA_OK) ? D_PACK_STATUS_OK : d_internal_xz_status(rc);
}

/*
d_internal_xz_run
  Drive an xz stream over the whole input to its end, emitting as it goes.

Parameter(s):
  _strm:    a started encoder or decoder.
  _in:      the input bytes.
  _in_size: how many.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK, or a status describing the failure; a decoder whose input
ends before its stream does reports D_PACK_STATUS_TRUNCATED_INPUT.
*/
static enum dj_pack_status
d_internal_xz_run(
    lzma_stream*        _strm,
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    uint8_t             stage[D_INTERNAL_COMPRESS_CHUNK];
    enum dj_pack_status status = D_PACK_STATUS_OK;

    _strm->next_in  = (const uint8_t*)_in;
    _strm->avail_in = _in_size;

    for (;;)
    {
        _strm->next_out  = stage;
        _strm->avail_out = sizeof(stage);

        const lzma_ret rc = lzma_code(_strm, LZMA_FINISH);

        if ( (rc != LZMA_OK) &&
             (rc != LZMA_STREAM_END) )
        {
            status = d_internal_xz_status(rc);
            break;
        }

        status = d_internal_emit(_sink, stage,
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

/*
d_internal_xz_compress
  The xz compress leaf.

Parameter(s):
  _in:      the input bytes.
  _in_size: how many.
  _options: a resolved option set.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK, or a status describing the failure.
*/
static enum dj_pack_status
d_internal_xz_compress(
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink
)
{
    lzma_stream               strm   = LZMA_STREAM_INIT;
    const enum dj_pack_status status = d_internal_xz_encoder(&strm, _options);

    if (status != D_PACK_STATUS_OK)
    {
        lzma_end(&strm);

        return status;
    }

    return d_internal_xz_run(&strm, _in, _in_size, _sink);
}

/*
d_internal_xz_decompress
  The xz decompress leaf: one .xz stream, with no memory limit beyond the
machine's, and every integrity check liblzma knows verified.

Parameter(s):
  _in:      the compressed bytes.
  _in_size: how many.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is malformed;
D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
*/
static enum dj_pack_status
d_internal_xz_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    lzma_stream    strm = LZMA_STREAM_INIT;
    const lzma_ret rc   = lzma_stream_decoder(&strm, UINT64_MAX, 0u);

    if (rc != LZMA_OK)
    {
        lzma_end(&strm);

        return d_internal_xz_status(rc);
    }

    return d_internal_xz_run(&strm, _in, _in_size, _sink);
}

#endif  // xz

#if D_INTERNAL_COMPRESS_BROTLI_ENCODE

// brotli: the encoder
#include <brotli/encode.h>  // BrotliEncoder*

/*
d_internal_brotli_compress
  The brotli compress leaf: quality (brotli's own level), window, block size,
mode and the large-window extension, from the resolved options.

Parameter(s):
  _in:      the input bytes.
  _in_size: how many.
  _options: a resolved option set.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK, or a status describing the failure.
*/
static enum dj_pack_status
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
    uint8_t               stage[D_INTERNAL_COMPRESS_CHUNK];
    BrotliEncoderState*   state  = BrotliEncoderCreateInstance(NULL, NULL,
                                                               NULL);
    const uint8_t*        next   = (const uint8_t*)_in;
    size_t                left   = _in_size;
    enum dj_pack_status   status = D_PACK_STATUS_OK;

    if (state == NULL)
    {
        return D_PACK_STATUS_NO_MEMORY;
    }

    for (size_t i = 0u; i < (sizeof(knobs) / sizeof(knobs[0])); ++i)
    {
        const int32_t value = d_compress_options_knob_get(_options,
                                                          knobs[i].knob);

        if ( (value != D_COMPRESS_KNOB_UNSET) &&
             (!BrotliEncoderSetParameter(state, knobs[i].parameter,
                                         (uint32_t)value)) )
        {
            BrotliEncoderDestroyInstance(state);

            return D_PACK_STATUS_INVALID_ARGUMENT;
        }
    }

    do
    {
        uint8_t* out  = stage;
        size_t   room = sizeof(stage);

        if (!BrotliEncoderCompressStream(state, BROTLI_OPERATION_FINISH,
                                         &left, &next, &room, &out, NULL))
        {
            status = D_PACK_STATUS_BACKEND_ERROR;
            break;
        }

        status = d_internal_emit(_sink, stage, sizeof(stage) - room);
    }
    while ( (status == D_PACK_STATUS_OK) &&
            (!BrotliEncoderIsFinished(state)) );

    BrotliEncoderDestroyInstance(state);

    return status;
}

#endif  // brotli encoder

#if D_INTERNAL_COMPRESS_BROTLI_DECODE

// brotli: the decoder
#include <brotli/decode.h>  // BrotliDecoder*

/*
d_internal_brotli_decompress
  The brotli decompress leaf. It accepts the large-window extension, so a
stream made with brotli.large_window decodes as well as a standard one.

Parameter(s):
  _in:      the compressed bytes.
  _in_size: how many.
  _sink:    the destination.
Return:
  D_PACK_STATUS_OK; D_PACK_STATUS_CORRUPT_INPUT when the stream is malformed;
D_PACK_STATUS_TRUNCATED_INPUT when it ends early.
*/
static enum dj_pack_status
d_internal_brotli_decompress(
    const void*         _in,
    size_t              _in_size,
    struct dj_pack_sink _sink
)
{
    uint8_t             stage[D_INTERNAL_COMPRESS_CHUNK];
    BrotliDecoderState* state  = BrotliDecoderCreateInstance(NULL, NULL,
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

    for (;;)
    {
        uint8_t* out  = stage;
        size_t   room = sizeof(stage);

        const BrotliDecoderResult rc = BrotliDecoderDecompressStream(
            state, &left, &next, &room, &out, NULL);

        status = d_internal_emit(_sink, stage, sizeof(stage) - room);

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

#endif  // brotli decoder


// =============================================================================
// X.   TRANSFORMS
// =============================================================================
//   The public leaves.  Each resolves options once, dispatches to a backend
// leaf, and adapts between the sink and buffer forms.  No codec knowledge
// lives here; no buffer-protocol knowledge lives in a backend leaf.

/*
d_internal_compress_prepare
  What every compress entry point checks before a transform runs: its
arguments, the options resolved for the codec (and validated, under
D_CFG_COMPRESS_VALIDATE), and only then that the codec can compress here. A
malformed request is so on every build; a build without the codec says so
only of a request it could otherwise run.

Parameter(s):
  _codec:    the codec.
  _in:       the bytes; may be null when _in_size is 0.
  _in_size:  how many.
  _options:  the tuning; may be null.
  _sink:     the destination.
  _resolved: receives the resolved options.
Return:
  D_PACK_STATUS_OK, or the status describing what failed.
*/
static enum dj_pack_status
d_internal_compress_prepare(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    struct dj_compress_options*       _resolved
)
{
    enum dj_pack_status status;

    if ( ((_in == NULL) && (_in_size != 0u)) ||
         (_sink.write == NULL) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }
    if (!D_CODEC_ID_IS_VALID(_codec))
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    status = d_compress_options_resolve(_codec, _options, _resolved);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

#if D_INTERNAL_COMPRESS_VALIDATE
    // D_CFG_COMPRESS_VALIDATE: name an out-of-range knob here rather than let
    // the backend fail on it
    status = d_compress_options_validate(_codec, _resolved, NULL);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }
#endif

    // the build last: the request above is answered the same everywhere
    return d_codec_can_compress(_codec) ? D_PACK_STATUS_OK
                                        : D_PACK_STATUS_UNAVAILABLE;
}

/*
d_compress_to_sink
  Compress _in into _sink under _codec.

Parameter(s):
  _codec:    the codec to use.
  _in:       the input bytes; may be null when _in_size is 0.
  _in_size:  how many.
  _options:  the tuning; null requests the core's pinned defaults.
  _sink:     the destination.
  _out_size: receives the number of bytes produced; may be null.
Return:
  D_PACK_STATUS_OK, or a status describing the failure.  A codec this build
cannot perform yields D_PACK_STATUS_UNAVAILABLE, which is a formal answer and
not an error - see facade_roundtrip_ok in test_compress.hpp.
*/
enum dj_pack_status
d_compress_to_sink(
    enum dj_codec_id                  _codec,
    const void*                      _in,
    size_t                           _in_size,
    const struct dj_compress_options* _options,
    struct dj_pack_sink               _sink,
    size_t*                          _out_size
)
{
    struct dj_internal_tee     tally;
    struct dj_pack_sink        counted;
    struct dj_compress_options resolved;
    enum dj_pack_status        status;

    status = d_internal_compress_prepare(_codec, _in, _in_size, _options,
                                         _sink, &resolved);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

    // interpose a tee so the produced size is always known, whatever the
    // caller's sink does with the bytes.
    counted = d_internal_tee_bind(&tally, _sink);

    switch (_codec)
    {
        case D_CODEC_ID_STORE:
        {
            status = d_internal_store_compress(_in, _in_size, counted);
            break;
        }
#if D_INTERNAL_COMPRESS_ZLIB_LEAF
        case D_CODEC_ID_DEFLATE:
        case D_CODEC_ID_ZLIB:
        case D_CODEC_ID_GZIP:
        {
            status = d_internal_zlib_compress(_codec, _in, _in_size,
                                              &resolved, counted, NULL);
            break;
        }
#endif
#if D_INTERNAL_COMPRESS_BZIP2
        case D_CODEC_ID_BZIP2:
        {
            status = d_internal_bzip2_compress(_in, _in_size, &resolved,
                                               counted);
            break;
        }
#endif
#if D_INTERNAL_COMPRESS_LZMA
        case D_CODEC_ID_XZ:
        {
            status = d_internal_xz_compress(_in, _in_size, &resolved,
                                            counted);
            break;
        }
#endif
#if D_INTERNAL_COMPRESS_BROTLI_ENCODE
        case D_CODEC_ID_BROTLI:
        {
            status = d_internal_brotli_compress(_in, _in_size, &resolved,
                                                counted);
            break;
        }
#endif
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

/*
d_decompress_to_sink
  Decompress _in into _sink under _codec.

Parameter(s):
  _codec:    the codec the stream is in.
  _in:       the compressed bytes; may be null when _in_size is 0.
  _in_size:  how many.
  _sink:     the destination.
  _out_size: receives the number of bytes produced; may be null.
Return:
  D_PACK_STATUS_OK, or a status describing the failure.
*/
enum dj_pack_status
d_decompress_to_sink(
    enum dj_codec_id    _codec,
    const void*        _in,
    size_t             _in_size,
    struct dj_pack_sink _sink,
    size_t*            _out_size
)
{
    enum dj_pack_status status;

    if ( ((_in == NULL) && (_in_size != 0u)) ||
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

    if (_codec == D_CODEC_ID_STORE)
    {
        status = d_internal_emit(_sink, _in, _in_size);

        if ( (status == D_PACK_STATUS_OK) &&
             (_out_size != NULL) )
        {
            *_out_size = _in_size;
        }

        return status;
    }

#if D_INTERNAL_COMPRESS_DECODE_LEAF
    // a tee, so the produced size is known whatever the caller's sink does
    struct dj_internal_tee tally;
    struct dj_pack_sink    counted = d_internal_tee_bind(&tally, _sink);

    switch (_codec)
    {
#if D_INTERNAL_COMPRESS_ZLIB_LEAF
        case D_CODEC_ID_DEFLATE:
        case D_CODEC_ID_ZLIB:
        case D_CODEC_ID_GZIP:
        {
            status = d_internal_zlib_decompress(_codec, _in, _in_size,
                                                counted, NULL, NULL, 0u);
            break;
        }
#endif
#if D_INTERNAL_COMPRESS_BZIP2
        case D_CODEC_ID_BZIP2:
        {
            status = d_internal_bzip2_decompress(_in, _in_size, counted);
            break;
        }
#endif
#if D_INTERNAL_COMPRESS_LZMA
        case D_CODEC_ID_XZ:
        {
            status = d_internal_xz_decompress(_in, _in_size, counted);
            break;
        }
#endif
#if D_INTERNAL_COMPRESS_BROTLI_DECODE
        case D_CODEC_ID_BROTLI:
        {
            status = d_internal_brotli_decompress(_in, _in_size, counted);
            break;
        }
#endif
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
#else
    // no library leaf decodes: store, above, is all this build can do
    return D_PACK_STATUS_UNAVAILABLE;
#endif
}

/*
d_compress_gzip_to_sink
  Compress _in into _sink as gzip, with the header given: its name, its time,
and its OS byte.  With a null header, exactly d_compress_to_sink under GZIP.

Parameter(s):
  _in:       the bytes; may be null when _in_size is 0.
  _in_size:  how many.
  _options:  the tuning; may be null.
  _header:   the header to write; may be null.  Its name is written as the
             bytes given, and may not hold a NUL.
  _sink:     the destination.
  _out_size: receives the number of bytes produced; may be null.
Return:
  D_PACK_STATUS_OK; D_PACK_STATUS_INVALID_ARGUMENT for a name with a NUL, or
an OS byte outside 0 to 255 that isn't a D_GZIP_OS_* choice; otherwise as
d_compress_to_sink.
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
    struct dj_compress_options resolved;
    enum dj_pack_status        status;

    if (_header == NULL)
    {
        return d_compress_to_sink(D_CODEC_ID_GZIP, _in, _in_size, _options,
                                  _sink, _out_size);
    }

    if ( ( (_header->name.data == NULL) &&
           (_header->name.length != 0u) ) ||
         ( (_header->name.length != 0u) &&
           (memchr(_header->name.data, '\0', _header->name.length) != NULL) ) ||
         (_header->os < D_GZIP_OS_ZLIB) ||
         (_header->os > 255) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    status = d_internal_compress_prepare(D_CODEC_ID_GZIP, _in, _in_size,
                                         _options, _sink, &resolved);

    if (status != D_PACK_STATUS_OK)
    {
        return status;
    }

#if D_INTERNAL_COMPRESS_ZLIB_LEAF
    {
        struct dj_internal_tee tally;
        struct dj_pack_sink    counted = d_internal_tee_bind(&tally, _sink);

        status = d_internal_zlib_compress(D_CODEC_ID_GZIP, _in, _in_size,
                                          &resolved, counted, _header);

        if ( (status == D_PACK_STATUS_OK) &&
             (_out_size != NULL) )
        {
            *_out_size = tally.total;
        }
    }

    return status;
#else
    return D_PACK_STATUS_UNAVAILABLE;
#endif
}

/*
d_decompress_gzip_to_sink
  Decompress a gzip stream into _sink, and read its header: the name into
_name, and the time and OS byte into _header.  With a null header, exactly
d_decompress_to_sink under GZIP.

Parameter(s):
  _in:            the compressed bytes; may be null when _in_size is 0.
  _in_size:       how many.
  _header:        receives the header; may be null.  On success its name
                  points into _name, and is empty when the stream has none.
  _name:          receives FNAME, NUL-terminated; may be null.
  _name_capacity: _name's size, NUL included.  A longer name is cut, and sets
                  name_truncated, as does any name when _name is null.
  _sink:          the destination.
  _out_size:      receives the number of bytes produced; may be null.
Return:
  As d_decompress_to_sink.  The header is filled only on success; otherwise it
is left as D_GZIP_HEADER_NONE.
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
        return d_decompress_to_sink(D_CODEC_ID_GZIP, _in, _in_size, _sink,
                                    _out_size);
    }

    *_header = none;

    if ( ((_in == NULL) && (_in_size != 0u)) ||
         (_sink.write == NULL) )
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }
    if (!d_codec_can_decompress(D_CODEC_ID_GZIP))
    {
        return D_PACK_STATUS_UNAVAILABLE;
    }

#if D_INTERNAL_COMPRESS_ZLIB_LEAF
    {
        struct dj_internal_tee tally;
        struct dj_pack_sink    counted = d_internal_tee_bind(&tally, _sink);
        enum dj_pack_status    status;

        status = d_internal_zlib_decompress(D_CODEC_ID_GZIP, _in, _in_size,
                                            counted, _header, _name,
                                            _name_capacity);

        if ( (status == D_PACK_STATUS_OK) &&
             (_out_size != NULL) )
        {
            *_out_size = tally.total;
        }

        return status;
    }
#else
    (void)_name;
    (void)_name_capacity;

    return D_PACK_STATUS_UNAVAILABLE;
#endif
}

/*
d_internal_run_to_buffer
  The one adapter from a sink-form transform to the two-call buffer protocol.

  Both d_compress and d_decompress route through it, so the measure case, the
overflow case and the success case are decided in exactly one place and cannot
drift between the two directions.

Parameter(s):
  _compressing: 1 to compress, 0 to decompress.
  _codec:       the codec.
  _in:          the input bytes.
  _in_size:     how many.
  _options:     the tuning; ignored when decompressing.
  _out:         the destination; null with _out_capacity 0 measures.
  _out_cap:     how many bytes _out holds.
  _out_size:    receives the produced or required size; must not be null.
Return:
  D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL with *_out_size carrying the
requirement, or a status from the transform.
*/
static enum dj_pack_status
d_internal_run_to_buffer(
    int                              _compressing,
    enum dj_codec_id                  _codec,
    const void*                      _in,
    size_t                           _in_size,
    const struct dj_compress_options* _options,
    void*                            _out,
    size_t                           _out_cap,
    size_t*                          _out_size
)
{
    struct dj_pack_buffer_sink dest;
    struct dj_pack_sink        sink;
    enum dj_pack_status        status;

    if (_out_size == NULL)
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    d_pack_buffer_sink_init(&dest, _out, _out_cap);
    sink = d_pack_sink_from_buffer(&dest);

    status = _compressing
           ? d_compress_to_sink(_codec, _in, _in_size, _options, sink, NULL)
           : d_decompress_to_sink(_codec, _in, _in_size, sink, NULL);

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
  Compress into a caller-owned buffer under the two-call protocol.

Parameter(s):
  _codec:        the codec to use.
  _in:           the input bytes.
  _in_size:      how many.
  _options:      the tuning; null requests the core's pinned defaults.
  _out:          the destination; null with _out_capacity 0 measures.
  _out_capacity: how many bytes _out holds.
  _out_size:     receives the produced or required size.
Return:
  D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL with the requirement in
*_out_size, or a status describing the failure.
*/
enum dj_pack_status
d_compress(
    enum dj_codec_id                  _codec,
    const void*                      _in,
    size_t                           _in_size,
    const struct dj_compress_options* _options,
    void*                            _out,
    size_t                           _out_capacity,
    size_t*                          _out_size
)
{
    return d_internal_run_to_buffer(1, _codec, _in, _in_size, _options,
                                    _out, _out_capacity, _out_size);
}

/*
d_decompress
  Decompress into a caller-owned buffer under the two-call protocol.

Parameter(s):
  _codec:        the codec the stream is in.
  _in:           the compressed bytes.
  _in_size:      how many.
  _out:          the destination; null with _out_capacity 0 measures.
  _out_capacity: how many bytes _out holds.
  _out_size:     receives the produced or required size.
Return:
  D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL with the requirement in
*_out_size, or a status describing the failure.
*/
enum dj_pack_status
d_decompress(
    enum dj_codec_id _codec,
    const void*     _in,
    size_t          _in_size,
    void*           _out,
    size_t          _out_capacity,
    size_t*         _out_size
)
{
    return d_internal_run_to_buffer(0, _codec, _in, _in_size, NULL,
                                    _out, _out_capacity, _out_size);
}

/*
d_compress_bound
  An upper bound on the compressed size of an input of _in_size bytes.

  Cheap and always safe: it exceeds the true output even for incompressible
input, which is the case that makes compressed output LARGER than its input -
the case a caller who sizes a buffer from the input length alone gets wrong.
A caller who needs the EXACT size measures instead and pays a full pass
knowingly.

  The bound is the input plus the worst-case expansion of the codec's framing.
Where a backend publishes its own bound, that is used; where it does not, a
conservative closed form is used instead.

Parameter(s):
  _codec:     the codec to bound.
  _in_size:   the input length.
  _options:   the tuning; may be null.
  _out_bound: receives the bound; must not be null.
Return:
  D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT.
*/
enum dj_pack_status
d_compress_bound(
    enum dj_codec_id                  _codec,
    size_t                           _in_size,
    const struct dj_compress_options* _options,
    size_t*                          _out_bound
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
