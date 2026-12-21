/*******************************************************************************
* djinterp [tools]                                              cli_edit_tests.h
*
* The suite of the command-line kit's commands that change a file
* (cli_edit.c): the operand and the options each rule gives a command, and
* their help; where each command line sends the result, under A, the
* default, and B, D_CLI_PROGRAM_EDITS_TO_OUTPUT; a file written back, one
* written elsewhere, standard output, a dry run, standard input, and writes
* that fail, the file left as it was; and every call given nothing.
*   As the program suite's, each case table runs a program the section's
* fixture makes, a fresh one for each case, and compares the status it
* exits with and all it writes; a write's case also compares the files it
* leaves.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_edit_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_EDIT_TESTS_H
#define DJINTERP_TOOLS_CLI_C_CLI_EDIT_TESTS_H 1

// std
#include <stdbool.h>                   // bool
#include <stddef.h>                    // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs


/**
 * @brief Tests the help.
 *
 * @note HELP_BACK on BACK; HELP_OUTPUT on OUTPUT.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_edit_help(void);

/**
 * @brief Tests where the result goes.
 *
 * @note WHERE_BACK on BACK; WHERE_OUTPUT on OUTPUT.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_edit_where(void);

/**
 * @brief Tests writing the result.
 *
 * @note WRITES in a scratch directory holding `folder`, a directory.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_edit_writing(void);

/**
 * @brief Tests every call given nothing.
 *
 * @note Every call given nothing: nothing added (N01); the place back, no dry
 *       run, and the write refused, unsaid (N02).
 *
 * @return whether every check held.
 */
bool
d_tests_cli_edit_nulls(void);

// the suite's sections, in the order they run, and the block they make
extern const struct dj_test_case_spec  dj_tests_cli_edit[];
extern const struct dj_test_block_spec dj_tests_cli_edit_block;


#endif  // DJINTERP_TOOLS_CLI_C_CLI_EDIT_TESTS_H
