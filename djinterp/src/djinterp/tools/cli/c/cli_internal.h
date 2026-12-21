/*******************************************************************************
* djinterp [tools]                                                cli_internal.h
*
* Private helpers shared by the command-line kit's C sources.
*   What the kit asks of the operating system - terminals, the standard
* streams, the environment, the program's own file and loadable modules -
* answered in cli_system.c, the one source that includes a system header;
* then the text the other sources share: words in lower case, and the
* wrapping help and diagnostics are written with; and what `--version
* --verbose` says of a program's modules. Not installed, and not part of the
* public interface. Every block these return is the kit's, from
* D_INTERNAL_CLI_MALLOC, to be freed with D_INTERNAL_CLI_FREE.
*   Section 1 is defined in cli_system.c, section 2 in cli_program.c, and
* section 3 in cli_plugin.c.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/cli/c/cli_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SYSTEM
    ----------
    1.  Terminals
         1.  d_cli_internal_is_terminal
         2.  d_cli_internal_take_sequences
         3.  d_cli_internal_terminal_columns
    2.  The standard streams
         1.  d_cli_internal_binary_streams
         2.  d_cli_internal_write_stream
    3.  The environment
         1.  d_cli_internal_getenv
         2.  d_cli_internal_main_arguments
    4.  The program's file
         1.  d_cli_internal_executable
         2.  d_cli_internal_directory_end
         3.  d_cli_internal_stem_length
    5.  Modules
         1.  d_cli_internal_module_open
         2.  d_cli_internal_module_entry
         3.  d_cli_internal_module_close
    6.  Errors and files
         1.  D_INTERNAL_CLI_ERROR_TEXT
         2.  d_cli_internal_error_text
         3.  d_cli_internal_mode_kind
    7.  Privileges
         1.  d_cli_internal_privileged
         2.  d_cli_internal_privileged_pretend
2.  TEXT
    ----
    1.  Copies
         1.  d_cli_internal_copy
    2.  Words
         1.  d_cli_internal_lower_first
3.  THE VERSION
    -----------
    1.  Modules
         1.  d_cli_internal_modules_said
4.  HELP
    ----
    1.  The parser's layout
         1.  d_cli_internal_parser_layout
    2.  The exit statuses
         1.  D_CLI_INTERNAL_EXIT_MEANINGS
             dj_cli_internal_exit_meanings
*/

#ifndef DJINTERP_TOOLS_CLI_C_CLI_INTERNAL_H
#define DJINTERP_TOOLS_CLI_C_CLI_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_common.h"  // dj_arg_buffer
#include "../../../../../inc/djinterp/tools/cli/c/cli_plugin.h"  // dj_cli_plugin_entry_fn, dj_cli_program
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE SYSTEM
//==============================================================================

// 1.1    Terminals
//------------------------------------------------------------------------------
// 1.1.1
// d_cli_internal_is_terminal
/**
 * @brief Tells whether a standard stream is a terminal.
 *
 * @note Does not fail.
 *
 * @param[in] _stream  a dj_cli_stream value.
 * @return true for a terminal: a console on Windows; false for anything
 *         else, and on a system that cannot tell.
 */
bool
d_cli_internal_is_terminal(
    int _stream
);

// 1.1.2
// d_cli_internal_take_sequences
/**
 * @brief Asks the terminal a standard stream is to take ANSI sequences, and
 *        says whether it does: a Windows console with virtual terminal
 *        processing turned on, which this turns on; every POSIX terminal.
 *
 * @param[in] _stream  a dj_cli_stream value.
 * @return `true` if it does; `false` for a stream that is no terminal.
 */
bool
d_cli_internal_take_sequences(
    int _stream
);

// 1.1.3
// d_cli_internal_terminal_columns
/**
 * @brief Says how many columns the terminal standard output is has.
 *
 * @return the columns, or 0 when it is no terminal or cannot say.
 */
size_t
d_cli_internal_terminal_columns(void);

// 1.2    The standard streams
//------------------------------------------------------------------------------
// 1.2.1
// d_cli_internal_binary_streams
/**
 * @brief Puts the three standard streams in binary mode where the C runtime
 *        translates line ends - Windows - once; nothing elsewhere.
 */
void
d_cli_internal_binary_streams(void);

// 1.2.2
// d_cli_internal_write_stream
/**
 * @brief Writes bytes to standard output or standard error: through
 *        WriteConsoleW to a Windows console, as UTF-8 converted, a sequence
 *        split across two writes kept for the second; as bytes, flushed, to
 *        anything else.
 *
 * @param[in] _stream  D_CLI_STREAM_OUTPUT or D_CLI_STREAM_ERROR.
 * @param[in] _data    the bytes.
 * @param[in] _size    how many.
 * @return how many were taken: all, or fewer on failure.
 */
size_t
d_cli_internal_write_stream(
    int         _stream,
    const void* _data,
    size_t      _size
);

// 1.3    The environment
//------------------------------------------------------------------------------
// 1.3.1
// d_cli_internal_getenv
/**
 * @brief Reads an environment variable's value in UTF-8, into a block of the
 *        kit's.
 *
 * @param[in]  _name   the variable's name.
 * @param[out] _value  receives the value, the caller's to free with d_cli_free;
                       NULL when the variable is unset or could not be read.
 * @return 0; or ENOMEM when there was no room for the value - or, on Windows,
 *         for its name, or a value that is no UTF-16 to convert - so that a
 *         caller can tell a variable it could not read from one not set.
 */
int
d_cli_internal_getenv(
    const char* _name,
    char**      _value
);

// 1.3.2
// d_cli_internal_main_arguments
/**
 * @brief Says whether arguments are the ones the C runtime gave main - as many,
 *        each the same text - which on Windows it made from the process's wide
 *        command line in the ANSI code page, so that they are worth taking
 *        again from that line in UTF-8.
 *
 * @param[in] _argc  how many arguments.
 * @param[in] _argv  the arguments.
 * @return `true` if they are; `false` for any others - a module's, a test's, a
 *         list a program made - and everywhere but Windows, where nothing is
 *         taken again.
 */
bool
d_cli_internal_main_arguments(
    int                _argc,
    const char* const* _argv
);

// 1.4    The program's file
//------------------------------------------------------------------------------
// 1.4.1
// d_cli_internal_executable
/**
 * @brief Finds the program's own file: d_cli_executable_path's work.
 *
 * @param[in]  _argv0  the program's name, as main was given it.
 * @param[out] _path   receives the path, in a block of the kit's.
 * @return 0, or an errno value.
 */
int
d_cli_internal_executable(
    const char* _argv0,
    char**      _path
);

// 1.4.2
// d_cli_internal_directory_end
/**
 * @brief Where the directory part of a path ends: its last `/`, or on
 *        Windows its last `/` or `\\`, whichever is later. Elsewhere a
 *        `\\` is part of a name, as any other character is.
 *
 * @param[in] _path  the path.
 * @return the separator, or NULL when the path has none.
 */
const char*
d_cli_internal_directory_end(
    const char* _path
);

// 1.4.3
// d_cli_internal_stem_length
/**
 * @brief How much of a program's file name names the program: all of it,
 *        less `.exe` in any case on Windows.
 *
 * @param[in] _file  the file's name, without its directory.
 * @return the length.
 */
size_t
d_cli_internal_stem_length(
    const char* _file
);

// 1.5    Modules
//------------------------------------------------------------------------------
// 1.5.1
// d_cli_internal_module_open
/**
 * @brief Opens a module, every symbol resolved at once and its own kept to
 *        itself.
 *
 * @param[in]     _path    the module's file.
 * @param[out]    _module  receives the module; NULL on failure.
 * @param[in,out] _why     the buffer the system's words are appended to on
                           failure.
 * @return D_ARG_OK; D_ARG_ERROR_FILE where the system would not open it; or
 *         D_ARG_ERROR_OUT_OF_MEMORY where there was no room for the name the
 *         system takes - Windows' UTF-16.
 */
int
d_cli_internal_module_open(
    const char*           _path,
    void**                _module,
    struct dj_arg_buffer* _why
);

// 1.5.2
// d_cli_internal_module_entry
/**
 * @brief Finds a module's D_CLI_PLUGIN_ENTRY_NAME.
 *
 * @param[in] _module  the module.
 * @return the entry point, or NULL.
 */
dj_cli_plugin_entry_fn
d_cli_internal_module_entry(
    void* _module
);

// 1.5.3
// d_cli_internal_module_close
/**
 * @brief Closes a module d_cli_internal_module_open opened.
 *
 * @param[in,out] _module  the module; NULL is ignored.
 */
void
d_cli_internal_module_close(
    void* _module
);

// 1.6    Errors and files
//------------------------------------------------------------------------------
// 1.6.1
// D_INTERNAL_CLI_ERROR_TEXT
//   constant: the bytes a buffer for d_cli_internal_error_text takes to hold
// any system's words for an errno value, as string_fn's own buffer does.
#define D_INTERNAL_CLI_ERROR_TEXT 256

// 1.6.2
// d_cli_internal_error_text
/**
 * @brief Writes the system's words for an errno value.
 *
 * @param[in]  _errnum  the errno value.
 * @param[out] _buffer  receives the words.
 * @param[in]  _size    its room in bytes.
 * @return `_buffer`; "unknown error" where the words do not fit.
 */
const char*
d_cli_internal_error_text(
    int    _errnum,
    char*  _buffer,
    size_t _size
);

// 1.6.3
// d_cli_internal_mode_kind
/**
 * @brief Says what a file's mode, as d_file_mode reports it, is.
 *
 * @param[in] _mode  the mode.
 * @return 1 for a regular file, 2 for a directory, 0 for anything else.
 */
int
d_cli_internal_mode_kind(
    uint32_t _mode
);

// 1.7    Privileges
//------------------------------------------------------------------------------
// 1.7.1
// d_cli_internal_privileged
/**
 * @brief Says whether the process runs with privileges its caller lacks -
 *        set-user-ID, set-group-ID or capabilities - by D_ENV_CLI_PRIVILEGE's
 *        way.
 *
 * @return `true` if it does; `false` where the platform has none (cfg_cli.h,
 *         1.6).
 */
bool
d_cli_internal_privileged(void);

#if defined(D_TESTING)
#if (D_TESTING == 1)
// 1.7.2
// d_cli_internal_privileged_pretend
/**
 * @brief Makes d_cli_internal_privileged answer as given until it is given -1.
 *
 * @note Testing builds only.
 *
 * @param[in] _answer  1, 0, or -1 for the system's own answer again.
 */
void
d_cli_internal_privileged_pretend(
    int _answer
);
#endif  // D_TESTING
#endif  // defined(D_TESTING)


//==============================================================================
// 2.  TEXT
//==============================================================================

// 2.1    Copies
//------------------------------------------------------------------------------
// 2.1.1
// d_cli_internal_copy
/**
 * @brief Copies a C string into a block of the kit's.
 *
 * @param[in] _text  the string, or NULL.
 * @return the copy, the caller's to free with d_cli_free; NULL for NULL, or
 *         when there is no room.
 */
char*
d_cli_internal_copy(
    const char* _text
);

// 2.2    Words
//------------------------------------------------------------------------------
// 2.2.1
// d_cli_internal_lower_first
/**
 * @brief Says whether a message's first letter should be lowered for the GNU
 *        shape: an ASCII capital followed by a small letter - `The following`,
 *        not `SHEET` or `--level`.
 *
 * @param[in] _text    the message.
 * @param[in] _length  its length.
 * @return `true` if it should.
 */
bool
d_cli_internal_lower_first(
    const char* _text,
    size_t      _length
);


//==============================================================================
// 3.  THE VERSION
//==============================================================================

// 3.1    Modules
//------------------------------------------------------------------------------
// 3.1.1
// d_cli_internal_modules_said
/**
 * @brief Appends, for each of a program's commands that is a module, in the
 *        order they were added, where `--version --verbose` says it would be
 *        loaded from.
 *
 * @note `NAME module: PATH`, `NAME module: not installed`, or, where the kit
 *       has no loader, `NAME module: built without plugins`.
 *
 * @param[in]     _program     the program.
 * @param[in]     _executable  the program's file, or NULL where it is not
                               known.
 * @param[in,out] _out         the buffer appended to.
 * @return D_ARG_OK, any failure to grow left in `_out`; or
 *         D_ARG_ERROR_OUT_OF_MEMORY when there was no room to look, which says
 *         nothing of whether a module is there.
 */
int
d_cli_internal_modules_said(
    const struct dj_cli_program* _program,
    const char*                  _executable,
    struct dj_arg_buffer*        _out
);


//==============================================================================
// 4.  HELP
//==============================================================================

// 4.1    The parser's layout
//------------------------------------------------------------------------------
// 4.1.1
// d_cli_internal_parser_layout
/**
 * @brief Gives a formatter that keeps the argument parser's own layout the one
 *        step the kit adds to it: on every page of a program that reads
 *        response files, `@FILE` last in the OPTIONS group, laid out as an
 *        option is (ruling cli-taken 84).
 *
 * @note Where the parser reads no response files, nothing changes.
 *
 * @param[in,out] _formatter  the formatter, whose context must be the program.
 */
void
d_cli_internal_parser_layout(
    struct dj_arg_formatter* _formatter
);

// 4.2    The exit statuses
//------------------------------------------------------------------------------
// 4.2.1
// D_CLI_INTERNAL_EXIT_MEANINGS, dj_cli_internal_exit_meanings
//   constant: what each exit status of a program the kit made means
// (GRAMMAR.html, section 8), as the root's help says it and the description
// gives it (cli_help.h): one for each of D_CLI_EXIT_OK, _NO and _TROUBLE.
#define D_CLI_INTERNAL_EXIT_MEANINGS 3u

extern const char* const
    dj_cli_internal_exit_meanings[D_CLI_INTERNAL_EXIT_MEANINGS];

D_EXTERN_C_END


#endif  // DJINTERP_TOOLS_CLI_C_CLI_INTERNAL_H
