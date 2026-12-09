/*******************************************************************************
* djinterp [c][test.compress]                                    test_compress.h
*
* Checks of compressed output, for any C suite.
*   The C face of DTest's compression helpers: not the unit tests of any one
* codec, but the surface a suite reaches for when it verifies compressed
* output, whether the output came from the compress kernel itself or from a
* module that leans on it (the archive kernel, the PDF writer, a document
* bundler and the like).
*
*   It offers what the C++ face, test_compress.hpp, offers, over the kernel's
* calls rather than the C++ facade's:
*
*     payloads      fixed inputs (a run, the byte cycle, prose, entropy from
*                   a fixed seed, bytes holding NULs) written into the
*                   caller's memory, and the standard corpus, the battery of
*                   ten every suite runs;
*     signatures    d_test_compress_has_expected_signature, the framing a
*                   codec must write (store, raw deflate and brotli have no
*                   fixed magic, and always pass);
*     verification  d_test_compress_roundtrip (a whole compress and
*                   decompress cycle as a record to inspect), its two
*                   verdicts, and d_test_compress_decompresses_to and
*                   d_test_compress_is_valid_stream, for another module's
*                   bytes;
*     availability  d_test_compress_is_available.
*
*   Nothing here allocates but the round trip's compressed bytes: the checks
* decode into a sink that compares or counts, so a stream of any size is
* checked in the memory of its compressed form alone. The C++ face takes its
* fills, its corpus, its signatures, its verdicts and those two checks from
* here.
*
*   Every function is D_INLINE: the helpers are header-only, as the C++
* face's are, so a suite links the compress kernel it is testing and nothing
* of DTest's. The kernel's option comparisons (d_compress_options_equal and
* the rest) need no wrapper in C; the C++ face re-exports its facade's under
* djinterp::test.
*
* HOW TO USE
* ----------
*     unsigned char                     text[4096];
*     struct dj_test_compress_roundtrip r;
*
*     d_test_compress_fill_text(text, sizeof(text));
*     r = d_test_compress_roundtrip(D_CODEC_ID_GZIP, text, sizeof(text),
*                                   NULL, NULL);
*     d_test_compress_roundtrip_passed(&r);      // there, and the bytes back
*
*   Or, whatever the build compiled:
*
*     d_test_compress_facade_roundtrip_ok(D_CODEC_ID_XZ, text, sizeof(text),
*                                         NULL);
*
* OPTIONS
* -------
*   A round trip takes a struct dj_compress_options; NULL is the kernel's
* defaults.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/c/compress/test_compress.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PAYLOADS
    --------
    1.  The fills
    2.  The standard corpus
2.  SIGNATURES
    ----------
3.  VERIFICATION
    ------------
    1.  dj_test_compress_roundtrip
    2.  The sinks
    3.  The round trip
    4.  The verdicts
    5.  Another module's bytes
4.  AVAILABILITY
    ------------
*/

#ifndef DJINTERP_C_TEST_COMPRESS_H
#define DJINTERP_C_TEST_COMPRESS_H 1

// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // realloc, free
#include <string.h>  // memset, memcmp, memcpy
// djinterp
#include "../../../../c/djinterp.h"                       // framework root
#include "../../../../c/util/compress/compress_common.h"  // dj_codec_id
#include "../../../../c/util/sink_common.h"               // dj_pack_sink
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, SIZE_MAX


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PAYLOADS
//==============================================================================
//   fixed input builders, each writing `_n` bytes into the caller's memory.
// It matters that they are fixed: a codec test that fails should fail the
// same way on every run and every machine, so none touches a real source of
// randomness; the "incompressible" stream is a fixed linear congruential
// sequence, made again from its seed. Each accepts `_n` of 0 with any `_out`.


// 1.1    The fills
//------------------------------------------------------------------------------

/**
 * @brief Writes `_n` copies of the byte `_c`: the most compressible input
 *        there is (one run), for a codec's run-length paths.
 *
 * @param[out] _out  where; `_n` bytes.
 * @param[in]  _n    how many.
 * @param[in]  _c    the byte.
 */
D_INLINE
void
d_test_compress_fill_repeated(
    void*         _out,
    size_t        _n,
    unsigned char _c
)
{
    // nothing to write
    if ( (_out == NULL) ||
         (_n == 0u) )
    {
        return;
    }

    memset(_out,
           _c,
           _n);

    return;
}

/**
 * @brief Writes `_n` bytes cycling 0x00, 0x01, ..., 0xFF, 0x00, ...: the
 *        whole byte range, NUL among them, with mild, regular redundancy.
 *
 * @param[out] _out  where; `_n` bytes.
 * @param[in]  _n    how many.
 */
D_INLINE
void
d_test_compress_fill_pattern(
    void*  _out,
    size_t _n
)
{
    unsigned char* out = (unsigned char*)_out;
    size_t         i   = 0;

    // nothing to write
    if (out == NULL)
    {
        return;
    }

    // each byte, its place's low byte
    for (i = 0; i < _n; ++i)
    {
        out[i] = (unsigned char)(i & 0xFFu);
    }

    return;
}

/**
 * @brief Writes `_n` bytes of repeating ASCII prose: text with the partial
 *        redundancy real documents have, the natural case for the codecs
 *        the archive and document layers drive.
 *
 * @param[out] _out  where; `_n` bytes.
 * @param[in]  _n    how many.
 */
D_INLINE
void
d_test_compress_fill_text(
    void*  _out,
    size_t _n
)
{
    static const char seed[]      =
        "the quick brown fox jumps over the lazy dog. ";
    const size_t      seed_length = (sizeof(seed) - 1u);
    unsigned char*    out         = (unsigned char*)_out;
    size_t            done        = 0;

    // nothing to write
    if (out == NULL)
    {
        return;
    }

    // the phrase tiled, the last cut to the length asked
    while (done < _n)
    {
        const size_t remaining = (_n - done);
        const size_t take      = (remaining < seed_length) ? remaining
                                                           : seed_length;

        memcpy(out + done,
               seed,
               take);
        done += take;
    }

    return;
}

// D_TEST_COMPRESS_SEED
//   constant: the default seed of d_test_compress_fill_incompressible, and
// the one the standard corpus uses.
#define D_TEST_COMPRESS_SEED  0x1234ABCDu

/**
 * @brief Writes `_n` pseudo-random bytes from a fixed LCG seeded by `_seed`:
 *        high entropy that a compressor cannot shrink, for the bound that
 *        output may be larger than its input, yet made again exactly from
 *        the seed.
 *
 * @param[out] _out   where; `_n` bytes.
 * @param[in]  _n     how many.
 * @param[in]  _seed  the seed; 0 is taken as the default,
 *                    D_TEST_COMPRESS_SEED.
 */
D_INLINE
void
d_test_compress_fill_incompressible(
    void*    _out,
    size_t   _n,
    uint32_t _seed
)
{
    unsigned char* out   = (unsigned char*)_out;
    uint32_t       state = 0u;
    size_t         i     = 0;

    // nothing to write
    if (out == NULL)
    {
        return;
    }

    // a state that is not 0 keeps the generator from sticking at 0
    state = (_seed != 0u) ? _seed
                          : (uint32_t)D_TEST_COMPRESS_SEED;

    // each byte, the state's high byte
    for (i = 0; i < _n; ++i)
    {
        // the LCG of Numerical Recipes; the high byte is the least correlated
        state  = (uint32_t)((state * 1664525u) + 1013904223u);
        out[i] = (unsigned char)((state >> 24) & 0xFFu);
    }

    return;
}

/**
 * @brief Writes `_n` bytes with NULs throughout, so a round trip proves the
 *        codec's path carries a length and never takes the buffer as a C
 *        string.
 *
 * @param[out] _out  where; `_n` bytes: every third a NUL, the rest walking
 *                   the alphabet.
 * @param[in]  _n    how many.
 */
D_INLINE
void
d_test_compress_fill_with_nuls(
    void*  _out,
    size_t _n
)
{
    unsigned char* out = (unsigned char*)_out;
    size_t         i   = 0;

    // nothing to write
    if (out == NULL)
    {
        return;
    }

    // every third byte a NUL; the rest walk the printable alphabet
    for (i = 0; i < _n; ++i)
    {
        out[i] = ((i % 3u) == 0u) ? (unsigned char)0x00u
                                  : (unsigned char)('A' + (i % 26u));
    }

    return;
}

// 1.2    The standard corpus
//------------------------------------------------------------------------------
//   ten inputs for a codec's round-trip sweep: empty, one byte, short
// text, a long single run, the byte cycle, medium prose, medium entropy, a
// buffer holding NULs, and two large payloads (prose and entropy) past the
// 64 KiB chunk the streaming decoders read, so the path of several chunks is
// covered. A suite asks each one's size, fills its own buffer, and runs it.

// D_TEST_COMPRESS_CORPUS_COUNT
//   constant: how many inputs the standard corpus holds.
#define D_TEST_COMPRESS_CORPUS_COUNT  10u

/**
 * @brief Gives the size of the standard corpus's input `_index`.
 *
 * @param[in] _index  which, from 0 below D_TEST_COMPRESS_CORPUS_COUNT.
 * @return its size in bytes; 0 for an index past the end (and for the first,
 *         the empty input).
 */
D_INLINE
size_t
d_test_compress_corpus_size(
    size_t _index
)
{
    static const size_t sizes[D_TEST_COMPRESS_CORPUS_COUNT] =
    {
        0u,         // empty
        1u,         // one byte
        12u,        // short text
        4096u,      // a long run
        1024u,      // the byte cycle
        8192u,      // medium prose
        8192u,      // medium entropy
        1500u,      // NULs
        200000u,    // large prose (past 64 KiB)
        160000u     // large entropy (past 64 KiB)
    };

    return (_index < D_TEST_COMPRESS_CORPUS_COUNT) ? sizes[_index]
                                                    : 0u;
}

/**
 * @brief Writes the standard corpus's input `_index` into `_out`.
 *
 * @param[in]  _index  which, from 0 below D_TEST_COMPRESS_CORPUS_COUNT.
 * @param[out] _out    where; d_test_compress_corpus_size(_index) bytes.
 * @return `true` when `_index` names an input; `false` past the end.
 */
D_INLINE
bool
d_test_compress_corpus_fill(
    size_t _index,
    void*  _out
)
{
    const size_t n = d_test_compress_corpus_size(_index);

    // each input, by its place
    switch (_index)
    {
        case 0u:
            break;

        case 1u:
            d_test_compress_fill_repeated(_out,
                                          n,
                                          (unsigned char)'A');
            break;

        case 2u:
            if (_out != NULL)
            {
                memcpy(_out,
                       "hello, world",
                       n);
            }

            break;

        case 3u:
            d_test_compress_fill_repeated(_out,
                                          n,
                                          (unsigned char)'Z');
            break;

        case 4u:
            d_test_compress_fill_pattern(_out,
                                         n);
            break;

        case 5u:
        case 8u:
            d_test_compress_fill_text(_out,
                                      n);
            break;

        case 6u:
        case 9u:
            d_test_compress_fill_incompressible(_out,
                                                n,
                                                D_TEST_COMPRESS_SEED);
            break;

        case 7u:
            d_test_compress_fill_with_nuls(_out,
                                           n);
            break;

        default:
            return false;
    }

    return true;
}


//==============================================================================
// 2.  SIGNATURES
//==============================================================================

/**
 * @brief Says whether `_data` starts with the framing `_codec` must write.
 *
 * @param[in] _codec  the codec.
 * @param[in] _data   the bytes.
 * @param[in] _size   how many.
 * @return `true` when it does; always `true` for the codecs with no fixed
 *         prefix (store, raw deflate, brotli), and `false` for a codec the
 *         kernel does not know.
 */
D_INLINE
bool
d_test_compress_has_expected_signature(
    enum dj_codec_id _codec,
    const void*      _data,
    size_t           _size
)
{
    // the codecs that write no fixed magic
    if ( (_codec == D_CODEC_ID_STORE)   ||
         (_codec == D_CODEC_ID_DEFLATE) ||
         (_codec == D_CODEC_ID_BROTLI) )
    {
        return true;
    }

    return (d_codec_signature_matches(_codec,
                                      _data,
                                      _size) != 0);
}


//==============================================================================
// 3.  VERIFICATION
//==============================================================================


// 3.1    dj_test_compress_roundtrip
//------------------------------------------------------------------------------
// dj_test_compress_roundtrip
//   struct: the record of one compress and decompress cycle, so a caller sees
// what happened, not one bool. `available` says whether the build compiled
// the codec; `restored_equals_input` is true only when the decompression
// succeeded and gave the original bytes back. The C++ face's
// DRoundtripReport begins with one, and adds the bytes.
struct dj_test_compress_roundtrip
{
    bool                available;              // whether the build has it
    enum dj_pack_status compress_status;        // what compressing said
    enum dj_pack_status decompress_status;      // what decompressing said
    bool                restored_equals_input;  // whether they are the input
    size_t              input_size;             // the input's size
    size_t              compressed_size;        // the compressed size
};

// D_TEST_COMPRESS_ROUNDTRIP_INIT
//   constant: an initializer for a record of no cycle: not available, both
// statuses D_PACK_STATUS_OK, nothing restored, both sizes 0.
#define D_TEST_COMPRESS_ROUNDTRIP_INIT                                         \
    { false, D_PACK_STATUS_OK, D_PACK_STATUS_OK, false, 0u, 0u }

// 3.2    The sinks
//------------------------------------------------------------------------------
//   the two the checks write through. Neither ever refuses a byte, so the
// kernel's status says how the stream decoded, never how the check fared.

// dj_test_compress_grow
//   struct: the context of a sink that keeps what it is given, in memory it
// grows with realloc. `failed` records a growth that failed; what was kept
// stays valid, and the caller frees `data`.
struct dj_test_compress_grow
{
    unsigned char* data;      // the bytes kept
    size_t         size;      // how many
    size_t         capacity;  // how many fit
    bool           failed;    // whether a growth failed
};

// dj_test_compress_compare
//   struct: the context of a sink that holds what it is given against
// `expected`, keeping no byte. `seen` counts the bytes given; `differs` is
// set once one differs or runs past the end.
struct dj_test_compress_compare
{
    const unsigned char* expected;       // the bytes to match
    size_t               expected_size;  // how many
    size_t               seen;           // how many were given
    bool                 differs;        // whether one did not match
};

/**
 * @brief Keeps `_size` bytes of `_data` in a struct dj_test_compress_grow.
 *
 * @param[in,out] _context  the struct dj_test_compress_grow.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return `_size` always; a growth that fails sets `failed` instead.
 */
D_INLINE
size_t
d_test_compress_grow_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_test_compress_grow* g    =
        (struct dj_test_compress_grow*)_context;
    size_t                        want = 0;

    // nothing to keep, or a growth already failed
    if ( (g == NULL)     ||
         (g->failed)     ||
         (_size == 0u) )
    {
        return _size;
    }

    // too many to count
    if (_size > (SIZE_MAX - g->size))
    {
        g->failed = true;

        return _size;
    }

    want = (g->size + _size);

    // grown to twice what it holds, or to the need, whichever is more
    if (want > g->capacity)
    {
        size_t         cap  = (g->capacity > (SIZE_MAX / 2u))
                                  ? SIZE_MAX
                                  : (g->capacity * 2u);
        unsigned char* more = NULL;

        // twice was not enough
        if (cap < want)
        {
            cap = want;
        }

        more = (unsigned char*)realloc(g->data,
                                       cap);

        // the memory was not there
        if (more == NULL)
        {
            g->failed = true;

            return _size;
        }

        g->data     = more;
        g->capacity = cap;
    }

    memcpy(g->data + g->size,
           _data,
           _size);
    g->size = want;

    return _size;
}

/**
 * @brief Holds `_size` bytes of `_data` against a struct
 *        dj_test_compress_compare's expected bytes.
 *
 * @param[in,out] _context  the struct dj_test_compress_compare.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return `_size` always.
 */
D_INLINE
size_t
d_test_compress_compare_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_test_compress_compare* c =
        (struct dj_test_compress_compare*)_context;

    // nothing to hold
    if ( (c == NULL) ||
         (_size == 0u) )
    {
        return _size;
    }

    // past the end, or other bytes
    if ( (!c->differs) &&
         ( (c->seen > c->expected_size)          ||
           (_size > (c->expected_size - c->seen)) ||
           (memcmp(c->expected + c->seen,
                   _data,
                   _size) != 0) ) )
    {
        c->differs = true;
    }

    c->seen = ( (SIZE_MAX - c->seen) < _size ) ? SIZE_MAX
                                               : (c->seen + _size);

    return _size;
}

// 3.3    The round trip
//------------------------------------------------------------------------------

/**
 * @brief Runs `_in` through the compress kernel under `_codec`, then
 *        decompresses what came out and holds it against `_in`.
 *
 * @warning Allocates the compressed bytes.
 *
 * @param[in]  _codec           the codec.
 * @param[in]  _in              the input; `NULL` only when `_in_size` is 0.
 * @param[in]  _in_size         its size.
 * @param[in]  _options         the compression's options; `NULL` for the
 *                              kernel's defaults.
 * @param[out] _out_compressed  `NULL` to drop the compressed bytes; else it
 *                              receives them (`NULL` when none were kept),
 *                              and the caller frees them with free().
 * @return the cycle's record.
 *
 * Decompression runs whatever compressing said, as the C++ face's does: when
 * the codec is not there, both statuses are D_PACK_STATUS_UNAVAILABLE and
 * `restored_equals_input` is false; `available` tells that apart from a true
 * failure. Memory that could not be had is D_PACK_STATUS_NO_MEMORY.
 */
D_INLINE
struct dj_test_compress_roundtrip
d_test_compress_roundtrip(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options,
    void**                            _out_compressed
)
{
    struct dj_test_compress_roundtrip r     = D_TEST_COMPRESS_ROUNDTRIP_INIT;
    struct dj_test_compress_grow      kept  = { NULL, 0u, 0u, false };
    struct dj_test_compress_compare   check = { NULL, 0u, 0u, false };
    struct dj_pack_sink               sink  = { NULL, NULL };

    r.available  = (d_codec_is_available(_codec) != 0);
    r.input_size = _in_size;

    // compress, keeping the bytes
    sink.write   = d_test_compress_grow_write;
    sink.context = &kept;

    r.compress_status = d_compress_to_sink(_codec,
                                           _in,
                                           _in_size,
                                           _options,
                                           sink,
                                           NULL);

    // a growth that failed is the memory's, not the codec's
    if ( (kept.failed) &&
         (r.compress_status == D_PACK_STATUS_OK) )
    {
        r.compress_status = D_PACK_STATUS_NO_MEMORY;
    }

    r.compressed_size = kept.size;

    // decompress, holding each byte against the input
    check.expected      = (const unsigned char*)_in;
    check.expected_size = _in_size;
    sink.write          = d_test_compress_compare_write;
    sink.context        = &check;

    r.decompress_status = d_decompress_to_sink(_codec,
                                               kept.data,
                                               kept.size,
                                               sink,
                                               NULL);

    r.restored_equals_input = ( (r.decompress_status == D_PACK_STATUS_OK) &&
                                (!check.differs)                          &&
                                (check.seen == _in_size) );

    // the compressed bytes, handed over or dropped
    if (_out_compressed != NULL)
    {
        *_out_compressed = kept.data;
    }
    else
    {
        free(kept.data);
    }

    return r;
}

// 3.4    The verdicts
//------------------------------------------------------------------------------

/**
 * @brief The strict verdict: the codec is there, the cycle succeeded, and
 *        the output is the input.
 *
 * @param[in] _report  the record; `NULL` fails.
 * @return `true` when all three hold.
 */
D_INLINE
bool
d_test_compress_roundtrip_passed(
    const struct dj_test_compress_roundtrip* _report
)
{
    return ( (_report != NULL)                                    &&
             (_report->available)                                 &&
             (_report->compress_status   == D_PACK_STATUS_OK)     &&
             (_report->decompress_status == D_PACK_STATUS_OK)     &&
             (_report->restored_equals_input) );
}

/**
 * @brief The verdict whatever the build: a correct kernel round-trips the
 *        input when the codec is there, and when it is not, compressing says
 *        D_PACK_STATUS_UNAVAILABLE.
 *
 * @param[in] _report  the record; `NULL` fails.
 * @return `true` in either correct case, so a suite can assert it for every
 *         codec whatever the build compiled.
 */
D_INLINE
bool
d_test_compress_roundtrip_facade_ok(
    const struct dj_test_compress_roundtrip* _report
)
{
    // no record
    if (_report == NULL)
    {
        return false;
    }

    // there: the cycle completes and gives the input back
    if (_report->available)
    {
        return ( (_report->compress_status   == D_PACK_STATUS_OK) &&
                 (_report->decompress_status == D_PACK_STATUS_OK) &&
                 (_report->restored_equals_input) );
    }

    // not there: it must say so, not half succeed
    return (_report->compress_status == D_PACK_STATUS_UNAVAILABLE);
}

/**
 * @brief The strict check: d_test_compress_roundtrip, then
 *        d_test_compress_roundtrip_passed.
 *
 * @warning Allocates, for the cycle's length.
 *
 * @param[in] _codec    the codec.
 * @param[in] _in       the input.
 * @param[in] _in_size  its size.
 * @param[in] _options  the compression's options; `NULL` for the defaults.
 * @return `true` when the codec is there and the bytes came back.
 */
D_INLINE
bool
d_test_compress_roundtrips(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options
)
{
    const struct dj_test_compress_roundtrip r =
        d_test_compress_roundtrip(_codec,
                                  _in,
                                  _in_size,
                                  _options,
                                  NULL);

    return d_test_compress_roundtrip_passed(&r);
}

/**
 * @brief The check whatever the build: d_test_compress_roundtrip, then
 *        d_test_compress_roundtrip_facade_ok.
 *
 * @warning Allocates, for the cycle's length.
 *
 * @param[in] _codec    the codec.
 * @param[in] _in       the input.
 * @param[in] _in_size  its size.
 * @param[in] _options  the compression's options; `NULL` for the defaults.
 * @return `true` in either correct case.
 */
D_INLINE
bool
d_test_compress_facade_roundtrip_ok(
    enum dj_codec_id                  _codec,
    const void*                       _in,
    size_t                            _in_size,
    const struct dj_compress_options* _options
)
{
    const struct dj_test_compress_roundtrip r =
        d_test_compress_roundtrip(_codec,
                                  _in,
                                  _in_size,
                                  _options,
                                  NULL);

    return d_test_compress_roundtrip_facade_ok(&r);
}

// 3.5    Another module's bytes
//------------------------------------------------------------------------------

/**
 * @brief Says whether `_compressed` decodes under `_codec` to `_expected`:
 *        the check for a suite verifying that another module wrote a stream
 *        that unpacks to a known payload.
 *
 * @param[in] _codec          the codec.
 * @param[in] _compressed     the stream.
 * @param[in] _size           its size.
 * @param[in] _expected       what it should decode to.
 * @param[in] _expected_size  its size.
 * @return `true` when it decodes (D_PACK_STATUS_OK) to exactly that.
 *
 * Nothing is allocated: each decoded byte is held against `_expected` as it
 * comes.
 */
D_INLINE
bool
d_test_compress_decompresses_to(
    enum dj_codec_id _codec,
    const void*      _compressed,
    size_t           _size,
    const void*      _expected,
    size_t           _expected_size
)
{
    struct dj_test_compress_compare check = { NULL, 0u, 0u, false };
    struct dj_pack_sink             sink  = { NULL, NULL };
    enum dj_pack_status             s     = D_PACK_STATUS_OK;

    check.expected      = (const unsigned char*)_expected;
    check.expected_size = _expected_size;
    sink.write          = d_test_compress_compare_write;
    sink.context        = &check;

    s = d_decompress_to_sink(_codec,
                             _compressed,
                             _size,
                             sink,
                             NULL);

    return ( (s == D_PACK_STATUS_OK) &&
             (!check.differs)        &&
             (check.seen == _expected_size) );
}

/**
 * @brief Says whether `_compressed` decodes cleanly under `_codec`, whatever
 *        it decodes to: "is this a well-formed stream?" for a writer whose
 *        payload the caller has not got.
 *
 * @param[in] _codec       the codec.
 * @param[in] _compressed  the stream.
 * @param[in] _size        its size.
 * @return `true` when it decodes (D_PACK_STATUS_OK).
 *
 * Nothing is allocated: the decoded bytes are counted, not kept.
 */
D_INLINE
bool
d_test_compress_is_valid_stream(
    enum dj_codec_id _codec,
    const void*      _compressed,
    size_t           _size
)
{
    struct dj_pack_counting_sink counter = { 0u };

    d_pack_counting_sink_init(&counter);

    return (d_decompress_to_sink(_codec,
                                 _compressed,
                                 _size,
                                 d_pack_sink_from_counter(&counter),
                                 NULL) == D_PACK_STATUS_OK);
}


//==============================================================================
// 4.  AVAILABILITY
//==============================================================================

/**
 * @brief Says whether the build has `_codec`: the kernel's query, as a bool,
 *        so a suite can hold a real codec's assertion to it.
 *
 * @param[in] _codec  the codec.
 * @return `true` when it is there.
 */
D_INLINE
bool
d_test_compress_is_available(
    enum dj_codec_id _codec
)
{
    return (d_codec_is_available(_codec) != 0);
}


D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_COMPRESS_H
