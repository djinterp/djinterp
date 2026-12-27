/*******************************************************************************
* djinterp [text]                                            text_writer_tests.h
*
* The suite for c/text/text_writer.h, in DTest's C face: what waits in the room
* and when it goes on, a sink that takes less than it is given, numbers in C's
* own spelling, and texts made safe for XML and for JSON.
*   Texts of every length about the room's are written byte by byte and at once,
* and what comes of both is one.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_writer_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Writing (text_writer_tests_write.c)
    2.  Spelling (text_writer_tests_spell.c)
2.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_text_writer_spec
*/

#ifndef DJINTERP_TESTS_C_TEXT_TEXT_WRITER_TESTS_H
#define DJINTERP_TESTS_C_TEXT_TEXT_WRITER_TESTS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/text/text_writer.h"  // d_text_writer_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Writing (text_writer_tests_write.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the room before the sink.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_writer_room(void);

/**
 * @brief Tests a sink that is full.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_writer_lost(void);

/**
 * @brief Tests numbers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_writer_numbers(void);

// 1.2    Spelling (text_writer_tests_spell.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a text in XML.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_writer_xml(void);

/**
 * @brief Tests a text in JSON.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_writer_json(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 2.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_text_writer_write_rows
//   constant: the write block's rows.
static const struct dj_test_case_spec
dj_internal_tests_text_writer_write_rows[] =
{
    D_TEST_CASE(d_tests_text_writer_room,
                "what waits, and when the sink gets it"),
    D_TEST_CASE(d_tests_text_writer_lost,
                "a sink that takes less than it is given"),
    D_TEST_CASE(d_tests_text_writer_numbers,
                "numbers, in the spelling a program reads")
};

// dj_internal_tests_text_writer_spell_rows
//   constant: the spell block's rows.
static const struct dj_test_case_spec
dj_internal_tests_text_writer_spell_rows[] =
{
    D_TEST_CASE(d_tests_text_writer_xml,
                "what an element or an attribute may hold"),
    D_TEST_CASE(d_tests_text_writer_json,
                "what a string of JSON may hold, in a page as well")
};

// dj_internal_tests_text_writer_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_text_writer_blocks[] =
{
    { "write",
      "what reaches the sink",
      dj_internal_tests_text_writer_write_rows,
      D_ARRAY_COUNT(dj_internal_tests_text_writer_write_rows) },
    { "spell",
      "texts made safe for where they stand",
      dj_internal_tests_text_writer_spell_rows,
      D_ARRAY_COUNT(dj_internal_tests_text_writer_spell_rows) }
};

// 2.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_text_writer_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_text_writer_module =
{
    "text_writer",
    "c/text/text_writer.h: text written to a sink a little at a time",
    dj_internal_tests_text_writer_blocks,
    D_ARRAY_COUNT(dj_internal_tests_text_writer_blocks)
};

// 2.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_text_writer_spec(void)
{
    return &dj_internal_tests_text_writer_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_TEXT_WRITER_TESTS_H
