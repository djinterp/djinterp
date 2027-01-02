/*******************************************************************************
* djinterp [interp]                                                awk_tests.hpp
*
* The suite of awk's djin (interp/c/awk_djin.h), run through the
* interpreter's call (djins.hpp): `awk run`'s program from a raw block, an
* operand or -f; -F and -v; its input, a text, a list or files; its output,
* its error and its status; and awk's raw blocks read in a script, their
* end found by dawk's scanner, incomplete where the text runs out.
*
* HOW TO USE
* ----------
*   The leaf's runner hands dj_tests_interp_awk_module to d_test_run_modules;
* each section can be run alone, as a dj_test_case_spec's function.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A section takes no
* arguments.
*
* CONFIGURATION
* -------------
*   C++11, the interpreter's floor: below it the module has no blocks. The
* leaf builds the suite only where dawk's interpreter is built.
*
*
* requires:  C++11 <--> C++23
* path:      /tests/djinterp/modules/interp/cpp/awk_tests.hpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_INTERP_AWK_TESTS_HPP
#define DJINTERP_INTERP_AWK_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/env/env.h"  // language levels
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


/**
 * @brief Tests `awk run` over a value: the program from an operand, -F and
 *        -v, a text and a list as records, and the status.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_awk_run();

/**
 * @brief Tests what `awk run` refuses: no program, a program that does not
 *        parse, an exit past 1, and what it writes to "/dev/stderr".
 *
 * @return whether every check held.
 */
bool
d_tests_interp_awk_refused();

/**
 * @brief Tests -f: the program read from a file.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_awk_file();

/**
 * @brief Tests awk's raw blocks read in a script: their end found by dawk's
 *        scanner, incomplete where the text runs out, refused where awk's
 *        lexer refuses them.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_awk_read();

/**
 * @brief Tests awk in a script: its program a raw block, its input the
 *        pipeline's value, its output the next stage's.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_awk_script();

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

// the suite as a module of the C face's spec form: no blocks below C++11
extern const struct dj_test_module_spec dj_tests_interp_awk_module;


#endif  // DJINTERP_INTERP_AWK_TESTS_HPP
