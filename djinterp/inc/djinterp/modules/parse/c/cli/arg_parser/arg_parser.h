/*******************************************************************************
* djinterp [parse.cli]                                              arg_parser.h
*
* The argument parser: the root of a command tree, and the parse itself.
*   A `struct dj_arg_parser` is what a program makes first: CLI11's top-level
* App - the root command every option and subcommand hangs from - with what
* belongs to a parse rather than to any one command: the error reports, the
* formatter and configuration format every command without its own uses,
* the sinks help and failures are written to, and the storage for the
* arguments a parse makes. Its first member is its root command, so
* `&parser->command` is the root wherever a command is wanted, and the C++
* face derives from it without adding to it.
*   A parse returns a dj_arg_status. D_ARG_OK means the program goes on; any
* other status goes to d_arg_parser_exit, which writes what it calls for -
* help, a version, a completion script, a failure message - and returns the
* code to end the process with. D_ARG_PARSE does both for main, as
* CLI11_PARSE does.
*   This is also the C face's umbrella header: including it includes every
* header of the parser.
*
* HOW TO USE
* ----------
*   Make a parser with d_arg_parser_init, define its root command's options and
* subcommands, and parse with d_arg_parser_parse; a status other than D_ARG_OK
* goes to d_arg_parser_exit, which writes help, a version, a completion script
* or the failure, and gives the exit code. Release it with d_arg_parser_release.
*
* OPTIONS
* -------
*   The parser's own settings: its sinks, its formatter and configuration
* format, response files and their quoting, abbreviations, empty values,
* suggestions, the UTF-8 arguments on Windows, and a setting hook offered the
* long options the parse does not know (d_arg_parser_set_setting_hook).
*
* CONFIGURATION
* -------------
*   The features of cfg_arg_parser.h - configuration files, the environment,
* validators, response files, suggestions, the terminal's width, completion and
* wide arguments - each removed at 0; D_CFG_ARG_PARSER_WINDOWS_STYLE decides
* whether a new parser takes `/name`, and D_CFG_ARG_PARSER_SUGGESTION_DISTANCE
* how near a suggestion must be.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Parser flags
         1.  D_ARG_PARSER_RESPONSE_FILES
         2.  D_ARG_PARSER_SUGGESTIONS
         3.  D_ARG_PARSER_EMPTY_VALUES
         4.  D_ARG_PARSER_ABBREVIATIONS
    2.  Argument flags
         1.  D_ARG_ARGS_REVERSED
         2.  D_ARG_ARGS_COPY
2.  RECORDS
    -------
    1.  The parser
         1.  dj_arg_parser
3.  LIFETIME
    --------
    1.  Making and releasing
         1.  d_arg_parser_init
         2.  d_arg_parser_release
    2.  Parse state
         1.  d_arg_parser_clear
4.  PARSING
    -------
    1.  Arguments
         1.  d_arg_parser_parse
         2.  d_arg_parser_parse_args
         3.  d_arg_parser_parse_line
    2.  Wide arguments
         1.  d_arg_parser_parse_wide
         2.  d_arg_parser_parse_line_wide
         3.  d_arg_parser_ensure_utf8
    3.  Configuration text
         1.  d_arg_parser_parse_config
5.  ENDING
    ------
    1.  Exit
         1.  d_arg_parser_exit
         2.  d_arg_parser_exit_to
         3.  d_arg_command_exit
         4.  d_arg_command_exit_to
         5.  d_arg_parser_parse_or_exit
         6.  D_ARG_PARSE
    2.  Failure messages
         1.  d_arg_failure_simple
         2.  d_arg_failure_help
    3.  Failing from a callback
         1.  d_arg_command_fail
             d_arg_option_fail
         2.  d_arg_command_fail_runtime
6.  SETTINGS
    --------
    1.  Output
         1.  d_arg_parser_set_output
    2.  Extensions
         1.  d_arg_parser_set_response_files
         2.  d_arg_parser_set_suggestions
         3.  d_arg_parser_set_empty_values
         4.  d_arg_parser_set_abbreviations
    3.  Hooks
         1.  d_arg_parser_set_setting_hook
7.  ERRORS
    ------
    1.  The last parse
         1.  d_arg_parser_error
    2.  Definitions
         1.  d_arg_parser_definition_error
         2.  d_arg_parser_clear_definition_error
*/

#ifndef DJINTERP_C_PARSE_CLI_ARG_PARSER_H
#define DJINTERP_C_PARSE_CLI_ARG_PARSER_H 1

// std
#include <stddef.h>                          // size_t, wchar_t
// djinterp
#include "../../../../../c/djinterp.h"          // framework root
#include "../../../../../c/util/sink_common.h"  // dj_pack_text, dj_pack_sink
#include "./arg_common.h"                       // statuses, lists, errors
#include "./arg_type.h"                         // umbrella: types
#include "./arg_validator.h"                    // umbrella: validators
#include "./arg_validator_extra.h"              // umbrella: more validators
#include "./arg_validator_path.h"               // umbrella: path validators
#include "./arg_option.h"                       // umbrella: options
#include "./arg_command.h"                      // dj_arg_command
#include "./arg_formatter.h"                    // dj_arg_formatter
#include "./arg_config.h"                       // dj_arg_config_format
#include "./arg_argv.h"                         // umbrella: splitting lines
#include "./arg_completion.h"                   // umbrella: completion
// re_std
#include "../../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Parser flags
//------------------------------------------------------------------------------
//   constant: the switches of dj_arg_parser's `flags`, set through the calls
// of section 6.

// 1.1.1
// D_ARG_PARSER_RESPONSE_FILES
//   constant: `@file` arguments stand for the arguments their files hold; see
// d_arg_parser_set_response_files.
#define D_ARG_PARSER_RESPONSE_FILES 0x00000001u

// 1.1.2
// D_ARG_PARSER_SUGGESTIONS
//   constant: an unexpected argument is reported with the name it most
// likely meant; see d_arg_parser_set_suggestions. Set by default, and read
// only with D_INTERNAL_ARG_PARSER_SUGGESTIONS.
#define D_ARG_PARSER_SUGGESTIONS    0x00000002u

// 1.1.3
// D_ARG_PARSER_EMPTY_VALUES
//   constant: `--name=` gives its option an empty value, as getopt_long
// gives one; see d_arg_parser_set_empty_values.
#define D_ARG_PARSER_EMPTY_VALUES   0x00000004u

// 1.1.4
// D_ARG_PARSER_ABBREVIATIONS
//   constant: a unique prefix of a long name stands for the name, as
// getopt_long takes one; see d_arg_parser_set_abbreviations.
#define D_ARG_PARSER_ABBREVIATIONS  0x00000008u

// 1.2    Argument flags
//------------------------------------------------------------------------------
//   constant: how d_arg_parser_parse_args receives its arguments.

// 1.2.1
// D_ARG_ARGS_REVERSED
//   constant: the arguments are given last first, as CLI11's vector holds
// them.
#define D_ARG_ARGS_REVERSED         0x00000001u

// 1.2.2
// D_ARG_ARGS_COPY
//   constant: the parser copies the arguments, so they need not outlive the
// values the parse gives, nor end in a NUL.
#define D_ARG_ARGS_COPY             0x00000002u


//==============================================================================
// 2.  RECORDS
//==============================================================================

// 2.1    The parser
//------------------------------------------------------------------------------
// 2.1.1
// dj_arg_parser
//   struct: a parser. `command` is the root, first so that a parser's address
// is its root's. `error` is what the last parse ended with, and `definition`
// the first definition that failed since the parser was made or the error
// cleared. `formatter` and `config_format` serve every command that has none
// of its own; `out` receives help, versions, completion scripts and
// deprecation warnings, and `err` failure messages. The rest is storage:
// `pending` holds the arguments still to parse, the next one last, each
// with every byte it holds; `pool` the strings the last parse made - a
// split line's words, a response file's, converted wide arguments - of
// which one holding a NUL byte reads, as a C string, as ending there, where
// its span in `pending` goes on; `program` a copy of the program's name
// as the last parse was given it - `argv[0]`, or the first word of a line
// parsed with the program's name - NULL when it was given none;
// `utf8_argv` the arguments d_arg_parser_ensure_utf8 recovered,
// NULL-terminated. `completion` is the option that asks for a completion
// script, if any; `response_quoting` a dj_arg_quoting value; `flags` the
// D_ARG_PARSER_* switches. `setting_hook` is the hook offered the long
// options the parse does not know, NULL for none, and `setting_context` its
// context; `setting_args` the arguments the last parse began with, response
// files expanded, the program's name first - kept only while a hook is
// set, for the hook to read; `setting_status` the reason the hook gave with
// the refusal that ended the last parse, 0 otherwise.
//   Public-payload layout: read any field; change one only through the calls
// below.
struct dj_arg_parser
{
    struct dj_arg_command       command;
    struct dj_arg_error         error;
    struct dj_arg_error         definition;
    struct dj_arg_formatter     formatter;
    struct dj_arg_config_format config_format;
    struct dj_pack_sink         out;
    struct dj_pack_sink         err;
    struct dj_arg_text_list     pending;
    struct dj_arg_string_list   pool;
    char*                       program;
    struct dj_arg_string_list   utf8_argv;
    struct dj_arg_option*       completion;
    int                         response_quoting;
    uint32_t                    flags;
    dj_arg_setting_fn           setting_hook;
    void*                       setting_context;
    struct dj_arg_text_list     setting_args;
    int32_t                     setting_status;
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  LIFETIME
//==============================================================================

// 3.1    Making and releasing
//------------------------------------------------------------------------------
// 3.1.1
// d_arg_parser_init
/**
 * @brief Makes a parser and its root command; CLI11's App(description,
 *        name).
 *
 * @note The root has CLI11's `-h,--help` flag, "Print this help message and
 *       exit", and starts from the option defaults, help layout and TOML
 *       configuration format CLI11's App starts from. Output goes to
 *       standard output and standard error. Windows-style options and the
 *       integer rule follow D_INTERNAL_ARG_PARSER_WINDOWS_STYLE and
 *       D_INTERNAL_ARG_PARSER_INTEGER_RULE; suggestions are on and response
 *       files off.
 *
 * @param[out] _parser       the parser; whatever it held is ignored.
 * @param[in]  _description  the program's description, copied; NULL for none.
 * @param[in]  _name         the program's name, copied; NULL or "" to take it
 *                           from `argv[0]` at each parse.
 * @post   the parser can be released, and parsed, even when this fails: the
 *         failure is its definition error, which every parse reports.
 * @retval D_ARG_OK                   made.
 * @retval D_ARG_ERROR_OUT_OF_MEMORY  a copy could not be made.
 * @retval D_ARG_ERROR_BAD_ARGUMENT   `_parser` is NULL.
 */
D_ARG_PARSER_API
int
d_arg_parser_init(
    struct dj_arg_parser* _parser,
    const char*           _description,
    const char*           _name
);

// 3.1.2
// d_arg_parser_release
/**
 * @brief Frees everything a parser owns.
 *
 * @param[in,out] _parser  the parser; may be NULL.
 * @post   every command, option, value and error the parser held is
 *         invalid, as are the arguments d_arg_parser_ensure_utf8 recovered;
 *         the parser can be made again with d_arg_parser_init.
 */
D_ARG_PARSER_API
void
d_arg_parser_release(
    struct dj_arg_parser* _parser
);

// 3.2    Parse state
//------------------------------------------------------------------------------
// 3.2.1
// d_arg_parser_clear
/**
 * @brief Forgets the last parse; CLI11's clear() on the root.
 *
 * @note Every definition stays, a definition error included. Every parse
 *       clears first, so this only frees a parse's storage early.
 *
 * @param[in,out] _parser  the parser; may be NULL.
 * @post   every command is unparsed and every option holds no value; the
 *         values, the remaining arguments, the program's name and the
 *         error the last parse gave are invalid.
 */
D_ARG_PARSER_API
void
d_arg_parser_clear(
    struct dj_arg_parser* _parser
);


//==============================================================================
// 4.  PARSING
//==============================================================================
// each parse first forgets the last one, then reports the parser's
// definition error, if it has one, without parsing. Otherwise it checks the
// definitions CLI11 checks only when parsing, parses, and processes:
// configuration files, environment variables, the callbacks in priority
// order with the help flags among them, the requirements, the arguments
// left over. D_ARG_OK means every callback ran and the program goes on.
// Any other status - a completed request (D_ARG_CALL_FOR_HELP,
// D_ARG_CALL_FOR_ALL_HELP, D_ARG_CALL_FOR_VERSION,
// D_ARG_CALL_FOR_COMPLETION, D_ARG_SUCCESS) or an error - is described by
// d_arg_parser_error and ended by d_arg_parser_exit. A call refused with
// D_ARG_ERROR_BAD_ARGUMENT - its parser, or what it is to parse, not there
// - is refused before any of this, and leaves the last parse as it was.

// 4.1    Arguments
//------------------------------------------------------------------------------
// 4.1.1
// d_arg_parser_parse
/**
 * @brief Parses main's arguments; CLI11's parse(argc, argv).
 *
 * @note A root without a name - or named from `argv[0]` before - takes
 *       `argv[0]` as its name, and the parser keeps a copy of `argv[0]` as
 *       `program` in any case. A value that is a whole argument, or its
 *       tail after `=` or a short name, borrows `argv`'s storage.
 *
 * @param[in,out] _parser  the parser.
 * @param[in]     _argc    the argument count; 0 or less for none.
 * @param[in]     _argv    the arguments, never modified; `_argv[0]` is the
 *                         program's name. Typed as POSIX's getopt types it, so
 *                         main's `argv` converts without a cast.
 * @pre    `_argv` outlives the values the parse gives.
 * @return D_ARG_OK, a completed request or an error, as described above;
 *         D_ARG_ERROR_BAD_ARGUMENT for a NULL parser, a NULL `_argv` with a
 *         positive `_argc`, or a NULL argument before `_argv[_argc]`.
 */
D_ARG_PARSER_API
int
d_arg_parser_parse(
    struct dj_arg_parser* _parser,
    int                   _argc,
    char* const*          _argv
);

// 4.1.2
// d_arg_parser_parse_args
/**
 * @brief Parses arguments with no program name before them; CLI11's
 *        parse(std::vector<std::string>).
 *
 * @param[in,out] _parser  the parser.
 * @param[in]     _args    the arguments; may be NULL when `_count` is 0.
 * @param[in]     _count   how many.
 * @param[in]     _flags   D_ARG_ARGS_REVERSED when `_args` holds the last
 *                         argument first, as CLI11's vector does;
 *                         D_ARG_ARGS_COPY to have the parser copy them.
 * @pre    without D_ARG_ARGS_COPY, each argument is followed by a NUL at
 *         `data[length]` and outlives the values the parse gives.
 * @return a status, as d_arg_parser_parse's; D_ARG_ERROR_OUT_OF_MEMORY when
 *         the arguments could not be copied or held.
 */
D_ARG_PARSER_API
int
d_arg_parser_parse_args(
    struct dj_arg_parser*      _parser,
    const struct dj_pack_text* _args,
    size_t                     _count,
    uint32_t                   _flags
);

// 4.1.3
// d_arg_parser_parse_line
/**
 * @brief Parses a command line held in one string; CLI11's parse(string,
 *        program_name_included).
 *
 * @note The line is split as d_arg_split_line splits it with
 *       D_ARG_QUOTING_CLI11 - reading `:` as `=` when the root takes
 *       Windows-style options - into words the parser keeps, each whole: a
 *       NUL byte a word holds, as it is or from an escape such as `\0`,
 *       reaches the option with the bytes after it, as in CLI11, where
 *       d_arg_split_line's list reads the word as ending there. With a
 *       program name, the name is what d_arg_split_program_name finds, and
 *       it names a root without one - up to a NUL it holds, as every name
 *       is a C string.
 *
 * @param[in,out] _parser             the parser.
 * @param[in]     _line               the command line; its data may be NULL
 *                                    when its length is 0.
 * @param[in]     _with_program_name  whether the line starts with the program's
 *                                    name.
 * @return a status, as d_arg_parser_parse's; D_ARG_ERROR_PARSE for a
 *         malformed escape, CLI11's ParseError; D_ARG_ERROR_BAD_ARGUMENT
 *         for a NULL parser, or a line whose data is NULL with a nonzero
 *         length.
 */
D_ARG_PARSER_API
int
d_arg_parser_parse_line(
    struct dj_arg_parser* _parser,
    struct dj_pack_text   _line,
    bool                  _with_program_name
);

#if (D_INTERNAL_ARG_PARSER_WIDE_ARGV == 1)

// 4.2    Wide arguments
//------------------------------------------------------------------------------
// 4.2.1
// d_arg_parser_parse_wide
/**
 * @brief Parses wmain's arguments; CLI11's parse(argc, const wchar_t*
 *        const* argv).
 *
 * @note Each argument is converted to UTF-8, as d_arg_utf8_from_wide
 *       converts, into words the parser keeps until the next parse; then as
 *       d_arg_parser_parse.
 *
 * @param[in,out] _parser  the parser.
 * @param[in]     _argc    the argument count; 0 or less for none.
 * @param[in]     _argv    the arguments, never modified; `_argv[0]` is the
 *                         program's name.
 * @return a status, as d_arg_parser_parse's; D_ARG_ERROR_OUT_OF_MEMORY when
 *         the arguments could not be converted.
 */
D_ARG_PARSER_API
int
d_arg_parser_parse_wide(
    struct dj_arg_parser* _parser,
    int                   _argc,
    wchar_t* const*       _argv
);

// 4.2.2
// d_arg_parser_parse_line_wide
/**
 * @brief Parses a wide command line; CLI11's parse(std::wstring,
 *        program_name_included).
 *
 * @note The line is converted to UTF-8, as d_arg_utf8_from_wide converts -
 *       U+0000 a NUL byte - then parsed as d_arg_parser_parse_line parses
 *       it.
 *
 * @param[in,out] _parser             the parser.
 * @param[in]     _line               the command line; may be NULL when
 *                                    `_length` is 0.
 * @param[in]     _length             its length in `wchar_t` units.
 * @param[in]     _with_program_name  whether the line starts with the program's
 *                                    name.
 * @return a status, as d_arg_parser_parse_line's; D_ARG_ERROR_OUT_OF_MEMORY
 *         when the line could not be converted.
 */
D_ARG_PARSER_API
int
d_arg_parser_parse_line_wide(
    struct dj_arg_parser* _parser,
    const wchar_t*        _line,
    size_t                _length,
    bool                  _with_program_name
);

// 4.2.3
// d_arg_parser_ensure_utf8
/**
 * @brief Recovers main's arguments in UTF-8; CLI11's ensure_utf8.
 *
 * @note On Windows `argv` holds the arguments in the ANSI code page, which
 *       cannot hold every character. This splits the process's wide command
 *       line by the C runtime's rules into UTF-8 copies the parser keeps,
 *       and returns them when they are as many as `argv` holds - they are
 *       not when the runtime expanded wildcards, and `argv` is returned.
 *       Elsewhere `argv` is UTF-8 already and is returned as it is.
 *
 * @param[in,out] _parser  the parser, which keeps the copies; NULL, which
 *                         leaves `_argv` as it is.
 * @param[in]     _argv    main's arguments, ending in NULL, and read no
 *                         further; NULL, which holds none.
 * @return the arguments to parse: the copies, NULL-terminated and valid
 *         until the next call or the parser's release, or `_argv`. When the
 *         copies could not be made, `_argv`, after recording
 *         D_ARG_ERROR_OUT_OF_MEMORY as the parser's definition error.
 */
D_ARG_PARSER_API
char**
d_arg_parser_ensure_utf8(
    struct dj_arg_parser* _parser,
    char**                _argv
);

#endif  // D_INTERNAL_ARG_PARSER_WIDE_ARGV

#if (D_INTERNAL_ARG_PARSER_CONFIG_FILES == 1)

// 4.3    Configuration text
//------------------------------------------------------------------------------
// 4.3.1
// d_arg_parser_parse_config
/**
 * @brief Parses configuration text as if a configuration file held it;
 *        CLI11's parse_from_stream.
 *
 * @note The text is read with the root's configuration format. Its items
 *       give values to the options they name that have none - so it adds
 *       to a parse of the command line rather than replacing it - and the
 *       processing that ends a parse follows. Without a parse before it,
 *       the definitions are checked first, as a parse checks them.
 *
 * @param[in,out] _parser  the parser.
 * @param[in]     _text    the configuration text; its data may be NULL when its
 *                         length is 0.
 * @return a status, as d_arg_parser_parse's; D_ARG_ERROR_PARSE for a
 *         malformed escape in the text, CLI11's ParseError, described in
 *         its words; D_ARG_ERROR_CONFIG for an item no option claims, when
 *         configuration extras are errors; D_ARG_ERROR_BAD_ARGUMENT for a
 *         NULL parser, or text whose data is NULL with a nonzero length.
 */
D_ARG_PARSER_API
int
d_arg_parser_parse_config(
    struct dj_arg_parser* _parser,
    struct dj_pack_text   _text
);

#endif  // D_INTERNAL_ARG_PARSER_CONFIG_FILES


//==============================================================================
// 5.  ENDING
//==============================================================================

// 5.1    Exit
//------------------------------------------------------------------------------
// 5.1.1
// d_arg_parser_exit
/**
 * @brief Ends a parse the way its status calls for; CLI11's exit().
 *
 * @note D_ARG_CALL_FOR_HELP and D_ARG_CALL_FOR_ALL_HELP write the help of
 *       the last subcommand the parse used; D_ARG_CALL_FOR_VERSION the
 *       version the parse read from the command whose version flag was
 *       given - the error's message - and a newline; and
 *       D_ARG_CALL_FOR_COMPLETION the completion script the parse made, the
 *       message too; each to the parser's output. An error writes the root's
 *       failure message - its own, or d_arg_failure_simple - to the
 *       parser's error output. D_ARG_OK, D_ARG_SUCCESS and
 *       D_ARG_RUNTIME_ERROR write nothing. When `_status` is the status of
 *       the parser's error, that error's message and exit code are used; any
 *       other status is reported with its own. d_arg_command_exit does the
 *       same from any command.
 *
 * @param[in] _parser  the parser.
 * @param[in] _status  the status to end with, usually the last parse's.
 * @return the code to end the process with: CLI11's for the status, or the
 *         one a runtime error chose; D_ARG_EXIT_BASE_CLASS for a NULL
 *         parser.
 */
D_ARG_PARSER_API
int
d_arg_parser_exit(
    const struct dj_arg_parser* _parser,
    int                         _status
);

// 5.1.2
// d_arg_parser_exit_to
/**
 * @brief d_arg_parser_exit, writing to the sinks given rather than the
 *        parser's; CLI11's exit(error, out, err).
 *
 * @param[in] _parser  the parser.
 * @param[in] _status  the status to end with, usually the last parse's.
 * @param[in] _out     where help, a version or a completion script goes.
 * @param[in] _err     where a failure message goes.
 * @return the code to end the process with, as d_arg_parser_exit's.
 */
D_ARG_PARSER_API
int
d_arg_parser_exit_to(
    const struct dj_arg_parser* _parser,
    int                         _status,
    struct dj_pack_sink         _out,
    struct dj_pack_sink         _err
);

// 5.1.3
// d_arg_command_exit
/**
 * @brief Ends a parse with an error from any command of the tree; CLI11's
 *        exit() called on a subcommand or an option group.
 *
 * @note What is written is what d_arg_parser_exit writes, for the command:
 *       help is the command's, or that of the last subcommand the parse used
 *       under it; a failure message is the nearest one - the command's own,
 *       else its nearest parent's, else d_arg_failure_simple - looked up
 *       when the error is reported, and called with the command. Help, a
 *       version and a completion script go to the parser's output, a
 *       failure message to its error output.
 *
 * @param[in] _command  the command.
 * @param[in] _error    the error to end with: the parser's
 *                      (d_arg_parser_error), or one the caller made.
 * @return the error's exit code; D_ARG_EXIT_BASE_CLASS when the command or
 *         the error is NULL.
 */
D_ARG_PARSER_API
int
d_arg_command_exit(
    const struct dj_arg_command* _command,
    const struct dj_arg_error*   _error
);

// 5.1.4
// d_arg_command_exit_to
/**
 * @brief d_arg_command_exit, writing to the sinks given rather than the
 *        parser's; CLI11's exit(error, out, err).
 *
 * @param[in] _command  the command.
 * @param[in] _error    the error to end with.
 * @param[in] _out      where help, a version or a completion script goes.
 * @param[in] _err      where a failure message goes.
 * @return the error's exit code, as d_arg_command_exit's.
 */
D_ARG_PARSER_API
int
d_arg_command_exit_to(
    const struct dj_arg_command* _command,
    const struct dj_arg_error*   _error,
    struct dj_pack_sink          _out,
    struct dj_pack_sink          _err
);

// 5.1.5
// d_arg_parser_parse_or_exit
/**
 * @brief Parses main's arguments and, unless the parse came to D_ARG_OK,
 *        ends it with d_arg_parser_exit; the body of D_ARG_PARSE.
 *
 * @note In C++ the arguments are `const char* const*`, as CLI11's parse
 *       takes them, so an array of string literals passes too.
 *
 * @param[in,out] _parser     the parser.
 * @param[in]     _argc       the argument count.
 * @param[in]     _argv       the arguments.
 * @param[out]    _exit_code  receives d_arg_parser_exit's code when the program
 *                            is to end.
 * @return `true` when the program is to end with `*_exit_code`; `false`
 *         when it goes on.
 */
#if !defined(__cplusplus)

D_INLINE
bool
d_arg_parser_parse_or_exit(
    struct dj_arg_parser* _parser,
    int                   _argc,
    char* const*          _argv,
    int*                  _exit_code
)
{
    const int status = d_arg_parser_parse(_parser,
                                          _argc,
                                          _argv);

    // the program goes on
    if (status == (int)D_ARG_OK)
    {
        return false;
    }

    *_exit_code = d_arg_parser_exit(_parser,
                                    status);

    return true;
}

#else

D_INLINE
bool
d_arg_parser_parse_or_exit(
    struct dj_arg_parser* _parser,
    int                   _argc,
    const char* const*    _argv,
    int*                  _exit_code
)
{
    // the parse never writes through _argv, so dropping const is sound
    const int status = d_arg_parser_parse(_parser,
                                          _argc,
                                          const_cast<char* const*>(_argv));

    // the program goes on
    if (status == static_cast<int>(D_ARG_OK))
    {
        return false;
    }

    *_exit_code = d_arg_parser_exit(_parser,
                                    status);

    return true;
}

#endif  // __cplusplus

// 5.1.6
// D_ARG_PARSE
//   macro: CLI11_PARSE, for C and C++: parses main's arguments with a parser
// and, unless the parse came to D_ARG_OK, returns d_arg_parser_exit's code
// from the function it is used in. A macro because returning from its
// caller is its purpose, which no function can do; the work is
// d_arg_parser_parse_or_exit's, and each argument is evaluated once.
#define D_ARG_PARSE(parser,                                                    \
                    argc,                                                      \
                    argv)                                                      \
    do                                                                         \
    {                                                                          \
        int dj_internal_arg_exit_code = 0;                                     \
                                                                               \
        if (d_arg_parser_parse_or_exit((parser),                               \
                                       (argc),                                 \
                                       (argv),                                 \
                                       &dj_internal_arg_exit_code))            \
        {                                                                      \
            return dj_internal_arg_exit_code;                                  \
        }                                                                      \
    } while (0)

// 5.2    Failure messages
//------------------------------------------------------------------------------
//   dj_arg_failure_fn values for d_arg_command_set_failure_message: CLI11's
// two FailureMessage functions. Each returns D_ARG_OK, or D_ARG_ERROR_FILE
// when the sink refused the text.

// 5.2.1
// d_arg_failure_simple
/**
 * @brief CLI11's FailureMessage::simple, the default: the error's message and a
 *        newline, then "Run with <help> for more information." when the command
 *        has a help flag, "<help> or <help-all>" when it has both.
 *
 * @note A setting the hook refused (D_ARG_ERROR_SETTING), whose message is the
 *       argument alone, reads "Setting refused: <argument>".
 *
 * @param[in]     _command  the command the error is reported from.
 * @param[in]     _error    the error.
 * @param[in]     _sink     where the text goes.
 * @param[in,out] _context  unused.
 * @return D_ARG_OK, or D_ARG_ERROR_FILE when the sink refused the text.
 */
D_ARG_PARSER_API
int
d_arg_failure_simple(
    const struct dj_arg_command* _command,
    const struct dj_arg_error*   _error,
    struct dj_pack_sink          _sink,
    void*                        _context
);

// 5.2.2
// d_arg_failure_help
/**
 * @brief CLI11's FailureMessage::help: "ERROR: <name>: <message>" and a
 *        newline, then the command's help.
 *
 * @param[in]     _command  the command the error is reported from.
 * @param[in]     _error    the error.
 * @param[in]     _sink     where the text goes.
 * @param[in,out] _context  unused.
 * @return D_ARG_OK, or D_ARG_ERROR_FILE when the sink refused the text.
 */
D_ARG_PARSER_API
int
d_arg_failure_help(
    const struct dj_arg_command* _command,
    const struct dj_arg_error*   _error,
    struct dj_pack_sink          _sink,
    void*                        _context
);

// 5.3    Failing from a callback
//------------------------------------------------------------------------------
// 5.3.1
// d_arg_command_fail / d_arg_option_fail
/**
 * @brief Records why a callback ends the parse, for the parse to report;
 *        what throwing one of CLI11's errors from a callback does.
 *
 * @note The callback then returns what this returns. option_fail is the
 *       same for an option's callback, and names the option in the error.
 *
 * @param[in,out] _command  the command whose callback failed.
 * @param[in]     _status   the dj_arg_status to end with: D_ARG_SUCCESS,
 *                          D_ARG_RUNTIME_ERROR or an error.
 * @param[in]     _format   the message's format string; NULL for the status's
 *                          own text.
 * @return `_status`; D_ARG_ERROR_BAD_ARGUMENT for a NULL command.
 */
D_ARG_PARSER_API
D_FORMAT_PRINTF(3, 4)
int
d_arg_command_fail(
    const struct dj_arg_command* _command,
    int                          _status,
    const char*                  _format,
    ...
);

/**
 * @brief Records why an option's callback ends the parse, as
 *        d_arg_command_fail, naming the option in the error.
 *
 * @param[in] _option  the option whose callback failed.
 * @param[in] _status  the dj_arg_status to end with: D_ARG_SUCCESS,
 *                     D_ARG_RUNTIME_ERROR or an error.
 * @param[in] _format  the message's format string; NULL for the status's own
 *                     text.
 * @return `_status`; D_ARG_ERROR_BAD_ARGUMENT for a NULL option.
 */
D_ARG_PARSER_API
D_FORMAT_PRINTF(3, 4)
int
d_arg_option_fail(
    const struct dj_arg_option* _option,
    int                         _status,
    const char*                 _format,
    ...
);

// 5.3.2
// d_arg_command_fail_runtime
/**
 * @brief Records D_ARG_RUNTIME_ERROR, with no message and the code the process
 *        is to end with; CLI11's RuntimeError(exit_code).
 *
 * @param[in] _command    the command whose callback failed.
 * @param[in] _exit_code  the code the process is to end with.
 * @return D_ARG_RUNTIME_ERROR; D_ARG_ERROR_BAD_ARGUMENT for a NULL command.
 */
D_ARG_PARSER_API
int
d_arg_command_fail_runtime(
    const struct dj_arg_command* _command,
    int                          _exit_code
);


//==============================================================================
// 6.  SETTINGS
//==============================================================================

// 6.1    Output
//------------------------------------------------------------------------------
// 6.1.1
// d_arg_parser_set_output
/**
 * @brief Sets where a parser writes, as CLI11's exit() takes its streams.
 *
 * @param[in,out] _parser  the parser; ignored if NULL.
 * @param[in]     _out     where help, versions, completion scripts and
 *                         deprecation warnings go, standard output at first; it
 *                         must outlive its use.
 * @param[in]     _err     where failure messages go, standard error at first;
 *                         it must outlive its use.
 */
D_ARG_PARSER_API
void
d_arg_parser_set_output(
    struct dj_arg_parser* _parser,
    struct dj_pack_sink   _out,
    struct dj_pack_sink   _err
);

// 6.2    Extensions
//------------------------------------------------------------------------------
#if (D_INTERNAL_ARG_PARSER_RESPONSE_FILES == 1)

// 6.2.1
// d_arg_parser_set_response_files
/**
 * @brief Makes an `\@file` argument stand for the arguments its file
 *        holds, as GCC's and MSVC's do.
 *
 * @note Before parsing, an argument starting with `@` - unless it follows
 *       `--` - is replaced by the words of its file, split as
 *       d_arg_read_response_file splits them; those starting with `@` are
 *       replaced in turn, up to D_INTERNAL_ARG_PARSER_RESPONSE_DEPTH files
 *       deep, below which the parse fails with D_ARG_ERROR_TOO_DEEP. A file
 *       that cannot be read leaves its argument as it is, as GCC does; so
 *       does an argument holding a NUL byte, which names no file. A file's
 *       words keep every byte they hold, a NUL among them, as a line's do in
 *       d_arg_parser_parse_line. Off at first.
 *
 * @param[in,out] _parser   the parser.
 * @param[in]     _enabled  whether `\@file` is replaced.
 * @param[in]     _quoting  a dj_arg_quoting value, the rules a file is split
 *                          by; D_ARG_QUOTING_NATIVE_RESPONSE for the
 *                          platform's.
 */
D_ARG_PARSER_API
void
d_arg_parser_set_response_files(
    struct dj_arg_parser* _parser,
    bool                  _enabled,
    int                   _quoting
);

#endif  // D_INTERNAL_ARG_PARSER_RESPONSE_FILES

#if (D_INTERNAL_ARG_PARSER_SUGGESTIONS == 1)

// 6.2.2
// d_arg_parser_set_suggestions
/**
 * @brief Sets whether the message for arguments the parse did not expect
 *        suggests, for each, the name it most likely meant.
 *
 * @note The line is "Did you mean '--verbose'?", or, among several, "Did you
 *       mean '--verbose' for '--verbse'?". The name is the one nearest by
 *       optimal string alignment distance (Damerau-Levenshtein's, a swap of
 *       neighbours one edit), within D_INTERNAL_ARG_PARSER_SUGGESTION_DISTANCE
 *       edits and no more than half the longer name, among the options and
 *       subcommands that the command and its option groups - and, for a
 *       subcommand's name, the parents its subcommands fall through to - and
 *       the subcommands the parse used would have taken. Hidden and disabled
 *       ones are never named, nor is anything for an argument that is empty, or
 *       starts with a dash and is no option's.
 *
 * @param[in,out] _parser   the parser; ignored if NULL.
 * @param[in]     _enabled  whether names are suggested; on at first, and off
 *                          the message is CLI11's.
 */
D_ARG_PARSER_API
void
d_arg_parser_set_suggestions(
    struct dj_arg_parser* _parser,
    bool                  _enabled
);

#endif  // D_INTERNAL_ARG_PARSER_SUGGESTIONS

// 6.2.3
// d_arg_parser_set_empty_values
/**
 * @brief Makes `--name=` give its option an empty value, as getopt_long
 *        and every GNU program give one.
 *
 * @note CLI11 reads `--name=` as `--name` alone, so an option that takes a
 *       value takes the argument after it: `--note= --title=x` sets the
 *       note to "--title=x". With this on, the `=` is the end of the value,
 *       which is empty, and the argument after it is left to be read as
 *       what it is; `/name:` is read alike. A flag is not changed: given an
 *       empty value, it takes the value a flag given none takes, as CLI11
 *       gives it. Off at first, as CLI11 has it.
 *
 * @param[in,out] _parser   the parser.
 * @param[in]     _enabled  whether `--name=` is an empty value.
 */
D_ARG_PARSER_API
void
d_arg_parser_set_empty_values(
    struct dj_arg_parser* _parser,
    bool                  _enabled
);

// 6.2.4
// d_arg_parser_set_abbreviations
/**
 * @brief Makes a unique prefix of a long name stand for the name, as
 *        getopt_long and GNU programs take one: `--verb` for `--verbose`.
 *
 * @note A `--word` that is no long name the search for it reaches - the
 *       command's own options, its option groups', and, as it falls
 *       through, its parents' - and that begins the long names of those
 *       options, is read as `--NAME`, its `=VALUE` kept, where it begins
 *       one option's; where it begins several, the parse fails as an
 *       argument nothing takes (D_ARG_ERROR_EXTRAS), naming them. A name
 *       given whole is always that option's, though it begins another's.
 *       The options help shows are the only ones counted while one of them
 *       is begun, so that a hidden one never makes a shown one's prefix
 *       ambiguous; a hidden one is taken by its prefix where no shown one
 *       is. Short names, Windows-style names and CLI11's dotted names are
 *       never abbreviated. Off at first, as CLI11 has it: with it on, a
 *       script's abbreviation can stop working when an option is added.
 *
 * @param[in,out] _parser   the parser.
 * @param[in]     _enabled  whether a prefix stands for a long name.
 */
D_ARG_PARSER_API
void
d_arg_parser_set_abbreviations(
    struct dj_arg_parser* _parser,
    bool                  _enabled
);

// 6.3    Hooks
//------------------------------------------------------------------------------
// 6.3.1
// d_arg_parser_set_setting_hook
/**
 * @brief Offers each long option the parse does not know to a hook, so that
 *        a program can take settings - `--name.key=value`, `--set
 *        NAME=VALUE` - where the parser reads an option, by the parser's
 *        own rules.
 *
 * @note An argument is offered where the parse reads it as a long option
 *       (`--name` or `--name=value`) that no option the search for it
 *       reaches has by name - the command's own, its option groups', and,
 *       as it falls through, its parents', each by its own name rules -
 *       and that CLI11's dot notation gives no subcommand's option. It is
 *       offered before abbreviations (d_arg_parser_set_abbreviations), so a
 *       prefix of another option's name is offered first, and before an
 *       argument nothing takes is reported, kept, or suggested for. Those
 *       steps follow as before when the hook returns 0.
 * @note It is never offered an argument the parse reads as a positional -
 *       anything after the `--` that ends a command's options - nor a
 *       value an option takes, nor one a prefix command keeps: where the
 *       search for it would end - in the command, or in the parent it falls
 *       through to - in a command that stops at anything unrecognized
 *       (D_ARG_PREFIX_ON), the argument and those after it stay that
 *       command's. A `--` that ends a subcommand whose positionals are full
 *       is, as in CLI11, that subcommand's end, and the parent goes on
 *       reading options after it.
 * @note One hook serves the whole parse, every subcommand included. The
 *       arguments it sees are the parser's, an `\@file`'s words in its
 *       place as if typed (d_arg_parser_set_response_files); it is told no
 *       more of where they came from.
 * @note The arguments it takes are taken off the parse, which goes on after
 *       them. A refusal ends the parse with D_ARG_ERROR_SETTING (exit code
 *       2), the offered argument as typed as the error's message and the
 *       hook's reason as `setting_status`; d_arg_failure_simple writes
 *       "Setting refused: " before it. A hook that takes more arguments than
 *       there are ends it with D_ARG_ERROR_HORRIBLE.
 *
 * @param[in,out] _parser  the parser.
 * @param[in]     _hook    the hook; NULL for none, as at first.
 * @param[in]     _ctx     the hook's context, given it first at each call; the
 *                         parser neither reads nor frees it.
 */
D_ARG_PARSER_API
void
d_arg_parser_set_setting_hook(
    struct dj_arg_parser* _parser,
    dj_arg_setting_fn     _hook,
    void*                 _ctx
);


//==============================================================================
// 7.  ERRORS
//==============================================================================

// 7.1    The last parse
//------------------------------------------------------------------------------
// 7.1.1
// d_arg_parser_error
/**
 * @brief What the last parse ended with.
 *
 * @param[in] _parser  the parser; may be NULL.
 * @return the error, D_ARG_OK for a parse that did not fail, valid until the
 *         next parse, clear or release; NULL for a NULL parser.
 */
D_ARG_PARSER_API
const struct dj_arg_error*
d_arg_parser_error(
    const struct dj_arg_parser* _parser
);

// 7.2    Definitions
//------------------------------------------------------------------------------
//   A definition that fails - a bad name, a name taken, a copy that could not
// be made - returns its failure and records it as the parser's definition
// error, unless one is recorded already: the first is kept. Every parse
// reports it, without parsing, until it is cleared, as CLI11 throws it where
// the definition is made.

// 7.2.1
// d_arg_parser_definition_error
/**
 * @brief The parser's definition error, the first definition that failed.
 *
 * @param[in] _parser  the parser; may be NULL.
 * @return the error, D_ARG_OK when there is none; NULL for a NULL parser.
 */
D_ARG_PARSER_API
const struct dj_arg_error*
d_arg_parser_definition_error(
    const struct dj_arg_parser* _parser
);

// 7.2.2
// d_arg_parser_clear_definition_error
/**
 * @brief Forgets a parser's definition error, so that parses go on.
 *
 * @param[in,out] _parser  the parser; may be NULL.
 * @post a pointer to the error's message is invalid.
 */
D_ARG_PARSER_API
void
d_arg_parser_clear_definition_error(
    struct dj_arg_parser* _parser
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_CLI_ARG_PARSER_H
