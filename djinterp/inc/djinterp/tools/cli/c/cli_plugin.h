/*******************************************************************************
* djinterp [tools]                                                  cli_plugin.h
*
* A program's commands that live in modules of their own: its window, loaded
* only when asked for (GRAMMAR.html, section 7).
*   THE INTERFACE. A program and a module it loads meet at two structures
* and one function, all C: the module exports `d_cli_plugin_entry`, which
* returns its dj_cli_plugin - the ABI it was built to, the program and version
* it belongs to, its name and summary, and the function that runs it - and
* the program calls that function with a dj_cli_plugin_host - itself, as the
* module should present it - and the arguments after the command's name.
* Nothing else crosses: each side has its own heap, its own C runtime where
* the platform gives each module one, and its own copy of whatever library
* both link, so a module built with another toolchain's runtime still runs,
* and the program exports nothing. D_CLI_PLUGIN defines the entry point.
*   FINDING ONE. The module of command NAME of program PROGRAM is the file
* `PROGRAM-NAME` with the platform's suffix (D_ENV_CLI_MODULE_SUFFIX), looked
* for in the directories the program was told of at run time
* (d_cli_program_set_plugin_path), then in those PROGRAM_PLUGIN_PATH lists -
* the program's name upper-cased, each `-` an `_` - unless the build reads
* no such variable (D_CFG_CLI_PLUGIN_VARIABLE), then in the build's own
* (D_CFG_CLI_PLUGIN_SEARCH): by default the program's own directory, then
* `../lib/PROGRAM/` from it. A program whose file carries a tag after its
* name - `bitwisedom-linux64`, as a build's bin/ directory names it, so that
* every platform's builds can share one - looks in each first for the
* module with the same tag, `bitwisedom-gui-linux64.so`.
*   LOADING ONE. A module whose ABI is another, or that belongs to another
* program, is refused. One that belongs to another version of this program
* is refused too, by name and with both versions, unless the build
* (D_CFG_CLI_PLUGIN_STRICT_VERSION) or the program's setting for the run
* (d_cli_program_set_plugin_versions) says to load it, with a warning that
* names both. A module loaded stays loaded until the process ends: what it
* started - a window system's or a GPU driver's threads - may outlive its
* run.
*   A PRIVILEGED RUN. A program run with privileges its caller lacks - set-
* user-ID, set-group-ID or given capabilities - does not let its caller
* choose the code it loads: the plugin settings refuse the user's file, the
* environment and the command line, whatever D_CFG_CLI_PLUGIN_VARIABLE says,
* unless the build (D_CFG_CLI_PRIVILEGED_REFUSE) or the program
* (d_cli_program_set_plugin_privileged) trusts the caller, which the run
* then says.
*   ITS PROGRAM. A module reads its arguments with its own parser and the
* same kit: d_cli_program_init_plugin names its program as the host's and
* takes the host's verbosity and colour, so that `bitwisedom -v gui` is
* verbose in the window too, and `bitwisedom gui --help` is the window's help.
* It keeps the host, so that `bitwisedom gui --version -v` names the
* program's file and the module's; and a host's `--version -v` says where
* each of its modules would be loaded from. A host that reads response files
* has read them before the module is run, so the module's help says `@FILE`,
* as every page of the program's does, and its parser does not read them
* again.
*
* HOW TO USE
* ----------
*   A program declares a command that is a module with d_cli_program_add_plugin;
* the run finds, loads, checks and runs it. A module defines its entry point
* with D_CLI_PLUGIN, and makes its own program from the host with
* d_cli_program_init_plugin.
*
* OPTIONS
* -------
*   `cli.plugin_search`, the root's `plugin_path` and
* `cli.plugin_strict_version`, from the user's file, the environment and the
* command line (cli_settings.h); a program's own path
* (d_cli_program_set_plugin_path), its say on versions, and its say on a
* privileged run, `cli.privileged_refuse`, which only the program sets in
* such a run.
*
* CONFIGURATION
* -------------
*   The D_CFG_CLI_PLUGIN* and D_CFG_CLI_PRIVILEGED_* knobs of cfg_cli.h (1.6):
* D_CFG_CLI_PLUGINS 0 removes the loader; the others are the settings' defaults,
* whether the caller may choose where modules come from, what a privileged run
* does, and whether the program may choose.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/cli/c/cli_plugin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE INTERFACE
    -------------
    1.  Versions and names
         1.  D_CLI_PLUGIN_ABI
         2.  D_CLI_PLUGIN_ENTRY_NAME
    2.  Records
         1.  dj_cli_plugin_host
         2.  D_CLI_PLUGIN_HOST_FIRST_SIZE
         3.  dj_cli_plugin_run_fn
         4.  dj_cli_plugin
         5.  dj_cli_plugin_entry_fn
    3.  The entry point
         1.  D_CLI_PLUGIN
2.  THE PROGRAM'S FILE
    ------------------
    1.  d_cli_executable_path
3.  MODULES
    -------
    1.  Records
         1.  dj_cli_module
         2.  D_CLI_MODULE_INIT
         3.  dj_cli_plugin_versions
         4.  dj_cli_plugin_privileged
    2.  Finding
         1.  d_cli_plugin_find
         2.  d_cli_plugin_find_with
    3.  Loading
         1.  d_cli_module_load
         2.  d_cli_module_unload
4.  IN A PROGRAM
    ------------
    1.  The host's side
         1.  d_cli_program_add_plugin
         2.  d_cli_program_set_plugin_path
         3.  d_cli_program_set_plugin_versions
         4.  d_cli_program_set_plugin_privileged
    2.  The module's side
         1.  d_cli_program_init_plugin
*/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_PLUGIN_H
#define DJINTERP_TOOLS_CLI_C_CLI_PLUGIN_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // offsetof, size_t
// djinterp
#include "../../../c/djinterp.h"                         // framework root
#include "../../../config/tools/cli/cfg_cli.h"           // D_INTERNAL_CLI_*
#include "../../../env/c/env_vendor_attributes.h"        // D_EXPORT
#include "../../../modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser,
                                                         // dj_arg_command,
                                                         // dj_arg_buffer
#include "./cli_program.h"                               // dj_cli_program
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"          // uint32_t


//==============================================================================
// 1.  THE INTERFACE
//==============================================================================

// 1.1    Versions and names
//------------------------------------------------------------------------------
// 1.1.1
// D_CLI_PLUGIN_ABI
//   constant: the version of the two records below. A record only grows, its
// `size` saying how far, and a change to a field that is there is a new ABI.
#define D_CLI_PLUGIN_ABI        1u

// 1.1.2
// D_CLI_PLUGIN_ENTRY_NAME
//   constant: the name a module exports its entry point by.
#define D_CLI_PLUGIN_ENTRY_NAME "d_cli_plugin_entry"

// 1.2    Records
//------------------------------------------------------------------------------
// 1.2.1
// dj_cli_plugin_host
//   struct: the program that runs a module, as the module should present
// it: its name and version, as diagnostics and `--version` say them; the
// words its usage lines begin with, `bitwisedom gui`; its own file and the
// module's, or NULL where unknown; the verbosity and the dj_cli_colour mode
// the program's own options gave; and the program's flags that shape how it
// reads and what it writes - D_CLI_PROGRAM_PARSER_HELP,
// D_CLI_PROGRAM_PLAIN_ERRORS, D_CLI_PROGRAM_ABBREVIATIONS and
// D_CLI_PROGRAM_EDITS_TO_OUTPUT - so that the module's program reads and
// writes as the program does. Every string
// outlives the run. `flags` came after the record's first size
// (D_CLI_PLUGIN_HOST_FIRST_SIZE): a record of that size is read without it.
struct dj_cli_plugin_host
{
    uint32_t    abi;
    uint32_t    size;
    const char* program;
    const char* version;
    const char* command;
    const char* executable;
    const char* module;
    int         verbosity;
    int         colour;
    uint32_t    flags;
};

// 1.2.2
// D_CLI_PLUGIN_HOST_FIRST_SIZE
//   constant: the host record's size as ABI 1 first made it, before
// `flags`: the least a module's program accepts.
#define D_CLI_PLUGIN_HOST_FIRST_SIZE                                           \
    offsetof(struct dj_cli_plugin_host,                                        \
             flags)

// 1.2.3
// dj_cli_plugin_run_fn
//   type: a module's work: given the host and the arguments after the
// command's name - `_argv[0]` the host's `command`, `_argv[_argc]` NULL -
// it returns the status the program exits with (GRAMMAR.html, section 8).
typedef int (*dj_cli_plugin_run_fn)(const struct dj_cli_plugin_host* _host,
                                    int                             _argc,
                                    const char* const*              _argv);

// 1.2.4
// dj_cli_plugin
//   struct: what a module says of itself: the ABI it was built to and the
// record's size; the program and the version it belongs to; the command it
// is, `gui`, and a line saying what it does; and its work.
struct dj_cli_plugin
{
    uint32_t            abi;
    uint32_t            size;
    const char*         program;
    const char*         version;
    const char*         name;
    const char*         summary;
    dj_cli_plugin_run_fn run;
};

// 1.2.5
// dj_cli_plugin_entry_fn
//   type: a module's entry point, D_CLI_PLUGIN_ENTRY_NAME: its dj_cli_plugin,
// which lives as long as the module.
typedef const struct dj_cli_plugin* (*dj_cli_plugin_entry_fn)(void);

// 1.3    The entry point
//------------------------------------------------------------------------------
// 1.3.1
// D_CLI_PLUGIN
//   macro: defines a module's entry point, exported with C linkage, in
// exactly one of its units: the program and version it belongs to, its
// command's name and summary, all string literals, and its
// dj_cli_plugin_run_fn.
#define D_CLI_PLUGIN(program,                                                  \
                     version,                                                  \
                     name,                                                     \
                     summary,                                                  \
                     run)                                                      \
    D_EXTERN_C D_EXPORT const struct dj_cli_plugin*                            \
        d_cli_plugin_entry(void);                                              \
                                                                               \
    D_EXTERN_C D_EXPORT const struct dj_cli_plugin*                            \
    d_cli_plugin_entry(void)                                                   \
    {                                                                          \
        static const struct dj_cli_plugin plugin =                             \
        {                                                                      \
            D_CLI_PLUGIN_ABI,                                                  \
            sizeof(struct dj_cli_plugin),                                      \
            (program),                                                         \
            (version),                                                         \
            (name),                                                            \
            (summary),                                                         \
            (run)                                                              \
        };                                                                     \
                                                                               \
        return &plugin;                                                        \
    }

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  THE PROGRAM'S FILE
//==============================================================================

// 2.1    d_cli_executable_path
//------------------------------------------------------------------------------
/**
 * @brief Finds the file the running program was started from.
 *
 * @note Asked of the system as D_ENV_CLI_EXECUTABLE says - the process file
 *       system's link, Windows' module name, macOS's dyld, FreeBSD's sysctl,
 *       Solaris' getexecname - and, where the system cannot say, worked out
 *       from `_argv0`: made absolute where it names a directory, and looked
 *       for along PATH where it does not.
 *
 * @param[in]  _argv0  the program's `argv[0]`, for the fallback; may be
 *                     NULL.
 * @param[out] _path   receives the absolute path in UTF-8, to be freed with
 *                     d_cli_free; NULL on failure.
 * @return 0 when found, or an errno value: EINVAL for a NULL `_path`,
 *         ENOENT when no way of asking found it, ENOMEM.
 */
D_CLI_API
int
d_cli_executable_path(
    const char* _argv0,
    char**      _path
);


//==============================================================================
// 3.  MODULES
//==============================================================================

// 3.1    Records
//------------------------------------------------------------------------------
// 3.1.1
// dj_cli_module
//   struct: a module loaded, or none: the system's handle, the module's
// dj_cli_plugin, and the file it was loaded from, owned.
struct dj_cli_module
{
    void*                      handle;
    const struct dj_cli_plugin* plugin;
    char*                      path;
};

// 3.1.2
// D_CLI_MODULE_INIT
//   constant: the initializer of a dj_cli_module that holds no module.
#define D_CLI_MODULE_INIT { NULL, NULL, NULL }

// 3.1.3
// dj_cli_plugin_versions
//   enum: what a program does with a module that belongs to another version
// of it: what the build says (D_CFG_CLI_PLUGIN_STRICT_VERSION); refuse it;
// or load it, with a warning naming both versions. A module of another ABI
// is refused whatever this says.
enum dj_cli_plugin_versions
{
    D_CLI_PLUGIN_VERSIONS_DEFAULT = 0,
    D_CLI_PLUGIN_VERSIONS_REFUSE  = 1,
    D_CLI_PLUGIN_VERSIONS_WARN    = 2
};

// 3.1.4
// dj_cli_plugin_privileged
//   enum: what a run with privileges its caller lacks does with the plugin
// settings the caller could give - what the build says
// (D_CFG_CLI_PRIVILEGED_REFUSE); refuse them; or take them, which the run
// says. An ordinary run is never changed.
enum dj_cli_plugin_privileged
{
    D_CLI_PLUGIN_PRIVILEGED_DEFAULT = 0,
    D_CLI_PLUGIN_PRIVILEGED_REFUSE  = 1,
    D_CLI_PLUGIN_PRIVILEGED_TRUST   = 2
};

// 3.2    Finding
//------------------------------------------------------------------------------
// 3.2.1
// d_cli_plugin_find
/**
 * @brief Finds the module of a program's command.
 *
 * @note In each directory, the module named with the tag the program's
 *       file carries after the program's name - `bitwisedom-linux64`'s
 *       `-linux64`, less `.exe` on Windows - is taken before the one named
 *       without it.
 *
 * @param[in]     _program     the program's name, `bitwisedom`.
 * @param[in]     _name        the command's, `gui`.
 * @param[in]     _executable  the program's own file, as
 *                             d_cli_executable_path finds it; NULL leaves
 *                             only PROGRAM_PLUGIN_PATH to search.
 * @param[in,out] _found       the module's path is appended to it when
 *                             found.
 * @param[in,out] _searched    each directory searched is appended to it, a
 *                             line each, so a refusal can say where it
 *                             looked; may be NULL.
 * @return D_ARG_OK when found; D_ARG_ERROR_FILE when no directory held it;
 *         D_ARG_ERROR_OUT_OF_MEMORY; D_ARG_ERROR_BAD_ARGUMENT for a NULL
 *         name or buffer.
 */
D_CLI_API
int
d_cli_plugin_find(
    const char*           _program,
    const char*           _name,
    const char*           _executable,
    struct dj_arg_buffer* _found,
    struct dj_arg_buffer* _searched
);

// 3.2.2
// d_cli_plugin_find_with
/**
 * @brief Finds the module of a program's command, looking first in the
 *        directories a run was told of; d_cli_plugin_find is this with
 *        none.
 *
 * @note The order is `_path`'s directories, then PROGRAM_PLUGIN_PATH's
 *       (where the build reads it, D_CFG_CLI_PLUGIN_VARIABLE), then the
 *       build's (D_CFG_CLI_PLUGIN_SEARCH), each with `$ORIGIN` and
 *       `$PROGRAM` written out; a directory of the build's that needs
 *       `$ORIGIN` is passed over when `_executable` is NULL. A directory
 *       named at run time keeps its separators as given.
 *
 * @param[in]     _program     the program's name, `bitwisedom`.
 * @param[in]     _name        the command's, `gui`.
 * @param[in]     _executable  the program's own file, or NULL.
 * @param[in]     _path        directories to look in first, separated as
 *                             PATH separates them; NULL or empty for none.
 * @param[in,out] _found       the module's path is appended to it when
 *                             found.
 * @param[in,out] _searched    each directory searched is appended to it, a
 *                             line each; may be NULL.
 * @return as d_cli_plugin_find.
 */
D_CLI_API
int
d_cli_plugin_find_with(
    const char*           _program,
    const char*           _name,
    const char*           _executable,
    const char*           _path,
    struct dj_arg_buffer* _found,
    struct dj_arg_buffer* _searched
);

// 3.3    Loading
//------------------------------------------------------------------------------
// 3.3.1
// d_cli_module_load
/**
 * @brief Loads a module, and checks it belongs to the program loading it.
 *
 * @note The module is opened with every symbol resolved at once, and its
 *       own symbols kept to itself; its entry point is called, and its
 *       record checked: its ABI is D_CLI_PLUGIN_ABI and its size at least
 *       the record's, and its program and version are those given. A module
 *       refused is unloaded again.
 *
 * @param[out]    _module   receives the module; none on failure.
 * @param[in]     _path     the module's file, in UTF-8.
 * @param[in]     _program  the program it must belong to.
 * @param[in]     _version  the version it must belong to; NULL accepts any.
 * @param[in,out] _why      on failure, why, as a message's words, is
 *                          appended to it; may be NULL.
 * @return D_ARG_OK when loaded; D_ARG_ERROR_FILE when it could not be
 *         opened or has no entry point; D_ARG_ERROR_INVALID when its record
 *         is refused; D_ARG_ERROR_UNSUPPORTED where the kit has no plugin
 *         loader; D_ARG_ERROR_OUT_OF_MEMORY; D_ARG_ERROR_BAD_ARGUMENT for a
 *         NULL module, path or program.
 */
D_CLI_API
int
d_cli_module_load(
    struct dj_cli_module* _module,
    const char*           _path,
    const char*           _program,
    const char*           _version,
    struct dj_arg_buffer* _why
);

// 3.3.2
// d_cli_module_unload
/**
 * @brief Unloads a module.
 *
 * @warning Whatever the module started that outlives its run - threads, a
 *          handler registered with the C runtime - then runs code that is
 *          gone. A program does not unload a window's module; a test of the
 *          loader does.
 *
 * @param[in,out] _module  the module; none, or NULL, is ignored.
 * @post   `_module` is none; the module's record and code are invalid.
 */
D_CLI_API
void
d_cli_module_unload(
    struct dj_cli_module* _module
);


//==============================================================================
// 4.  IN A PROGRAM
//==============================================================================

// 4.1    The host's side
//------------------------------------------------------------------------------
// 4.1.1
// d_cli_program_add_plugin
/**
 * @brief Adds a command whose work is a module's: `bitwisedom gui`.
 *
 * @note The command takes every argument after its name as it is - its own
 *       `--help` included - and its work finds the module
 *       (d_cli_plugin_find), loads it, and runs it with a dj_cli_plugin_host
 *       made from the program, returning the module's status. A module not
 *       found, or refused, is reported - where it looked, or why - and is
 *       D_CLI_EXIT_TROUBLE; so is the command where the kit has no plugin
 *       loader, which says so. The program's `--version --verbose` says
 *       where the module would be loaded from: `gui module: PATH`, or `gui
 *       module: not installed`. Where it looks, and whether it takes a
 *       module of another version, are the build's unless the program's
 *       settings below say otherwise.
 *
 * @param[in,out] _program      the program.
 * @param[in,out] _parent       the command to add it under; NULL for the
 *                              root.
 * @param[in]     _name         the command's name, and the second half of
 *                              the module's: `gui`.
 * @param[in]     _description  what it does, as the command list shows it.
 * @return the command; NULL on failure, as d_cli_program_add_command.
 */
D_CLI_API
struct dj_arg_command*
d_cli_program_add_plugin(
    struct dj_cli_program* _program,
    struct dj_arg_command* _parent,
    const char*            _name,
    const char*            _description
);

// 4.1.2
// d_cli_program_set_plugin_path
/**
 * @brief Gives a program, for its runs, directories to look for its modules
 *        in before any other: what a run-time option names.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _path     the directories, separated as PATH separates
 *                          them, copied; NULL or empty for none.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY, the setting left as it was
 *         and the want kept in the program's `status`, so that its runs
 *         end in trouble and say why; D_ARG_ERROR_BAD_ARGUMENT for a NULL
 *         program.
 */
D_CLI_API
int
d_cli_program_set_plugin_path(
    struct dj_cli_program* _program,
    const char*            _path
);

// 4.1.3
// d_cli_program_set_plugin_versions
/**
 * @brief Says, for a program's runs, what it does with a module that
 *        belongs to another version of it: what a run-time option names.
 *
 * @param[in,out] _program   the program; NULL is ignored.
 * @param[in]     _versions  a dj_cli_plugin_versions; any other value is
 *                           D_CLI_PLUGIN_VERSIONS_DEFAULT, the build's.
 */
D_CLI_API
void
d_cli_program_set_plugin_versions(
    struct dj_cli_program* _program,
    int                    _versions
);

// 4.1.4
// d_cli_program_set_plugin_privileged
/**
 * @brief Says what a run with privileges its caller lacks does with the
 *        plugin settings its caller could give: `cli.privileged_refuse`,
 *        bound as the program's own, which no caller can change in such a
 *        run.
 *
 * @note It is read when the kit's settings are first made, at the
 *       program's first parse, so it must come before; after, it is
 *       refused. A build without the setting (D_CFG_CLI_PRIVILEGED_OPTION
 *       0) refuses any say but the build's.
 *
 * @param[in,out] _program    the program; NULL is refused.
 * @param[in]     _privileged a dj_cli_plugin_privileged; any other value is
 *                            D_CLI_PLUGIN_PRIVILEGED_DEFAULT, the build's.
 * @return true when the say will be followed; false when it came too late,
 *         or this build does not take it.
 */
D_CLI_API
bool
d_cli_program_set_plugin_privileged(
    struct dj_cli_program* _program,
    int                    _privileged
);

// 4.2    The module's side
//------------------------------------------------------------------------------
// 4.2.1
// d_cli_program_init_plugin
/**
 * @brief Makes a module's program: d_cli_program_init, named and versioned
 *        as the host, starting from its verbosity, colouring as its
 *        `--color` asked unless the module's own arguments ask otherwise,
 *        and reading and writing as it does: the host's
 *        D_CLI_PROGRAM_PARSER_HELP, D_CLI_PROGRAM_PLAIN_ERRORS,
 *        D_CLI_PROGRAM_ABBREVIATIONS and D_CLI_PROGRAM_EDITS_TO_OUTPUT
 *        joined to `_flags`; and the host's D_CLI_PROGRAM_RESPONSE_FILES,
 *        so that its help says `@FILE` - the host read them - while its
 *        parser reads none again.
 *
 * @note The parser should be made with the host's `command` as its name,
 *       so that the module's usage lines read `Usage: bitwisedom gui ...`.
 *       The program keeps `_host`, whose `executable` and `module` its
 *       `--version --verbose` names: it is the host's for the run, and the
 *       program lives within it.
 *
 * @param[out]    _program  the program to make.
 * @param[in,out] _parser   the parser, made and empty.
 * @param[in]     _host     the host the module was run by; kept.
 * @param[in]     _flags    D_CLI_PROGRAM_* flags.
 * @return as d_cli_program_init; D_ARG_ERROR_BAD_ARGUMENT for a NULL host
 *         too, or one of another ABI or smaller than
 *         D_CLI_PLUGIN_HOST_FIRST_SIZE.
 */
D_CLI_API
int
d_cli_program_init_plugin(
    struct dj_cli_program*           _program,
    struct dj_arg_parser*            _parser,
    const struct dj_cli_plugin_host* _host,
    uint32_t                         _flags
);

D_EXTERN_C_END


#endif  // DJINTERP_TOOLS_CLI_C_CLI_PLUGIN_H
