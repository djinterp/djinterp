/*******************************************************************************
* djinterp [test.compress]                        test_compress_tests_payloads.c
*
* The payloads block: the fills, the incompressible stream and the standard
* corpus, each held to the bytes the C++ face's payloads have always had.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/compress/test_compress_tests_payloads.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_compress_tests.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcmp


/*
d_tests_test_compress_fills
  The run, the byte cycle, the prose and the NULs, byte for byte; a NULL
buffer with no bytes is accepted by each.
*/
bool
d_tests_test_compress_fills(void)
{
    unsigned char buf[300];
    size_t        i = 0;

    // the run
    d_test_compress_fill_repeated(buf,
                                  5u,
                                  (unsigned char)'x');
    D_TEST_REQUIRE(memcmp(buf,
                          "xxxxx",
                          5u) == 0);

    // the byte cycle, past one wrap
    d_test_compress_fill_pattern(buf,
                                 sizeof(buf));

    for (i = 0; i < sizeof(buf); ++i)
    {
        D_TEST_REQUIRE(buf[i] == (unsigned char)(i & 0xFFu));
    }

    // the prose, cut in its second tile
    d_test_compress_fill_text(buf,
                              50u);
    D_TEST_REQUIRE(memcmp(buf,
                          "the quick brown fox jumps over the lazy dog. "
                          "the q",
                          50u) == 0);

    // the NULs: every third, the alphabet between
    d_test_compress_fill_with_nuls(buf,
                                   6u);
    D_TEST_REQUIRE(memcmp(buf,
                          "\0BC\0EF",
                          6u) == 0);

    // no buffer, no bytes
    d_test_compress_fill_repeated(NULL,
                                  0u,
                                  (unsigned char)'x');
    d_test_compress_fill_pattern(NULL,
                                 0u);
    d_test_compress_fill_text(NULL,
                              0u);
    d_test_compress_fill_incompressible(NULL,
                                        0u,
                                        1u);
    d_test_compress_fill_with_nuls(NULL,
                                   0u);

    return true;
}

/*
d_tests_test_compress_incompressible
  The LCG's high bytes from the seed given, worked out here again; a seed of
0 is the default seed.
*/
bool
d_tests_test_compress_incompressible(void)
{
    unsigned char got[16];
    unsigned char dflt[16];
    uint32_t      state = 7u;
    size_t        i     = 0;

    d_test_compress_fill_incompressible(got,
                                        sizeof(got),
                                        7u);

    // the generator, again
    for (i = 0; i < sizeof(got); ++i)
    {
        state = (uint32_t)((state * 1664525u) + 1013904223u);
        D_TEST_REQUIRE(got[i] == (unsigned char)((state >> 24) & 0xFFu));
    }

    // 0 takes the default seed
    d_test_compress_fill_incompressible(got,
                                        sizeof(got),
                                        0u);
    d_test_compress_fill_incompressible(dflt,
                                        sizeof(dflt),
                                        D_TEST_COMPRESS_SEED);
    D_TEST_REQUIRE(memcmp(got,
                          dflt,
                          sizeof(got)) == 0);

    return true;
}

/*
d_tests_test_compress_corpus
  Ten inputs of the C++ corpus's sizes, each filled; the short text is
"hello, world"; past the end, no size and no fill.
*/
bool
d_tests_test_compress_corpus(void)
{
    static const size_t sizes[10] =
        { 0u, 1u, 12u, 4096u, 1024u, 8192u, 8192u, 1500u, 200000u, 160000u };
    unsigned char*      buf = NULL;
    size_t              i   = 0;

    D_TEST_REQUIRE(D_TEST_COMPRESS_CORPUS_COUNT == 10u);

    buf = (unsigned char*)malloc(200000u);
    D_TEST_REQUIRE(buf != NULL);

    // each input, its size and a fill
    for (i = 0; i < D_TEST_COMPRESS_CORPUS_COUNT; ++i)
    {
        D_TEST_REQUIRE(d_test_compress_corpus_size(i) == sizes[i]);
        D_TEST_REQUIRE(d_test_compress_corpus_fill(i,
                                                   buf));
    }

    // the short text
    D_TEST_REQUIRE(d_test_compress_corpus_fill(2u,
                                               buf));
    D_TEST_REQUIRE(memcmp(buf,
                          "hello, world",
                          12u) == 0);

    free(buf);

    // past the end
    D_TEST_REQUIRE(d_test_compress_corpus_size(10u) == 0u);
    D_TEST_REQUIRE(!d_test_compress_corpus_fill(10u,
                                                NULL));

    return true;
}
