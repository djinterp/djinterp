/*******************************************************************************
* djinterp [text]                                                    utf_tests.h
*
* The suite for c/text/unicode/utf.h, in DTest's C spec form: Table 3-7's every
* boundary, the maximal subparts U+FFFD replaces, lone surrogates where WTF-8
* allows them, UTF-16 in units and in bytes of either order, wchar_t,
* byte-order marks, and every scalar value through both encodings and back.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/unicode/utf_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.23
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  UTF-8
    2.  UTF-16
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_TEXT_UNICODE_UTF_TESTS_H
#define DJINTERP_TESTS_C_TEXT_UNICODE_UTF_TESTS_H 1
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_*,
                                                             // d_utf16_*
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    UTF-8
//------------------------------------------------------------------------------
/**
 * @brief Tests decoding at each of Table 3-7's boundaries.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_decode_table(void);

/**
 * @brief Tests decoding surrogates.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_decode_surrogates(void);

/**
 * @brief Tests replacing what is not well-formed.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_decode_replace(void);

/**
 * @brief Tests encoding.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_encode(void);

/**
 * @brief Tests whole spans.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_spans(void);

/**
 * @brief Tests every scalar value.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_round_trip(void);

// 1.2    UTF-16
//------------------------------------------------------------------------------
/**
 * @brief Tests decoding UTF-16 units.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_utf16_units(void);

/**
 * @brief Tests writing UTF-16 as UTF-8.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_from_utf16(void);

/**
 * @brief Tests reading UTF-16 bytes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_from_utf16_bytes(void);

/**
 * @brief Tests writing UTF-8 as UTF-16 and wchar_t.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_to_utf16(void);

/**
 * @brief Tests byte-order marks.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_utf_bom(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_utf_utf8_rows
//   constant: the utf-8 block's rows.
static const struct dj_test_case_spec
dj_internal_tests_utf_utf8_rows[] =
{
    D_TEST_CASE(d_tests_utf_decode_table,
                "every row's first and last sequence, and the bytes just "
                "outside each"),
    D_TEST_CASE(d_tests_utf_decode_surrogates,
                "ED A0 80 to ED BF BF refused strictly, read as WTF-8 does "
                "where allowed"),
    D_TEST_CASE(d_tests_utf_decode_replace,
                "one U+FFFD for each maximal subpart, the Standard's own "
                "example"),
    D_TEST_CASE(d_tests_utf_encode,
                "each length's edges; a surrogate refused, allowed, or "
                "replaced; past U+10FFFF"),
    D_TEST_CASE(d_tests_utf_spans,
                "valid, the longest valid prefix, and counts, replaced or "
                "refused"),
    D_TEST_CASE(d_tests_utf_round_trip,
                "encoded in UTF-8 and in UTF-16, each decodes to itself")
};

// dj_internal_tests_utf_utf16_rows
//   constant: the utf-16 block's rows.
static const struct dj_test_case_spec
dj_internal_tests_utf_utf16_rows[] =
{
    D_TEST_CASE(d_tests_utf_utf16_units,
                "pairs, and a lone high or low surrogate refused, kept or "
                "replaced"),
    D_TEST_CASE(d_tests_utf_from_utf16,
                "through a buffer sink; a refusal, a replacement and WTF-8"),
    D_TEST_CASE(d_tests_utf_from_utf16_bytes,
                "either order; a pair split across reads; an odd byte at the "
                "end"),
    D_TEST_CASE(d_tests_utf_to_utf16,
                "measured, then written; cut at the room given; refused when "
                "ill-formed"),
    D_TEST_CASE(d_tests_utf_bom,
                "UTF-8's and UTF-16's two, and none for anything else")
};

// dj_internal_tests_utf_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_utf_blocks[] =
{
    { "utf8",
      "decoding, encoding and whole spans",
      dj_internal_tests_utf_utf8_rows,
      D_ARRAY_COUNT(dj_internal_tests_utf_utf8_rows) },
    { "utf16",
      "units, bytes, wide characters and marks",
      dj_internal_tests_utf_utf16_rows,
      D_ARRAY_COUNT(dj_internal_tests_utf_utf16_rows) }
};

// dj_internal_tests_utf_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_utf_module =
{
    "utf",
    "c/text/unicode/utf.h: UTF-8 and UTF-16",
    dj_internal_tests_utf_blocks,
    D_ARRAY_COUNT(dj_internal_tests_utf_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_utf_spec(void)
{
    return &dj_internal_tests_utf_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_UNICODE_UTF_TESTS_H
