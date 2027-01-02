/*******************************************************************************
* djinterp [interp]                                              djins_tests.hpp
*
* The suite of a djin's commands run by the command language (djins.hpp): a
* command's words read by the kit's parser with the command's own `define`,
* its options and operands, its help and its refusals; what a call comes to,
* the value it left, the text it wrote, its status and what it wrote to
* standard error; the djins of a set as a script's commands, by their two
* words; and blocks of the language given to a command, their text and
* place, run through the call's `run_block`, trouble inside one passed on at
* its own span; and raw blocks, read by the set's resolver and given to the
* command as its dialect's text.
*
* HOW TO USE
* ----------
*   The leaf's runner hands dj_tests_interp_djins_module to
* d_test_run_modules; each section can be run alone, as a
* dj_test_case_spec's function.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A section takes no
* arguments.
*
* CONFIGURATION
* -------------
*   C++11, the interpreter's floor: below it the module has no blocks.
*
*
* requires:  C++11 <--> C++23
* path:      /tests/djinterp/modules/interp/cpp/djins_tests.hpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_INTERP_DJINS_TESTS_HPP
#define DJINTERP_INTERP_DJINS_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/env/env.h"  // language levels
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


/**
 * @brief Tests running a djin's command: its words parsed by its own
 *        `define`, and what it came to.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_djins_run();

/**
 * @brief Tests the words a command's parse does not go on with: help, and
 *        what it refuses.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_djins_parse();

/**
 * @brief Tests the troubles of a call: a command with nothing to run, blocks
 *        it does not take, and a status past 2.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_djins_trouble();

/**
 * @brief Tests a set's djins as a script's commands, by their two words, in
 *        sequences and pipelines.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_djins_script();

/**
 * @brief Tests blocks of the language given to a djin's command: their text
 *        and place, run on items through `run_block`.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_djins_blocks();

/**
 * @brief Tests raw blocks given to a djin's command: read by the set's
 *        resolver, and given to the command with their text and kind.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_djins_raw();

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

// the suite as a module of the C face's spec form: no blocks below C++11
extern const struct dj_test_module_spec dj_tests_interp_djins_module;


#endif  // DJINTERP_INTERP_DJINS_TESTS_HPP
