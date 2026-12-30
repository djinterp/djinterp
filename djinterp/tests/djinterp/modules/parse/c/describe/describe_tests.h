/*******************************************************************************
* djinterp [parse]                                              describe_tests.h
*
*   Expression core v2 as desc describes it (modules/parse/c/expr/describe.h),
* in DTest's C face (modules/test/c/test_suite.h): each type's prose at each
* ring, and its facts, nested, as desc's JSON machine writes them; what a
* sink leaves out, by its layers, its importance and its stopping; and a term
* gone wrong, which is described and not run past.
*   The objects are built by hand, field by field, so the suite is the
* descriptions' alone; one test describes what the core itself built and read.
* Where the descriptions are compiled out, each test is skipped, and says why.
*   Two faces, chosen by DTEST_SPEC_MODE: the section unit sees the unit
* under test; the runner, which defines DTEST_SPEC_MODE first, sees the tests
* and the spec provider, d_tests_parse_describe_spec().
*
* TABLE OF CONTENTS
* =================
* 1.  TESTS
*     -----
* 2.  SPEC
*     ----
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/describe/describe_tests.h
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_PARSE_DESCRIBE_TESTS_H
#define DJINTERP_TESTS_C_PARSE_DESCRIBE_TESTS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest

#ifndef DTEST_SPEC_MODE
    // std
    #include <stddef.h>  // NULL, size_t
    #include <stdio.h>   // printf
    #include <string.h>  // memset, strcmp, strstr
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parse/c/expr/describe.h"  // under test
    #include "../../../../../../inc/djinterp/modules/parse/c/expr/expr.h"  // the core
    #include "../../../../../../inc/djinterp/c/desc/desc_machines.h"  // JSON
    #include "../../../../../../inc/djinterp/c/util/ostream/ostream.h"  // a stream
#endif  // DTEST_SPEC_MODE


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================
bool
d_tests_describe_operator_prose(void);

bool
d_tests_describe_role_prose(void);

bool
d_tests_describe_signature_prose(void);

bool
d_tests_describe_node_prose(void);

bool
d_tests_describe_term_prose(void);

bool
d_tests_describe_signature_facts(void);

bool
d_tests_describe_operator_facts(void);

bool
d_tests_describe_term_facts(void);

bool
d_tests_describe_wants(void);

bool
d_tests_describe_wrong(void);

bool
d_tests_describe_parsed(void);

#ifdef DTEST_SPEC_MODE


//==============================================================================
// 2.  SPEC
//==============================================================================

// d_tests_parse_describe_prose_rows
//   constant: the prose block's rows.
static const struct dj_test_case_spec d_tests_parse_describe_prose_rows[] =
{
    { "d_tests_describe_operator_prose",
      "an operator of each form and each association",
      d_tests_describe_operator_prose, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_role_prose",
      "a role of each kind, and one of some modes alone",
      d_tests_describe_role_prose, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_signature_prose",
      "a signature: empty, sealed, and with operands side by side",
      d_tests_describe_signature_prose, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_node_prose",
      "a node of each kind, and where it was read",
      d_tests_describe_node_prose, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_term_prose",
      "a term: empty, whole, and lacking operands",
      d_tests_describe_term_prose, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_describe_facts_rows
//   constant: the facts block's rows.
static const struct dj_test_case_spec d_tests_parse_describe_facts_rows[] =
{
    { "d_tests_describe_signature_facts",
      "a signature's facts, its operators and roles nested",
      d_tests_describe_signature_facts, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_operator_facts",
      "a mixfix operator's facts, its keywords and separators nested",
      d_tests_describe_operator_facts, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_term_facts",
      "a term's facts, its nodes nested, and their operands",
      d_tests_describe_term_facts, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_wants",
      "a sink that wants no contents, the headlines alone, or no more",
      d_tests_describe_wants, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_wrong",
      "a term whose children lie outside it, and a number with no name",
      d_tests_describe_wrong, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_describe_parsed",
      "a signature the core sealed, and the term it read",
      d_tests_describe_parsed, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_describe_blocks
//   constant: the blocks.
static const struct dj_test_block_spec d_tests_parse_describe_blocks[] =
{
    { "prose",
      "what a person is told, at each ring",
      d_tests_parse_describe_prose_rows,
      sizeof(d_tests_parse_describe_prose_rows) /
          sizeof(d_tests_parse_describe_prose_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "facts",
      "what a machine is given, and what it is spared",
      d_tests_parse_describe_facts_rows,
      sizeof(d_tests_parse_describe_facts_rows) /
          sizeof(d_tests_parse_describe_facts_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// d_tests_parse_describe_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parse_describe_module =
{
    "parse_describe",
    "parse/expr/describe.h: expression core v2 as desc describes it",
    d_tests_parse_describe_blocks,
    sizeof(d_tests_parse_describe_blocks) /
        sizeof(d_tests_parse_describe_blocks[0]),
    NULL,
    NULL,
    NULL
};

/**
 * @brief The suite's provider.
 *
 * @return the suite's spec, statically allocated.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_parse_describe_spec(void)
{
    return &d_tests_parse_describe_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_PARSE_DESCRIBE_TESTS_H
