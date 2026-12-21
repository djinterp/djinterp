/*******************************************************************************
* djinterp [utility]                                              dvalue_tests.h
*
* The suite for c/util/dvalue.h, in DTest's C spec form: the scalars and the
* UTF-8 rule, one refusal for each thing it refuses; lists; tables, their
* order and walks under change; copies and moves, deep ones among them; and
* comparison, by the value's own rule and by a language's.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dvalue/dvalue_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Scalars
    2.  Lists
    3.  Tables
    4.  Copies and moves
    5.  Comparison
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_UTIL_DVALUE_TESTS_H
#define DJINTERP_TESTS_C_UTIL_DVALUE_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // d_value_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Scalars
//------------------------------------------------------------------------------
/**
 * @brief Tests nothing, as a value starts and as every tag clears to.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_nothing(void);

/**
 * @brief Tests truth values, integers and reals, each read by its own reader.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_numbers(void);

/**
 * @brief Tests text, copied in.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_text(void);

/**
 * @brief Tests what is not UTF-8, one of each.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_text_refused(void);

/**
 * @brief Tests bytes, copied in, unchecked.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_bytes(void);

/**
 * @brief Tests a host's object, held without being owned.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_extern(void);

// 1.2    Lists
//------------------------------------------------------------------------------
/**
 * @brief Tests values pushed onto a list.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_list_push(void);

/**
 * @brief Tests values removed from a list.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_list_remove(void);

/**
 * @brief Tests what a list refuses.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_list_refused(void);

// 1.3    Tables
//------------------------------------------------------------------------------
/**
 * @brief Tests keys of any bytes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_table_keys(void);

/**
 * @brief Tests the order of a table's keys.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_table_order(void);

/**
 * @brief Tests a walk over a table that changes under it.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_table_walk_changing(void);

/**
 * @brief Tests many insertions and deletions.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_table_churn(void);

/**
 * @brief Tests what a table refuses.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_table_refused(void);

// 1.4    Copies and moves
//------------------------------------------------------------------------------
/**
 * @brief Tests a deep copy.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_copy(void);

/**
 * @brief Tests copies onto themselves.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_copy_self(void);

/**
 * @brief Tests moves.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_move(void);

/**
 * @brief Tests values nested far deeper than C's stack would take by recursion.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_deep(void);

// 1.5    Comparison
//------------------------------------------------------------------------------
/**
 * @brief Tests d_value_equal, the value's own rule.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_equal(void);

/**
 * @brief Tests tables compared.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_equal_records(void);

/**
 * @brief Tests a language's rule.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_equal_with_rule(void);

/**
 * @brief Tests what a comparison refuses.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_equal_with_refused(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_dvalue_scalar_rows
//   constant: the scalars block's rows.
static const struct dj_test_case_spec dj_internal_tests_dvalue_scalar_rows[] =
{
    D_TEST_CASE(d_tests_dvalue_nothing,
                "a value starts as nothing, and every tag clears to nothing"),
    D_TEST_CASE(d_tests_dvalue_numbers,
                "a truth value, an integer and a real read back by their "
                "own readers only, with no conversion"),
    D_TEST_CASE(d_tests_dvalue_text,
                "text copied in with its NUL bytes, NUL-terminated, and set "
                "from its own text"),
    D_TEST_CASE(d_tests_dvalue_text_refused,
                "what is not UTF-8 is refused, one each, the value as it "
                "was"),
    D_TEST_CASE(d_tests_dvalue_bytes,
                "any bytes, and an empty value's bytes never NULL"),
    D_TEST_CASE(d_tests_dvalue_extern,
                "a host's object held, its text through its hook, or none")
};

// dj_internal_tests_dvalue_list_rows
//   constant: the lists block's rows.
static const struct dj_test_case_spec dj_internal_tests_dvalue_list_rows[] =
{
    D_TEST_CASE(d_tests_dvalue_list_push,
                "values pushed keep their order through growth"),
    D_TEST_CASE(d_tests_dvalue_list_remove,
                "a removed value is freed and the rest move down"),
    D_TEST_CASE(d_tests_dvalue_list_refused,
                "no list, or an index past the end, gives NULL or false")
};

// dj_internal_tests_dvalue_table_rows
//   constant: the tables block's rows.
static const struct dj_test_case_spec dj_internal_tests_dvalue_table_rows[] =
{
    D_TEST_CASE(d_tests_dvalue_table_keys,
                "keys of any bytes, the empty one and NUL among them, found "
                "after growth"),
    D_TEST_CASE(d_tests_dvalue_table_order,
                "a walk in the order keys were first inserted; a key "
                "deleted and inserted again goes last"),
    D_TEST_CASE(d_tests_dvalue_table_walk_changing,
                "a key deleted during a walk is skipped, one inserted is "
                "reached"),
    D_TEST_CASE(d_tests_dvalue_table_churn,
                "ten thousand insertions and deletions keep the order and "
                "every key's value"),
    D_TEST_CASE(d_tests_dvalue_table_refused,
                "no table, or no key, gives NULL, false or 0")
};

// dj_internal_tests_dvalue_copy_rows
//   constant: the copies block's rows.
static const struct dj_test_case_spec dj_internal_tests_dvalue_copy_rows[] =
{
    D_TEST_CASE(d_tests_dvalue_copy,
                "a copy is deep and apart; a host's object is shared"),
    D_TEST_CASE(d_tests_dvalue_copy_self,
                "a value copied onto itself, and onto a value inside it"),
    D_TEST_CASE(d_tests_dvalue_move,
                "a move leaves its source nothing, even out of the "
                "destination's own list"),
    D_TEST_CASE(d_tests_dvalue_deep,
                "two hundred thousand levels copied, compared and cleared "
                "without C's stack")
};

// dj_internal_tests_dvalue_equal_rows
//   constant: the comparison block's rows.
static const struct dj_test_case_spec dj_internal_tests_dvalue_equal_rows[] =
{
    D_TEST_CASE(d_tests_dvalue_equal,
                "tags and contents; an integer is not a real, and a NaN "
                "equals nothing"),
    D_TEST_CASE(d_tests_dvalue_equal_records,
                "tables by key, their order ignored unless the flag asks"),
    D_TEST_CASE(d_tests_dvalue_equal_with_rule,
                "a language's rule for every pair but two lists or two "
                "tables, nested"),
    D_TEST_CASE(d_tests_dvalue_equal_with_refused,
                "a rule's answer other than 1 or 0, or no value, is -1")
};

// dj_internal_tests_dvalue_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_dvalue_blocks[] =
{
    { "scalars",
      "nothing, truth values, numbers, text, bytes and hosts' objects",
      dj_internal_tests_dvalue_scalar_rows,
      sizeof(dj_internal_tests_dvalue_scalar_rows) /
          sizeof(dj_internal_tests_dvalue_scalar_rows[0]) },
    { "lists",
      "an ordered sequence of values",
      dj_internal_tests_dvalue_list_rows,
      sizeof(dj_internal_tests_dvalue_list_rows) /
          sizeof(dj_internal_tests_dvalue_list_rows[0]) },
    { "tables",
      "text keys to values, in the order first inserted",
      dj_internal_tests_dvalue_table_rows,
      sizeof(dj_internal_tests_dvalue_table_rows) /
          sizeof(dj_internal_tests_dvalue_table_rows[0]) },
    { "copies",
      "deep copies and moves",
      dj_internal_tests_dvalue_copy_rows,
      sizeof(dj_internal_tests_dvalue_copy_rows) /
          sizeof(dj_internal_tests_dvalue_copy_rows[0]) },
    { "comparison",
      "d_value_equal and d_value_equal_with",
      dj_internal_tests_dvalue_equal_rows,
      sizeof(dj_internal_tests_dvalue_equal_rows) /
          sizeof(dj_internal_tests_dvalue_equal_rows[0]) }
};

// dj_internal_tests_dvalue_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_dvalue_module =
{
    "dvalue",
    "c/util: the tagged value djins pass and dawk's values are built on",
    dj_internal_tests_dvalue_blocks,
    sizeof(dj_internal_tests_dvalue_blocks) /
        sizeof(dj_internal_tests_dvalue_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_dvalue_spec(void)
{
    return &dj_internal_tests_dvalue_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_DVALUE_TESTS_H
