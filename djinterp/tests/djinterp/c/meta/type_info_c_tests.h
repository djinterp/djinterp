/*******************************************************************************
* djinterp [meta]                                            type_info_c_tests.h
*
* The suite for type_info_c.h in DTest's C face (modules/test/c/test_suite.h):
* the type constants against the tables they stand for, the setters of C's
* qualifier and storage-class bits, and type detection through _Generic.
*
*
* requires:  C17
* path:      /tests/djinterp/c/meta/type_info_c_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Constants (type_info_c_tests_constants.c)
    2.  Setters (type_info_c_tests_constants.c)
    3.  Detection (type_info_c_tests_generic.c)
2.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_type_info_c_spec
*/

#ifndef DJINTERP_TESTS_C_META_TYPE_INFO_C_TESTS_H
#define DJINTERP_TESTS_C_META_TYPE_INFO_C_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/meta/type_info.h"  // brings type_info_c.h
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Constants (type_info_c_tests_constants.c)
//------------------------------------------------------------------------------
bool
d_tests_type_constants_primitive(void);

bool
d_tests_type_constants_compound(void);

bool
d_tests_type_constants_distinct(void);

bool
d_tests_type_constants_expression(void);

// 1.2    Setters (type_info_c_tests_constants.c)
//------------------------------------------------------------------------------
bool
d_tests_type_setters_bits(void);

bool
d_tests_type_setters_together(void);

// 1.3    Detection (type_info_c_tests_generic.c)
//------------------------------------------------------------------------------
bool
d_tests_type_generic_expression(void);

bool
d_tests_type_generic_name(void);

bool
d_tests_type_generic_unlisted(void);

bool
d_tests_type_generic_constant(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 2.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_type_constants_rows
//   constant: the constants' rows.
static const struct dj_test_case_spec dj_internal_tests_type_constants_rows[] =
{
    D_TEST_CASE(d_tests_type_constants_primitive,
                "each primitive's has its row's id and sign"),
    D_TEST_CASE(d_tests_type_constants_compound,
                "each compound kind's has its row's id, and is no primitive"),
    D_TEST_CASE(d_tests_type_constants_distinct,
                "no two are alike"),
    D_TEST_CASE(d_tests_type_constants_expression,
                "each is a constant expression")
};

// dj_internal_tests_type_setters_rows
//   constant: the setters' rows.
static const struct dj_test_case_spec dj_internal_tests_type_setters_rows[] =
{
    D_TEST_CASE(d_tests_type_setters_bits,
                "each sets its own bit and no other"),
    D_TEST_CASE(d_tests_type_setters_together,
                "all six set bits 24 to 29, whatever the order")
};

// dj_internal_tests_type_generic_rows
//   constant: the detection's rows.
static const struct dj_test_case_spec dj_internal_tests_type_generic_rows[] =
{
    D_TEST_CASE(d_tests_type_generic_expression,
                "an expression gives its type's constant"),
    D_TEST_CASE(d_tests_type_generic_name,
                "a type's name gives its constant"),
    D_TEST_CASE(d_tests_type_generic_unlisted,
                "a type with no constant gives 0"),
    D_TEST_CASE(d_tests_type_generic_constant,
                "what it gives is a constant expression")
};

// dj_internal_tests_type_info_c_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_type_info_c_blocks[] =
{
    { "constants",
      "the 21 constants against the tables they stand for",
      dj_internal_tests_type_constants_rows,
      D_ARRAY_COUNT(dj_internal_tests_type_constants_rows) },
    { "setters",
      "the setters of C's qualifier and storage-class bits",
      dj_internal_tests_type_setters_rows,
      D_ARRAY_COUNT(dj_internal_tests_type_setters_rows) },
    { "generic",
      "type detection through _Generic",
      dj_internal_tests_type_generic_rows,
      D_ARRAY_COUNT(dj_internal_tests_type_generic_rows) }
};

// 2.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_type_info_c_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_type_info_c_module =
{
    "type_info_c",
    "c/meta/type_info_c.h: the C face of the type information",
    dj_internal_tests_type_info_c_blocks,
    D_ARRAY_COUNT(dj_internal_tests_type_info_c_blocks)
};

// 2.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_type_info_c_spec(void)
{
    return &dj_internal_tests_type_info_c_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_META_TYPE_INFO_C_TESTS_H
