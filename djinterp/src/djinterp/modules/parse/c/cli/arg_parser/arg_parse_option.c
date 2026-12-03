/*******************************************************************************
* djinterp [c][parse]                                         arg_parse_option.c
*
* The option step of the parse, declared in arg_internal.h (8.1.7, 8.1.9
* and 8.4.8).
*   CLI11's _parse_arg: an argument recognized as an option is split into
* its name, its value and what follows a short name, and taken by the
* command's option that answers to the name - or one an option group, a
* non-standard short name, CLI11's dot notation or the fallthrough parent
* finds - which takes its values from the argument and those after it;
* otherwise it is an unused argument, with what follows it as the extras
* mode keeps that. Where the parser takes a unique prefix of a long name for
* the name, an argument that is one is replaced by the name before the
* search, or refused as ambiguous. Before all of that, a long option the
* search would not find is offered to the parser's setting hook, which may
* take it and the arguments after it.
*
*
* path:      /src/djinterp/modules/parse/c/cli/arg_parser/arg_parse_option.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.11
*                                                            revised: 2026.12.03
*******************************************************************************/
#include "./arg_internal.h"  // corresponding header
// std
#include <limits.h>  // INT_MAX
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, free
#include <string.h>  // memchr, memcmp, strlen
// djinterp
#include "../../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // dj_arg_command
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_common.h"  // lists, buffers, statuses
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // dj_arg_option
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser


//==============================================================================
// 1.  SPLITTING
//==============================================================================

// dj_arg_internal_parse_split
//   struct: an option argument as CLI11's _parse_arg splits it: the whole
// argument; the name, without its dashes or slash; the value after `=` or
// `:`; what follows a short name; the class it was recognized as; and
// whether a long or Windows-style name was followed by `=` or `:`, which
// tells `--name=` from `--name`. Each part is a span of the argument, or of
// the parser's pool.
struct dj_arg_internal_parse_split
{
    struct dj_pack_text argument;
    struct dj_pack_text name;
    struct dj_pack_text value;
    struct dj_pack_text rest;
    int                classifier;
    bool               separated;
};

// SPLIT_NONE
//   constant: a split of nothing, from which an argument's is made.
static const struct dj_arg_internal_parse_split SPLIT_NONE;

/**
 * @brief Splits the option argument on top of the stack as its class splits it.
 *
 * @param[in]  _command  the command whose stack it is on.
 * @param[in]  _class    its dj_arg_classifier value: long, short or
 *                       Windows-style.
 * @param[out] _split    receives the argument, its class, and its name, value
 *                       and rest; the value and the rest empty at the
 *                       argument's end until split.
 * @return D_ARG_OK; D_ARG_ERROR_HORRIBLE, recorded as CLI11's HorribleError,
 *         for an argument that does not split, which recognizing never lets
 *         happen.
 *
 * The argument on top of the stack split as its class splits it, the value
 * and the rest starting empty at its end; CLI11's HorribleError when it does
 * not split, which recognizing never lets happen.
 */
D_STATIC
int d_arg_internal_parse_split_arg(
    const struct dj_arg_command*        _command,
    int                                 _class,
    struct dj_arg_internal_parse_split* _split
)
{
    const struct dj_pack_text argument = d_arg_internal_parse_back(_command);

    _split->argument   = argument;
    _split->value      = d_arg_internal_span(argument.data + argument.length,
                                             0u);
    _split->rest       = _split->value;
    _split->classifier = _class;

    // `-x` and what follows
    if (_class == (int)D_ARG_CLASS_SHORT)
    {
        return d_arg_internal_parse_split_short(argument,
                                                &_split->name,
                                                &_split->rest)
               ? D_ARG_OK
               : d_arg_internal_fail(_command,
                                     NULL,
                                     D_ARG_ERROR_HORRIBLE,
                                     "Short parsed but missing! You should "
                                     "not see this");
    }

    // `--name` and its value
    if (_class == (int)D_ARG_CLASS_LONG)
    {
        if (!d_arg_internal_parse_split_long(argument,
                                             &_split->name,
                                             &_split->value))
        {
            return d_arg_internal_fail(_command,
                                       NULL,
                                       D_ARG_ERROR_HORRIBLE,
                                       "Long parsed but missing (you should "
                                       "not see this):%.*s",
                                       d_arg_internal_print_length(argument),
                                       argument.data);
        }

        // `--` and the name, and anything after them is `=` and the value
        _split->separated = (_split->name.length + 2u < argument.length);

        return D_ARG_OK;
    }

    if (!d_arg_internal_parse_split_windows(argument,
                                            &_split->name,
                                            &_split->value))
    {
        return d_arg_internal_fail(_command,
                                   NULL,
                                   D_ARG_ERROR_HORRIBLE,
                                   "windows option parsed but missing! You "
                                   "should not see this");
    }

    // `/` and the name, and anything after them is `:` and the value
    _split->separated = (_split->name.length + 1u < argument.length);

    return D_ARG_OK;
}

/**
 * @brief Tells whether an option answers to a split name, as CLI11 matches one.
 *
 * @param[in] _option  the option.
 * @param[in] _class   the argument's dj_arg_classifier value.
 * @param[in] _name    the name.
 * @return `true` when a long name matches for a long argument, a short name for
 *         a short one, or either for a Windows-style one; `false` otherwise.
 *
 * CLI11's match of an option to a split name: by its long names for a long
 * argument, its short names for a short one, either for a Windows-style one.
 */
D_STATIC
bool d_arg_internal_parse_answers(
    const struct dj_arg_option* _option,
    int                         _class,
    struct dj_pack_text         _name
)
{
    // a long argument
    if (_class == (int)D_ARG_CLASS_LONG)
    {
        return d_arg_option_check_long_name(_option,
                                            _name);
    }

    // a short one
    if (_class == (int)D_ARG_CLASS_SHORT)
    {
        return d_arg_option_check_short_name(_option,
                                             _name);
    }

    return ( (d_arg_option_check_long_name(_option,
                                           _name))  ||
             (d_arg_option_check_short_name(_option,
                                            _name)) );
}

/**
 * @brief Finds the command's own option that answers to a split name.
 *
 * @param[in] _command  the command.
 * @param[in] _split    the split argument.
 * @return the first option that answers to it; NULL when none does.
 *
 * The command's own option, the first that answers to the split name.
 */
D_STATIC
struct dj_arg_option* d_arg_internal_parse_own_option(
    const struct dj_arg_command*              _command,
    const struct dj_arg_internal_parse_split* _split
)
{
    // each option in turn
    for (size_t index = 0u; index < _command->options.count; ++index)
    {
        if (d_arg_internal_parse_answers(_command->options.items[index],
                                         _split->classifier,
                                         _split->name))
        {
            return _command->options.items[index];
        }
    }

    return NULL;
}

//==============================================================================
// 2.  SEARCHING
//==============================================================================

/**
 * @brief Offers an option argument to a command's option groups, as CLI11 does.
 *
 * @param[in,out] _command  the command.
 * @param[in]     _class    the argument's dj_arg_classifier value.
 * @param[in]     _local    whether the search is local, as CLI11's dot notation
 *                          makes it.
 * @param[out]    _taken    receives whether a group took it.
 * @return D_ARG_OK, or the error a step raised, recorded.
 *
 * CLI11's offer of an option argument to the command's option groups, each
 * enabled one in turn, until one takes it; the one that does has its
 * pre-parse step.
 */
D_STATIC
int d_arg_internal_parse_group_arg(
    struct dj_arg_command* _command,
    int                    _class,
    bool                   _local,
    bool*                  _taken
)
{
    *_taken = false;

    // each enabled option group
    for (size_t index = 0u; index < _command->subcommands.count; ++index)
    {
        struct dj_arg_command* const group = _command->subcommands.items[index];

        if (d_arg_internal_parse_open_group(group))
        {
            const int status = d_arg_internal_parse_arg(group,
                                                        _class,
                                                        _local,
                                                        _taken);

            // taken, or the parse stopped
            if ( (status != D_ARG_OK) ||
                 (*_taken) )
            {
                return (status == D_ARG_OK)
                       ? d_arg_internal_parse_entered(group)
                       : status;
            }
        }
    }

    return D_ARG_OK;
}

/**
 * @brief Looks again at a short argument longer than its name, as
 *        `-name=value`, where non-standard option names are allowed.
 *
 * @param[in]     _command  the command.
 * @param[in,out] _split    the split argument, made over to match an option
 *                          found.
 * @return the first option with the name among its short names; NULL when none
 *         has it, or the look does not apply.
 *
 * CLI11's second look at a short argument longer than its name, where
 * non-standard option names are allowed: read as `-name=value`, an option
 * with `name` among its short names takes it, the split made over to match.
 */
D_STATIC
struct dj_arg_option* d_arg_internal_parse_non_standard(
    const struct dj_arg_command*        _command,
    struct dj_arg_internal_parse_split* _split
)
{
    const struct dj_pack_text argument = _split->argument;
    struct dj_pack_text       name     = _split->name;
    struct dj_pack_text       value    = _split->value;

    // only a short argument longer than its name, where allowed
    if ( (_split->classifier != (int)D_ARG_CLASS_SHORT)            ||
         (argument.length <= 2u)                                   ||
         (!d_arg_command_has_flag(_command,
                                  D_ARG_COMMAND_NON_STANDARD_NAMES)) )
    {
        return NULL;
    }

    d_arg_internal_parse_at(d_arg_internal_span(argument.data + 1,
                                                argument.length - 1u),
                            '=',
                            &name,
                            &value);

    // the first option with the name among its short names
    for (size_t index = 0u; index < _command->options.count; ++index)
    {
        if (d_arg_option_check_short_name(_command->options.items[index],
                                          name))
        {
            _split->name        = name;
            _split->value       = value;
            _split->rest.length = 0u;

            return _command->options.items[index];
        }
    }

    return NULL;
}

/**
 * @brief Finds the subcommand CLI11's dot notation names in `sub.name`.
 *
 * @param[in]  _command  the command.
 * @param[in]  _whole    the name after the dashes: `sub.name`.
 * @param[out] _name     receives what follows the dot; untouched when there is
 *                       no dot with something after it.
 * @return the subcommand `sub` names; NULL when none does, or when the command
 *         has met its maximum and `sub` is not among those it took.
 *
 * The subcommand CLI11's dot notation names: in `sub.name`, cut at the first
 * dot past the first character and before the last, `sub` among the
 * command's subcommands, used ones included - unless the command has met its
 * maximum of subcommands and `sub` is not among them. `_name` receives what
 * follows the dot.
 */
D_STATIC
struct dj_arg_command* d_arg_internal_parse_dotted_sub(
    const struct dj_arg_command* _command,
    struct dj_pack_text          _whole,
    struct dj_pack_text*         _name
)
{
    const char* const dot = (_whole.length > 1u)
                            ? (const char*)memchr(_whole.data + 1,
                                                  '.',
                                                  _whole.length - 1u)
                            : NULL;

    // a dot, with something after it
    if ( (!dot)                                              ||
         ((size_t)(dot - _whole.data) >= _whole.length - 1u) )
    {
        return NULL;
    }

    const size_t                at  = (size_t)(dot - _whole.data);
    struct dj_arg_command* const sub = d_arg_internal_find_subcommand(
                                          _command,
                                          d_arg_internal_span(_whole.data,
                                                              at),
                                          true,
                                          false);

    *_name = d_arg_internal_span(dot + 1,
                                 _whole.length - at - 1u);

    // no new subcommand past the maximum
    if ( (sub != NULL)                                         &&
         (!d_arg_internal_parse_below_max(_command))           &&
         (!d_arg_internal_command_has(&_command->parsed_subcommands,
                                      sub)) )
    {
        return NULL;
    }

    return sub;
}

/**
 * @brief Pushes the option of CLI11's dot notation, rebuilt for the subcommand,
 *        onto the stack.
 *
 * @param[in]  _command  the command whose stack gains it.
 * @param[in]  _name     the option's name.
 * @param[in]  _value    its value; empty for none.
 * @param[out] _class    receives the rebuilt option's dj_arg_classifier value.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY, recorded.
 *
 * The option of CLI11's dot notation rebuilt from the split for the
 * subcommand, so that `/` works as `--` does: `--name=value`, or, for a
 * one-character name, `-n` above its value as an argument of its own, as
 * `=` cannot follow a short name. `_class` receives the rebuilt one's class.
 */
D_STATIC
int d_arg_internal_parse_dotted_push(
    const struct dj_arg_command* _command,
    struct dj_pack_text          _name,
    struct dj_pack_text          _value,
    int*                         _class
)
{
    const struct dj_pack_text none   = d_arg_internal_span(_name.data,
                                                          0u);
    int                      status = D_ARG_OK;

    // a long name, with its value
    if (_name.length > 1u)
    {
        *_class = (int)D_ARG_CLASS_LONG;

        return d_arg_internal_parse_push_built(_command,
                                               "--",
                                               _name,
                                               _value);
    }

    *_class = (int)D_ARG_CLASS_SHORT;

    // the value below the short name
    if (_value.length > 0u)
    {
        status = d_arg_internal_parse_stored(
                     _command,
                     d_arg_internal_pending_push(_command->parser,
                                                 _value));
    }

    return (status == D_ARG_OK)
           ? d_arg_internal_parse_push_built(_command,
                                             "-",
                                             _name,
                                             none)
           : status;
}

/**
 * @brief Takes what follows CLI11's dot notation once the subcommand took the
 *        option.
 *
 * @param[in,out] _command  the command, counted once more with its pre-parse
 *                          step.
 * @param[in,out] _sub      the subcommand, listed as parsed and its
 *                          parse-complete callback run.
 * @return D_ARG_OK, or the error a step raised, recorded.
 *
 * What follows CLI11's dot notation once the subcommand took the option:
 * the subcommand listed as parsed unless silent - again, should it be
 * listed already; the command, not the subcommand, counted once more with
 * its pre-parse step, as CLI11 has it; then the subcommand's parse-complete
 * callback.
 */
D_STATIC
int d_arg_internal_parse_dotted_taken(
    struct dj_arg_command* _command,
    struct dj_arg_command* _sub
)
{
    int status = d_arg_internal_parse_list(_command,
                                           _sub);

    // the command's count and pre-parse step, as CLI11 takes them
    if (status == D_ARG_OK)
    {
        d_arg_internal_increment_parsed(_command);
        status = d_arg_internal_trigger_pre_parse(
                     _command,
                     d_arg_internal_parse_left(_command));
    }

    return ( (status == D_ARG_OK) &&
             (_sub->parse_complete_fn != NULL) )
           ? d_arg_internal_process_completion_callbacks(_sub,
                                                         true)
           : status;
}

/**
 * @brief Offers an option argument in CLI11's dot notation to the subcommand it
 *        names.
 *
 * @param[in,out] _command  the command.
 * @param[in]     _split    the split argument.
 * @param[out]    _taken    receives whether the subcommand took it.
 * @return D_ARG_OK, or the error a step raised, recorded.
 *
 * CLI11's dot notation for an option, `--sub.name[=value]`: the option,
 * rebuilt, offered to `sub` alone, as a local search; not taken, the argument
 * is put back as it was. A name no option form could take is never offered,
 * as CLI11's check before its offer refuses it.
 */
D_STATIC
int d_arg_internal_parse_dotted_arg(
    struct dj_arg_command*                    _command,
    const struct dj_arg_internal_parse_split* _split,
    bool*                                     _taken
)
{
    struct dj_pack_text          name   = _split->name;
    struct dj_arg_command* const sub    = d_arg_internal_parse_dotted_sub(
                                             _command,
                                             _split->name,
                                             &name);
    const size_t                before = d_arg_internal_parse_left(_command);
    int                         type   = (int)D_ARG_CLASS_NONE;

    *_taken = false;

    // no subcommand, or no option form for the name
    if ( (!sub)                                            ||
         (!d_arg_internal_valid_first_char(name.data[0])) )
    {
        return D_ARG_OK;
    }

    d_arg_internal_parse_pop(_command);

    int status = d_arg_internal_parse_dotted_push(_command,
                                                  name,
                                                  _split->value,
                                                  &type);

    status = (status == D_ARG_OK)
             ? d_arg_internal_parse_arg(sub,
                                        type,
                                        true,
                                        _taken)
             : status;

    // not taken: the argument back as it was
    if ( (status == D_ARG_OK) &&
         (!(*_taken)) )
    {
        _command->parser->pending.count              = before;
        _command->parser->pending.items[before - 1u] = _split->argument;
    }

    return ( (status == D_ARG_OK) &&
             (*_taken) )
           ? d_arg_internal_parse_dotted_taken(_command,
                                               sub)
           : status;
}

/**
 * @brief Tells how many positionals following an unused option CLI11 keeps with
 *        it.
 *
 * @param[in] _command  the command.
 * @return 1 under assume-single; all that are left under assume-multiple; 0
 *         otherwise.
 *
 * How many of the positionals following an unused option CLI11 keeps with
 * it: the next one under assume-single, every one under assume-multiple,
 * none otherwise.
 */
D_STATIC
size_t d_arg_internal_parse_allowance(
    const struct dj_arg_command* _command
)
{
    // the next one
    if (_command->allow_extras == (int)D_ARG_EXTRAS_ASSUME_SINGLE)
    {
        return 1u;
    }

    return (_command->allow_extras == (int)D_ARG_EXTRAS_ASSUME_MULTIPLE)
           ? d_arg_internal_parse_left(_command)
           : 0u;
}

/**
 * @brief Keeps what follows an unused option as CLI11 keeps it.
 *
 * @param[in,out] _command  the command.
 * @return D_ARG_OK, or a failure, recorded.
 *
 * What CLI11 keeps after an unused option: everything that follows, for a
 * prefix command that stops at anything unrecognized; else as many of the
 * positionals that follow as the extras mode keeps, each an unused argument.
 */
D_STATIC
int d_arg_internal_parse_followers(
    struct dj_arg_command* _command
)
{
    // a prefix command keeps the rest
    if (_command->prefix_command == (int)D_ARG_PREFIX_ON)
    {
        return d_arg_internal_parse_rest_to_missing(_command);
    }

    size_t allowance = d_arg_internal_parse_allowance(_command);
    int    status    = D_ARG_OK;

    // each positional that follows, while the mode keeps them
    while ( (status == D_ARG_OK)                                     &&
            (allowance > 0u)                                         &&
            (d_arg_internal_parse_left(_command) > 0u)               &&
            (d_arg_internal_recognize(
                 _command,
                 d_arg_internal_parse_back(_command),
                 false) == (int)D_ARG_CLASS_NONE) )
    {
        status = d_arg_internal_parse_to_missing(_command,
                                                 (int)D_ARG_CLASS_NONE,
                                                 d_arg_internal_parse_back(
                                                     _command));
        d_arg_internal_parse_pop(_command);
        allowance--;
    }

    return status;
}

/**
 * @brief Ends CLI11's search for an option no one has.
 *
 * @param[in,out] _command  the command.
 * @param[in]     _split    the split argument.
 * @param[in]     _local    whether the search is local, as CLI11's dot notation
 *                          makes it.
 * @param[out]    _go_on    receives `false` when a local search gives up, and
 *                          the fallthrough parent's result when it searches;
 *                          untouched otherwise.
 * @return D_ARG_OK, or a failure, recorded.
 *
 * The end of CLI11's search for an option: a local search gives up; a
 * command that falls through hands the argument to its fallthrough parent's
 * search; anywhere else it is unused, with what follows it as the command
 * keeps that.
 */
D_STATIC
int d_arg_internal_parse_unclaimed(
    struct dj_arg_command*                    _command,
    const struct dj_arg_internal_parse_split* _split,
    bool                                      _local,
    bool*                                     _go_on
)
{
    // a local search, which CLI11's dot notation makes, gives up
    if (_local)
    {
        *_go_on = false;

        return D_ARG_OK;
    }

    // the fallthrough parent's search
    if ( (_command->parent != NULL)                    &&
         (d_arg_command_has_flag(_command,
                                 D_ARG_COMMAND_FALLTHROUGH)) )
    {
        return d_arg_internal_parse_arg(
                   d_arg_internal_fallthrough_parent(_command),
                   _split->classifier,
                   false,
                   _go_on);
    }

    d_arg_internal_parse_pop(_command);

    const int status = d_arg_internal_parse_to_missing(_command,
                                                       _split->classifier,
                                                       _split->argument);

    return (status == D_ARG_OK)
           ? d_arg_internal_parse_followers(_command)
           : status;
}

/**
 * @brief Searches for an option a command does not have, as CLI11 does.
 *
 * @param[in,out] _command  the command.
 * @param[in,out] _split    the split argument, made over for a non-standard
 *                          short name.
 * @param[in]     _local    whether the search is local, as CLI11's dot notation
 *                          makes it.
 * @param[out]    _option   receives an option found by a non-standard short
 *                          name, for the caller to go on with.
 * @param[out]    _go_on    receives `false` when the argument is left to a
 *                          parent.
 * @return D_ARG_OK, or the error a step raised, recorded.
 *
 * CLI11's search for an option the command does not have, in its order:
 * the command's option groups; a non-standard short name, which finds an
 * option for the caller to go on with; an option group stops there, leaving
 * the argument to its parent; then CLI11's dot notation; then the parents,
 * or the unused arguments.
 */
D_STATIC
int d_arg_internal_parse_unknown(
    struct dj_arg_command*              _command,
    struct dj_arg_internal_parse_split* _split,
    bool                                _local,
    struct dj_arg_option**              _option,
    bool*                               _go_on
)
{
    bool taken  = false;
    int  status = d_arg_internal_parse_group_arg(_command,
                                                 _split->classifier,
                                                 _local,
                                                 &taken);

    // an option group's
    if ( (status != D_ARG_OK) ||
         (taken) )
    {
        return status;
    }

    *_option = d_arg_internal_parse_non_standard(_command,
                                                 _split);

    // found after all
    if (*_option != NULL)
    {
        return D_ARG_OK;
    }

    // an option group leaves it to its parent
    if ( (_command->parent != NULL)                &&
         (d_arg_command_name(_command)[0] == '\0') )
    {
        *_go_on = false;

        return D_ARG_OK;
    }

    status = d_arg_internal_parse_dotted_arg(_command,
                                             _split,
                                             &taken);

    return ( (status != D_ARG_OK) ||
             (taken) )
           ? status
           : d_arg_internal_parse_unclaimed(_command,
                                            _split,
                                            _local,
                                            _go_on);
}

// dj_arg_internal_parse_reach_fn
//   type: what d_arg_internal_parse_reach gives each option it reaches,
// with its context; `false` stops the walk.
typedef bool (*dj_arg_internal_parse_reach_fn)(
                  struct dj_arg_option* _option,
                  void*                _context);

/**
 * @brief Walks the options the search for an option argument reaches from a
 *        command, in its order.
 *
 * @param[in] _command  the command.
 * @param[in] _visit    given each option; `false` stops the walk.
 * @param[in] _context  `_visit`'s context.
 * @return `false` when `_visit` stopped it; `true` otherwise.
 *
 * The options the search reaches, as d_arg_internal_parse_arg looks: the
 * command's own; its enabled option groups', each group's search going no
 * further than its own groups; and, for a named command that falls
 * through, its fallthrough parent's, as far as that one's search reaches.
 */
D_STATIC
bool d_arg_internal_parse_reach(
    const struct dj_arg_command*   _command,
    dj_arg_internal_parse_reach_fn _visit,
    void*                          _context
)
{
    size_t index = 0u;

    // the command's own
    for (index = 0u; index < _command->options.count; ++index)
    {
        if (!_visit(_command->options.items[index],
                    _context))
        {
            return false;
        }
    }

    // its option groups'
    for (index = 0u; index < _command->subcommands.count; ++index)
    {
        if ( (d_arg_internal_parse_open_group(
                  _command->subcommands.items[index])) &&
             (!d_arg_internal_parse_reach(_command->subcommands.items[index],
                                          _visit,
                                          _context)) )
        {
            return false;
        }
    }

    const struct dj_arg_command* const parent =
        d_arg_internal_fallthrough_parent(_command);

    // a group's search ends with it; a named command's falls through
    return ( (parent == NULL)                                  ||
             (d_arg_command_name(_command)[0] == '\0')         ||
             (!d_arg_command_has_flag(_command,
                                      D_ARG_COMMAND_FALLTHROUGH)) )
           ? true
           : d_arg_internal_parse_reach(parent,
                                        _visit,
                                        _context);
}

// dj_arg_internal_parse_prefix
//   struct: a long name looked for among the options a search reaches: the
// name; whether only the options help shows are counted; the options found
// that a long name of begins with it; whether one has it whole; and the
// status of keeping those found.
struct dj_arg_internal_parse_prefix
{
    struct dj_pack_text        name;
    bool                      shown;
    struct dj_arg_option_list* found;
    bool                      whole;
    int                       status;
};

/**
 * @brief Notes whether an option has the name looked for, whole.
 *
 * @param[in]     _option   the option.
 * @param[in,out] _context  the dj_arg_internal_parse_prefix.
 * @return `false`, stopping the walk, when it has.
 */
D_STATIC
bool d_arg_internal_parse_whole(
    struct dj_arg_option* _option,
    void*                 _context
)
{
    struct dj_arg_internal_parse_prefix* const prefix =
        (struct dj_arg_internal_parse_prefix*)_context;

    prefix->whole = d_arg_option_check_long_name(_option,
                                                 prefix->name);

    return (!prefix->whole);
}

/**
 * @brief The first of an option's long names that a name begins and is
 *        shorter than.
 *
 * @param[in] _option  the option.
 * @param[in] _name    the name.
 * @return that long name; NULL when the name begins none.
 */
D_STATIC
const char* d_arg_internal_parse_begun(
    const struct dj_arg_option* _option,
    struct dj_pack_text         _name
)
{
    for (size_t index = 0u; index < _option->long_names.count; ++index)
    {
        const char* const each = _option->long_names.items[index];

        if ( (strlen(each) > _name.length) &&
             (memcmp(each,
                     _name.data,
                     _name.length) == 0) )
        {
            return each;
        }
    }

    return NULL;
}

/**
 * @brief Keeps an option a long name of which the name looked for begins,
 *        once; one help does not show, only where those are counted.
 *
 * @param[in]     _option   the option.
 * @param[in,out] _context  the dj_arg_internal_parse_prefix.
 * @return `false`, stopping the walk, when it could not be kept.
 */
D_STATIC
bool d_arg_internal_parse_begins(
    struct dj_arg_option* _option,
    void*                 _context
)
{
    struct dj_arg_internal_parse_prefix* const prefix =
        (struct dj_arg_internal_parse_prefix*)_context;
    const struct dj_arg_option_list* const     found  = prefix->found;

    // hidden from help, while only what help shows is counted; or not begun
    if ( ( (prefix->shown) &&
           (d_arg_option_group(_option)[0] == '\0') ) ||
         (!d_arg_internal_parse_begun(_option,
                                      prefix->name)) )
    {
        return true;
    }

    // once
    for (size_t index = 0u; index < found->count; ++index)
    {
        if (found->items[index] == _option)
        {
            return true;
        }
    }

    prefix->status = d_arg_internal_option_push(prefix->found,
                                                _option);

    return (prefix->status == D_ARG_OK);
}

/**
 * @brief Replaces an abbreviated argument on the stack with the long name it
 *        begins, its `=VALUE` kept - `=` alone too, an empty value - and
 *        splits the argument again.
 *
 * @param[in]     _command  the command whose search it is.
 * @param[in,out] _split    the split argument, split again.
 * @param[in]     _option   the one option it begins.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY, recorded.
 */
D_STATIC
int d_arg_internal_parse_expand(
    const struct dj_arg_command*        _command,
    struct dj_arg_internal_parse_split* _split,
    const struct dj_arg_option*         _option
)
{
    struct dj_arg_buffer text   = D_ARG_BUFFER_INIT;
    int                 status = D_ARG_OK;

    (void)d_arg_buffer_append_cstr(&text,
                                   "--");
    (void)d_arg_buffer_append_cstr(&text,
                                   d_arg_internal_parse_begun(_option,
                                                              _split->name));

    // its value, or the `=` of an empty one
    if (_split->separated)
    {
        (void)d_arg_buffer_append_char(&text,
                                       '=');
        (void)d_arg_buffer_append_text(&text,
                                       _split->value);
    }

    status = (text.failed == 0) ? D_ARG_OK : D_ARG_ERROR_OUT_OF_MEMORY;

    // the argument given, taken off; the one it stands for, put back
    if (status == D_ARG_OK)
    {
        d_arg_internal_parse_pop(_command);
        status = d_arg_internal_pending_push_copy(_command->parser,
                                                  d_arg_buffer_text(&text));
    }

    d_arg_buffer_release(&text);
    status = d_arg_internal_parse_stored(_command,
                                         status);

    return (status == D_ARG_OK)
           ? d_arg_internal_parse_split_arg(_command,
                                            _split->classifier,
                                            _split)
           : status;
}

/**
 * @brief Fails the parse for an abbreviation several options' long names
 *        begin, naming them: `'--ver' is ambiguous: --verbose or --version`.
 *
 * @param[in] _command  the command whose search it is.
 * @param[in] _split    the split argument.
 * @param[in] _found    the options its name begins, two or more.
 * @return D_ARG_ERROR_EXTRAS, or D_ARG_ERROR_OUT_OF_MEMORY; recorded.
 */
D_STATIC
int d_arg_internal_parse_ambiguous(
    const struct dj_arg_command*              _command,
    const struct dj_arg_internal_parse_split* _split,
    const struct dj_arg_option_list*          _found
)
{
    struct dj_arg_buffer text   = D_ARG_BUFFER_INIT;
    int                 status = d_arg_buffer_printf(
                                     &text,
                                     "'--%.*s' is ambiguous: ",
                                     d_arg_internal_print_length(_split->name),
                                     _split->name.data);

    // each, the last two joined by `or`
    for (size_t index = 0u;
         (status == D_ARG_OK) && (index < _found->count);
         ++index)
    {
        status = d_arg_buffer_printf(
                     &text,
                     "--%s%s",
                     d_arg_internal_parse_begun(_found->items[index],
                                                _split->name),
                     (index + 2u < _found->count)  ? ", "
                     : (index + 2u == _found->count) ? " or "
                     : "");
    }

    status = (status == D_ARG_OK)
             ? d_arg_internal_fail_text(_command,
                                        NULL,
                                        D_ARG_ERROR_EXTRAS,
                                        d_arg_buffer_text(&text))
             : d_arg_internal_parse_stored(_command,
                                           status);
    d_arg_buffer_release(&text);

    return status;
}

/**
 * @brief Takes a unique prefix of a long name for the name, where the parser
 *        does (d_arg_parser_set_abbreviations), as getopt_long takes one.
 *
 * @param[in]     _command  the command whose search it is.
 * @param[in,out] _split    the split argument; split again where it is
 *                          replaced.
 * @param[in]     _local    whether the search is local, as CLI11's dot
 *                          notation makes it; a local one takes none.
 * @return D_ARG_OK - the argument replaced by the long name it begins,
 *         where it begins one option's, else left as it is - or, recorded,
 *         D_ARG_ERROR_EXTRAS where it begins several, or
 *         D_ARG_ERROR_OUT_OF_MEMORY.
 *
 * A `--word` that no option the search reaches has whole, and that begins
 * long names of options it reaches: those help shows, and only where it
 * begins none of them, the hidden ones - so that a hidden option never
 * makes a shown one's prefix ambiguous. A word with a dot is CLI11's dot
 * notation's, and left to it.
 */
D_STATIC
int d_arg_internal_parse_abbreviated(
    const struct dj_arg_command*        _command,
    struct dj_arg_internal_parse_split* _split,
    bool                                _local
)
{
    struct dj_arg_option_list           found  = D_ARG_LIST_INIT;
    struct dj_arg_internal_parse_prefix prefix = { _split->name,
                                                  true,
                                                  &found,
                                                  false,
                                                  D_ARG_OK };

    // where none is taken, or the word is a name some option has whole
    if ( ((_command->parser->flags & D_ARG_PARSER_ABBREVIATIONS) == 0u) ||
         (_split->classifier != (int)D_ARG_CLASS_LONG)                  ||
         (_local)                                                       ||
         (_split->name.length == 0u)                                    ||
         (memchr(_split->name.data,
                 '.',
                 _split->name.length) != NULL)                          ||
         (!d_arg_internal_parse_reach(_command,
                                      d_arg_internal_parse_whole,
                                      &prefix)) )
    {
        return D_ARG_OK;
    }

    // the shown options it begins; else the hidden ones
    (void)d_arg_internal_parse_reach(_command,
                                     d_arg_internal_parse_begins,
                                     &prefix);

    if ( (prefix.status == D_ARG_OK) &&
         (found.count == 0u) )
    {
        prefix.shown = false;
        (void)d_arg_internal_parse_reach(_command,
                                         d_arg_internal_parse_begins,
                                         &prefix);
    }

    const int status = (prefix.status != D_ARG_OK)
                       ? d_arg_internal_parse_stored(_command,
                                                     prefix.status)
                       : (found.count == 1u)
                       ? d_arg_internal_parse_expand(_command,
                                                     _split,
                                                     found.items[0])
                       : (found.count > 1u)
                       ? d_arg_internal_parse_ambiguous(_command,
                                                        _split,
                                                        &found)
                       : D_ARG_OK;

    d_arg_internal_option_list_release(&found);

    return status;
}

//==============================================================================
// 3.  TAKING VALUES
//==============================================================================

// dj_arg_internal_parse_take
//   struct: CLI11's working state in _parse_arg once an option is found:
// the command whose search found it, the option, the split argument, the
// fewest and most values the option takes from here, and how many it has
// taken.
struct dj_arg_internal_parse_take
{
    struct dj_arg_command*              command;
    struct dj_arg_option*               option;
    struct dj_arg_internal_parse_split* split;
    int                                min;
    int                                max;
    int                                collected;
};

/*
d_arg_internal_parse_min
  CLI11's min_num: the fewest values an option takes from the arguments -
its type's size, or fewer when it expects fewer items.
*/
int d_arg_internal_parse_min(
    const struct dj_arg_option* _option
)
{
    const int items = d_arg_option_items_expected_min(_option);

    return (_option->type_size_min < items)
           ? _option->type_size_min
           : items;
}

/*
d_arg_internal_parse_max
  CLI11's max_num: the most values an option takes; for one that could take
very many without taking extra arguments, its type's largest size for each
value it expects at least - the unlimited count should that overflow.
*/
int d_arg_internal_parse_max(
    const struct dj_arg_option* _option
)
{
    const int maximum = d_arg_option_items_expected_max(_option);
    int       product = _option->type_size_max;

    // a count within reason, or extra arguments taken
    if ( (maximum < (int)D_ARG_EXPECTED_UNLIMITED / 16)        ||
         (d_arg_option_has_flag(_option,
                                D_ARG_OPTION_ALLOW_EXTRA_ARGS)) )
    {
        return maximum;
    }

    return d_arg_internal_checked_multiply(&product,
                                           _option->expected_min)
           ? product
           : (int)D_ARG_EXPECTED_UNLIMITED;
}

/**
 * @brief Lists an option in its command's parse order once more.
 *
 * @param[in] _take  the taking: the command and the option.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY, recorded.
 *
 * The option in the command's parse order once more, as CLI11 lists it for
 * each value it takes.
 */
D_STATIC
int d_arg_internal_parse_order(
    const struct dj_arg_internal_parse_take* _take
)
{
    return d_arg_internal_parse_stored(
               _take->command,
               d_arg_internal_option_push(&_take->command->parse_order,
                                          _take->option));
}

/**
 * @brief Adds a value an option takes from the arguments, as CLI11's
 *        add_result(value, count).
 *
 * @param[in,out] _take   the taking, whose count of values gains those the
 *                        value made.
 * @param[in]     _value  the value.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY, recorded.
 *
 * A value the option takes from the arguments, as CLI11's add_result(value,
 * count) adds it - split, perhaps - the values it made counted, and the
 * option in the parse order.
 */
D_STATIC
int d_arg_internal_parse_collect(
    struct dj_arg_internal_parse_take* _take,
    struct dj_pack_text                _value
)
{
    int       added  = 0;
    const int status = d_arg_internal_parse_add(_take->option,
                                                _value,
                                                &added);

    _take->collected += added;

    return (status == D_ARG_OK)
           ? d_arg_internal_parse_order(_take)
           : status;
}

/**
 * @brief Adds the value a flag name given with an input stands for, as CLI11's
 *        get_flag_value.
 *
 * @param[in,out] _take   the taking: the command, the option, and the split
 *                        name.
 * @param[in]     _input  the input.
 * @return D_ARG_OK, or the failure, recorded.
 *
 * CLI11's get_flag_value for the name given with an input, added as the
 * option's value as its add_result(value) adds it - the value's storage
 * becoming the option's own - and the option in the parse order.
 */
D_STATIC
int d_arg_internal_parse_flag(
    struct dj_arg_internal_parse_take* _take,
    struct dj_pack_text                _input
)
{
    struct dj_arg_option* const option = _take->option;
    struct dj_arg_buffer        value  = D_ARG_BUFFER_INIT;
    int                        status = d_arg_option_flag_value(
                                            option,
                                            _take->split->name,
                                            _input,
                                            &value);

    // the value, or the buffer's refusal, which flag_value leaves unrecorded
    if (status == D_ARG_OK)
    {
        status        = d_arg_internal_option_add_built(option,
                                                        &option->results,
                                                        &value,
                                                        NULL);
        option->state = (int)D_ARG_OPTION_STATE_PARSING;
    }
    else if (status == D_ARG_ERROR_OUT_OF_MEMORY)
    {
        status = d_arg_internal_fail(_take->command,
                                     option,
                                     status,
                                     NULL);
    }

    d_arg_buffer_release(&value);

    return (status == D_ARG_OK)
           ? d_arg_internal_parse_order(_take)
           : status;
}

/**
 * @brief Takes the first value of an option argument, as CLI11 does.
 *
 * @param[in,out] _take  the taking, whose split's rest is used up when it is
 *                       the value.
 * @return D_ARG_OK, or the failure, recorded.
 *
 * CLI11's first value of an option argument: a flag's value for an option
 * that takes none; else the value after `=` - an empty one too, where the
 * parser takes `--name=` as one (d_arg_parser_set_empty_values); else what
 * follows a short name, which is then used up.
 */
D_STATIC
int d_arg_internal_parse_first(
    struct dj_arg_internal_parse_take* _take
)
{
    struct dj_arg_internal_parse_split* const split = _take->split;

    // a flag
    if (_take->max == 0)
    {
        return d_arg_internal_parse_flag(_take,
                                         split->value);
    }

    // `--name=value`; `--name=`, an empty value, where the parser says so
    if ( (split->value.length > 0u) ||
         ( (split->separated) &&
           ( (_take->command->parser->flags &
              D_ARG_PARSER_EMPTY_VALUES) != 0u ) ) )
    {
        return d_arg_internal_parse_collect(_take,
                                            split->value);
    }

    const struct dj_pack_text rest = split->rest;

    split->rest.length = 0u;

    // `-xrest`, or nothing yet
    return (rest.length > 0u)
           ? d_arg_internal_parse_collect(_take,
                                          rest)
           : D_ARG_OK;
}

/**
 * @brief Records CLI11's TypedAtLeast or PartialType mismatch for an option's
 *        values.
 *
 * @param[in] _take     the taking: the command and the option.
 * @param[in] _count    the count the message names.
 * @param[in] _partial  whether it is PartialType, not TypedAtLeast.
 * @return D_ARG_ERROR_ARGUMENT_MISMATCH, or D_ARG_ERROR_OUT_OF_MEMORY when the
 *         name or the type could not be written; either recorded.
 *
 * CLI11's ArgumentMismatch for an option's values: TypedAtLeast, "<name>:
 * <count> required <type> missing", or PartialType, "<name>: <type> only
 * partially specified: <count> required for each element".
 */
D_STATIC
int d_arg_internal_parse_mismatch(
    const struct dj_arg_internal_parse_take* _take,
    int                                      _count,
    bool                                     _partial
)
{
    struct dj_arg_buffer name   = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer type   = D_ARG_BUFFER_INIT;
    int                 status = d_arg_option_name(_take->option,
                                                   0u,
                                                   &name);

    status = (status == D_ARG_OK)
             ? d_arg_option_type_name(_take->option,
                                      &type)
             : status;

    // the message, once both are written
    if (status != D_ARG_OK)
    {
        status = d_arg_internal_fail(_take->command,
                                     _take->option,
                                     status,
                                     NULL);
    }
    else if (_partial)
    {
        status = d_arg_internal_fail(_take->command,
                                     _take->option,
                                     D_ARG_ERROR_ARGUMENT_MISMATCH,
                                     "%s: %s only partially specified: %d "
                                     "required for each element",
                                     d_arg_buffer_text(&name).data,
                                     d_arg_buffer_text(&type).data,
                                     _count);
    }
    else
    {
        status = d_arg_internal_fail(_take->command,
                                     _take->option,
                                     D_ARG_ERROR_ARGUMENT_MISMATCH,
                                     "%s: %d required %s missing",
                                     d_arg_buffer_text(&name).data,
                                     _count,
                                     d_arg_buffer_text(&type).data);
    }

    d_arg_buffer_release(&name);
    d_arg_buffer_release(&type);

    return status;
}

/**
 * @brief Gathers the fewest values an option takes, whatever the arguments look
 *        like.
 *
 * @param[in,out] _take  the taking.
 * @return D_ARG_OK; D_ARG_ERROR_ARGUMENT_MISMATCH, recorded, when too few are
 *         left; or another failure, recorded.
 *
 * CLI11's gathering of the fewest values an option takes, whatever the
 * arguments look like; too few left is its TypedAtLeast mismatch.
 */
D_STATIC
int d_arg_internal_parse_minimum(
    struct dj_arg_internal_parse_take* _take
)
{
    int status = D_ARG_OK;

    // the next argument, while more are needed and any are left
    while ( (status == D_ARG_OK)                             &&
            (_take->min > _take->collected)                  &&
            (d_arg_internal_parse_left(_take->command) > 0u) )
    {
        const struct dj_pack_text value = d_arg_internal_parse_back(
                                             _take->command);

        d_arg_internal_parse_pop(_take->command);
        status = d_arg_internal_parse_collect(_take,
                                              value);
    }

    return ( (status == D_ARG_OK) &&
             (_take->min > _take->collected) )
           ? d_arg_internal_parse_mismatch(_take,
                                           _take->min,
                                           false)
           : status;
}

/**
 * @brief Tells whether CLI11's optional gathering takes the next argument.
 *
 * @param[in]  _take     the taking.
 * @param[in]  _waiting  how many arguments the required positionals still need.
 * @param[out] _wants    receives whether it takes the argument.
 * @return D_ARG_OK, or the error a validator stopped with, recorded.
 *
 * Whether CLI11's optional gathering takes the next argument: room left or
 * extra arguments taken, an argument that is a positional, more arguments
 * left than the required positionals still need, and - where the command
 * validates optional arguments - validators that accept it.
 */
D_STATIC
int d_arg_internal_parse_wants(
    const struct dj_arg_internal_parse_take* _take,
    size_t                                   _waiting,
    bool*                                    _wants
)
{
    const struct dj_arg_command* const command = _take->command;
    const size_t                      left    = d_arg_internal_parse_left(
                                                    command);

    *_wants = false;

    // room, an argument, a positional, and enough for the required ones
    if ( ( (_take->collected >= _take->max) &&
           (!d_arg_option_has_flag(_take->option,
                                   D_ARG_OPTION_ALLOW_EXTRA_ARGS)) )   ||
         (left == 0u)                                                  ||
         (d_arg_internal_recognize(command,
                                   d_arg_internal_parse_back(command),
                                   false) != (int)D_ARG_CLASS_NONE)    ||
         (_waiting >= left) )
    {
        return D_ARG_OK;
    }

    // the validators, where optional arguments are validated
    if (d_arg_command_has_flag(command,
                               D_ARG_COMMAND_VALIDATE_OPTIONAL_ARGUMENTS))
    {
        return d_arg_internal_parse_judge(command,
                                          _take->option,
                                          d_arg_internal_parse_back(command),
                                          _wants);
    }

    *_wants = true;

    return D_ARG_OK;
}

/**
 * @brief Gathers the values an option takes past its fewest, as CLI11 does.
 *
 * @param[in,out] _take  the taking.
 * @return D_ARG_OK, or a failure, recorded.
 *
 * CLI11's gathering of the values an option takes past its fewest, while it
 * wants them; then a `--` that ends them is eaten, and an option that takes a
 * value only when given one, given none, takes its flag value.
 */
D_STATIC
int d_arg_internal_parse_optional(
    struct dj_arg_internal_parse_take* _take
)
{
    // nothing more to take
    if ( (_take->max <= _take->collected)                         &&
         (!d_arg_option_has_flag(_take->option,
                                 D_ARG_OPTION_ALLOW_EXTRA_ARGS)) )
    {
        return D_ARG_OK;
    }

    const size_t waiting = d_arg_internal_parse_remaining(_take->command,
                                                          true);
    bool         wants   = true;
    int          status  = D_ARG_OK;

    // each argument it wants
    while ( (status == D_ARG_OK) &&
            (wants) )
    {
        status = d_arg_internal_parse_wants(_take,
                                            waiting,
                                            &wants);

        if ( (status == D_ARG_OK) &&
             (wants) )
        {
            status = d_arg_internal_parse_collect(
                         _take,
                         d_arg_internal_parse_back(_take->command));
            d_arg_internal_parse_pop(_take->command);
        }
    }

    // `--` ends the values, and is eaten
    if ( (status == D_ARG_OK)                                     &&
         (d_arg_internal_parse_left(_take->command) > 0u)         &&
         (d_arg_internal_equal_cstr(
              d_arg_internal_parse_back(_take->command),
              "--")) )
    {
        d_arg_internal_parse_pop(_take->command);
    }

    return ( (status == D_ARG_OK) &&
             (_take->min == 0)    &&
             (_take->max > 0)     &&
             (_take->collected == 0) )
           ? d_arg_internal_parse_flag(_take,
                                       d_arg_internal_span("",
                                                           0u))
           : status;
}

/**
 * @brief Checks that each item of an option's values was given whole, as CLI11
 *        does.
 *
 * @param[in] _take  the taking.
 * @return D_ARG_OK; D_ARG_ERROR_ARGUMENT_MISMATCH, recorded as CLI11's
 *         PartialType; or D_ARG_ERROR_OUT_OF_MEMORY, recorded.
 *
 * CLI11's check that each item was given whole: a count of values that is
 * no multiple of the type's largest size is marked with an empty value where
 * the size may vary, and refused - its PartialType mismatch - where it may
 * not.
 */
D_STATIC
int d_arg_internal_parse_partial(
    struct dj_arg_internal_parse_take* _take
)
{
    const struct dj_arg_option* const option = _take->option;

    // nothing required, or every item whole
    if ( (_take->min <= 0)                                     ||
         (option->type_size_max <= 0)                          ||
         ((_take->collected % option->type_size_max) == 0) )
    {
        return D_ARG_OK;
    }

    return (option->type_size_max != option->type_size_min)
           ? d_arg_internal_parse_add(_take->option,
                                      d_arg_internal_span("",
                                                          0u),
                                      NULL)
           : d_arg_internal_parse_mismatch(_take,
                                           option->type_size_min,
                                           true);
}

/**
 * @brief Gathers an option's values, as CLI11 does.
 *
 * @param[in,out] _take  the taking.
 * @return D_ARG_OK, or a failure, recorded.
 *
 * CLI11's gathering of an option's values: the first from the argument
 * itself, the fewest it needs whatever follows, as many more as it takes,
 * then an item given in part marked or refused.
 */
D_STATIC
int d_arg_internal_parse_gather(
    struct dj_arg_internal_parse_take* _take
)
{
    int status = d_arg_internal_parse_first(_take);

    status = (status == D_ARG_OK)
             ? d_arg_internal_parse_minimum(_take)
             : status;
    status = (status == D_ARG_OK)
             ? d_arg_internal_parse_optional(_take)
             : status;

    return (status == D_ARG_OK)
           ? d_arg_internal_parse_partial(_take)
           : status;
}

/**
 * @brief Takes the rest of CLI11's _parse_arg once an option takes the
 *        argument.
 *
 * @param[in,out] _command  the command.
 * @param[in,out] _option   the option.
 * @param[in]     _split    the split argument.
 * @return D_ARG_OK, or a failure, recorded.
 *
 * The rest of CLI11's _parse_arg once an option takes the argument: a
 * separator before its values where asked, a trigger whose callback ran
 * started afresh, the values gathered, the trigger's callback, and what
 * followed a short name back on the stack as an argument of its own.
 */
D_STATIC
int d_arg_internal_parse_values(
    struct dj_arg_command*              _command,
    struct dj_arg_option*               _option,
    struct dj_arg_internal_parse_split* _split
)
{
    const bool trigger = d_arg_option_has_flag(_option,
                                               D_ARG_OPTION_TRIGGER_ON_PARSE);
    int        status  = d_arg_internal_parse_separate(_option);

    // a trigger met again after its callback ran
    if ( (trigger) &&
         (_option->state == (int)D_ARG_OPTION_STATE_CALLBACK_RUN) )
    {
        d_arg_internal_parse_restart(_option,
                                     NULL);
    }

    struct dj_arg_internal_parse_take take = { _command,
                                              _option,
                                              _split,
                                              d_arg_internal_parse_min(_option),
                                              d_arg_internal_parse_max(_option),
                                              0 };

    status = (status == D_ARG_OK)
             ? d_arg_internal_parse_gather(&take)
             : status;
    status = ( (status == D_ARG_OK) &&
               (trigger) )
             ? d_arg_option_run_callback(_option)
             : status;

    return ( (status == D_ARG_OK) &&
             (_split->rest.length > 0u) )
           ? d_arg_internal_parse_push_built(_command,
                                             "-",
                                             _split->rest,
                                             d_arg_internal_span(
                                                 _split->rest.data,
                                                 0u))
           : status;
}

//==============================================================================
// 4.  THE OPTION STEP
//==============================================================================

/*
d_arg_internal_parse_arg
  CLI11's _parse_arg: the argument split as recognized; an option of the
command's that answers to the name - or one the further search finds -
takes it, with its values; otherwise the search has dealt with it.
*/
int d_arg_internal_parse_arg(
    struct dj_arg_command* _command,
    int                    _class,
    bool                   _local,
    bool*                  _go_on
)
{
    struct dj_arg_internal_parse_split split  = SPLIT_NONE;
    int                               status = d_arg_internal_parse_split_arg(
                                                   _command,
                                                   _class,
                                                   &split);

    *_go_on = true;

    // an argument that does not split, which recognizing never lets happen;
    // then a prefix of a long name, where the parser takes one for the name
    status = (status == D_ARG_OK)
             ? d_arg_internal_parse_abbreviated(_command,
                                                &split,
                                                _local)
             : status;

    if (status != D_ARG_OK)
    {
        return status;
    }

    struct dj_arg_option* option = d_arg_internal_parse_own_option(_command,
                                                                  &split);

    // not the command's own: the further search
    if (!option)
    {
        status = d_arg_internal_parse_unknown(_command,
                                              &split,
                                              _local,
                                              &option,
                                              _go_on);
    }

    // found: the option takes it, with its values
    if ( (status != D_ARG_OK) ||
         (!option) )
    {
        return status;
    }

    d_arg_internal_parse_pop(_command);

    return d_arg_internal_parse_values(_command,
                                       option,
                                       &split);
}

//==============================================================================
// 5.  THE SETTING HOOK
//==============================================================================

/**
 * @brief Whether a command's search, kept to the command as CLI11's dot
 *        notation keeps it, finds an option for a rebuilt argument.
 *
 * @param[in] _command  the command the dot notation named.
 * @param[in] _name     what followed the dot.
 * @return `true` when one of the command's options or its option groups'
 *         answers to the name - a long name for one of two characters or
 *         more, a short name for one - or a further dot names an option of
 *         a subcommand of its; `false` otherwise.
 *
 * What d_arg_internal_parse_dotted_arg's local search would take: the name
 * rebuilt as `--name` or `-n`, offered to the command's own options, its
 * enabled option groups' in turn, and, a named command's, to the dot
 * notation once more; never abbreviated, and never handed to a parent.
 */
D_STATIC
bool d_arg_internal_parse_setting_local(
    const struct dj_arg_command* _command,
    struct dj_pack_text          _name
)
{
    const int class_of = (_name.length > 1u)
                         ? (int)D_ARG_CLASS_LONG
                         : (int)D_ARG_CLASS_SHORT;
    size_t    index    = 0u;

    // the command's own
    for (index = 0u; index < _command->options.count; ++index)
    {
        if (d_arg_internal_parse_answers(_command->options.items[index],
                                         class_of,
                                         _name))
        {
            return true;
        }
    }

    // its option groups', each kept to itself
    for (index = 0u; index < _command->subcommands.count; ++index)
    {
        if ( (d_arg_internal_parse_open_group(
                  _command->subcommands.items[index])) &&
             (d_arg_internal_parse_setting_local(
                  _command->subcommands.items[index],
                  _name)) )
        {
            return true;
        }
    }

    // a group leaves the rest to its parent; a named command's dot notation
    if ( (class_of != (int)D_ARG_CLASS_LONG) ||
         (d_arg_command_name(_command)[0] == '\0') )
    {
        return false;
    }

    struct dj_pack_text                rest = _name;
    const struct dj_arg_command* const sub  = d_arg_internal_parse_dotted_sub(
                                                 _command,
                                                 _name,
                                                 &rest);

    return ( (sub != NULL)                                   &&
             (rest.length > 0u)                              &&
             (d_arg_internal_valid_first_char(rest.data[0])) &&
             (d_arg_internal_parse_setting_local(sub,
                                                 rest)) );
}

/**
 * @brief Whether the long option on top of the stack is one the setting hook
 *        is offered.
 *
 * @param[in] _command  the command parsing it.
 * @return `true` when no option the search reaches answers to its name, CLI11's
 *         dot notation gives it to no subcommand's option, and the command the
 *         search would end in is no prefix command that keeps it; `false`
 *         otherwise.
 *
 * The option step's search, without its abbreviations and without taking
 * anything: the command's own options, its option groups' and, as it falls
 * through, its parents', by name (d_arg_internal_parse_reach); at the command
 * and each parent it falls through to, the dot notation; and the command the
 * search would end in, where a prefix command that stops at anything
 * unrecognized keeps the argument and those after it.
 */
D_STATIC
bool d_arg_internal_parse_setting_unknown(
    const struct dj_arg_command* _command
)
{
    struct dj_pack_text                 name   = { NULL, 0u };
    struct dj_pack_text                 value  = { NULL, 0u };
    struct dj_arg_internal_parse_prefix prefix = { { NULL, 0u },
                                                  true,
                                                  NULL,
                                                  false,
                                                  D_ARG_OK };

    // `--name`, as recognizing found it
    if (!d_arg_internal_parse_split_long(d_arg_internal_parse_back(_command),
                                         &name,
                                         &value))
    {
        return false;
    }

    prefix.name = name;

    // an option's name, wherever the search reaches
    if (!d_arg_internal_parse_reach(_command,
                                    d_arg_internal_parse_whole,
                                    &prefix))
    {
        return false;
    }

    const struct dj_arg_command* at = _command;

    // the command, then each parent it falls through to
    for (;;)
    {
        struct dj_pack_text                rest = name;
        const struct dj_arg_command* const sub  =
            d_arg_internal_parse_dotted_sub(at,
                                            name,
                                            &rest);

        // a subcommand's option, by the dot notation
        if ( (sub != NULL)                                   &&
             (rest.length > 0u)                              &&
             (d_arg_internal_valid_first_char(rest.data[0])) &&
             (d_arg_internal_parse_setting_local(sub,
                                                 rest)) )
        {
            return false;
        }

        // where the search ends
        if ( (at->parent == NULL)                         ||
             (!d_arg_command_has_flag(at,
                                      D_ARG_COMMAND_FALLTHROUGH)) )
        {
            break;
        }

        at = d_arg_internal_fallthrough_parent(at);
    }

    return (at->prefix_command != (int)D_ARG_PREFIX_ON);
}

/**
 * @brief One of the parser's strings as getopt's caller types it.
 *
 * @param[in] _text  the string.
 * @return the same string, typed `char*`.
 *
 * A setting hook is given the arguments as getopt is, `char* const*`, and its
 * type says it never changes them (dj_arg_setting_fn); so const comes off
 * here, once, through a union rather than a cast at each use.
 */
D_STATIC
char* d_arg_internal_parse_setting_arg(
    const char* _text
)
{
    union
    {
        const char* given;
        char*       typed;
    } text;

    text.given = _text;

    return text.typed;
}

/**
 * @brief Calls the setting hook with the parser's arguments.
 *
 * @param[in,out] _command  the command parsing the offered option.
 * @param[out]    _count    receives what the hook returned.
 * @param[out]    _taken    receives how many arguments it took: the further
 *                          of its count and where it left `*_at`; 0 when it
 *                          took none.
 * @return D_ARG_OK; or, recorded, D_ARG_ERROR_OUT_OF_MEMORY, or
 *         D_ARG_ERROR_HORRIBLE for more arguments than an int counts.
 *
 * The arguments as the hook sees them: those the parse began with, up to the
 * offered one - the program's name first - then the stack from its top
 * down, the offered one first, then NULL. The stack is a tail of the
 * arguments the parse began with whenever a long option is on top, so the
 * offered one sits where it was given; were it not, it would sit after
 * those before it all the same.
 */
D_STATIC
int d_arg_internal_parse_setting_call(
    struct dj_arg_command* _command,
    int*                   _count,
    size_t*                _taken
)
{
    struct dj_arg_parser* const          parser = _command->parser;
    const struct dj_arg_text_list* const begun  = &parser->setting_args;
    const struct dj_arg_text_list* const left   = &parser->pending;
    const size_t                         at     = (begun->count > left->count)
                                                  ? begun->count - left->count
                                                  : 1u;
    const size_t                         count  = at + left->count;

    *_count = 0;
    *_taken = 0u;

    // as many as an int counts, each with its place
    if (count >= (size_t)INT_MAX)
    {
        return d_arg_internal_fail(_command,
                                   NULL,
                                   D_ARG_ERROR_HORRIBLE,
                                   "Too many arguments for the setting hook: "
                                   "%lu",
                                   (unsigned long)count);
    }

    char** const view = (char**)malloc((count + 1u) * sizeof(char*));

    if (!view)
    {
        return d_arg_internal_fail(_command,
                                   NULL,
                                   D_ARG_ERROR_OUT_OF_MEMORY,
                                   NULL);
    }

    // the strings are the parser's, given as getopt's caller sees them
    view[0] = d_arg_internal_parse_setting_arg(
                  (begun->count > 0u)
                  ? begun->items[0].data
                  : (parser->program != NULL)
                  ? parser->program
                  : "");

    for (size_t index = 1u; index < at; ++index)
    {
        view[index] = d_arg_internal_parse_setting_arg(
                          begun->items[index].data);
    }

    for (size_t index = 0u; index < left->count; ++index)
    {
        view[at + index] = d_arg_internal_parse_setting_arg(
                               left->items[left->count - 1u - index].data);
    }

    view[count] = NULL;

    int     where  = (int)at;
    int32_t reason = 0;

    *_count = parser->setting_hook(parser->setting_context,
                                   (int)count,
                                   view,
                                   &where,
                                   &reason);
    free(view);

    // a refusal's reason, kept for the program
    if (*_count < 0)
    {
        parser->setting_status = reason;

        return D_ARG_OK;
    }

    // what it took, counted or pointed at
    if (*_count > 0)
    {
        *_taken = (size_t)(*_count);

        if ( (where > (int)at) &&
             ((size_t)(where - (int)at) + 1u > *_taken) )
        {
            *_taken = (size_t)(where - (int)at) + 1u;
        }
    }

    return D_ARG_OK;
}

/*
d_arg_internal_parse_setting
  The setting hook's offer, where a hook is set and the long option on top
of the stack is one it is offered: the arguments it took off the stack; a
refusal the parse's failure, naming the argument as typed; more taken than
there are, CLI11's HorribleError.
*/
int d_arg_internal_parse_setting(
    struct dj_arg_command* _command,
    bool*                  _taken
)
{
    struct dj_arg_parser* const parser = _command->parser;
    int                        count  = 0;
    size_t                     taken  = 0u;

    *_taken = false;

    // no hook, or not the hook's to see
    if ( (parser->setting_hook == NULL) ||
         (!d_arg_internal_parse_setting_unknown(_command)) )
    {
        return D_ARG_OK;
    }

    const struct dj_pack_text offered = d_arg_internal_parse_back(_command);
    const int                 status  = d_arg_internal_parse_setting_call(
                                            _command,
                                            &count,
                                            &taken);

    if (status != D_ARG_OK)
    {
        return status;
    }

    // refused: the argument as typed
    if (count < 0)
    {
        return d_arg_internal_fail(_command,
                                   NULL,
                                   D_ARG_ERROR_SETTING,
                                   "%.*s",
                                   d_arg_internal_print_length(offered),
                                   offered.data);
    }

    // more than there is
    if (taken > d_arg_internal_parse_left(_command))
    {
        return d_arg_internal_fail(_command,
                                   NULL,
                                   D_ARG_ERROR_HORRIBLE,
                                   "The setting hook took more arguments than "
                                   "were left: %lu of %lu",
                                   (unsigned long)taken,
                                   (unsigned long)d_arg_internal_parse_left(
                                       _command));
    }

    // taken off, the parse going on after them
    for (size_t index = 0u; index < taken; ++index)
    {
        d_arg_internal_parse_pop(_command);
    }

    *_taken = (taken > 0u);

    return D_ARG_OK;
}
