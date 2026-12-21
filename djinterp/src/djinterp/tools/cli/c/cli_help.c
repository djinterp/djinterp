/*******************************************************************************
* djinterp [tools]                                                    cli_help.c
*
* A program's description as JSON, declared in cli_help.h: the writer, then
* the description, from the program's parser and its registry.
*   The writer appends to a buffer, so that a description is written to the
* program's output whole or not at all, as help is. A command is described
* as help shows it: the options and subcommands help hides are left out, and
* an option group's options are its command's, under the group's heading.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/cli/c/cli_help.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/tools/cli/c/cli_help.h"  // corresponding header
// std
#include <math.h>     // isfinite
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // snprintf
#include <stdlib.h>   // strtod
#include <string.h>   // memcpy, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // commands
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // options
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // dj_arg_parser
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_validator.h"  // choices
#include "./cli_internal.h"  // dj_cli_internal_exit_meanings
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64
// djinterp
#include "../../../../../inc/djinterp/c/option/option_env.h"           // rows
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // frames

#endif


//==============================================================================
// 1.  THE WRITER
//==============================================================================

/**
 * @brief Appends bytes to the writer's text, while the writer is well.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _text  the bytes.
 * @param[in]     _size  how many.
 */
static
void
d_internal_cli_json_put(
    struct dj_cli_json* _json,
    const char*         _text,
    size_t              _size
)
{
    // a writer that has failed writes no more
    if (_json->status == D_ARG_OK)
    {
        _json->status = d_arg_buffer_append(_json->out,
                                            _text,
                                            _size);
    }

    return;
}

/**
 * @brief Starts a new line, indented two spaces for each container open.
 *
 * @param[in,out] _json  the writer.
 */
static
void
d_internal_cli_json_line(
    struct dj_cli_json* _json
)
{
    d_internal_cli_json_put(_json,
                            "\n",
                            1u);

    // two spaces a level
    for (size_t level = 0u; level < _json->depth; ++level)
    {
        d_internal_cli_json_put(_json,
                                "  ",
                                2u);
    }

    return;
}

/**
 * @brief Tells whether the writer may write.
 *
 * @param[in] _json  the writer; or NULL.
 * @return true for a writer given, and well.
 */
static
bool
d_internal_cli_json_ready(
    const struct dj_cli_json* _json
)
{
    return ( (_json != NULL) &&
             (_json->status == D_ARG_OK) );
}

/**
 * @brief Readies a writer for the next value: after a member's name, on its
 *        line; as an array's element, after a comma and on a line of its own;
 *        alone, once, at depth 0.
 *
 * @param[in,out] _json  the writer.
 * @return `true` if a value may be written; `false` for a writer that has
 *         failed, and where a value is not wanted - where an object wants a
 *         name - which fails the writer.
 */
static
bool
d_internal_cli_json_value(
    struct dj_cli_json* _json
)
{
    // a writer that has failed
    if (!d_internal_cli_json_ready(_json))
    {
        return false;
    }

    // after a member's name: on its line
    if (_json->named)
    {
        _json->named = false;

        return true;
    }

    // a second value at depth 0, or one where an object wants a name
    if ( ( (_json->depth == 0u) &&
           (_json->count[0] > 0u) ) ||
         ( (_json->depth > 0u) &&
           (_json->open[_json->depth] != '[') ) )
    {
        _json->status = D_ARG_ERROR_BAD_ARGUMENT;

        return false;
    }

    // a comma after the array's last element
    if ( (_json->depth > 0u) &&
         (_json->count[_json->depth] > 0u) )
    {
        d_internal_cli_json_put(_json,
                                ",",
                                1u);
    }

    // an element on a line of its own
    if (_json->depth > 0u)
    {
        d_internal_cli_json_line(_json);
    }

    ++_json->count[_json->depth];

    return d_internal_cli_json_ready(_json);
}

/**
 * @brief Measures the well-formed UTF-8 sequence a text begins with.
 *
 * @param[in] _text  the text.
 * @param[in] _left  how many bytes it has left.
 * @return the sequence's length, at most `_left`; 0 for a byte that begins
 *         none.
 *
 * RFC 3629's form: no overlong form, no surrogate, nothing past U+10FFFF.
 */
static
size_t
d_internal_cli_json_utf8(
    const unsigned char* _text,
    size_t               _left
)
{
    const unsigned char lead = _text[0];

    // ASCII: one byte
    if (lead < 0x80u)
    {
        return 1u;
    }

    unsigned char low = 0x80u;
    low = (lead == 0xE0u) ? 0xA0u : (lead == 0xF0u) ? 0x90u : low;
    unsigned char high = 0xBFu;
    high = (lead == 0xEDu) ? 0x9Fu : (lead == 0xF4u) ? 0x8Fu : high;
    const size_t size = ( (lead >= 0xC2u) &&
                          (lead <= 0xDFu) ) ? 2u
                : ( (lead >= 0xE0u) &&
                    (lead <= 0xEFu) ) ? 3u
                : ( (lead >= 0xF0u) &&
                    (lead <= 0xF4u) ) ? 4u
                : 0u;

    // no lead byte, too few bytes, or a second byte out of range
    if ( (size == 0u)      ||
         (size > _left)    ||
         (_text[1] < low)  ||
         (_text[1] > high) )
    {
        return 0u;
    }

    // each byte after the second a continuation byte
    for (size_t at = 2u; at < size; ++at)
    {
        // one that is not
        if ( (_text[at] < 0x80u) ||
             (_text[at] > 0xBFu) )
        {
            return 0u;
        }
    }

    return size;
}

/**
 * @brief Writes text as a JSON string.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _text  the text.
 * @param[in]     _size  its length.
 *
 * Quoted, a quote and a backslash escaped, a control character as its short
 * escape or \\u00XX, UTF-8 as it is, and each byte that begins no UTF-8
 * sequence as �.
 */
static
void
d_internal_cli_json_escaped(
    struct dj_cli_json* _json,
    const char*         _text,
    size_t              _size
)
{
    d_internal_cli_json_put(_json,
                            "\"",
                            1u);

    const unsigned char* const text    = (const unsigned char*)_text;
    size_t                     at      = 0u;
    char                       code[8] = {0};

    // each character, while the writer holds
    while ( (at < _size) &&
            (_json->status == D_ARG_OK) )
    {
        const unsigned char each       = text[at];
        const size_t        size       = d_internal_cli_json_utf8(text + at,
                                                                  _size - at);
        const char* const   short_form =
            (each == '"')  ? "\\\"" : (each == '\\') ? "\\\\"
          : (each == '\b') ? "\\b"  : (each == '\f') ? "\\f"
          : (each == '\n') ? "\\n"  : (each == '\r') ? "\\r"
          : (each == '\t') ? "\\t"  : NULL;

        // a short escape; a control character as \u; else as is
        if (short_form != NULL)
        {
            d_internal_cli_json_put(_json,
                                    short_form,
                                    2u);
        }
        else if (each < 0x20u)
        {
            (void)snprintf(code,
                           sizeof(code),
                           "\\u%04x",
                           (unsigned)each);
            d_internal_cli_json_put(_json,
                                    code,
                                    6u);
        }
        else if (size == 0u)
        {
            d_internal_cli_json_put(_json,
                                    "\\ufffd",
                                    6u);
        }
        else
        {
            d_internal_cli_json_put(_json,
                                    _text + at,
                                    size);
        }

        at += (size == 0u) ? 1u : size;
    }

    d_internal_cli_json_put(_json,
                            "\"",
                            1u);

    return;
}

/*
d_cli_json_init
  Nothing open, nothing written.
*/
void
d_cli_json_init(
    struct dj_cli_json*   _json,
    struct dj_arg_buffer* _out
)
{
    // parameter validation
    if (_json == NULL)
    {
        return;
    }

    memset(_json,
           0,
           sizeof(*_json));
    _json->out    = _out;
    _json->status = (_out != NULL) ? D_ARG_OK : D_ARG_ERROR_BAD_ARGUMENT;

    return;
}

/**
 * @brief Opens a container as the next value, as deep as the writer allows.
 *
 * @param[in,out] _json     the writer.
 * @param[in]     _bracket  '{' for an object, '[' for an array.
 */
static
void
d_internal_cli_json_open(
    struct dj_cli_json* _json,
    char                _bracket
)
{
    // a writer that has failed, or no value wanted here
    if (!d_internal_cli_json_value(_json))
    {
        return;
    }

    // no level left
    if (_json->depth >= (size_t)D_CLI_JSON_DEPTH)
    {
        _json->status = D_ARG_ERROR_BAD_ARGUMENT;

        return;
    }

    d_internal_cli_json_put(_json,
                            &_bracket,
                            1u);
    ++_json->depth;
    _json->open[_json->depth]  = _bracket;
    _json->count[_json->depth] = 0u;

    return;
}

/*
d_cli_json_object
  An object: d_internal_cli_json_open with its brace.
*/
void
d_cli_json_object(
    struct dj_cli_json* _json
)
{
    d_internal_cli_json_open(_json,
                             '{');

    return;
}

/*
d_cli_json_array
  An array: d_internal_cli_json_open with its bracket.
*/
void
d_cli_json_array(
    struct dj_cli_json* _json
)
{
    d_internal_cli_json_open(_json,
                             '[');

    return;
}

/*
d_cli_json_end
  The innermost container closed: on a line of its own after its values,
on its opening's line when it holds none.
*/
void
d_cli_json_end(
    struct dj_cli_json* _json
)
{
    // a writer that has failed
    if (!d_internal_cli_json_ready(_json))
    {
        return;
    }

    // nothing open, or a name with no value
    if ( (_json->depth == 0u) ||
         (_json->named) )
    {
        _json->status = D_ARG_ERROR_BAD_ARGUMENT;

        return;
    }

    {
        const char   close = (_json->open[_json->depth] == '{') ? '}' : ']';
        const size_t held  = _json->count[_json->depth];

        --_json->depth;

        // a container with members or elements closes on its own line
        if (held > 0u)
        {
            d_internal_cli_json_line(_json);
        }

        d_internal_cli_json_put(_json,
                                &close,
                                1u);
    }

    return;
}

/*
d_cli_json_member
  A member's name, on a line of its own after a comma where one came
before; its value follows.
*/
void
d_cli_json_member(
    struct dj_cli_json* _json,
    const char*         _name
)
{
    // a writer that has failed
    if (!d_internal_cli_json_ready(_json))
    {
        return;
    }

    // no object open, or a name already waiting for its value
    if ( (_json->depth == 0u)                ||
         (_json->open[_json->depth] != '{')  ||
         (_json->named) )
    {
        _json->status = D_ARG_ERROR_BAD_ARGUMENT;

        return;
    }

    // a comma after the last member
    if (_json->count[_json->depth] > 0u)
    {
        d_internal_cli_json_put(_json,
                                ",",
                                1u);
    }

    d_internal_cli_json_line(_json);
    d_internal_cli_json_escaped(_json,
                                (_name != NULL) ? _name : "",
                                (_name != NULL) ? strlen(_name) : 0u);
    d_internal_cli_json_put(_json,
                            ": ",
                            2u);
    ++_json->count[_json->depth];
    _json->named = true;

    return;
}

/*
d_cli_json_string
  A NUL-terminated text, through d_cli_json_text; null for none.
*/
void
d_cli_json_string(
    struct dj_cli_json* _json,
    const char*         _text
)
{
    d_cli_json_text(_json,
                    _text,
                    (_text != NULL) ? strlen(_text) : 0u);

    return;
}

/*
d_cli_json_text
  `_size` bytes of text, escaped by d_internal_cli_json_escaped; null for none.
*/
void
d_cli_json_text(
    struct dj_cli_json* _json,
    const char*         _text,
    size_t              _size
)
{
    // a writer that has failed, or no value wanted here
    if (!d_internal_cli_json_value(_json))
    {
        return;
    }

    // no text: null
    if (_text == NULL)
    {
        d_internal_cli_json_put(_json,
                                "null",
                                4u);

        return;
    }

    d_internal_cli_json_escaped(_json,
                                _text,
                                _size);

    return;
}

/*
d_cli_json_integer
  In decimal.
*/
void
d_cli_json_integer(
    struct dj_cli_json* _json,
    int64_t             _value
)
{
    char      text[32] = {0};
    const int size     = snprintf(text,
                                  sizeof(text),
                                  "%lld",
                                  (long long)_value);

    // a value wanted here
    if (d_internal_cli_json_value(_json))
    {
        d_internal_cli_json_put(_json,
                                text,
                                (size > 0) ? (size_t)size : 0u);
    }

    return;
}

/*
d_cli_json_real
  The fewest significant digits that read back as the value, with '.' for
the decimal point whatever the locale says; null for what JSON has no
number for.
*/
void
d_cli_json_real(
    struct dj_cli_json* _json,
    double              _value
)
{
    // a writer that has failed, or no value wanted here
    if (!d_internal_cli_json_value(_json))
    {
        return;
    }

    // JSON has no infinity or NaN: null
    if (!isfinite(_value))
    {
        d_internal_cli_json_put(_json,
                                "null",
                                4u);

        return;
    }

    char text[40] = {0};
    int  size     = 0;

    // the fewest digits that read back as the value
    for (int digits = 1; digits <= 17; ++digits)
    {
        size = snprintf(text,
                        sizeof(text),
                        "%.*g",
                        digits,
                        _value);

        // these do
        if (strtod(text,
                   NULL) == _value)
        {
            break;
        }
    }

    // a locale's decimal comma as JSON's point
    for (int at = 0; at < size; ++at)
    {
        text[at] = (text[at] == ',') ? '.' : text[at];
    }

    d_internal_cli_json_put(_json,
                            text,
                            (size > 0) ? (size_t)size : 0u);

    return;
}

/*
d_cli_json_bool
  d_internal_cli_json_value's check, then the literal and its length.
*/
void
d_cli_json_bool(
    struct dj_cli_json* _json,
    bool                _value
)
{
    // a value wanted here
    if (d_internal_cli_json_value(_json))
    {
        d_internal_cli_json_put(_json,
                                (_value) ? "true" : "false",
                                (_value) ? 4u : 5u);
    }

    return;
}

/*
d_cli_json_null
  d_internal_cli_json_value's check, then the literal.
*/
void
d_cli_json_null(
    struct dj_cli_json* _json
)
{
    // a value wanted here
    if (d_internal_cli_json_value(_json))
    {
        d_internal_cli_json_put(_json,
                                "null",
                                4u);
    }

    return;
}

/*
d_cli_json_finish
  The final newline, once every container is closed and a value written.
*/
int
d_cli_json_finish(
    struct dj_cli_json* _json
)
{
    // parameter validation
    if (_json == NULL)
    {
        return D_ARG_ERROR_BAD_ARGUMENT;
    }

    // something left open, or no value at all
    if ( (_json->status == D_ARG_OK) &&
         ( (_json->depth != 0u)  ||
           (_json->named)        ||
           (_json->count[0] == 0u) ) )
    {
        _json->status = D_ARG_ERROR_BAD_ARGUMENT;
    }

    d_internal_cli_json_put(_json,
                            "\n",
                            1u);

    return _json->status;
}


//==============================================================================
// 2.  A COMMAND
//==============================================================================

/**
 * @brief Writes a member and its text, leaving it out where there is none.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _name  the member's name.
 * @param[in]     _text  the text; or NULL for none.
 */
static
void
d_internal_cli_help_text(
    struct dj_cli_json* _json,
    const char*         _name,
    const char*         _text
)
{
    // a member for a text there is; none for a null or empty one
    if ( (_text != NULL) &&
         (_text[0] != '\0') )
    {
        d_cli_json_member(_json,
                          _name);
        d_cli_json_string(_json,
                          _text);
    }

    return;
}

/**
 * @brief Tells whether help shows an option.
 *
 * @param[in] _option  the option; or NULL.
 * @return true for an option not in the group named "".
 */
static
bool
d_internal_cli_help_shown_option(
    const struct dj_arg_option* _option
)
{
    return ( (_option != NULL) &&
             ( (_option->group == NULL) ||
               (_option->group[0] != '\0') ) );
}

/**
 * @brief Tells whether help shows a subcommand.
 *
 * @param[in] _command  the subcommand.
 * @return true for one that is not an option group, not in the group named "",
 *         and not disabled.
 */
static
bool
d_internal_cli_help_shown_command(
    const struct dj_arg_command* _command
)
{
    return ( (!d_arg_command_is_option_group(_command))  &&
             ( (_command->group == NULL) ||
               (_command->group[0] != '\0') )            &&
             (!d_arg_command_has_flag(_command,
                                      D_ARG_COMMAND_DISABLED)) );
}

/**
 * @brief Counts a choice, as a visit over an option's choices.
 *
 * @param[in]     _choice   the choice.
 * @param[in,out] _context  the count, a size_t.
 * @return D_ARG_OK: it never stops the visit.
 */
static
int
d_internal_cli_help_counted(
    struct dj_pack_text _choice,
    void*               _context
)
{
    (void)_choice;
    ++*(size_t*)_context;

    return D_ARG_OK;
}

/**
 * @brief Writes a choice as a JSON string, as a visit over an option's choices.
 *
 * @param[in]     _choice   the choice.
 * @param[in,out] _context  the writer.
 * @return D_ARG_OK: it never stops the visit.
 */
static
int
d_internal_cli_help_listed(
    struct dj_pack_text _choice,
    void*               _context
)
{
    d_cli_json_text((struct dj_cli_json*)_context,
                    _choice.data,
                    _choice.length);

    return D_ARG_OK;
}

/**
 * @brief Writes `choices`: the values an option's validators list, where they
 *        list any.
 *
 * @param[in,out] _json    the writer.
 * @param[in]     _option  the option.
 */
static
void
d_internal_cli_help_choices(
    struct dj_cli_json*         _json,
    const struct dj_arg_option* _option
)
{
    size_t count = 0u;

    // the choices, counted
    for (size_t i = 0u; i < _option->validators.count; ++i)
    {
        (void)d_arg_validator_each_choice(&_option->validators.items[i],
                                          d_internal_cli_help_counted,
                                          &count);
    }

    // no validator lists any
    if (count == 0u)
    {
        return;
    }

    d_cli_json_member(_json,
                      "choices");
    d_cli_json_array(_json);

    // then listed
    for (size_t i = 0u; i < _option->validators.count; ++i)
    {
        (void)d_arg_validator_each_choice(&_option->validators.items[i],
                                          d_internal_cli_help_listed,
                                          _json);
    }

    d_cli_json_end(_json);

    return;
}

/**
 * @brief Writes the value an option takes, as help shows it.
 *
 * @param[in,out] _json    the writer.
 * @param[in]     _option  the option.
 *
 * Its placeholder, `value`; and `optional` where a flag's long name may take
 * one after `=`.
 */
static
void
d_internal_cli_help_value(
    struct dj_cli_json*         _json,
    const struct dj_arg_option* _option
)
{
    bool optional = false;

    // a flag whose long name takes a value after '=' other than false
    for (size_t i = 0u;
         ( (_option->expected_max == 0)     &&
           (_option->type_name != NULL)     &&
           (_option->type_name[0] != '\0')  &&
           (i < _option->flag_values.count) );
         ++i)
    {
        optional = ( (optional) ||
                     (strcmp(_option->flag_values.items[i],
                             "false") != 0) );
    }

    const char* const placeholder = ( (_option->type_name != NULL) &&
                                      (_option->type_name[0] != '\0') )
                                    ? _option->type_name
                                    : "VALUE";

    // an option that takes a value, or a flag that may
    if ( (_option->expected_max != 0) ||
         (optional) )
    {
        d_cli_json_member(_json,
                          "value");
        d_cli_json_string(_json,
                          placeholder);
    }

    // a flag that may
    if (optional)
    {
        d_cli_json_member(_json,
                          "optional");
        d_cli_json_bool(_json,
                        true);
    }

    return;
}

/**
 * @brief Tells whether an option is one every program on the kit has
 *        (GRAMMAR.html, section 6).
 *
 * @param[in] _program  the program.
 * @param[in] _option   the option.
 * @return true for a command's help, the version, -q, -v or --color.
 */
static
bool
d_internal_cli_help_standard(
    const struct dj_cli_program* _program,
    const struct dj_arg_option*  _option
)
{
    const struct dj_arg_command* const holder = _option->parent;

    return ( ( (holder != NULL) &&
               ( (_option == holder->help)      ||
                 (_option == holder->help_all)  ||
                 (_option == holder->version) ) )  ||
             (_option == _program->quiet)          ||
             (_option == _program->verbose)        ||
             (_option == _program->colour_option)  ||
             (_option == _program->colour_alias) );
}

/**
 * @brief Writes an option's object.
 *
 * @param[in,out] _json     the writer.
 * @param[in]     _program  the program.
 * @param[in]     _option   the option.
 * @param[in]     _group    the heading help shows it under, where the option
 *                          names none of its own; or NULL.
 *
 * Its names, as typed; its value; what help says of it; its heading, default,
 * variable and choices, where it has them; whether it is required, and
 * whether it is one every program has.
 */
static
void
d_internal_cli_help_option(
    struct dj_cli_json*          _json,
    const struct dj_cli_program* _program,
    const struct dj_arg_option*  _option,
    const char*                  _group
)
{
    d_cli_json_object(_json);
    d_cli_json_member(_json,
                      "names");
    d_cli_json_array(_json);

    char name[128] = {0};

    // each short name, after '-'
    for (size_t i = 0u; i < _option->short_names.count; ++i)
    {
        (void)snprintf(name,
                       sizeof(name),
                       "-%s",
                       _option->short_names.items[i]);
        d_cli_json_string(_json,
                          name);
    }

    // each long name, after "--"
    for (size_t i = 0u; i < _option->long_names.count; ++i)
    {
        (void)snprintf(name,
                       sizeof(name),
                       "--%s",
                       _option->long_names.items[i]);
        d_cli_json_string(_json,
                          name);
    }

    d_cli_json_end(_json);
    d_internal_cli_help_value(_json,
                              _option);
    d_internal_cli_help_text(_json,
                             "summary",
                             _option->description);
    d_internal_cli_help_text(_json,
                             "group",
                             (_option->group != NULL) ? _option->group
                                                      : _group);
    d_internal_cli_help_text(_json,
                             "default",
                             _option->default_text);
    d_internal_cli_help_text(_json,
                             "env",
                             _option->env_name);
    d_internal_cli_help_choices(_json,
                                _option);
    d_cli_json_member(_json,
                      "required");
    d_cli_json_bool(_json,
                    ((_option->flags & D_ARG_OPTION_REQUIRED) != 0u));
    d_cli_json_member(_json,
                      "standard");
    d_cli_json_bool(_json,
                    d_internal_cli_help_standard(_program,
                                                 _option));
    d_cli_json_end(_json);

    return;
}

/**
 * @brief Writes each option of a command's list that has a name and that help
 *        shows.
 *
 * @param[in,out] _json     the writer.
 * @param[in]     _program  the program.
 * @param[in]     _command  the command, or an option group.
 * @param[in]     _group    the heading its options are shown under; or NULL.
 */
static
void
d_internal_cli_help_options_of(
    struct dj_cli_json*          _json,
    const struct dj_cli_program* _program,
    const struct dj_arg_command* _command,
    const char*                  _group
)
{
    // each of the command's options
    for (size_t i = 0u; i < _command->options.count; ++i)
    {
        const struct dj_arg_option* const option = _command->options.items[i];

        // a named option help shows
        if ( (d_arg_option_is_nonpositional(option)) &&
             (d_internal_cli_help_shown_option(option)) )
        {
            d_internal_cli_help_option(_json,
                                       _program,
                                       option,
                                       _group);
        }
    }

    return;
}

/**
 * @brief Writes `options`: a command's own, then each option group's, under its
 *        name.
 *
 * @param[in,out] _json     the writer.
 * @param[in]     _program  the program.
 * @param[in]     _command  the command.
 */
static
void
d_internal_cli_help_options(
    struct dj_cli_json*          _json,
    const struct dj_cli_program* _program,
    const struct dj_arg_command* _command
)
{
    d_cli_json_member(_json,
                      "options");
    d_cli_json_array(_json);
    d_internal_cli_help_options_of(_json,
                                   _program,
                                   _command,
                                   NULL);

    // each option group, after the command's own options
    for (size_t i = 0u; i < _command->subcommands.count; ++i)
    {
        const struct dj_arg_command* const group =
            _command->subcommands.items[i];

        // an option group, enabled, its options under its heading
        if ( (d_arg_command_is_option_group(group)) &&
             (!d_arg_command_has_flag(group,
                                      D_ARG_COMMAND_DISABLED)) )
        {
            d_internal_cli_help_options_of(_json,
                                           _program,
                                           group,
                                           d_arg_command_group(group));
        }
    }

    d_cli_json_end(_json);

    return;
}

/**
 * @brief Writes `arguments`: a command's positionals, in order.
 *
 * @param[in,out] _json     the writer.
 * @param[in]     _command  the command.
 *
 * Each its name, what help says of it, how many values it takes - `max` null
 * for no limit - whether it is required, its default and its choices.
 */
static
void
d_internal_cli_help_arguments(
    struct dj_cli_json*          _json,
    const struct dj_arg_command* _command
)
{
    d_cli_json_member(_json,
                      "arguments");
    d_cli_json_array(_json);

    // each of the command's options
    for (size_t i = 0u; i < _command->options.count; ++i)
    {
        const struct dj_arg_option* const option = _command->options.items[i];

        // only a positional help shows
        if ( (d_arg_option_is_nonpositional(option))  ||
             (!d_arg_option_is_positional(option))    ||
             (!d_internal_cli_help_shown_option(option)) )
        {
            continue;
        }

        d_cli_json_object(_json);
        d_internal_cli_help_text(_json,
                                 "name",
                                 option->positional_name);
        d_internal_cli_help_text(_json,
                                 "summary",
                                 option->description);
        d_cli_json_member(_json,
                          "min");
        d_cli_json_integer(_json,
                           d_arg_option_items_expected_min(option));
        d_cli_json_member(_json,
                          "max");

        const int most = d_arg_option_items_expected_max(option);

        // no most: null
        if (most >= (int)D_ARG_EXPECTED_UNLIMITED)
        {
            d_cli_json_null(_json);
        }
        else
        {
            d_cli_json_integer(_json,
                               most);
        }

        d_cli_json_member(_json,
                          "required");
        d_cli_json_bool(_json,
                        ((option->flags & D_ARG_OPTION_REQUIRED) != 0u));
        d_internal_cli_help_text(_json,
                                 "default",
                                 option->default_text);
        d_internal_cli_help_choices(_json,
                                    option);
        d_cli_json_end(_json);
    }

    d_cli_json_end(_json);

    return;
}

/**
 * @brief Writes a command's object, and its subcommands', down.
 *
 * @param[in,out] _json     the writer.
 * @param[in]     _program  the program.
 * @param[in]     _command  the command.
 *
 * Its name, its path from the program, what help says of it, its aliases; its
 * options, arguments and subcommands, these described the same way.
 */
static
void
d_internal_cli_help_command(
    struct dj_cli_json*          _json,
    const struct dj_cli_program* _program,
    const struct dj_arg_command* _command
)
{
    d_cli_json_object(_json);
    d_internal_cli_help_text(_json,
                             "name",
                             _command->name);

    struct dj_arg_buffer path = D_ARG_BUFFER_INIT;

    // its path from the program; no room fails the writer
    if (d_cli_command_path(_command,
                           &path) == D_ARG_OK)
    {
        d_internal_cli_help_text(_json,
                                 "path",
                                 path.data);
    }
    else if (_json->status == D_ARG_OK)
    {
        _json->status = D_ARG_ERROR_OUT_OF_MEMORY;
    }

    d_arg_buffer_release(&path);
    d_internal_cli_help_text(_json,
                             "summary",
                             _command->description);
    d_internal_cli_help_text(_json,
                             "usage",
                             _command->usage);
    d_internal_cli_help_text(_json,
                             "footer",
                             _command->footer);

    // aliases, where it has any
    if (_command->aliases.count > 0u)
    {
        d_cli_json_member(_json,
                          "aliases");
        d_cli_json_array(_json);

        // each alias
        for (size_t i = 0u; i < _command->aliases.count; ++i)
        {
            d_cli_json_string(_json,
                              _command->aliases.items[i]);
        }

        d_cli_json_end(_json);
    }

    d_internal_cli_help_options(_json,
                                _program,
                                _command);
    d_internal_cli_help_arguments(_json,
                                  _command);
    d_cli_json_member(_json,
                      "commands");
    d_cli_json_array(_json);

    // each subcommand
    for (size_t i = 0u; i < _command->subcommands.count; ++i)
    {
        // one help shows
        if (d_internal_cli_help_shown_command(_command->subcommands.items[i]))
        {
            d_internal_cli_help_command(_json,
                                        _program,
                                        _command->subcommands.items[i]);
        }
    }

    d_cli_json_end(_json);
    d_cli_json_end(_json);

    return;
}


//==============================================================================
// 3.  THE SETTINGS AND THE ENVIRONMENT
//==============================================================================

// D_INTERNAL_CLI_HELP_ROOM
//   constant: the room for a prefix or a variable's name; a longer one is
// cut short.
#define D_INTERNAL_CLI_HELP_ROOM 256u

/**
 * @brief Writes the program's own prefix, as the kit reads the environment
 *        under it (cli_settings.c).
 *
 * @param[in]  _name      the program's name.
 * @param[out] _buffer    receives the prefix.
 * @param[in]  _capacity  the buffer's size.
 *
 * Its name upper-cased, each '-' an '_', and an '_' after it; empty when it
 * does not fit, or is the shared one.
 */
static
void
d_internal_cli_help_prefix(
    const char* _name,
    char*       _buffer,
    size_t      _capacity
)
{
    size_t at = 0u;

    // the name upper-cased, while the room holds it
    for (const char* each = (_name != NULL) ? _name : "";
         ( (*each != '\0') &&
           ((at + 2u) < _capacity) );
         ++each)
    {
        _buffer[at++] = ( (*each >= 'a') &&
                          (*each <= 'z') )
                        ? (char)(*each - 'a' + 'A')
                        : (*each == '-') ? '_' : *each;
    }

    _buffer[at++] = '_';
    _buffer[at]   = '\0';

    // no name, a name cut short, or the shared prefix: none
    if ( (_name == NULL)             ||
         (at != strlen(_name) + 1u)  ||
         (strcmp(_buffer,
                 "DJINTERP_") == 0) )
    {
        _buffer[0] = '\0';
    }

    return;
}

#if RE_STD_HAS_INT64

/**
 * @brief Writes a setting's variable under a prefix.
 *
 * @param[in]  _prefix    the prefix.
 * @param[in]  _djin      the setting's djin; or NULL for the root.
 * @param[in]  _name      the setting's name.
 * @param[out] _buffer    receives the variable.
 * @param[in]  _capacity  the buffer's size.
 *
 * The prefix, then the setting's full name upper-cased, each '.' an '_', as the
 * registry's import reads it.
 */
static
void
d_internal_cli_help_variable(
    const char* _prefix,
    const char* _djin,
    const char* _name,
    char*       _buffer,
    size_t      _capacity
)
{
    const int    size = (_djin != NULL)
                        ? snprintf(_buffer,
                                   _capacity,
                                   "%s%s_%s",
                                   _prefix,
                                   _djin,
                                   _name)
                        : snprintf(_buffer,
                                   _capacity,
                                   "%s%s",
                                   _prefix,
                                   _name);
    const size_t end  = ( (size > 0) &&
                          ((size_t)size < _capacity) )
                        ? (size_t)size
                        : 0u;

    // the name after the prefix upper-cased, each '.' an '_'
    for (size_t at = strlen(_prefix); at < end; ++at)
    {
        _buffer[at] = ( (_buffer[at] >= 'a') &&
                        (_buffer[at] <= 'z') )
                      ? (char)(_buffer[at] - 'a' + 'A')
                      : (_buffer[at] == '.') ? '_' : _buffer[at];
    }

    _buffer[end] = '\0';

    return;
}

/**
 * @brief Finds the name a value has among a row's names.
 *
 * @param[in] _row    the row.
 * @param[in] _value  the value.
 * @return the name; NULL for none.
 */
static
const char*
d_internal_cli_help_name_of(
    const struct dj_option_env_var* _row,
    int64_t                         _value
)
{
    // each name the row gives a value
    for (uint32_t i = 0u; i < _row->name_count; ++i)
    {
        // the value's
        if (_row->names[i].value == _value)
        {
            return _row->names[i].name;
        }
    }

    return NULL;
}

/**
 * @brief Writes flags as names.
 *
 * @param[in,out] _json   the writer.
 * @param[in]     _row    the row, a flag set.
 * @param[in]     _whole  the name the whole value has, `all` or `none`, say; or
 *                        NULL.
 *
 * The whole value's name, where it has one, and otherwise the names of each
 * single bit it sets.
 */
static
void
d_internal_cli_help_flags(
    struct dj_cli_json*             _json,
    const struct dj_option_env_var* _row,
    const char*                     _whole
)
{
    d_cli_json_array(_json);

    // the whole value's own name
    if (_whole != NULL)
    {
        d_cli_json_string(_json,
                          _whole);
    }

    // else each name of a single bit the value sets
    for (uint32_t i = 0u;
         ( (_whole == NULL) &&
           (i < _row->name_count) );
         ++i)
    {
        const int64_t bit = _row->names[i].value;

        // a single bit, set
        if ( (bit > 0)                 &&
             ((bit & (bit - 1)) == 0)  &&
             ((_row->integer & bit) == bit) )
        {
            d_cli_json_string(_json,
                              _row->names[i].name);
        }
    }

    d_cli_json_end(_json);

    return;
}

/**
 * @brief Writes `default`, as the kind holds it.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _row   the setting.
 *
 * A truth value, a number, text or null; a choice by its name; flags by their
 * names.
 */
static
void
d_internal_cli_help_default(
    struct dj_cli_json*             _json,
    const struct dj_option_env_var* _row
)
{
    const char* const name = d_internal_cli_help_name_of(_row,
                                                         _row->integer);

    d_cli_json_member(_json,
                      "default");

    switch (_row->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            d_cli_json_bool(_json,
                            (_row->integer != 0));
            break;
        case D_OPTION_ENV_KIND_REAL:
            d_cli_json_real(_json,
                            _row->real);
            break;
        case D_OPTION_ENV_KIND_TEXT:
            d_cli_json_string(_json,
                              _row->text);
            break;
        case D_OPTION_ENV_KIND_CHOICE:
            // a choice by its name, else as its integer
            if (name != NULL)
            {
                d_cli_json_string(_json,
                                  name);
            }
            else
            {
                d_cli_json_integer(_json,
                                   _row->integer);
            }

            break;
        case D_OPTION_ENV_KIND_FLAGS:
            d_internal_cli_help_flags(_json,
                                      _row,
                                      name);
            break;
        default:
            d_cli_json_integer(_json,
                               _row->integer);
            break;
    }

    return;
}

/**
 * @brief Writes a setting's names.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _row   the setting.
 *
 * `choices`, a choice's or flags' names; `names`, an int's named values, each a
 * name and a value; `unbuilt`, the names ruled but not built.
 */
static
void
d_internal_cli_help_names(
    struct dj_cli_json*             _json,
    const struct dj_option_env_var* _row
)
{
    const bool listed = ( (_row->kind == D_OPTION_ENV_KIND_CHOICE) ||
                          (_row->kind == D_OPTION_ENV_KIND_FLAGS) );

    // the names the row gives its values, where it gives any
    if (_row->name_count > 0u)
    {
        d_cli_json_member(_json,
                          (listed) ? "choices" : "names");
        d_cli_json_array(_json);

        // each name
        for (uint32_t i = 0u; i < _row->name_count; ++i)
        {
            // a choice's or flags' names alone; else each with its value
            if (listed)
            {
                d_cli_json_string(_json,
                                  _row->names[i].name);
                continue;
            }

            d_cli_json_object(_json);
            d_cli_json_member(_json,
                              "name");
            d_cli_json_string(_json,
                              _row->names[i].name);
            d_cli_json_member(_json,
                              "value");
            d_cli_json_integer(_json,
                               _row->names[i].value);
            d_cli_json_end(_json);
        }

        d_cli_json_end(_json);
    }

    // the values this build leaves out, where there are any
    if (_row->unbuilt_count > 0u)
    {
        d_cli_json_member(_json,
                          "unbuilt");
        d_cli_json_array(_json);

        // each one
        for (uint32_t i = 0u; i < _row->unbuilt_count; ++i)
        {
            d_cli_json_string(_json,
                              _row->unbuilt[i].name);
        }

        d_cli_json_end(_json);
    }

    return;
}

/**
 * @brief Writes `refuses` and `env`: the sources a setting refuses, and the
 *        variables it is read from.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _row   the setting.
 * @param[in]     _djin  its djin; or NULL for the root.
 * @param[in]     _own   the program's own prefix; empty for none.
 *
 * `refuses` by name; `env`, the shared prefix's variable, then the program's,
 * unless the setting refuses the environment.
 */
static
void
d_internal_cli_help_sources(
    struct dj_cli_json*             _json,
    const struct dj_option_env_var* _row,
    const char*                     _djin,
    const char*                     _own
)
{
    // the sources it refuses, where it refuses any
    if (_row->refused != 0u)
    {
        d_cli_json_member(_json,
                          "refuses");
        d_cli_json_array(_json);

        // each source, in order
        for (int32_t source = (int32_t)D_OPTION_ENV_SOURCE_DEFAULT;
             source <= (int32_t)D_OPTION_ENV_SOURCE_OVERRIDE;
             ++source)
        {
            // one it refuses
            if ((_row->refused & D_OPTION_ENV_REFUSES(source)) != 0u)
            {
                d_cli_json_string(_json,
                                  d_option_env_source_name(source));
            }
        }

        d_cli_json_end(_json);
    }

    // no variable for a setting the environment cannot set
    if ((_row->refused &
         D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_ENVIRONMENT)) != 0u)
    {
        return;
    }

    d_cli_json_member(_json,
                      "env");
    d_cli_json_array(_json);

    char variable[D_INTERNAL_CLI_HELP_ROOM] = {0};

    d_internal_cli_help_variable("DJINTERP_",
                                 _djin,
                                 _row->name,
                                 variable,
                                 sizeof(variable));
    d_cli_json_string(_json,
                      variable);

    // and under the program's own prefix, where it has one
    if (_own[0] != '\0')
    {
        d_internal_cli_help_variable(_own,
                                     _djin,
                                     _row->name,
                                     variable,
                                     sizeof(variable));
        d_cli_json_string(_json,
                          variable);
    }

    d_cli_json_end(_json);

    return;
}

/**
 * @brief Writes a setting's object.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _row   the setting.
 * @param[in]     _djin  its djin; or NULL for the root.
 * @param[in]     _own   the program's own prefix; empty for none.
 *
 * Its full name, its djin (none on the root), its kind, default and knob, what
 * it is for, its older name; its names, range and sources.
 */
static
void
d_internal_cli_help_setting(
    struct dj_cli_json*             _json,
    const struct dj_option_env_var* _row,
    const char*                     _djin,
    const char*                     _own
)
{
    char name[D_INTERNAL_CLI_HELP_ROOM] = {0};

    (void)snprintf(name,
                   sizeof(name),
                   (_djin != NULL) ? "%s.%s" : "%s%s",
                   (_djin != NULL) ? _djin : "",
                   _row->name);
    d_cli_json_object(_json);
    d_cli_json_member(_json,
                      "name");
    d_cli_json_string(_json,
                      name);
    d_internal_cli_help_text(_json,
                             "djin",
                             _djin);
    d_cli_json_member(_json,
                      "kind");
    d_cli_json_string(_json,
                      d_option_env_kind_name(_row->kind));
    d_internal_cli_help_default(_json,
                                _row);
    d_internal_cli_help_text(_json,
                             "knob",
                             _row->knob);
    d_internal_cli_help_text(_json,
                             "summary",
                             _row->help);
    d_internal_cli_help_text(_json,
                             "alias",
                             _row->alias);
    d_internal_cli_help_names(_json,
                              _row);

    // an int's minimum, where it has one
    if ( (_row->kind == D_OPTION_ENV_KIND_INT) &&
         (_row->minimum != INT64_MIN) )
    {
        d_cli_json_member(_json,
                          "min");
        d_cli_json_integer(_json,
                           _row->minimum);
    }

    // an int's maximum, where it has one
    if ( (_row->kind == D_OPTION_ENV_KIND_INT) &&
         (_row->maximum != INT64_MAX) )
    {
        d_cli_json_member(_json,
                          "max");
        d_cli_json_integer(_json,
                           _row->maximum);
    }

    d_internal_cli_help_sources(_json,
                                _row,
                                _djin,
                                _own);
    d_cli_json_end(_json);

    return;
}

/**
 * @brief Writes each setting the program reads: the root's first, then each
 *        djin's, in the order the registry lists them.
 *
 * @param[in,out] _json  the writer, inside `settings`'s array.
 * @param[in]     _own   the program's own prefix; empty for none.
 */
static
void
d_internal_cli_help_each_setting(
    struct dj_cli_json* _json,
    const char*         _own
)
{
    struct dj_option_env_registry* const registry = d_option_env_registry();
    const struct dj_option_env* const    root     =
        d_option_env_registry_frame(registry);
    const uint32_t                       count    =
        d_option_env_registry_count(registry);

    // each of the root's settings
    for (uint32_t k = 0u;
         ( (root != NULL) &&
           (k < root->var_count) );
         ++k)
    {
        d_internal_cli_help_setting(_json,
                                    root->vars[k],
                                    NULL,
                                    _own);
    }

    // then each djin's frame
    for (uint32_t i = 0u; i < count; ++i)
    {
        const struct dj_option_env* const frame =
            d_option_env_registry_at(registry,
                                     i);

        // each of its settings
        for (uint32_t k = 0u;
             ( (frame != NULL)        &&
               (frame->name != NULL)  &&
               (k < frame->var_count) );
             ++k)
        {
            d_internal_cli_help_setting(_json,
                                        frame->vars[k],
                                        frame->name,
                                        _own);
        }
    }

    return;
}

#else

/**
 * @brief Writes no setting: there is no option core.
 *
 * @param[in,out] _json  unused.
 * @param[in]     _own   unused.
 */
static
void
d_internal_cli_help_each_setting(
    struct dj_cli_json* _json,
    const char*         _own
)
{
    (void)_json;
    (void)_own;

    return;
}

#endif  // RE_STD_HAS_INT64

/**
 * @brief Writes `settings`: every one the program reads.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _own   the program's own prefix; empty for none.
 *
 * The root's first, then each djin's, in the order the registry lists them;
 * none without the option core.
 */
static
void
d_internal_cli_help_settings(
    struct dj_cli_json* _json,
    const char*         _own
)
{
    d_cli_json_member(_json,
                      "settings");
    d_cli_json_array(_json);
    d_internal_cli_help_each_setting(_json,
                                     _own);
    d_cli_json_end(_json);

    return;
}

// dj_internal_cli_help_read
//   constant: the variables the kit reads besides the settings', each with
// the system it is read on, NULL for every one, and what it does.
static const struct
{
    const char* name;
    const char* system;
    const char* summary;
} dj_internal_cli_help_read[] =
{
    { "NO_COLOR", NULL,
      "set and not empty: no colour, unless --color=always asks for it" },
    { "TERM", NULL,
      "dumb: no colour, unless --color=always asks for it" },
    { "COLUMNS", NULL,
      "the width help is wrapped to where the terminal does not say, from "
      "1 to 10000" },
    { "XDG_CONFIG_HOME", "posix",
      "an absolute path: the settings file is djinterp/settings under it" },
    { "HOME", "posix",
      "where XDG_CONFIG_HOME is not one: the settings file is "
      ".config/djinterp/settings under it" },
    { "APPDATA", "windows",
      "the settings file is djinterp\\settings under it" },
    { "PATH", "posix",
      "where the program's own file is looked for when it was run by name, "
      "so that its modules are found beside it" }
};

/**
 * @brief Writes `variables`: each setting's, with the setting it sets, and the
 *        kit's own, with what each does.
 *
 * @param[in,out] _json  the writer.
 */
static
void
d_internal_cli_help_variables(
    struct dj_cli_json* _json
)
{
    d_cli_json_member(_json,
                      "variables");
    d_cli_json_array(_json);

    // each variable the kit reads
    for (size_t i = 0u;
         i < sizeof(dj_internal_cli_help_read) /
             sizeof(dj_internal_cli_help_read[0]);
         ++i)
    {
        d_cli_json_object(_json);
        d_cli_json_member(_json,
                          "name");
        d_cli_json_string(_json,
                          dj_internal_cli_help_read[i].name);
        d_internal_cli_help_text(_json,
                                 "system",
                                 dj_internal_cli_help_read[i].system);
        d_cli_json_member(_json,
                          "summary");
        d_cli_json_string(_json,
                          dj_internal_cli_help_read[i].summary);
        d_cli_json_end(_json);
    }

    d_cli_json_end(_json);

    return;
}


//==============================================================================
// 4.  THE DESCRIPTION
//==============================================================================

/**
 * @brief Writes `prefixes` and `exit_statuses`.
 *
 * @param[in,out] _json  the writer.
 * @param[in]     _own   the program's own prefix; empty for none.
 *
 * `prefixes`, the shared one and the program's own; `exit_statuses`, what each
 * status means, as the root's help says it.
 */
static
void
d_internal_cli_help_tail(
    struct dj_cli_json* _json,
    const char*         _own
)
{
    d_cli_json_member(_json,
                      "prefixes");
    d_cli_json_array(_json);
    d_cli_json_string(_json,
                      "DJINTERP_");

    // the program's own prefix, where it has one
    if (_own[0] != '\0')
    {
        d_cli_json_string(_json,
                          _own);
    }

    d_cli_json_end(_json);
    d_cli_json_member(_json,
                      "exit_statuses");
    d_cli_json_array(_json);

    // each exit status and what it means
    for (size_t i = 0u; i < D_CLI_INTERNAL_EXIT_MEANINGS; ++i)
    {
        d_cli_json_object(_json);
        d_cli_json_member(_json,
                          "status");
        d_cli_json_integer(_json,
                           (int64_t)i);
        d_cli_json_member(_json,
                          "meaning");
        d_cli_json_string(_json,
                          dj_cli_internal_exit_meanings[i]);
        d_cli_json_end(_json);
    }

    d_cli_json_end(_json);

    return;
}

/*
d_cli_help_json
  The kit's members, then the program's, from its hook.
*/
int
d_cli_help_json(
    const struct dj_cli_program* _program,
    const struct dj_arg_command* _command,
    struct dj_arg_buffer*        _out
)
{
    // parameter validation
    if ( (_program == NULL)          ||
         (_program->parser == NULL)  ||
         (_out == NULL) )
    {
        return D_ARG_ERROR_BAD_ARGUMENT;
    }

    char own[D_INTERNAL_CLI_HELP_ROOM] = {0};

    d_internal_cli_help_prefix(_program->name,
                               own,
                               sizeof(own));

    struct dj_cli_json json = {0};

    d_cli_json_init(&json,
                    _out);
    d_cli_json_object(&json);
    d_cli_json_member(&json,
                      "format");
    d_cli_json_string(&json,
                      D_CLI_HELP_SHAPE);
    d_cli_json_member(&json,
                      "program");
    d_cli_json_string(&json,
                      _program->name);
    d_cli_json_member(&json,
                      "version");
    d_cli_json_string(&json,
                      _program->version);
    d_cli_json_member(&json,
                      "command");
    d_internal_cli_help_command(&json,
                                _program,
                                (_command != NULL)
                                ? _command
                                : &_program->parser->command);
    d_internal_cli_help_settings(&json,
                                 own);
    d_internal_cli_help_variables(&json);
    d_internal_cli_help_tail(&json,
                             own);

    // the program's own members, a failure of its ending the description
    if ( (_program->help_json != NULL) &&
         (json.status == D_ARG_OK) )
    {
        const int status = _program->help_json(_program->help_json_context,
                                               _program,
                                               &json);

        json.status = ( (status != D_ARG_OK) &&
                        (json.status == D_ARG_OK) ) ? status : json.status;
    }

    d_cli_json_end(&json);

    return d_cli_json_finish(&json);
}

/*
d_cli_program_set_help_json
  Kept on the program, for its next description.
*/
void
d_cli_program_set_help_json(
    struct dj_cli_program* _program,
    dj_cli_help_json_fn    _hook,
    void*                  _context
)
{
    // parameter validation
    if (_program == NULL)
    {
        return;
    }

    _program->help_json         = _hook;
    _program->help_json_context = (_hook != NULL) ? _context : NULL;

    return;
}
