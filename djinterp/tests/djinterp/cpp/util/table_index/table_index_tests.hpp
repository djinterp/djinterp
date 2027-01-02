/*******************************************************************************
* djinterp [utility]                                       table_index_tests.hpp
*
* The suite of cpp/util/table_index.hpp, in DTest's C face
* (modules/test/c/test_suite.h), so that it runs from C++17, the header's floor.
*   Each form of index is held to what reading the whole table answers, as it is
* built and after every change the hooks are told of.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/util/table_index/table_index_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Lookup (table_index_tests_index.cpp)
         1.  tests_table_index_find
         2.  tests_table_index_types
    2.  Upkeep (table_index_tests_index.cpp)
         1.  tests_table_index_hooks
         2.  tests_table_index_unique
2.  SPEC
    ----
    1.  The provider
         1.  tests_table_index_spec
*/

#ifndef DJINTERP_TESTS_CPP_UTIL_TABLE_INDEX_TESTS_HPP
#define DJINTERP_TESTS_CPP_UTIL_TABLE_INDEX_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Lookup (table_index_tests_index.cpp)
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Tests what each form finds in a table it was built from.
 *
 * @return true if every check passed, else false.
 */
bool
tests_table_index_find();

// 1.1.2
/**
 * @brief Tests the types: the tags' traits, and what each factory makes.
 *
 * @return true if every check passed, else false.
 */
bool
tests_table_index_types();

// 1.2    Upkeep (table_index_tests_index.cpp)
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Tests the hooks: after each, an index answers as one built afresh.
 *
 * @return true if every check passed, else false.
 */
bool
tests_table_index_hooks();

// 1.2.2
/**
 * @brief Tests what the unique forms refuse.
 *
 * @return true if every check passed, else false.
 */
bool
tests_table_index_unique();


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
inline
const struct dj_test_module_spec*
tests_table_index_spec()
{
    static const struct dj_test_case_spec LOOKUP[] =
    {
        D_TEST_CASE(tests_table_index_find,
                    "each form finds what reading the table finds"),
        D_TEST_CASE(tests_table_index_types,
                    "the tags' traits, and the form each factory makes")
    };
    static const struct dj_test_case_spec UPKEEP[] =
    {
        D_TEST_CASE(tests_table_index_hooks,
                    "rows added, removed and changed, an index told of each"),
        D_TEST_CASE(tests_table_index_unique,
                    "a value the index has is refused, and counted")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "lookup",
          "rows found by a value of a column",
          LOOKUP,
          D_ARRAY_COUNT(LOOKUP) },
        { "upkeep",
          "an index kept in step with its table",
          UPKEEP,
          D_ARRAY_COUNT(UPKEEP) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "table_index",
        "cpp/util/table_index: secondary indices over a table's columns",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_UTIL_TABLE_INDEX_TESTS_HPP
