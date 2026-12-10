/*******************************************************************************
* djinterp [cpp][tools]                                            cli_tests.hpp
*
* The command-line kit's C++ suite: the face of cli_program.hpp, cli_io.hpp,
* cli_edit.hpp, cli_operand.hpp and cli_plugin.hpp, called from C++ across a
* real language boundary.
*   The C suites hold the kit's behaviour - every message, page and file;
* this one holds the face's way to it: a program made and released with the
* parser it is; a command's work as any function object - a functor at
* every level, a lambda from C++11 - kept and freed with the program; the
* run and its halves; output to sinks and to streams; the reports with a
* message given whole, `%` and all; an exception a command's work lets out,
* said as the program's error where exceptions are on; a module's program
* made from its host; the files read and written with std::string, and a
* named operand read; a command that changes a file, its operand bound to a
* std::string, by each rule; a module found, loaded and refused through
* DPluginModule; and the build each program carries from its constructor,
* and the lines it adds.
*   The suite is a table of sections, defined in cli_tests.cpp beside the
* sections themselves: the lambdas' from C++11, and the exceptions' where
* the face catches them.
*
*
* path:      /tests/djinterp/tools/cli/cli_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.10.25
*******************************************************************************/

#ifndef DJINTERP_TOOLS_CLI_CLI_TESTS_HPP
#define DJINTERP_TOOLS_CLI_CLI_TESTS_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../../inc/djinterp/env/env.h"  // language levels
#include "../../../../inc/djinterp/modules/parse/config/c/cli/arg_parser/cfg_arg_parser.h"  // D_INTERNAL_ARG_PARSER_CPP_CATCH
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs


/**
 * @brief Sets the directory the probe modules were built in.
 *
 * @note The directory given is made absolute while the working directory is
 *       still the one it was given from, as the C suite makes it; the runner's
 *       own is its file's name cut off.
 *
 * @param[in] _directory  the directory; NULL for the runner's own.
 */
void
d_tests_cli_cpp_modules(
    const char* _directory
);

/**
 * @brief Tests the program: its commands, their work run and its status passed
 *        on.
 *
 * @note A program made, its commands' work run and its status passed on; the
 *       command the run reached and its path; output to streams; and the root's
 *       help, the kit's.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_program();

/**
 * @brief Tests parse_or_exit and dispatch, apart.
 *
 * @note parse_or_exit and dispatch, apart: a parse that goes on leaves the
 *       status alone, and dispatch runs the work; one that asks for help ends
 *       the run with 0 and the help on the output, a stream here.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_halves();

/**
 * @brief Tests the reports, a message given whole.
 *
 * @note The reports with a message given whole: `%` written as it is, a NUL
 *       ending it; the ending reports' trouble; and a program made to say its
 *       errors without their word, to keep the parser's help, and to take a
 *       prefix for a long name.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_reports();

#if (D_INTERNAL_ARG_PARSER_CPP_CATCH == 1)

/**
 * @brief Tests the exceptions a command's work lets out.
 *
 * @note Each kind of exception a command's work lets out, said as the program's
 *       error.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_exceptions();
#endif

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Tests lambdas as commands' work.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_lambdas();
#endif

/**
 * @brief Tests a module's program, made from its host.
 *
 * @note A program made from its host: named and versioned as the host, its
 *       usage under the host's command, its verbosity counting from the host's
 *       and its colour the host's until its own `--color`.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_module_side();

/**
 * @brief Tests the files.
 *
 * @note The enumerations are the C values; `-` alone is standard; a file
 *       written and read back with std::string, its bytes as they are; a file
 *       not there leaves the string as it was; and a named operand, read
 *       through the face.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_files();

/**
 * @brief Tests the edits.
 *
 * @note The places are the C values and a new edit holds nothing; then, in a
 *       scratch directory, A writes the file back and B writes standard output,
 *       and writes it back with `-i`; and a dry run, which A answers with
 *       nothing written.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_edits();

/**
 * @brief Tests the plugins.
 *
 * @note The runner's file; a module found along the list; PROBE loaded and
 *       held, then OTHER refused with why and nothing held; the module unloaded
 *       by the destructor; and a run's settings - where it looks first, what it
 *       does with a module of another version - kept in the C record as the C
 *       calls keep them.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_plugins();

/**
 * @brief Tests the version.
 *
 * @note A program and a module's program each carry the build their constructor
 *       was compiled in, with nothing asked of them; add_build's line is said
 *       before the kit's, a key it refuses refused with the C call's status;
 *       and a module's program names its host's file and its own.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_cpp_version();

// the suite's sections, in the order they run, and the block they make
extern const struct dj_test_case_spec  d_tests_cli_cpp[];
extern const struct dj_test_block_spec d_tests_cli_cpp_block;


#endif  // DJINTERP_TOOLS_CLI_CLI_TESTS_HPP
