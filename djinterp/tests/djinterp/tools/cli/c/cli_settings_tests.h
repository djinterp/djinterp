/*******************************************************************************
* djinterp [tools]                                          cli_settings_tests.h
*
* The suite of the command-line kit's settings (cli_settings.c): the
* settings a command line gives taken in each of their forms, and nothing
* else - never past `--`, never an option's value; those it names badly,
* each a usage error; the user's settings file, its failing statements said
* by their lines and the rest read on; the environment under both prefixes,
* the program's winning; the file's sections, and the file read as one part;
* an unknown djin, told each way `cli.unknown_djin` names; what the kit
* reads, each source standing where the pattern puts it; a privileged run,
* the caller's sources refused or trusted; and the parser's hook, reading
* settings where the parse reads options - a response file's, an
* abbreviated option's value, a plugin command's arguments left to it.
*   Each case table runs a program the section's fixture makes, a fresh one
* for each case, the run's settings let go of between them, and compares the
* status it exits with and all it writes. The cases run with the user's
* settings in a scratch directory of their own, so that a real one is never
* read.
*
* HOW TO USE
* ----------
*   The kit's C suite runs each section through dj_tests_cli_settings_block;
* each section can be run alone, as a dj_test_case_spec's function.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A section takes no
* arguments, and reads nothing from the environment it does not set and unset
* itself.
*
* CONFIGURATION
* -------------
*   D_TESTING 1 and the option core (RE_STD_HAS_INT64) give the suite its
* sections; without either it has none. D_CFG_CLI_PLUGIN_VARIABLE,
* D_CFG_CLI_PRIVILEGED_REFUSE and D_CFG_CLI_PRIVILEGED_OPTION decide which
* plugin settings' cases run.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_settings_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_SETTINGS_TESTS_H
#define DJINTERP_TOOLS_CLI_C_CLI_SETTINGS_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs


/**
 * @brief Tests the settings taken.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_taken(void);

/**
 * @brief Tests the settings refused.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_refused(void);

/**
 * @brief Tests the user's file.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_file(void);

/**
 * @brief Tests the environment.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_environment(void);

/**
 * @brief Tests the shared file.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_shared(void);

/**
 * @brief Tests the file's sections.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_sections(void);

/**
 * @brief Tests an unknown djin.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_unknown_djin(void);

/**
 * @brief Tests what the kit reads.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_reads(void);

/**
 * @brief Tests a privileged run.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_privileged(void);

/**
 * @brief Tests the parser's hook.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_settings_hooked(void);

// the suite's sections, in the order they run, and the block they make;
// none where the option core is not built, or outside testing (D_TESTING)
extern const struct dj_test_case_spec  dj_tests_cli_settings[];
extern const struct dj_test_block_spec dj_tests_cli_settings_block;


#endif  // DJINTERP_TOOLS_CLI_C_CLI_SETTINGS_TESTS_H
