/*******************************************************************************
* djinterp [tools]                                                 cli_program.h
*
* A command-line program as the kit runs it: the grammar's conventions over
* the argument parser.
*   A dj_cli_program holds a parser the caller made, and gives it what every
* djinterp program has (GRAMMAR.html, section 6): `-h` and `--help`,
* `--version`, `-q`, `-v` and `--color`; for a program with commands, the
* `help` and `completion` commands; the kit's layout of help; an option given
* twice taking its last value (R8); `/?` on Windows (R10) and no other `/`
* option; and failure messages in the GNU shape, one line and a pointer to
* help, on standard error. The program then adds its own commands, each with
* the function that does its work, and its own options, through the parser.
*   RUNNING. d_cli_program_run parses main's arguments - the true command
* line on Windows, whatever the code page - ends a parse that asked for
* help, a version or a completion script, or that failed, with what it asked
* for and the right exit status, and otherwise calls the function of the
* command the arguments reached, whose status the program exits with. A
* program of one command, or a plugin, gives the root a function of its own,
* or calls d_cli_program_parse and goes on itself.
*   EXIT STATUS (GRAMMAR.html, section 8). 0 done, 1 done and the answer is
* no, 2 trouble. Help, a version and a completion script are 0; every error
* the parser reports, whatever CLI11's code for it, is 2.
*   THE VERSION. `--version` prints `PROGRAM VERSION`; with `-v`, before it
* or after, the build follows, a `KEY: VALUE` line each (GRAMMAR.html, section
* 6): the program's file - and, in a module's program, the module's -
* and where each command that is a module would load it from; how the
* program was built, as d_cli_program_set_build was told (D_CLI_BUILD_INIT);
* lines of the program's own (d_cli_program_add_build); and how the kit
* itself was built.
*   DIAGNOSTICS. `PROGRAM: error: MESSAGE`, `FILE:LINE:COLUMN: warning:
* MESSAGE`, coloured as GCC colours them where colour is wanted; `-q` keeps
* only errors, and `-v` lets notes of a level at or below its count through.
*
* HOW TO USE
* ----------
*   Make a parser and a program over it with d_cli_program_init, add the
* program's commands with d_cli_program_add_command, each with its work, and its
* options through the parser; then return d_cli_program_run's status from main.
* Release the program before the parser.
*
* OPTIONS
* -------
*   The program's flags at d_cli_program_init: D_CLI_PROGRAM_COMMANDS,
* _RESPONSE_FILES, _ABBREVIATIONS, _PARSER_HELP, _PLAIN_ERRORS and
* _EDITS_TO_OUTPUT. At run time, the standard options, `-h`, `--help`,
* `--version`, `-q`, `-v` and `--color`, and the run's settings
* (cli_settings.h).
*
* CONFIGURATION
* -------------
*   cfg_cli.h's knobs, D_CFG_CLI_ALL among them; how the program was built, for
* `--version -v`, from D_CLI_BUILD_INIT and d_cli_program_set_build.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/cli/c/cli_program.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Exit statuses
         1.  D_CLI_EXIT_OK
         2.  D_CLI_EXIT_NO
         3.  D_CLI_EXIT_TROUBLE
    2.  Severities
         1.  dj_cli_severity
    3.  Program flags
         1.  D_CLI_PROGRAM_COMMANDS
         2.  D_CLI_PROGRAM_RESPONSE_FILES
         3.  D_CLI_PROGRAM_PARSER_HELP
         4.  D_CLI_PROGRAM_PLAIN_ERRORS
         5.  D_CLI_PROGRAM_ABBREVIATIONS
         6.  D_CLI_PROGRAM_EDITS_TO_OUTPUT
    4.  Callbacks
         1.  dj_cli_command_fn
         2.  dj_cli_help_json_fn
2.  RECORDS
    -------
    1.  A command's work
         1.  dj_cli_handler
    2.  A build
         1.  dj_cli_build
         2.  D_CLI_BUILD_INIT
    3.  The program
         1.  dj_cli_program
    4.  A watched output
         1.  dj_cli_watch
3.  LIFETIME
    --------
    1.  Making and releasing
         1.  d_cli_program_init
         2.  d_cli_program_release
4.  COMMANDS
    --------
    1.  Adding
         1.  d_cli_program_add_command
         2.  d_cli_program_set_main
5.  RUNNING
    -------
    1.  Parsing
         1.  d_cli_program_parse
    2.  Dispatching
         1.  d_cli_program_dispatch
         2.  d_cli_program_run
    3.  What the parse reached
         1.  d_cli_program_command
6.  SETTINGS AND QUERIES
    --------------------
    1.  Output
         1.  d_cli_program_set_output
         2.  d_cli_program_watched
    2.  The standard options' values
         1.  d_cli_program_verbosity
         2.  d_cli_program_colour
    3.  Names
         1.  d_cli_command_path
    4.  The build
         1.  d_cli_program_set_build
         2.  d_cli_program_add_build
         3.  d_cli_kit_build
7.  DIAGNOSTICS
    -----------
    1.  Reports
         1.  d_cli_report
             d_cli_report_at
         2.  d_cli_vreport
         3.  d_cli_note
    2.  Reports that end a command
         1.  d_cli_usage_error
         2.  d_cli_file_error
         3.  d_cli_output_error
*/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_PROGRAM_H
#define DJINTERP_TOOLS_CLI_C_CLI_PROGRAM_H 1

// std
#include <stdarg.h>   // va_list
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"                         // framework root
#include "../../../c/util/sink_common.h"                 // dj_pack_sink
#include "../../../config/tools/cli/cfg_cli.h"           // D_INTERNAL_CLI_*
#include "../../../env/c/env_vendor_attributes.h"        // D_FORMAT_PRINTF
#include "../../../modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser,
                                                         // dj_arg_command
#include "./cli_io.h"                                    // dj_cli_stream,
                                                         // dj_cli_colour
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"          // uint32_t


// forward declarations
struct dj_cli_json;         // the description's writer (cli_help.h)
struct dj_cli_plugin_host;  // a plugin's host (cli_plugin.h)
struct dj_cli_program;      // the program (2.3)


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Exit statuses
//------------------------------------------------------------------------------
// 1.1.1
// D_CLI_EXIT_OK
//   constant: done - it did what was asked, and the answer, if one was
// asked, is yes.
#define D_CLI_EXIT_OK      0

// 1.1.2
// D_CLI_EXIT_NO
//   constant: done, and the answer is no - a sheet with errors, an input a
// grammar refuses, two runs that differ. A command that answers nothing
// never returns it.
#define D_CLI_EXIT_NO      1

// 1.1.3
// D_CLI_EXIT_TROUBLE
//   constant: it could not do what was asked - the command line, a file, a
// document that is not one, a missing plugin, the program itself.
#define D_CLI_EXIT_TROUBLE 2

// 1.2    Severities
//------------------------------------------------------------------------------
// 1.2.1
// dj_cli_severity
//   enum: what a diagnostic is, as it names itself: `error`, `warning` or
// `note`. `-q` keeps only errors.
enum dj_cli_severity
{
    D_CLI_SEVERITY_ERROR   = 0,
    D_CLI_SEVERITY_WARNING = 1,
    D_CLI_SEVERITY_NOTE    = 2
};

// 1.3    Program flags
//------------------------------------------------------------------------------
// 1.3.1
// D_CLI_PROGRAM_COMMANDS
//   flag: the program has commands: the kit adds `help` and `completion` to
// them at the first parse, and a run that names none is a usage error.
#define D_CLI_PROGRAM_COMMANDS        (1u << 0)

// 1.3.2
// D_CLI_PROGRAM_RESPONSE_FILES
//   flag: the program reads response files, `@FILE` (R14), split as the
// platform's tools split them, and every page of its help says so (ruling
// cli-taken 84): in the kit's layout, `@FILE` among the program's own
// options - the root's Options, before help and version; a command's Global
// options, after them; the Options of a command that takes none from above
// - and a module's pages too, its host having read them; in the parser's
// own (D_CLI_PROGRAM_PARSER_HELP), last among a page's OPTIONS, laid out as
// an option is. Off unless asked for.
#define D_CLI_PROGRAM_RESPONSE_FILES  (1u << 1)

// 1.3.3
// D_CLI_PROGRAM_PARSER_HELP
//   flag: help in the argument parser's own layout, as CLI11 lays it out,
// not the kit's GNU layout (GRAMMAR.html, section 6). djinterp's own programs
// leave it off (ruling 9). A build without the kit's layout,
// D_CFG_CLI_FORMATTER 0, gives every program the parser's.
#define D_CLI_PROGRAM_PARSER_HELP     (1u << 2)

// 1.3.4
// D_CLI_PROGRAM_PLAIN_ERRORS
//   flag: an error said without its word, as the GNU coding standards write
// one - `PROGRAM: MESSAGE`, `FILE:LINE:COLUMN: MESSAGE` - a warning and a
// note keeping theirs, as coreutils writes `warning:` (GRAMMAR.html, section
// 8). djinterp's own programs leave it off (ruling 10).
#define D_CLI_PROGRAM_PLAIN_ERRORS    (1u << 3)

// 1.3.5
// D_CLI_PROGRAM_ABBREVIATIONS
//   flag: a unique prefix of a long option's name stands for the name, as
// getopt_long takes one - `--verb` for `--verbose` - and one that several
// names begin is a usage error naming them (d_arg_parser_set_abbreviations).
// djinterp's own programs leave it off (ruling 6; GRAMMAR.html R5): with it,
// a script's abbreviation can stop working when an option is added.
#define D_CLI_PROGRAM_ABBREVIATIONS   (1u << 4)

// 1.3.6
// D_CLI_PROGRAM_EDITS_TO_OUTPUT
//   flag: a command that changes a file writes the result to standard
// output, as sed does, and back where it was read only with `-i` (cli_edit.h;
// GRAMMAR.html, section 8). djinterp's own programs leave it off (ruling 12):
// they write the file back, as `git config` does, `-o` writing elsewhere.
#define D_CLI_PROGRAM_EDITS_TO_OUTPUT (1u << 5)

// 1.4    Callbacks
//------------------------------------------------------------------------------
// 1.4.1
// dj_cli_command_fn
//   type: a command's work, called once the parse has reached the command:
// the program, the command, and the context the command was added with. It
// returns the status the program exits with - D_CLI_EXIT_OK, D_CLI_EXIT_NO
// or D_CLI_EXIT_TROUBLE - having said what went wrong, if anything, through
// the reports of section 7.
typedef int (*dj_cli_command_fn)(struct dj_cli_program* _program,
                                 struct dj_arg_command* _command,
                                 void*                 _context);

// 1.4.2
// dj_cli_help_json_fn
//   type: a program's hook into its description (cli_help.h): the context
// it was set with, the program, and the writer, in the description's object,
// where it writes members of the program's own after the kit's. It returns
// D_ARG_OK, or a status that ends the description with it.
typedef int (*dj_cli_help_json_fn)(void*                        _context,
                                   const struct dj_cli_program* _program,
                                   struct dj_cli_json*          _json);


//==============================================================================
// 2.  RECORDS
//==============================================================================

// 2.1    A command's work
//------------------------------------------------------------------------------
// 2.1.1
// dj_cli_handler
//   struct: the function a command runs, its context, and what frees the
// context with the program; NULL `release` leaves it the caller's.
struct dj_cli_handler
{
    struct dj_arg_command* command;
    dj_cli_command_fn      run;
    void*                 context;
    dj_arg_release_fn      release;
};

// 2.2    A build
//------------------------------------------------------------------------------
// 2.2.1
// dj_cli_build
//   struct: how a unit was built, as `--version --verbose` says it: the
// compiler's name and its version, the language level, the system and the
// machine it was built for, and the build type - `Debug` or `Release`.
// Every string is a literal of the unit's, never copied, or NULL where
// unknown; a version is -1 where unknown.
struct dj_cli_build
{
    const char* compiler;
    int         major;
    int         minor;
    int         patch;
    const char* language;
    const char* system;
    const char* machine;
    const char* type;
};

// D_INTERNAL_CLI_BUILD_COMPILER
//   constant: the compiler the kit is built with, or NULL: the compiler's
// own predefined macros', as env_vendor_attributes takes the compiler
// actually compiling rather than one a build simulates; any other compiler
// the environment layer's (env.h); NULL for a compiler the layer does not
// know.
#if ( defined(__clang__) &&                                                    \
      defined(__apple_build_version__) )
    #define D_INTERNAL_CLI_BUILD_COMPILER "Apple Clang"
#elif defined(__clang__)
    #define D_INTERNAL_CLI_BUILD_COMPILER "Clang"
#elif defined(__GNUC__)
    #define D_INTERNAL_CLI_BUILD_COMPILER "GCC"
#elif defined(_MSC_FULL_VER)
    #define D_INTERNAL_CLI_BUILD_COMPILER "MSVC"
#elif ( defined(D_ENV_COMPILER_NAME) &&                                        \
        !defined(D_ENV_COMPILER_UNKNOWN) )
    #define D_INTERNAL_CLI_BUILD_COMPILER D_ENV_COMPILER_NAME
#else
    #define D_INTERNAL_CLI_BUILD_COMPILER NULL
#endif

// D_INTERNAL_CLI_BUILD_VERSION
//   constant: the compiler's version, as its major, minor and patch - three
// of D_CLI_BUILD_INIT's fields: the compiler's own predefined macros',
// MSVC's `cl`'s own, `19.39.33523`, from _MSC_FULL_VER; any other
// compiler's the environment layer's; -1, -1, -1 where the layer says 0,
// and for a compiler it does not know.
#if defined(__clang__)
    #define D_INTERNAL_CLI_BUILD_VERSION                                       \
        __clang_major__, __clang_minor__, __clang_patchlevel__
#elif defined(__GNUC__)
    #define D_INTERNAL_CLI_BUILD_VERSION                                       \
        __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__
#elif defined(_MSC_FULL_VER)
    #define D_INTERNAL_CLI_BUILD_VERSION                                       \
        (_MSC_FULL_VER / 10000000), ((_MSC_FULL_VER / 100000) % 100),          \
        (_MSC_FULL_VER % 100000)
#elif ( !defined(D_ENV_COMPILER_NAME)    ||                                    \
        defined(D_ENV_COMPILER_UNKNOWN)  ||                                    \
        !defined(D_ENV_COMPILER_MAJOR) )
    #define D_INTERNAL_CLI_BUILD_VERSION  -1, -1, -1
#elif (D_ENV_COMPILER_MAJOR > 0)
    #define D_INTERNAL_CLI_BUILD_VERSION                                       \
        D_ENV_COMPILER_MAJOR, D_ENV_COMPILER_MINOR, D_ENV_COMPILER_PATCHLEVEL
#else
    #define D_INTERNAL_CLI_BUILD_VERSION  -1, -1, -1
#endif

// D_INTERNAL_CLI_BUILD_LANGUAGE
//   constant: the language and level the kit is built as, or NULL.
#if ( (D_ENV_LANG_USING_CPP) &&                                                \
      defined(D_ENV_LANG_CPP_STANDARD_NAME) )
    #define D_INTERNAL_CLI_BUILD_LANGUAGE D_ENV_LANG_CPP_STANDARD_NAME
#elif ( (!D_ENV_LANG_USING_CPP) &&                                             \
        defined(D_ENV_LANG_C_STANDARD_NAME) )
    #define D_INTERNAL_CLI_BUILD_LANGUAGE D_ENV_LANG_C_STANDARD_NAME
#else
    #define D_INTERNAL_CLI_BUILD_LANGUAGE NULL
#endif

// D_INTERNAL_CLI_BUILD_SYSTEM
//   constant: the system the kit is built for, or NULL.
#if defined(D_ENV_OS_NAME)
    #define D_INTERNAL_CLI_BUILD_SYSTEM D_ENV_OS_NAME
#else
    #define D_INTERNAL_CLI_BUILD_SYSTEM NULL
#endif  // D_ENV_OS_NAME

// D_INTERNAL_CLI_BUILD_MACHINE
//   constant: the machine the kit is built for, or NULL.
#if defined(D_ENV_ARCH_NAME)
    #define D_INTERNAL_CLI_BUILD_MACHINE D_ENV_ARCH_NAME
#else
    #define D_INTERNAL_CLI_BUILD_MACHINE NULL
#endif  // D_ENV_ARCH_NAME

// D_INTERNAL_CLI_BUILD_TYPE
//   constant: the build's type, Debug or Release, or NULL.
#if defined(D_ENV_BUILD_TYPE)
    #define D_INTERNAL_CLI_BUILD_TYPE D_ENV_BUILD_TYPE
#else
    #define D_INTERNAL_CLI_BUILD_TYPE NULL
#endif  // D_ENV_BUILD_TYPE

// 2.2.2
// D_CLI_BUILD_INIT
//   macro: an initializer of a dj_cli_build that describes the unit it is
// written in, for d_cli_program_set_build:
//
//     const struct dj_cli_build build = D_CLI_BUILD_INIT;
//
//     d_cli_program_set_build(&program, &build);
//
// Write it where the program's main is compiled. The C++ face writes it in
// program's constructors, so a C++ program describes itself.
#define D_CLI_BUILD_INIT                                                       \
    { D_INTERNAL_CLI_BUILD_COMPILER,                                           \
      D_INTERNAL_CLI_BUILD_VERSION,                                            \
      D_INTERNAL_CLI_BUILD_LANGUAGE,                                           \
      D_INTERNAL_CLI_BUILD_SYSTEM,                                             \
      D_INTERNAL_CLI_BUILD_MACHINE,                                            \
      D_INTERNAL_CLI_BUILD_TYPE }

// 2.3    The program
//------------------------------------------------------------------------------
// 2.3.1
// dj_cli_program
//   struct: a program over a parser it does not own. `name` is the program's
// own name, as diagnostics begin; `version` what `--version` prints after it.
// `verbosity` is -1 after `-q`, else how many times `-v` was given, plus
// what the program started with; `colour` the dj_cli_colour mode, and
// `colour_output` and `colour_error` whether each stream takes colour, as
// decided after the last parse. `out` and `err` are where results and
// diagnostics go. `handlers` holds each command's work. `colour_option` is
// `--color`, and `colour_alias` the `--colour` help does not show;
// `help_command` and `completion_command` are NULL until the first parse
// adds them. `arguments` holds the arguments the last parse was given,
// rewritten where `/?` stood. `status` is D_ARG_OK while the program is
// made whole, and otherwise why it is not: what d_cli_program_init failed
// with, kept past the release that failure makes, or the want of memory
// for a command's work - so that a run of the program ends in trouble and
// says why, rather than run a program short of a command. `build` is how
// the program was built, its `compiler` NULL until d_cli_program_set_build;
// `build_lines` the lines of its own d_cli_program_add_build kept, each
// `KEY: VALUE` and a newline, or NULL; and `host` the host a module's
// program was made from (d_cli_program_init_plugin), or NULL.
// `plugin_path` holds the directories a run looks for modules in first,
// owned, or NULL (d_cli_program_set_plugin_path); `plugin_versions` the
// dj_cli_plugin_versions its runs follow, 0 for the build's. `help_json` is
// the hook that adds the program's own members to its description, NULL
// for none, and `help_json_context` its context
// (d_cli_program_set_help_json).
//   Public-payload layout: read any field; change one only through the calls
// below.
struct dj_cli_program
{
    struct dj_arg_parser*            parser;
    char*                           name;
    char*                           version;
    uint32_t                        flags;
    int                             verbosity;
    int                             verbosity_base;
    int                             colour;
    bool                            colour_output;
    bool                            colour_error;
    struct dj_pack_sink              out;
    struct dj_pack_sink              err;
    struct dj_cli_handler*           handlers;
    size_t                          handler_count;
    size_t                          handler_capacity;
    struct dj_arg_option*            quiet;
    struct dj_arg_option*            verbose;
    struct dj_arg_option*            colour_option;
    struct dj_arg_option*            colour_alias;
    struct dj_arg_command*           help_command;
    struct dj_arg_command*           completion_command;
    const char**                    arguments;
    size_t                          argument_count;
    int                             status;
    struct dj_cli_build              build;
    char*                           build_lines;
    const struct dj_cli_plugin_host* host;
    char*                           plugin_path;
    int                             plugin_versions;
    dj_cli_help_json_fn              help_json;
    void*                           help_json_context;
};

// 2.4    A watched output
//------------------------------------------------------------------------------
// 2.4.1
// dj_cli_watch
//   struct: the program's output, watched (d_cli_program_watched): the sink
// written through, and `errnum`, errno as the first write that took less
// than it was given left it - 0 when none did, or when the sink set none.
// d_cli_output_error says it.
struct dj_cli_watch
{
    struct dj_pack_sink sink;
    int                 errnum;
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  LIFETIME
//==============================================================================

// 3.1    Making and releasing
//------------------------------------------------------------------------------
// 3.1.1
// d_cli_program_init
/**
 * @brief Makes a program over a parser, and gives the parser what every
 *        djinterp program has.
 *
 * @note Call it right after d_arg_parser_init and before the program's own
 *       definitions: the rule that an option given twice takes its last
 *       value is set as a default, which reaches only options and commands
 *       made afterwards. It sets the help flag (`-h, --help`), the version
 *       flag, `-q`, `-v`, and `--color` with the `--colour` help does not
 *       show; the kit's formatter and failure message; the parser's output
 *       to d_cli_sink_output and d_cli_sink_error; turns off `/` options
 *       and, unless D_CLI_PROGRAM_RESPONSE_FILES is given, response files;
 *       and makes `--name=` an empty value, as getopt_long reads it. With
 *       D_CLI_PROGRAM_COMMANDS, the first parse adds the `help` and
 *       `completion` commands, after the program's own, so that help lists
 *       them last.
 *
 * @param[out]    _program  the program to make.
 * @param[in,out] _parser   the parser, made and empty; it must outlive the
 *                          program.
 * @param[in]     _name     the program's own name, copied.
 * @param[in]     _version  its version, copied; NULL or "" for none, and
 *                          then no `--version`.
 * @param[in]     _flags    D_CLI_PROGRAM_* flags.
 * @return D_ARG_OK when made; D_ARG_ERROR_OUT_OF_MEMORY when a copy or a
 *         definition could not be made, the program then released and the
 *         failure kept in its `status`; D_ARG_ERROR_BAD_ARGUMENT for a NULL
 *         program, parser or name, the program untouched; or a
 *         definition's own status, kept as memory's is.
 */
D_CLI_API int d_cli_program_init(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser,
    const char*            _name,
    const char*            _version,
    uint32_t               _flags
);

// 3.1.2
// d_cli_program_release
/**
 * @brief Releases what a program holds: its copies, the arguments it kept,
 *        and each command's context it was given to release.
 *
 * @note The parser is the caller's, and is released after the program.
 *
 * @param[in,out] _program  the program; may be NULL.
 * @post   the program holds nothing; its handlers' contexts are freed.
 */
D_CLI_API
void
d_cli_program_release(
    struct dj_cli_program* _program
);


//==============================================================================
// 4.  COMMANDS
//==============================================================================

// 4.1    Adding
//------------------------------------------------------------------------------
// 4.1.1
// d_cli_program_add_command
/**
 * @brief Adds a command, and the work it does.
 *
 * @note The command takes the root's options after its name as well as
 *       before (fallthrough, R2), and a help flag of its own. One command
 *       runs (R1): a command takes at most one subcommand, as the root does,
 *       and the parser's subcommand fallthrough is off, so a word after the
 *       command that names another is the command's operand - or a usage
 *       error - never a second command. A command with no function - one
 *       that only groups subcommands - is a usage error when the parse
 *       stops at it.
 *
 * @param[in,out] _program      the program.
 * @param[in,out] _parent       the command to add it under; NULL for the
 *                              root.
 * @param[in]     _name         its name, a lowercase verb (R1).
 * @param[in]     _description  what it does, in lower case and with no full
 *                              stop, as the command list shows it.
 * @param[in]     _run          its work; NULL for none.
 * @param[in]     _context      what `_run` is given.
 * @param[in]     _release      what frees `_context` with the program, or at
 *                              once on failure; NULL leaves it borrowed.
 * @return the command, owned by its parent; NULL on failure, recorded as the
 *         parser's definition error as d_arg_command_add_subcommand records
 *         it, or, when the work could not be kept, as the program's
 *         `status`, D_ARG_ERROR_OUT_OF_MEMORY: either way the program's run
 *         ends in trouble and says why.
 */
D_CLI_API
struct dj_arg_command*
d_cli_program_add_command(
    struct dj_cli_program* _program,
    struct dj_arg_command* _parent,
    const char*            _name,
    const char*            _description,
    dj_cli_command_fn      _run,
    void*                  _context,
    dj_arg_release_fn      _release
);

// 4.1.2
// d_cli_program_set_main
/**
 * @brief Gives the root command work of its own: what a program of one
 *        command, or a plugin, does once its arguments are parsed.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _run      the work; NULL for none.
 * @param[in]     _context  what `_run` is given.
 * @param[in]     _release  what frees `_context`; NULL leaves it borrowed.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY, the context then released
 *         and the failure kept as the program's `status`, which its run
 *         says; or D_ARG_ERROR_BAD_ARGUMENT for a NULL program.
 */
D_CLI_API
int
d_cli_program_set_main(
    struct dj_cli_program* _program,
    dj_cli_command_fn      _run,
    void*                  _context,
    dj_arg_release_fn      _release
);


//==============================================================================
// 5.  RUNNING
//==============================================================================

// 5.1    Parsing
//------------------------------------------------------------------------------
// 5.1.1
// d_cli_program_parse
/**
 * @brief Parses main's arguments, and ends a parse that called for an end.
 *
 * @note The first parse of a program with commands adds `help` and
 *       `completion` (d_cli_program_init). Every parse makes each named
 *       option take one value each time it is given (R8), a list being the
 *       option given again: CLI11 lets one bound to a vector go on taking
 *       the arguments after it. On Windows main's own arguments - as many
 *       as the C runtime gave main, each the same text - are taken again
 *       from the process's wide command line, as d_arg_parser_ensure_utf8
 *       recovers them; any others, a module's among them, are parsed as
 *       given, in UTF-8; and `/?` is read as `--help`. Help, a version and
 *       a completion script are written to the program's output and end
 *       the run with D_CLI_EXIT_OK; a failure is written to its error
 *       output, in the GNU shape, and ends it with D_CLI_EXIT_TROUBLE.
 *       Either way, and on success, the standard options' values are read
 *       first, so a failure is coloured as `--color` asked.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _argc     the argument count.
 * @param[in]     _argv     the arguments, `_argv[0]` the program's path;
 *                          they must outlive the values the parse gives.
 * @param[out]    _exit     receives the status to exit with when the parse
 *                          ended the run; untouched otherwise.
 * @return `true` when the run is over and the program is to exit with
 *         `*_exit`; `false` when the parse succeeded and the program goes on.
 *         A program whose d_cli_program_init failed ends at once with
 *         D_CLI_EXIT_TROUBLE, saying why to the error output it was given,
 *         or to standard error, by its parser's name, or `argv[0]`'s:
 *         `prog: error: out of memory`. One never made, zeroed, says
 *         nothing.
 */
D_CLI_API
bool
d_cli_program_parse(
    struct dj_cli_program* _program,
    int                    _argc,
    const char* const*     _argv,
    int*                   _exit
);

// 5.2    Dispatching
//------------------------------------------------------------------------------
// 5.2.1
// d_cli_program_dispatch
/**
 * @brief Calls, after a parse that succeeded, the work of the deepest command
 *        the parse reached.
 *
 * @param[in,out] _program  the program.
 * @return the work's status; D_CLI_EXIT_TROUBLE for a command with no work, or
 *         a program with commands given none, which is a usage error: its usage
 *         and commands to the error output.
 */
D_CLI_API
int
d_cli_program_dispatch(
    struct dj_cli_program* _program
);

// 5.2.2
// d_cli_program_run
/**
 * @brief Runs a program: d_cli_program_parse, then d_cli_program_dispatch.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _argc     how many arguments, the program's name among them.
 * @param[in]     _argv     the arguments, as main has them.
 * @return the status main returns; D_CLI_EXIT_TROUBLE for a NULL program.
 */
D_CLI_API
int
d_cli_program_run(
    struct dj_cli_program* _program,
    int                    _argc,
    const char* const*     _argv
);

// 5.3    What the parse reached
//------------------------------------------------------------------------------
// 5.3.1
// d_cli_program_command
/**
 * @brief Says which command the last parse reached: the deepest, the root when
 *        it reached no subcommand.
 *
 * @param[in] _program  the program.
 * @return the command; NULL for a NULL program.
 */
D_CLI_API
struct dj_arg_command*
d_cli_program_command(
    const struct dj_cli_program* _program
);


//==============================================================================
// 6.  SETTINGS AND QUERIES
//==============================================================================

// 6.1    Output
//------------------------------------------------------------------------------
// 6.1.1
// d_cli_program_set_output
/**
 * @brief Sets where the program's results and diagnostics go, the parser's help
 *        and failure messages with them.
 *
 * @note A test captures a program's output this way. Does not fail.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _out      where results go; it must outlive its use.
 * @param[in]     _err      where diagnostics go; it must outlive its use.
 */
D_CLI_API
void
d_cli_program_set_output(
    struct dj_cli_program* _program,
    struct dj_pack_sink    _out,
    struct dj_pack_sink    _err
);

// 6.1.2
// d_cli_program_watched
/**
 * @brief Makes a sink over the program's output that keeps the system's reason
 *        for the first write the output refuses, so that a command's results,
 *        written through it, are said as help is when the output fails.
 *
 * @note As `cannot write standard output: No space left on device`.
 *
 * @param[in]  _program  the program.
 * @param[out] _watch    the watch, emptied; it must outlive the sink.
 * @return the sink.
 */
D_CLI_API
struct dj_pack_sink
d_cli_program_watched(
    const struct dj_cli_program* _program,
    struct dj_cli_watch*         _watch
);

// 6.2    The standard options' values
//------------------------------------------------------------------------------
// 6.2.1
// d_cli_program_verbosity
/**
 * @brief Says how much a program says.
 *
 * @param[in] _program  the program.
 * @return -1 after `-q`; otherwise how many times `-v` was given, plus the
 *         verbosity the program was started with (d_cli_program_init_plugin); 0
 *         for a NULL program.
 */
D_CLI_API
int
d_cli_program_verbosity(
    const struct dj_cli_program* _program
);

// 6.2.2
// d_cli_program_colour
/**
 * @brief Says whether a stream takes colour, as decided after the last parse.
 *
 * @param[in] _program  the program.
 * @param[in] _stream   D_CLI_STREAM_OUTPUT or D_CLI_STREAM_ERROR.
 * @return `true` if it does; `false` for any other stream.
 */
D_CLI_API
bool
d_cli_program_colour(
    const struct dj_cli_program* _program,
    int                          _stream
);

// 6.3    Names
//------------------------------------------------------------------------------
// 6.3.1
// d_cli_command_path
/**
 * @brief Writes a command's full name, as a user types it: the root's
 *        name, then each command's down to it, a space apart -
 *        `bitwisedom gen`.
 *
 * @param[in]     _command  the command.
 * @param[in,out] _out      the buffer it is appended to.
 * @return D_ARG_OK, the buffer's status when it could not grow, or
 *         D_ARG_ERROR_BAD_ARGUMENT for a NULL argument.
 */
D_CLI_API
int
d_cli_command_path(
    const struct dj_arg_command* _command,
    struct dj_arg_buffer*        _out
);

// 6.4    The build
//------------------------------------------------------------------------------
// 6.4.1
// d_cli_program_set_build
/**
 * @brief Sets how the program was built, as `--version --verbose` says it.
 *
 * @note Set after d_cli_program_init, which clears it; a program not given one
 *       says only how the kit was built. A NULL program or build changes
 *       nothing; does not fail.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _build    the build, copied; its strings are the caller's
                            literals, D_CLI_BUILD_INIT's, kept and not copied.
 */
D_CLI_API
void
d_cli_program_set_build(
    struct dj_cli_program*     _program,
    const struct dj_cli_build* _build
);

// 6.4.2
// d_cli_program_add_build
/**
 * @brief Adds a line of the program's own to what `--version --verbose`
 *        says, after how the program was built: `KEY: VALUE`.
 *
 * @note The lines are said in the order they were added; a module's window
 *       adds the libraries it draws with, say. The kit's own keys -
 *       `program`, `module`, `compiler`, `language`, `system`, `build` and
 *       `kit` - are best left to it.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _key      the key, copied: not empty, and with no line
 *                          break or colon.
 * @param[in]     _value    the value, copied: not empty, and with no line
 *                          break.
 * @return D_ARG_OK when kept; D_ARG_ERROR_OUT_OF_MEMORY, the want of memory
 *         then kept in the program's `status`, so that its runs end in
 *         trouble and say so; D_ARG_ERROR_BAD_ARGUMENT for a NULL argument
 *         or a key or value refused above, nothing kept.
 */
D_CLI_API
int
d_cli_program_add_build(
    struct dj_cli_program* _program,
    const char*            _key,
    const char*            _value
);

// 6.4.3
// d_cli_kit_build
/**
 * @brief Says how the kit itself was built: the compiler and level its C was
 *        compiled with, which a program's own build need not share.
 *
 * @return the kit's build, a constant.
 */
D_CLI_API
const struct dj_cli_build*
d_cli_kit_build(void);


//==============================================================================
// 7.  DIAGNOSTICS
//==============================================================================
// Each is written whole to the program's error output, ended by a newline,
// as one write. `-q` drops warnings and notes. The message is printf's format
// and arguments; it starts in lower case and has no full stop (section 8).

// 7.1    Reports
//------------------------------------------------------------------------------
// 7.1.1
// d_cli_report / d_cli_report_at
//   reports: `PROGRAM: SEVERITY: MESSAGE`; and, at a place in a file,
// `FILE:LINE:COLUMN: SEVERITY: MESSAGE`, the column left out when
// `_column` is 0 or less and the line too when `_line` is. A NULL program
// writes nothing. Neither fails: a diagnostic that cannot be written is
// dropped.
D_CLI_API
D_FORMAT_PRINTF(3, 4)
void
d_cli_report(
    const struct dj_cli_program* _program,
    int                          _severity,
    const char*                  _format,
    ...
);

D_CLI_API
D_FORMAT_PRINTF(6, 7)
void
d_cli_report_at(
    const struct dj_cli_program* _program,
    int                          _severity,
    const char*                  _file,
    long                         _line,
    long                         _column,
    const char*                  _format,
    ...
);

// 7.1.2
// d_cli_vreport
/**
 * @brief Reports as d_cli_report_at does, with its arguments in a va_list.
 *
 * @param[in] _program    the program.
 * @param[in] _severity   a dj_cli_severity value.
 * @param[in] _file       the file the diagnostic is about, or NULL for none.
 * @param[in] _line       its line, or 0 or less for none.
 * @param[in] _column     its column, or 0 or less for none.
 * @param[in] _format     printf's format.
 * @param[in] _arguments  its arguments.
 */
D_CLI_API
void
d_cli_vreport(
    const struct dj_cli_program* _program,
    int                          _severity,
    const char*                  _file,
    long                         _line,
    long                         _column,
    const char*                  _format,
    va_list                      _arguments
);

// 7.1.3
// d_cli_note
//   report: a note, written only when the verbosity is at least `_level`
// (1 for `-v`, 2 for `-vv`).
D_CLI_API
D_FORMAT_PRINTF(3, 4)
void
d_cli_note(
    const struct dj_cli_program* _program,
    int                          _level,
    const char*                  _format,
    ...
);

// 7.2    Reports that end a command
//------------------------------------------------------------------------------
// 7.2.1
// d_cli_usage_error
//   report: a usage error found by a command's work, in the shape the parser's
// take - `PROGRAM: error: COMMAND: MESSAGE` and `Try 'PROGRAM COMMAND --help'
// for more information.` - the command NULL for the root. Returns
// D_CLI_EXIT_TROUBLE, so that the work may `return` it.
D_CLI_API
D_FORMAT_PRINTF(3, 4)
int
d_cli_usage_error(
    const struct dj_cli_program* _program,
    const struct dj_arg_command* _command,
    const char*                  _format,
    ...
);

// 7.2.2
// d_cli_file_error
/**
 * @brief Says that a file could not be read or written: `PROGRAM: error: cannot
 *        DOING 'PATH': REASON`.
 *
 * @note REASON is the system's words for `_errnum`; PATH `-` is said as
 *       `standard input` or `standard output`, by whether `_doing` reads.
 *       ENOMEM, as every want of memory, is `PROGRAM: error: out of memory`
 *       (GRAMMAR.html, section 8).
 *
 * @param[in] _program  the program.
 * @param[in] _doing    what failed: `open`, `read`, `write`...
 * @param[in] _path     the file.
 * @param[in] _errnum   the errno value.
 * @return D_CLI_EXIT_TROUBLE.
 */
D_CLI_API
int
d_cli_file_error(
    const struct dj_cli_program* _program,
    const char*                  _doing,
    const char*                  _path,
    int                          _errnum
);

// 7.2.3
// d_cli_output_error
/**
 * @brief Says that the program's output refused what a command wrote through a
 *        watch: `PROGRAM: error: cannot write standard output: REASON`.
 *
 * @note REASON is the reason the watch kept; where it kept none, the line ends
 *       at `standard output`.
 *
 * @param[in] _program  the program.
 * @param[in] _watch    the watch the command wrote through.
 * @return D_CLI_EXIT_TROUBLE.
 */
D_CLI_API
int
d_cli_output_error(
    const struct dj_cli_program* _program,
    const struct dj_cli_watch*   _watch
);

D_EXTERN_C_END


#endif  // DJINTERP_TOOLS_CLI_C_CLI_PROGRAM_H
