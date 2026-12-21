/*******************************************************************************
* djinterp [parse.cli]                                          arg_completion.c
*
* Shell completion, declared in arg_completion.h and arg_internal.h (11.1 and
* 11.2.1 to 11.2.3).
*   The shells' names; the model - the command tree as completion sees it,
* from which every shell's script is written: the commands help shows, in
* breadth-first order, each with its subcommands' names, its options and
* their names, in the order the parse searches them, and how each option's
* values complete; the text the writers share; d_arg_completion_script,
* which hands the model to the shell's writer - arg_completion_sh.c for
* bash and zsh, arg_completion_fish.c, arg_completion_pwsh.c - and the
* option that asks for a script.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/cli/arg_parser/arg_completion.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_completion.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strstr
// djinterp
#include "../../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text, dj_pack_sink
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // dj_arg_command
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_common.h"  // buffers, lists, statuses
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // dj_arg_option
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_type.h"  // type flags
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_validator.h"  // dj_arg_validator
#include "./arg_internal.h"  // the model, failures, characters, growth
// re_std
#include "../../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

#if (D_INTERNAL_ARG_PARSER_COMPLETION == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_shell_names
//   constant: each shell's name, in dj_arg_shell's order, then "pwsh", which
// names PowerShell too.
static const char* const dj_internal_shell_names[] =
{
    "bash",
    "zsh",
    "fish",
    "powershell",
    "pwsh"
};

// SHELL_NAME_COUNT
//   constant: how many names dj_internal_shell_names holds.
static const size_t SHELL_NAME_COUNT =
    sizeof(dj_internal_shell_names) / sizeof(dj_internal_shell_names[0]);

// dj_internal_shell_set
//   constant: the names as a rejection lists them, as CLI11's IsMember
// writes its set.
static const char dj_internal_shell_set[] = "{bash,zsh,fish,powershell,pwsh}";

// dj_internal_default_description
//   constant: the completion option's help text when none is given.
static const char dj_internal_default_description[] =
    "Print a completion script for a shell (bash, zsh, fish or powershell) "
    "and exit";

// dj_internal_hex_digits
//   constant: the digits an identifier writes a byte with.
static const char dj_internal_hex_digits[] = "0123456789abcdef";

// dj_arg_internal_complete_listing
//   struct: a listing of an option's choices under way: the model they are
// copied into, and where the option's own begin.
struct dj_arg_internal_complete_listing
{
    struct dj_arg_internal_model* model;
    size_t                        first;
};

// dj_arg_internal_complete_writer
//   type: a shell's writer, as arg_internal.h declares them.
typedef int (*dj_arg_internal_complete_writer)(
    const struct dj_arg_internal_model* _model,
    struct dj_pack_text                 _program,
    struct dj_arg_buffer*               _out);

// dj_internal_writers
//   constant: each shell's writer, in dj_arg_shell's order.
static const dj_arg_internal_complete_writer dj_internal_writers[] =
{
    d_arg_internal_complete_bash,
    d_arg_internal_complete_zsh,
    d_arg_internal_complete_fish,
    d_arg_internal_complete_pwsh
};


//==============================================================================
// 1.  SHELLS
//==============================================================================

/*
d_arg_shell_from_name
  The shell a name names, ASCII case aside; "pwsh" is PowerShell. A span
without bytes names none.
*/
int
d_arg_shell_from_name(
    struct dj_pack_text _name
)
{
    // validate the parameters
    if (!_name.data)
    {
        return -1;
    }

    // each name in turn
    for (size_t index = 0u; index < SHELL_NAME_COUNT; ++index)
    {
        if (d_arg_internal_equal_nocase_cstr(_name,
                                             dj_internal_shell_names[index]))
        {
            return (index < (size_t)D_ARG_SHELL_COUNT)
                   ? (int)index
                   : (int)D_ARG_SHELL_POWERSHELL;
        }
    }

    return -1;
}

/*
d_arg_shell_name
  A shell's first name; "" for anything else.
*/
const char*
d_arg_shell_name(
    int _shell
)
{
    return ( (_shell >= 0) &&
             (_shell < (int)D_ARG_SHELL_COUNT) )
           ? dj_internal_shell_names[_shell]
           : "";
}


//==============================================================================
// 2.  THE MODEL
//==============================================================================

/**
 * @brief Makes room in a model's array for one more element.
 *
 * @param[in]     _items     the array; NULL when it has no storage yet.
 * @param[in]     _count     how many elements it holds.
 * @param[in,out] _capacity  its capacity in elements, updated when it grows.
 * @param[in]     _size      the size of one element.
 * @return the array, grown when it was full, which replaces `_items`; NULL when
 *         it could not grow, the array then as it was.
 *
 * An array with room for one more element: the array, grown when full and
 * its capacity updated; NULL when it could not grow, the array then as it was.
 */
D_STATIC
void*
d_internal_complete_room(
    void*   _items,
    size_t  _count,
    size_t* _capacity,
    size_t  _size
)
{
    // room already
    if (_count < *_capacity)
    {
        return _items;
    }

    size_t      capacity = 0u;
    void* const items    = d_arg_internal_grow(_items,
                                               *_capacity,
                                               _count + 1u,
                                               _size,
                                               &capacity);

    // the capacity it grew to
    if (items != NULL)
    {
        *_capacity = capacity;
    }

    return items;
}

/**
 * @brief Spells a command's switches as the scripts read them.
 *
 * @param[in]  _command  the command.
 * @param[out] _out      receives the letters, NUL-terminated; room for five.
 *
 * A command's switches as the scripts spell them: `s` for subcommand
 * fallthrough, `f` for fallthrough, `w` for Windows-style options, `e` for
 * extra arguments kept - by an extras mode that keeps them, or as a prefix
 * command keeps them - and `-` alone for none.
 */
D_STATIC
void
d_internal_complete_flags(
    const struct dj_arg_command* _command,
    char*                        _out
)
{
    const int extras = _command->allow_extras;
    size_t    length = 0u;

    // subcommand fallthrough
    if (d_arg_command_has_flag(_command,
                               D_ARG_COMMAND_SUBCOMMAND_FALLTHROUGH))
    {
        _out[length++] = 's';
    }

    // fallthrough
    if (d_arg_command_has_flag(_command,
                               D_ARG_COMMAND_FALLTHROUGH))
    {
        _out[length++] = 'f';
    }

    // Windows-style options
    if (d_arg_command_has_flag(_command,
                               D_ARG_COMMAND_WINDOWS_STYLE))
    {
        _out[length++] = 'w';
    }

    // extra arguments kept
    if ( ( (extras != (int)D_ARG_EXTRAS_ERROR)                &&
           (extras != (int)D_ARG_EXTRAS_ERROR_IMMEDIATELY) )   ||
         (_command->prefix_command != (int)D_ARG_PREFIX_OFF) )
    {
        _out[length++] = 'e';
    }

    // none at all
    if (length == 0u)
    {
        _out[length++] = '-';
    }

    _out[length] = '\0';

    return;
}

/**
 * @brief Adds a command to the end of a model's.
 *
 * @param[in,out] _model    the model.
 * @param[in]     _command  the command.
 * @param[in]     _parent   its parent's place in the model.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY with the model unchanged.
 *
 * A command at the end of the model's, under `_parent`; its lists are
 * filled in when its turn comes.
 */
D_STATIC
int
d_internal_complete_add_command(
    struct dj_arg_internal_model* _model,
    const struct dj_arg_command*  _command,
    size_t                        _parent
)
{
    void* const items = d_internal_complete_room(_model->commands,
                                                 _model->command_count,
                                                 &_model->command_capacity,
                                                 sizeof(*_model->commands));

    // check if memory allocation was successful
    if (!items)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    struct dj_arg_internal_complete_command* const record =
        (struct dj_arg_internal_complete_command*)items +
        _model->command_count;

    _model->commands    = (struct dj_arg_internal_complete_command*)items;
    record->command     = _command;
    record->parent      = _parent;
    record->most        = _command->require_subcommand_max;
    record->first_name  = 0u;
    record->names       = 0u;
    record->first_entry = 0u;
    record->entries     = 0u;
    d_internal_complete_flags(_command,
                              record->flags);
    _model->command_count++;

    return D_ARG_OK;
}

/**
 * @brief Adds a subcommand's name or alias to the end of a model's.
 *
 * @param[in,out] _model    the model.
 * @param[in]     _command  the place of the command the name is under.
 * @param[in]     _target   the place of the command it leads to.
 * @param[in]     _name     the name, which stays the command's.
 * @param[in]     _summary  the description's first line, borrowed.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY with the model unchanged.
 *
 * A subcommand's name or alias at the end of the model's.
 */
D_STATIC
int
d_internal_complete_add_name(
    struct dj_arg_internal_model* _model,
    size_t                        _command,
    size_t                        _target,
    const char*                   _name,
    struct dj_pack_text           _summary
)
{
    void* const items = d_internal_complete_room(_model->names,
                                                 _model->name_count,
                                                 &_model->name_capacity,
                                                 sizeof(*_model->names));

    // check if memory allocation was successful
    if (!items)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    struct dj_arg_internal_complete_name* const record =
        (struct dj_arg_internal_complete_name*)items + _model->name_count;

    _model->names   = (struct dj_arg_internal_complete_name*)items;
    record->command = _command;
    record->target  = _target;
    record->name    = _name;
    record->summary = _summary;
    _model->name_count++;

    return D_ARG_OK;
}

/**
 * @brief Adds an option's name to the end of a model's.
 *
 * @param[in,out] _model   the model.
 * @param[in]     _option  the option's place in the model.
 * @param[in]     _name    the name, without its dashes, which stays the
 *                         option's.
 * @param[in]     _long    whether it is a long name.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY with the model unchanged.
 *
 * An option's name at the end of the model's.
 */
D_STATIC
int
d_internal_complete_add_entry(
    struct dj_arg_internal_model* _model,
    size_t                        _option,
    const char*                   _name,
    bool                          _long
)
{
    void* const items = d_internal_complete_room(_model->entries,
                                                 _model->entry_count,
                                                 &_model->entry_capacity,
                                                 sizeof(*_model->entries));

    // check if memory allocation was successful
    if (!items)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    struct dj_arg_internal_complete_entry* const record =
        (struct dj_arg_internal_complete_entry*)items + _model->entry_count;

    _model->entries   = (struct dj_arg_internal_complete_entry*)items;
    record->option    = _option;
    record->name      = _name;
    record->long_name = _long;
    _model->entry_count++;

    return D_ARG_OK;
}

/**
 * @brief Copies a value a validator lists into a model's choices.
 *
 * @param[in] _choice   the value.
 * @param[in] _context  the dj_arg_internal_complete_listing: the model, and
 *                      where the option's choices begin.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY with the choices unchanged.
 *
 * A value a validator lists, copied into the model's choices, unless the
 * option's choices so far hold it already.
 */
D_STATIC
int
d_internal_complete_choice(
    struct dj_pack_text _choice,
    void*               _context
)
{
    struct dj_arg_internal_complete_listing* const listing =
        (struct dj_arg_internal_complete_listing*)_context;
    struct dj_arg_string_list* const               choices =
        &listing->model->choices;

    // the option's choices so far
    for (size_t index = listing->first; index < choices->count; ++index)
    {
        if (d_arg_internal_equal(_choice,
                                 d_arg_internal_text_of(
                                     choices->items[index])))
        {
            return D_ARG_OK;
        }
    }

    return d_arg_string_list_append(choices,
                                    _choice);
}

/**
 * @brief Tells whether a validator speaks for an option's values in completion.
 *
 * @param[in] _validator  the validator.
 * @return `true` for one that is active, was made, and applies to every value
 *         or to the first; `false` otherwise.
 *
 * Whether a validator speaks for an option's values in completion: one
 * that is active, was made, and applies to every value or to the first.
 */
D_STATIC
bool
d_internal_complete_applies(
    const struct dj_arg_validator* _validator
)
{
    return ( ((_validator->flags & D_ARG_VALIDATOR_ACTIVE) != 0u)  &&
             (_validator->status == D_ARG_OK)                      &&
             (_validator->application_index < 1) );
}

/**
 * @brief Appends the choices an option's validators list to a model's.
 *
 * @param[in,out] _model   the model.
 * @param[in]     _option  the option.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY, or the status a listing
 *         stopped with.
 *
 * The choices an option's validators list, appended to the model's: those
 * of each validator that speaks for the values.
 */
D_STATIC
int
d_internal_complete_listed(
    struct dj_arg_internal_model* _model,
    const struct dj_arg_option*   _option
)
{
    struct dj_arg_internal_complete_listing listing = { NULL, 0u };
    int                                     status  = D_ARG_OK;

    listing.model = _model;
    listing.first = _model->choices.count;

    // each validator that speaks for the values
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _option->validators.count) );
         ++index)
    {
        const struct dj_arg_validator* const validator =
            &_option->validators.items[index];

        if (d_internal_complete_applies(validator))
        {
            status = d_arg_validator_each_choice(validator,
                                                 d_internal_complete_choice,
                                                 &listing);
        }
    }

    return status;
}

/**
 * @brief Tells how an option's values complete when no choices list them.
 *
 * @param[in] _option  the option.
 * @return D_ARG_INTERNAL_COMPLETE_NOTHING, D_ARG_INTERNAL_COMPLETE_DIRECTORIES,
 *         or D_ARG_INTERNAL_COMPLETE_FILES.
 *
 * How values complete that no choices list: as nothing when a validator
 * takes numbers; else as directories or files when one takes paths; else as
 * nothing for a bound number, truth value, character or enumeration; and as
 * files for anything else.
 */
D_STATIC
int
d_internal_complete_value_kind(
    const struct dj_arg_option* _option
)
{
    const uint32_t numeric = D_ARG_TYPE_FLAG_INTEGER |
                             D_ARG_TYPE_FLAG_FLOAT   |
                             D_ARG_TYPE_FLAG_BOOL    |
                             D_ARG_TYPE_FLAG_CHAR    |
                             D_ARG_TYPE_FLAG_ENUM;
    uint32_t       kinds   = 0u;

    // what the validators that speak for the values take
    for (size_t index = 0u; index < _option->validators.count; ++index)
    {
        if (d_internal_complete_applies(
                &_option->validators.items[index]))
        {
            kinds |= _option->validators.items[index].flags;
        }
    }

    // numbers
    if ((kinds & D_ARG_VALIDATOR_NUMBER) != 0u)
    {
        return (int)D_ARG_INTERNAL_COMPLETE_NOTHING;
    }

    // directories, or files
    if ((kinds & D_ARG_VALIDATOR_PATH) != 0u)
    {
        return ((kinds & D_ARG_VALIDATOR_DIRECTORY) != 0u)
               ? (int)D_ARG_INTERNAL_COMPLETE_DIRECTORIES
               : (int)D_ARG_INTERNAL_COMPLETE_FILES;
    }

    return ( (_option->type != NULL) &&
             ((_option->type->flags & numeric) != 0u) )
           ? (int)D_ARG_INTERNAL_COMPLETE_NOTHING
           : (int)D_ARG_INTERNAL_COMPLETE_FILES;
}

/**
 * @brief Writes a count of values as the scripts read it.
 *
 * @param[in] _option  the option.
 * @param[in] _count   the count.
 * @return D_INTERNAL_ARG_COMPLETE_UNLIMITED for an option that takes extra
 *         arguments, or a count at CLI11's unlimited one; `_count` otherwise.
 *
 * A count of values as the scripts write it: unlimited for an option that
 * takes extra arguments, or for a count at CLI11's unlimited one.
 */
D_STATIC
int
d_internal_complete_count(
    const struct dj_arg_option* _option,
    int                         _count
)
{
    return ( (d_arg_option_has_flag(_option,
                                    D_ARG_OPTION_ALLOW_EXTRA_ARGS)) ||
             (_count >= (int)D_ARG_EXPECTED_UNLIMITED) )
           ? D_INTERNAL_ARG_COMPLETE_UNLIMITED
           : _count;
}

/**
 * @brief Fills an option record's counts and how its values complete.
 *
 * @param[in,out] _model   the model, whose choices gain the option's.
 * @param[in,out] _record  the record, its option set.
 * @param[in]     _shown   whether help shows the option.
 * @return D_ARG_OK, or the failure of listing the choices.
 *
 * An option record's counts and kind: the values a name of it takes -
 * CLI11's min_num and max_num - and as a positional; then, for one that
 * takes values, how they complete: as its choices, if its validators list
 * any, or as d_internal_complete_value_kind says - or, for one help
 * hides, as nothing.
 */
D_STATIC
int
d_internal_complete_values(
    struct dj_arg_internal_model*           _model,
    struct dj_arg_internal_complete_option* _record,
    bool                                    _shown
)
{
    const struct dj_arg_option* const option = _record->option;
    const int                         least  = d_arg_internal_parse_min(option);
    const int                         most   = d_arg_internal_parse_max(option);

    _record->least        = (least > 0) ? least : 0;
    _record->most         = d_internal_complete_count(option,
                                                      most);
    _record->slots        = d_arg_option_is_positional(option)
                            ? d_internal_complete_count(
                                  option,
                                  d_arg_option_items_expected_max(option))
                            : 0;
    _record->first_choice = _model->choices.count;
    _record->choices      = 0u;
    _record->kind         = (int)D_ARG_INTERNAL_COMPLETE_NOTHING;

    // no values at all
    if ( (_record->most == 0) &&
         (_record->slots == 0) )
    {
        _record->kind = (int)D_ARG_INTERNAL_COMPLETE_NONE;

        return D_ARG_OK;
    }

    // an option help hides completes as nothing
    if (!_shown)
    {
        return D_ARG_OK;
    }

    const int status = d_internal_complete_listed(_model,
                                                  option);

    _record->choices = _model->choices.count - _record->first_choice;
    _record->kind    = (_record->choices > 0u)
                       ? (int)D_ARG_INTERNAL_COMPLETE_CHOICES
                       : d_internal_complete_value_kind(option);

    return status;
}

/**
 * @brief Determines whether the command an option is recorded under lists a
 *        name already.
 *
 * @param[in] _model   the model, its command's names being recorded.
 * @param[in] _option  the option's index in the model.
 * @param[in] _name    the name, without its dashes.
 * @param[in] _long    whether it is a long name.
 * @return whether a name of the command's, recorded since its own began,
 *         is the same: an earlier option's.
 *
 * The earlier option is the one the parse finds the name in: a command's
 * own options are searched before its groups', in the order recorded.
 */
D_STATIC
bool
d_internal_complete_known(
    const struct dj_arg_internal_model* _model,
    size_t                              _option,
    const char*                         _name,
    bool                                _long
)
{
    const size_t command = _model->options[_option].command;

    // each name the command lists so far
    for (size_t index = _model->commands[command].first_entry;
         index < _model->entry_count;
         ++index)
    {
        if ( (_model->entries[index].long_name == _long) &&
             (strcmp(_model->entries[index].name,
                     _name) == 0) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Records an option's name at the end of the model's, unless its
 *        command lists it already.
 *
 * @param[in,out] _model  the model.
 * @param[in]     _index  the option's index in the model.
 * @param[in]     _name   the name, without its dashes.
 * @param[in]     _long   whether it is a long name.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY.
 *
 * An option group's copy of the help-all flag, or a name a command gave an
 * option after one of its groups had it, is the parse's to find in the
 * option before it: a script lists each name once, for that option.
 */
D_STATIC
int
d_internal_complete_name_once(
    struct dj_arg_internal_model* _model,
    size_t                        _index,
    const char*                   _name,
    bool                          _long
)
{
    return d_internal_complete_known(_model,
                                     _index,
                                     _name,
                                     _long)
           ? D_ARG_OK
           : d_internal_complete_add_entry(_model,
                                           _index,
                                           _name,
                                           _long);
}

/**
 * @brief Adds an option's names to a model's, but for those its command lists
 *        already.
 *
 * @param[in,out] _model   the model.
 * @param[in]     _index   the option's place in the model.
 * @param[in]     _option  the option.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY.
 *
 * An option's names, each at the end of the model's but for one its command
 * lists already: the short ones, then the long ones.
 */
D_STATIC
int
d_internal_complete_names(
    struct dj_arg_internal_model* _model,
    size_t                        _index,
    const struct dj_arg_option*   _option
)
{
    int status = D_ARG_OK;

    // each short name
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _option->short_names.count) );
         ++index)
    {
        status =
            d_internal_complete_name_once(_model,
                                          _index,
                                          _option->short_names.items[index],
                                          false);
    }

    // each long name
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _option->long_names.count) );
         ++index)
    {
        status = d_internal_complete_name_once(_model,
                                               _index,
                                               _option->long_names.items[index],
                                               true);
    }

    return status;
}

/**
 * @brief Adds an option of a command to a model, if completion knows it.
 *
 * @param[in,out] _model    the model.
 * @param[in]     _command  the place of the command it is recorded under.
 * @param[in]     _option   the option.
 * @return D_ARG_OK; D_ARG_ERROR_OUT_OF_MEMORY; or the failure of listing its
 *         choices.
 *
 * An option of the command at `_command`, if completion knows it: a
 * positional always - one help hides completing as nothing - and a named
 * option help shows, with its names.
 */
D_STATIC
int
d_internal_complete_add_option(
    struct dj_arg_internal_model* _model,
    size_t                        _command,
    const struct dj_arg_option*   _option
)
{
    const bool shown = (d_arg_option_group(_option)[0] != '\0');
    const bool named = ( (shown) &&
                         (d_arg_option_is_nonpositional(_option)) );

    // an option completion does not know
    if ( (!named) &&
         (!d_arg_option_is_positional(_option)) )
    {
        return D_ARG_OK;
    }

    void* const items = d_internal_complete_room(_model->options,
                                                 _model->option_count,
                                                 &_model->option_capacity,
                                                 sizeof(*_model->options));

    // check if memory allocation was successful
    if (!items)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    struct dj_arg_internal_complete_option* const record =
        (struct dj_arg_internal_complete_option*)items + _model->option_count;

    _model->options = (struct dj_arg_internal_complete_option*)items;
    record->option  = _option;
    record->command = _command;
    record->summary = d_arg_internal_complete_line_text(_option->description);
    _model->option_count++;

    const int status = d_internal_complete_values(_model,
                                                  record,
                                                  shown);

    return ( (status == D_ARG_OK) &&
             (named) )
           ? d_internal_complete_names(_model,
                                       _model->option_count - 1u,
                                       _option)
           : status;
}

/**
 * @brief Tells whether help shows a subcommand or an option group.
 *
 * @param[in] _command  the subcommand or option group.
 * @return `true` for one enabled, outside the empty group; `false` otherwise.
 *
 * Whether help shows a subcommand or an option group: one enabled, outside
 * the empty group.
 */
D_STATIC
bool
d_internal_complete_shown(
    const struct dj_arg_command* _command
)
{
    return ( (!d_arg_command_has_flag(_command,
                                      D_ARG_COMMAND_DISABLED)) &&
             (d_arg_command_group(_command)[0] != '\0') );
}

/**
 * @brief Adds a command's options, then those of each option group help shows,
 *        to a model.
 *
 * @param[in,out] _model    the model.
 * @param[in]     _index    the place of the command they are recorded under.
 * @param[in]     _command  the command or option group whose options are added.
 * @return D_ARG_OK, or the failure of an option's addition.
 *
 * A command's options, then those of each option group it holds that help
 * shows, in turn - the order the parse searches them in - recorded under
 * the command at `_index`.
 */
D_STATIC
int
d_internal_complete_options(
    struct dj_arg_internal_model* _model,
    size_t                        _index,
    const struct dj_arg_command*  _command
)
{
    int status = D_ARG_OK;

    // each option
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _command->options.count) );
         ++index)
    {
        status = d_internal_complete_add_option(_model,
                                                _index,
                                                _command->options.items[index]);
    }

    // each option group shown
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _command->subcommands.count) );
         ++index)
    {
        const struct dj_arg_command* const group =
            _command->subcommands.items[index];

        if ( (d_arg_command_is_option_group(group)) &&
             (d_internal_complete_shown(group)) )
        {
            status = d_internal_complete_options(_model,
                                                 _index,
                                                 group);
        }
    }

    return status;
}

/**
 * @brief Adds a subcommand, with its name and aliases, to a model.
 *
 * @param[in,out] _model  the model.
 * @param[in]     _index  the place of the command it is under.
 * @param[in]     _sub    the subcommand.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY.
 *
 * A subcommand added to the model's commands, under the command at
 * `_index`, with its name and its aliases.
 */
D_STATIC
int
d_internal_complete_subcommand(
    struct dj_arg_internal_model* _model,
    size_t                        _index,
    const struct dj_arg_command*  _sub
)
{
    const size_t              target  = _model->command_count;
    const struct dj_pack_text summary =
        d_arg_internal_complete_line_text(_sub->description);
    int                       status  = d_internal_complete_add_command(_model,
                                                                        _sub,
                                                                        _index);

    status = (status == D_ARG_OK)
             ? d_internal_complete_add_name(_model,
                                            _index,
                                            target,
                                            d_arg_command_name(_sub),
                                            summary)
             : status;

    // each alias
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _sub->aliases.count) );
         ++index)
    {
        status = d_internal_complete_add_name(_model,
                                              _index,
                                              target,
                                              _sub->aliases.items[index],
                                              summary);
    }

    return status;
}

/**
 * @brief Adds the subcommands help shows of a command and of its option groups
 *        to a model.
 *
 * @param[in,out] _model    the model.
 * @param[in]     _index    the place of the command they are under.
 * @param[in]     _command  the command or option group.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY.
 *
 * The subcommands help shows of a command, and of each option group it
 * holds that help shows - where the parse finds them too - added under the
 * command at `_index`.
 */
D_STATIC
int
d_internal_complete_subcommands(
    struct dj_arg_internal_model* _model,
    size_t                        _index,
    const struct dj_arg_command*  _command
)
{
    int status = D_ARG_OK;

    // each subcommand or option group shown
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _command->subcommands.count) );
         ++index)
    {
        const struct dj_arg_command* const sub =
            _command->subcommands.items[index];

        if (!d_internal_complete_shown(sub))
        {
            continue;
        }

        status = d_arg_command_is_option_group(sub)
                 ? d_internal_complete_subcommands(_model,
                                                   _index,
                                                   sub)
                 : d_internal_complete_subcommand(_model,
                                                  _index,
                                                  sub);
    }

    return status;
}

/*
d_arg_internal_complete_build
  The root first; then each command in turn, breadth first: its
subcommands, which join the commands to come, and its options, each
command's records together.
*/
int
d_arg_internal_complete_build(
    struct dj_arg_internal_model* _model,
    const struct dj_arg_command*  _root
)
{
    const struct dj_arg_internal_model empty = D_INTERNAL_ARG_MODEL_INIT;

    *_model = empty;

    int status = d_internal_complete_add_command(_model,
                                                 _root,
                                                 0u);

    // each command in turn
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < _model->command_count) );
         ++index)
    {
        const struct dj_arg_command* const command =
            _model->commands[index].command;

        _model->commands[index].first_name = _model->name_count;
        status = d_internal_complete_subcommands(_model,
                                                 index,
                                                 command);
        _model->commands[index].names =
            _model->name_count - _model->commands[index].first_name;
        _model->commands[index].first_entry = _model->entry_count;
        status = (status == D_ARG_OK)
                 ? d_internal_complete_options(_model,
                                               index,
                                               command)
                 : status;
        _model->commands[index].entries =
            _model->entry_count - _model->commands[index].first_entry;
    }

    // a model half made is no model
    if (status != D_ARG_OK)
    {
        d_arg_internal_complete_release(_model);
    }

    return status;
}

/*
d_arg_internal_complete_release
  The arrays and the copied choices freed; the model left empty.
*/
void
d_arg_internal_complete_release(
    struct dj_arg_internal_model* _model
)
{
    // nothing to release
    if (!_model)
    {
        return;
    }

    const struct dj_arg_internal_model empty = D_INTERNAL_ARG_MODEL_INIT;

    free(_model->commands);
    free(_model->names);
    free(_model->options);
    free(_model->entries);
    d_arg_string_list_release(&_model->choices);
    *_model = empty;

    return;
}

/*
d_arg_internal_complete_slot
  The positionals before it under the same command, counted; the fish and
PowerShell scripts both number a command's positionals so.
*/
size_t
d_arg_internal_complete_slot(
    const struct dj_arg_internal_model* _model,
    size_t                              _index
)
{
    size_t slot = 0u;

    // each option before it
    for (size_t index = 0u; index < _index; ++index)
    {
        if ( (_model->options[index].slots != 0) &&
             (_model->options[index].command ==
              _model->options[_index].command) )
        {
            ++slot;
        }
    }

    return slot;
}


//==============================================================================
// 3.  WRITING
//==============================================================================

/*
d_arg_internal_complete_ident
  Appends without checking each step: the buffer's sticky `failed` flag is read
once at the end.
*/
int
d_arg_internal_complete_ident(
    struct dj_pack_text   _program,
    struct dj_arg_buffer* _out
)
{
    // each byte
    for (size_t index = 0u; index < _program.length; ++index)
    {
        const char          c    = _program.data[index];
        const unsigned char byte = (unsigned char)c;

        if ( (d_arg_internal_is_alpha(c)) ||
             (d_arg_internal_is_digit(c)) )
        {
            (void)d_arg_buffer_append_char(_out,
                                           c);
        }
        else if (c == '_')
        {
            (void)d_arg_buffer_append_cstr(_out,
                                           "__");
        }
        else
        {
            (void)d_arg_buffer_append_char(_out,
                                           '_');
            (void)d_arg_buffer_append_char(_out,
                                           dj_internal_hex_digits[byte >> 4]);
            (void)d_arg_buffer_append_char(
                _out,
                dj_internal_hex_digits[byte & 0x0Fu]);
        }
    }

    return (_out->failed != 0)
           ? D_ARG_ERROR_OUT_OF_MEMORY
           : D_ARG_OK;
}

/*
d_arg_internal_complete_lines
  Each line with its `@@`s replaced, and a newline after it.
*/
int
d_arg_internal_complete_lines(
    const char* const*    _lines,
    size_t                _count,
    struct dj_pack_text   _ident,
    struct dj_arg_buffer* _out
)
{
    // each line
    for (size_t index = 0u; index < _count; ++index)
    {
        const char* rest = _lines[index];
        const char* mark = strstr(rest,
                                  "@@");

        // each mark in the line
        while (mark != NULL)
        {
            (void)d_arg_buffer_append(_out,
                                      rest,
                                      (size_t)(mark - rest));
            (void)d_arg_buffer_append_text(_out,
                                           _ident);
            rest = mark + 2;
            mark = strstr(rest,
                          "@@");
        }

        (void)d_arg_buffer_append_cstr(_out,
                                       rest);
        (void)d_arg_buffer_append_char(_out,
                                       '\n');
    }

    return (_out->failed != 0)
           ? D_ARG_ERROR_OUT_OF_MEMORY
           : D_ARG_OK;
}

/*
d_arg_internal_complete_line_text
  The text up to its first line break, trimmed.
*/
struct dj_pack_text
d_arg_internal_complete_line_text(
    const char* _text
)
{
    const struct dj_pack_text text = d_arg_internal_text_of(_text);
    size_t                    end  = 0u;

    // to the first line break
    while ( (end < text.length)       &&
            (text.data[end] != '\n')  &&
            (text.data[end] != '\r') )
    {
        ++end;
    }

    return d_pack_text_trim(d_arg_internal_span(text.data,
                                                end));
}

/**
 * @brief Finds the name a path runs a program by.
 *
 * @param[in] _path  the path.
 * @return a span of the path: its last component, less a ".exe" in any case.
 *
 * The name a path runs a program by: its last component, after its last
 * `/` or `\`, less a ".exe" in any case.
 */
D_STATIC
struct dj_pack_text
d_internal_complete_base(
    struct dj_pack_text _path
)
{
    size_t start = 0u;
    size_t end   = _path.length;

    // after the last separator
    for (size_t index = 0u; index < end; ++index)
    {
        if ( (_path.data[index] == '/') ||
             (_path.data[index] == '\\') )
        {
            start = index + 1u;
        }
    }

    // less ".exe"
    if ( (end - start > 4u) &&
         (d_arg_internal_equal_nocase_cstr(
              d_arg_internal_span(_path.data + end - 4u,
                                  4u),
              ".exe")) )
    {
        end -= 4u;
    }

    return d_arg_internal_span(_path.data + start,
                               end - start);
}

/**
 * @brief Appends the completion script for a shell.
 *
 * @param[in]     _command  the root command.
 * @param[in]     _shell    the dj_arg_shell.
 * @param[in]     _program  the program's name; empty for the one the command's
 *                          name gives.
 * @param[in,out] _out      the buffer that gains the script.
 * @return D_ARG_OK; D_ARG_ERROR_BAD_ARGUMENT for a shell outside the
 *         enumeration, or no name to complete; D_ARG_ERROR_OUT_OF_MEMORY, or
 *         the status a listing stopped with, when the script could not be
 *         built.
 *
 * The script for a shell, appended to a buffer: the model built, then
 * written by the shell's writer, for the program given - or named by the
 * command's name, as d_internal_complete_base reads it.
 */
D_STATIC
int
d_internal_complete_script(
    const struct dj_arg_command* _command,
    int                          _shell,
    struct dj_pack_text          _program,
    struct dj_arg_buffer*        _out
)
{
    const struct dj_pack_text name =
        (_program.length > 0u)
        ? _program
        : d_internal_complete_base(
              d_arg_internal_text_of(d_arg_command_name(_command)));

    // a shell, and a name to complete
    if ( (_shell < 0)                        ||
         (_shell >= (int)D_ARG_SHELL_COUNT)  ||
         (name.length == 0u) )
    {
        return D_ARG_ERROR_BAD_ARGUMENT;
    }

    struct dj_arg_internal_model model  = D_INTERNAL_ARG_MODEL_INIT;
    int                          status =
        d_arg_internal_complete_build(&model,
                                      _command);

    status = (status == D_ARG_OK)
             ? dj_internal_writers[_shell](&model,
                                           name,
                                           _out)
             : status;
    d_arg_internal_complete_release(&model);

    return status;
}

/*
d_arg_completion_script
  The script built in a buffer, then written to the sink at once.
*/
int
d_arg_completion_script(
    const struct dj_arg_command* _command,
    int                          _shell,
    struct dj_pack_text          _program,
    struct dj_pack_sink          _sink
)
{
    // validate the parameters
    if ( (!_command) ||
         ( (_program.length > 0u) &&
           (!_program.data) ) )
    {
        return D_ARG_ERROR_BAD_ARGUMENT;
    }

    struct dj_arg_buffer script = D_ARG_BUFFER_INIT;
    int                  status = d_internal_complete_script(_command,
                                                             _shell,
                                                             _program,
                                                             &script);

    status = (status == D_ARG_OK)
             ? d_arg_sink_write(_sink,
                                script.data,
                                script.length)
             : status;
    d_arg_buffer_release(&script);

    return status;
}


//==============================================================================
// 4.  THE COMPLETION FLAG
//==============================================================================

/**
 * @brief Judges whether a value names a shell.
 *
 * @param[in]     _validator   the validator; unused.
 * @param[in,out] _validation  the validation, rejected as CLI11's IsMember
 *                             rejects a value outside its set.
 * @return D_ARG_OK once a verdict is reached; D_ARG_ERROR_OUT_OF_MEMORY when
 *         the rejection could not be kept.
 *
 * A shell's name passes; anything else is rejected as CLI11's IsMember
 * rejects a value outside its set.
 */
D_STATIC
int
d_internal_complete_shell_check(
    const struct dj_arg_validator* _validator,
    struct dj_arg_validation*      _validation
)
{
    (void)_validator;

    // a shell's name
    if (d_arg_shell_from_name(_validation->value) >= 0)
    {
        return D_ARG_OK;
    }

    return d_arg_validation_rejectf(
               _validation,
               "%.*s not in %s",
               d_arg_internal_print_length(_validation->value),
               _validation->value.data,
               dj_internal_shell_set);
}

/**
 * @brief Lists the shells' names.
 *
 * @param[in] _validator  the validator; unused.
 * @param[in] _each       receives each name.
 * @param[in] _context    `_each`'s context.
 * @return D_ARG_OK, or the first status other than D_ARG_OK that `_each`
 *         returned.
 *
 * The shells' names, each listed.
 */
D_STATIC
int
d_internal_complete_shell_choices(
    const struct dj_arg_validator* _validator,
    dj_arg_choice_fn               _each,
    void*                          _context
)
{
    int status = D_ARG_OK;

    (void)_validator;

    // each name
    for (size_t index = 0u;
         ( (status == D_ARG_OK) &&
           (index < SHELL_NAME_COUNT) );
         ++index)
    {
        status = _each(d_arg_internal_text_of(dj_internal_shell_names[index]),
                       _context);
    }

    return status;
}

/**
 * @brief Makes the script asked for the parse's report, as the completion
 *        option's callback.
 *
 * @param[in] _option   the completion option.
 * @param[in] _results  the values given: the shells' names.
 * @param[in] _count    how many.
 * @param[in] _context  unused.
 * @return D_ARG_CALL_FOR_COMPLETION, recorded with the script as its message;
 *         D_ARG_OK when there is no parser or no value; otherwise the failure,
 *         recorded - D_ARG_ERROR_OUT_OF_MEMORY when the script could not be
 *         kept.
 *
 * The completion option's callback: the script for the shell named last,
 * for the program as the parse was given its name - `argv[0]`, as
 * d_internal_complete_base reads it - or else as the root is named,
 * becomes the parse's report, its storage handed over, which ends the parse
 * with D_ARG_CALL_FOR_COMPLETION.
 */
D_STATIC
int
d_internal_complete_requested(
    struct dj_arg_option*      _option,
    const struct dj_pack_text* _results,
    size_t                     _count,
    void*                      _context
)
{
    struct dj_arg_parser* const parser = d_arg_internal_parser_of(_option);

    (void)_context;

    // a parser to report to, and a value
    if ( (!parser) ||
         (_count == 0u) )
    {
        return D_ARG_OK;
    }

    struct dj_arg_buffer script = D_ARG_BUFFER_INIT;
    int                  status =
        d_internal_complete_script(
            &parser->command,
            d_arg_shell_from_name(_results[_count - 1u]),
            d_internal_complete_base(
                d_arg_internal_text_of(parser->program)),
            &script);

    status = (status == D_ARG_OK)
             ? d_arg_internal_fail_adopt(&parser->command,
                                         _option,
                                         D_ARG_CALL_FOR_COMPLETION,
                                         d_arg_buffer_detach(&script))
             : d_arg_internal_fail(&parser->command,
                                   _option,
                                   status,
                                   NULL);
    d_arg_buffer_release(&script);

    return status;
}

/**
 * @brief Makes an option the completion option.
 *
 * @param[in,out] _option  the option.
 * @return D_ARG_OK; otherwise the first failure, the type name's or the
 *         check's, recorded as a definition error.
 *
 * What makes an option the completion option: a shell's name for a value,
 * named SHELL in help and listed for completion; not configurable; called
 * back first, as the help flag is, with the script. The check is given to the
 * option whatever came before, as the option frees what it cannot keep; the
 * first failure is the status.
 */
D_STATIC
int
d_internal_complete_set_up(
    struct dj_arg_option* _option
)
{
    struct dj_arg_validator check =
        d_arg_validator_custom(d_internal_complete_shell_check,
                               NULL,
                               NULL);

    d_arg_validator_set_choices(&check,
                                d_internal_complete_shell_choices);

    const int named   = d_arg_option_set_type_name(_option,
                                                   "SHELL");
    const int checked = d_arg_option_check(_option,
                                           check,
                                           NULL);

    d_arg_option_set_configurable(_option,
                                  false);
    d_arg_option_set_callback_priority(_option,
                                       (int)D_ARG_PRIORITY_FIRST);
    d_arg_option_set_callback(_option,
                              d_internal_complete_requested,
                              NULL,
                              NULL);

    return (named != D_ARG_OK) ? named : checked;
}

/*
d_arg_parser_set_completion_flag
  The option made before removed, wherever it was moved; then, for names,
a new one on the root, set up as the completion option, or refused whole
when it cannot be.
*/
struct dj_arg_option*
d_arg_parser_set_completion_flag(
    struct dj_arg_parser* _parser,
    const char*           _names,
    const char*           _description
)
{
    // validate the parameters
    if (!_parser)
    {
        return NULL;
    }

    // the option made before
    if (_parser->completion != NULL)
    {
        (void)d_arg_command_remove_option(_parser->completion->parent,
                                          _parser->completion);
        _parser->completion = NULL;
    }

    // no names, no option
    if ( (!_names) ||
         (_names[0] == '\0') )
    {
        return NULL;
    }

    struct dj_arg_option* const option =
        d_arg_command_add_option(&_parser->command,
                                 _names,
                                 (_description != NULL)
                                 ? _description
                                 : dj_internal_default_description);

    // refused, recorded
    if (!option)
    {
        return NULL;
    }

    const int status = d_internal_complete_set_up(option);

    // an option that cannot be set up is not the completion option
    if (status != D_ARG_OK)
    {
        return d_arg_internal_command_refuse_option(&_parser->command,
                                                    option,
                                                    status);
    }

    _parser->completion = option;

    return option;
}


#endif  // D_INTERNAL_ARG_PARSER_COMPLETION
