/*******************************************************************************
* djinterp [c][utility]                                           dvalue_tests.h
*
* The suite for c/util/dvalue.h, in DTest's C spec form: the scalars and the
* UTF-8 rule, one refusal for each thing it refuses; lists; tables, their
* order and walks under change; copies and moves, deep ones among them; and
* comparison, by the value's own rule and by a language's.
*
*
* path:      /tests/djinterp/c/util/dvalue/dvalue_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.02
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
bool d_tests_dvalue_nothing(void);
bool d_tests_dvalue_numbers(void);
bool d_tests_dvalue_text(void);
bool d_tests_dvalue_text_refused(void);
bool d_tests_dvalue_bytes(void);
bool d_tests_dvalue_extern(void);

// 1.2    Lists
//------------------------------------------------------------------------------
bool d_tests_dvalue_list_push(void);
bool d_tests_dvalue_list_remove(void);
bool d_tests_dvalue_list_refused(void);

// 1.3    Tables
//------------------------------------------------------------------------------
bool d_tests_dvalue_table_keys(void);
bool d_tests_dvalue_table_order(void);
bool d_tests_dvalue_table_walk_changing(void);
bool d_tests_dvalue_table_churn(void);
bool d_tests_dvalue_table_refused(void);

// 1.4    Copies and moves
//------------------------------------------------------------------------------
bool d_tests_dvalue_copy(void);
bool d_tests_dvalue_copy_self(void);
bool d_tests_dvalue_move(void);
bool d_tests_dvalue_deep(void);

// 1.5    Comparison
//------------------------------------------------------------------------------
bool d_tests_dvalue_equal(void);
bool d_tests_dvalue_equal_records(void);
bool d_tests_dvalue_equal_with_rule(void);
bool d_tests_dvalue_equal_with_refused(void);


//==============================================================================
// 2.  SPEC
//==============================================================================


// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// d_tests_dvalue_scalar_rows
//   constant: the scalars block's rows.
static const struct dj_test_case_spec d_tests_dvalue_scalar_rows[] =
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

// d_tests_dvalue_list_rows
//   constant: the lists block's rows.
static const struct dj_test_case_spec d_tests_dvalue_list_rows[] =
{
    D_TEST_CASE(d_tests_dvalue_list_push,
                "values pushed keep their order through growth"),
    D_TEST_CASE(d_tests_dvalue_list_remove,
                "a removed value is freed and the rest move down"),
    D_TEST_CASE(d_tests_dvalue_list_refused,
                "no list, or an index past the end, gives NULL or false")
};

// d_tests_dvalue_table_rows
//   constant: the tables block's rows.
static const struct dj_test_case_spec d_tests_dvalue_table_rows[] =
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

// d_tests_dvalue_copy_rows
//   constant: the copies block's rows.
static const struct dj_test_case_spec d_tests_dvalue_copy_rows[] =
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

// d_tests_dvalue_equal_rows
//   constant: the comparison block's rows.
static const struct dj_test_case_spec d_tests_dvalue_equal_rows[] =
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

// d_tests_dvalue_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_dvalue_blocks[] =
{
    { "scalars",
      "nothing, truth values, numbers, text, bytes and hosts' objects",
      d_tests_dvalue_scalar_rows,
      sizeof(d_tests_dvalue_scalar_rows) /
          sizeof(d_tests_dvalue_scalar_rows[0]) },
    { "lists",
      "an ordered sequence of values",
      d_tests_dvalue_list_rows,
      sizeof(d_tests_dvalue_list_rows) /
          sizeof(d_tests_dvalue_list_rows[0]) },
    { "tables",
      "text keys to values, in the order first inserted",
      d_tests_dvalue_table_rows,
      sizeof(d_tests_dvalue_table_rows) /
          sizeof(d_tests_dvalue_table_rows[0]) },
    { "copies",
      "deep copies and moves",
      d_tests_dvalue_copy_rows,
      sizeof(d_tests_dvalue_copy_rows) /
          sizeof(d_tests_dvalue_copy_rows[0]) },
    { "comparison",
      "d_value_equal and d_value_equal_with",
      d_tests_dvalue_equal_rows,
      sizeof(d_tests_dvalue_equal_rows) /
          sizeof(d_tests_dvalue_equal_rows[0]) }
};

// d_tests_dvalue_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_dvalue_module =
{
    "dvalue",
    "c/util: the tagged value djins pass and dawk's values are built on",
    d_tests_dvalue_blocks,
    sizeof(d_tests_dvalue_blocks) /
        sizeof(d_tests_dvalue_blocks[0])
};

// d_tests_dvalue_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_dvalue_spec(void)
{
    return &d_tests_dvalue_module;
}

#endif  // DTEST_SPEC_MODE


D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_DVALUE_TESTS_H
