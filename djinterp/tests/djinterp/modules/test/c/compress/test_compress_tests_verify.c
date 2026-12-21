/*******************************************************************************
* djinterp [test.compress]                          test_compress_tests_verify.c
*
* The verification block: the framing by codec, the round trip on store and
* on every codec, the two verdicts, and the checks of another module's
* bytes. A codec the build lacks is held to saying so.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/compress/test_compress_tests_verify.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_compress_tests.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcmp, memcpy


/*
d_tests_test_compress_signatures
  Store, raw deflate and brotli write no magic and pass any bytes; gzip and
zlib pass their own framing and not plain text.
*/
bool
d_tests_test_compress_signatures(void)
{
    static const unsigned char gzip[10] =
        { 0x1Fu, 0x8Bu, 0x08u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
          0x03u };
    static const unsigned char zlib[2] = { 0x78u, 0x9Cu };

    D_TEST_REQUIRE(d_test_compress_has_expected_signature(D_CODEC_ID_STORE,
                                                          "abc",
                                                          3u));
    D_TEST_REQUIRE(d_test_compress_has_expected_signature(D_CODEC_ID_DEFLATE,
                                                          "abc",
                                                          3u));
    D_TEST_REQUIRE(d_test_compress_has_expected_signature(D_CODEC_ID_BROTLI,
                                                          NULL,
                                                          0u));
    D_TEST_REQUIRE(d_test_compress_has_expected_signature(D_CODEC_ID_GZIP,
                                                          gzip,
                                                          sizeof(gzip)));
    D_TEST_REQUIRE(!d_test_compress_has_expected_signature(D_CODEC_ID_GZIP,
                                                           "abcdefghij",
                                                           10u));
    D_TEST_REQUIRE(d_test_compress_has_expected_signature(D_CODEC_ID_ZLIB,
                                                          zlib,
                                                          sizeof(zlib)));
    D_TEST_REQUIRE(!d_test_compress_has_expected_signature(D_CODEC_ID_ZLIB,
                                                           "ab",
                                                           2u));

    return true;
}

/*
d_tests_test_compress_roundtrip_store
  Store, which every build has, round-trips each input of the corpus; its
compressed bytes are the input, and are handed over when asked for.
*/
bool
d_tests_test_compress_roundtrip_store(void)
{
    unsigned char*                    buf  = NULL;
    struct dj_string                  kept = { 0u, NULL, 0u };
    struct dj_test_compress_roundtrip r;
    size_t                            i    = 0;

    buf = (unsigned char*)malloc(200000u);
    D_TEST_REQUIRE(buf != NULL);

    // each input of the corpus
    for (i = 0; i < D_TEST_COMPRESS_CORPUS_COUNT; ++i)
    {
        const size_t n = d_test_compress_corpus_size(i);

        d_test_compress_corpus_fill(i,
                                    buf);
        r = d_test_compress_roundtrip(D_CODEC_ID_STORE,
                                      buf,
                                      n,
                                      NULL,
                                      NULL);
        D_TEST_REQUIRE(d_test_compress_roundtrip_passed(&r));
        D_TEST_REQUIRE(r.input_size == n);
        D_TEST_REQUIRE(d_test_compress_roundtrips(D_CODEC_ID_STORE,
                                                  buf,
                                                  n,
                                                  NULL));
    }

    // the bytes, handed over
    d_test_compress_fill_text(buf,
                              1000u);
    r = d_test_compress_roundtrip(D_CODEC_ID_STORE,
                                  buf,
                                  1000u,
                                  NULL,
                                  &kept);
    D_TEST_REQUIRE(d_test_compress_roundtrip_passed(&r));
    D_TEST_REQUIRE(kept.text != NULL);
    D_TEST_REQUIRE(r.compressed_size >= 1000u);

    d_string_free_contents(&kept);
    free(buf);

    return true;
}

/*
d_tests_test_compress_roundtrip_every_codec
  Every codec the kernel names round-trips prose and entropy when the build
has it, with its framing at the front, and says D_PACK_STATUS_UNAVAILABLE
when it has not.
*/
bool
d_tests_test_compress_roundtrip_every_codec(void)
{
    unsigned char text[8192];
    unsigned char noise[8192];
    int           c = 0;

    d_test_compress_fill_text(text,
                              sizeof(text));
    d_test_compress_fill_incompressible(noise,
                                        sizeof(noise),
                                        D_TEST_COMPRESS_SEED);

    // each codec
    for (c = (int)D_CODEC_ID_STORE; c <= (int)D_CODEC_ID_BROTLI; ++c)
    {
        const enum dj_codec_id            codec = (enum dj_codec_id)c;
        struct dj_string                  kept  = { 0u, NULL, 0u };
        struct dj_test_compress_roundtrip r;

        r = d_test_compress_roundtrip(codec,
                                      text,
                                      sizeof(text),
                                      NULL,
                                      &kept);
        D_TEST_REQUIRE(d_test_compress_roundtrip_facade_ok(&r));
        D_TEST_REQUIRE(r.available == d_test_compress_is_available(codec));

        // there: the bytes back, and the framing written
        if (r.available)
        {
            D_TEST_REQUIRE(d_test_compress_roundtrip_passed(&r));
            D_TEST_REQUIRE(d_test_compress_has_expected_signature(
                               codec,
                               kept.text,
                               r.compressed_size));
            D_TEST_REQUIRE(d_test_compress_facade_roundtrip_ok(codec,
                                                               noise,
                                                               sizeof(noise),
                                                               NULL));
        }
        else
        {
            D_TEST_REQUIRE(r.compress_status == D_PACK_STATUS_UNAVAILABLE);
            D_TEST_REQUIRE(!d_test_compress_roundtrip_passed(&r));
        }

        d_string_free_contents(&kept);
    }

    return true;
}

/*
d_tests_test_compress_verdicts
  The two verdicts, on records made by hand: the strict one wants the codec
there, both statuses OK and the bytes back; the other also takes a codec
that is not there and says so.
*/
bool
d_tests_test_compress_verdicts(void)
{
    struct dj_test_compress_roundtrip r;

    memset(&r,
           0,
           sizeof(r));
    r.available             = true;
    r.compress_status       = D_PACK_STATUS_OK;
    r.decompress_status     = D_PACK_STATUS_OK;
    r.restored_equals_input = true;
    D_TEST_REQUIRE(d_test_compress_roundtrip_passed(&r));
    D_TEST_REQUIRE(d_test_compress_roundtrip_facade_ok(&r));

    // other bytes came back
    r.restored_equals_input = false;
    D_TEST_REQUIRE(!d_test_compress_roundtrip_passed(&r));
    D_TEST_REQUIRE(!d_test_compress_roundtrip_facade_ok(&r));

    // not there, and saying so
    r.available       = false;
    r.compress_status = D_PACK_STATUS_UNAVAILABLE;
    D_TEST_REQUIRE(!d_test_compress_roundtrip_passed(&r));
    D_TEST_REQUIRE(d_test_compress_roundtrip_facade_ok(&r));

    // not there, yet claiming success
    r.compress_status = D_PACK_STATUS_OK;
    D_TEST_REQUIRE(!d_test_compress_roundtrip_facade_ok(&r));

    // no record
    D_TEST_REQUIRE(!d_test_compress_roundtrip_passed(NULL));
    D_TEST_REQUIRE(!d_test_compress_roundtrip_facade_ok(NULL));

    return true;
}

/*
d_tests_test_compress_decompresses_to
  A stream the kernel wrote decodes to its payload; a payload one byte short,
one byte long, or one byte other does not match.
*/
bool
d_tests_test_compress_decompresses_to(void)
{
    unsigned char                     text[2000];
    unsigned char                     other[2001];
    struct dj_string                  kept  = { 0u, NULL, 0u };
    struct dj_test_compress_roundtrip r;
    enum dj_codec_id                  codec = D_CODEC_ID_STORE;

    // gzip where the build has it; store otherwise
    if (d_test_compress_is_available(D_CODEC_ID_GZIP))
    {
        codec = D_CODEC_ID_GZIP;
    }

    d_test_compress_fill_text(text,
                              sizeof(text));
    r = d_test_compress_roundtrip(codec,
                                  text,
                                  sizeof(text),
                                  NULL,
                                  &kept);
    D_TEST_REQUIRE(d_test_compress_roundtrip_passed(&r));
    D_TEST_REQUIRE(d_test_compress_decompresses_to(codec,
                                                   kept.text,
                                                   r.compressed_size,
                                                   text,
                                                   sizeof(text)));

    // short, long, other
    memcpy(other,
           text,
           sizeof(text));
    other[sizeof(text)] = (unsigned char)'!';
    D_TEST_REQUIRE(!d_test_compress_decompresses_to(codec,
                                                    kept.text,
                                                    r.compressed_size,
                                                    text,
                                                    sizeof(text) - 1u));
    D_TEST_REQUIRE(!d_test_compress_decompresses_to(codec,
                                                    kept.text,
                                                    r.compressed_size,
                                                    other,
                                                    sizeof(other)));
    other[1000] = (unsigned char)'#';
    D_TEST_REQUIRE(!d_test_compress_decompresses_to(codec,
                                                    kept.text,
                                                    r.compressed_size,
                                                    other,
                                                    sizeof(text)));

    d_string_free_contents(&kept);

    return true;
}

/*
d_tests_test_compress_is_valid_stream
  A gzip stream the kernel wrote is well formed, and half of it is not; on a
build without gzip, there is nothing to check.
*/
bool
d_tests_test_compress_is_valid_stream(void)
{
    unsigned char                     text[4000];
    struct dj_string                  kept = { 0u, NULL, 0u };
    struct dj_test_compress_roundtrip r;

    // no gzip in this build
    if (!d_test_compress_is_available(D_CODEC_ID_GZIP))
    {
        return true;
    }

    d_test_compress_fill_text(text,
                              sizeof(text));
    r = d_test_compress_roundtrip(D_CODEC_ID_GZIP,
                                  text,
                                  sizeof(text),
                                  NULL,
                                  &kept);
    D_TEST_REQUIRE(d_test_compress_roundtrip_passed(&r));
    D_TEST_REQUIRE(d_test_compress_is_valid_stream(D_CODEC_ID_GZIP,
                                                   kept.text,
                                                   r.compressed_size));
    D_TEST_REQUIRE(!d_test_compress_is_valid_stream(D_CODEC_ID_GZIP,
                                                    kept.text,
                                                    r.compressed_size / 2u));

    d_string_free_contents(&kept);

    return true;
}
