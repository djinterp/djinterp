/*******************************************************************************
* djinterp [text]                                                  emoji_tests.h
*
* The suite for c/text/symbol/emoji/emoji.h's UTF-8 encoders, in DTest's C
* spec form: d_text_emoji_utf8_encode at both ends of every UTF-8 length and
* on each kind of value it must refuse; d_text_emoji_utf8, d_text_emoji_utf8_seq
* and their macros against the header's own literals and at the edges of
* D_EMOJI_SEQ_CAPACITY; that a refused call leaves the last result as it
* was, and each function its own buffer; and that a flag and a keycap
* concatenate with other string literals.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/symbol/emoji/emoji_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.30
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_TEXT_SYMBOL_EMOJI_TESTS_H
#define DJINTERP_TESTS_C_TEXT_SYMBOL_EMOJI_TESTS_H 1
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// tested
#include "../../../../../../inc/djinterp/c/text/symbol/emoji/emoji.h"  // emoji
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

/**
 * @brief Tests d_text_emoji_utf8_encode.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_emoji_encode(void);

/**
 * @brief Tests d_text_emoji_utf8 and D_EMOJI_UTF8.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_emoji_utf8(void);

/**
 * @brief Tests d_text_emoji_utf8_seq and D_EMOJI_SEQ.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_emoji_seq(void);

/**
 * @brief Tests D_EMOJI_SEQ_CAPACITY, and the two buffers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_emoji_capacity(void);

/**
 * @brief Tests that D_EMOJI_FLAG and D_EMOJI_KEYCAP give string literals that
 *        concatenate.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_emoji_concatenate(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_emoji_rows
//   constant: the block's rows.
static const struct dj_test_case_spec dj_internal_tests_emoji_rows[] =
{
    D_TEST_CASE(d_tests_emoji_encode,
                "each UTF-8 length's ends; surrogates and past U+10FFFF "
                "refused"),
    D_TEST_CASE(d_tests_emoji_utf8,
                "a code point as the header's literal; a refusal keeps the "
                "last"),
    D_TEST_CASE(d_tests_emoji_seq,
                "ZWJ sequences as the header's literals; the 35-byte kiss"),
    D_TEST_CASE(d_tests_emoji_capacity,
                "D_EMOJI_SEQ_CAPACITY - 1 bytes fit; each function its own "
                "buffer"),
    D_TEST_CASE(d_tests_emoji_concatenate,
                "a flag and a keycap concatenate with other literals")
};

// dj_internal_tests_emoji_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_emoji_blocks[] =
{
    { "utf8",
      "code points and sequences written as UTF-8",
      dj_internal_tests_emoji_rows,
      sizeof(dj_internal_tests_emoji_rows) /
      sizeof(dj_internal_tests_emoji_rows[0]) }
};

// dj_internal_tests_emoji_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_emoji_module =
{
    "emoji",
    "c/text/symbol/emoji: emoji as UTF-8",
    dj_internal_tests_emoji_blocks,
    sizeof(dj_internal_tests_emoji_blocks) /
    sizeof(dj_internal_tests_emoji_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_emoji_spec(void)
{
    return &dj_internal_tests_emoji_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_SYMBOL_EMOJI_TESTS_H
