/*******************************************************************************
* djinterp [parse.man]                                               man_spans.c
*
* A code span's kind, read and checked against the description, as
* HELP_JSON.md's table of forms and its marks give it.
*   FORMS. A span begun with - is an option; NAME=VALUE with a setting's name
* is that setting with a value; a path is a file; upper case is a variable
* where it names one or begins with one of the prefixes, otherwise a
* placeholder; dotted lower case is a setting where its first part names a
* djin; an undotted name is a root setting's, a djin's or a command's, and
* plain where two claim it; the program's name, alone or before a command
* path, is a command. Anything else is plain code.
*   MARKS. Pandoc's attribute after a span, `x`{.kind}, gives its kind, and
* settles what a form leaves open.
*   CHECKS. Each kind but file, arg and lit is checked against the
* description: an option against the page's command and the commands below
* it, a setting and its value against the settings, a variable against the
* variables and the settings' own, a command against the command tree, a
* djin against the djins, a value against every choice the description
* gives. A name that is no such thing is an error; plain code near a known
* name is a warning.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/man/man_spans.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <string.h>  // memcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/json/json.h"  // d_parse_json_integer
#include "./man_internal.h"  // dj_internal_man_build, the lookups

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 1.  TEXT
//==============================================================================

// D_INTERNAL_MAN_NEAR_MAX
//   constant: the most edits a name may be from a known one to be near it.
#define D_INTERNAL_MAN_NEAR_MAX   2u
// D_INTERNAL_MAN_NEAR_BYTES
//   constant: the longest name compared for nearness; longer ones are not.
#define D_INTERNAL_MAN_NEAR_BYTES 63u

/**
 * @brief Whether two byte runs are the same.
 *
 * @param[in] _a       the first.
 * @param[in] _a_size  its bytes.
 * @param[in] _b       the second; may be NULL.
 * @param[in] _b_size  its bytes.
 * @return true where both are there and equal.
 */
static
bool
d_internal_man_same(
    const char* _a,
    uint32_t    _a_size,
    const char* _b,
    uint32_t    _b_size
)
{
    return ( (_b != NULL)          &&
             (_a_size == _b_size)  &&
             (memcmp(_a,
                     _b,
                     (size_t)_a_size) == 0) );
}

/**
 * @brief How many single-character edits turn one name into another, up to
 *        one more than D_INTERNAL_MAN_NEAR_MAX.
 *
 * @param[in] _a       the first.
 * @param[in] _a_size  its bytes.
 * @param[in] _b       the second.
 * @param[in] _b_size  its bytes.
 * @return the distance, or D_INTERNAL_MAN_NEAR_MAX + 1 where it is more, or a
 *         name is too long to compare.
 */
static
uint32_t
d_internal_man_distance(
    const char* _a,
    uint32_t    _a_size,
    const char* _b,
    uint32_t    _b_size
)
{
    uint32_t row[D_INTERNAL_MAN_NEAR_BYTES + 1u];  // filled before it is read
    uint32_t i = 0u;
    uint32_t j = 0u;

    // too long, or too far apart in length, to be near
    if ( (_a_size > D_INTERNAL_MAN_NEAR_BYTES)              ||
         (_b_size > D_INTERNAL_MAN_NEAR_BYTES)              ||
         ( (_a_size > _b_size) &&
           (_a_size - _b_size > D_INTERNAL_MAN_NEAR_MAX) )  ||
         ( (_b_size > _a_size) &&
           (_b_size - _a_size > D_INTERNAL_MAN_NEAR_MAX) ) )
    {
        return D_INTERNAL_MAN_NEAR_MAX + 1u;
    }

    // the first row: each prefix of b is as many inserts
    for (j = 0u; j <= _b_size; ++j)
    {
        row[j] = j;
    }

    // each row from the one before, Levenshtein's recurrence
    for (i = 1u; i <= _a_size; ++i)
    {
        uint32_t diagonal = row[0];

        row[0] = i;

        for (j = 1u; j <= _b_size; ++j)
        {
            const uint32_t above = row[j];
            uint32_t       best  = diagonal +
                                   ((_a[i - 1u] == _b[j - 1u]) ? 0u : 1u);

            // a delete or an insert, where cheaper
            if (above + 1u < best)
            {
                best = above + 1u;
            }

            if (row[j - 1u] + 1u < best)
            {
                best = row[j - 1u] + 1u;
            }

            diagonal = above;
            row[j]   = best;
        }
    }

    return (row[_b_size] > D_INTERNAL_MAN_NEAR_MAX)
           ? D_INTERNAL_MAN_NEAR_MAX + 1u
           : row[_b_size];
}

/**
 * @brief Whether a byte is a lower-case letter, a digit or an underscore.
 *
 * @param[in] _c  the byte.
 * @return true where it is.
 */
static
bool
d_internal_man_lower(
    char _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '_') );
}

/**
 * @brief Whether a byte is an upper-case letter, a digit or an underscore.
 *
 * @param[in] _c  the byte.
 * @return true where it is.
 */
static
bool
d_internal_man_upper(
    char _c
)
{
    return ( ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '_') );
}

/**
 * @brief Whether a span is upper case: letters, digits and underscores, a
 *        letter first.
 *
 * @param[in] _text  the span.
 * @param[in] _size  its bytes.
 * @return true where it is.
 */
static
bool
d_internal_man_all_upper(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 0u;

    // a letter first
    if ( (_size == 0u)     ||
         (_text[0] < 'A')  ||
         (_text[0] > 'Z') )
    {
        return false;
    }

    for (i = 1u; i < _size; ++i)
    {
        if (!d_internal_man_upper(_text[i]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Whether a span is a lower-case name, dots allowed where asked, a
 *        letter first and no dot at either end or two together.
 *
 * @param[in] _text  the span.
 * @param[in] _size  its bytes.
 * @param[in] _dots  whether a dot may stand between parts.
 * @return true where it is.
 */
static
bool
d_internal_man_name(
    const char* _text,
    uint32_t    _size,
    bool        _dots
)
{
    uint32_t i = 0u;

    // a letter first
    if ( (_size == 0u)     ||
         (_text[0] < 'a')  ||
         (_text[0] > 'z') )
    {
        return false;
    }

    for (i = 1u; i < _size; ++i)
    {
        if ( (_dots)            &&
             (_text[i] == '.')  &&
             (i + 1u < _size)   &&
             (_text[i - 1u] != '.') )
        {
            continue;
        }

        if (!d_internal_man_lower(_text[i]))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Where a byte first stands in a run.
 *
 * @param[in] _text  the run.
 * @param[in] _size  its bytes.
 * @param[in] _c     the byte.
 * @return its offset, or _size where it is not there.
 */
static
uint32_t
d_internal_man_find(
    const char* _text,
    uint32_t    _size,
    char        _c
)
{
    uint32_t i = 0u;

    while ( (i < _size) &&
            (_text[i] != _c) )
    {
        ++i;
    }

    return i;
}


//==============================================================================
// 2.  THE DESCRIPTION'S NAMES
//==============================================================================

/**
 * @brief Whether an array of strings holds a name.
 *
 * @param[in] _help   the description.
 * @param[in] _array  the array; D_PARSE_JSON_NO_NODE holds nothing.
 * @param[in] _text   the name.
 * @param[in] _size   its bytes.
 * @return true where one of its strings is the name.
 */
static
bool
d_internal_man_strings_hold(
    const struct dj_parse_man_help* _help,
    uint32_t                        _array,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* array = d_internal_man_json(_help,
                                                                 _array);
    uint32_t                         at    = (array != NULL)
                                             ? array->first
                                             : D_PARSE_JSON_NO_NODE;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t    size = 0u;
        const char* text = d_internal_man_string(_help,
                                                 at,
                                                 &size);

        if (d_internal_man_same(_text,
                                _size,
                                text,
                                size))
        {
            return true;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return false;
}

/**
 * @brief An array's object whose member `name` is a name.
 *
 * @param[in] _help   the description.
 * @param[in] _array  the array.
 * @param[in] _text   the name.
 * @param[in] _size   its bytes.
 * @return the object, or D_PARSE_JSON_NO_NODE.
 */
static
uint32_t
d_internal_man_named(
    const struct dj_parse_man_help* _help,
    uint32_t                        _array,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* array = d_internal_man_json(_help,
                                                                 _array);
    uint32_t                         at    = (array != NULL)
                                             ? array->first
                                             : D_PARSE_JSON_NO_NODE;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t    size = 0u;
        const char* name = d_internal_man_member_string(_help,
                                                        at,
                                                        "name",
                                                        &size);

        if (d_internal_man_same(_text,
                                _size,
                                name,
                                size))
        {
            return at;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return D_PARSE_JSON_NO_NODE;
}

/**
 * @brief The known name nearest a span among an array's objects' names, or
 *        among an array's strings.
 *
 * @param[in]     _help     the description.
 * @param[in]     _array    the array.
 * @param[in]     _strings  true for an array of strings, false of objects.
 * @param[in]     _text     the span.
 * @param[in]     _size     its bytes.
 * @param[in,out] _best     the nearest so far; set where nearer.
 * @param[in,out] _distance its distance; set where nearer.
 */
static
void
d_internal_man_nearest(
    const struct dj_parse_man_help* _help,
    uint32_t                        _array,
    bool                            _strings,
    const char*                     _text,
    uint32_t                        _size,
    const char**                    _best,
    uint32_t*                       _distance
)
{
    const struct dj_parse_json_node* array = d_internal_man_json(_help,
                                                                 _array);
    uint32_t                         at    = (array != NULL)
                                             ? array->first
                                             : D_PARSE_JSON_NO_NODE;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t       size     = 0u;
        const char*    name     = _strings
                                  ? d_internal_man_string(_help,
                                                          at,
                                                          &size)
                                  : d_internal_man_member_string(_help,
                                                                 at,
                                                                 "name",
                                                                 &size);
        const uint32_t distance = (name != NULL)
                                  ? d_internal_man_distance(_text,
                                                            _size,
                                                            name,
                                                            size)
                                  : D_INTERNAL_MAN_NEAR_MAX + 1u;

        // nearer than the best so far, and not the same
        if ( (distance > 0u) &&
             (distance < *_distance) )
        {
            *_best     = name;
            *_distance = distance;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return;
}

/**
 * @brief Finds an option by one of its names in a command or the commands
 *        below it.
 *
 * @param[in] _help     the description.
 * @param[in] _command  the command.
 * @param[in] _text     the name, as typed: "-o", "--output".
 * @param[in] _size     its bytes.
 * @return the option, or D_PARSE_JSON_NO_NODE.
 */
static
uint32_t
d_internal_man_option(
    const struct dj_parse_man_help* _help,
    uint32_t                        _command,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* options  =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "options"));
    const struct dj_parse_json_node* commands =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "commands"));
    uint32_t                         at       = (options != NULL)
                                                ? options->first
                                                : D_PARSE_JSON_NO_NODE;

    // the command's own options
    while (at != D_PARSE_JSON_NO_NODE)
    {
        if (d_internal_man_strings_hold(_help,
                                        d_internal_man_member(_help,
                                                              at,
                                                              "names"),
                                        _text,
                                        _size))
        {
            return at;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    at = (commands != NULL) ? commands->first : D_PARSE_JSON_NO_NODE;

    // then each command's below it
    while (at != D_PARSE_JSON_NO_NODE)
    {
        const uint32_t found = d_internal_man_option(_help,
                                                     at,
                                                     _text,
                                                     _size);

        if (found != D_PARSE_JSON_NO_NODE)
        {
            return found;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return D_PARSE_JSON_NO_NODE;
}

/**
 * @brief Whether a command, or one below it, has an argument of a name or an
 *        option whose value's placeholder is the name.
 *
 * @param[in] _help     the description.
 * @param[in] _command  the command.
 * @param[in] _text     the name.
 * @param[in] _size     its bytes.
 * @param[in,out] _best     the nearest name so far, where not the same.
 * @param[in,out] _distance its distance.
 * @return true where one is the name exactly.
 */
static
bool
d_internal_man_placeholder(
    const struct dj_parse_man_help* _help,
    uint32_t                        _command,
    const char*                     _text,
    uint32_t                        _size,
    const char**                    _best,
    uint32_t*                       _distance
)
{
    const struct dj_parse_json_node* options   =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "options"));
    const struct dj_parse_json_node* commands  =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "commands"));
    const uint32_t                   arguments =
        d_internal_man_member(_help,
                              _command,
                              "arguments");
    uint32_t                         at        = (options != NULL)
                                                 ? options->first
                                                 : D_PARSE_JSON_NO_NODE;

    // an argument's name
    if (d_internal_man_named(_help,
                             arguments,
                             _text,
                             _size) != D_PARSE_JSON_NO_NODE)
    {
        return true;
    }

    d_internal_man_nearest(_help,
                           arguments,
                           false,
                           _text,
                           _size,
                           _best,
                           _distance);

    // an option's value
    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t       size     = 0u;
        const char*    value    = d_internal_man_member_string(_help,
                                                               at,
                                                               "value",
                                                               &size);
        const uint32_t distance = (value != NULL)
                                  ? d_internal_man_distance(_text,
                                                            _size,
                                                            value,
                                                            size)
                                  : D_INTERNAL_MAN_NEAR_MAX + 1u;

        if (distance == 0u)
        {
            return true;
        }

        if (distance < *_distance)
        {
            *_best     = value;
            *_distance = distance;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    at = (commands != NULL) ? commands->first : D_PARSE_JSON_NO_NODE;

    // each command's below it
    while (at != D_PARSE_JSON_NO_NODE)
    {
        if (d_internal_man_placeholder(_help,
                                       at,
                                       _text,
                                       _size,
                                       _best,
                                       _distance))
        {
            return true;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return false;
}

/**
 * @brief A command named a name, among a command's subcommands, by its name
 *        or one of its aliases.
 *
 * @param[in] _help     the description.
 * @param[in] _command  the command whose subcommands are looked in.
 * @param[in] _text     the name.
 * @param[in] _size     its bytes.
 * @return the subcommand, or D_PARSE_JSON_NO_NODE.
 */
static
uint32_t
d_internal_man_subcommand(
    const struct dj_parse_man_help* _help,
    uint32_t                        _command,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* commands =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "commands"));
    uint32_t                         at       = (commands != NULL)
                                                ? commands->first
                                                : D_PARSE_JSON_NO_NODE;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t    size = 0u;
        const char* name = d_internal_man_member_string(_help,
                                                        at,
                                                        "name",
                                                        &size);

        if ( (d_internal_man_same(_text,
                                  _size,
                                  name,
                                  size)) ||
             (d_internal_man_strings_hold(_help,
                                          d_internal_man_member(_help,
                                                                at,
                                                                "aliases"),
                                          _text,
                                          _size)) )
        {
            return at;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return D_PARSE_JSON_NO_NODE;
}

/**
 * @brief Whether a command anywhere in a tree is named a name.
 *
 * @param[in] _help     the description.
 * @param[in] _command  the tree's command.
 * @param[in] _text     the name.
 * @param[in] _size     its bytes.
 * @return true where one is.
 */
static
bool
d_internal_man_any_command(
    const struct dj_parse_man_help* _help,
    uint32_t                        _command,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* commands =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "commands"));
    uint32_t                         at       = (commands != NULL)
                                                ? commands->first
                                                : D_PARSE_JSON_NO_NODE;

    // a direct subcommand
    if (d_internal_man_subcommand(_help,
                                  _command,
                                  _text,
                                  _size) != D_PARSE_JSON_NO_NODE)
    {
        return true;
    }

    // or one below one
    while (at != D_PARSE_JSON_NO_NODE)
    {
        if (d_internal_man_any_command(_help,
                                       at,
                                       _text,
                                       _size))
        {
            return true;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return false;
}

/**
 * @brief Whether a value is one of a setting's or an option's choices or
 *        named values.
 *
 * @param[in] _help   the description.
 * @param[in] _owner  the setting or the option.
 * @param[in] _text   the value.
 * @param[in] _size   its bytes.
 * @return true where it is.
 */
static
bool
d_internal_man_takes(
    const struct dj_parse_man_help* _help,
    uint32_t                        _owner,
    const char*                     _text,
    uint32_t                        _size
)
{
    return ( (d_internal_man_strings_hold(_help,
                                          d_internal_man_member(_help,
                                                                _owner,
                                                                "choices"),
                                          _text,
                                          _size)) ||
             (d_internal_man_named(_help,
                                   d_internal_man_member(_help,
                                                         _owner,
                                                         "names"),
                                   _text,
                                   _size) != D_PARSE_JSON_NO_NODE) );
}

/**
 * @brief Whether a value is any choice the description gives: an option's
 *        anywhere in the command tree, or a setting's.
 *
 * @param[in] _help     the description.
 * @param[in] _command  the command tree to look in.
 * @param[in] _text     the value.
 * @param[in] _size     its bytes.
 * @return true where it is.
 */
static
bool
d_internal_man_any_choice(
    const struct dj_parse_man_help* _help,
    uint32_t                        _command,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* settings = d_internal_man_json(
                                                    _help,
                                                    _help->settings);
    const struct dj_parse_json_node* options  =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "options"));
    const struct dj_parse_json_node* commands =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _command,
                                                  "commands"));
    uint32_t                         at       = (settings != NULL)
                                                ? settings->first
                                                : D_PARSE_JSON_NO_NODE;

    // a setting's
    while (at != D_PARSE_JSON_NO_NODE)
    {
        if (d_internal_man_takes(_help,
                                 at,
                                 _text,
                                 _size))
        {
            return true;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    at = (options != NULL) ? options->first : D_PARSE_JSON_NO_NODE;

    // an option's
    while (at != D_PARSE_JSON_NO_NODE)
    {
        if (d_internal_man_takes(_help,
                                 at,
                                 _text,
                                 _size))
        {
            return true;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    at = (commands != NULL) ? commands->first : D_PARSE_JSON_NO_NODE;

    // a command's below
    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t next = d_internal_man_json(_help,
                                            at)->next;

        if (d_internal_man_any_choice(_help,
                                      at,
                                      _text,
                                      _size))
        {
            return true;
        }

        at = next;
    }

    return false;
}

/**
 * @brief Whether a variable's name is one the description has: a variable's,
 *        or one of a setting's.
 *
 * @param[in] _help  the description.
 * @param[in] _text  the name.
 * @param[in] _size  its bytes.
 * @return true where it is.
 */
static
bool
d_internal_man_variable(
    const struct dj_parse_man_help* _help,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* settings = d_internal_man_json(
                                                    _help,
                                                    _help->settings);
    uint32_t                         at       = (settings != NULL)
                                                ? settings->first
                                                : D_PARSE_JSON_NO_NODE;

    // a variable's
    if (d_internal_man_named(_help,
                             _help->variables,
                             _text,
                             _size) != D_PARSE_JSON_NO_NODE)
    {
        return true;
    }

    // a setting's
    while (at != D_PARSE_JSON_NO_NODE)
    {
        if (d_internal_man_strings_hold(_help,
                                        d_internal_man_member(_help,
                                                              at,
                                                              "env"),
                                        _text,
                                        _size))
        {
            return true;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return false;
}

/**
 * @brief Whether a name begins with one of the description's prefixes.
 *
 * @param[in] _help  the description.
 * @param[in] _text  the name.
 * @param[in] _size  its bytes.
 * @return true where it does.
 */
static
bool
d_internal_man_prefixed(
    const struct dj_parse_man_help* _help,
    const char*                     _text,
    uint32_t                        _size
)
{
    const struct dj_parse_json_node* prefixes = d_internal_man_json(
                                                    _help,
                                                    _help->prefixes);
    uint32_t                         at       = (prefixes != NULL)
                                                ? prefixes->first
                                                : D_PARSE_JSON_NO_NODE;

    while (at != D_PARSE_JSON_NO_NODE)
    {
        uint32_t    size   = 0u;
        const char* prefix = d_internal_man_string(_help,
                                                   at,
                                                   &size);

        if ( (prefix != NULL)  &&
             (size != 0u)      &&
             (size < _size)    &&
             (memcmp(_text,
                     prefix,
                     (size_t)size) == 0) )
        {
            return true;
        }

        at = d_internal_man_json(_help,
                                 at)->next;
    }

    return false;
}


//==============================================================================
// 3.  REPORTS
//==============================================================================

/**
 * @brief The word a kind is named by in a report.
 *
 * @param[in] _kind  enum dj_parse_man_kind.
 * @return the word.
 */
static
const char*
d_internal_man_kind_word(
    uint8_t _kind
)
{
    switch (_kind)
    {
        case D_PARSE_MAN_KIND_OPT:  return "option";
        case D_PARSE_MAN_KIND_SET:  return "setting";
        case D_PARSE_MAN_KIND_ENV:  return "environment variable";
        case D_PARSE_MAN_KIND_CMD:  return "command";
        case D_PARSE_MAN_KIND_DJIN: return "djin";
        case D_PARSE_MAN_KIND_VAL:  return "value";
        default:                    return "name";
    }
}

/**
 * @brief Reports a span that names nothing of its kind.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _span   where.
 * @param[in]     _text   what it names.
 * @param[in]     _size   its bytes.
 * @param[in]     _kind   enum dj_parse_man_kind.
 */
static
void
d_internal_man_unknown(
    struct dj_internal_man_build* _build,
    struct dj_parse_span          _span,
    const char*                   _text,
    uint32_t                      _size,
    uint8_t                       _kind
)
{
    const char* word = d_internal_man_kind_word(
                           _kind);
    const struct dj_parse_diag_fact facts[2] =
    {
        d_parse_diag_fact_text("name",
                               _text,
                               _size),
        d_parse_diag_fact_text("kind",
                               word,
                               (uint32_t)strlen(word))
    };

    d_internal_man_report(_build->page,
                          _build->sink,
                          (int)D_PARSE_SEVERITY_ERROR,
                          (uint16_t)D_PARSE_MAN_DIAG_UNKNOWN,
                          _span,
                          facts,
                          2u);

    return;
}

/**
 * @brief Reports a value its name does not take.
 *
 * @param[in,out] _build      the build.
 * @param[in]     _span       where.
 * @param[in]     _value      the value.
 * @param[in]     _size       its bytes.
 * @param[in]     _name       what does not take it.
 * @param[in]     _name_size  its bytes.
 */
static
void
d_internal_man_bad_value(
    struct dj_internal_man_build* _build,
    struct dj_parse_span          _span,
    const char*                   _value,
    uint32_t                      _size,
    const char*                   _name,
    uint32_t                      _name_size
)
{
    const struct dj_parse_diag_fact facts[2] =
    {
        d_parse_diag_fact_text("value",
                               _value,
                               _size),
        d_parse_diag_fact_text("name",
                               _name,
                               _name_size)
    };

    d_internal_man_report(_build->page,
                          _build->sink,
                          (int)D_PARSE_SEVERITY_ERROR,
                          (uint16_t)D_PARSE_MAN_DIAG_VALUE,
                          _span,
                          facts,
                          2u);

    return;
}

/**
 * @brief Warns of plain code near a known name.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _span   where.
 * @param[in]     _text   the span.
 * @param[in]     _size   its bytes.
 * @param[in]     _near   the known name; NULL warns of nothing.
 */
static
void
d_internal_man_near(
    struct dj_internal_man_build* _build,
    struct dj_parse_span          _span,
    const char*                   _text,
    uint32_t                      _size,
    const char*                   _near
)
{
    // nothing near
    if (_near == NULL)
    {
        return;
    }

    {
        const struct dj_parse_diag_fact facts[2] =
        {
            d_parse_diag_fact_text("name",
                                   _text,
                                   _size),
            d_parse_diag_fact_text("near",
                                   _near,
                                   (uint32_t)strlen(_near))
        };

        d_internal_man_report(_build->page,
                              _build->sink,
                              (int)D_PARSE_SEVERITY_WARNING,
                              (uint16_t)D_PARSE_MAN_DIAG_NEAR,
                              _span,
                              facts,
                              2u);
    }

    return;
}


//==============================================================================
// 4.  CHECKS, BY KIND
//==============================================================================

/**
 * @brief Checks an option, and the value after its =: a placeholder, or one
 *        of its choices.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where.
 */
static
void
d_internal_man_check_opt(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const uint32_t equals = d_internal_man_find(_text,
                                                _size,
                                                '=');
    const uint32_t option = d_internal_man_option(_build->help,
                                                  _build->command,
                                                  _text,
                                                  equals);

    // no such option in the command or below it
    if (option == D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_unknown(_build,
                               _span,
                               _text,
                               equals,
                               (uint8_t)D_PARSE_MAN_KIND_OPT);

        return;
    }

    // a lower-case value after =, where the option lists its choices
    if ( (equals + 1u < _size)                                       &&
         (!d_internal_man_all_upper(_text + equals + 1u,
                                    _size - equals - 1u))            &&
         (d_internal_man_member(_build->help,
                                option,
                                "choices") != D_PARSE_JSON_NO_NODE)  &&
         (!d_internal_man_takes(_build->help,
                                option,
                                _text + equals + 1u,
                                _size - equals - 1u)) )
    {
        d_internal_man_bad_value(_build,
                                 _span,
                                 _text + equals + 1u,
                                 _size - equals - 1u,
                                 _text,
                                 equals);
    }

    return;
}

/**
 * @brief Whether an int setting takes a value: an integer, at least the
 *        least and at most the most where the setting gives them.
 *
 * @param[in] _help     the description.
 * @param[in] _setting  the setting.
 * @param[in] _text     the value.
 * @param[in] _size     its bytes.
 * @return true where it does.
 */
static
bool
d_internal_man_int_takes(
    const struct dj_parse_man_help* _help,
    uint32_t                        _setting,
    const char*                     _text,
    uint32_t                        _size
)
{
    struct dj_parse_json_integer     value = { 0 };
    struct dj_parse_json_integer     bound = { 0 };
    const struct dj_parse_json_node* min   =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _setting,
                                                  "min"));
    const struct dj_parse_json_node* max   =
        d_internal_man_json(_help,
                            d_internal_man_member(_help,
                                                  _setting,
                                                  "max"));

    // not an integer at all
    if (d_parse_json_integer(_text,
                             _size,
                             &value) != (int)D_PARSE_JSON_INTEGER_EXACT)
    {
        return false;
    }

    // below the least: both small enough to compare by their low words
    if ( (min != NULL)                      &&
         (d_parse_json_tree_integer(&_help->json,
                                    d_internal_man_member(_help,
                                                          _setting,
                                                          "min"),
                                    &bound) ==
          (int)D_PARSE_JSON_INTEGER_EXACT)  &&
         ( (value.negative > bound.negative) ||
           ( (value.negative == bound.negative)  &&
             (value.high == 0u)                  &&
             (bound.high == 0u)                  &&
             ( (value.negative == 0u)
               ? (value.low < bound.low)
               : (value.low > bound.low) ) ) ) )
    {
        return false;
    }

    // above the most
    if ( (max != NULL)                      &&
         (d_parse_json_tree_integer(&_help->json,
                                    d_internal_man_member(_help,
                                                          _setting,
                                                          "max"),
                                    &bound) ==
          (int)D_PARSE_JSON_INTEGER_EXACT)  &&
         (value.negative == 0u)             &&
         (bound.negative == 0u)             &&
         ( (value.high > bound.high) ||
           ( (value.high == bound.high) &&
             (value.low > bound.low) ) ) )
    {
        return false;
    }

    return true;
}

/**
 * @brief Checks a value against a setting's choices, named values and
 *        range.
 *
 * @param[in] _help     the description.
 * @param[in] _setting  the setting.
 * @param[in] _text     the value.
 * @param[in] _size     its bytes.
 * @return true where the setting takes it, or lists nothing to check it by.
 */
static
bool
d_internal_man_setting_takes(
    const struct dj_parse_man_help* _help,
    uint32_t                        _setting,
    const char*                     _text,
    uint32_t                        _size
)
{
    uint32_t    kind_size = 0u;
    const char* kind      = d_internal_man_member_string(_help,
                                                         _setting,
                                                         "kind",
                                                         &kind_size);

    // a choice or a named value
    if (d_internal_man_takes(_help,
                             _setting,
                             _text,
                             _size))
    {
        return true;
    }

    // a number for an int, within its range where it has one
    if (d_internal_man_same("int",
                            3u,
                            kind,
                            kind_size))
    {
        return d_internal_man_int_takes(_help,
                                        _setting,
                                        _text,
                                        _size);
    }

    // a truth value for a bool
    if (d_internal_man_same("bool",
                            4u,
                            kind,
                            kind_size))
    {
        return ( (d_internal_man_same("true",
                                      4u,
                                      _text,
                                      _size)) ||
                 (d_internal_man_same("false",
                                      5u,
                                      _text,
                                      _size)) );
    }

    // a choice or a flags setting lists what it takes; any other is open
    return ( (!d_internal_man_same("choice",
                                   6u,
                                   kind,
                                   kind_size)) &&
             (!d_internal_man_same("flags",
                                   5u,
                                   kind,
                                   kind_size)) );
}

/**
 * @brief Checks a setting, NAME or NAME=VALUE.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where.
 */
static
void
d_internal_man_check_set(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const uint32_t equals  = d_internal_man_find(_text,
                                                 _size,
                                                 '=');
    const uint32_t setting = d_internal_man_named(_build->help,
                                                  _build->help->settings,
                                                  _text,
                                                  equals);

    // no such setting
    if (setting == D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_unknown(_build,
                               _span,
                               _text,
                               equals,
                               (uint8_t)D_PARSE_MAN_KIND_SET);

        return;
    }

    // a value the setting does not take
    if ( (equals < _size) &&
         (!d_internal_man_setting_takes(_build->help,
                                        setting,
                                        _text + equals + 1u,
                                        _size - equals - 1u)) )
    {
        d_internal_man_bad_value(_build,
                                 _span,
                                 _text + equals + 1u,
                                 _size - equals - 1u,
                                 _text,
                                 equals);
    }

    return;
}

/**
 * @brief Checks a command: the program's name, alone or before a command
 *        path, or a command's exact name.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where.
 * @param[in]     _quiet  true to report nothing, only answer.
 * @return true where it names a command.
 */
static
bool
d_internal_man_check_cmd(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span,
    bool                          _quiet
)
{
    const struct dj_parse_man_help* help         = _build->help;
    uint32_t                        program_size = 0u;
    const char*                     program      =
        d_internal_man_string(help,
                              help->program,
                              &program_size);
    const uint32_t                  space        = d_internal_man_find(_text,
                                                                       _size,
                                                                       ' ');
    uint32_t                        command      = help->command;
    uint32_t                        at           = space;

    // one word: the program, or a command anywhere in the tree
    if (space == _size)
    {
        if ( (d_internal_man_same(_text,
                                  _size,
                                  program,
                                  program_size)) ||
             (d_internal_man_any_command(help,
                                         help->command,
                                         _text,
                                         _size)) )
        {
            return true;
        }

        if (!_quiet)
        {
            d_internal_man_unknown(_build,
                                   _span,
                                   _text,
                                   _size,
                                   (uint8_t)D_PARSE_MAN_KIND_CMD);
        }

        return false;
    }

    // a path from the program's name
    if (!d_internal_man_same(_text,
                             space,
                             program,
                             program_size))
    {
        return false;
    }

    // each word a subcommand of the one before
    while (at < _size)
    {
        const uint32_t start = at + 1u;
        uint32_t       end   = start;

        while ( (end < _size) &&
                (_text[end] != ' ') )
        {
            ++end;
        }

        command = d_internal_man_subcommand(help,
                                            command,
                                            _text + start,
                                            end - start);

        // a word that is no subcommand of the path so far
        if (command == D_PARSE_JSON_NO_NODE)
        {
            if (!_quiet)
            {
                d_internal_man_unknown(_build,
                                       _span,
                                       _text,
                                       _size,
                                       (uint8_t)D_PARSE_MAN_KIND_CMD);
            }

            return false;
        }

        at = end;
    }

    return true;
}

/**
 * @brief Checks a span of a kind its mark gave it.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _kind   enum dj_parse_man_kind.
 * @param[in]     _text   the span.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where.
 */
static
void
d_internal_man_check_marked(
    struct dj_internal_man_build* _build,
    uint8_t                       _kind,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const struct dj_parse_man_help* help = _build->help;

    switch (_kind)
    {
        case D_PARSE_MAN_KIND_OPT:
            d_internal_man_check_opt(_build,
                                     _text,
                                     _size,
                                     _span);
            break;

        case D_PARSE_MAN_KIND_SET:
            d_internal_man_check_set(_build,
                                     _text,
                                     _size,
                                     _span);
            break;

        case D_PARSE_MAN_KIND_ENV:
            if (!d_internal_man_variable(help,
                                         _text,
                                         _size))
            {
                d_internal_man_unknown(_build,
                                       _span,
                                       _text,
                                       _size,
                                       _kind);
            }

            break;

        case D_PARSE_MAN_KIND_CMD:
            (void)d_internal_man_check_cmd(_build,
                                           _text,
                                           _size,
                                           _span,
                                           false);
            break;

        case D_PARSE_MAN_KIND_DJIN:
            if (d_internal_man_named(help,
                                     help->djins,
                                     _text,
                                     _size) == D_PARSE_JSON_NO_NODE)
            {
                d_internal_man_unknown(_build,
                                       _span,
                                       _text,
                                       _size,
                                       _kind);
            }

            break;

        case D_PARSE_MAN_KIND_VAL:
            if (!d_internal_man_any_choice(help,
                                           _build->command,
                                           _text,
                                           _size))
            {
                d_internal_man_bad_value(_build,
                                         _span,
                                         _text,
                                         _size,
                                         "an option or a setting",
                                         22u);
            }

            break;

        default:
            break;
    }

    return;
}


//==============================================================================
// 5.  FORMS
//==============================================================================

/**
 * @brief Whether a span is a path: begun with /, ./, ../, ~/ or $NAME/.
 *
 * @param[in] _text  the span.
 * @param[in] _size  its bytes.
 * @return true where it is.
 */
static
bool
d_internal_man_path(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i = 1u;

    // a fixed beginning
    if ( (_text[0] == '/')      ||
         ( (_size >= 2u) &&
           (memcmp(_text,
                   "./",
                   2u) == 0) )  ||
         ( (_size >= 3u) &&
           (memcmp(_text,
                   "../",
                   3u) == 0) )  ||
         ( (_size >= 2u) &&
           (memcmp(_text,
                   "~/",
                   2u) == 0) ) )
    {
        return true;
    }

    // $NAME/
    if (_text[0] != '$')
    {
        return false;
    }

    while ( (i < _size) &&
            (d_internal_man_upper(_text[i])) )
    {
        ++i;
    }

    return ( (i > 1u)     &&
             (i < _size)  &&
             (_text[i] == '/') );
}

/**
 * @brief Reads a NAME=VALUE span: a setting with its value, where the name
 *        is a setting's; plain otherwise.
 *
 * @param[in,out] _build   the build.
 * @param[in]     _text    the span's text.
 * @param[in]     _size    its bytes.
 * @param[in]     _equals  where its = stands.
 * @param[in]     _span    where it stands.
 * @return the span's kind.
 */
static
uint8_t
d_internal_man_set_form(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    uint32_t                      _equals,
    struct dj_parse_span          _span
)
{
    const struct dj_parse_man_help* help = _build->help;

    if (d_internal_man_named(help,
                             help->settings,
                             _text,
                             _equals) != D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_check_set(_build,
                                 _text,
                                 _size,
                                 _span);

        return (uint8_t)D_PARSE_MAN_KIND_SET;
    }

    return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
}

/**
 * @brief Reads an upper-case span: a variable the description has, a name
 *        with one of its prefixes but no variable, or else a placeholder.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span's text.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where it stands.
 * @return the span's kind.
 */
static
uint8_t
d_internal_man_upper_form(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const struct dj_parse_man_help* help     = _build->help;
    const char*                     best     = NULL;
    uint32_t                        distance = D_INTERNAL_MAN_NEAR_MAX + 1u;

    // a variable the description has
    if (d_internal_man_variable(help,
                                _text,
                                _size))
    {
        return (uint8_t)D_PARSE_MAN_KIND_ENV;
    }

    // one of the prefixes, but no variable
    if (d_internal_man_prefixed(help,
                                _text,
                                _size))
    {
        d_internal_man_unknown(_build,
                               _span,
                               _text,
                               _size,
                               (uint8_t)D_PARSE_MAN_KIND_ENV);

        return (uint8_t)D_PARSE_MAN_KIND_ENV;
    }

    // a placeholder, warned of only where it is near one but is none
    if (!d_internal_man_placeholder(help,
                                    _build->command,
                                    _text,
                                    _size,
                                    &best,
                                    &distance))
    {
        d_internal_man_near(_build,
                            _span,
                            _text,
                            _size,
                            best);
    }

    return (uint8_t)D_PARSE_MAN_KIND_ARG;
}

/**
 * @brief Reads a dotted lower-case span: a setting, where its first part
 *        names a djin; else plain, near a setting where it is.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span's text.
 * @param[in]     _size   its bytes.
 * @param[in]     _dot    where its first dot stands.
 * @param[in]     _span   where it stands.
 * @return the span's kind.
 */
static
uint8_t
d_internal_man_dotted_form(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    uint32_t                      _dot,
    struct dj_parse_span          _span
)
{
    const struct dj_parse_man_help* help     = _build->help;
    const char*                     best     = NULL;
    uint32_t                        distance = D_INTERNAL_MAN_NEAR_MAX + 1u;

    if (d_internal_man_named(help,
                             help->djins,
                             _text,
                             _dot) != D_PARSE_JSON_NO_NODE)
    {
        d_internal_man_check_set(_build,
                                 _text,
                                 _size,
                                 _span);

        return (uint8_t)D_PARSE_MAN_KIND_SET;
    }

    d_internal_man_nearest(help,
                           help->settings,
                           false,
                           _text,
                           _size,
                           &best,
                           &distance);
    d_internal_man_near(_build,
                        _span,
                        _text,
                        _size,
                        best);

    return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
}

/**
 * @brief Reads an undotted name: a command, a root setting or a djin; plain
 *        where two claim it, for a mark to settle, but the program's own
 *        name, which is its command.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span's text.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where it stands.
 * @return the span's kind.
 */
static
uint8_t
d_internal_man_name_form(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const struct dj_parse_man_help* help = _build->help;
    const uint32_t setting = d_internal_man_named(help,
                                                  help->settings,
                                                  _text,
                                                  _size);
    const bool     root    =
        (setting != D_PARSE_JSON_NO_NODE) &&
        (d_internal_man_member(help,
                               setting,
                               "djin") == D_PARSE_JSON_NO_NODE);
    const bool     djin    =
        (d_internal_man_named(help,
                              help->djins,
                              _text,
                              _size) != D_PARSE_JSON_NO_NODE);
    const bool command = d_internal_man_check_cmd(_build,
                                                  _text,
                                                  _size,
                                                  _span,
                                                  true);

    // claimed by two forms: plain, for a mark to settle
    if ( (command) &&
         ( (root) ||
           (djin) ) )
    {
        uint32_t    program_size = 0u;
        const char* program      = d_internal_man_string(help,
                                                         help->program,
                                                         &program_size);

        // the program's own name is its command
        if (d_internal_man_same(_text,
                                _size,
                                program,
                                program_size))
        {
            return (uint8_t)D_PARSE_MAN_KIND_CMD;
        }

        {
            const struct dj_parse_diag_fact fact =
                d_parse_diag_fact_text("name",
                                       _text,
                                       _size);

            d_internal_man_report(_build->page,
                                  _build->sink,
                                  (int)D_PARSE_SEVERITY_WARNING,
                                  (uint16_t)D_PARSE_MAN_DIAG_AMBIGUOUS,
                                  _span,
                                  &fact,
                                  1u);
        }

        return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
    }

    if (command)
    {
        return (uint8_t)D_PARSE_MAN_KIND_CMD;
    }

    if (root)
    {
        return (uint8_t)D_PARSE_MAN_KIND_SET;
    }

    if (djin)
    {
        return (uint8_t)D_PARSE_MAN_KIND_DJIN;
    }

    return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
}

/**
 * @brief Reads a span of words: a command path, where the program's name
 *        comes first and each word after it is a lower-case name.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span's text.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where it stands.
 * @return the span's kind.
 */
static
uint8_t
d_internal_man_command_form(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const struct dj_parse_man_help* help = _build->help;
    uint32_t       program_size = 0u;
    const char*    program      = d_internal_man_string(help,
                                                        help->program,
                                                        &program_size);
    const uint32_t space        = d_internal_man_find(_text,
                                                      _size,
                                                      ' ');
    uint32_t       at           = space + 1u;

    // not the program's name first
    if (!d_internal_man_same(_text,
                             space,
                             program,
                             program_size))
    {
        return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
    }

    // every word after it a lower-case name, or it is no path
    while (at < _size)
    {
        if ( (_text[at] != ' ') &&
             (!d_internal_man_lower(_text[at])) )
        {
            return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
        }

        ++at;
    }

    (void)d_internal_man_check_cmd(_build,
                                   _text,
                                   _size,
                                   _span,
                                   false);

    return (uint8_t)D_PARSE_MAN_KIND_CMD;
}

/**
 * @brief A span's kind by its form, checked, as HELP_JSON.md's table has it.
 *
 * @param[in,out] _build  the build.
 * @param[in]     _text   the span.
 * @param[in]     _size   its bytes.
 * @param[in]     _span   where.
 * @return enum dj_parse_man_kind.
 */
static
uint8_t
d_internal_man_form(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_span          _span
)
{
    const uint32_t equals = d_internal_man_find(_text,
                                                _size,
                                                '=');
    const uint32_t dot    = d_internal_man_find(_text,
                                                _size,
                                                '.');

    // begun with -: an option
    if (_text[0] == '-')
    {
        d_internal_man_check_opt(_build,
                                 _text,
                                 _size,
                                 _span);

        return (uint8_t)D_PARSE_MAN_KIND_OPT;
    }

    // NAME=VALUE, its name a setting's
    if (equals < _size)
    {
        return d_internal_man_set_form(_build,
                                       _text,
                                       _size,
                                       equals,
                                       _span);
    }

    // a path
    if (d_internal_man_path(_text,
                            _size))
    {
        return (uint8_t)D_PARSE_MAN_KIND_FILE;
    }

    // upper case: a variable, by its name or a prefix, else a placeholder
    if (d_internal_man_all_upper(_text,
                                 _size))
    {
        return d_internal_man_upper_form(_build,
                                         _text,
                                         _size,
                                         _span);
    }

    // dotted lower case: a setting where its first part names a djin
    if ( (dot < _size) &&
         (d_internal_man_name(_text,
                              _size,
                              true)) )
    {
        return d_internal_man_dotted_form(_build,
                                          _text,
                                          _size,
                                          dot,
                                          _span);
    }

    // an undotted name: a root setting's, a djin's, a command's
    if (d_internal_man_name(_text,
                            _size,
                            false))
    {
        return d_internal_man_name_form(_build,
                                        _text,
                                        _size,
                                        _span);
    }

    // the program's name before a command path
    if (d_internal_man_find(_text,
                            _size,
                            ' ') < _size)
    {
        return d_internal_man_command_form(_build,
                                           _text,
                                           _size,
                                           _span);
    }

    return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
}


//==============================================================================
// 6.  THE KIND OF A SPAN
//==============================================================================

/*
d_internal_man_mark
  The kind a mark names, by its word.
*/
bool
d_internal_man_mark(
    const char* _text,
    uint32_t    _size,
    uint8_t*    _kind
)
{
    static const char* const words[] =
    {
        "",
        "opt",
        "set",
        "env",
        "cmd",
        "file",
        "arg",
        "djin",
        "val",
        "lit"
    };
    uint32_t i = 1u;

    for (i = 1u; i < (uint32_t)(sizeof(words) / sizeof(words[0])); ++i)
    {
        if (d_internal_man_same(_text,
                                _size,
                                words[i],
                                (uint32_t)strlen(words[i])))
        {
            *_kind = (uint8_t)i;

            return true;
        }
    }

    return false;
}

/*
d_internal_man_span_kind
  The mark's kind where marks are read and one is given, checked as its kind
is; else the form's, or an option's, or plain.
*/
uint8_t
d_internal_man_span_kind(
    struct dj_internal_man_build* _build,
    const char*                   _text,
    uint32_t                      _size,
    bool                          _marked,
    uint8_t                       _mark,
    struct dj_parse_span          _span
)
{
    const unsigned spans = _build->options->spans;

    // an empty span is plain
    if (_size == 0u)
    {
        return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
    }

    // a mark settles it
    if ( (_marked) &&
         ((spans & D_PARSE_MAN_SPANS_MARKUP) != 0u) )
    {
        d_internal_man_check_marked(_build,
                                    _mark,
                                    _text,
                                    _size,
                                    _span);

        return _mark;
    }

    // by its form
    if ((spans & D_PARSE_MAN_SPANS_FORMS) != 0u)
    {
        return d_internal_man_form(_build,
                                   _text,
                                   _size,
                                   _span);
    }

    // an option where it begins with -
    if ( ((spans & D_PARSE_MAN_SPANS_OPTIONS) != 0u) &&
         (_text[0] == '-') )
    {
        d_internal_man_check_opt(_build,
                                 _text,
                                 _size,
                                 _span);

        return (uint8_t)D_PARSE_MAN_KIND_OPT;
    }

    return (uint8_t)D_PARSE_MAN_KIND_PLAIN;
}


#endif  // D_INTERNAL_PARSE_MAN
