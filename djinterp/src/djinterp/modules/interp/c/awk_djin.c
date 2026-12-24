/*******************************************************************************
* djinterp [interp]                                                   awk_djin.c
*
*   awk's djin (awk_djin.h): its record, `run`'s options and operands, and
* the run, through dawk's hooks alone.
*   A run is made in four steps, each its own function: the program's text,
* from the block, which is a rule with no pattern, its braces its action's,
* or from -f's file or the first operand; the run's settings, the
* frame's rows and then -F and -v; its input, the operands or the call's
* value; and the run itself, through the call's two sinks, its status read
* as the call's. What a step refuses it says on the call's error, as
* "awk run: ...", and the call is trouble.
*   A list's items reach awk through a record source over the list, one
* record for each item: a text or bytes as they are, a number or a truth as
* its text, in a buffer of the source's own, and nothing as an empty record.
* A list holding a list or a table is refused before the run starts.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/interp/c/awk_djin.c
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/interp/c/awk_djin.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stdio.h>    // snprintf
#include <stdlib.h>   // malloc, free
#include <string.h>   // memcpy, memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_read_all
#include "../../../../../inc/djinterp/c/option/option_env.h"  // D_OPTION_ENV_GLOBAL
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // the call's values
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // the parse's options
#include "../../../../../inc/djinterp/tools/dawk/dframe.h"  // the awk frame
#include "../../../../../inc/djinterp/tools/dawk/dinterp.h"  // the run
#include "../../../../../inc/djinterp/tools/dawk/dparse.h"  // the program
#include "../../../../../inc/djinterp/tools/dawk/dscan.h"  // the block's end
#include "../../../../../inc/djinterp/tools/dawk/dsource.h"  // a list's records
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t,
                                                          // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


// D_INTERNAL_AWK_DJIN_FS
//   constant: -F's names.
#define D_INTERNAL_AWK_DJIN_FS       "-F,--field-separator"

// D_INTERNAL_AWK_DJIN_ASSIGN
//   constant: -v's names.
#define D_INTERNAL_AWK_DJIN_ASSIGN   "-v,--assign"

// D_INTERNAL_AWK_DJIN_FILE
//   constant: -f's names.
#define D_INTERNAL_AWK_DJIN_FILE     "-f,--file"

// D_INTERNAL_AWK_DJIN_OPERANDS
//   constant: the operands' name.
#define D_INTERNAL_AWK_DJIN_OPERANDS "OPERANDS"

// D_INTERNAL_AWK_DJIN_NUMBER_ROOM
//   constant: the room a number's or a truth's text takes, with its NUL.
#define D_INTERNAL_AWK_DJIN_NUMBER_ROOM 40u

// dj_internal_awk_djin_items
//   struct: a list as a record source: the list, the next item's index, and
// the room an item that is a number takes as text.
struct dj_internal_awk_djin_items
{
    const struct dj_value* list;
    size_t                 next;
    char                   number[D_INTERNAL_AWK_DJIN_NUMBER_ROOM];
};

// dj_internal_awk_djin_run
//   struct: what a run holds while it is made and while it runs: the
// program's text, owned where a block's braces were put round it, or read
// whole from -f's file by filesys, which frees its own; the first of the
// operands that are awk's; the program; the run; a list's records and
// their source, which the run borrows; and the room a value that is a
// number takes as text.
struct dj_internal_awk_djin_run
{
    char*                             owned;
    void*                             read;
    const char*                       text;
    size_t                            length;
    size_t                            first;
    struct dj_awk_program*            program;
    struct dj_awk_interp*             interp;
    struct dj_internal_awk_djin_items items;
    struct dj_awk_source              source;
    char                              number[D_INTERNAL_AWK_DJIN_NUMBER_ROOM];
};


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

/**
 * @brief Writes a refusal to the call's error: "awk run: ", the words, and
 *        a newline.
 *
 * @param[in] _call   the call.
 * @param[in] _words  what was refused, and why.
 * @return 2, trouble, for the caller to return.
 */
static
int
d_internal_awk_djin_refuse(
    const struct dj_djin_call* _call,
    const char*                _words
)
{
    static const char prefix[] = "awk run: ";
    const char* const words    = (_words != NULL) ? _words : "failed";

    // no error to write to
    if (_call->err.write == NULL)
    {
        return 2;
    }

    (void)_call->err.write(_call->err.context,
                           prefix,
                           sizeof(prefix) - 1u);
    (void)_call->err.write(_call->err.context,
                           words,
                           strlen(words));
    (void)_call->err.write(_call->err.context,
                           "\n",
                           1u);

    return 2;
}

/**
 * @brief Writes what a run printed to a sink of the call's: dawk's write.
 *
 * @param[in] _user    the sink, a struct dj_pack_sink.
 * @param[in] _text    the bytes.
 * @param[in] _length  how many, never none.
 * @return `true` where the sink took them all; `false` stops the run, as an
 *         output error.
 */
static
bool
d_internal_awk_djin_write(
    void*       _user,
    const char* _text,
    size_t      _length
)
{
    const struct dj_pack_sink* const sink = (const struct dj_pack_sink*)_user;

    return ( (sink->write != NULL) &&
             (sink->write(sink->context,
                          _text,
                          _length) == _length) );
}

/**
 * @brief Gives a value's text as awk takes it: a text or bytes as they are,
 *        a number or a truth written in a room of the caller's, and nothing
 *        as an empty text.
 *
 * @param[in]  _value   the value.
 * @param[out] _room    room for a number's text, of
 *                      D_INTERNAL_AWK_DJIN_NUMBER_ROOM bytes.
 * @param[out] _length  how many bytes the text has.
 * @return the text, NUL-terminated but for bytes; null for a list, a table,
 *         or an object with no text.
 */
static
const char*
d_internal_awk_djin_text_of(
    const struct dj_value* _value,
    char*                  _room,
    size_t*                _length
)
{
    int64_t integer = 0;
    double  real    = 0.0;
    bool    truth   = false;

    *_length = 0u;

    // a number or a truth: its text
    if (d_value_get_integer(_value,
                            &integer))
    {
        *_length = (size_t)snprintf(_room,
                                    D_INTERNAL_AWK_DJIN_NUMBER_ROOM,
                                    "%lld",
                                    (long long)integer);

        return _room;
    }

    if (d_value_get_real(_value,
                         &real))
    {
        *_length = (size_t)snprintf(_room,
                                    D_INTERNAL_AWK_DJIN_NUMBER_ROOM,
                                    "%.15g",
                                    real);

        return _room;
    }

    if (d_value_get_boolean(_value,
                            &truth))
    {
        _room[0] = (truth) ? '1' : '0';
        _room[1] = '\0';
        *_length = 1u;

        return _room;
    }

    // bytes, as they are
    if (d_value_tag(_value) == D_VALUE_BYTES)
    {
        return (const char*)d_value_bytes(_value,
                                          _length);
    }

    // nothing: an empty text
    if (d_value_tag(_value) == D_VALUE_NONE)
    {
        _room[0] = '\0';

        return _room;
    }

    return d_value_text(_value,
                        _length);
}

/**
 * @brief Gives a list's next item as a record: the record source's
 *        next_record.
 *
 * @param[in]  _user        the source, a struct dj_internal_awk_djin_items.
 * @param[out] _out_text    the record's bytes.
 * @param[out] _out_length  how many.
 * @return `true` with the next item's record; `false` past the last item.
 */
static
bool
d_internal_awk_djin_next_record(
    void*        _user,
    const char** _out_text,
    size_t*      _out_length
)
{
    struct dj_internal_awk_djin_items* const items =
        (struct dj_internal_awk_djin_items*)_user;
    const struct dj_value* const             item  =
        d_value_list_get(items->list,
                         items->next);

    // past the last item
    if (item == NULL)
    {
        return false;
    }

    ++items->next;
    *_out_text = d_internal_awk_djin_text_of(item,
                                             items->number,
                                             _out_length);

    // an item of no text: an empty record, checked out before the run
    if (*_out_text == NULL)
    {
        *_out_text   = "";
        *_out_length = 0u;
    }

    return true;
}

/**
 * @brief Makes a raw block's program: its text in its braces, a rule with
 *        no pattern, as awk reads `{ print $1 }`.
 *
 * @param[in]     _call  the call, its one block raw.
 * @param[in,out] _run   the run being made: its text, owned, and length.
 * @return 0; 2, said, where memory ran out.
 */
static
int
d_internal_awk_djin_block_program(
    const struct dj_djin_call*       _call,
    struct dj_internal_awk_djin_run* _run
)
{
    const struct dj_djin_block* const block = &_call->blocks[0];

    _run->owned = (char*)malloc(block->length + 3u);

    // no memory
    if (_run->owned == NULL)
    {
        return d_internal_awk_djin_refuse(_call,
                                          "out of memory");
    }

    _run->owned[0] = '{';
    memcpy(_run->owned + 1u,
           block->text,
           block->length);
    _run->owned[block->length + 1u] = '}';
    _run->owned[block->length + 2u] = '\0';
    _run->text                      = _run->owned;
    _run->length                    = block->length + 2u;

    return 0;
}

/**
 * @brief Finds the run's program text: the raw block, a rule with no
 *        pattern, else -f's file, else the first operand, which is then not
 *        one of awk's.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _run   the run being made: its text, its length, the
 *                       operands' first of awk's, and the text it owns.
 * @return 0 where there is a program; 2, said, where there is none, more
 *         than one block, or -f's file could not be read.
 */
static
int
d_internal_awk_djin_program(
    const struct dj_djin_call*       _call,
    struct dj_internal_awk_djin_run* _run
)
{
    size_t                           count = 0u;
    size_t                           files = 0u;
    const struct dj_pack_text* const words =
        d_arg_option_values(d_arg_command_option(_call->parsed,
                                                 D_INTERNAL_AWK_DJIN_OPERANDS),
                            &count);
    const struct dj_pack_text* const file  =
        d_arg_option_values(d_arg_command_option(_call->parsed,
                                                 "--file"),
                            &files);

    // more than one program block
    if (_call->block_count > 1u)
    {
        return d_internal_awk_djin_refuse(_call,
                                          "one program block, not more");
    }

    // a block: the program's one rule
    if (_call->block_count == 1u)
    {
        return d_internal_awk_djin_block_program(_call,
                                                 _run);
    }

    // -f: its file's text
    if ( (file != NULL) &&
         (files > 0u) )
    {
        _run->read = d_file_read_all(file[files - 1u].data,
                                     &_run->length);
        _run->text = (const char*)_run->read;

        return (_run->read != NULL)
               ? 0
               : d_internal_awk_djin_refuse(_call,
                                            "the program's file could not "
                                            "be read");
    }

    // no program at all
    if ( (words == NULL) ||
         (count == 0u) )
    {
        return d_internal_awk_djin_refuse(_call,
                                          "no program: give one as a "
                                          "block, a text or -f FILE");
    }

    _run->text   = words[0].data;
    _run->length = words[0].length;
    _run->first  = 1u;

    return 0;
}

/**
 * @brief Gives the run its settings: the awk frame's rows, then -F, then
 *        each -v, which win over them.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _run   the run being made, its interpreter made.
 * @return 0; 2, said, where a row could not be given, -F's separator could
 *         not, or a -v is not an assignment.
 */
static
int
d_internal_awk_djin_settings(
    const struct dj_djin_call*       _call,
    struct dj_internal_awk_djin_run* _run
)
{
    size_t                           fs_count     = 0u;
    size_t                           assign_count = 0u;
    const struct dj_pack_text* const fs           =
        d_arg_option_values(d_arg_command_option(_call->parsed,
                                                 "--field-separator"),
                            &fs_count);
    const struct dj_pack_text* const assigns      =
        d_arg_option_values(d_arg_command_option(_call->parsed,
                                                 "--assign"),
                            &assign_count);

    // the frame's rows
    if (!d_awk_frame_apply(NULL,
                           D_OPTION_ENV_GLOBAL,
                           _run->interp))
    {
        return d_internal_awk_djin_refuse(_call,
                                          "the awk frame's rows could not "
                                          "be given");
    }

    // -F: FS, as it is given
    if ( (fs != NULL)     &&
         (fs_count > 0u)  &&
         (!d_awk_interp_set_variable(_run->interp,
                                     "FS",
                                     fs[fs_count - 1u].data,
                                     fs[fs_count - 1u].length)) )
    {
        return d_internal_awk_djin_refuse(_call,
                                          "-F's separator could not be "
                                          "given");
    }

    // each -v, its escapes read; none where the parse kept none
    for (size_t i = 0u; i < ((assigns != NULL) ? assign_count : 0u); ++i)
    {
        // not an assignment
        if (!d_awk_interp_assign(_run->interp,
                                 assigns[i].data))
        {
            return d_internal_awk_djin_refuse(_call,
                                              "a -v is NAME=VALUE");
        }
    }

    return 0;
}

/**
 * @brief Gives the run the call's value as its input: a text whole, for RS
 *        to split; a list an item a record; a number or a truth its text;
 *        and no value nothing, from a script, and standard input from the
 *        command line, which gives no `run_block`.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _run   the run being made, its interpreter made.
 * @return 0; 2, said, for a value awk takes no records from, a list holding
 *         a list or a table, or memory that ran out.
 */
static
int
d_internal_awk_djin_value(
    const struct dj_djin_call*       _call,
    struct dj_internal_awk_djin_run* _run
)
{
    const struct dj_value* const input  = _call->input;
    size_t                       length = 0u;

    // no value: nothing from a script, standard input from the command line
    if ( (input == NULL) ||
         (d_value_tag(input) == D_VALUE_NONE) )
    {
        return ( (_call->run_block == NULL) ||
                 (d_awk_interp_add_text(_run->interp,
                                        "-",
                                        NULL,
                                        0u)) )
               ? 0
               : d_internal_awk_djin_refuse(_call,
                                            "out of memory");
    }

    // a list: an item a record, each checked before the run
    if (d_value_tag(input) == D_VALUE_LIST)
    {
        // each item, one awk takes as text
        for (size_t i = 0u; i < d_value_list_count(input); ++i)
        {
            // a list or a table among them
            if (d_internal_awk_djin_text_of(d_value_list_get(input,
                                                             i),
                                            _run->items.number,
                                            &length) == NULL)
            {
                return d_internal_awk_djin_refuse(_call,
                                                  "a list's items are texts, "
                                                  "numbers or truths");
            }
        }

        _run->items.list          = input;
        _run->items.next          = 0u;
        _run->source.user         = &_run->items;
        _run->source.next_record  = d_internal_awk_djin_next_record;
        _run->source.release      = NULL;

        return (d_awk_interp_set_source(_run->interp,
                                        &_run->source))
               ? 0
               : d_internal_awk_djin_refuse(_call,
                                            "the list could not be given as "
                                            "records");
    }

    const char* const text = d_internal_awk_djin_text_of(input,
                                                         _run->number,
                                                         &length);

    // a table, or an object of no text
    if (text == NULL)
    {
        return d_internal_awk_djin_refuse(_call,
                                          "awk takes a text, a list, a "
                                          "number or a truth");
    }

    return (d_awk_interp_add_text(_run->interp,
                                  "-",
                                  text,
                                  length))
           ? 0
           : d_internal_awk_djin_refuse(_call,
                                        "out of memory");
}

/**
 * @brief Gives the run its input: awk's operands, else the call's value,
 *        else nothing from a script, and standard input from the command
 *        line.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _run   the run being made, its interpreter made.
 * @return 0; 2, said, where an operand or the value could not be given, or
 *         the value is one awk takes no records from.
 */
static
int
d_internal_awk_djin_input(
    const struct dj_djin_call*       _call,
    struct dj_internal_awk_djin_run* _run
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const words =
        d_arg_option_values(d_arg_command_option(_call->parsed,
                                                 D_INTERNAL_AWK_DJIN_OPERANDS),
                            &count);

    // awk's operands: files and assignments, which dawk reads in turn
    if ( (words != NULL) &&
         (count > _run->first) )
    {
        // each operand
        for (size_t i = _run->first; i < count; ++i)
        {
            // not added
            if (!d_awk_interp_add_input(_run->interp,
                                        words[i].data))
            {
                return d_internal_awk_djin_refuse(_call,
                                                  "an operand could not be "
                                                  "given");
            }
        }

        return 0;
    }

    return d_internal_awk_djin_value(_call,
                                     _run);
}

/**
 * @brief Runs the program: its output through the call's, and its status as
 *        the call's.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _run   the run, made.
 * @return 0 for an exit of 0; 1 for 1; 2 for any other, said with the
 *         exit's status, and for an error, dawk's words said.
 */
static
int
d_internal_awk_djin_go(
    const struct dj_djin_call*       _call,
    struct dj_internal_awk_djin_run* _run
)
{
    const struct dj_awk_sink out =
    {
        (void*)&_call->out,
        d_internal_awk_djin_write,
        NULL
    };
    const struct dj_awk_sink err =
    {
        (void*)&_call->err,
        d_internal_awk_djin_write,
        NULL
    };

    // the sinks: the call's
    if ( (!d_awk_interp_set_output(_run->interp,
                                   &out)) ||
         (!d_awk_interp_set_error_output(_run->interp,
                                         &err)) )
    {
        return d_internal_awk_djin_refuse(_call,
                                          "the output could not be given");
    }

    const int         status = d_awk_interp_run(_run->interp);
    const char* const error  = d_awk_interp_error(_run->interp);

    // an error: dawk's words
    if (error != NULL)
    {
        return d_internal_awk_djin_refuse(_call,
                                          error);
    }

    // an exit past 1: trouble, its status said
    if ( (status != 0) &&
         (status != 1) )
    {
        char words[64];  // filled before it is read

        (void)snprintf(words,
                       sizeof(words),
                       "the program exited with %d",
                       status);

        return d_internal_awk_djin_refuse(_call,
                                          words);
    }

    return status;
}

/**
 * @brief Defines `run`'s options and operands: -F FS, -v NAME=VALUE, which
 *        may be given again, -f FILE, and the operands.
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY where one was not added.
 */
static
int
d_internal_awk_djin_run_define(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    struct dj_arg_option* const fs       =
        d_arg_command_add_option(_command,
                                 D_INTERNAL_AWK_DJIN_FS,
                                 "the field separator, FS, for this run");
    struct dj_arg_option* const assign   =
        d_arg_command_add_option(_command,
                                 D_INTERNAL_AWK_DJIN_ASSIGN,
                                 "a variable, given before the run starts; "
                                 "may be given again");
    struct dj_arg_option* const file     =
        d_arg_command_add_option(_command,
                                 D_INTERNAL_AWK_DJIN_FILE,
                                 "the file the program is read from");
    struct dj_arg_option* const operands =
        d_arg_command_add_option(_command,
                                 D_INTERNAL_AWK_DJIN_OPERANDS,
                                 "the program's text, where no block or -f "
                                 "gives it, then files and NAME=VALUE "
                                 "assignments");

    (void)_program;

    // one not added
    if ( (fs == NULL)      ||
         (assign == NULL)  ||
         (file == NULL)    ||
         (operands == NULL) )
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    (void)d_arg_option_set_type_name(fs,
                                     "FS");
    (void)d_arg_option_set_type_name(assign,
                                     "NAME=VALUE");
    (void)d_arg_option_set_type_name(file,
                                     "FILE");
    d_arg_option_set_multi_option_policy(assign,
                                         D_ARG_MULTI_TAKE_ALL);
    d_arg_option_set_expected_range(operands,
                                    0,
                                    -1);

    return D_ARG_OK;
}

/**
 * @brief Runs `run`: its program, settings and input found, the run made
 *        and run through the call's sinks.
 *
 * @param[in,out] _call  the call.
 * @return 0, 1 or 2, as d_internal_awk_djin_go says; 2, said, where a step
 *         before it refused, the program did not parse, or memory ran out.
 */
static
int
d_internal_awk_djin_run(
    struct dj_djin_call* _call
)
{
    struct dj_internal_awk_djin_run run;  // filled before it is read
    int                             status = 2;

    memset(&run,
           0,
           sizeof(run));
    status = d_internal_awk_djin_program(_call,
                                         &run);

    // the program's text: parsed
    if (status == 0)
    {
        run.program = d_awk_parse(run.text,
                                  run.length,
                                  "awk run");
        status      = (run.program != NULL)
                      ? 0
                      : d_internal_awk_djin_refuse(_call,
                                                   d_awk_parse_error());
    }

    // the program: a run of it
    if (status == 0)
    {
        run.interp = d_awk_interp_new(run.program);
        status     = (run.interp != NULL)
                     ? 0
                     : d_internal_awk_djin_refuse(_call,
                                                  "out of memory");
    }

    // its settings, its input, and the run
    if (status == 0)
    {
        status = d_internal_awk_djin_settings(_call,
                                              &run);
    }

    if (status == 0)
    {
        status = d_internal_awk_djin_input(_call,
                                           &run);
    }

    if (status == 0)
    {
        status = d_internal_awk_djin_go(_call,
                                        &run);
    }

    d_awk_interp_free(run.interp);
    d_awk_program_free(run.program);
    free(run.owned);

    // -f's text: filesys's to free
    if (run.read != NULL)
    {
        D_CFG_FILE_FREE(run.read);
    }

    return status;
}

// dj_internal_awk_djin_commands
//   constant: awk's command, `run`, which takes a raw block.
static const struct dj_djin_command dj_internal_awk_djin_commands[] =
{
    D_DJIN_COMMAND_BLOCK("run",
                         "run an awk program over the input or the files",
                         d_internal_awk_djin_run_define,
                         d_internal_awk_djin_run,
                         D_DJIN_BLOCK_RAW,
                         d_awk_djin_block_end)
};

// dj_internal_awk_djin_record
//   object: awk's record, its settings the awk frame, set at the first call.
static struct dj_djin dj_internal_awk_djin_record =
    D_DJIN("awk",
           "0.9.0",
           "awk programs, run by dawk",
           dj_internal_awk_djin_commands,
           sizeof(dj_internal_awk_djin_commands) /
               sizeof(dj_internal_awk_djin_commands[0]),
           NULL);


//==============================================================================
// 1.  THE RECORD
//==============================================================================

/*
d_awk_djin_record
  The static record, its frame the awk frame.
*/
const struct dj_djin*
d_awk_djin_record(void)
{
    dj_internal_awk_djin_record.settings = d_awk_frame();

    return &dj_internal_awk_djin_record;
}

/*
d_awk_djin_block_end
  dawk's scanner, which reports to the sink; its end the brace's offset.
*/
bool
d_awk_djin_block_end(
    const char*                 _text,
    size_t                      _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    size_t*                     _end
)
{
    struct dj_awk_block_end end;  // filled before it is read

    // not closed: the scanner said why
    if (!d_awk_scan_block(_text,
                          _length,
                          _at,
                          _diag,
                          &end))
    {
        return false;
    }

    *_end = end.offset;

    return true;
}


#endif  // RE_STD_HAS_INT64
