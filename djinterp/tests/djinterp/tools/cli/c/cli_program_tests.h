/*******************************************************************************
* djinterp [tools]                                           cli_program_tests.h
*
* The suite of the command-line kit's program (cli_program.c): what making a
* program gives its parser; the endings a parse calls for, and the statuses
* they exit with; the commands a parse reaches, and their work; the `help`
* and `completion` commands; the standard options - `-q`, `-v`, `--color`
* - and the rules the grammar reads arguments by (R3, R7, R8); the parser's
* failures in the GNU shape; the reports a command's work makes; a program
* of one command; `/?`; which arguments are taken again from the wide
* command line on Windows; what `--version --verbose` says of how the program
* and the kit were built; the warning at `-v` for an option given values
* that differ (R8); a digit as a short option (R6); a program that says
* its errors without their word, one that keeps the parser's help, and one
* that takes a prefix of a long name for the name (R5); and every call
* given nothing.
*   Each case table runs a program the section's fixture makes, a fresh one
* for each case, and compares the status it exits with and all it writes:
* the words of every message are the kit's (GRAMMAR.html, section 8), and a
* change to one is a change to the grammar.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_program_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_PROGRAM_TESTS_H
#define DJINTERP_TOOLS_CLI_C_CLI_PROGRAM_TESTS_H 1

// std
#include <stdbool.h>                   // bool
#include <stddef.h>                    // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs


/**
 * @brief Tests making a program.
 *
 * @note The fields and options, the standard commands, a program of one
 *       command, and the contexts.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_making(void);

/**
 * @brief Tests how a program's run ends.
 *
 * @note ENDINGS on COMMANDS; then what was asked for, to an output that refuses
 *       it.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_endings(void);

/**
 * @brief Tests the commands.
 *
 * @note COMMANDS on COMMANDS.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_commands(void);

/**
 * @brief Tests the standard commands.
 *
 * @note STANDARD on COMMANDS, then a script for each shell.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_standard(void);

/**
 * @brief Tests the standard options.
 *
 * @note OPTIONS on COMMANDS.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_options(void);

/**
 * @brief Tests a program's failures.
 *
 * @note FAILURES on COMMANDS.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_failures(void);

/**
 * @brief Tests the reports.
 *
 * @note Every report at the default verbosity, quiet, at -vv, and in colour;
 *       then the ending reports.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_reports(void);

/**
 * @brief Tests a program of one command.
 *
 * @note SINGLE on SINGLE.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_single(void);

/**
 * @brief Tests `/?`.
 *
 * @note SLASH on COMMANDS: help where `/?` asks for it, a path elsewhere.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_slash(void);

/**
 * @brief Tests which arguments a program parses.
 *
 * @note Which arguments a program parses: those it is given, unless they are
 *       main's own - as many as the C runtime gave main, each the same text -
 *       which on Windows are taken again from the wide command line, in UTF-8.
 *       A module's arguments, or a test's, are never main's: on Windows a list
 *       as long as the runtime's, its first word another, is parsed as given,
 *       and the runtime's own list is taken again, where the build takes the
 *       wide line (D_CFG_ARG_PARSER_WIDE_ARGV); elsewhere nothing is. The
 *       parser is asked alone too, so that a failure says whose part failed:
 *       the parser's taking the line again, or the kit's telling main's
 *       arguments from others; the counts are written to standard error when
 *       either fails.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_arguments(void);

/**
 * @brief Tests the version.
 *
 * @note VERSIONS, each on its fixture; the kit's own build; and the lines a
 *       program adds, refused and kept.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_version(void);

/**
 * @brief Tests repeated options.
 *
 * @note REPEATS on REPEATED.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_repeats(void);

/**
 * @brief Tests a digit for a short option.
 *
 * @note DIGITS on DIGITS.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_digits(void);

/**
 * @brief Tests plain errors.
 *
 * @note PLAIN on PLAIN; every report on it at -vv, and in colour; the reports
 *       that end a command; and a program not made, saying why without the
 *       word.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_plain(void);

/**
 * @brief Tests the parser's help.
 *
 * @note LAYOUT on LAYOUT.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_layout(void);

/**
 * @brief Tests abbreviations.
 *
 * @note ABBREVIATED on ABBREVIATED.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_abbreviations(void);

/**
 * @brief Tests every call given nothing.
 *
 * @note Every call given NULL where it takes a pointer: a status, NULL, false
 *       or nothing at all, and nothing written.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_nulls(void);

/**
 * @brief Tests response files.
 *
 * @note RESPONDING on RESPONDING; and, where response files are read,
 *       RESPONDING_LAYOUT on RESPONDING with the parser's own help.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_program_responses(void);

// the suite's sections, in the order they run, and the block they make
extern const struct dj_test_case_spec  dj_tests_cli_program[];
extern const struct dj_test_block_spec dj_tests_cli_program_block;


#endif  // DJINTERP_TOOLS_CLI_C_CLI_PROGRAM_TESTS_H
