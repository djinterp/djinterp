/*******************************************************************************
* djinterp [interp]                                                       djin.c
*
*   Djins (djin.h): their records checked, kept in a program's set, their
* settings' frames registered in the program's registry, and the set and a
* djin written out as text for the program's `list` and `describe`.
*   A command's blocks are checked as its record is: a raw block needs the
* function that finds its end, and no other kind has one. A text default is
* written in double quotes with a settings file's escapes, as `get` writes
* the value in force, so that a line break in one keeps its row on its line.
*   Nothing here allocates. The set lives in the caller's room, and the text
* goes straight to the caller's sink, a column at a time, so a writer needs
* only the widths it measures first.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/interp/c/djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/interp/c/djin.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stdio.h>    // snprintf
#include <string.h>   // memcmp, memcpy, strchr, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, int64_t,
                                                          // uint32_t,
                                                          // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


// D_INTERNAL_DJIN_DEFAULT_ROOM
//   constant: the most of a default's text a description shows, with its
// NUL; a longer one ends in "...".
#define D_INTERNAL_DJIN_DEFAULT_ROOM 96u

// D_INTERNAL_DJIN_NAME_ROOM
//   constant: the most of a setting's full name a description shows, with
// its NUL; a longer one ends in "...".
#define D_INTERNAL_DJIN_NAME_ROOM    128u

// dj_internal_djin_status_names
//   constant: the statuses' names, by value.
static const char* const dj_internal_djin_status_names[] =
{
    "ok", "invalid", "duplicate", "reserved", "full", "settings"
};


//==============================================================================
// 1.  CHECKING A RECORD
//==============================================================================

/**
 * @brief Tells whether a text is a name of a kind: a lowercase letter followed
 *        by lowercase letters, digits and the kind's one other character.
 *
 * @param[in] _text   the text; or null.
 * @param[in] _extra  the other character the kind takes: '_' for a djin's name,
 *                    an identifier, and '-' for a command's.
 * @return true when the text is such a name; false for null or empty text, or
 *         any other character.
 */
static
bool
d_internal_djin_is_word(
    const char* _text,
    char        _extra
)
{
    // a lowercase letter first
    if ( (!_text)          ||
         (_text[0] < 'a')  ||
         (_text[0] > 'z') )
    {
        return false;
    }

    // then letters, digits and the extra character
    for (const char* at = _text + 1; *at; ++at)
    {
        // anything else
        if ( (!( (*at >= 'a') &&
                 (*at <= 'z') ))  &&
             (!( (*at >= '0') &&
                 (*at <= '9') ))  &&
             (*at != _extra) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Tells whether a text is one line: present, not empty, and without a
 *        line break.
 *
 * @param[in] _text  the text; or null.
 * @return true for one line of text.
 */
static
bool
d_internal_djin_is_line(
    const char* _text
)
{
    return ( (_text)             &&
             (_text[0] != '\0')  &&
             (!strchr(_text,
                      '\n'))     &&
             (!strchr(_text,
                      '\r')) );
}

/**
 * @brief Tells whether a command's blocks are in shape: none, or a block of
 *        the language, without a `block_end`; or a raw block, with one.
 *
 * @param[in] _command  the command, not null.
 * @return true when its `block` is a dj_djin_block_kind, and its `block_end`
 *         is set for a raw block and for no other kind.
 */
static
bool
d_internal_djin_blocks_valid(
    const struct dj_djin_command* _command
)
{
    switch (_command->block)
    {
        case D_DJIN_BLOCK_NONE:
        case D_DJIN_BLOCK_LANGUAGE:
            return (_command->block_end == NULL);

        case D_DJIN_BLOCK_RAW:
            return (_command->block_end != NULL);

        default:
            return false;
    }
}

/**
 * @brief Tells whether a djin's commands are in shape.
 *
 * @param[in] _djin  the djin, not null.
 * @return true when each command's record is as large as this build's, has a
 *         command name, a one-line summary and its blocks in shape, and no
 *         name comes twice.
 */
static
bool
d_internal_djin_commands_valid(
    const struct dj_djin* _djin
)
{
    // commands counted but not given
    if ( (_djin->command_count > 0) &&
         (!_djin->commands) )
    {
        return false;
    }

    // each command in shape
    for (size_t i = 0; i < _djin->command_count; ++i)
    {
        const struct dj_djin_command* const command = &_djin->commands[i];

        // its record, its name, its summary and its blocks
        if ( (command->size < (uint32_t)sizeof(struct dj_djin_command))  ||
             (!d_internal_djin_is_word(command->name,
                                       '-'))                             ||
             (!d_internal_djin_is_line(command->summary))                ||
             (!d_internal_djin_blocks_valid(command)) )
        {
            return false;
        }

        // and no name twice
        for (size_t j = 0; j < i; ++j)
        {
            // a name an earlier command has
            if (strcmp(_djin->commands[j].name,
                       command->name) == 0)
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Tells whether a djin's record is in shape.
 *
 * @param[in] _djin  the djin, not null.
 * @return true for this ABI and a record at least as large as this build's,
 *         with a name, a version, a one-line summary, commands in shape, and a
 *         settings frame, if any, named as the djin.
 */
static
bool
d_internal_djin_record_valid(
    const struct dj_djin* _djin
)
{
    return ( (_djin->abi == D_DJIN_ABI)                         &&
             (_djin->size >= (uint32_t)sizeof(struct dj_djin))  &&
             (d_internal_djin_is_word(_djin->name,
                                      '_'))                     &&
             (d_internal_djin_is_line(_djin->version))          &&
             (d_internal_djin_is_line(_djin->summary))          &&
             (d_internal_djin_commands_valid(_djin))            &&
             ( (!_djin->settings) ||
               ( (_djin->settings->name) &&
                 (strcmp(_djin->settings->name,
                         _djin->name) == 0) ) ) );
}

/**
 * @brief Tells whether a name is one of the program's own command names.
 *
 * @param[in] _reserved  the names, ending in a null; or null for none.
 * @param[in] _name      the name.
 * @return true when the name is among them.
 */
static
bool
d_internal_djin_is_reserved(
    const char* const* _reserved,
    const char*        _name
)
{
    // each name the program keeps
    for (const char* const* at = _reserved;
         ( (at) &&
           (*at) );
         ++at)
    {
        // this one
        if (strcmp(*at,
                   _name) == 0)
        {
            return true;
        }
    }

    return false;
}


//==============================================================================
// 2.  THE SET
//==============================================================================

/*
d_djin_set_init
  The set's fields from the arguments, its count at 0; nothing is allocated or
copied.
*/
int32_t
d_djin_set_init(
    struct dj_djin_set*            _set,
    const struct dj_djin**         _room,
    uint32_t                       _capacity,
    struct dj_option_env_registry* _registry,
    const char* const*             _reserved
)
{
    // parameter validation
    if ( (!_set) ||
         ( (!_room) &&
           (_capacity > 0) ) )
    {
        return D_DJIN_STATUS_INVALID;
    }

    _set->items    = _room;
    _set->capacity = _capacity;
    _set->count    = 0;
    _set->registry = _registry;
    _set->reserved = _reserved;

    return D_DJIN_STATUS_OK;
}

/**
 * @brief Registers a djin's frame in the set's registry, unless it is there
 *        already.
 *
 * @param[in,out] _set   the set, whose registry takes the frame.
 * @param[in]     _djin  the djin, its settings the frame; none is nothing to
                         register.
 * @return D_DJIN_STATUS_OK, also for a djin without settings or a frame already
 *         there; D_DJIN_STATUS_DUPLICATE where another frame of the djin's name
 *         is there; D_DJIN_STATUS_SETTINGS for a set without a registry, or
 *         where the registry refuses the frame.
 */
static
int32_t
d_internal_djin_register_settings(
    struct dj_djin_set*   _set,
    const struct dj_djin* _djin
)
{
    // a djin with no settings: nothing to register
    if (!_djin->settings)
    {
        return D_DJIN_STATUS_OK;
    }

    // a set with no registry has nowhere to register them
    if (!_set->registry)
    {
        return D_DJIN_STATUS_SETTINGS;
    }

    const struct dj_option_env* const present =
        d_option_env_registry_find(_set->registry,
                                   _djin->name,
                                   strlen(_djin->name));

    // a frame of the name there: this djin's, or another's
    if (present)
    {
        return (present == _djin->settings) ? D_DJIN_STATUS_OK
                                            : D_DJIN_STATUS_DUPLICATE;
    }

    const struct dj_option_result added =
        d_option_env_registry_add(_set->registry,
                                  _djin->settings);

    return (added.is_ok) ? D_DJIN_STATUS_OK
                         : D_DJIN_STATUS_SETTINGS;
}

/*
d_djin_register
  Checks, then registers the settings, then lists: the settings are the last
step that can fail, so a refused djin changes nothing.
*/
int32_t
d_djin_register(
    struct dj_djin_set*   _set,
    const struct dj_djin* _djin
)
{
    // parameter validation, and the record in shape
    if ( (!_set)   ||
         (!_djin)  ||
         (!d_internal_djin_record_valid(_djin)) )
    {
        return D_DJIN_STATUS_INVALID;
    }

    // a name the program keeps for its own commands
    if (d_internal_djin_is_reserved(_set->reserved,
                                    _djin->name))
    {
        return D_DJIN_STATUS_RESERVED;
    }

    // a name another djin has
    if (d_djin_set_find(_set,
                        _djin->name,
                        strlen(_djin->name)))
    {
        return D_DJIN_STATUS_DUPLICATE;
    }

    // no room
    if (_set->count >= _set->capacity)
    {
        return D_DJIN_STATUS_FULL;
    }

    const int32_t status = d_internal_djin_register_settings(_set,
                                                             _djin);

    // the settings refused
    if (status != D_DJIN_STATUS_OK)
    {
        return status;
    }

    _set->items[_set->count] = _djin;
    ++_set->count;

    return D_DJIN_STATUS_OK;
}

/*
d_djin_status_name
  A table by value.
*/
const char*
d_djin_status_name(
    int32_t _status
)
{
    // a status this module does not have
    if ( (_status < D_DJIN_STATUS_OK) ||
         (_status > D_DJIN_STATUS_SETTINGS) )
    {
        return "unknown";
    }

    return dj_internal_djin_status_names[_status];
}

/*
d_djin_set_count
  How many are registered; 0 for no set.
*/
uint32_t
d_djin_set_count(
    const struct dj_djin_set* _set
)
{
    return (_set) ? _set->count : 0u;
}

/*
d_djin_set_at
  The one at a place, or null.
*/
const struct dj_djin*
d_djin_set_at(
    const struct dj_djin_set* _set,
    uint32_t                  _index
)
{
    return ( (_set) &&
             (_index < _set->count) ) ? _set->items[_index]
                                      : NULL;
}

/**
 * @brief Tells whether a NUL-terminated name is the bytes at a place.
 *
 * @param[in] _known  the name, ending in a NUL.
 * @param[in] _name   the bytes, which need not end in a NUL.
 * @param[in] _size   how many bytes there are.
 * @return true when the name is exactly those bytes.
 */
static
bool
d_internal_djin_name_is(
    const char* _known,
    const char* _name,
    size_t      _size
)
{
    return ( (strlen(_known) == _size) &&
             (memcmp(_known,
                     _name,
                     _size) == 0) );
}

/*
d_djin_set_find
  The one of a name, by a walk: a program has a handful.
*/
const struct dj_djin*
d_djin_set_find(
    const struct dj_djin_set* _set,
    const char*               _name,
    size_t                    _size
)
{
    // parameter validation
    if ( (!_set) ||
         (!_name) )
    {
        return NULL;
    }

    // each djin, by its name
    for (uint32_t i = 0; i < _set->count; ++i)
    {
        // the one sought
        if (d_internal_djin_name_is(_set->items[i]->name,
                                    _name,
                                    _size))
        {
            return _set->items[i];
        }
    }

    return NULL;
}

/*
d_djin_command_find
  A djin's command of a name, by a walk.
*/
const struct dj_djin_command*
d_djin_command_find(
    const struct dj_djin* _djin,
    const char*           _name,
    size_t                _size
)
{
    // parameter validation
    if ( (!_djin) ||
         (!_name) )
    {
        return NULL;
    }

    // each command, by its name
    for (size_t i = 0; i < _djin->command_count; ++i)
    {
        // the one sought
        if (d_internal_djin_name_is(_djin->commands[i].name,
                                    _name,
                                    _size))
        {
            return &_djin->commands[i];
        }
    }

    return NULL;
}


//==============================================================================
// 3.  AS TEXT
//==============================================================================

/**
 * @brief Writes `_size` bytes to a sink.
 *
 * @param[in] _sink  the sink.
 * @param[in] _text  the bytes.
 * @param[in] _size  how many.
 * @return `true` if the sink took them all (d_sink_emit).
 */
static
bool
d_internal_djin_put(
    struct dj_pack_sink _sink,
    const char*         _text,
    size_t              _size
)
{
    return (d_sink_emit(_sink,
                        _text,
                        _size) == 1);
}

/**
 * @brief Writes a cell of a row: its text, then, unless it is the row's last,
 *        spaces to its column's width and the two between columns.
 *
 * @param[in] _sink     the sink.
 * @param[in] _text     the cell's text.
 * @param[in] _width    its column's width.
 * @param[in] _is_last  whether it is the row's last cell, which ends the line
                        instead of padding.
 * @return `true` if the sink took all of it.
 */
static
bool
d_internal_djin_cell(
    struct dj_pack_sink _sink,
    const char*         _text,
    size_t              _width,
    bool                _is_last
)
{
    static const char SPACES[] = "                ";
    const size_t      length   = strlen(_text);

    // the text
    if (!d_internal_djin_put(_sink,
                             _text,
                             length))
    {
        return false;
    }

    // the row's last cell ends its line
    if (_is_last)
    {
        return d_internal_djin_put(_sink,
                                   "\n",
                                   1);
    }

    size_t pad = (_width > length) ? (_width - length) : 0;

    // the padding, a run of spaces at a time
    for (pad += 2; pad > 0; )
    {
        const size_t step = (pad < sizeof(SPACES) - 1) ? pad
                                                       : sizeof(SPACES) - 1;

        // the sink refused
        if (!d_internal_djin_put(_sink,
                                 SPACES,
                                 step))
        {
            return false;
        }

        pad -= step;
    }

    return true;
}

/**
 * @brief Finds the name a value has among a row's names.
 *
 * @param[in] _row    the row.
 * @param[in] _value  the value.
 * @return the name; null when the row names no such value.
 */
static
const char*
d_internal_djin_named(
    const struct dj_option_env_var* _row,
    int64_t                         _value
)
{
    // each name the row gives a value
    for (uint32_t i = 0;
         ( (_row->names) &&
           (i < _row->name_count) );
         ++i)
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
 * @brief Ends a text snprintf cut short in "...".
 *
 * @param[in,out] _buffer    the text snprintf wrote.
 * @param[in]     _capacity  the buffer's size.
 * @param[in]     _full      what snprintf answered for that size: the whole
 *                           text's length.
 */
static
void
d_internal_djin_mark_cut(
    char*  _buffer,
    size_t _capacity,
    int    _full
)
{
    // cut short, with room for the mark
    if ( (_full >= 0)                  &&
         ((size_t)_full >= _capacity)  &&
         (_capacity > 4) )
    {
        memcpy(_buffer + _capacity - 4,
               "...",
               4);
    }

    return;
}

/**
 * @brief Puts one character in a bounded text, counting it whether or not it
 *        fits.
 *
 * @param[out]    _buffer    the text, kept NUL-terminated.
 * @param[in]     _capacity  its size, at least 1.
 * @param[in,out] _length    the text's whole length so far, in and past the
 *                           room.
 * @param[in]     _c         the character.
 */
static
void
d_internal_djin_put_char(
    char*   _buffer,
    size_t  _capacity,
    size_t* _length,
    char    _c
)
{
    // room for it and the NUL; the capacity being at least 1, the bound
    // cannot wrap, where *_length + 1u would at the largest size_t
    if (*_length < _capacity - 1u)
    {
        _buffer[*_length]      = _c;
        _buffer[*_length + 1u] = '\0';
    }

    ++*_length;

    return;
}

/**
 * @brief Names the escape a quoted value of a settings file writes a
 *        character with (option_env.h, d_option_env_format_quoted).
 *
 * @param[in] _c  the character.
 * @return the letter after the backslash: the character itself for a quote
 *         or a backslash, 'n', 'r' or 't' for a line feed, a return or a
 *         tab, 'x' for any other control character; '\0' for one written as
 *         it is.
 */
static
char
d_internal_djin_escape(
    unsigned char _c
)
{
    switch (_c)
    {
        case '"':
        case '\\':
            return (char)_c;
        case '\n':
            return 'n';
        case '\r':
            return 'r';
        case '\t':
            return 't';
        default:
            return ( (_c < 0x20u) ||
                     (_c == 0x7Fu) ) ? 'x' : '\0';
    }
}

/**
 * @brief Writes a text in double quotes, with a settings file's escapes, so
 *        that a default holding a line break keeps its row on one line.
 *
 * @param[in]  _text      the text, NUL-terminated.
 * @param[out] _buffer    receives as much of it as fits, NUL-terminated.
 * @param[in]  _capacity  the buffer's size, at least 1.
 * @return the quoted text's whole length, as snprintf answers.
 *
 * The escapes are the ones a quoted value reads: \" \\ \n \r \t, and \xHH
 * for any other control character, as `get` writes the value in force.
 */
static
int
d_internal_djin_quoted(
    const char* _text,
    char*       _buffer,
    size_t      _capacity
)
{
    const char* const hex    = "0123456789ABCDEF";
    size_t            length = 0u;

    _buffer[0] = '\0';
    d_internal_djin_put_char(_buffer,
                             _capacity,
                             &length,
                             '"');

    // each character, escaped where a quoted value must have it so
    for (const char* at = _text; *at != '\0'; ++at)
    {
        const unsigned char c      = (unsigned char)*at;
        const char          escape = d_internal_djin_escape(c);

        // a character written as it is
        if (escape == '\0')
        {
            d_internal_djin_put_char(_buffer,
                                     _capacity,
                                     &length,
                                     (char)c);

            continue;
        }

        d_internal_djin_put_char(_buffer,
                                 _capacity,
                                 &length,
                                 '\\');
        d_internal_djin_put_char(_buffer,
                                 _capacity,
                                 &length,
                                 escape);

        // a control character's two hexadecimal digits
        if (escape == 'x')
        {
            d_internal_djin_put_char(_buffer,
                                     _capacity,
                                     &length,
                                     hex[c >> 4]);
            d_internal_djin_put_char(_buffer,
                                     _capacity,
                                     &length,
                                     hex[c & 0x0Fu]);
        }
    }

    d_internal_djin_put_char(_buffer,
                             _capacity,
                             &length,
                             '"');

    return (int)length;
}

/**
 * @brief Writes a row's default as text.
 *
 * @param[in]  _row       the row.
 * @param[out] _buffer    receives the text.
 * @param[in]  _capacity  the buffer's size.
 *
 * A choice, a flag set or a named INT by its name, a bool as true or false, a
 * text in double quotes with a settings file's escapes, and "unset" for none.
 * A text longer than the room ends in "...".
 */
static
void
d_internal_djin_default(
    const struct dj_option_env_var* _row,
    char*                           _buffer,
    size_t                          _capacity
)
{
    const char* const named = d_internal_djin_named(_row,
                                                    _row->integer);
    int               full  = 0;

    switch (_row->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            full = snprintf(_buffer,
                            _capacity,
                            "%s",
                            (_row->integer) ? "true" : "false");
            break;
        case D_OPTION_ENV_KIND_REAL:
            full = snprintf(_buffer,
                            _capacity,
                            "%.17g",
                            _row->real);
            break;
        case D_OPTION_ENV_KIND_TEXT:
            full = (_row->text) ? d_internal_djin_quoted(_row->text,
                                                         _buffer,
                                                         _capacity)
                                : snprintf(_buffer,
                                           _capacity,
                                           "unset");
            break;
        default:
            full = (named) ? snprintf(_buffer,
                                      _capacity,
                                      "%s",
                                      named)
                           : snprintf(_buffer,
                                      _capacity,
                                      "%lld",
                                      (long long)_row->integer);
            break;
    }

    d_internal_djin_mark_cut(_buffer,
                             _capacity,
                             full);

    return;
}

/**
 * @brief Lays out one setting's five cells for the description.
 *
 * @param[in]  _frame      the frame's name, the first part of the setting's
 *                         full name.
 * @param[in]  _row        the setting.
 * @param[out] _name       receives its full name, ending in "..." when longer
 *                         than the room.
 * @param[in]  _name_room  the name's room.
 * @param[out] _value      receives the default, as d_internal_djin_default
 *                         writes it.
 * @param[out] _cells      receives the five cells, as pointers: the name, the
 *                         kind, the default, the knob ("-" for none) and the
 *                         help ("" for none).
 */
static
void
d_internal_djin_setting_cells(
    const char*                     _frame,
    const struct dj_option_env_var* _row,
    char*                           _name,
    size_t                          _name_room,
    char*                           _value,
    const char**                    _cells
)
{
    const int full = snprintf(_name,
                              _name_room,
                              "%s.%s",
                              _frame,
                              _row->name);

    d_internal_djin_mark_cut(_name,
                             _name_room,
                             full);
    d_internal_djin_default(_row,
                            _value,
                            D_INTERNAL_DJIN_DEFAULT_ROOM);

    _cells[0] = _name;
    _cells[1] = d_option_env_kind_name(_row->kind);
    _cells[2] = _value;
    _cells[3] = (_row->knob) ? _row->knob : "-";
    _cells[4] = (_row->help) ? _row->help : "";

    return;
}

/**
 * @brief Writes a frame's own settings, a line each, in five columns as wide as
 *        their widest cells.
 *
 * @param[in] _frame  the frame.
 * @param[in] _sink   the sink.
 * @return `true` if the sink took every line; `true`, writing nothing, for a
 *         frame without settings.
 *
 * A first pass measures, a second writes. A line ends at its last cell with
 * text, so no line ends in spaces.
 */
static
bool
d_internal_djin_write_settings(
    const struct dj_option_env* _frame,
    struct dj_pack_sink         _sink
)
{
    // a frame with no settings: nothing to write
    if (_frame->var_count == 0)
    {
        return true;
    }

    // the heading
    if (!d_internal_djin_put(_sink,
                             "\nsettings\n",
                             10))
    {
        return false;
    }

    char        name[D_INTERNAL_DJIN_NAME_ROOM]     = {0};
    char        value[D_INTERNAL_DJIN_DEFAULT_ROOM] = {0};
    const char* cells[5]                            = {0};
    size_t      width[5]                            = { 0, 0, 0, 0, 0 };
    int         last                                = 0;

    // a pass that measures, then one that writes
    for (int pass = 0; pass < 2; ++pass)
    {
        // each setting a row
        for (uint32_t i = 0; i < _frame->var_count; ++i)
        {
            d_internal_djin_setting_cells(_frame->name,
                                          _frame->vars[i],
                                          name,
                                          sizeof(name),
                                          value,
                                          cells);

            // a setting with no help ends at its knob, with no padding
            last = (cells[4][0] != '\0') ? 4 : 3;

            // each cell to the last with text
            for (int c = 0; c <= last; ++c)
            {
                // measuring: the widest of each column
                if (pass == 0)
                {
                    const size_t length = strlen(cells[c]);

                    width[c] = (length > width[c]) ? length : width[c];
                }
                else if ( ( (c == 0) &&
                            (!d_internal_djin_put(_sink,
                                                  "  ",
                                                  2)) ) ||
                          (!d_internal_djin_cell(_sink,
                                                 cells[c],
                                                 width[c],
                                                 c == last)) )
                {
                    return false;
                }
            }
        }
    }

    return true;
}

/**
 * @brief Measures the list's name and version columns.
 *
 * @param[in]  _set      the set.
 * @param[out] _name     receives the name column's width.
 * @param[out] _version  receives the version column's width.
 *
 * Over the djins, and over the registry's frames no djin names, whose version
 * is "-".
 */
static
void
d_internal_djin_widths(
    const struct dj_djin_set* _set,
    size_t*                   _name,
    size_t*                   _version
)
{
    const uint32_t frames = (_set->registry)
                    ? d_option_env_registry_count(_set->registry) : 0u;

    *_name    = 0;
    *_version = 1;

    // the djins' names and versions
    for (uint32_t i = 0; i < _set->count; ++i)
    {
        const size_t n = strlen(_set->items[i]->name);
        const size_t v = strlen(_set->items[i]->version);

        *_name    = (n > *_name)    ? n : *_name;
        *_version = (v > *_version) ? v : *_version;
    }

    // the frames no djin names, their version `-`
    for (uint32_t i = 0; i < frames; ++i)
    {
        const struct dj_option_env* const frame =
            d_option_env_registry_at(_set->registry,
                                     i);
        const size_t n = (frame->name) ? strlen(frame->name) : 0;

        *_name = (n > *_name) ? n : *_name;
    }

    return;
}

/*
d_djin_write_list
  The djins, then the frames no djin names.
*/
int
d_djin_write_list(
    const struct dj_djin_set* _set,
    struct dj_pack_sink       _sink
)
{
    // parameter validation
    if (!_set)
    {
        return -1;
    }

    size_t name_width    = 0u;
    size_t version_width = 0u;

    d_internal_djin_widths(_set,
                           &name_width,
                           &version_width);

    // each djin a row
    for (uint32_t i = 0; i < _set->count; ++i)
    {
        const struct dj_djin* const djin = _set->items[i];

        // its name, version and summary
        if ( (!d_internal_djin_cell(_sink,
                                    djin->name,
                                    name_width,
                                    false))  ||
             (!d_internal_djin_cell(_sink,
                                    djin->version,
                                    version_width,
                                    false))  ||
             (!d_internal_djin_cell(_sink,
                                    djin->summary,
                                    0,
                                    true)) )
        {
            return -1;
        }
    }

    const uint32_t frames =
        (_set->registry) ? d_option_env_registry_count(_set->registry)
                         : 0u;

    // then each frame no djin names
    for (uint32_t i = 0; i < frames; ++i)
    {
        const struct dj_option_env* const frame =
            d_option_env_registry_at(_set->registry,
                                     i);

        // unnamed, or named by a djin and listed with it
        if ( (!frame->name) ||
             (d_djin_set_find(_set,
                              frame->name,
                              strlen(frame->name))) )
        {
            continue;
        }

        // its name, `-` and that it is settings only
        if ( (!d_internal_djin_cell(_sink,
                                    frame->name,
                                    name_width,
                                    false))  ||
             (!d_internal_djin_cell(_sink,
                                    "-",
                                    version_width,
                                    false))  ||
             (!d_internal_djin_cell(_sink,
                                    "settings only",
                                    0,
                                    true)) )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Names the blocks a command takes, as its description's row ends:
 *        " [block]" for a block of the language, " [raw block]" for a raw
 *        one, and nothing for none.
 *
 * @param[in] _command  the command, not null.
 * @return the words, a static string.
 */
static
const char*
d_internal_djin_block_words(
    const struct dj_djin_command* _command
)
{
    switch (_command->block)
    {
        case D_DJIN_BLOCK_LANGUAGE:
            return " [block]";

        case D_DJIN_BLOCK_RAW:
            return " [raw block]";

        default:
            return "";
    }
}

/**
 * @brief Writes a djin's commands, a line each, the names in a column, a
 *        command that takes blocks saying so after its summary.
 *
 * @param[in] _djin  the djin.
 * @param[in] _sink  the sink.
 * @return `true` if the sink took every line.
 */
static
bool
d_internal_djin_write_commands(
    const struct dj_djin* _djin,
    struct dj_pack_sink   _sink
)
{
    // a djin with no commands: nothing to write
    if (_djin->command_count == 0)
    {
        return true;
    }

    size_t width = 0;

    // the names' column as wide as the widest
    for (size_t i = 0; i < _djin->command_count; ++i)
    {
        const size_t n = strlen(_djin->commands[i].name);

        width = (n > width) ? n : width;
    }

    // the heading
    if (!d_internal_djin_put(_sink,
                             "\ncommands\n",
                             10))
    {
        return false;
    }

    // each command a row
    for (size_t i = 0; i < _djin->command_count; ++i)
    {
        const struct dj_djin_command* const command = &_djin->commands[i];
        const char* const summary                   = command->summary;

        // its name, padded, its summary, and the blocks it takes
        if ( (!d_internal_djin_put(_sink,
                                   "  ",
                                   2))                ||
             (!d_internal_djin_cell(_sink,
                                    command->name,
                                    width,
                                    false))           ||
             (!d_internal_djin_put(_sink,
                                   summary,
                                   strlen(summary)))  ||
             (!d_internal_djin_cell(_sink,
                                    d_internal_djin_block_words(command),
                                    0,
                                    true)) )
        {
            return false;
        }
    }

    return true;
}

/*
d_djin_write_description
  The heading, the summary, the commands, the settings.
*/
int
d_djin_write_description(
    const struct dj_djin* _djin,
    struct dj_pack_sink   _sink
)
{
    // parameter validation
    if (!_djin)
    {
        return -1;
    }

    // the heading: the name, the version, the summary
    if ( (!d_internal_djin_cell(_sink,
                                _djin->name,
                                0,
                                false))            ||
         (!d_internal_djin_cell(_sink,
                                _djin->version,
                                0,
                                true))             ||
         (!d_internal_djin_put(_sink,
                               "  ",
                               2))                 ||
         (!d_internal_djin_cell(_sink,
                                _djin->summary,
                                0,
                                true))             ||
         (!d_internal_djin_write_commands(_djin,
                                          _sink))  ||
         ( (_djin->settings) &&
           (!d_internal_djin_write_settings(_djin->settings,
                                            _sink)) ) )
    {
        return -1;
    }

    return 0;
}

/*
d_djin_write_frame
  A frame's name, that it is settings only, and its settings.
*/
int
d_djin_write_frame(
    const struct dj_option_env* _frame,
    struct dj_pack_sink         _sink
)
{
    // parameter validation
    if ( (!_frame) ||
         (!_frame->name) )
    {
        return -1;
    }

    // the heading: the name, and that it is settings only
    if ( (!d_internal_djin_cell(_sink,
                                _frame->name,
                                0,
                                true))  ||
         (!d_internal_djin_put(_sink,
                               "  settings only\n",
                               16))     ||
         (!d_internal_djin_write_settings(_frame,
                                          _sink)) )
    {
        return -1;
    }

    return 0;
}


#endif  // RE_STD_HAS_INT64
