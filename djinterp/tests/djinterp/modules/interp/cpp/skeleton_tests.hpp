/*******************************************************************************
* djinterp [interp]                                           skeleton_tests.hpp
*
* The suite of the interpreter's skeleton, its third step (language.hpp,
* evaluate.hpp): a line and a command line read into their terms - words,
* quotes, comments, separators, brackets, the keywords, the comparisons,
* literals and blocks, by precedence - and what each refuses, and which
* texts are incomplete; the reader beside the spine, both in one unit; raw
* blocks, read whole where a resolver gives their command a `block_end`,
* and given to it; the value's stand-in; sequences and pipelines run, a
* pipeline ended by its first stage in trouble, its later stages not run; a
* script run a statement at a time; `and` and `or` short-circuiting by
* truth, `not`, and the comparisons by number, by text and by structure;
* blocks run by the commands given them, on each item or once.
*
* HOW TO USE
* ----------
*   The leaf's runner hands dj_tests_interp_skeleton_module to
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
*   C++11, the skeleton's floor: below it the module has no blocks.
*
*
* requires:  C++11 <--> C++23
* path:      /tests/djinterp/modules/interp/cpp/skeleton_tests.hpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_INTERP_SKELETON_TESTS_HPP
#define DJINTERP_INTERP_SKELETON_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/env/env.h"  // language levels
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


/**
 * @brief Tests reading a line's terms: commands, `|`, `;`, newlines and
 *        brackets.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_terms();

/**
 * @brief Tests reading words: bare and quoted parts, keywords and comments.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_words();

/**
 * @brief Tests the lines reading refuses.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_refused();

/**
 * @brief Tests reading the logic: `or`, `and`, `not` and the comparisons.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_logic();

/**
 * @brief Tests reading blocks: a command's arguments, read as sequences.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_blocks();

/**
 * @brief Tests which texts read as incomplete: ended before what they opened
 *        was closed.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_incomplete();

/**
 * @brief Tests raw blocks: text in a command's dialect, read whole where the
 *        reader's resolver gives its command a `block_end`, and given to the
 *        command, which does not run it as the language.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_raw_blocks();

/**
 * @brief Tests reading a command line the shell split.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_argv();

/**
 * @brief Tests the reader beside the spine, both in one unit.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_read_beside_spine();

/**
 * @brief Tests the values: their tags, equality, text, records and copies.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_values();

/**
 * @brief Tests running sequences.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_run_sequences();

/**
 * @brief Tests running a script a statement at a time (evaluate_each).
 *
 * @return whether every check held.
 */
bool
d_tests_interp_run_each();

/**
 * @brief Tests running pipelines.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_run_pipelines();

/**
 * @brief Tests trouble while running: what it ends, and what goes on.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_run_trouble();

/**
 * @brief Tests running the logic: `and`, `or`, and truth.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_run_logic();

/**
 * @brief Tests running the comparisons.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_run_compare();

/**
 * @brief Tests running blocks: on each item, or once, as their commands say.
 *
 * @return whether every check held.
 */
bool
d_tests_interp_run_blocks();

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

// the suite as a module of the C face's spec form: no blocks below C++11
extern const struct dj_test_module_spec dj_tests_interp_skeleton_module;


#endif  // DJINTERP_INTERP_SKELETON_TESTS_HPP
