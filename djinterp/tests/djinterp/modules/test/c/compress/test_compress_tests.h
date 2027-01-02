/*******************************************************************************
* djinterp [test.compress]                                 test_compress_tests.h
*
* The suite of DTest's C compression helpers, test_compress.h: the fills and
* the corpus, the framing by codec, the round trip and its verdicts, the two
* checks of another module's bytes, and availability.
*   The fills are held to fixed bytes, so the C face and the C++ face, which
* writes its payloads through them, give the same inputs on every machine.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/compress/test_compress_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Payloads
    2.  Verification
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_COMPRESS_TESTS_H
#define DJINTERP_TESTS_C_TEST_COMPRESS_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../../inc/djinterp/modules/test/c/compress/test_compress.h"  // the helpers


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Payloads
//------------------------------------------------------------------------------
bool
d_tests_test_compress_fills(void);

bool
d_tests_test_compress_incompressible(void);

bool
d_tests_test_compress_corpus(void);

// 1.2    Verification
//------------------------------------------------------------------------------
bool
d_tests_test_compress_signatures(void);

bool
d_tests_test_compress_roundtrip_store(void);

bool
d_tests_test_compress_roundtrip_every_codec(void);

bool
d_tests_test_compress_verdicts(void);

bool
d_tests_test_compress_decompresses_to(void);

bool
d_tests_test_compress_is_valid_stream(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_compress_payload_rows
//   constant: the payloads block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_compress_payload_rows[] =
{
    { "d_tests_test_compress_fills",
      "the run, the byte cycle, the prose and the NULs, byte for byte",
      d_tests_test_compress_fills, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_compress_incompressible",
      "the LCG's bytes from a seed; 0 is the default seed",
      d_tests_test_compress_incompressible,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_compress_corpus",
      "ten inputs, the C++ corpus's sizes; past the end refused",
      d_tests_test_compress_corpus, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_compress_verify_rows
//   constant: the verification block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_compress_verify_rows[] =
{
    { "d_tests_test_compress_signatures",
      "store, deflate and brotli pass anything; gzip and zlib need magic",
      d_tests_test_compress_signatures, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_compress_roundtrip_store",
      "store round-trips the corpus, and hands the bytes over on asking",
      d_tests_test_compress_roundtrip_store,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_compress_roundtrip_every_codec",
      "every codec round-trips, or says it is not there",
      d_tests_test_compress_roundtrip_every_codec,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_compress_verdicts",
      "passed and facade_ok judge a record as the C++ face does",
      d_tests_test_compress_verdicts, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_compress_decompresses_to",
      "the payload matched byte for byte; short, long and other bytes fail",
      d_tests_test_compress_decompresses_to,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_compress_is_valid_stream",
      "a stream the kernel wrote decodes; a cut one does not",
      d_tests_test_compress_is_valid_stream,
      0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_compress_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_test_compress_blocks[] =
{
    { "payloads",
      "the fills and the standard corpus",
      dj_internal_tests_test_compress_payload_rows,
      sizeof(dj_internal_tests_test_compress_payload_rows) /
          sizeof(dj_internal_tests_test_compress_payload_rows[0]) },
    { "verify",
      "signatures, the round trip, its verdicts and another module's bytes",
      dj_internal_tests_test_compress_verify_rows,
      sizeof(dj_internal_tests_test_compress_verify_rows) /
          sizeof(dj_internal_tests_test_compress_verify_rows[0]) }
};

// dj_internal_tests_test_compress_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_compress_module =
{
    "test_compress",
    "modules/test/c/compress: DTest's C compression helpers",
    dj_internal_tests_test_compress_blocks,
    sizeof(dj_internal_tests_test_compress_blocks) /
        sizeof(dj_internal_tests_test_compress_blocks[0])
};

// d_tests_test_compress_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_compress_spec(void)
{
    return &dj_internal_tests_test_compress_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_COMPRESS_TESTS_H
