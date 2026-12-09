/*******************************************************************************
* djinterp [c][utility]                                               compress.h
*
* The C face of the compression kernel: tier 1a.
*   Ergonomics only. Every line here expands to a call into compress_common.h;
* nothing in this file computes a result, decides a default, or knows what a
* codec is. If a change to this header would change an output byte, the change
* belongs in the core.
*
*   The three-file split:
*     compress_common.h / .c   the kernel, compiled by both languages.  The only
*                              place a compression result is computed.
*     compress.h       (this)  the C face.
*     compress.hpp / .cpp      the C++ face.
*   A shared header that must compile in both languages includes
* compress_common.h; C code includes this file; C++ code includes compress.hpp.
*
*   C++ does not include this FILE. It is not merely unnecessary there, it is
* not valid there: the option builders below are C99 compound literals, which
* C++ has no equivalent for. The C++ face wraps compress_common.h directly. That
* asymmetry is the point of having two faces over one core.
*
*   No compress.c. Everything here is a macro or a D_INLINE function, and
* D_INLINE is `static inline` in C, so this header exports no external symbol
* and needs no translation unit. A compress.c appears the day a C-only function
* wants external linkage; there is none today, and an empty tu would be worse
* than an absent one.
*
*   What a C face is for. The core's calling convention is honest and verbose -
* a pristine option struct declared, mutated, and passed by address; a measure
* call; a produce call; a status compared against an enumerator. Correct, and
* tedious at every call site. This header supplies four things and stops:
*     1. Shorthand calls      the options argument omitted (NULL = pristine).
*     2. Option builders      a tuned option set as a single expression.
*     3. Codec naming         _Generic, so a call site may name a codec with an
*                             enumerator or a string, whichever reads better.
*     4. Status control flow  the early-return and retry shapes, written once.
*
*   No macro tower. Goals section 11 is explicit that C does not get templates,
* and a macro tower that simulates them would be exactly the "notation mistaken
* for semantics" error the framework warns about. There is no dispatch engine
* here, no type-list, no recursion. The _Generic in section 3 chooses between
* two spellings of one argument; it does not overload behaviour.
*
*   Tiering. _Generic is C11. Below it the codec-naming macro degrades to
* requiring an enumerator, which every call site can already supply - so a C99
* build loses a spelling, not a capability, and nothing fails to compile. Every
* other macro here is C99 and needs no tier.
*
*   Detection. This header reads no D_ENV_COMPRESSION_* fact, so it does not
* include env_compress.h: a file that reads one includes env_compress.h itself
* (decision 2 of the register).
*
* HOW TO USE
* ----------
*   Include it from C, never from C++ or from a header both compile. Name a
* codec with D_CODEC, by its enumerator or, from C11, by its name. Measure and
* produce with D_COMPRESS_MEASURE and D_COMPRESS_INTO, or D_COMPRESS_TO_ARRAY
* into an array, and their D_DECOMPRESS_* twins; build a tuned option set in one
* expression with d_compress_at_level and the other builders; carry a failure
* out with D_PACK_TRY or D_PACK_TRY_GOTO. D_FOR_EACH_AVAILABLE_CODEC walks the
* codecs this build has.
*
* OPTIONS
* -------
*   The builders' arguments - d_compress_at_level's level,
* d_compress_at_codec_level's codec and level - and the option set
* D_COMPRESS_TO_ARRAY_TUNED takes. The shorthand calls pass none, which is the
* pristine set.
*
* CONFIGURATION
* -------------
*   None: this header reads no knob, and the kernel's are compress_common.h's.
*
*
* path:      /inc/djinterp/c/util/compress/compress.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.29
*                                                            revised: 2026.12.05
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUS CONTROL FLOW
    -------------------
2.  OPTION BUILDERS
    ---------------
3.  CODEC NAMING
    ------------
4.  SHORTHAND CALLS
    ---------------
5.  FIXED-BUFFER PATTERN
    --------------------
6.  AVAILABLE-CODEC ITERATION
    -------------------------
*/

#ifndef DJINTERP_C_UTIL_COMPRESS_H
#define DJINTERP_C_UTIL_COMPRESS_H 1

// std
// c
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./compress_common.h"  // kernel this is notation over
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  STATUS CONTROL FLOW
//==============================================================================
//   The three shapes a caller writes over and over.  D_PACK_TRY is the early
// return; D_PACK_RETRY is the grow-and-repeat that the two-call protocol was
// designed to make possible in one step.
//
//   Note what D_PACK_RETRY does not do: it does not allocate.  It re-invokes
// against a buffer the caller has meanwhile made larger, and the required size
// is already in hand because a BUFFER_TOO_SMALL failure carries it.  Putting an
// allocator in this macro would put one in tier 1a, which is exactly where it
// must not be.

// D_PACK_OK
//   macro: 1 when _s is success.  Reads better than the comparison at a branch
// and keeps the enumerator name out of call-site code.
#define D_PACK_OK(_s)               ((_s) == D_PACK_STATUS_OK)

// D_PACK_FAILED
//   macro: 1 when _s is any failure, formal or mechanical.
#define D_PACK_FAILED(_s)           ((_s) != D_PACK_STATUS_OK)

// D_PACK_TRY
//   macro: evaluate _expr and return its status from the enclosing function
// unless it succeeded.  The enclosing function must return enum dj_pack_status.
#define D_PACK_TRY(_expr)                                                      \
    do                                                                         \
    {                                                                          \
        enum dj_pack_status d_internal_s = (_expr);                            \
                                                                               \
        if (d_internal_s != D_PACK_STATUS_OK)                                  \
        {                                                                      \
            return d_internal_s;                                               \
        }                                                                      \
    }                                                                          \
    while (0)

// D_PACK_TRY_GOTO
//   macro: as D_PACK_TRY, but jumps to _label after assigning _status_var, for
// a function with cleanup to do.
#define D_PACK_TRY_GOTO(_expr, _status_var, _label)                            \
    do                                                                         \
    {                                                                          \
        (_status_var) = (_expr);                                               \
                                                                               \
        if ((_status_var) != D_PACK_STATUS_OK)                                 \
        {                                                                      \
            goto _label;                                                       \
        }                                                                      \
    }                                                                          \
    while (0)

// D_PACK_IS_RETRYABLE
//   macro: 1 when _s says the request was fine and only the buffer was short.
// A formal failure is never retryable, which is the whole reason the two kinds
// occupy disjoint ranges.
#define D_PACK_IS_RETRYABLE(_s)                                                \
    ((_s) == D_PACK_STATUS_BUFFER_TOO_SMALL)


//==============================================================================
// 2.  OPTION BUILDERS
//==============================================================================
//   A tuned option set as a single expression, so a call site does not need a
// named local and three statements to raise one knob.  Each builder starts from
// D_COMPRESS_OPTIONS_INIT - every knob UNSET - and moves exactly what it
// names.  That is the same discipline test_compress_options.hpp's builders
// follow on the C++ side, and for the same reason: a test can then assert both
// the intended change and that nothing else drifted.  These are the C
// counterparts of compress_level_options / zstd_level_options and should stay
// in step with them.
//
//   Why these are functions and not macros.  The obvious spelling is a compound
// literal with designated initialisers - roughly
// `#define D_COMPRESS_TUNED(...)
//      ((struct dj_compress_options){ __VA_ARGS__ })`.
//   It is wrong, and silently.  C zero-initialises every member a designated
// initialiser does not name, so D_COMPRESS_TUNED(.zstd.workers = 4) would set
// the other forty-nine knobs to 0 rather than leaving them UNSET - and 0 is a
// meaningful value for many of them (level 0 is "no compression", not "unset").
// The result would be a fully-specified option set masquerading as a pristine
// one, which no round-trip test catches because the wrong values survive the
// round trip faithfully.  C has no "start from this initialiser and override"
// form for a compound literal, so the builder has to be a function that
// declares a pristine set and then assigns.
//
//   For tuning a knob with no named builder, declare and assign - two lines,
// and unambiguous:
//       struct dj_compress_options opt = D_COMPRESS_OPTIONS_INIT;
//       opt.zstd.workers = 4;

/**
 * @brief A pristine option set, as an expression.
 *
 * @note The base every builder below starts from, and useful alone at a call
 *       site that means to say it asks for the core's defaults rather than
 *       passing NULL.
 *
 * @return a set with every knob UNSET, as D_COMPRESS_OPTIONS_INIT makes it.
 *
 * Declares a set from D_COMPRESS_OPTIONS_INIT and returns it.
 */
D_INLINE
struct dj_compress_options
d_compress_options_of(void)
{
    struct dj_compress_options opt = D_COMPRESS_OPTIONS_INIT;

    return opt;
}

/**
 * @brief A pristine option set with the generic effort at _level.
 *
 * @param[in] _level  the effort, on the generic 0 to 9 scale.
 * @return the set.
 *
 * Declares a pristine set and assigns its level.
 */
D_INLINE
struct dj_compress_options
d_compress_at_level(
    int32_t _level
)
{
    struct dj_compress_options opt = D_COMPRESS_OPTIONS_INIT;

    opt.level = _level;

    return opt;
}

/**
 * @brief A pristine option set with a codec's own level set, and the generic
 *        effort left UNSET.
 *
 * @note Pairs with d_compress_at_level to test which of the two a call site
 *       consults - the pairing zstd_level_options gives on the C++ side.
 *
 * @param[in] _codec  the codec whose level is set.
 * @param[in] _level  the level, on that codec's own scale.
 * @return the set; pristine for a codec with no level of its own.
 *
 * A switch from the codec to its own field: zstd's and lz4's level, brotli's
 * quality, bzip2's block size.
 */
D_INLINE
struct dj_compress_options
d_compress_at_codec_level(
    enum dj_codec_id _codec,
    int32_t          _level
)
{
    struct dj_compress_options opt = D_COMPRESS_OPTIONS_INIT;

    switch (_codec)
    {
        case D_CODEC_ID_ZSTD:
        {
            opt.zstd.level = _level;
            break;
        }
        case D_CODEC_ID_LZ4:
        {
            opt.lz4.level = _level;
            break;
        }
        case D_CODEC_ID_BROTLI:
        {
            opt.brotli.quality = _level;
            break;
        }
        case D_CODEC_ID_BZIP2:
        {
            opt.bzip2.block_size_100k = _level;
            break;
        }
        default:
        {
            break;
        }
    }

    return opt;
}

/**
 * @brief A pristine option set tuned so that two runs over the same input give
 *        the same bytes: no dependence on a thread count, no timestamp.
 *
 * @note A named builder because getting it wrong is silent: the output is valid
 *       either way, and only a byte comparison across runs shows the
 *       difference. The gzip header's own timestamp is a container knob,
 *       cleared through archive.h's d_archive_reproducible.
 *
 * @return the set.
 *
 * Sets zstd's workers to 0 and lzma's threads to 1: the two knobs by which a
 * codec's output follows its thread count.
 */
D_INLINE
struct dj_compress_options
d_compress_reproducible(void)
{
    struct dj_compress_options opt = D_COMPRESS_OPTIONS_INIT;

    opt.zstd.workers = 0;
    opt.lzma.threads = 1;

    return opt;
}

// D_COMPRESS_FASTEST
//   macro: a pristine set asking for the least effort that still compresses.
#define D_COMPRESS_FASTEST                                                     \
    d_compress_at_level(D_COMPRESS_LEVEL_FASTEST)

// D_COMPRESS_BEST
//   macro: a pristine set asking for the most effort.
#define D_COMPRESS_BEST                                                        \
    d_compress_at_level(D_COMPRESS_LEVEL_BEST)


//==============================================================================
// 3.  CODEC NAMING
//==============================================================================
//   One argument, two spellings.  D_CODEC(gzip) is the enumerator;
// D_CODEC("gz") is the string.  Both resolve to an enum dj_codec_id, so the
// call sites below take either.
//
//   The string form matters more than it looks: a codec choice that arrives
// from a config file, an environment variable, or `djinterp foo bar 42` is
// text, and the framework's sixth commitment is that everything is
// addressable from outside.  Without the string form every such call site
// writes its own name-to-enum switch, which is five copies of a table the
// core already has.
//
//   Tiering: _Generic is C11.  Below C11 the macro forwards its argument
// unchanged, so the enumerator spelling still works and the string spelling
// becomes a compile error at the call site rather than a silent wrong answer.
// A C99 caller that needs text calls d_codec_id_from_name directly.

#if D_ENV_LANG_IS_C11_OR_HIGHER

/**
 * @brief The string arm of D_CODEC: a codec's name resolved, store when the
 *        name is unknown.
 *
 * @note A fallback rather than a diagnostic because this is an expression: a
 *       caller that must detect a bad name calls d_codec_id_from_name, which
 *       reports it.
 *
 * @param[in] _name  the name, as d_codec_id_from_name takes it.
 * @return the codec, or D_CODEC_ID_STORE.
 *
 * d_codec_id_from_name into a variable that starts as store, which it leaves
 * alone when the name is unknown.
 */
D_INLINE
enum dj_codec_id
d_internal_codec_from_any(
    const char* _name
)
{
    enum dj_codec_id codec = D_CODEC_ID_STORE;

    (void)d_codec_id_from_name(_name,
                               &codec);

    return codec;
}

/**
 * @brief The enumerator arm of D_CODEC: the codec it is given.
 *
 * @note There so both arms of the _Generic are calls and the macro has one
 *       shape.
 *
 * @param[in] _codec  the codec.
 * @return _codec.
 *
 * the enumerator arm of D_CODEC - the identity, present so both arms of the
 * _Generic are function calls and the macro has one shape.
 */
D_INLINE
enum dj_codec_id
d_internal_codec_identity(
    enum dj_codec_id _codec
)
{
    return _codec;
}

// D_CODEC
//   macro: an enum dj_codec_id from either an enumerator or a codec name.
#define D_CODEC(_x)                                                            \
    _Generic((_x),                                                             \
             char*:       d_internal_codec_from_any,                           \
             const char*: d_internal_codec_from_any,                           \
             default:     d_internal_codec_identity)(_x)

#else   // C99: no _Generic

// D_CODEC
//   macro: degraded form - forwards an enumerator unchanged.  The string
// spelling is unavailable below C11; call d_codec_id_from_name for it.
#define D_CODEC(_x)     (_x)

#endif  // D_ENV_LANG_IS_C11_OR_HIGHER


//==============================================================================
// 4.  SHORTHAND CALLS
//==============================================================================
//   The core's transforms with the options argument omitted.  A NULL options
// pointer means "the core's pinned defaults", which is the same set
// D_COMPRESS_OPTIONS produces - so these are shorthands and not a second
// default policy.  There is exactly one place defaults are decided, and it is
// d_compress_options_resolve.

// D_COMPRESS_MEASURE
//   macro: the measure call spelled so the NULL / 0 pair cannot be mistyped.
// Sets *_out_size to the exact byte count _in would produce under _codec.
#define D_COMPRESS_MEASURE(_codec, _in, _in_size, _out_size)                   \
    d_compress(D_CODEC(_codec),                                                \
               (_in),                                                          \
               (_in_size),                                                     \
               NULL,                                                           \
               NULL,                                                           \
               (size_t)0,                                                      \
               (_out_size))

// D_COMPRESS_INTO
//   macro: compress into a caller-owned buffer with default tuning.
#define D_COMPRESS_INTO(_codec, _in, _in_size, _out, _cap, _out_size)          \
    d_compress(D_CODEC(_codec),                                                \
               (_in),                                                          \
               (_in_size),                                                     \
               NULL,                                                           \
               (_out),                                                         \
               (_cap),                                                         \
               (_out_size))

// D_DECOMPRESS_MEASURE
//   macro: the measure call for decompression.  Decompression has no bound, so
// this is the only way to size a buffer without reading a length the container
// recorded - see the asymmetry note in compress_common.h section 9.
#define D_DECOMPRESS_MEASURE(_codec, _in, _in_size, _out_size)                 \
    d_decompress(D_CODEC(_codec),                                              \
                 (_in),                                                        \
                 (_in_size),                                                   \
                 NULL,                                                         \
                 (size_t)0,                                                    \
                 (_out_size))

// D_DECOMPRESS_INTO
//   macro: decompress into a caller-owned buffer.
#define D_DECOMPRESS_INTO(_codec, _in, _in_size, _out, _cap, _out_size)        \
    d_decompress(D_CODEC(_codec),                                              \
                 (_in),                                                        \
                 (_in_size),                                                   \
                 (_out),                                                       \
                 (_cap),                                                       \
                 (_out_size))


//==============================================================================
// 5.  FIXED-BUFFER PATTERN
//==============================================================================
//   The common C shape: a buffer of known size on the stack or in static
// storage, and a transform that must not overrun it.  These macros take the
// Array, not a pointer and a length, so the capacity comes from the array's own
// type and cannot drift out of step with the declaration.
//
//   D_ARRAY_STATIC_SIZE is djinterp.h's, and it is used rather than a local
// sizeof division so that passing a pointer where an array was meant is caught
// by the existing macro instead of silently computing a capacity of 1.

// D_COMPRESS_TO_ARRAY
//   macro: compress into the array _arr, whose capacity is taken from its own
// declaration.  Yields D_PACK_STATUS_BUFFER_TOO_SMALL with *_out_size set to
// the requirement when the array is too small.
#define D_COMPRESS_TO_ARRAY(_codec, _in, _in_size, _arr, _out_size)            \
    d_compress(D_CODEC(_codec),                                                \
               (_in),                                                          \
               (_in_size),                                                     \
               NULL,                                                           \
               (_arr),                                                         \
               D_ARRAY_STATIC_SIZE(_arr),                                      \
               (_out_size))

// D_DECOMPRESS_TO_ARRAY
//   macro: decompress into the array _arr, capacity taken from its declaration.
#define D_DECOMPRESS_TO_ARRAY(_codec, _in, _in_size, _arr, _out_size)          \
    d_decompress(D_CODEC(_codec),                                              \
                 (_in),                                                        \
                 (_in_size),                                                   \
                 (_arr),                                                       \
                 D_ARRAY_STATIC_SIZE(_arr),                                    \
                 (_out_size))

// D_COMPRESS_TO_ARRAY_TUNED
//   macro: as D_COMPRESS_TO_ARRAY with an explicit option set, which may be a
// builder expression from section 2.
#define D_COMPRESS_TO_ARRAY_TUNED(_codec,                                      \
                                  _in,                                         \
                                  _in_size,                                    \
                                  _opt,                                        \
                                  _arr,                                        \
                                  _out_size)                                   \
    d_compress(D_CODEC(_codec),                                                \
               (_in),                                                          \
               (_in_size),                                                     \
               &(_opt),                                                        \
               (_arr),                                                         \
               D_ARRAY_STATIC_SIZE(_arr),                                      \
               (_out_size))


//==============================================================================
// 6.  AVAILABLE-CODEC ITERATION
//==============================================================================
//   Walking the codecs a build actually has.  This is the loop a diagnostic
// banner, a capability report, and a differential test sweep all write, and it
// is easy to write subtly wrong - by iterating the enumerators and forgetting
// that a named codec need not be present, or by hardcoding nine cases and
// missing one when a tenth codec is added.
//
//   D_FOR_EACH_CODEC visits every codec the framework names;
// D_FOR_EACH_AVAILABLE_CODEC visits only those this build can perform.  The
// distinction is the same one d_codec_id_name and d_codec_is_available draw,
// and a test suite wants both: the first to assert that every name resolves,
// the second to gate an assertion that a codec really round-trips.

// D_FOR_EACH_CODEC
//   macro: iterate _var over every codec the framework names, present or not.
#define D_FOR_EACH_CODEC(_var)                                                 \
    for (enum dj_codec_id _var = D_CODEC_ID_STORE;                             \
         (int)_var < D_CODEC_ID_COUNT;                                         \
         _var = (enum dj_codec_id)((int)_var + 1))

// D_FOR_EACH_AVAILABLE_CODEC
//   macro: iterate _var over only the codecs this build can perform.  Skips
// the rest with `continue`, so the body runs exactly for the available ones.
#define D_FOR_EACH_AVAILABLE_CODEC(_var)                                       \
    D_FOR_EACH_CODEC(_var)                                                     \
        if (!d_codec_is_available(_var)) { continue; } else


#endif  // DJINTERP_C_UTIL_COMPRESS_H
