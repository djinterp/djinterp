/*******************************************************************************
* djinterp [cpp][test]                                         test_compress.hpp
*
* Checks of compressed output, for any suite.
*   A shared testing module for compression: not the unit tests of any one
* codec, but the reusable surface any suite reaches for when it verifies
* compressed output, whether that output came from compress.hpp itself or
* from a module that leans on it (the archive layer, the PDF writer, a
* document bundler and the like).
*
*   It offers four things such a test wants again and again:
*
*     payloads      fixed input corpora (empty, tiny, text, repetitive,
*                   incompressible, holding NULs, and large enough to cross
*                   the codecs' internal chunks), so every suite runs the same
*                   battery;
*     signatures    magic-byte predicates ("is this really a gzip, zlib,
*                   bzip2, xz, zstd or lz4 stream?"), and
*                   has_expected_signature<Codec>, dispatched on a codec's tag
*                   to the framing it must write (store, raw deflate and
*                   brotli have no fixed magic, and always pass);
*     verification  the reusable checks: roundtrip<Codec> (a whole compress
*                   and decompress cycle as a report to inspect),
*                   roundtrips<Codec> (strict: the codec must be there),
*                   facade_roundtrip_ok<Codec> (whatever the build: a correct
*                   facade round-trips or says the codec is not there), and
*                   decompresses_to<Codec> and is_valid_stream<Codec> (for
*                   another module's bytes);
*     availability  is_available<Codec>, a thin re-export, so a suite can
*                   hold a real codec's assertion to what the build compiled.
*
*   Every helper is built on the facade's calls that do not throw
* (try_compress, try_decompress), so the header compiles and works whether or
* not the unit that includes it has exceptions. Its floor is C++11; it is
* header-only, and its one djinterp dependency is the facade it exercises.
*
* HOW TO USE
* ----------
*   Make a payload (make_text, make_repeated, make_pattern,
* make_incompressible, make_with_nuls), round-trip it with roundtrip or
* roundtrips<Codec>, and check the output with has_expected_signature and
* is_valid_stream.
*
* OPTIONS
* -------
*   The compress_options roundtrip takes.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/compress/test_compress.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PAYLOADS
    --------
2.  SIGNATURES
    ----------
    1.  The magic bytes
    2.  By the codec's tag
3.  VERIFICATION
    ------------
    1.  DRoundtripReport
    2.  The checks
4.  AVAILABILITY
    ------------
*/

#ifndef DJINTERP_TEST_COMPRESS_HPP
#define DJINTERP_TEST_COMPRESS_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string (byte_blob)
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"                       // framework root
#include "../../../../cpp/util/compress/compress.hpp"         // the facade
#include "../../../../cpp/util/compress/compress_detect.hpp"  // the framing
#include "../../../../cpp/util/compress/compress_options.hpp"  // compress_options
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  PAYLOADS
//==============================================================================
//   fixed input builders. It matters that they are fixed: a codec test that
// fails should fail the same way on every run and every machine, so none
// touches a real source of randomness; the "incompressible" stream is a fixed
// linear congruential sequence, made again from its seed.

/**
 * @brief Gives `_n` copies of the byte `_c`: the most compressible input there
 *        is (one run), for confirming a codec shrinks redundant data and for
 *        its run-length paths.
 *
 * @warning Allocates.
 *
 * @param[in] _c  the byte.
 * @param[in] _n  how many.
 * @return the bytes.
 */
inline
byte_blob
make_repeated(
    char        _c,
    std::size_t _n
)
{
    return byte_blob(_n,
                     _c);
}

/**
 * @brief Gives `_n` bytes cycling 0x00, 0x01, ..., 0xFF, 0x00, ...: the whole
 *        byte range (NUL among them) with mild, regular redundancy.
 *
 * @warning Allocates.
 *
 * @param[in] _n  how many.
 * @return the bytes.
 */
inline
byte_blob
make_pattern(
    std::size_t _n
)
{
    byte_blob   out{};
    std::size_t i = 0;

    out.reserve(_n);

    // each byte, its place's low byte
    for (i = 0; i < _n; ++i)
    {
        out.push_back(static_cast<char>(static_cast<unsigned char>(i &
                                                                   0xFFu)));
    }

    return out;
}

/**
 * @brief Gives `_n` bytes of repeating ASCII prose: text with the partial
 *        redundancy real documents have, the natural case for the codecs the
 *        archive and document layers drive.
 *
 * @warning Allocates.
 *
 * @param[in] _n  how many.
 * @return the bytes.
 */
inline
byte_blob
make_text(
    std::size_t _n
)
{
    static const char SEED[]      =
        "the quick brown fox jumps over the lazy dog. ";
    const std::size_t seed_length = (sizeof(SEED) - 1u);
    byte_blob         out{};

    out.reserve(_n);

    // the phrase tiled, the last cut to the length asked
    while (out.size() < _n)
    {
        const std::size_t remaining = (_n - out.size());
        const std::size_t take      = (remaining < seed_length) ? remaining
                                                                : seed_length;

        out.append(SEED,
                   take);
    }

    return out;
}

/**
 * @brief Gives `_n` pseudo-random bytes from a fixed LCG seeded by `_seed`:
 *        high entropy that a compressor cannot shrink, for the bound that
 *        output may be larger than its input and for the buffer sizing, yet
 *        made again exactly from the seed.
 *
 * @warning Allocates.
 *
 * @param[in] _n     how many.
 * @param[in] _seed  the seed; 0 is taken as the default.
 * @return the bytes.
 */
inline
byte_blob
make_incompressible(
    std::size_t      _n,
    re_std::uint32_t _seed = 0x1234ABCDu
)
{
    byte_blob        out{};
    re_std::uint32_t state = 0;
    std::size_t      i     = 0;

    out.reserve(_n);

    // a state that is not 0 keeps the generator from sticking at 0
    state = (_seed != 0u) ? _seed : 0x1234ABCDu;

    // each byte, the state's high byte
    for (i = 0; i < _n; ++i)
    {
        // the LCG of Numerical Recipes; the high byte is the least correlated
        state = (state * 1664525u) + 1013904223u;
        out.push_back(
            static_cast<char>(
                static_cast<unsigned char>((state >> 24) & 0xFFu)));
    }

    return out;
}

/**
 * @brief Gives `_n` bytes with NULs throughout, so a round trip proves the
 *        codec's path carries a length and never takes the buffer as a C
 *        string.
 *
 * @warning Allocates.
 *
 * @param[in] _n  how many.
 * @return the bytes: every third a NUL, the rest walking the alphabet.
 */
inline
byte_blob
make_with_nuls(
    std::size_t _n
)
{
    byte_blob   out{};
    std::size_t i = 0;

    out.reserve(_n);

    // every third byte a NUL; the rest walk the printable alphabet
    for (i = 0; i < _n; ++i)
    {
        const char b = ((i % 3u) == 0u)
                           ? static_cast<char>(0x00)
                           : static_cast<char>(static_cast<unsigned char>(
                                 'A' + (i % 26u)));

        out.push_back(b);
    }

    return out;
}

/**
 * @brief Gives a battery of inputs for a codec's round-trip sweep.
 *
 * @warning Allocates.
 *
 * @return empty, one byte, short text, a long single run, the byte cycle,
 *         medium prose, medium entropy, a buffer holding NULs, and two large
 *         payloads (prose and entropy) past the 64 KiB chunk the streaming
 *         decoders read, so the path of several chunks is covered.
 */
inline
std::vector<byte_blob>
standard_corpus()
{
    std::vector<byte_blob> corpus{};

    corpus.push_back(byte_blob());                  // empty
    corpus.push_back(byte_blob("A"));               // one byte
    corpus.push_back(byte_blob("hello, world"));    // short text
    corpus.push_back(make_repeated('Z',
                                   4096));          // a long run
    corpus.push_back(make_pattern(1024));           // the byte cycle
    corpus.push_back(make_text(8192));              // medium prose
    corpus.push_back(make_incompressible(8192));    // medium entropy
    corpus.push_back(make_with_nuls(1500));         // NULs
    corpus.push_back(make_text(200000));            // large prose (>64K)
    corpus.push_back(make_incompressible(160000));  // large entropy (>64K)

    return corpus;
}


//==============================================================================
// 2.  SIGNATURES
//==============================================================================


// 2.1    The magic bytes
//------------------------------------------------------------------------------
//   the magic-byte predicates moved to cpp/util/compress/compress_detect.hpp,
// where the framing rules sit beside the codecs, written over the kernel's
// table of signatures. They are re-exported here, so every dt:: call site
// goes on compiling; the spellings by tag (2.2) stay here, as the codecs'
// tags are declared in compress.hpp, which the detect header does not depend
// on, on purpose.

using ::djinterp::has_gzip_magic;
using ::djinterp::has_zlib_magic;
using ::djinterp::has_bzip2_magic;
using ::djinterp::has_xz_magic;
using ::djinterp::has_zstd_magic;
using ::djinterp::has_lz4_frame_magic;
using ::djinterp::codec_signature_matches;
using ::djinterp::codec_signature_length;
using ::djinterp::detect_codec;
using ::djinterp::pack_crc32;

// 2.2    By the codec's tag
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Store writes no framing: any bytes pass.
     *
     * @return `true`.
     */
    inline
    bool
    signature_of(
        codecs::store,
        const byte_blob&
    )
    {
        return true;
    }

    /**
     * @brief Raw deflate writes no framing: any bytes pass.
     *
     * @return `true`.
     */
    inline
    bool
    signature_of(
        codecs::deflate,
        const byte_blob&
    )
    {
        return true;
    }

    /**
     * @brief Says whether `_b` starts as zlib's framing does.
     *
     * @param[in] _b  the bytes.
     * @return has_zlib_magic(_b).
     */
    inline
    bool
    signature_of(
        codecs::zlib,
        const byte_blob& _b
    )
    {
        return has_zlib_magic(_b);
    }

    /**
     * @brief Says whether `_b` starts as gzip's framing does.
     *
     * @param[in] _b  the bytes.
     * @return has_gzip_magic(_b).
     */
    inline
    bool
    signature_of(
        codecs::gzip,
        const byte_blob& _b
    )
    {
        return has_gzip_magic(_b);
    }

    /**
     * @brief Says whether `_b` starts as bzip2's framing does.
     *
     * @param[in] _b  the bytes.
     * @return has_bzip2_magic(_b).
     */
    inline
    bool
    signature_of(
        codecs::bzip2,
        const byte_blob& _b
    )
    {
        return has_bzip2_magic(_b);
    }

    /**
     * @brief Says whether `_b` starts as xz's framing does.
     *
     * @param[in] _b  the bytes.
     * @return has_xz_magic(_b).
     */
    inline
    bool
    signature_of(
        codecs::xz,
        const byte_blob& _b
    )
    {
        return has_xz_magic(_b);
    }

    /**
     * @brief Says whether `_b` starts as zstd's framing does.
     *
     * @param[in] _b  the bytes.
     * @return has_zstd_magic(_b).
     */
    inline
    bool
    signature_of(
        codecs::zstd,
        const byte_blob& _b
    )
    {
        return has_zstd_magic(_b);
    }

    /**
     * @brief Says whether `_b` starts as an lz4 frame does.
     *
     * @param[in] _b  the bytes.
     * @return has_lz4_frame_magic(_b).
     */
    inline
    bool
    signature_of(
        codecs::lz4,
        const byte_blob& _b
    )
    {
        return has_lz4_frame_magic(_b);
    }

    /**
     * @brief Brotli writes no fixed magic: any bytes pass.
     *
     * @return `true`.
     */
    inline
    bool
    signature_of(
        codecs::brotli,
        const byte_blob&
    )
    {
        return true;
    }

NS_END  // internal

/**
 * @brief Says whether `_b` starts with the framing `Codec` must write.
 *
 * @tparam Codec  the codec's tag.
 * @param[in] _b  the bytes.
 * @return `true` when it does; always `true` for the codecs with no fixed
 *         prefix (store, deflate, brotli).
 *
 * Dispatched on the tag, over internal::signature_of.
 */
template<typename Codec>
inline
bool
has_expected_signature(
    const byte_blob& _b
)
{
    return internal::signature_of(Codec(),
                                  _b);
}


//==============================================================================
// 3.  VERIFICATION
//==============================================================================


// 3.1    DRoundtripReport
//------------------------------------------------------------------------------
// DRoundtripReport
//   struct: the whole record of one compress and decompress cycle, so a
// caller can see what happened, not one bool. `available` says whether the
// build compiled the codec; `restored_equals_input` is true only when the
// decompression succeeded and gave the original bytes back.
struct DRoundtripReport
{
    bool        available;              // whether the build has the codec
    status      compress_status;        // what compressing said
    status      decompress_status;      // what decompressing said
    byte_blob   compressed;             // the compressed bytes
    byte_blob   restored;               // the bytes decompressed
    bool        restored_equals_input;  // whether they are the input
    std::size_t input_size;             // the input's size
    std::size_t compressed_size;        // the compressed size
};

// 3.2    The checks
//------------------------------------------------------------------------------

/**
 * @brief Runs `_in` through try_compress<Codec>, then try_decompress<Codec>.
 *
 * @warning Allocates.
 *
 * @tparam Codec  the codec's tag.
 * @param[in] _in   the input.
 * @param[in] _opt  the compression's options.
 * @return the cycle's report.
 *
 * It never throws, being built on the calls that do not. When the codec is
 * not there, both report status_unavailable and restored_equals_input is
 * false; .available tells that apart from a true failure.
 */
template<typename Codec>
inline
DRoundtripReport
roundtrip(
    const byte_blob&        _in,
    const compress_options& _opt = compress_options()
)
{
    DRoundtripReport r{};

    r.available         = codec_is_available<Codec>();
    r.input_size        = _in.size();
    r.compress_status   = try_compress<Codec>(_in,
                                              r.compressed,
                                              _opt);
    r.compressed_size   = r.compressed.size();
    r.decompress_status = try_decompress<Codec>(r.compressed,
                                                r.restored);

    r.restored_equals_input = ( (r.decompress_status == status_ok) &&
                                (r.restored == _in) );

    return r;
}

/**
 * @brief The strict check: `Codec` is there, the cycle succeeds, and the
 *        output is the input.
 *
 * @warning Allocates.
 *
 * @tparam Codec  the codec's tag.
 * @param[in] _in   the input.
 * @param[in] _opt  the compression's options.
 * @return `true` when all three hold.
 *
 * For a caller that has established, or requires, that the codec is there.
 */
template<typename Codec>
inline
bool
roundtrips(
    const byte_blob&        _in,
    const compress_options& _opt = compress_options()
)
{
    const DRoundtripReport r = roundtrip<Codec>(_in,
                                                _opt);

    return ( (r.available) &&
             (r.compress_status   == status_ok) &&
             (r.decompress_status == status_ok) &&
             (r.restored_equals_input) );
}

/**
 * @brief The check whatever the build: a correct facade round-trips the
 *        input when the codec is there, and when it is not, compressing says
 *        status_unavailable and writes nothing.
 *
 * @warning Allocates.
 *
 * @tparam Codec  the codec's tag.
 * @param[in] _in   the input.
 * @param[in] _opt  the compression's options.
 * @return `true` in either correct case, so a suite can assert it for every
 *         codec whatever the build compiled.
 */
template<typename Codec>
inline
bool
facade_roundtrip_ok(
    const byte_blob&        _in,
    const compress_options& _opt = compress_options()
)
{
    const DRoundtripReport r = roundtrip<Codec>(_in,
                                                _opt);

    // there: the cycle completes and gives the input back
    if (r.available)
    {
        return ( (r.compress_status   == status_ok) &&
                 (r.decompress_status == status_ok) &&
                 (r.restored_equals_input) );
    }

    // not there: it must say so, not half succeed
    return (r.compress_status == status_unavailable);
}

/**
 * @brief Says whether `_compressed` decodes under `Codec` to `_expected`: the
 *        check for a suite verifying that another module wrote a stream that
 *        unpacks to a known payload.
 *
 * @warning Allocates.
 *
 * @tparam Codec  the codec's tag.
 * @param[in] _compressed  the stream.
 * @param[in] _expected    what it should decode to.
 * @return `true` when it decodes (status_ok) to that.
 */
template<typename Codec>
inline
bool
decompresses_to(
    const byte_blob& _compressed,
    const byte_blob& _expected
)
{
    byte_blob    out{};
    const status s = try_decompress<Codec>(_compressed,
                                           out);

    return ( (s == status_ok) &&
             (out == _expected) );
}

/**
 * @brief Says whether `_compressed` decodes cleanly under `Codec`, whatever it
 *        decodes to: "is this a well-formed stream?" for a writer whose
 *        payload the caller has not got.
 *
 * @warning Allocates.
 *
 * @tparam Codec  the codec's tag.
 * @param[in] _compressed  the stream.
 * @return `true` when it decodes (status_ok).
 */
template<typename Codec>
inline
bool
is_valid_stream(
    const byte_blob& _compressed
)
{
    byte_blob out{};

    return (try_decompress<Codec>(_compressed,
                                  out) == status_ok);
}


//==============================================================================
// 4.  AVAILABILITY
//==============================================================================

/**
 * @brief Says whether the build has `Codec`: a thin re-export of the facade's
 *        query, so a suite can hold a real codec's assertion to it without
 *        naming the internal dispatch.
 *
 * @tparam Codec  the codec's tag.
 * @return `true` when it is there.
 */
template<typename Codec>
inline
bool
is_available()
{
    return codec_is_available<Codec>();
}


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_TEST_COMPRESS_HPP
