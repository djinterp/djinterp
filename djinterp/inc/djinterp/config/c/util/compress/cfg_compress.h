/*******************************************************************************
* djinterp [c][utility]                                           cfg_compress.h
*
* Build-time configuration for the compression facade: which codecs are compiled
* in, how much determinism is bought at what cost, and the sizes the kernel
* would otherwise hard-code.
*
*   targets:  c/util/compress/compress_common.h -> D_INTERNAL_COMPRESS_*
*                 (compress_common.c reads them through it)
*             cpp/util/compress/compress.hpp  -> D_INTERNAL_COMPRESS_*
*             cpp/util/archive/archive.hpp    -> D_INTERNAL_COMPRESS_EXCEPTIONS
*   requires: cfg_common.h (helpers, D_CFG_TESTING);
*             env/util/compress/env_compress.h for the detection this cascade's
*             environment layer reads
*
*   Two layers, and the difference matters. env_compress.h answers "is zlib
* installed?"; this file answers "do we want it?". Detection is a fact and
* configuration is a choice, and conflating them is how a build ends up unable
* to exclude a library that happens to be on the include path. Every codec knob
* here therefore defaults from the detection and can be turned off independently
* of it - never the reverse, because configuration cannot conjure a library that
* is not there.
*
* HOW TO USE
* ----------
*   Define a knob before the first header that reads it is included, or on the
* compiler's command line: -DD_CFG_COMPRESS_CODEC_BZIP2=0, to leave bzip2 out
* where it is installed, say. Each is checked here, and a value out of range
* stops the build with its #error.
*
* OPTIONS
* -------
*   None here: each call's struct dj_compress_options tunes its codec at run
* time, and where it says nothing, d_compress_options_resolve gives the build's
* defaults.
*
* CONFIGURATION
* -------------
*   D_CFG_COMPRESS_ALL, and D_CFG_COMPRESS_CODEC_DEFLATE, _BZIP2, _LZMA, _ZSTD,
* _LZ4 and _BROTLI, which codecs are compiled in, each where installed (1).
* D_CFG_COMPRESS_PIN_THREADS and D_CFG_COMPRESS_PIN_DEFAULTS, what determinism
* costs (1). D_CFG_COMPRESS_CHUNK, a streaming leaf's buffer, at least 1024
* bytes (65536). D_CFG_COMPRESS_DEFAULT_LEVEL, 0 to 9 (6).
* D_CFG_COMPRESS_GZIP_OS, a byte, or -2 for zlib's (255).
* D_CFG_COMPRESS_VALIDATE, the range checks (1). D_CFG_COMPRESS_EXCEPTIONS,
* C++'s throwing API (as the compiler has exceptions).
*
*
* path:      /inc/djinterp/config/c/util/compress/cfg_compress.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.05
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Aggregate
         1.  D_CFG_COMPRESS_ALL
    2.  Per-codec enables
         1.  D_CFG_COMPRESS_CODEC_DEFLATE
         2.  D_CFG_COMPRESS_CODEC_BZIP2
         3.  D_CFG_COMPRESS_CODEC_LZMA
         4.  D_CFG_COMPRESS_CODEC_ZSTD
         5.  D_CFG_COMPRESS_CODEC_LZ4
         6.  D_CFG_COMPRESS_CODEC_BROTLI
    3.  Determinism
         1.  D_CFG_COMPRESS_PIN_THREADS
         2.  D_CFG_COMPRESS_PIN_DEFAULTS
    4.  Sizes and defaults
         1.  D_CFG_COMPRESS_CHUNK
         2.  D_CFG_COMPRESS_DEFAULT_LEVEL
         3.  D_CFG_COMPRESS_GZIP_OS
    5.  Validation
         1.  D_CFG_COMPRESS_VALIDATE
    6.  C++ surface
         1.  D_CFG_COMPRESS_EXCEPTIONS
2.  VALIDATION
    ----------
    1.  Literals and ranges
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_COMPRESS_DEFLATE / _BZIP2 / _LZMA / _ZSTD / _LZ4 /
              _BROTLI
         2.  D_INTERNAL_COMPRESS_ZSTD_LEAF / _LZ4_LEAF
         3.  D_INTERNAL_COMPRESS_BROTLI_ENCODE / _DECODE
         4.  D_INTERNAL_COMPRESS_ZLIB_WRAP / _GZIP_WRAP
         5.  D_INTERNAL_COMPRESS_ZLIB_LEAF
         6.  D_INTERNAL_COMPRESS_PIN_THREADS / _PIN_DEFAULTS / _VALIDATE /
              _EXCEPTIONS
         7.  D_INTERNAL_COMPRESS_CHUNK / _DEFAULT_LEVEL / _GZIP_OS
*/

#ifndef DJINTERP_CONFIG_C_UTIL_COMPRESS_CFG_COMPRESS_H
#define DJINTERP_CONFIG_C_UTIL_COMPRESS_CFG_COMPRESS_H 1

// djinterp
#include "../../../cfg_common.h"                         // D_CFG_IS_BOOL, D_CFG_IS_ON, D_CFG_NORM
#include "../../../../env/util/compress/env_compress.h"  // D_ENV_COMPRESSION_HAVE_*


//==============================================================================
// 1.  KNOBS
//==============================================================================


// 1.1    Aggregate
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_COMPRESS_ALL
//   knob: aggregate fallback for every per-codec enable in 1.2. Set 0 to
// compile out every third-party codec at once, leaving `store` - which is
// implemented in the kernel and is not gated, because a build with no codec
// must still be a working build rather than a broken one. Individual knobs
// override this; the cascade is individual > aggregate > detection.
#ifndef D_CFG_COMPRESS_ALL
    #define D_CFG_COMPRESS_ALL 1
#endif  // D_CFG_COMPRESS_ALL

// 1.2    Per-codec enables
//------------------------------------------------------------------------------
//   Each defaults to (aggregate and detected). A codec that is not installed
// stays off however these are set: configuration selects among what exists, it
// does not conjure. Turning one off while it is installed is the supported
// direction, and is how a build drops a dependency it does not want linked.

// 1.2.1
// D_CFG_COMPRESS_CODEC_DEFLATE
//   knob: raw DEFLATE, and with it the zlib and gzip wrappers - one provider
// serves all three framings, so they cannot be enabled separately.
#ifndef D_CFG_COMPRESS_CODEC_DEFLATE
    #define D_CFG_COMPRESS_CODEC_DEFLATE D_CFG_COMPRESS_ALL
#endif  // D_CFG_COMPRESS_CODEC_DEFLATE

// 1.2.2
// D_CFG_COMPRESS_CODEC_BZIP2
//   knob: bzip2 (.bz2).
#ifndef D_CFG_COMPRESS_CODEC_BZIP2
    #define D_CFG_COMPRESS_CODEC_BZIP2 D_CFG_COMPRESS_ALL
#endif  // D_CFG_COMPRESS_CODEC_BZIP2

// 1.2.3
// D_CFG_COMPRESS_CODEC_LZMA
//   knob: xz / lzma (liblzma).
#ifndef D_CFG_COMPRESS_CODEC_LZMA
    #define D_CFG_COMPRESS_CODEC_LZMA D_CFG_COMPRESS_ALL
#endif  // D_CFG_COMPRESS_CODEC_LZMA

// 1.2.4
// D_CFG_COMPRESS_CODEC_ZSTD
//   knob: Zstandard.
#ifndef D_CFG_COMPRESS_CODEC_ZSTD
    #define D_CFG_COMPRESS_CODEC_ZSTD D_CFG_COMPRESS_ALL
#endif  // D_CFG_COMPRESS_CODEC_ZSTD

// 1.2.5
// D_CFG_COMPRESS_CODEC_LZ4
//   knob: LZ4 frame.
#ifndef D_CFG_COMPRESS_CODEC_LZ4
    #define D_CFG_COMPRESS_CODEC_LZ4 D_CFG_COMPRESS_ALL
#endif  // D_CFG_COMPRESS_CODEC_LZ4

// 1.2.6
// D_CFG_COMPRESS_CODEC_BROTLI
//   knob: Brotli. Needs both the encoder and the decoder library; a build
// carrying only one reports the codec unavailable rather than half-present.
#ifndef D_CFG_COMPRESS_CODEC_BROTLI
    #define D_CFG_COMPRESS_CODEC_BROTLI D_CFG_COMPRESS_ALL
#endif  // D_CFG_COMPRESS_CODEC_BROTLI

// 1.3    Determinism
//------------------------------------------------------------------------------
//   These are the knobs that trade throughput for reproducibility. They are
// separated from everything else because they are the ones a user might
// legitimately want off, and because turning them off is a decision with a
// consequence rather than a preference.

// 1.3.1
// D_CFG_COMPRESS_PIN_THREADS
//   knob: pin every codec's worker count to a single thread (1, the default),
// or let the backend choose (0).
//   On is required for goals §2. A multi-threaded encoder partitions its input
// by worker count, so the same bytes compressed on a 4-core and a 64-core
// machine produce different output - a parity divergence with no bug behind
// it, and one that only appears when the two forks run on different hardware.
//   Turn it off only for a build where throughput matters and byte-identical
// output does not. A parity suite run against such a build is meaningless, so
// cfg_testing.h forces this back on in a test build.
#ifndef D_CFG_COMPRESS_PIN_THREADS
    #define D_CFG_COMPRESS_PIN_THREADS 1
#endif  // D_CFG_COMPRESS_PIN_THREADS

// 1.3.2
// D_CFG_COMPRESS_PIN_DEFAULTS
//   knob: resolve unspecified knobs from the core's pinned table (1, the
// default) rather than leaving them for the backend (0).
//   On is what makes two builds linking different library versions produce the
// same bytes. Off restores the historical behaviour documented as "-1 selects
// the backend default", which is faster to reason about and gives up parity
// across library upgrades. There is no third option: a default comes from
// somewhere, and the only question is whether that somewhere is versioned.
#ifndef D_CFG_COMPRESS_PIN_DEFAULTS
    #define D_CFG_COMPRESS_PIN_DEFAULTS 1
#endif  // D_CFG_COMPRESS_PIN_DEFAULTS

// 1.4    Sizes and defaults
//------------------------------------------------------------------------------
// 1.4.1
// D_CFG_COMPRESS_CHUNK
//   knob: the staging-buffer size, in bytes, a streaming leaf reads and writes
// in. Default 65536.
//   It is a stack buffer, so raising it raises every codec leaf's frame size;
// lower it on a constrained target rather than raising it for throughput, which
// it does not meaningfully affect. It must exceed a single codec block for the
// multi-chunk path to be exercised at all - the standard test corpus is sized
// against the default, so a build that lowers this should re-check that its
// large-payload tests still cross the boundary.
#ifndef D_CFG_COMPRESS_CHUNK
    #define D_CFG_COMPRESS_CHUNK 65536
#endif  // D_CFG_COMPRESS_CHUNK

// 1.4.2
// D_CFG_COMPRESS_DEFAULT_LEVEL
//   knob: the generic effort a pristine option set resolves to, on the 0-9
// scale. Default 6.
//   This is the single number that moves when a project wants "smaller by
// default" or "faster by default" across every codec at once, and it is pinned
// here rather than per-codec because the per-codec scales are derived from it.
#ifndef D_CFG_COMPRESS_DEFAULT_LEVEL
    #define D_CFG_COMPRESS_DEFAULT_LEVEL 6
#endif  // D_CFG_COMPRESS_DEFAULT_LEVEL

// 1.4.3
// D_CFG_COMPRESS_GZIP_OS
//   knob: the OS byte a gzip header gets when neither the header nor the
// option set chooses one. Default 255, RFC 1952's "unknown".
//   255 makes the same input give the same bytes on every machine, which is
// what a build or a test that pins a hash needs. Set 0 to 255 for a fixed byte
// (3 matches GNU gzip on Unix), or -2, D_GZIP_OS_ZLIB, for the byte zlib picks
// on each platform, as djinterp wrote before 2026-11-20.
#ifndef D_CFG_COMPRESS_GZIP_OS
    #define D_CFG_COMPRESS_GZIP_OS 255
#endif  // D_CFG_COMPRESS_GZIP_OS

// 1.5    Validation
//------------------------------------------------------------------------------
// 1.5.1
// D_CFG_COMPRESS_VALIDATE
//   knob: range-check option knobs before dispatching (1, the default), or
// trust the caller (0).
//   The check is a walk over a fifteen-entry table, so it costs nothing
// measurable next to an encode. Off exists for a build that has already
// validated upstream and wants the leaf to be a pure dispatch - but note that
// an out-of-range knob then reaches the backend, where the failure is a
// backend error rather than a named offending knob.
#ifndef D_CFG_COMPRESS_VALIDATE
    #define D_CFG_COMPRESS_VALIDATE 1
#endif  // D_CFG_COMPRESS_VALIDATE

// 1.6    C++ surface
//------------------------------------------------------------------------------
// 1.6.1
// D_CFG_COMPRESS_EXCEPTIONS
//   knob: compile the throwing convenience API (`compress<gzip>(data)`).
// Defaults from the compiler's exception support; set 0 to omit it even where
// exceptions are enabled. The non-throwing try_* API is always present and is
// unaffected, so turning this off narrows the surface rather than degrading it.
//   Until 2026.10.31 compress.hpp decided this itself, as
// D_ENV_COMPRESSION_HAS_EXCEPTIONS; a build that still sets that name gets it
// as this knob's default, and reads the answer as
// D_INTERNAL_COMPRESS_EXCEPTIONS, which is all that is defined now.
#ifndef D_CFG_COMPRESS_EXCEPTIONS
    #if defined(D_ENV_COMPRESSION_HAS_EXCEPTIONS)
        #define D_CFG_COMPRESS_EXCEPTIONS D_ENV_COMPRESSION_HAS_EXCEPTIONS
    #elif ( defined(__cpp_exceptions) ||                                       \
            defined(__EXCEPTIONS)     ||                                       \
            defined(_CPPUNWIND) )
        #define D_CFG_COMPRESS_EXCEPTIONS 1
    #else
        #define D_CFG_COMPRESS_EXCEPTIONS 0
    #endif
#endif  // D_CFG_COMPRESS_EXCEPTIONS


//==============================================================================
// 2.  VALIDATION
//==============================================================================


// 2.1    Literals and ranges
//------------------------------------------------------------------------------
//   Boolean knobs are checked as literals, not arithmetically: `-DKNOB=yes`
// normalizes to 0 and would silently disable something the user asked to
// enable. The three numeric knobs are range-checked instead.

#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_ALL)
    #error "D_CFG_COMPRESS_ALL must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_CODEC_DEFLATE)
    #error "D_CFG_COMPRESS_CODEC_DEFLATE must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_CODEC_BZIP2)
    #error "D_CFG_COMPRESS_CODEC_BZIP2 must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_CODEC_LZMA)
    #error "D_CFG_COMPRESS_CODEC_LZMA must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_CODEC_ZSTD)
    #error "D_CFG_COMPRESS_CODEC_ZSTD must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_CODEC_LZ4)
    #error "D_CFG_COMPRESS_CODEC_LZ4 must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_CODEC_BROTLI)
    #error "D_CFG_COMPRESS_CODEC_BROTLI must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_PIN_THREADS)
    #error "D_CFG_COMPRESS_PIN_THREADS must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_PIN_DEFAULTS)
    #error "D_CFG_COMPRESS_PIN_DEFAULTS must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_VALIDATE)
    #error "D_CFG_COMPRESS_VALIDATE must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_COMPRESS_EXCEPTIONS)
    #error "D_CFG_COMPRESS_EXCEPTIONS must be 0 or 1"
#endif

#if ( D_CFG_NORM(D_CFG_COMPRESS_CHUNK) < 1024 )
    #error "D_CFG_COMPRESS_CHUNK must be at least 1024 bytes"
#endif
#if ( (D_CFG_NORM(D_CFG_COMPRESS_DEFAULT_LEVEL) < 0) ||                        \
      (D_CFG_NORM(D_CFG_COMPRESS_DEFAULT_LEVEL) > 9) )
    #error "D_CFG_COMPRESS_DEFAULT_LEVEL must be on the 0-9 generic scale"
#endif
#if ( (D_CFG_NORM(D_CFG_COMPRESS_GZIP_OS) < -2)  ||                           \
      (D_CFG_NORM(D_CFG_COMPRESS_GZIP_OS) == -1) ||                           \
      (D_CFG_NORM(D_CFG_COMPRESS_GZIP_OS) > 255) )
    #error "D_CFG_COMPRESS_GZIP_OS must be a byte, 0 to 255, or -2 for zlib's"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================


// 3.1    Effective values
//------------------------------------------------------------------------------
//   What compress_common.h and the two faces actually read. Each folds the
// user's choice together with the environment's answer, so the module branches
// on one symbol and contains no config logic of its own.

// 3.1.1
// D_INTERNAL_COMPRESS_DEFLATE / _BZIP2 / _LZMA / _ZSTD / _LZ4 / _BROTLI
//   resolved: 1 when the codec is both detected and wanted. The conjunction is
// the whole point: a module reading only the detection would compile in a
// library the user asked to exclude, and a module reading only the config would
// try to call one that is not installed.

// D_INTERNAL_COMPRESS_DEFLATE
//   resolved: 1 when DEFLATE is detected and wanted.
#define D_INTERNAL_COMPRESS_DEFLATE                                            \
    ( (D_ENV_COMPRESSION_HAVE_DEFLATE) &&                                      \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_DEFLATE)) )

// D_INTERNAL_COMPRESS_BZIP2
//   resolved: 1 when bzip2 is detected and wanted.
#define D_INTERNAL_COMPRESS_BZIP2                                              \
    ( (D_ENV_COMPRESSION_HAVE_BZIP2) &&                                        \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_BZIP2)) )

// D_INTERNAL_COMPRESS_LZMA
//   resolved: 1 when LZMA is detected and wanted.
#define D_INTERNAL_COMPRESS_LZMA                                               \
    ( (D_ENV_COMPRESSION_HAVE_LZMA) &&                                         \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_LZMA)) )

// D_INTERNAL_COMPRESS_ZSTD
//   resolved: 1 when zstd is detected and wanted, and the kernel has its leaf.
#define D_INTERNAL_COMPRESS_ZSTD                                               \
    ( (D_ENV_COMPRESSION_HAVE_ZSTD)            &&                              \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_ZSTD)) &&                              \
      (D_INTERNAL_COMPRESS_ZSTD_LEAF) )

// D_INTERNAL_COMPRESS_LZ4
//   resolved: 1 when LZ4 is detected and wanted, and the kernel has its leaf.
#define D_INTERNAL_COMPRESS_LZ4                                                \
    ( (D_ENV_COMPRESSION_HAVE_LZ4)            &&                               \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_LZ4)) &&                               \
      (D_INTERNAL_COMPRESS_LZ4_LEAF) )

// D_INTERNAL_COMPRESS_BROTLI
//   resolved: 1 when Brotli is detected and wanted.
#define D_INTERNAL_COMPRESS_BROTLI                                             \
    ( (D_ENV_COMPRESSION_HAVE_BROTLI) &&                                       \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_BROTLI)) )

// 3.1.2
// D_INTERNAL_COMPRESS_ZSTD_LEAF / _LZ4_LEAF
//   resolved: 1 when compress_common.c has the codec's leaf. Neither has one
// yet, so neither codec is available whatever is detected: a codec the kernel
// reports available must round-trip, and one it cannot run is UNAVAILABLE, said
// up front rather than after the call (2026.11.09). Each becomes 1 with its
// leaf.

// D_INTERNAL_COMPRESS_ZSTD_LEAF
//   resolved: zstd's leaf: 0, none yet.
#define D_INTERNAL_COMPRESS_ZSTD_LEAF  0

// D_INTERNAL_COMPRESS_LZ4_LEAF
//   resolved: LZ4's leaf: 0, none yet.
#define D_INTERNAL_COMPRESS_LZ4_LEAF   0

// 3.1.3
// D_INTERNAL_COMPRESS_BROTLI_ENCODE / _DECODE
//   resolved: the two halves of Brotli, each detected and wanted. The C kernel
// answers "can compress" and "can decompress" separately, so it reads one half
// each; the knob governs both.

// D_INTERNAL_COMPRESS_BROTLI_ENCODE
//   resolved: 1 when Brotli's encoder is detected and Brotli wanted.
#define D_INTERNAL_COMPRESS_BROTLI_ENCODE                                      \
    ( (D_ENV_COMPRESSION_HAVE_BROTLI_ENCODE) &&                                \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_BROTLI)) )

// D_INTERNAL_COMPRESS_BROTLI_DECODE
//   resolved: 1 when Brotli's decoder is detected and Brotli wanted.
#define D_INTERNAL_COMPRESS_BROTLI_DECODE                                      \
    ( (D_ENV_COMPRESSION_HAVE_BROTLI_DECODE) &&                                \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_BROTLI)) )

// 3.1.4
// D_INTERNAL_COMPRESS_ZLIB_WRAP / _GZIP_WRAP
//   resolved: the two DEFLATE framings, which ride on the same provider and the
// same enable - there is no configuration in which a build has raw DEFLATE and
// wants the zlib wrapper excluded.

// D_INTERNAL_COMPRESS_ZLIB_WRAP
//   resolved: 1 when zlib's framing is detected and DEFLATE wanted.
#define D_INTERNAL_COMPRESS_ZLIB_WRAP                                          \
    ( (D_ENV_COMPRESSION_HAVE_ZLIB_WRAP) &&                                    \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_DEFLATE)) )

// D_INTERNAL_COMPRESS_GZIP_WRAP
//   resolved: 1 when gzip's framing is detected and DEFLATE wanted.
#define D_INTERNAL_COMPRESS_GZIP_WRAP                                          \
    ( (D_ENV_COMPRESSION_HAVE_GZIP_WRAP) &&                                    \
      (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_DEFLATE)) )

// 3.1.5
// D_INTERNAL_COMPRESS_ZLIB_LEAF
//   resolved: 1 when the C kernel compiles its zlib-family leaf: DEFLATE is
// wanted and zlib or zlib-ng provides it. compress_common.c includes <zlib.h>
// under it, so an excluded codec is neither compiled nor linked.
#define D_INTERNAL_COMPRESS_ZLIB_LEAF                                          \
    ( (D_CFG_IS_ON(D_CFG_COMPRESS_CODEC_DEFLATE)) &&                           \
      ( (D_ENV_COMPRESSION_HAVE_ZLIB) ||                                       \
        (D_ENV_COMPRESSION_HAVE_ZLIBNG) ) )

// 3.1.6
// D_INTERNAL_COMPRESS_PIN_THREADS / _PIN_DEFAULTS / _VALIDATE / _EXCEPTIONS
//   resolved: the determinism, validation and surface gates, normalised to a
// strict 0/1 so a module may use them in `#if` without D_CFG_IS_ON.
//   In a test build the two determinism gates are forced on regardless of the
// user's setting: a parity suite run against a build that lets the backend pick
// its own thread count is not measuring parity, and silently producing a green
// diff from such a build would be worse than refusing to run.

// D_INTERNAL_COMPRESS_PIN_THREADS
//   resolved: 1 in a test build, or under D_CFG_COMPRESS_PIN_THREADS.
#if ( D_CFG_IS_ON(D_CFG_TESTING) || D_CFG_IS_ON(D_CFG_COMPRESS_PIN_THREADS) )
    #define D_INTERNAL_COMPRESS_PIN_THREADS 1
#else
    #define D_INTERNAL_COMPRESS_PIN_THREADS 0
#endif

// D_INTERNAL_COMPRESS_PIN_DEFAULTS
//   resolved: 1 in a test build, or under D_CFG_COMPRESS_PIN_DEFAULTS.
#if ( D_CFG_IS_ON(D_CFG_TESTING) || D_CFG_IS_ON(D_CFG_COMPRESS_PIN_DEFAULTS) )
    #define D_INTERNAL_COMPRESS_PIN_DEFAULTS 1
#else
    #define D_INTERNAL_COMPRESS_PIN_DEFAULTS 0
#endif

// D_INTERNAL_COMPRESS_VALIDATE
//   resolved: 1 under D_CFG_COMPRESS_VALIDATE.
#if D_CFG_IS_ON(D_CFG_COMPRESS_VALIDATE)
    #define D_INTERNAL_COMPRESS_VALIDATE 1
#else
    #define D_INTERNAL_COMPRESS_VALIDATE 0
#endif

// D_INTERNAL_COMPRESS_EXCEPTIONS
//   resolved: 1 under D_CFG_COMPRESS_EXCEPTIONS.
#if D_CFG_IS_ON(D_CFG_COMPRESS_EXCEPTIONS)
    #define D_INTERNAL_COMPRESS_EXCEPTIONS 1
#else
    #define D_INTERNAL_COMPRESS_EXCEPTIONS 0
#endif

// 3.1.7
// D_INTERNAL_COMPRESS_CHUNK / _DEFAULT_LEVEL / _GZIP_OS
//   resolved: the numeric knobs, passed through after range validation so the
// module reads one name rather than a knob plus a bounds check.

// D_INTERNAL_COMPRESS_CHUNK
//   resolved: D_CFG_COMPRESS_CHUNK.
#define D_INTERNAL_COMPRESS_CHUNK           D_CFG_COMPRESS_CHUNK

// D_INTERNAL_COMPRESS_DEFAULT_LEVEL
//   resolved: D_CFG_COMPRESS_DEFAULT_LEVEL.
#define D_INTERNAL_COMPRESS_DEFAULT_LEVEL   D_CFG_COMPRESS_DEFAULT_LEVEL

// D_INTERNAL_COMPRESS_GZIP_OS
//   resolved: D_CFG_COMPRESS_GZIP_OS.
#define D_INTERNAL_COMPRESS_GZIP_OS         D_CFG_COMPRESS_GZIP_OS


#endif  // DJINTERP_CONFIG_C_UTIL_COMPRESS_CFG_COMPRESS_H
