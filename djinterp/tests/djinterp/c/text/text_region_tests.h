/*******************************************************************************
* djinterp [text]                                            text_region_tests.h
*
* The suite for c/text/text_region.h, in DTest's C spec form: the name rule,
* pinned byte by byte with one refusal for each thing it refuses; the two
* markers, written as snprintf writes; and whole regions, one block each.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_region_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Names
    2.  Markers
    3.  Regions
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEXT_REGION_TESTS_H
#define DJINTERP_TESTS_C_TEXT_REGION_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/text/text_region.h"  // d_text_region_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Names
//------------------------------------------------------------------------------
/**
 * @brief Tests names the rule takes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_region_names(void);

/**
 * @brief Tests names the rule refuses, one for each thing it refuses.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_region_refusals(void);

// 1.2    Markers
//------------------------------------------------------------------------------
/**
 * @brief Tests the two markers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_region_markers(void);

/**
 * @brief Tests markers and the room given for them.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_region_marker_room(void);

// 1.3    Regions
//------------------------------------------------------------------------------
/**
 * @brief Tests whole regions.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_region_write(void);

/**
 * @brief Tests regions refused.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_region_write_refused(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_text_region_name_rows
//   constant: the names block's rows.
static const struct dj_test_case_spec
dj_internal_tests_text_region_name_rows[] =
{
    D_TEST_CASE(d_tests_text_region_names,
                "one word of any other bytes is a name, `-` but last"),
    D_TEST_CASE(d_tests_text_region_refusals,
                "no name, an empty one, a space, a tab, a CR, an LF, `>`, "
                "NUL, `--` and a `-` last are refused, one each")
};

// dj_internal_tests_text_region_marker_rows
//   constant: the markers block's rows.
static const struct dj_test_case_spec
dj_internal_tests_text_region_marker_rows[] =
{
    D_TEST_CASE(d_tests_text_region_markers,
                "each marker byte for byte, with its line ending"),
    D_TEST_CASE(d_tests_text_region_marker_room,
                "measured with no room, unwritten without its terminator's, "
                "and 0 for a bad name, nothing written")
};

// dj_internal_tests_text_region_write_rows
//   constant: the regions block's rows.
static const struct dj_test_case_spec
dj_internal_tests_text_region_write_rows[] =
{
    D_TEST_CASE(d_tests_text_region_write,
                "markers about the text, a line ending added only where it "
                "is missing, and none for no text"),
    D_TEST_CASE(d_tests_text_region_write_refused,
                "a bad name, or text missing, gives NULL and length 0")
};

// dj_internal_tests_text_region_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_text_region_blocks[] =
{
    { "names",
      "the rule a region's name keeps",
      dj_internal_tests_text_region_name_rows,
      sizeof(dj_internal_tests_text_region_name_rows) /
          sizeof(dj_internal_tests_text_region_name_rows[0]) },
    { "markers",
      "a begin and an end marker, alone",
      dj_internal_tests_text_region_marker_rows,
      sizeof(dj_internal_tests_text_region_marker_rows) /
          sizeof(dj_internal_tests_text_region_marker_rows[0]) },
    { "regions",
      "a whole region, its markers about its text",
      dj_internal_tests_text_region_write_rows,
      sizeof(dj_internal_tests_text_region_write_rows) /
          sizeof(dj_internal_tests_text_region_write_rows[0]) }
};

// dj_internal_tests_text_region_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_text_region_module =
{
    "text_region",
    "c/text: the parts of a text a program keeps, between two markers",
    dj_internal_tests_text_region_blocks,
    sizeof(dj_internal_tests_text_region_blocks) /
        sizeof(dj_internal_tests_text_region_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_text_region_spec(void)
{
    return &dj_internal_tests_text_region_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_REGION_TESTS_H
