/*******************************************************************************
* djinterp [utility]                                           compress_common.h
*
* The shared compression kernel: tier 0.
*   One definition of every codec identity, every option layout, and every
* transform, compiled by both C and C++. compress.h (the C face) and
* compress.hpp (the C++ face) are notation over this file and add no semantics
* of their own.
*
*   The three-part split:
*     compress_common.h / .c   this kernel, compiled by both languages.
*     compress_options.h       its options, part of the kernel.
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
*   Why not a bare write function. One shaped `size_t (*)(char* const,
* size_t)` has no context pointer, so it cannot drive a growable buffer or a
* file handle without global mutable state. struct dj_pack_sink carries a
* context and is otherwise the same idea.
*
*   The options are in compress_options.h. Every knob is an int32_t, a
* pristine set is every knob UNSET, and the core resolves it to its pinned
* defaults; that file says why. What ties a set to a codec, resolving and
* validating it, is here, beside the codec identity it needs.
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
*   Each call's struct dj_compress_options (compress_options.h), pristine from
* D_COMPRESS_OPTIONS_INIT or d_compress_options_init: the generic level and
* every codec's own knobs, as members or by name through
* d_compress_knob_from_name and d_compress_options_knob_set. A knob left UNSET
* resolves to the core's pinned default. A gzip header's name, time and OS byte
* go through d_compress_gzip_to_sink.
*
* CONFIGURATION
* -------------
*   The D_CFG_COMPRESS_* knobs of config/c/util/compress/cfg_compress.h: which
* codecs are compiled in, determinism, a streaming leaf's buffer, the default
* level, gzip's OS byte, and the range checks.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/compress/compress_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.29
*                                                            revised: 2026.12.21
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
3.  OPTIONS AND CODECS
    --------------------
    1.  Knob owners
    2.  Resolving and validating
4.  AVAILABILITY
    ------------
    1.  Codec availability
5.  STREAM SIGNATURES
    -----------------
    1.  Signatures and checksums
6.  TRANSFORM LEAVES
    ----------------
    1.  Bound, compress, and decompress
    2.  gzip's header
*/

#ifndef DJINTERP_C_UTIL_COMPRESS_COMMON_H
#define DJINTERP_C_UTIL_COMPRESS_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"           // framework root
#include "../../../config/c/util/compress/cfg_compress.h"  // D_INTERNAL_COMPRESS_*
#include "../sink_common.h"           // dj_pack_sink, dj_pack_text/bytes
#include "./compress_options.h"       // dj_compress_options, dj_compress_knob
#include "./compress_common_codes.h"  // its enums' values
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t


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
//   enum: the result of any compress or archive operation. Shared with
// archive_common.h, which builds on this header. Values:
// compress_common_codes.h, 1.
enum dj_pack_status
{
    // - success ------------------------------------------------------------
    D_PACK_STATUS_OK               = D_PACK_STATUS_OK_V,

    // - formal: the operation is not defined -------------------------------
    D_PACK_STATUS_UNAVAILABLE      = D_PACK_STATUS_UNAVAILABLE_V,
    D_PACK_STATUS_UNSUPPORTED      = D_PACK_STATUS_UNSUPPORTED_V,
    D_PACK_STATUS_INVALID_ARGUMENT = D_PACK_STATUS_INVALID_ARGUMENT_V,
    D_PACK_STATUS_CORRUPT_INPUT    = D_PACK_STATUS_CORRUPT_INPUT_V,
    D_PACK_STATUS_TRUNCATED_INPUT  = D_PACK_STATUS_TRUNCATED_INPUT_V,
    D_PACK_STATUS_WRONG_PASSWORD   = D_PACK_STATUS_WRONG_PASSWORD_V,

    // - mechanical: the operation is defined, the machinery ran short ------
    D_PACK_STATUS_BUFFER_TOO_SMALL = D_PACK_STATUS_BUFFER_TOO_SMALL_V,
    D_PACK_STATUS_NO_MEMORY        = D_PACK_STATUS_NO_MEMORY_V,
    D_PACK_STATUS_SINK_ERROR       = D_PACK_STATUS_SINK_ERROR_V,
    D_PACK_STATUS_BACKEND_ERROR    = D_PACK_STATUS_BACKEND_ERROR_V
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
//   x-macro: compress's codes for the log, the module "compress", numbered as
// dj_pack_status numbers them, a row each: X(m, number, name, class, grade,
// template, (facts)); D_PACK_STATUS_OK has no row. Its rows are log.h's (2.4).
// compress is below the log and never logs (the log's decision 67): these are
// only the rows, which include nothing of the log's, and the log declares and
// registers the table itself (log_codes.h). archive's table,
// D_ARCHIVE_LOG_CODES, numbers the same statuses in its own words.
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
// 3.  OPTIONS AND CODECS
//==============================================================================
//   What ties an option set to a codec, and so to this kernel's codec
// identity and status: the options themselves, their knob table and their
// codec-free operations are in compress_options.h, which this header
// includes.
//
//   d_compress_options_resolve is the parity-critical one.  It takes a set
// that may carry UNSET knobs and writes one in which every knob relevant to
// _codec holds a concrete value from the core's pinned default table.  Both
// language faces call it before dispatching to a backend, so the backend's own
// defaults are never consulted and cannot introduce an environmental
// divergence.  Knobs belonging to other codecs are left as they are: resolving
// them would report spurious differences from a set the caller never touched.

// 3.1    Knob owners
//------------------------------------------------------------------------------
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

// 3.2    Resolving and validating
//------------------------------------------------------------------------------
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
// 4.  AVAILABILITY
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

// 4.1    Codec availability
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
// 5.  STREAM SIGNATURES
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

// 5.1    Signatures and checksums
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
// 6.  TRANSFORM LEAVES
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

// 6.1    Bound, compress, and decompress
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

// 6.2    gzip's header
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
