/*******************************************************************************
* djinterp [tools]                                           djinterp_commands.c
*
* The djinterp program's 0.8 preview, declared in djinterp_commands.h.
*   The program registers every core djin - parse's, desc's, the environment
* printer's and the log's - and awk's frame (dframe.h), before it runs; where
* it is built with dawk's interpreter (D_CFG_DJINTERP_AWK), awk's djin too,
* which names the frame, and whose `run` runs an awk program; and the kit
* starts the run's settings at the program's first parse, so a command's work
* finds the registry whole: those djins and the frame, the kit's, the root's
* variables, and every binding from the user's file, the environment and the
* command line. `list` and `describe` are the djin records' text writers
* (modules/interp/c/djin.h); `describe --format=json` runs their fact
* describers (djin_desc.h) through desc's JSON machine, and `describe DJIN
* COMMAND` describes one command. The program registers the records of the
* djins it is built with, desc's among them, and makes each with commands a
* command group of its parser: `djinterp DJIN COMMAND` reaches the command's
* own options and operands, as its define added them, and its work fills the
* call record and runs it (DESIGN.html 6.2 and 6.4). `get` writes each setting
* as a statement d_option_env_load reads back, with d_option_env_format_quoted,
* and, at `--show-origin`, where its value came from and what lies under it.
* `set` checks each setting as the file will bind it and binds it for the run,
* so that a name or a value the setting does not take is refused before
* anything is written, then writes the user's file whole, under each setting's
* canonical name, as the run reads the file: in every program's lines, or in
* `--section`'s program's. With `--unchecked`, a setting of a djin the program
* does not register - another program's, told as the kit tells the file's lines
* - is written as given, its name's shape checked and its value quoted as the
* option core quotes a text, and said to be unchecked; its own program judges
* it when it runs. A line among them that sets the same name alone is replaced;
* the new statements go after the last statement of every program's first
* lines, before the first header, or of the program's last section, which is
* made at the file's end where it has none; and a line kept after them that
* sets the same name for a program that reads them is said, by its line, since
* that program reads it last. The headers are kept as the file's structure even
* in a run that reads it as one part (`cli.settings_sections` false), so that
* no other program's lines are taken for this one's. Results go through the
* kit's watched output (d_cli_program_watched), so that an output that refuses
* them is said with the system's reason.
*   Where it is built with the interpreter (D_CFG_DJINTERP_SCRIPTS), the root
* has -c LINE, -i and a SCRIPT operand, and the run with no command reads a
* script and runs it with the djins' commands (djinterp_script.h): -c's line,
* SCRIPT's file or, as `-`, standard input's text, else standard input at
* the prompt where it is a terminal or -i asks, or its text, whole. Each of
* the three excludes the others, and the root's final callback refuses each
* given with a command. A script has the program's own commands too, as a
* record no set registers: `list`, `describe` and `get` run their work with
* the program's output the call's and each error the kit says made the
* call's, said at the statement's place; `set` binds each setting from the
* command line, for the session, and writes no file (DESIGN.html 6.4).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/djinterp/djinterp_commands.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./djinterp_commands.h"  // corresponding header
// std
#include <errno.h>    // ENOENT, ENOTDIR, ENOMEM, errno
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // fwrite, snprintf, stderr
#include <stdlib.h>   // the hooks' malloc and free
#include <string.h>   // memchr, memcmp, memcpy, strlen
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/c/desc/desc_djin.h"  // desc's record
#include "../../../../inc/djinterp/c/desc/desc_machines.h"  // JSON
#include "../../../../inc/djinterp/c/desc/desc_options.h"  // desc's djin
#include "../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_is_terminal_stream
#include "../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_create_parents
#include "../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_read_all
#include "../../../../inc/djinterp/c/filesys/file_path.h"  // d_path_dirname
#include "../../../../inc/djinterp/c/log/log.h"  // the log's djin
#include "../../../../inc/djinterp/modules/interp/c/awk_djin.h"  // awk's record
#include "../../../../inc/djinterp/modules/interp/c/djin.h"  // the records
#include "../../../../inc/djinterp/modules/interp/c/djin_desc.h"  // as facts
#include "../../../../inc/djinterp/modules/parse/c/settings.h"  // parse's djin
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // commands
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // options
#include "../../../../inc/djinterp/c/option/option_env.h"  // frames
#include "../../../../inc/djinterp/c/option/option_env_registry.h"  // registry
#include "../../../../inc/djinterp/c/util/sink_common.h"  // d_sink_emit
#include "../../../../inc/djinterp/c/util/dvalue.h"  // the call's value
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"  // dj_ostream
#include "../../../../inc/djinterp/config/tools/cli/cfg_cli.h"  // the kit's hooks
#include "../../../../inc/djinterp/env/env_printer.h"  // the printer's djin
#include "../../../../inc/djinterp/tools/cli/c/cli_help.h"  // the description
#include "../../../../inc/djinterp/tools/cli/c/cli_io.h"  // files
#include "../../../../inc/djinterp/tools/cli/c/cli_settings.h"  // the user's file
#include "../../../../inc/djinterp/tools/dawk/dframe.h"  // awk's frame
#include "./djinterp_script.h"  // scripts
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, int64_t,
                                                       // uint32_t, INT64_MAX,
                                                       // INT64_MIN


//==============================================================================
// 1.  THE PROGRAM'S DJINS
//==============================================================================

// D_CFG_DJINTERP_AWK
//   knob: 1 where the program is built with dawk's interpreter, as its leaf
// builds it where the C library declares popen: awk's djin is registered,
// and `djinterp awk run` runs an awk program; 0, the default, registers
// awk's frame alone, its settings and no command.
#ifndef D_CFG_DJINTERP_AWK
    #define D_CFG_DJINTERP_AWK 0
#endif

// D_CFG_DJINTERP_SCRIPTS
//   knob: 1 where the program is built with the interpreter, as its leaf
// builds it where a C++ compiler is found: a run with no command runs a
// script of the command language - -c LINE, a FILE, or standard input, at
// the prompt where that is a terminal or -i asks (djinterp_script.h); 0,
// the default, the 0.8 program, whose run needs a command.
#ifndef D_CFG_DJINTERP_SCRIPTS
    #define D_CFG_DJINTERP_SCRIPTS 0
#endif

// D_INTERNAL_DJINTERP_ROOM
//   constant: the room for a line the program writes, a value, a name.
#define D_INTERNAL_DJINTERP_ROOM 512u

// D_INTERNAL_DJINTERP_DJINS
//   constant: the most djins the program's set holds.
#define D_INTERNAL_DJINTERP_DJINS 16u

// D_INTERNAL_DJINTERP_LAYERS
//   constant: the most layers of a setting `get --show-origin` shows: as
// many as the option core lists (option_env.c keeps the top 64), far more
// than a frame chain of the program's can bind - a binding from each of
// five sources, in two scopes, a frame. Past them the default's line comes
// from the row.
#define D_INTERNAL_DJINTERP_LAYERS 64u

// dj_internal_djinterp_reserved
//   constant: the names the program keeps for its own commands and the
// kit's, and those of its manual's pages in sections 5 and 7, which a
// djin's page, djinterp-NAME(1), would otherwise share: djinterp-settings(5),
// djinterp-cli(7) and djinterp-language(7).
static const char* const dj_internal_djinterp_reserved[] =
{
    "list", "describe", "get", "set", "help", "completion",
    "settings", "cli", "language", NULL
};

// dj_internal_djinterp_room, dj_internal_djinterp_set
//   variables: the program's djins: the room and the set over it.
static const struct dj_djin*
    dj_internal_djinterp_room[D_INTERNAL_DJINTERP_DJINS];
static struct dj_djin_set dj_internal_djinterp_set;

/**
 * @brief Writes text to the program's output, whole, or says that it could not,
 *        with the reason the output gave.
 *
 * @param[in] _program  the program.
 * @param[in] _text     the text.
 * @param[in] _size     how many bytes.
 * @return `true` if the output took it all.
 */
static
bool
d_internal_djinterp_put(
    const struct dj_cli_program* _program,
    const char*                  _text,
    size_t                       _size
)
{
    struct dj_cli_watch       watch = {0};
    const struct dj_pack_sink out   = d_cli_program_watched(_program,
                                                            &watch);

    // the sink took the whole text
    if (d_sink_emit(out,
                    _text,
                    _size) == 1)
    {
        return true;
    }

    (void)d_cli_output_error(_program,
                             &watch);

    return false;
}


//==============================================================================
// 2.  LIST AND DESCRIBE
//==============================================================================

/**
 * @brief `list`'s work: the djins, then the frames no djin names, a line each.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  the command, as the parse left it.
 * @param[in]     _context  unused.
 * @return D_CLI_EXIT_OK, or the output's failure, said.
 */
static
int
d_internal_djinterp_work_list(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    struct dj_cli_watch       watch = {0};
    const struct dj_pack_sink out   = d_cli_program_watched(_program,
                                                            &watch);

    (void)_command;
    (void)_context;

    // the list, one djin a line; a refused write is said
    if (d_djin_write_list(&dj_internal_djinterp_set,
                          out) != 0)
    {
        return d_cli_output_error(_program,
                                  &watch);
    }

    return D_CLI_EXIT_OK;
}

/**
 * @brief Writes a description as JSON of the shape D_DJIN_DESC_SHAPE names,
 *        through a stream over the watched output.
 *
 * @param[in,out] _program    the program.
 * @param[in]     _describer  the describer of the object.
 * @param[in]     _object     the object described.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_TROUBLE where the stream could not be made;
 *         or what the output refused, said.
 */
static
int
d_internal_djinterp_json(
    struct dj_cli_program* _program,
    fn_desc_describer      _describer,
    const void*            _object
)
{
    const struct dj_desc_machine* const machine = d_desc_json_machine();

    // a build without the JSON machine cannot describe
    if (machine == NULL)
    {
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_ERROR,
                     "this build has no JSON (D_CFG_DESC_MACHINES)");

        return D_CLI_EXIT_TROUBLE;
    }

    struct dj_cli_watch watch                          = {0};
    struct dj_ostream   os                             = {0};
    unsigned char       room[D_INTERNAL_DJINTERP_ROOM] = {0};

    // the stream onto the program's output, through the room here
    if ( (d_ostream_init(&os,
                         d_cli_program_watched(_program,
                                               &watch),
                         NULL,
                         0) == 0) ||
         (d_ostream_set_buffer(&os,
                               room,
                               sizeof(room)) == 0) )
    {
        return d_cli_output_error(_program,
                                  &watch);
    }

    struct dj_desc_json_state state = {0};

    d_desc_json_init(&state,
                     &os,
                     D_DESC_JSON_PRETTY | D_DESC_JSON_NEWLINE);
    d_desc_json_shape(&state,
                      D_DJIN_DESC_SHAPE);

    struct dj_desc_sink sink = {0};

    d_desc_sink_init(&sink,
                     machine,
                     &state);
    (void)d_desc_run(&sink,
                     _describer,
                     _object);
    const int32_t held = d_ostream_close(&os);

    return (held != 0) ? D_CLI_EXIT_OK
                       : d_cli_output_error(_program,
                                            &watch);
}

/**
 * @brief Reads --format: whether describe writes JSON, text by default.
 *
 * @param[in]  _command  `describe`.
 * @param[out] _value    receives --format's values, the value the first of
 *                      them where one was given.
 * @return 1 for json, 0 for text or none, -1 for a value it does not take.
 */
static
int
d_internal_djinterp_format(
    struct dj_arg_command*      _command,
    const struct dj_pack_text** _value
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const value =
        d_arg_option_values(d_arg_command_option(_command,
                                                 "--format"),
                            &count);

    *_value = value;

    // no --format: text
    if (count == 0u)
    {
        return 0;
    }

    // json, else text, else a value it does not take
    if ( (value->length == 4u) &&
         (memcmp(value->data,
                 "json",
                 4u) == 0) )
    {
        return 1;
    }

    return ( (value->length == 4u) &&
             (memcmp(value->data,
                     "text",
                     4u) == 0) ) ? 0 : -1;
}

/**
 * @brief Describes one of a djin's commands: its name and summary, as text or
 *        JSON.
 *
 * @param[in,out] _program    the program.
 * @param[in]     _command    `describe`.
 * @param[in]     _djin       the djin, or NULL where the name names a frame
                              alone.
 * @param[in]     _djin_name  the name the djin was asked for by.
 * @param[in]     _name       the command's name.
 * @param[in]     _json       whether to write JSON.
 * @return D_CLI_EXIT_OK; a usage error, said, for a command the djin does not
 *         have; or what the output refused, said.
 */
static
int
d_internal_djinterp_describe_command(
    struct dj_cli_program*     _program,
    struct dj_arg_command*     _command,
    const struct dj_djin*      _djin,
    const struct dj_pack_text* _djin_name,
    const struct dj_pack_text* _name,
    int                        _json
)
{
    struct dj_djin_command_of of = {0};

    of.djin    = _djin;
    of.command = (_djin != NULL)
                 ? d_djin_command_find(_djin,
                                       _name->data,
                                       _name->length)
                 : NULL;

    // a command the djin does not have
    if (of.command == NULL)
    {
        return d_cli_usage_error(_program,
                                 _command,
                                 "'%.*s' has no command '%.*s'",
                                 (int)_djin_name->length,
                                 _djin_name->data,
                                 (int)_name->length,
                                 _name->data);
    }

    // the command as JSON, else as two lines of text
    if (_json != 0)
    {
        return d_internal_djinterp_json(_program,
                                        d_djin_command_describer,
                                        &of);
    }

    char      line[D_INTERNAL_DJINTERP_ROOM] = {0};
    const int made                           =
        snprintf(line,
                 sizeof(line),
                 "%s %s\n  %s\n",
                 _djin->name,
                 of.command->name,
                 (of.command->summary != NULL) ? of.command->summary : "");

    return ( (made > 0)                     &&
             ((size_t)made < sizeof(line))  &&
             (d_internal_djinterp_put(_program,
                                      line,
                                      (size_t)made)) )
           ? D_CLI_EXIT_OK
           : D_CLI_EXIT_TROUBLE;
}

/**
 * @brief `describe`'s work: a djin's description, or, for a frame no djin
 *        names, its settings; one of a djin's commands, given its name; as
 *        text, or as JSON at --format=json.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  the command, as the parse left it.
 * @param[in]     _context  unused.
 * @return D_CLI_EXIT_OK; a usage error, said, for a format or a name it does
 *         not take; or what the output refused, said.
 */
static
int
d_internal_djinterp_work_describe(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const name =
        d_arg_option_values(d_arg_command_option(_command,
                                                 "DJIN"),
                            &count);
    const struct dj_pack_text*       format = NULL;
    const int                        json = d_internal_djinterp_format(_command,
                                                                       &format);

    (void)_context;

    // a --format value describe does not take
    if (json < 0)
    {
        return d_cli_usage_error(_program,
                                 _command,
                                 "'%.*s' is not a format: text or json",
                                 (int)format->length,
                                 format->data);
    }

    // no DJIN to describe
    if (count == 0u)
    {
        return d_cli_usage_error(_program,
                                 _command,
                                 "DJIN is required");
    }

    const struct dj_djin* const       djin  =
        d_djin_set_find(&dj_internal_djinterp_set,
                        name->data,
                        name->length);
    const struct dj_option_env* const frame = (djin == NULL)
                                        ? d_option_env_registry_find(
                                              d_option_env_registry(),
                                              name->data,
                                              name->length)
                                        : NULL;

    // neither a djin nor a frame of that name
    if ( (djin == NULL) &&
         (frame == NULL) )
    {
        return d_cli_usage_error(_program,
                                 _command,
                                 "no djin is named '%.*s'",
                                 (int)name->length,
                                 name->data);
    }

    size_t                           given = 0u;
    const struct dj_pack_text* const which =
        d_arg_option_values(d_arg_command_option(_command,
                                                 "COMMAND"),
                            &given);

    // a COMMAND given: that command alone
    if (given != 0u)
    {
        return d_internal_djinterp_describe_command(_program,
                                                    _command,
                                                    djin,
                                                    name,
                                                    which,
                                                    json);
    }

    // the djin, or the frame alone, as JSON
    if (json != 0)
    {
        return (djin != NULL)
               ? d_internal_djinterp_json(_program,
                                          d_djin_describer,
                                          djin)
               : d_internal_djinterp_json(_program,
                                          d_djin_frame_describer,
                                          frame);
    }

    struct dj_cli_watch       watch = {0};
    const struct dj_pack_sink out   = d_cli_program_watched(_program,
                                                            &watch);
    const int                 wrote = (djin != NULL)
                ? d_djin_write_description(djin,
                                           out)
                : d_djin_write_frame(frame,
                                     out);

    return (wrote == 0) ? D_CLI_EXIT_OK
                        : d_cli_output_error(_program,
                                             &watch);
}

/**
 * @brief Gives `describe` its operands and option: DJIN, the djin to
 *        describe; COMMAND, one of its commands alone; and --format.
 *
 * @param[in,out] _describe  `describe`, of the program or of a script.
 * @return `true` if each was added.
 */
static
bool
d_internal_djinterp_options_describe(
    struct dj_arg_command* _describe
)
{
    struct dj_arg_option* const djin   =
        d_arg_command_add_option(_describe,
                                 "DJIN",
                                 "the djin to describe");
    struct dj_arg_option* const which  =
        d_arg_command_add_option(_describe,
                                 "COMMAND",
                                 "one of the djin's commands, to describe "
                                 "it alone");
    struct dj_arg_option* const format =
        d_arg_command_add_option(_describe,
                                 "--format",
                                 "text, or json: an object of the shape "
                                 D_DJIN_DESC_SHAPE);

    // each added
    if ( (djin == NULL)   ||
         (which == NULL)  ||
         (format == NULL) )
    {
        return false;
    }

    d_arg_option_set_required(djin,
                              true);
    d_arg_option_set_expected_range(which,
                                    0,
                                    1);
    (void)d_arg_option_set_type_name(format,
                                     "FORMAT");

    return true;
}


//==============================================================================
// 3.  GET
//==============================================================================

// dj_internal_djinterp_setting
//   struct: a setting found: its frame, scope and variable, and its row.
struct dj_internal_djinterp_setting
{
    struct dj_option_env*           frame;
    uint32_t                        scope;
    uint32_t                        var;
    const struct dj_option_env_var* row;
};

/**
 * @brief Finds a setting by its full name: in the frame the registry gives the
 *        name, first as written, then, in a djin, after the djin's own name.
 *
 * @param[in]  _name   the full name.
 * @param[in]  _size   its length.
 * @param[out] _found  receives the setting: its frame, scope, variable and row,
                       the row NULL where there is none.
 * @return `true` if the name names a setting.
 */
static
bool
d_internal_djinterp_find(
    const char*                          _name,
    size_t                               _size,
    struct dj_internal_djinterp_setting* _found
)
{
    struct dj_option_env_registry* const registry = d_option_env_registry();
    struct dj_option_env* const          frame    =
        d_option_env_registry_target(registry,
                                     _name,
                                     _size);

    // no frame for the name
    if (frame == NULL)
    {
        return false;
    }

    struct dj_option_result found = d_option_env_resolve(frame,
                                                         _name,
                                                         _size,
                                                         &_found->scope);
    const char* const       dot   =
        (const char*)memchr(_name,
                            '.',
                            _size);

    // in a djin's frame, the name after the djin's own
    if ( (!found.is_ok)  &&
         (dot != NULL)   &&
         (frame != d_option_env_registry_frame(registry)) )
    {
        found = d_option_env_resolve(frame,
                                     dot + 1,
                                     _size - (size_t)(dot + 1 - _name),
                                     &_found->scope);
    }

    _found->frame = frame;
    _found->var   = (found.is_ok) ? (uint32_t)found.payload.value : 0u;
    _found->row   = (found.is_ok) ? d_option_env_var_at(frame,
                                                        _found->var)
                                  : NULL;

    return (_found->row != NULL);
}

/**
 * @brief Names where a value came from, in a word or two.
 *
 * @param[in] _source  a D_OPTION_ENV_SOURCE_ value.
 * @return "program", "file", "environment", "command line" or "override";
 *         "default" for any other value.
 */
static
const char*
d_internal_djinterp_source_word(
    int32_t _source
)
{
    switch (_source)
    {
        case D_OPTION_ENV_SOURCE_PROGRAM:      return "program";
        case D_OPTION_ENV_SOURCE_FILE:         return "file";
        case D_OPTION_ENV_SOURCE_ENVIRONMENT:  return "environment";
        case D_OPTION_ENV_SOURCE_COMMAND_LINE: return "command line";
        case D_OPTION_ENV_SOURCE_OVERRIDE:     return "override";
        default:                               return "default";
    }
}

// forward declarations
/**
 * @brief Writes a value no setting here takes as text the file reads back as
 *        given: quoted, with the option core's escapes, where it must be.
 *
 * @param[in]  _value     the value.
 * @param[in]  _size      its length.
 * @param[out] _buffer    receives the text, ended by a NUL.
 * @param[in]  _capacity  the room at `_buffer`.
 * @return how long the text is, or 0 when it does not fit.
 */
static
size_t
d_internal_djinterp_quoted(
    const char* _value,
    size_t      _size,
    char*       _buffer,
    size_t      _capacity
);

/**
 * @brief Writes a text setting's value in double quotes, with the option
 *        core's escapes, so that a line break in it keeps its line whole.
 *
 * @param[in]  _text      the text; null for one unset.
 * @param[out] _buffer    receives it.
 * @param[in]  _capacity  the buffer's size.
 *
 * "unset" for a null text, and "..." in quotes for one too long for the room.
 * A text the core writes bare needs no escape, and is put in quotes as it is.
 */
static
void
d_internal_djinterp_text_quoted(
    const char* _text,
    char*       _buffer,
    size_t      _capacity
)
{
    // a null text is unset
    if (_text == NULL)
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "unset");

        return;
    }

    const size_t size = d_internal_djinterp_quoted(_text,
                                                   strlen(_text),
                                                   _buffer,
                                                   _capacity);

    // too long for the room, said so; else written bare, needing no escape,
    // and quoted as it is
    if (size == 0u)
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "\"...\"");
    }
    else if (_buffer[0] != '"')
    {
        (void)snprintf(_buffer,
                       _capacity,
                       "\"%s\"",
                       _text);
    }

    return;
}

/**
 * @brief Writes a value as a statement writes it.
 *
 * @param[in]  _row       the setting the value is for.
 * @param[in]  _text      its text, for a text setting.
 * @param[in]  _integer   its integer, for an integer, a bool or a choice.
 * @param[in]  _real      its real, for a real.
 * @param[out] _buffer    receives the text.
 * @param[in]  _capacity  the buffer's size.
 *
 * A bool as true or false, a real to the last bit, a text in double quotes
 * with the option core's escapes, a choice or a named integer by its name, any
 * other integer as itself; "unset" for a null text, and "..." in quotes for a
 * text too long for the room.
 */
static
void
d_internal_djinterp_value_text(
    const struct dj_option_env_var* _row,
    const char*                     _text,
    int64_t                         _integer,
    double                          _real,
    char*                           _buffer,
    size_t                          _capacity
)
{
    const char* named = NULL;

    // the name the row gives the integer, where it gives one
    for (uint32_t i = 0u;
         ( (_row->names) &&
           (i < _row->name_count) );
         ++i)
    {
        named = (_row->names[i].value == _integer) ? _row->names[i].name
                                                   : named;
    }

    switch (_row->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            (void)snprintf(_buffer,
                           _capacity,
                           "%s",
                           (_integer != 0) ? "true" : "false");
            break;
        case D_OPTION_ENV_KIND_REAL:
            (void)snprintf(_buffer,
                           _capacity,
                           "%.17g",
                           _real);
            break;
        case D_OPTION_ENV_KIND_TEXT:
            d_internal_djinterp_text_quoted(_text,
                                            _buffer,
                                            _capacity);
            break;
        default:
            // a choice or a named integer by its name; else as itself
            if (named != NULL)
            {
                (void)snprintf(_buffer,
                               _capacity,
                               "%s",
                               named);
            }
            else
            {
                (void)snprintf(_buffer,
                               _capacity,
                               "%lld",
                               (long long)_integer);
            }

            break;
    }

    return;
}

/**
 * @brief Writes, under a setting's line, what lies under its value: each
 *        binding the one in force stands over, and the default, with the knob
 *        it came from.
 *
 * @param[in] _program  the program.
 * @param[in] _setting  the setting.
 * @return `true` if the output took every line.
 *
 * Where the frame's layers end with the default, that layer gives the default's
 * line; where they do not, the row gives it, so the lines are the same either
 * way.
 */
static
bool
d_internal_djinterp_origins(
    const struct dj_cli_program*               _program,
    const struct dj_internal_djinterp_setting* _setting
)
{
    struct dj_option_env_layer        layers[D_INTERNAL_DJINTERP_LAYERS] = {0};
    const struct dj_option_env_value* bottom = NULL;
    const size_t                      count =
        d_option_env_layers(_setting->frame,
                            _setting->scope,
                            _setting->var,
                            layers,
                            D_INTERNAL_DJINTERP_LAYERS);
    const size_t                      shown =
        (count == (size_t)-1)               ? 0u
      : (count < D_INTERNAL_DJINTERP_LAYERS) ? count
                                             : D_INTERNAL_DJINTERP_LAYERS;
    char                              value[D_INTERNAL_DJINTERP_ROOM] = {0};
    char                              line[D_INTERNAL_DJINTERP_ROOM * 2u] = {0};
    bool                              held = true;
    int                               size = 0;

    // each binding under the one in force
    for (size_t i = 1u;
         ( (held) &&
           (i < shown) );
         ++i)
    {
        // the default's own layer is the last line, not one under it
        if (!layers[i].value.bound)
        {
            bottom = &layers[i].value;

            continue;
        }

        d_internal_djinterp_value_text(_setting->row,
                                       layers[i].value.text,
                                       layers[i].value.integer,
                                       layers[i].value.real,
                                       value,
                                       sizeof(value));
        size = snprintf(line,
                        sizeof(line),
                        "    under it   %s   (%s)\n",
                        value,
                        d_internal_djinterp_source_word(
                            layers[i].value.source));
        held = d_internal_djinterp_put(_program,
                                       line,
                                       (size_t)size);
    }

    // the default, last
    if ( (held) &&
         (shown > 0u) )
    {
        d_internal_djinterp_value_text(
            _setting->row,
            (bottom != NULL) ? bottom->text    : _setting->row->text,
            (bottom != NULL) ? bottom->integer : _setting->row->integer,
            (bottom != NULL) ? bottom->real    : _setting->row->real,
            value,
            sizeof(value));
        size = snprintf(line,
                        sizeof(line),
                        "    default    %s   (%s)\n",
                        value,
                        (_setting->row->knob) ? _setting->row->knob
                                              : "default");
        held = d_internal_djinterp_put(_program,
                                       line,
                                       (size_t)size);
    }

    return held;
}

/**
 * @brief Writes one setting's statement - a comment for a text that is unset,
 *        which loads as nothing - and, at `--show-origin`, its source and what
 *        lies under it.
 *
 * @param[in] _program  the program.
 * @param[in] _name     its full name.
 * @param[in] _size     the name's length.
 * @param[in] _setting  the setting.
 * @param[in] _origin   whether to say where its value came from.
 * @return `true` if the output took every line.
 */
static
bool
d_internal_djinterp_get_one(
    const struct dj_cli_program*               _program,
    const char*                                _name,
    size_t                                     _size,
    const struct dj_internal_djinterp_setting* _setting,
    bool                                       _origin
)
{
    char       value[D_INTERNAL_DJINTERP_ROOM] = {0};
    const bool unset = ( (_setting->row->kind ==
                          D_OPTION_ENV_KIND_TEXT) &&
                         (d_option_env_text(_setting->frame,
                                            _setting->scope,
                                            _setting->var) == NULL) );

    (void)d_option_env_format_quoted(_setting->frame,
                                     _setting->scope,
                                     _setting->var,
                                     value,
                                     sizeof(value));

    struct dj_option_env_value in_force = {0};

    (void)d_option_env_get(_setting->frame,
                           _setting->scope,
                           _setting->var,
                           &in_force);

    char line[D_INTERNAL_DJINTERP_ROOM * 2u] = {0};
    int  size                                = (unset)
                                               ? snprintf(line,
                                                          sizeof(line),
                                                          "# %.*s is unset",
                                                          (int)_size,
                                                          _name)
                                               : snprintf(line,
                                                          sizeof(line),
                                                          "%.*s = %s",
                                                          (int)_size,
                                                          _name,
                                                          value);
    size = (size > (int)sizeof(line) - 1) ? (int)sizeof(line) - 1 : size;

    // where it came from, at --show-origin
    if (_origin)
    {
        size += snprintf(line + size,
                         sizeof(line) - (size_t)size,
                         "  (%s)",
                         (in_force.bound)
                             ? d_internal_djinterp_source_word(
                                   in_force.source)
                             : (_setting->row->knob) ? _setting->row->knob
                                                     : "default");
        size = (size > (int)sizeof(line) - 2) ? (int)sizeof(line) - 2
                                              : size;
    }

    line[size++] = '\n';

    return ( (d_internal_djinterp_put(_program,
                                      line,
                                      (size_t)size)) &&
             ( (!_origin)         ||
               (!in_force.bound)  ||
               (d_internal_djinterp_origins(_program,
                                            _setting)) ) );
}

/**
 * @brief Writes every setting a frame declares itself, named in full: the
 *        root's by their names, a djin's after its own.
 *
 * @param[in] _program  the program.
 * @param[in] _frame    the frame.
 * @param[in] _root     whether it is the registry's root.
 * @param[in] _origin   whether to say where each value came from.
 * @return `true` if the output took every line.
 */
static
bool
d_internal_djinterp_get_frame(
    const struct dj_cli_program* _program,
    struct dj_option_env*        _frame,
    bool                         _root,
    bool                         _origin
)
{
    char                                name[D_INTERNAL_DJINTERP_ROOM] = {0};
    struct dj_internal_djinterp_setting setting                        = {0};
    bool                                held                           = true;

    // each of the frame's settings
    for (uint32_t k = 0u;
         ( (held) &&
           (k < _frame->var_count) );
         ++k)
    {
        const struct dj_option_env_var* const row  = _frame->vars[k];
        const int                             size = (_root)
                                                     ? snprintf(name,
                                                                sizeof(name),
                                                                "%s",
                                                                row->name)
                                                     : snprintf(name,
                                                                sizeof(name),
                                                                "%s.%s",
                                                                _frame->name,
                                                                row->name);

        // its full name, where it fits and names the setting
        if ( (size > 0)                     &&
             ((size_t)size < sizeof(name))  &&
             (d_internal_djinterp_find(name,
                                       (size_t)size,
                                       &setting)) )
        {
            held = d_internal_djinterp_get_one(_program,
                                               name,
                                               (size_t)size,
                                               &setting,
                                               _origin);
        }
    }

    return held;
}

/**
 * @brief `get`'s work: the settings named, or every one: the root's, then each
 *        djin's.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  the command, as the parse left it.
 * @param[in]     _context  unused.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_TROUBLE for a name that names no setting,
 *         said, or where the output failed.
 */
static
int
d_internal_djinterp_work_get(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    struct dj_option_env_registry* const registry = d_option_env_registry();
    const bool                           origin   =
        (d_arg_option_count(d_arg_command_option(_command,
                                                 "--show-origin")) > 0u);
    size_t                               count    = 0u;
    const struct dj_pack_text* const     names    =
        d_arg_option_values(d_arg_command_option(_command,
                                                 "NAME"),
                            &count);
    bool                                 held     = true;

    (void)_context;

    // no NAME: every setting, the program's own frame first
    if (count == 0u)
    {
        held =
            d_internal_djinterp_get_frame(_program,
                                          d_option_env_registry_frame(registry),
                                          true,
                                          origin);

        // then each djin's frame
        for (uint32_t i = 0u;
             ( (held) &&
               (i < d_option_env_registry_count(registry)) );
             ++i)
        {
            held =
                d_internal_djinterp_get_frame(_program,
                                              d_option_env_registry_at(registry,
                                                                       i),
                                              false,
                                              origin);
        }
    }

    struct dj_internal_djinterp_setting setting = {0};
    char                                why[D_INTERNAL_DJINTERP_ROOM] = {0};
    int                                 status = D_CLI_EXIT_OK;

    // each NAME given
    for (size_t i = 0u;
         ( (held) &&
           (i < count) );
         ++i)
    {
        // a setting: its line; anything else is said as absent
        if (d_internal_djinterp_find(names[i].data,
                                     names[i].length,
                                     &setting))
        {
            held = d_internal_djinterp_get_one(_program,
                                               names[i].data,
                                               names[i].length,
                                               &setting,
                                               origin);
            continue;
        }

        d_cli_settings_why((int32_t)D_OPTION_STATUS_KEY_ABSENT,
                           names[i].data,
                           names[i].length,
                           NULL,
                           why,
                           sizeof(why));
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_ERROR,
                     "%s",
                     why);
        status = D_CLI_EXIT_TROUBLE;
    }

    return (held) ? status : D_CLI_EXIT_TROUBLE;
}

/**
 * @brief Gives `get` its operands and flag: NAME, any number, and
 *        --show-origin.
 *
 * @param[in,out] _get  `get`, of the program or of a script.
 * @return `true` if each was added.
 */
static
bool
d_internal_djinterp_options_get(
    struct dj_arg_command* _get
)
{
    struct dj_arg_option* const names =
        d_arg_command_add_option(_get,
                                 "NAME",
                                 "a setting's full name");

    // each added
    if ( (names == NULL) ||
         (d_arg_command_add_flag(_get,
                                 "--show-origin",
                                 "say where each value came from, and "
                                 "what lies under it") == NULL) )
    {
        return false;
    }

    d_arg_option_set_expected_range(names,
                                    0,
                                    D_ARG_EXPECTED_UNLIMITED);

    return true;
}


//==============================================================================
// 4.  SET
//==============================================================================

// D_INTERNAL_DJINTERP_LINE_BLANK
//   constant: a line of the user's file, to `set`, that holds nothing but
// blanks.
#define D_INTERNAL_DJINTERP_LINE_BLANK     0

// D_INTERNAL_DJINTERP_LINE_COMMENT
//   constant: a line of the user's file, to `set`, that holds a comment
// alone.
#define D_INTERNAL_DJINTERP_LINE_COMMENT   1

// D_INTERNAL_DJINTERP_LINE_STATEMENT
//   constant: a line of the user's file, to `set`, that holds a statement,
// or more than one.
#define D_INTERNAL_DJINTERP_LINE_STATEMENT 2

// D_INTERNAL_DJINTERP_LINE_HEADER
//   constant: a line of the user's file, to `set`, that holds a section's
// header, as the kit finds one (cli_settings.h, 1.4).
#define D_INTERNAL_DJINTERP_LINE_HEADER    3

// D_INTERNAL_DJINTERP_IN_LEADING
//   constant: whose a line is, by the header above it: every program's,
// before the first header. A file read without sections is every
// program's, whole.
#define D_INTERNAL_DJINTERP_IN_LEADING 0

// D_INTERNAL_DJINTERP_IN_EVERY
//   constant: whose a line is: every program's again, after `[*]`.
#define D_INTERNAL_DJINTERP_IN_EVERY   1

// D_INTERNAL_DJINTERP_IN_SECTION
//   constant: whose a line is: one program's, after `[NAME]`.
#define D_INTERNAL_DJINTERP_IN_SECTION 2

// D_INTERNAL_DJINTERP_IN_NOBODY
//   constant: whose a line is: no program's, after a header the kit cannot
// read.
#define D_INTERNAL_DJINTERP_IN_NOBODY  3

// dj_internal_djinterp_place
//   struct: where `set` writes its statements: the section they are for, or
// every program's lines; the line of the old text they go before, or its
// end; and whether a header is to be written there first.
struct dj_internal_djinterp_place
{
    const char* section;    // the program's name, NUL-ended; NULL for
                            // every program's lines
    bool        sectioned;  // whether the file's headers are read
    size_t      at;         // a line's start in the old text, or its end
    bool        header;     // whether `[SECTION]` goes there first
};

// dj_internal_djinterp_lines
//   struct: a walk over the user's file, a line at a time: each line's kind,
// and whose it is.
struct dj_internal_djinterp_lines
{
    const char*                   text;       // the old text, NUL-ended
    size_t                        length;     // its length
    bool                          sectioned;  // whether headers are read
    bool                          found;      // whether `next` is a header
    struct dj_cli_settings_header next;       // the next header
    size_t                        at;         // the next line's start
    size_t                        start;      // the line's start
    size_t                        size;       // its length, '\n' aside
    long                          number;     // its number, from 1
    int                           kind;       // D_INTERNAL_DJINTERP_LINE_*
    int                           region;     // D_INTERNAL_DJINTERP_IN_*
    const char*                   name;       // its section's name
    size_t                        name_size;  // that name's length
};

/**
 * @brief Tells whether a name is a setting's full name in shape.
 *
 * @param[in] _name  the name.
 * @param[in] _size  its length.
 * @return true for two parts or more, joined by '.', each a name the option
 *         core takes: letters, digits and '_', not starting with a digit.
 */
static
bool
d_internal_djinterp_shaped(
    const char* _name,
    size_t      _size
)
{
    size_t parts = 0u;
    size_t at    = 0u;

    // each part, up to the end of the name
    while (at <= _size)
    {
        const size_t start = at;

        // the part's letters, digits and '_'
        while ( (at < _size) &&
                ( ( (_name[at] >= 'a') &&
                    (_name[at] <= 'z') )  ||
                  ( (_name[at] >= 'A') &&
                    (_name[at] <= 'Z') )  ||
                  ( (_name[at] >= '0') &&
                    (_name[at] <= '9') )  ||
                  (_name[at] == '_') ) )
        {
            ++at;
        }

        // an empty part, one starting with a digit, or no '.' after
        if ( (at == start)              ||
             ( (_name[start] >= '0') &&
               (_name[start] <= '9') )  ||
             ( (at < _size) &&
               (_name[at] != '.') ) )
        {
            return false;
        }

        ++parts;
        ++at;
    }

    return (parts >= 2u);
}

/**
 * @brief Says a setting the run could not bind, and tells whether it is still
 *        to be written.
 *
 * @param[in] _program    the program, which says it.
 * @param[in] _item       the statement, `NAME=VALUE`.
 * @param[in] _name       the length of its name.
 * @param[in] _value      its value.
 * @param[in] _status     the registry's status for it.
 * @param[in] _unchecked  whether `--unchecked` was given.
 * @return true for another program's setting, its name in shape, under
 *         `--unchecked`: said as a warning, and to be written as given; false
 *         for anything else, said as an error, with a note where `--unchecked`
 *         would have written it.
 */
static
bool
d_internal_djinterp_refused(
    struct dj_cli_program*     _program,
    const struct dj_pack_text* _item,
    size_t                     _name,
    const char*                _value,
    int32_t                    _status,
    bool                       _unchecked
)
{
    const bool foreign = d_cli_settings_foreign(_item->data,
                                                _name,
                                                _value);

    // another program's setting, written unchecked
    if ( (_unchecked) &&
         (foreign) )
    {
        // a full name in shape is written as given
        if (d_internal_djinterp_shaped(_item->data,
                                       _name))
        {
            d_cli_report(_program,
                         (int)D_CLI_SEVERITY_WARNING,
                         "'%.*s' is written unchecked: no djin of this "
                         "program's has it, and the program that reads it "
                         "judges it when it runs",
                         (int)_name,
                         _item->data);

            return true;
        }

        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_ERROR,
                     "'%.*s' is not a setting's full name: names of "
                     "letters, digits and '_', joined by '.'",
                     (int)_name,
                     _item->data);

        return false;
    }

    char why[D_INTERNAL_DJINTERP_ROOM] = {0};

    d_cli_settings_why(_status,
                       _item->data,
                       _name,
                       _value,
                       why,
                       sizeof(why));
    d_cli_report(_program,
                 (int)D_CLI_SEVERITY_ERROR,
                 "%s",
                 why);

    // where --unchecked would have written it
    if (foreign)
    {
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_NOTE,
                     "--unchecked writes another program's setting as "
                     "given, for that program to judge");
    }

    return false;
}

/**
 * @brief Binds each NAME=VALUE for the run, above every other source, each
 *        refusal said; at `_unchecked`, another program's is left unbound, to
 *        be written as given.
 *
 * @param[in,out] _program    the program.
 * @param[in]     _command    `set`.
 * @param[in]     _items      the NAME=VALUE operands.
 * @param[in]     _count      how many.
 * @param[in]     _unchecked  whether --unchecked was given.
 * @return `true` if every one was bound, or so left.
 */
static
bool
d_internal_djinterp_bind(
    struct dj_cli_program*     _program,
    struct dj_arg_command*     _command,
    const struct dj_pack_text* _items,
    size_t                     _count,
    bool                       _unchecked
)
{
    char value[D_INTERNAL_DJINTERP_ROOM] = {0};
    bool held                            = true;

    // each NAME=VALUE operand
    for (size_t i = 0u; i < _count; ++i)
    {
        const char* const equals = (const char*)memchr(_items[i].data,
                                                       '=',
                                                       _items[i].length);
        const size_t      name   = (equals != NULL)
                                   ? (size_t)(equals - _items[i].data)
                                   : 0u;

        // no '=', or no name before it
        if ( (equals == NULL) ||
             (name == 0u) )
        {
            (void)d_cli_usage_error(_program,
                                    _command,
                                    "'%.*s' is not NAME=VALUE",
                                    (int)_items[i].length,
                                    _items[i].data);
            held = false;

            continue;
        }

        // checked as the file will bind it, then bound for the run
        struct dj_option_result bound = d_option_ok(0);
        const size_t            size  = (equals != NULL)
                                               ? (_items[i].length - name - 1u)
                                               : 0u;

        // checked as the file would give it; a value that passes, bound
        if (d_option_env_registry_check_from(d_option_env_registry(),
                                             _items[i].data,
                                             name,
                                             equals + 1,
                                             size,
                                             D_OPTION_ENV_SOURCE_FILE,
                                             NULL,
                                             0u,
                                             &bound,
                                             NULL) != (size_t)-1)
        {
            bound = d_option_env_registry_assign(d_option_env_registry(),
                                                 _items[i].data,
                                                 name,
                                                 equals + 1,
                                                 size,
                                                 D_OPTION_ENV_SOURCE_OVERRIDE);
        }

        // a refused value is said, and written only where unchecked
        if (!bound.is_ok)
        {
            (void)snprintf(value,
                           sizeof(value),
                           "%.*s",
                           (int)size,
                           equals + 1);
            held = ( (d_internal_djinterp_refused(
                          _program,
                          &_items[i],
                          name,
                          value,
                          d_option_result_status(&bound),
                          _unchecked)) &&
                     (held) );
        }
    }

    return held;
}

/**
 * @brief Starts a walk at the old text's first line.
 *
 * @param[out] _lines      the walk.
 * @param[in]  _text       the old text; or NULL for none.
 * @param[in]  _length     its length.
 * @param[in]  _sectioned  whether the file's headers are read.
 */
static
void
d_internal_djinterp_lines_begin(
    struct dj_internal_djinterp_lines* _lines,
    const char*                        _text,
    size_t                             _length,
    bool                               _sectioned
)
{
    memset(_lines,
           0,
           sizeof(*_lines));
    _lines->text      = (_text != NULL) ? _text : "";
    _lines->length    = (_text != NULL) ? _length : 0u;
    _lines->sectioned = _sectioned;
    _lines->region    = D_INTERNAL_DJINTERP_IN_LEADING;
    _lines->found     = ( (_sectioned) &&
                          (d_cli_settings_next_header(_lines->text,
                                                      0u,
                                                      &_lines->next)) );

    return;
}

/**
 * @brief Moves the walk on to the next line: its kind, and whose it is.
 *
 * @param[in,out] _lines  the walk.
 * @return true for a line; false past the last.
 *
 * A header's line is the first of its section's.
 */
static
bool
d_internal_djinterp_lines_next(
    struct dj_internal_djinterp_lines* _lines
)
{
    // past the last line
    if (_lines->at >= _lines->length)
    {
        return false;
    }

    const char* const text = _lines->text;
    const char* const end  = (const char*)memchr(text + _lines->at,
                                                 '\n',
                                                 _lines->length - _lines->at);
    _lines->start  = _lines->at;
    _lines->size   = (end != NULL) ? (size_t)(end - text) - _lines->at
                                   : _lines->length - _lines->at;
    _lines->at     += _lines->size + 1u;
    _lines->number += 1;

    // the line the next header is on
    if ( (_lines->found) &&
         (_lines->next.at <= _lines->start + _lines->size) )
    {
        _lines->kind      = D_INTERNAL_DJINTERP_LINE_HEADER;
        _lines->name      = _lines->next.name;
        _lines->name_size = _lines->next.size;
        _lines->region    = (_lines->next.size == 0u)
                            ? D_INTERNAL_DJINTERP_IN_NOBODY
                            : ( (_lines->next.size == 1u) &&
                                (_lines->next.name[0] == '*') )
                              ? D_INTERNAL_DJINTERP_IN_EVERY
                              : D_INTERNAL_DJINTERP_IN_SECTION;
        _lines->found     = d_cli_settings_next_header(text,
                                                       _lines->next.end,
                                                       &_lines->next);

        return true;
    }

    size_t at = 0u;

    // past the line's blanks
    for (at = _lines->start;
         ( (at < _lines->start + _lines->size) &&
           ( (text[at] == ' ')   ||
             (text[at] == '\t')  ||
             (text[at] == '\r') ) );
         ++at)
    {
    }

    _lines->kind = (at == _lines->start + _lines->size)
                   ? D_INTERNAL_DJINTERP_LINE_BLANK
                   : (text[at] == '#')
                     ? D_INTERNAL_DJINTERP_LINE_COMMENT
                     : D_INTERNAL_DJINTERP_LINE_STATEMENT;

    return true;
}

/**
 * @brief Tells whether the walk's line is among those the statements are
 *        written for.
 *
 * @param[in] _lines  the walk.
 * @param[in] _place  where the statements go.
 * @return true for every program's lines, or for the section's, as the place
 *         says.
 */
static
bool
d_internal_djinterp_ours(
    const struct dj_internal_djinterp_lines* _lines,
    const struct dj_internal_djinterp_place* _place
)
{
    // no section: every program's lines
    if (_place->section == NULL)
    {
        return ( (_lines->region == D_INTERNAL_DJINTERP_IN_LEADING) ||
                 (_lines->region == D_INTERNAL_DJINTERP_IN_EVERY) );
    }

    return ( (_lines->region == D_INTERNAL_DJINTERP_IN_SECTION) &&
             (d_cli_settings_section_reads(_lines->name,
                                           _lines->name_size,
                                           _place->section)) );
}

/**
 * @brief Finds where the statements go in the old text.
 *
 * @param[in]     _old     the old text.
 * @param[in]     _length  its length.
 * @param[in,out] _place   the place: its section and whether the headers are
 *                         read, given; where it is, and whether a header goes
 *                         first, found.
 *
 * In every program's lines before the first header, or in the section's last,
 * after its last statement; with none, after the comments it begins with, else
 * at its start. A section the file does not have yet goes at the file's end,
 * under a new header.
 */
static
void
d_internal_djinterp_place(
    const char*                        _old,
    size_t                             _length,
    struct dj_internal_djinterp_place* _place
)
{
    struct dj_internal_djinterp_lines walk = {0};
    bool                              in   = (_place->section == NULL);

    d_internal_djinterp_lines_begin(&walk,
                                    _old,
                                    _length,
                                    _place->sectioned);

    bool         any     = in;
    bool         heading = true;
    size_t       start   = 0u;
    const size_t none    = (size_t)-1;
    size_t       stated  = none;
    size_t       comment = none;

    // each line of the old text
    while (d_internal_djinterp_lines_next(&walk))
    {
        const size_t after = (walk.at < _length) ? walk.at : _length;

        // a header opens a section, the section's or another
        if (walk.kind == D_INTERNAL_DJINTERP_LINE_HEADER)
        {
            // every program's first lines end at the first header
            in = ( (_place->section != NULL) &&
                   (d_internal_djinterp_ours(&walk,
                                             _place)) );

            // the section's own: its place starts after the header
            if (in)
            {
                any     = true;
                heading = true;
                start   = after;
                stated  = none;
                comment = none;
            }

            continue;
        }

        // a line outside the section
        if (!in)
        {
            continue;
        }

        stated  = (walk.kind == D_INTERNAL_DJINTERP_LINE_STATEMENT)
                  ? after : stated;
        heading = ( (heading) &&
                    (walk.kind == D_INTERNAL_DJINTERP_LINE_COMMENT) );
        comment = (heading) ? after : comment;
    }

    _place->header = !any;
    _place->at     = (!any)            ? _length
                   : (stated != none)  ? stated
                   : (comment != none) ? comment
                                       : start;

    return;
}

/**
 * @brief Tells whether a line of the file begins with a statement that sets a
 *        setting.
 *
 * @param[in] _line    the line.
 * @param[in] _length  its length.
 * @param[in] _name    the setting's name.
 * @param[in] _size    the name's length.
 * @param[in] _alone   whether the statement must hold nothing else, no ';' or
 *                     '#' after it.
 * @return true for the name, then '=' after blanks, and, `_alone`, nothing
 *         else.
 */
static
bool
d_internal_djinterp_sets(
    const char* _line,
    size_t      _length,
    const char* _name,
    size_t      _size,
    bool        _alone
)
{
    size_t at = 0u;

    // past the blanks before the name
    while ( (at < _length) &&
            ( (_line[at] == ' ') ||
              (_line[at] == '\t') ) )
    {
        ++at;
    }

    // a line that does not begin with the name
    if ( (_length - at < _size) ||
         (memcmp(_line + at,
                 _name,
                 _size) != 0) )
    {
        return false;
    }

    at += _size;

    // past the blanks after it
    while ( (at < _length) &&
            ( (_line[at] == ' ') ||
              (_line[at] == '\t') ) )
    {
        ++at;
    }

    return ( (at < _length)      &&
             (_line[at] == '=')  &&
             ( (!_alone) ||
               ( (memchr(_line + at,
                         ';',
                         _length - at) == NULL) &&
                 (memchr(_line + at,
                         '#',
                         _length - at) == NULL) ) ) );
}

/**
 * @brief Writes a setting's canonical full name, as the file is to hold it: its
 *        row's name, after its djin's where it is a djin's.
 *
 * @param[in]  _setting   the setting.
 * @param[out] _name      receives the name, ended by a NUL.
 * @param[in]  _capacity  the room at `_name`.
 * @return how long the name is, or 0 when it does not fit.
 */
static
size_t
d_internal_djinterp_canonical(
    const struct dj_internal_djinterp_setting* _setting,
    char*                                      _name,
    size_t                                     _capacity
)
{
    const bool root = (_setting->frame ==
                       d_option_env_registry_frame(d_option_env_registry()));
    const int  made = (root)
                      ? snprintf(_name,
                                 _capacity,
                                 "%s",
                                 _setting->row->name)
                      : snprintf(_name,
                                 _capacity,
                                 "%s.%s",
                                 _setting->frame->name,
                                 _setting->row->name);

    return ( (made > 0) &&
             ((size_t)made < _capacity) ) ? (size_t)made : 0u;
}

/**
 * @brief Finds which statement's setting a line of the file sets.
 *
 * @param[in] _line    the line.
 * @param[in] _length  its length.
 * @param[in] _items   the statements, `NAME=VALUE`.
 * @param[in] _count   how many there are.
 * @param[in] _alone   as d_internal_djinterp_sets takes it.
 * @return the statement's index, its name as given or as canonical; `_count`
 *         for none.
 */
static
size_t
d_internal_djinterp_named(
    const char*                _line,
    size_t                     _length,
    const struct dj_pack_text* _items,
    size_t                     _count,
    bool                       _alone
)
{
    struct dj_internal_djinterp_setting setting                        = {0};
    char                                name[D_INTERNAL_DJINTERP_ROOM] = {0};

    // each NAME=VALUE operand
    for (size_t i = 0u; i < _count; ++i)
    {
        const size_t given = (size_t)((const char*)memchr(_items[i].data,
                                                          '=',
                                                          _items[i].length) -
                                 _items[i].data);
        const size_t size  = (d_internal_djinterp_find(_items[i].data,
                                                       given,
                                                       &setting))
                             ? d_internal_djinterp_canonical(&setting,
                                                             name,
                                                             sizeof(name))
                             : 0u;

        // the line sets it, by its name as given or as canonical
        if ( (d_internal_djinterp_sets(_line,
                                       _length,
                                       _items[i].data,
                                       given,
                                       _alone)) ||
             ( (size != 0u) &&
               (d_internal_djinterp_sets(_line,
                                         _length,
                                         name,
                                         size,
                                         _alone)) ) )
        {
            return i;
        }
    }

    return _count;
}

/**
 * @brief Tells whether a statement replaces the walk's line.
 *
 * @param[in] _lines  the walk.
 * @param[in] _place  where the statements go.
 * @param[in] _items  the statements, `NAME=VALUE`.
 * @param[in] _count  how many there are.
 * @return true for a line among those the statements are for that sets, alone,
 *         a setting given.
 */
static
bool
d_internal_djinterp_drops(
    const struct dj_internal_djinterp_lines* _lines,
    const struct dj_internal_djinterp_place* _place,
    const struct dj_pack_text*               _items,
    size_t                                   _count
)
{
    return ( (_lines->kind == D_INTERNAL_DJINTERP_LINE_STATEMENT)  &&
             (d_internal_djinterp_ours(_lines,
                                       _place))                    &&
             (d_internal_djinterp_named(_lines->text + _lines->start,
                                        _lines->size,
                                        _items,
                                        _count,
                                        true) < _count) );
}

// dj_internal_djinterp_raw_row
//   constant: the one row of the frame a value written unchecked is quoted
// through, so that it is quoted exactly as the option core quotes a text.
static const struct dj_option_env_var dj_internal_djinterp_raw_row =
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_TEXT,
                     "value",
                     NULL,
                     0u,
                     NULL,
                     0u,
                     NULL,
                     0,
                     INT64_MIN,
                     INT64_MAX,
                     0.0,
                     NULL,
                     NULL,
                     "a value written unchecked");

// dj_internal_djinterp_raw
//   struct: that frame's storage: one binding, one row, a value's room.
D_OPTION_ENV_DECLARE(dj_internal_djinterp_raw, 1u, 1u,
                     D_INTERNAL_DJINTERP_ROOM);

/*
d_internal_djinterp_quoted
  The value is set in a frame of one text and written as the core writes a
text, so its escapes are the core's own and cannot drift from what the file
reads.
*/
static
size_t
d_internal_djinterp_quoted(
    const char* _value,
    size_t      _size,
    char*       _buffer,
    size_t      _capacity
)
{
    struct dj_internal_djinterp_raw storage = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env            env     = {0};
    struct dj_option_result         made    = D_OPTION_ENV_VIEW(&env,
                                                                storage);

    made = (made.is_ok)
           ? d_option_env_declare(&env,
                                  &dj_internal_djinterp_raw_row)
           : made;

    size_t size = 0u;

    // the value in a frame of one text, as the core quotes it
    if ( (made.is_ok) &&
         (d_option_env_set_text_copy(&env,
                                     D_OPTION_ENV_GLOBAL,
                                     (uint32_t)made.payload.value,
                                     _value,
                                     _size).is_ok) )
    {
        size = d_option_env_format_quoted(&env,
                                          D_OPTION_ENV_GLOBAL,
                                          (uint32_t)made.payload.value,
                                          _buffer,
                                          _capacity);
    }

    d_option_env_clear(&env);

    return (size < _capacity) ? size : 0u;
}

/**
 * @brief Writes the statements at `_used` in `_text`: after the section's
 *        header where the place says, under each setting's canonical name, as
 *        get writes it, and a setting `--unchecked` left unbound under its name
 *        and value as given.
 *
 * @param[in]     _place     where the statements go.
 * @param[in]     _items     the NAME=VALUE operands.
 * @param[in]     _count     how many.
 * @param[in,out] _text      the text being made.
 * @param[in]     _used      how much of it is made.
 * @param[in]     _capacity  the room at `_text`.
 * @return how long the text is then, or 0 when it does not fit.
 */
static
size_t
d_internal_djinterp_statements(
    const struct dj_internal_djinterp_place* _place,
    const struct dj_pack_text*               _items,
    size_t                                   _count,
    char*                                    _text,
    size_t                                   _used,
    size_t                                   _capacity
)
{
    size_t used  = _used;
    bool   fits  = true;
    int    wrote = 0;

    // a new section: its header first
    if (_place->header)
    {
        // a blank line between the old text and the new section
        const bool apart = ( (used == 0u) ||
                             ( (_text[used - 1u] == '\n') &&
                               ( (used == 1u) ||
                                 (_text[used - 2u] == '\n') ) ) );

        wrote = snprintf(_text + used,
                         _capacity - used,
                         "%s[%s]\n",
                         (apart) ? "" : "\n",
                         _place->section);
        fits  = ( (wrote >= 0) &&
                  ((size_t)wrote < _capacity - used) );
        used  += (fits) ? (size_t)wrote : 0u;
    }

    struct dj_internal_djinterp_setting setting                         = {0};
    char                                value[D_INTERNAL_DJINTERP_ROOM] = {0};

    // each statement, while the text has room
    for (size_t i = 0u;
         ( (fits) &&
           (i < _count) );
         ++i)
    {
        const size_t name = (size_t)((const char*)memchr(_items[i].data,
                                                         '=',
                                                         _items[i].length) -
                                _items[i].data);
        char         canonical[D_INTERNAL_DJINTERP_ROOM] = {0};
        size_t       size = 0u;

        // a setting here as get writes it; else the value as given
        if (d_internal_djinterp_find(_items[i].data,
                                     name,
                                     &setting))
        {
            size = d_internal_djinterp_canonical(&setting,
                                                 canonical,
                                                 sizeof(canonical));
            (void)d_option_env_format_quoted(setting.frame,
                                             setting.scope,
                                             setting.var,
                                             value,
                                             sizeof(value));
        }
        else if (d_internal_djinterp_quoted(_items[i].data + name + 1u,
                                            _items[i].length - name - 1u,
                                            value,
                                            sizeof(value)) == 0u)
        {
            return 0u;
        }

        wrote = (size != 0u)
                ? snprintf(_text + used,
                           _capacity - used,
                           "%s = %s\n",
                           canonical,
                           value)
                : snprintf(_text + used,
                           _capacity - used,
                           "%.*s = %s\n",
                           (int)name,
                           _items[i].data,
                           value);
        fits  = ( (wrote >= 0) &&
                  ((size_t)wrote < _capacity - used) );
        used  += (fits) ? (size_t)wrote : 0u;
    }

    return (fits) ? used : 0u;
}

/**
 * @brief Makes the file's new text: each old line kept but one a statement
 *        replaces, and the statements where the place says.
 *
 * @param[in]  _old         the old text, or NULL for none.
 * @param[in]  _old_length  how long it is.
 * @param[in]  _place       where the statements go.
 * @param[in]  _items       the NAME=VALUE operands.
 * @param[in]  _count       how many.
 * @param[out] _text        receives the new text.
 * @param[in]  _capacity    the room at `_text`.
 * @return how long the new text is, or 0 when it does not fit.
 */
static
size_t
d_internal_djinterp_compose(
    const char*                              _old,
    size_t                                   _old_length,
    const struct dj_internal_djinterp_place* _place,
    const struct dj_pack_text*               _items,
    size_t                                   _count,
    char*                                    _text,
    size_t                                   _capacity
)
{
    struct dj_internal_djinterp_lines walk = {0};

    d_internal_djinterp_lines_begin(&walk,
                                    _old,
                                    _old_length,
                                    _place->sectioned);

    size_t used    = 0u;
    bool   written = false;

    // each line of the old text
    while (d_internal_djinterp_lines_next(&walk))
    {
        // the statements where the place is
        if ( (!written) &&
             (walk.start >= _place->at) )
        {
            used    = d_internal_djinterp_statements(_place,
                                                     _items,
                                                     _count,
                                                     _text,
                                                     used,
                                                     _capacity);
            written = true;

            // no room for them
            if (used == 0u)
            {
                return 0u;
            }
        }

        // a line a statement replaces
        if (d_internal_djinterp_drops(&walk,
                                      _place,
                                      _items,
                                      _count))
        {
            continue;
        }

        // no room for the line
        if (used + walk.size + 1u >= _capacity)
        {
            return 0u;
        }

        memcpy(_text + used,
               _old + walk.start,
               walk.size);
        used          += walk.size;
        _text[used++] = '\n';
    }

    return (written) ? used
                     : d_internal_djinterp_statements(_place,
                                                      _items,
                                                      _count,
                                                      _text,
                                                      used,
                                                      _capacity);
}

/**
 * @brief Warns of each line kept after the new statements that sets one of
 *        their settings for a program that reads them.
 *
 * @param[in] _program     the program, which says it.
 * @param[in] _path        the file's path, which each warning names.
 * @param[in] _old         the old text.
 * @param[in] _old_length  its length.
 * @param[in] _place       where the statements go.
 * @param[in] _items       the statements, `NAME=VALUE`.
 * @param[in] _count       how many there are.
 *
 * Each is said by its line in the new text: that program reads it last, so its
 * value stands there.
 */
static
void
d_internal_djinterp_after(
    const struct dj_cli_program*             _program,
    const char*                              _path,
    const char*                              _old,
    size_t                                   _old_length,
    const struct dj_internal_djinterp_place* _place,
    const struct dj_pack_text*               _items,
    size_t                                   _count
)
{
    struct dj_internal_djinterp_lines walk = {0};

    d_internal_djinterp_lines_begin(&walk,
                                    _old,
                                    _old_length,
                                    _place->sectioned);

    char whose[D_INTERNAL_DJINTERP_ROOM] = {0};
    long dropped                         = 0;

    // each line of the old text
    while (d_internal_djinterp_lines_next(&walk))
    {
        const bool section = (walk.region == D_INTERNAL_DJINTERP_IN_SECTION);
        const bool every = ( (walk.region == D_INTERNAL_DJINTERP_IN_LEADING) ||
                             (walk.region == D_INTERNAL_DJINTERP_IN_EVERY) );
        const bool reads = ( (every) ||
                             ( (section) &&
                               ( (_place->section == NULL) ||
                                 (d_internal_djinterp_ours(&walk,
                                                           _place)) ) ) );

        // a line a statement replaces is not in the new text
        if (d_internal_djinterp_drops(&walk,
                                      _place,
                                      _items,
                                      _count))
        {
            ++dropped;

            continue;
        }

        // only statements after the place, for a program that reads them
        if ( (walk.kind != D_INTERNAL_DJINTERP_LINE_STATEMENT)  ||
             (walk.start < _place->at)                          ||
             (!reads) )
        {
            continue;
        }

        const size_t which = d_internal_djinterp_named(_old + walk.start,
                                                       walk.size,
                                                       _items,
                                                       _count,
                                                       false);

        // a line that sets none of the settings
        if (which == _count)
        {
            continue;
        }

        const size_t name = (size_t)((const char*)memchr(_items[which].data,
                                                         '=',
                                                         _items[which].length) -
                               _items[which].data);
        (void)( (section)
                ? snprintf(whose,
                           sizeof(whose),
                           "[%.*s]",
                           (int)walk.name_size,
                           walk.name)
                : snprintf(whose,
                           sizeof(whose),
                           "every program") );
        // its number in the new text: the statements before it, a line each
        d_cli_report_at(_program,
                        (int)D_CLI_SEVERITY_WARNING,
                        _path,
                        walk.number - dropped + (long)_count,
                        0,
                        "this line sets '%.*s' too, and %s "
                        "reads it after the new one",
                        (int)name,
                        _items[which].data,
                        whose);
    }

    return;
}

/**
 * @brief Reads `--section`: its program into `_name` and into the place; `*`,
 *        or none, for every program's lines.
 *
 * @param[in,out] _program   the program.
 * @param[in]     _command   `set`.
 * @param[out]    _place     receives the section.
 * @param[out]    _name      receives the program's name, ended by a NUL.
 * @param[in]     _capacity  the room at `_name`.
 * @return D_CLI_EXIT_OK, or a usage error, said, for a name no header can hold.
 *
 * The file's headers are its structure, kept whether or not this run reads
 * them, so that a run that reads the file as one part never takes another
 * program's lines for its own.
 */
static
int
d_internal_djinterp_section(
    struct dj_cli_program*             _program,
    struct dj_arg_command*             _command,
    struct dj_internal_djinterp_place* _place,
    char*                              _name,
    size_t                             _capacity
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const value =
        d_arg_option_values(d_arg_command_option(_command,
                                                 "--section"),
                            &count);
    char                             line[D_INTERNAL_DJINTERP_ROOM] = {0};
    const int                        made = (count != 0u)
        ? snprintf(line,
                   sizeof(line),
                   "[%.*s]",
                   (int)value->length,
                   value->data)
        : 0;

    memset(_place,
           0,
           sizeof(*_place));
    _place->sectioned = true;

    // no --section, or *: every program's lines
    if ( (count == 0u) ||
         ( (value->length == 1u) &&
           (value->data[0] == '*') ) )
    {
        return D_CLI_EXIT_OK;
    }

    struct dj_cli_settings_header header = {0};

    // a name no header can hold
    if ( (value->length == 0u)                   ||
         (made <= 0)                             ||
         ((size_t)made >= sizeof(line))          ||
         (value->length >= _capacity)            ||
         (!d_cli_settings_next_header(line,
                                      0u,
                                      &header))  ||
         (header.size != value->length) )
    {
        return d_cli_usage_error(_program,
                                 _command,
                                 "--section: '%.*s' is not a program's "
                                 "name: letters, digits, '_', '-' and '.'; "
                                 "or *",
                                 (int)value->length,
                                 value->data);
    }

    memcpy(_name,
           value->data,
           value->length);
    _name[value->length] = '\0';
    _place->section      = _name;

    return D_CLI_EXIT_OK;
}

/**
 * @brief Makes the folder the user's file is in, where it is not there yet:
 *        the path's directory as the platform's paths say it (file_path.h),
 *        so that `\\` separates on Windows only.
 *
 * @param[in] _path  the file's path.
 * @return 0, also for a path with no folder or a folder whose name does not
 *         fit; otherwise the errno of what failed.
 */
static
int
d_internal_djinterp_folder(
    const char* _path
)
{
    char folder[D_INTERNAL_DJINTERP_ROOM] = {0};

    // no folder (a bare name's is "."), or one whose name does not fit
    if ( (d_path_dirname(_path,
                         folder,
                         sizeof(folder)) == NULL) ||
         ( (folder[0] == '.') &&
           (folder[1] == '\0') ) )
    {
        return 0;
    }

    return (d_dir_create_parents(folder,
                                 0755u) == 0) ? 0 : errno;
}

/**
 * @brief Writes the settings file again, whole: its old text with the
 *        settings placed where a walk of it finds their place, into a folder
 *        made first where there is none.
 *
 * @param[in]     _path    the settings file.
 * @param[in]     _old     the file's text as read, or NULL for none.
 * @param[in]     _length  how long that text is.
 * @param[in,out] _place   the section the settings go in; the walk fills in
 *                         where.
 * @param[in]     _items   the settings, each NAME=VALUE.
 * @param[in]     _count   how many there are.
 * @return 0, or the errno that stopped it: ENOMEM where the new text could
 *         not be made.
 *
 * The new text has room for the old, a header's line and a line for each
 * setting; a count or a length too great for that is ENOMEM.
 */
static
int
d_internal_djinterp_rewrite(
    const char*                        _path,
    const char*                        _old,
    size_t                             _length,
    struct dj_internal_djinterp_place* _place,
    const struct dj_pack_text*         _items,
    size_t                             _count
)
{
    // the old text, a header's line, and a line's room for each statement
    const size_t room =
        ( (_count < ((size_t)-1 / D_INTERNAL_DJINTERP_ROOM) - 2u) &&
          (_length < (size_t)-1 - (_count + 2u) * D_INTERNAL_DJINTERP_ROOM) )
        ? _length + (_count + 2u) * D_INTERNAL_DJINTERP_ROOM
        : 0u;
    char* const  text =
        (room != 0u) ? (char*)D_INTERNAL_CLI_MALLOC(room) : NULL;
    d_internal_djinterp_place(_old,
                              _length,
                              _place);
    const size_t made = (text != NULL)
           ? d_internal_djinterp_compose(_old,
                                         _length,
                                         _place,
                                         _items,
                                         _count,
                                         text,
                                         room)
           : 0u;

    int failed = (text == NULL)   ? ENOMEM
               : (made == 0u)     ? ENOMEM
                                  : d_internal_djinterp_folder(_path);
    failed = (failed != 0) ? failed
                           : d_cli_write_file(_path,
                                              text,
                                              made);
    D_INTERNAL_CLI_FREE(text);

    return failed;
}

/**
 * @brief `set`'s work: each setting bound for the run first, every one, or at
 *        `--unchecked` left as another program's, then the file written whole:
 *        in every program's lines, or in `--section`'s.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  the command, as the parse left it.
 * @param[in]     _context  unused.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_TROUBLE where a setting was refused, said,
 *         or the system names no home for the file; or the file's failure to be
 *         read or written, said.
 */
static
int
d_internal_djinterp_work_set(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    struct dj_internal_djinterp_place place                             = {0};
    char                              section[D_INTERNAL_DJINTERP_ROOM] = {0};

    (void)_context;

    int failed = d_internal_djinterp_section(_program,
                                             _command,
                                             &place,
                                             section,
                                             sizeof(section));

    // a --section value no header can hold
    if (failed != D_CLI_EXIT_OK)
    {
        return failed;
    }

    size_t                           count = 0u;
    const struct dj_pack_text* const items =
        d_arg_option_values(d_arg_command_option(_command,
                                                 "SETTING"),
                            &count);

    // each NAME=VALUE bound to its setting, or written unchecked
    if (!d_internal_djinterp_bind(
             _program,
             _command,
             items,
             count,
             (d_arg_option_count(d_arg_command_option(_command,
                                                      "--unchecked")) > 0u)))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    char         path[D_INTERNAL_DJINTERP_ROOM] = {0};
    const size_t made = d_cli_settings_file(path,
                                            sizeof(path));

    // no home for the file
    if ( (made == 0u) ||
         (made >= sizeof(path)) )
    {
        d_cli_report(_program,
                     (int)D_CLI_SEVERITY_ERROR,
                     "the system names no home for the settings file");

        return D_CLI_EXIT_TROUBLE;
    }

    char*  old    = NULL;
    size_t length = 0u;
    failed = d_cli_read_file(path,
                             &old,
                             &length);

    // a file that is not there yet is empty; any other failure is said
    if ( (failed != 0)       &&
         (failed != ENOENT)  &&
         (failed != ENOTDIR) )
    {
        return d_cli_file_error(_program,
                                "read",
                                path,
                                failed);
    }

    failed = d_internal_djinterp_rewrite(path,
                                         old,
                                         length,
                                         &place,
                                         items,
                                         count);

    // written: the lines that still set the settings after them
    if (failed == 0)
    {
        d_internal_djinterp_after(_program,
                                  path,
                                  old,
                                  length,
                                  &place,
                                  items,
                                  count);
    }

    d_cli_free(old);

    return (failed == 0) ? D_CLI_EXIT_OK
                         : d_cli_file_error(_program,
                                            "write",
                                            path,
                                            failed);
}

/**
 * @brief Gives `set` its operands, SETTING, one or more, and, where it
 *        writes the user's file, --section and --unchecked.
 *
 * @param[in,out] _set   `set`, of the program or of a script.
 * @param[in]     _file  whether it writes the file; a script's binds for
 *                       the session, and takes neither option.
 * @return `true` if each was added.
 */
static
bool
d_internal_djinterp_options_set(
    struct dj_arg_command* _set,
    bool                   _file
)
{
    struct dj_arg_option* const items =
        d_arg_command_add_option(_set,
                                 "SETTING",
                                 "NAME=VALUE: a setting's full name, and "
                                 "its value");

    // the operands
    if (items == NULL)
    {
        return false;
    }

    d_arg_option_set_expected_range(items,
                                    1,
                                    D_ARG_EXPECTED_UNLIMITED);
    d_arg_option_set_required(items,
                              true);

    // a script's: the operands alone
    if (!_file)
    {
        return true;
    }

    struct dj_arg_option* const section =
        d_arg_command_add_option(_set,
                                 "--section",
                                 "the program whose section of the file "
                                 "the settings are written in; * for "
                                 "every program's lines, as without it");

    // the file's options
    if ( (section == NULL) ||
         (d_arg_command_add_flag(_set,
                                 "--unchecked",
                                 "write a setting of a djin this program "
                                 "does not register as given, for its "
                                 "own program to judge") == NULL) )
    {
        return false;
    }

    (void)d_arg_option_set_type_name(section,
                                     "PROGRAM");

    return true;
}


//==============================================================================
// 5.  THE DJINS' COMMANDS
//==============================================================================

// D_INTERNAL_DJINTERP_ROUTES
//   constant: the most djin commands the program routes to, all its djins'
// together.
#define D_INTERNAL_DJINTERP_ROUTES 64u

// dj_internal_djinterp_route
//   struct: where a command of the parser leads: the djin, and its command.
struct dj_internal_djinterp_route
{
    const struct dj_djin*         djin;
    const struct dj_djin_command* command;
};

// dj_internal_djinterp_routes, dj_internal_djinterp_route_count
//   variables: each djin command the parser has, the context of its work.
static struct dj_internal_djinterp_route
    dj_internal_djinterp_routes[D_INTERNAL_DJINTERP_ROUTES];
static size_t dj_internal_djinterp_route_count = 0u;

#if D_CFG_DJINTERP_AWK

// dj_internal_djinterp_records
//   constant: the functions that give the records of the djins the program
// is built with, desc's (desc_djin.h) and awk's (awk_djin.h), registered
// after the core's frames; awk's names the awk frame, registered already.
static const struct dj_djin* (* const dj_internal_djinterp_records[])(void) =
{
    d_desc_djin_record,
    d_awk_djin_record
};

#else

// dj_internal_djinterp_records
//   constant: the functions that give the records of the djins the program
// is built with, desc's (desc_djin.h), registered after the core's frames.
static const struct dj_djin* (* const dj_internal_djinterp_records[])(void) =
{
    d_desc_djin_record
};

#endif  // D_CFG_DJINTERP_AWK

/**
 * @brief Writes a command's standard error: the program's.
 *
 * @param[in] _context  unused.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @return how many standard error took.
 */
static
size_t
d_internal_djinterp_err(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    (void)_context;

    return fwrite(_data,
                  1u,
                  _size,
                  stderr);
}

/**
 * @brief The work of each djin command: fills the call record (DESIGN.html
 *        6.2), with no blocks, since no interpreter runs a command given on
 *        the command line, and calls the command's run.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  the parse's command: the options and operands the
 *                          djin command's define added, as the parse left
 *                          them.
 * @param[in]     _context  the route: the djin and its command.
 * @return what run returns: D_CLI_EXIT_OK, _NO or _TROUBLE; the output's
 *         failure, said, where it refused what run wrote; D_CLI_EXIT_TROUBLE
 *         for a command with no run, said.
 */
static
int
d_internal_djinterp_route(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    const struct dj_internal_djinterp_route* const route =
        (const struct dj_internal_djinterp_route*)_context;
    struct dj_cli_watch watch  = {0};
    struct dj_value     output;  // filled before it is read
    int                 status = D_CLI_EXIT_TROUBLE;

    // a command its djin cannot run
    if (route->command->run == NULL)
    {
        d_cli_report(_program,
                     D_CLI_SEVERITY_ERROR,
                     "%s %s: the djin does not run this command",
                     route->djin->name,
                     route->command->name);

        return D_CLI_EXIT_TROUBLE;
    }

    d_value_init(&output);

    {
        struct dj_djin_call call =
        {
            (uint32_t)sizeof(struct dj_djin_call),
            _program,
            route->djin,
            route->command,
            _command,
            d_cli_program_watched(_program,
                                  &watch),
            { d_internal_djinterp_err, NULL },
            NULL,
            &output,
            NULL,
            0u,
            NULL
        };

        status = route->command->run(&call);
    }

    d_value_clear(&output);

    // what run wrote, refused by the output
    if (watch.errnum != 0)
    {
        return d_cli_output_error(_program,
                                  &watch);
    }

    return status;
}

/**
 * @brief Registers the records of the djins the program is built with.
 *
 * @return `true` if each is registered, or was.
 */
static
bool
d_internal_djinterp_djins(void)
{
    bool held = true;

    // each record
    for (size_t i = 0u;
         i < sizeof(dj_internal_djinterp_records) /
             sizeof(dj_internal_djinterp_records[0]);
         ++i)
    {
        const int32_t status =
            d_djin_register(&dj_internal_djinterp_set,
                            dj_internal_djinterp_records[i]());

        held = ( (held) &&
                 ( (status == (int32_t)D_DJIN_STATUS_OK) ||
                   (status == (int32_t)D_DJIN_STATUS_DUPLICATE) ) );
    }

    return held;
}

/**
 * @brief Makes each registered djin with commands a command group of the
 *        parser, and each of its commands a command of the group, defined
 *        by its define and led to its run (DESIGN.html 6.4).
 *
 * @param[in,out] _program  the program.
 * @return `true` if every group and command was made and defined; `false`
 *         past D_INTERNAL_DJINTERP_ROUTES commands.
 */
static
bool
d_internal_djinterp_routes(
    struct dj_cli_program* _program
)
{
    const struct dj_djin_set* const set = &dj_internal_djinterp_set;

    // each djin with commands, a group
    for (uint32_t i = 0u; i < set->count; ++i)
    {
        const struct dj_djin* const  djin  = set->items[i];
        struct dj_arg_command* const group = (djin->command_count > 0u)
            ? d_cli_program_add_command(_program,
                                        NULL,
                                        djin->name,
                                        djin->summary,
                                        NULL,
                                        NULL,
                                        NULL)
            : NULL;

        if ( (djin->command_count > 0u) &&
             (group == NULL) )
        {
            return false;
        }

        // each of its commands, routed
        for (size_t c = 0u; c < djin->command_count; ++c)
        {
            struct dj_internal_djinterp_route* const route =
                &dj_internal_djinterp_routes[dj_internal_djinterp_route_count];
            struct dj_arg_command* made = NULL;

            if (dj_internal_djinterp_route_count >=
                D_INTERNAL_DJINTERP_ROUTES)
            {
                return false;
            }

            route->djin    = djin;
            route->command = &djin->commands[c];

            made = d_cli_program_add_command(_program,
                                             group,
                                             route->command->name,
                                             route->command->summary,
                                             d_internal_djinterp_route,
                                             route,
                                             NULL);

            if ( (made == NULL) ||
                 ( (route->command->define != NULL) &&
                   (route->command->define(_program,
                                           made) != D_ARG_OK) ) )
            {
                return false;
            }

            ++dj_internal_djinterp_route_count;
        }
    }

    return true;
}


//==============================================================================
// 6.  SCRIPTS
//==============================================================================

#if D_CFG_DJINTERP_SCRIPTS

// D_INTERNAL_DJINTERP_SAID_PROGRAM
//   constant: how the kit begins what the program says, its name
// (d_cli_report: `PROGRAM: SEVERITY: MESSAGE`).
#define D_INTERNAL_DJINTERP_SAID_PROGRAM "djinterp: "

// D_INTERNAL_DJINTERP_SAID_ERROR
//   constant: how the kit begins an error the program says.
#define D_INTERNAL_DJINTERP_SAID_ERROR "djinterp: error: "

// dj_internal_djinterp_said
//   struct: what one of the program's commands says while a script runs it,
// a line at a time: an error, its words alone, and any line of the kit's
// that is no report (its "Try" after a usage error), to the call's standard
// error, which the script says at the statement's place; a warning or a
// note to the program's own, as the kit wrote it.
struct dj_internal_djinterp_said
{
    struct dj_pack_sink call;
    struct dj_pack_sink err;
    char                line[D_INTERNAL_DJINTERP_ROOM];
    size_t              length;
};

/**
 * @brief Says whether a line begins with a text.
 *
 * @param[in] _line    the line.
 * @param[in] _length  its length.
 * @param[in] _start   the text, NUL-ended.
 * @return `true` if it does.
 */
static
bool
d_internal_djinterp_said_starts(
    const char* _line,
    size_t      _length,
    const char* _start
)
{
    const size_t size = strlen(_start);

    return ( (_length >= size) &&
             (memcmp(_line,
                     _start,
                     size) == 0) );
}

/**
 * @brief Passes on a whole line the kit said: an error's words, and a line
 *        that is no report, to the call's standard error; a warning or a
 *        note to the program's.
 *
 * @param[in,out] _said  the lines; its line is emptied.
 */
static
void
d_internal_djinterp_said_line(
    struct dj_internal_djinterp_said* _said
)
{
    const size_t error = sizeof(D_INTERNAL_DJINTERP_SAID_ERROR) - 1u;

    // an error: its words alone, for the script to say at its place
    if (d_internal_djinterp_said_starts(_said->line,
                                        _said->length,
                                        D_INTERNAL_DJINTERP_SAID_ERROR))
    {
        (void)d_sink_emit(_said->call,
                          _said->line + error,
                          _said->length - error);
    }
    // a warning or a note: the program's, as the kit wrote it
    else if (d_internal_djinterp_said_starts(_said->line,
                                             _said->length,
                                             D_INTERNAL_DJINTERP_SAID_PROGRAM))
    {
        (void)d_sink_emit(_said->err,
                          _said->line,
                          _said->length);
    }
    // the kit's own line after an error: the call's
    else
    {
        (void)d_sink_emit(_said->call,
                          _said->line,
                          _said->length);
    }

    _said->length = 0u;

    return;
}

/**
 * @brief The sink the kit says through while a script runs one of the
 *        program's commands: its bytes gathered into lines, each passed on
 *        whole; a line past the room is passed on in parts.
 *
 * @param[in,out] _context  the lines (dj_internal_djinterp_said).
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return `_size`: every byte is taken.
 */
static
size_t
d_internal_djinterp_said_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_internal_djinterp_said* const said  = _context;
    const char* const                       bytes = _data;

    // each byte, a line ended at its newline or where the room is full
    for (size_t i = 0u; i < _size; ++i)
    {
        said->line[said->length] = bytes[i];
        ++said->length;

        // a line's end, or the room's
        if ( (bytes[i] == '\n') ||
             (said->length == sizeof(said->line)) )
        {
            d_internal_djinterp_said_line(said);
        }
    }

    return _size;
}

/**
 * @brief Runs one of the program's commands for a script: its work, as the
 *        command line runs it, with the program's output the call's and
 *        its reports gathered, each error the call's to say; colour off.
 *
 * @param[in,out] _call  the call: the program and the parse.
 * @param[in]     _work  the command's work.
 * @return the work's status.
 *
 * The program's output and colours are put back after, as they were.
 */
static
int
d_internal_djinterp_own(
    struct dj_djin_call* _call,
    dj_cli_command_fn    _work
)
{
    struct dj_cli_program* const     program    = _call->program;
    const struct dj_pack_sink        out        = program->out;
    const struct dj_pack_sink        err        = program->err;
    const bool                       out_colour = program->colour_output;
    const bool                       err_colour = program->colour_error;
    struct dj_internal_djinterp_said said       =
        { _call->err, err, {0}, 0u };
    const struct dj_pack_sink        gather     =
        { d_internal_djinterp_said_write, &said };
    int                              status     = D_CLI_EXIT_TROUBLE;

    d_cli_program_set_output(program,
                             _call->out,
                             gather);
    program->colour_output = false;
    program->colour_error  = false;
    status                 = _work(program,
                                   _call->parsed,
                                   NULL);

    // a last line with no newline
    if (said.length > 0u)
    {
        d_internal_djinterp_said_line(&said);
    }

    d_cli_program_set_output(program,
                             out,
                             err);
    program->colour_output = out_colour;
    program->colour_error  = err_colour;

    return status;
}

/**
 * @brief `set` in a script: each NAME=VALUE checked and bound from the
 *        command line, for the session, the user's file untouched (DESIGN
 *        6.4); each refusal said.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  `set`, as the parse left it.
 * @param[in]     _context  unused.
 * @return D_CLI_EXIT_OK; D_CLI_EXIT_TROUBLE, said, where one was refused,
 *         the others bound.
 */
static
int
d_internal_djinterp_work_set_session(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    const int32_t                    from  = D_OPTION_ENV_SOURCE_COMMAND_LINE;
    size_t                           count = 0u;
    const struct dj_pack_text* const items =
        d_arg_option_values(d_arg_command_option(_command,
                                                 "SETTING"),
                            &count);
    bool                             held  = true;

    (void)_context;

    // each NAME=VALUE operand
    for (size_t i = 0u; i < count; ++i)
    {
        const char* const equals = (const char*)memchr(items[i].data,
                                                       '=',
                                                       items[i].length);
        const size_t      name   = (equals != NULL)
                                   ? (size_t)(equals - items[i].data)
                                   : 0u;

        // no '=', or no name before it
        if ( (equals == NULL) ||
             (name == 0u) )
        {
            d_cli_report(_program,
                         (int)D_CLI_SEVERITY_ERROR,
                         "'%.*s' is not NAME=VALUE",
                         (int)items[i].length,
                         items[i].data);
            held = false;

            continue;
        }

        const size_t            size  = items[i].length - name - 1u;
        struct dj_option_result bound = d_option_ok(0);

        // checked as the command line gives it; a value that passes, bound
        if (d_option_env_registry_check_from(d_option_env_registry(),
                                             items[i].data,
                                             name,
                                             equals + 1,
                                             size,
                                             from,
                                             NULL,
                                             0u,
                                             &bound,
                                             NULL) != (size_t)-1)
        {
            bound = d_option_env_registry_assign(d_option_env_registry(),
                                                 items[i].data,
                                                 name,
                                                 equals + 1,
                                                 size,
                                                 from);
        }

        // refused: said as the file's refusals are, the others still bound
        if (!bound.is_ok)
        {
            char value[D_INTERNAL_DJINTERP_ROOM] = {0};
            char why[D_INTERNAL_DJINTERP_ROOM]   = {0};

            (void)snprintf(value,
                           sizeof(value),
                           "%.*s",
                           (int)size,
                           equals + 1);
            d_cli_settings_why(d_option_result_status(&bound),
                               items[i].data,
                               name,
                               value,
                               why,
                               sizeof(why));
            d_cli_report(_program,
                         (int)D_CLI_SEVERITY_ERROR,
                         "%s",
                         why);
            held = false;
        }
    }

    return (held) ? D_CLI_EXIT_OK
                  : D_CLI_EXIT_TROUBLE;
}

/**
 * @brief `list`'s operands, for a script: none.
 *
 * @param[in,out] _program  unused.
 * @param[in,out] _command  `list`.
 * @return D_ARG_OK.
 */
static
int
d_internal_djinterp_own_define_list(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;
    (void)_command;

    return D_ARG_OK;
}

/**
 * @brief `describe`'s operands and option, for a script.
 *
 * @param[in,out] _program  unused.
 * @param[in,out] _command  `describe`.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_djinterp_own_define_describe(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;

    return (d_internal_djinterp_options_describe(_command))
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief `get`'s operands and flag, for a script.
 *
 * @param[in,out] _program  unused.
 * @param[in,out] _command  `get`.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_djinterp_own_define_get(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;

    return (d_internal_djinterp_options_get(_command))
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief `set`'s operands, for a script: no --section or --unchecked,
 *        since it binds for the session and writes no file.
 *
 * @param[in,out] _program  unused.
 * @param[in,out] _command  `set`.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_djinterp_own_define_set(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    (void)_program;

    return (d_internal_djinterp_options_set(_command,
                                            false))
           ? D_ARG_OK
           : D_ARG_ERROR_OUT_OF_MEMORY;
}

/**
 * @brief `list`, run by a script.
 *
 * @param[in,out] _call  the call.
 * @return the work's status.
 */
static
int
d_internal_djinterp_own_list(
    struct dj_djin_call* _call
)
{
    return d_internal_djinterp_own(_call,
                                   d_internal_djinterp_work_list);
}

/**
 * @brief `describe`, run by a script.
 *
 * @param[in,out] _call  the call.
 * @return the work's status.
 */
static
int
d_internal_djinterp_own_describe(
    struct dj_djin_call* _call
)
{
    return d_internal_djinterp_own(_call,
                                   d_internal_djinterp_work_describe);
}

/**
 * @brief `get`, run by a script.
 *
 * @param[in,out] _call  the call.
 * @return the work's status.
 */
static
int
d_internal_djinterp_own_get(
    struct dj_djin_call* _call
)
{
    return d_internal_djinterp_own(_call,
                                   d_internal_djinterp_work_get);
}

/**
 * @brief `set`, run by a script: bound for the session.
 *
 * @param[in,out] _call  the call.
 * @return the work's status.
 */
static
int
d_internal_djinterp_own_set(
    struct dj_djin_call* _call
)
{
    return d_internal_djinterp_own(_call,
                                   d_internal_djinterp_work_set_session);
}

// dj_internal_djinterp_own_commands
//   constant: the program's own commands, as a script runs them: `list`,
// `describe` and `get` as on the command line, and `set` binding for the
// session.
static const struct dj_djin_command dj_internal_djinterp_own_commands[] =
{
    D_DJIN_COMMAND("list",
                   "list the djins, a line each",
                   d_internal_djinterp_own_define_list,
                   d_internal_djinterp_own_list),
    D_DJIN_COMMAND("describe",
                   "describe a djin: its commands and settings",
                   d_internal_djinterp_own_define_describe,
                   d_internal_djinterp_own_describe),
    D_DJIN_COMMAND("get",
                   "print settings as statements that load back; every "
                   "one, without a NAME",
                   d_internal_djinterp_own_define_get,
                   d_internal_djinterp_own_get),
    D_DJIN_COMMAND("set",
                   "bind settings for the session, from the command line",
                   d_internal_djinterp_own_define_set,
                   d_internal_djinterp_own_set)
};

// dj_internal_djinterp_own_record
//   constant: the program's own commands as a record a script adds at its
// top, each under its own name; no set registers it, so `list` does not
// name it.
static const struct dj_djin dj_internal_djinterp_own_record =
    D_DJIN("djinterp",
           D_VERSION_STRING,
           "the program's own commands",
           dj_internal_djinterp_own_commands,
           sizeof(dj_internal_djinterp_own_commands) /
               sizeof(dj_internal_djinterp_own_commands[0]),
           NULL);

// dj_internal_djinterp_script
//   struct: the root's options a script is chosen by, kept for the run with
// no command, which reads them: -c, -i, and the SCRIPT operand.
struct dj_internal_djinterp_script
{
    struct dj_arg_option* line;
    struct dj_arg_option* prompt;
    struct dj_arg_option* file;
};

// dj_internal_djinterp_scripting
//   variable: the root's script options, the context of the run with no
// command and of the root's final check.
static struct dj_internal_djinterp_script dj_internal_djinterp_scripting;

/**
 * @brief Refuses a run that gives a command and what chooses a script: -c,
 *        -i and SCRIPT are for a run with no command. The root's final
 *        callback.
 *
 * @param[in] _root     the root, parsed.
 * @param[in] _context  the script's options (dj_internal_djinterp_script).
 * @return D_ARG_OK; or D_ARG_ERROR_EXCLUDES, the parse failing with
 *         `list: -c is for a run with no command`, the kit naming the
 *         command, where both were given.
 */
static
int
d_internal_djinterp_script_alone(
    struct dj_arg_command* _root,
    void*                  _context
)
{
    const struct dj_internal_djinterp_script* const script = _context;
    const char*                                     given  = NULL;

    // which of them was given, if one was
    if (d_arg_option_is_given(script->line))
    {
        given = "-c";
    }
    else if (d_arg_option_is_given(script->prompt))
    {
        given = "-i";
    }
    else if (d_arg_option_is_given(script->file))
    {
        given = "SCRIPT";
    }

    // none, or no command with it
    if ( (given == NULL) ||
         (d_arg_command_parsed_subcommand_count(_root) == 0u) )
    {
        return D_ARG_OK;
    }

    return d_arg_command_fail(_root,
                              D_ARG_ERROR_EXCLUDES,
                              "%s is for a run with no command",
                              given);
}

/**
 * @brief Runs a script's file.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _path     the file's path.
 * @return the script's status; D_CLI_EXIT_TROUBLE, said, for a file that
 *         cannot be read.
 */
static
int
d_internal_djinterp_script_file(
    struct dj_cli_program* _program,
    const char*            _path
)
{
    size_t     size   = 0u;
    char*      text   = d_file_read_all(_path,
                                        &size);
    int        status = D_CLI_EXIT_TROUBLE;

    // not read: said
    if (text == NULL)
    {
        return d_cli_file_error(_program,
                                "read",
                                _path,
                                errno);
    }

    status = d_djinterp_script_run(_program,
                                   &dj_internal_djinterp_set,
                                   &dj_internal_djinterp_own_record,
                                   _path,
                                   text,
                                   size);
    D_CFG_FILE_FREE(text);

    return status;
}

/**
 * @brief Runs standard input's text, the whole of it, as a script.
 *
 * @param[in,out] _program  the program.
 * @return the script's status; D_CLI_EXIT_TROUBLE, said, for an input that
 *         cannot be read.
 */
static
int
d_internal_djinterp_script_input(
    struct dj_cli_program* _program
)
{
    size_t size   = 0u;
    char*  text   = d_file_read_all_stream(stdin,
                                           &size);
    int    status = D_CLI_EXIT_TROUBLE;

    // not read: said
    if (text == NULL)
    {
        return d_cli_file_error(_program,
                                "read",
                                "-",
                                errno);
    }

    status = d_djinterp_script_run(_program,
                                   &dj_internal_djinterp_set,
                                   &dj_internal_djinterp_own_record,
                                   "-",
                                   text,
                                   size);
    D_CFG_FILE_FREE(text);

    return status;
}

/**
 * @brief The run with no command: -c's line; SCRIPT's file, or standard
 *        input's text where it is `-`; else standard input at the prompt,
 *        where it is a terminal or -i asks, or its text, whole.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _command  the root.
 * @param[in]     _context  the script's options (dj_internal_djinterp_script).
 * @return the script's status, or the prompt's last.
 */
static
int
d_internal_djinterp_work_script(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command,
    void*                  _context
)
{
    const struct dj_internal_djinterp_script* const script = _context;
    size_t                                          lines  = 0u;
    size_t                                          files  = 0u;
    const struct dj_pack_text* const                line   =
        d_arg_option_values(script->line,
                            &lines);
    const struct dj_pack_text* const                file   =
        d_arg_option_values(script->file,
                            &files);

    (void)_command;

    // -c: its line, the last where it was given more than once
    if ( (line != NULL) &&
         (lines > 0u) )
    {
        return d_djinterp_script_run(_program,
                                     &dj_internal_djinterp_set,
                                     &dj_internal_djinterp_own_record,
                                     "-c",
                                     line[lines - 1u].data,
                                     line[lines - 1u].length);
    }

    // SCRIPT: standard input's text where it is -, else its file
    if ( (file != NULL) &&
         (files > 0u) )
    {
        return ( (file[0].length == 1u) &&
                 (file[0].data[0] == '-') )
            ? d_internal_djinterp_script_input(_program)
            : d_internal_djinterp_script_file(_program,
                                              file[0].data);
    }

    // the prompt: -i, or a terminal
    if ( (d_arg_option_is_given(script->prompt)) ||
         (d_file_is_terminal_stream(stdin) == 1) )
    {
        return d_djinterp_script_prompt(_program,
                                        &dj_internal_djinterp_set,
                                        &dj_internal_djinterp_own_record,
                                        stdin,
                                        stderr);
    }

    return d_internal_djinterp_script_input(_program);
}

/**
 * @brief Gives the root what chooses a script - -c LINE, -i and the SCRIPT
 *        operand, each excluding the others and refused with a command -
 *        and the run with no command, which runs it.
 *
 * @param[in,out] _program  the program.
 * @param[in,out] _parser   its parser, whose root they are added to.
 * @return `true` if each was added.
 */
static
bool
d_internal_djinterp_scripts(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    struct dj_internal_djinterp_script* const script =
        &dj_internal_djinterp_scripting;
    struct dj_arg_command* const              root   = &_parser->command;

    script->line   = d_arg_command_add_option(root,
                                              "-c,--command",
                                              "run LINE, a script of the "
                                              "language");
    script->prompt = d_arg_command_add_flag(root,
                                            "-i,--interactive",
                                            "read scripts from standard "
                                            "input at the prompt, even where "
                                            "it is no terminal");
    script->file   = d_arg_command_add_option(root,
                                              "SCRIPT",
                                              "a file of the language to "
                                              "run; - to run standard "
                                              "input's text");

    // each added
    if ( (script->line == NULL)    ||
         (script->prompt == NULL)  ||
         (script->file == NULL) )
    {
        return false;
    }

    (void)d_arg_option_set_type_name(script->line,
                                     "LINE");
    d_arg_option_set_expected_range(script->file,
                                    0,
                                    1);
    (void)d_arg_option_excludes(script->line,
                                script->file);
    (void)d_arg_option_excludes(script->prompt,
                                script->line);
    (void)d_arg_option_excludes(script->prompt,
                                script->file);
    d_arg_command_set_final_callback(root,
                                     d_internal_djinterp_script_alone,
                                     script,
                                     NULL);

    return (d_cli_program_set_main(_program,
                                   d_internal_djinterp_work_script,
                                   script,
                                   NULL) == D_ARG_OK);
}

#else

/**
 * @brief Without the interpreter, nothing: the run needs a command.
 *
 * @param[in,out] _program  the program.
 * @param[in,out] _parser   its parser.
 * @return `true`.
 */
static
bool
d_internal_djinterp_scripts(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    (void)_program;
    (void)_parser;

    return true;
}

#endif  // D_CFG_DJINTERP_SCRIPTS


//==============================================================================
// 7.  THE PROGRAM
//==============================================================================

/**
 * @brief Gives describe, get and set their operands and options.
 *
 * @param[in,out] _describe  `describe`, or NULL where it was not made.
 * @param[in,out] _get       `get`, or NULL.
 * @param[in,out] _set       `set`, or NULL.
 * @return `true` if every command was made and took every one of them.
 */
static
bool
d_internal_djinterp_options(
    struct dj_arg_command* _describe,
    struct dj_arg_command* _get,
    struct dj_arg_command* _set
)
{
    return ( (_describe != NULL)                                &&
             (_get != NULL)                                     &&
             (_set != NULL)                                     &&
             (d_internal_djinterp_options_describe(_describe))  &&
             (d_internal_djinterp_options_get(_get))            &&
             (d_internal_djinterp_options_set(_set,
                                              true)) );
}

/**
 * @brief Adds the four commands, then their operands and options.
 *
 * @param[in,out] _program  the program.
 * @return `true` if all were made.
 */
static
bool
d_internal_djinterp_commands(
    struct dj_cli_program* _program
)
{
    struct dj_arg_command* const list =
        d_cli_program_add_command(_program,
                                  NULL,
                                  "list",
                                  "list the djins, a line each",
                                  d_internal_djinterp_work_list,
                                  NULL,
                                  NULL);
    struct dj_arg_command* const describe =
        d_cli_program_add_command(_program,
                                  NULL,
                                  "describe",
                                  "describe a djin: its commands and "
                                  "settings",
                                  d_internal_djinterp_work_describe,
                                  NULL,
                                  NULL);
    struct dj_arg_command* const get =
        d_cli_program_add_command(_program,
                                  NULL,
                                  "get",
                                  "print settings as statements that load "
                                  "back; every one, without a NAME",
                                  d_internal_djinterp_work_get,
                                  NULL,
                                  NULL);
    struct dj_arg_command* const set =
        d_cli_program_add_command(_program,
                                  NULL,
                                  "set",
                                  "write settings to the user's settings file",
                                  d_internal_djinterp_work_set,
                                  NULL,
                                  NULL);
    const bool optioned = d_internal_djinterp_options(describe,
                                                      get,
                                                      set);

    return ( (list != NULL) &&
             (optioned) );
}

/**
 * @brief Registers every core djin's frame in the program's registry: parse's,
 *        desc's, the environment printer's and the log's, then awk's frame
 *        (dframe.h), so that their settings are read from the user's file,
 *        the environment and the command line, and listed.
 *
 * @return `true` if each was registered, or was there already, which is kept.
 *
 * awk's frame is static and ready before the program runs. Registered here,
 * it is there in a build with no awk djin, which links dframe.c alone, not
 * the interpreter that d_awk_frame_apply calls; in one with the djin
 * (D_CFG_DJINTERP_AWK), the djin's record names it, and registering the
 * record finds it registered.
 */
static
bool
d_internal_djinterp_core(void)
{
    const struct dj_option_result made[5] =
    {
        d_parse_register(NULL),
        d_desc_register(NULL),
        d_env_printer_register(NULL),
        d_log_register(NULL),
        d_option_env_registry_add(d_option_env_registry(),
                                  d_awk_frame())
    };
    bool                          held    = true;

    // each frame registered, or there already
    for (size_t i = 0u; i < sizeof(made) / sizeof(made[0]); ++i)
    {
        held = ( (held) &&
                 ( (made[i].is_ok) ||
                   (d_option_result_status(&made[i]) ==
                    (int32_t)D_OPTION_STATUS_KEY_DUPLICATE) ) );
    }

    return held;
}

/**
 * @brief Writes the program's own members of its description (cli_help.h).
 *
 * @param[in]     _context  unused.
 * @param[in]     _program  the program.
 * @param[in,out] _json     the writer.
 * @return D_ARG_OK.
 *
 * `djins`: each record's name, version, summary and commands, then each frame
 * no record names, its settings alone, in the order `list` gives them; and
 * `reserved`, the names a djin's page may not take.
 */
static
int
d_internal_djinterp_help_json(
    void*                        _context,
    const struct dj_cli_program* _program,
    struct dj_cli_json*          _json
)
{
    struct dj_option_env_registry* const registry = d_option_env_registry();
    const struct dj_djin_set* const      set      = &dj_internal_djinterp_set;

    (void)_context;
    (void)_program;

    d_cli_json_member(_json,
                      "djins");
    d_cli_json_array(_json);

    // each djin's record
    for (uint32_t i = 0u; i < set->count; ++i)
    {
        const struct dj_djin* const djin = set->items[i];

        d_cli_json_object(_json);
        d_cli_json_member(_json,
                          "name");
        d_cli_json_string(_json,
                          djin->name);
        d_cli_json_member(_json,
                          "version");
        d_cli_json_string(_json,
                          djin->version);
        d_cli_json_member(_json,
                          "summary");
        d_cli_json_string(_json,
                          djin->summary);
        d_cli_json_member(_json,
                          "commands");
        d_cli_json_array(_json);

        // each of its commands
        for (size_t c = 0u; c < djin->command_count; ++c)
        {
            d_cli_json_object(_json);
            d_cli_json_member(_json,
                              "name");
            d_cli_json_string(_json,
                              djin->commands[c].name);
            d_cli_json_member(_json,
                              "summary");
            d_cli_json_string(_json,
                              djin->commands[c].summary);
            d_cli_json_end(_json);
        }

        d_cli_json_end(_json);
        d_cli_json_member(_json,
                          "settings_only");
        d_cli_json_bool(_json,
                        false);
        d_cli_json_end(_json);
    }

    // each frame
    for (uint32_t i = 0u; i < d_option_env_registry_count(registry); ++i)
    {
        const struct dj_option_env* const frame =
            d_option_env_registry_at(registry,
                                     i);

        // one no djin's record names: its settings alone
        if ( (frame->name != NULL) &&
             (d_djin_set_find(set,
                              frame->name,
                              strlen(frame->name)) ==
              NULL) )
        {
            d_cli_json_object(_json);
            d_cli_json_member(_json,
                              "name");
            d_cli_json_string(_json,
                              frame->name);
            d_cli_json_member(_json,
                              "settings_only");
            d_cli_json_bool(_json,
                            true);
            d_cli_json_end(_json);
        }
    }

    d_cli_json_end(_json);
    d_cli_json_member(_json,
                      "reserved");
    d_cli_json_array(_json);

    // each name the program keeps
    for (size_t i = 0u; dj_internal_djinterp_reserved[i] != NULL; ++i)
    {
        d_cli_json_string(_json,
                          dj_internal_djinterp_reserved[i]);
    }

    d_cli_json_end(_json);

    return D_ARG_OK;
}

/*
d_djinterp_program_make
  The kit's program, the core djins, the djins' set, the commands, and the
program's members of its description.
*/
bool
d_djinterp_program_make(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    // the program, its name, version and own commands
    if (d_cli_program_init(_program,
                           _parser,
                           "djinterp",
                           D_VERSION_STRING,
                           D_CLI_PROGRAM_COMMANDS) != D_ARG_OK)
    {
        return false;
    }

    (void)d_djin_set_init(&dj_internal_djinterp_set,
                          dj_internal_djinterp_room,
                          D_INTERNAL_DJINTERP_DJINS,
                          d_option_env_registry(),
                          dj_internal_djinterp_reserved);
    d_cli_program_set_help_json(_program,
                                d_internal_djinterp_help_json,
                                NULL);

    return ( (d_internal_djinterp_core())              &&
             (d_internal_djinterp_djins())             &&
             (d_internal_djinterp_commands(_program))  &&
             (d_internal_djinterp_routes(_program))    &&
             (d_internal_djinterp_scripts(_program,
                                          _parser)) );
}
