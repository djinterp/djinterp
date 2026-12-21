/*******************************************************************************
* djinterp [tools]                                             cli_sweep_tests.h
*
* The command-line kit's allocation sweep: every allocation refused in turn.
*   A case is one thing a program does - making itself, a command line run
* to its end, a file written or read, a module found or loaded - run once as
* it is, counting its allocations, then once for each of them with that one
* refused. Every run must come to an end, with no block of memory left live,
* and must either do all that its clean run did or end in trouble: the
* status the clean run gave with the same output, its diagnostics those of
* the clean run or fewer, as a report that cannot be composed is dropped; or
* D_CLI_EXIT_TROUBLE with no output the clean run would not have begun.
* Nothing is ever said to have worked that did not: a file written is the
* new file or the old one, whole, with nothing left beside it, and a
* module's run is given what it was given in the clean run.
*   The suite wraps malloc, calloc, realloc and free at link time, as GNU
* ld's --wrap, lld's and MinGW's do, so it is built only where the linker
* has the switch: by its own runner, which the leaf links with it. Its
* plugin cases load the probe modules from the directory the runner is
* given, as the plugin suite does.
*   The suite is a table of sections, defined in cli_sweep_tests.c beside
* the sections themselves; every build has all five, each sweeping what its
* knobs build.
*
*
* requires:  C99
* path:      /tests/djinterp/tools/cli/c/cli_sweep_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_SWEEP_TESTS_H
#define DJINTERP_TOOLS_CLI_C_CLI_SWEEP_TESTS_H 1

// std
#include <stdbool.h>                   // bool
#include <stddef.h>                    // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs


// the modules
/**
 * @brief Says where the probe modules are: the directory as the runner was
 *        given it, made absolute before any section moves into a scratch
 *        directory.
 *
 * @note The runner says it before the first section.
 *
 * @param[in] _directory  the directory, or NULL for the runner's own.
 */
void
d_tests_cli_sweep_modules(
    const char* _directory
);

/**
 * @brief Tests making, under refused allocations.
 *
 * @note MAKING: every fixture made and released, every allocation refused in
 *       turn.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_sweep_making(void);

/**
 * @brief Tests the endings, under refused allocations.
 *
 * @note ENDINGS: each line, every allocation refused in turn.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_sweep_endings(void);

/**
 * @brief Tests the work, under refused allocations.
 *
 * @note WORK: each line, every allocation refused in turn.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_sweep_work(void);

/**
 * @brief Tests the files, under refused allocations.
 *
 * @note FILES in a scratch directory holding `target.txt` and, where there are
 *       links, `link.txt` pointing at it and `example:x`.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_sweep_files(void);

/**
 * @brief Tests the plugins, under refused allocations.
 *
 * @note PLUGINS in a scratch directory, where PROBE writes its report, with
 *       PROG_PLUGIN_PATH the modules' directory.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_sweep_plugins(void);

// the suite's sections, in the order they run, and the block they make
extern const struct dj_test_case_spec  dj_tests_cli_sweep[];
extern const struct dj_test_block_spec dj_tests_cli_sweep_block;


#endif  // DJINTERP_TOOLS_CLI_C_CLI_SWEEP_TESTS_H
