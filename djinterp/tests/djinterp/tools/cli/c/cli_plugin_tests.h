/*******************************************************************************
* djinterp [tools]                                            cli_plugin_tests.h
*
* The suite of the command-line kit's plugins (cli_plugin.c): the program's
* own file; finding a command's module along PROGRAM_PLUGIN_PATH, beside the
* program and in ../lib/PROGRAM, by the tag the program's file carries
* first; loading one and refusing one that is another program's, another
* version's or another interface's, or no module of the interface at all,
* and saying why; directories a run names, looked in first; a module of
* another version loaded with a warning where the program is told to take
* one; a program running its commands' modules, the host's
* record and the arguments handed over, and a module that is a program of
* its own through the kit; what `--version --verbose` says of a program's
* modules; the module's side, made from the host; and every call given
* nothing.
*   The modules are the probes cli_tests_probe.c builds, `prog-KIND`, in the
* directory the runner is given, or its own.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_plugin_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_PLUGIN_TESTS_H
#define DJINTERP_TOOLS_CLI_C_CLI_PLUGIN_TESTS_H 1

// std
#include <stdbool.h>                   // bool
#include <stddef.h>                    // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs


// the modules
/**
 * @brief Says where the probe modules were built.
 *
 * @note The runner says it before the first section.
 *
 * @param[in] _directory  the directory, or NULL for the runner's own.
 */
void
d_tests_cli_plugin_modules(
    const char* _directory
);

/**
 * @brief Tests finding the program's own file.
 *
 * @note The runner's file: there, a regular file, named by an absolute path;
 *       EINVAL when there is nowhere to put it.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_executable(void);

/**
 * @brief Tests finding modules.
 *
 * @note The scratch directory's modules, found by the list, then by the
 *       program's own file.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_finding(void);

/**
 * @brief Tests loading modules.
 *
 * @note PROBE taken, at its version and at any; the refused probes; then a file
 *       that is no module and one that is not there, each with the system's
 *       words.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_loading(void);

/**
 * @brief Tests running modules.
 *
 * @note PROBE run three ways; each refused probe through the host; a command
 *       whose module was never built; and PROBE through STYLED, given the flags
 *       that shape what is read and written.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_running(void);

/**
 * @brief Tests a module that is a program of its own.
 *
 * @note KIT's work, its note at the host's `-v`, its help, its failures in the
 *       host's colour, and its version, plain and with its build - `-v` its
 *       own, or the host's; through STYLED, a failure without its word, help in
 *       the parser's layout and a prefix taken for a long name, as the host has
 *       them; and through RESPONDING, `@FILE` in its help and its files read by
 *       the host.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_kit(void);

/**
 * @brief Tests the host's version lines.
 *
 * @note HOST's `--version`, the line alone; and its `--version --verbose`, with
 *       the modules' directory along PROG_PLUGIN_PATH.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_version(void);

/**
 * @brief Tests what a module takes from its host.
 *
 * @note The host's verbosity is where `-v` counts from, and `-q` still
 *       silences; its colour holds until the module's own `--color`; a host
 *       that is not one is refused; and the host's flags that shape what is
 *       written are the module's too, where its record has them.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_module_side(void);

/**
 * @brief Tests the settings a program is told for its runs.
 *
 * @note What a program is told for its runs, over what the build says: the
 *       versions it takes, and where it looks first.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_settings(void);

/**
 * @brief Tests every call given nothing.
 *
 * @note A status, NULL or nothing for every pointer the calls need and were not
 *       given.
 *
 * @return whether every check held.
 */
bool
d_tests_cli_plugin_nulls(void);

// the suite's sections, in the order they run, and the block they make
extern const struct dj_test_case_spec  dj_tests_cli_plugin[];
extern const struct dj_test_block_spec dj_tests_cli_plugin_block;


#endif  // DJINTERP_TOOLS_CLI_C_CLI_PLUGIN_TESTS_H
