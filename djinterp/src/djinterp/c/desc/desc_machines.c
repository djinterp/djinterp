/*******************************************************************************
* djinterp [c][desc]                                             desc_machines.c
*
*   desc's text, JSON and collecting machines, and describing to a stream as
* the options say. Every key and value a machine writes goes through the
* stream's writer of values (d_ostream_write_value), so JSON is escaped by
* the stream's one escaper; a text describer's words, which arrive in
* pieces, are escaped by it too, a piece at a time, without its quotes.
*
*
* path:      /src/djinterp/c/desc/desc_machines.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.08
*******************************************************************************/

#include "../../../../inc/djinterp/c/desc/desc_machines.h"  // corresponding
                                                             // header

// std
#include <errno.h>   // EILSEQ
#include <string.h>  // strlen
// djinterp
#include "../../../../inc/djinterp/c/text/ostream_template.h"  // values


//==============================================================================
// 1.  WRITING
//==============================================================================

// D_INTERNAL_DESC_CHUNK
//   constant: the most bytes of a text describer's words escaped at once;
// six times it, and two quotes, fit the scratch stream.
#define D_INTERNAL_DESC_CHUNK  128u

// D_INTERNAL_DESC_PENDING, D_INTERNAL_DESC_QUOTED
//   constants: the text machine's `open` bits.

// D_INTERNAL_DESC_PENDING
//   constant: a report line not yet ended.
#define D_INTERNAL_DESC_PENDING  0x1u

// D_INTERNAL_DESC_QUOTED
//   constant: a quoted text value not yet closed.
#define D_INTERNAL_DESC_QUOTED   0x2u

// D_INTERNAL_DESC_WRITERS
//   constant: 1 when a machine that writes - text or JSON - is built.
#define D_INTERNAL_DESC_WRITERS                                                \
    ( D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT) ||                              \
      D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON) )

#if D_INTERNAL_DESC_WRITERS
/**
 * @brief One value, raw or converted, by the stream's writer of values.
 *
 * @param[in,out] _os       the stream.
 * @param[in]     _value    the value.
 * @param[in]     _convert  D_OSTREAM_CONVERT_RAW, or D_OSTREAM_CONVERT_JSON for
 *                          JSON's quotes and escapes.
 * @param[in]     _utf8     the value's own choice for invalid UTF-8,
 *                          D_OSTREAM_SPEC_UTF8_*, or 0 for the stream's.
 */
static void
d_internal_desc_value(
    struct dj_ostream*             _os,
    const struct dj_ostream_value* _value,
    uint32_t                       _convert,
    uint8_t                        _utf8
)
{
    struct dj_ostream_spec spec = { 0 };

    d_ostream_spec_init(&spec);
    spec.convert = (uint8_t)_convert;
    spec.flags   = (uint8_t)(spec.flags | _utf8);
    (void)d_ostream_write_value(_os,
                                _value,
                                &spec);

    return;
}

#endif  // D_INTERNAL_DESC_WRITERS

#if D_CFG_DESC_TEXT && D_INTERNAL_DESC_WRITERS
/**
 * @brief Words escaped as a JSON string's inside, without its quotes: each
 *        piece of at most D_INTERNAL_DESC_CHUNK bytes, cut where a UTF-8
 *        character starts, is written by the stream's escaper into a scratch
 *        stream, and what lies between its quotes is copied out.
 *
 * @note The scratch takes the stream's choice for invalid UTF-8, and a refusal
 *       there fails the stream with EILSEQ and stops.
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _text  the words.
 * @param[in]     _size  their size in bytes.
 * @param[in]     _utf8  the value's own choice for invalid UTF-8, or 0 for the
 *                       stream's.
 */
static void
d_internal_desc_inner(
    struct dj_ostream* _os,
    const char*        _text,
    size_t             _size,
    uint8_t            _utf8
)
{
    char                    scratch[D_INTERNAL_DESC_CHUNK * 6u + 8u] = { 0 };
    struct dj_ostream       os = { 0 };
    struct dj_ostream_fixed fixed = { 0 };
    size_t                  at = 0u;

    while (at < _size)
    {
        size_t take = _size - at;
        size_t used;

        // a cut never falls inside a character: back off its continuations
        if (take > D_INTERNAL_DESC_CHUNK)
        {
            take = D_INTERNAL_DESC_CHUNK;

            while ( (take > 1u) &&
                    ((((unsigned char)_text[at + take]) & 0xC0u) == 0x80u) )
            {
                --take;
            }
        }

        // the scratch takes the stream's choice for invalid UTF-8, and a
        // refusal there is the stream's
        (void)d_ostream_init_fixed(&os,
                                   &fixed,
                                   scratch,
                                   sizeof(scratch),
                                   0);
        (void)d_ostream_set_utf8(&os,
                                 d_ostream_utf8(_os));
        {
            const struct dj_ostream_value piece =
                d_ostream_value_text_n(_text + at,
                                       take);

            d_internal_desc_value(&os,
                                  &piece,
                                  (uint32_t)D_OSTREAM_CONVERT_JSON,
                                  _utf8);
        }

        if ( (d_ostream_status(&os) == (int32_t)D_OSTREAM_INVALID) &&
             (d_ostream_last_errno(&os) == EILSEQ) )
        {
            (void)d_ostream_close(&os);
            (void)d_ostream_fail(_os,
                                 (int32_t)D_OSTREAM_INVALID,
                                 EILSEQ);

            return;
        }

        (void)d_ostream_close(&os);
        used = d_ostream_fixed_length(&fixed);

        if ( (used >= 2u) &&
             (d_ostream_fixed_truncated(&fixed) == 0) )
        {
            (void)d_ostream_write(_os,
                                  scratch + 1,
                                  used - 2u);
        }

        at += take;
    }

    return;
}
#endif  // D_CFG_DESC_TEXT && D_INTERNAL_DESC_WRITERS


//==============================================================================
// 2.  THE TEXT MACHINE
//==============================================================================

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)

// TRUTHS
//   constant: each kind of truth's words, for D_DESC_TEXT_SHOW_TRUTH.
static const char* const TRUTHS[] =
{
    "guaranteed", "implementation", "build", "run time", "observed"
};

// LAYERS
//   constant: each layer's name, for D_DESC_TEXT_SHOW_LAYER.
static const char* const LAYERS[] =
{
    "identity", "type", "state", "intent", "policy", "health",
    "provenance", "contents", "cost"
};

/**
 * @brief Ends what a text describer left open: a quoted value, or a report's
 *        line.
 *
 * @param[in,out] _state  the text machine's state; nothing is left open after.
 */
static void
d_internal_desc_text_close(
    struct dj_desc_text_state* _state
)
{
    if ((_state->open & D_INTERNAL_DESC_QUOTED) != 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   '"');
    }

    if ((_state->open & D_INTERNAL_DESC_PENDING) != 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   '\n');
    }

    _state->open = 0u;

    return;
}

/**
 * @brief A line's key: the open levels' keys, then the fact's, joined by '.'.
 *
 * @note Each key after the line's first is written after a space, and the key
 *       after "="; a missing key is "?", and levels past D_DESC_TEXT_PATH_MAX
 *       are not named.
 *
 * @param[in,out] _state  the text machine's state; it counts the key as
 *                        written.
 * @param[in]     _key    the fact's key, or `NULL`.
 */
static void
d_internal_desc_text_path(
    struct dj_desc_text_state* _state,
    const char*                _key
)
{
    const uint32_t levels = (_state->depth < D_DESC_TEXT_PATH_MAX)
                                ? _state->depth : D_DESC_TEXT_PATH_MAX;

    if (_state->written != 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   ' ');
    }

    for (uint32_t level = 0u; level < levels; ++level)
    {
        (void)d_ostream_write_cstr(_state->os,
                                   (_state->path[level] != NULL)
                                       ? _state->path[level]
                                       : "?");
        (void)d_ostream_write_char(_state->os,
                                   '.');
    }

    (void)d_ostream_write_cstr(_state->os,
                               (_key != NULL) ? _key : "?");
    (void)d_ostream_write_char(_state->os,
                               '=');
    ++_state->written;

    return;
}

/**
 * @brief Whether a text needs no quotes in a line: not empty, and no space,
 *        control character, '=', '"' or '\'.
 *
 * @param[in] _value  the text value.
 * @return 1 when it needs none, else 0.
 */
static int
d_internal_desc_text_bare(
    const struct dj_ostream_value* _value
)
{
    if (_value->size == 0u)
    {
        return 0;
    }

    for (size_t at = 0u; at < _value->size; ++at)
    {
        const unsigned char c = (unsigned char)_value->text[at];

        if ( (c <= 0x20u) ||
             (c == 0x7Fu) ||
             (c == '=') ||
             (c == '"') ||
             (c == '\\') )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief A report's name for a fact or a level: the label, or the key when
 *        asked or when there is none; with its layer before it when asked.
 *
 * @note The name is indented two spaces a level, and padded to the state's key
 *       width, or followed by ": " where the width is 0.
 *
 * @param[in,out] _state  the text machine's state.
 * @param[in]     _key    the key, or `NULL`.
 * @param[in]     _label  the label, or `NULL`.
 * @param[in]     _layer  the layer, D_DESC_LAYER_*; one past the last shows
 *                        none.
 * @param[in]     _colon  1 for a level's name, which ends in ":", else 0.
 */
static void
d_internal_desc_text_name(
    struct dj_desc_text_state* _state,
    const char*                _key,
    const char*                _label,
    uint32_t                   _layer,
    int                        _colon
)
{
    const int         keys = ( (_label == NULL) ||
                               ((_state->flags & D_DESC_TEXT_SHOW_KEYS) !=
                                0u) );
    const char* const name = (keys != 0) ? ((_key != NULL) ? _key : "?")
                                         : _label;
    const size_t      used = (size_t)_state->depth * 2u + strlen(name);

    (void)d_ostream_fill(_state->os,
                         ' ',
                         (size_t)_state->depth * 2u);

    if ( ((_state->flags & D_DESC_TEXT_SHOW_LAYER) != 0u) &&
         (_layer < (uint32_t)D_DESC_LAYER_COUNT) )
    {
        (void)d_ostream_write_char(_state->os,
                                   '[');
        (void)d_ostream_write_cstr(_state->os,
                                   LAYERS[_layer]);
        (void)d_ostream_write(_state->os,
                              "] ",
                              2u);
    }

    (void)d_ostream_write_cstr(_state->os,
                               name);

    if ( (_colon != 0) ||
         (_state->key_width == 0u) )
    {
        (void)d_ostream_write(_state->os,
                              (_colon != 0) ? ":" : ": ",
                              (_colon != 0) ? 1u : 2u);
    }
    else
    {
        (void)d_ostream_fill(_state->os,
                             ' ',
                             (used < (size_t)_state->key_width)
                                 ? ((size_t)_state->key_width - used) : 1u);
    }

    return;
}

/**
 * @brief The text machine's begin: nothing written yet, nothing open.
 *
 * @param[in,out] _context  the text machine's state.
 * @return 0.
 */
static int
d_internal_desc_text_begin(
    void* _context
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    state->depth   = 0u;
    state->written = 0u;
    state->open    = 0u;

    return 0;
}

/**
 * @brief The text machine's fact: in a line, its path and its value, quoted
 *        unless bare; in a report, its name, its value raw, and its truth where
 *        asked, on a line of its own.
 *
 * @param[in,out] _context  the text machine's state.
 * @param[in]     _fact     the fact.
 * @return 0, or 1 once the stream has failed.
 */
static int
d_internal_desc_text_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    d_internal_desc_text_close(state);

    if (state->preset == D_DESC_TEXT_LINE)
    {
        d_internal_desc_text_path(state,
                                  _fact->key);
        d_internal_desc_value(state->os,
                              &_fact->value,
                              ( (_fact->value.kind ==
                                 (int32_t)D_OSTREAM_VALUE_TEXT) &&
                                (d_internal_desc_text_bare(&_fact->value)
                                 == 0) )
                                  ? (uint32_t)D_OSTREAM_CONVERT_JSON
                                  : (uint32_t)D_OSTREAM_CONVERT_RAW,
                              0u);
    }
    else
    {
        d_internal_desc_text_name(state,
                                  _fact->key,
                                  _fact->label,
                                  _fact->layer,
                                  0);
        d_internal_desc_value(state->os,
                              &_fact->value,
                              (uint32_t)D_OSTREAM_CONVERT_RAW,
                              0u);

        if ( ((state->flags & D_DESC_TEXT_SHOW_TRUTH) != 0u) &&
             (_fact->truth <= (uint8_t)D_DESC_TRUTH_OBSERVED) )
        {
            (void)d_ostream_write(state->os,
                                  " (",
                                  2u);
            (void)d_ostream_write_cstr(state->os,
                                       TRUTHS[_fact->truth]);
            (void)d_ostream_write_char(state->os,
                                       ')');
        }

        (void)d_ostream_write_char(state->os,
                                   '\n');
    }

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}

/**
 * @brief The text machine's enter: in a line, the level's key joins the path;
 *        in a report, its name and a colon on a line of their own.
 *
 * @param[in,out] _context  the text machine's state.
 * @param[in]     _key      the level's key.
 * @param[in]     _label    its label, or `NULL`.
 * @param[in]     _depth    its depth, from 0.
 * @return 0, or 1 once the stream has failed.
 */
static int
d_internal_desc_text_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    d_internal_desc_text_close(state);
    state->depth = _depth;

    if (state->preset == D_DESC_TEXT_LINE)
    {
        if (_depth < D_DESC_TEXT_PATH_MAX)
        {
            state->path[_depth] = _key;
        }
    }
    else
    {
        d_internal_desc_text_name(state,
                                  _key,
                                  _label,
                                  (uint32_t)D_DESC_LAYER_CONTENTS,
                                  1);
        (void)d_ostream_write_char(state->os,
                                   '\n');
    }

    state->depth = _depth + 1u;

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}

/**
 * @brief The text machine's leave: what is open is ended, and the depth falls
 *        back.
 *
 * @param[in,out] _context  the text machine's state.
 * @param[in]     _depth    the depth of the level left.
 * @return 0.
 */
static int
d_internal_desc_text_leave(
    void*    _context,
    uint32_t _depth
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    d_internal_desc_text_close(state);
    state->depth = _depth;

    return 0;
}

#if D_CFG_DESC_TEXT
/**
 * @brief The text machine's text: in a line, the words of one quoted "text"
 *        value, escaped a piece at a time; in a report, written as they come,
 *        indented at a line's start.
 *
 * @param[in,out] _context  the text machine's state.
 * @param[in]     _text     the words.
 * @param[in]     _size     their size in bytes; 0 writes nothing.
 * @return 0, or 1 once the stream has failed.
 */
static int
d_internal_desc_text_text(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    if (_size == 0u)
    {
        return 0;
    }

    if (state->preset == D_DESC_TEXT_LINE)
    {
        if ((state->open & D_INTERNAL_DESC_QUOTED) == 0u)
        {
            d_internal_desc_text_path(state,
                                      "text");
            (void)d_ostream_write_char(state->os,
                                       '"');
            state->open |= D_INTERNAL_DESC_QUOTED;
        }

        d_internal_desc_inner(state->os,
                              _text,
                              _size,
                              0u);
    }
    else
    {
        if ((state->open & D_INTERNAL_DESC_PENDING) == 0u)
        {
            (void)d_ostream_fill(state->os,
                                 ' ',
                                 (size_t)state->depth * 2u);
        }

        (void)d_ostream_write(state->os,
                              _text,
                              _size);
        state->open = (_text[_size - 1u] != '\n') ? D_INTERNAL_DESC_PENDING
                                                  : 0u;
    }

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}
#endif  // D_CFG_DESC_TEXT

/**
 * @brief The text machine's end: what is open is ended, and a line ends in a
 *        line break where D_DESC_TEXT_NEWLINE asks and anything was written.
 *
 * @param[in,out] _context  the text machine's state.
 */
static void
d_internal_desc_text_end(
    void* _context
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    d_internal_desc_text_close(state);

    if ( (state->preset == D_DESC_TEXT_LINE) &&
         ((state->flags & D_DESC_TEXT_NEWLINE) != 0u) &&
         (state->written != 0u) )
    {
        (void)d_ostream_write_char(state->os,
                                   '\n');
    }

    return;
}

// TEXT_MACHINE
//   constant: the text machine's operations.
static const struct dj_desc_machine TEXT_MACHINE =
{
    d_internal_desc_text_begin,
    d_internal_desc_text_fact,
    d_internal_desc_text_enter,
    d_internal_desc_text_leave,
#if D_CFG_DESC_TEXT
    d_internal_desc_text_text,
#else
    NULL,
#endif
    d_internal_desc_text_end
};

#endif  // D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)

/*
d_desc_text_init
  The preset is D_DESC_TEXT_LINE or else a report; the key width 20, no path,
nothing written or open. A null state is left alone.
*/
void
d_desc_text_init(
    struct dj_desc_text_state* _state,
    struct dj_ostream*         _os,
    uint32_t                   _preset,
    uint32_t                   _flags
)
{
    if (_state == NULL)
    {
        return;
    }

    _state->os        = _os;
    _state->preset    = (_preset == D_DESC_TEXT_LINE) ? D_DESC_TEXT_LINE
                                                      : D_DESC_TEXT_REPORT;
    _state->flags     = _flags;
    _state->key_width = 20u;
    _state->depth     = 0u;
    _state->written   = 0u;
    _state->open      = 0u;

    for (uint32_t level = 0u; level < D_DESC_TEXT_PATH_MAX; ++level)
    {
        _state->path[level] = NULL;
    }

    return;
}

/*
d_desc_text_machine
  The text machine's operations, where it is built; `NULL` otherwise.
*/
const struct dj_desc_machine*
d_desc_text_machine(void)
{
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)
    return &TEXT_MACHINE;
#else
    return NULL;
#endif
}


//==============================================================================
// 3.  THE JSON MACHINE
//==============================================================================

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)

// D_INTERNAL_DESC_JSON_LEVELS
//   constant: the levels the JSON machine opens; one more stops the sink.
#define D_INTERNAL_DESC_JSON_LEVELS  63u

/**
 * @brief A key as a JSON string.
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _key   the key; `NULL` is "".
 * @param[in]     _utf8  the machine's choice for invalid UTF-8, or 0 for the
 *                       stream's.
 */
static void
d_internal_desc_json_key(
    struct dj_ostream* _os,
    const char*        _key,
    uint8_t            _utf8
)
{
    const struct dj_ostream_value key =
        d_ostream_value_text((_key != NULL) ? _key : "");

    d_internal_desc_value(_os,
                          &key,
                          (uint32_t)D_OSTREAM_CONVERT_JSON,
                          _utf8);

    return;
}

/**
 * @brief The JSON machine's own choice for invalid UTF-8, as a value's
 *        D_OSTREAM_SPEC_UTF8_*; 0 leaves it to the stream (the log's decision
 *        52).
 *
 * @param[in] _state  the JSON machine's state: its flags.
 * @return D_OSTREAM_SPEC_UTF8_REFUSE, D_OSTREAM_SPEC_UTF8_REPLACE, or 0.
 */
static uint8_t
d_internal_desc_json_utf8(
    const struct dj_desc_json_state* _state
)
{
    if ((_state->flags & D_DESC_JSON_UTF8_REFUSE) != 0u)
    {
        return (uint8_t)D_OSTREAM_SPEC_UTF8_REFUSE;
    }

    return ((_state->flags & D_DESC_JSON_UTF8_REPLACE) != 0u)
               ? (uint8_t)D_OSTREAM_SPEC_UTF8_REPLACE : 0u;
}

/**
 * @brief In pretty output, a line break and the indent of a level.
 *
 * @param[in,out] _state  the JSON machine's state.
 * @param[in]     _level  the level, two spaces each.
 */
static void
d_internal_desc_json_line(
    struct dj_desc_json_state* _state,
    uint32_t                   _level
)
{
    if ((_state->flags & D_DESC_JSON_PRETTY) != 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   '\n');
        (void)d_ostream_fill(_state->os,
                             ' ',
                             (size_t)_level * 2u);
    }

    return;
}

/**
 * @brief Ends an open text value, then starts a member of the level open: a
 *        comma unless it is the first, then its key and a colon.
 *
 * @param[in,out] _state  the JSON machine's state; the level is no longer
 *                        empty.
 * @param[in]     _key    the member's key.
 */
static void
d_internal_desc_json_member(
    struct dj_desc_json_state* _state,
    const char*                _key
)
{
    const uint64_t bit = (uint64_t)1u << _state->depth;

    if (_state->text != 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   '"');
        _state->text = 0u;
    }

    if ((_state->empty & bit) == 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   ',');
    }

    _state->empty &= ~bit;
    d_internal_desc_json_line(_state,
                              _state->depth + 1u);
    d_internal_desc_json_key(_state->os,
                             _key,
                             d_internal_desc_json_utf8(_state));
    (void)d_ostream_write(_state->os,
                          ": ",
                          ((_state->flags & D_DESC_JSON_PRETTY) != 0u) ? 2u
                                                                       : 1u);

    return;
}

/**
 * @brief A value: an integer as a string when asked, a real that is not finite
 *        as its name when asked, and otherwise as the stream's JSON writes it.
 *
 * @param[in,out] _state  the JSON machine's state.
 * @param[in]     _value  the value.
 */
static void
d_internal_desc_json_value(
    struct dj_desc_json_state*     _state,
    const struct dj_ostream_value* _value
)
{
    if ( (_value->kind == (int32_t)D_OSTREAM_VALUE_INTEGER) &&
         ((_state->flags & D_DESC_JSON_INTEGER_STRINGS) != 0u) )
    {
        (void)d_ostream_write_char(_state->os,
                                   '"');
        d_internal_desc_value(_state->os,
                              _value,
                              (uint32_t)D_OSTREAM_CONVERT_RAW,
                              0u);
        (void)d_ostream_write_char(_state->os,
                                   '"');

        return;
    }

    // NaN is the one value unequal to itself; an infinity, past every finite
    if ( (_value->kind == (int32_t)D_OSTREAM_VALUE_REAL) &&
         ((_state->flags & D_DESC_JSON_NONFINITE_STRINGS) != 0u) &&
         ( (_value->real != _value->real) ||
           (_value->real > 1.7976931348623157e308) ||
           (_value->real < -1.7976931348623157e308) ) )
    {
        (void)d_ostream_write_cstr(_state->os,
                                   (_value->real != _value->real)
                                       ? "\"NaN\""
                                       : (_value->real > 0.0)
                                             ? "\"Infinity\""
                                             : "\"-Infinity\"");

        return;
    }

    d_internal_desc_value(_state->os,
                          _value,
                          (uint32_t)D_OSTREAM_CONVERT_JSON,
                          d_internal_desc_json_utf8(_state));

    return;
}

/**
 * @brief The JSON machine's begin: the object's "{", and the shape as its first
 *        member, "format", when there is one; nothing in bare output.
 *
 * @param[in,out] _context  the JSON machine's state.
 * @return 0.
 */
static int
d_internal_desc_json_begin(
    void* _context
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    state->depth = 0u;
    state->empty = 1u;
    state->text  = 0u;

    if ((state->flags & D_DESC_JSON_BARE) == 0u)
    {
        (void)d_ostream_write_char(state->os,
                                   '{');

        // the shape first, so a reader knows what follows
        if (state->shape != NULL)
        {
            const struct dj_ostream_value shape =
                d_ostream_value_text(state->shape);

            d_internal_desc_json_member(state,
                                        "format");
            d_internal_desc_json_value(state,
                                       &shape);
        }
    }

    return 0;
}

/**
 * @brief The JSON machine's fact: a member, its key and its value.
 *
 * @param[in,out] _context  the JSON machine's state.
 * @param[in]     _fact     the fact.
 * @return 0, or 1 once the stream has failed.
 */
static int
d_internal_desc_json_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    d_internal_desc_json_member(state,
                                _fact->key);
    d_internal_desc_json_value(state,
                               &_fact->value);

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}

/**
 * @brief The JSON machine's enter: a member whose value is an object, opened.
 *
 * @note Levels deeper than D_INTERNAL_DESC_JSON_LEVELS stop the sink.
 *
 * @param[in,out] _context  the JSON machine's state.
 * @param[in]     _key      the level's key.
 * @param[in]     _label    its label; JSON has no place for one.
 * @param[in]     _depth    its depth, from 0.
 * @return 0; 1 once too deep, or once the stream has failed.
 */
static int
d_internal_desc_json_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    (void)_label;
    state->depth = _depth;

    if (_depth >= D_INTERNAL_DESC_JSON_LEVELS)
    {
        return 1;
    }

    d_internal_desc_json_member(state,
                                _key);
    (void)d_ostream_write_char(state->os,
                               '{');
    state->depth  = _depth + 1u;
    state->empty |= (uint64_t)1u << state->depth;

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}

/**
 * @brief The JSON machine's leave: an open text value ended, and the level's
 *        object closed, on a line of its own in pretty output when it holds
 *        anything.
 *
 * @param[in,out] _context  the JSON machine's state.
 * @param[in]     _depth    the depth of the level left.
 * @return 0, or 1 once the stream has failed.
 */
static int
d_internal_desc_json_leave(
    void*    _context,
    uint32_t _depth
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;
    const uint64_t bit = (uint64_t)1u << (_depth + 1u);

    if (state->text != 0u)
    {
        (void)d_ostream_write_char(state->os,
                                   '"');
        state->text = 0u;
    }

    if ((state->empty & bit) == 0u)
    {
        d_internal_desc_json_line(state,
                                  _depth + 1u);
    }

    (void)d_ostream_write_char(state->os,
                               '}');
    state->depth = _depth;

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}

#if D_CFG_DESC_TEXT
/**
 * @brief The JSON machine's text: the words of one "text" member, escaped a
 *        piece at a time as they come.
 *
 * @param[in,out] _context  the JSON machine's state.
 * @param[in]     _text     the words.
 * @param[in]     _size     their size in bytes.
 * @return 0, or 1 once the stream has failed.
 */
static int
d_internal_desc_json_text(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    if (state->text == 0u)
    {
        d_internal_desc_json_member(state,
                                    "text");
        (void)d_ostream_write_char(state->os,
                                   '"');
        state->text = 1u;
    }

    d_internal_desc_inner(state->os,
                          _text,
                          _size,
                          d_internal_desc_json_utf8(state));

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}
#endif  // D_CFG_DESC_TEXT

/**
 * @brief The JSON machine's end: an open text value ended, every level a
 *        stopped describer left open closed, then the object, so the JSON is
 *        whole; and a line break where D_DESC_JSON_NEWLINE asks.
 *
 * @param[in,out] _context  the JSON machine's state.
 */
static void
d_internal_desc_json_end(
    void* _context
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    if (state->text != 0u)
    {
        (void)d_ostream_write_char(state->os,
                                   '"');
        state->text = 0u;
    }

    // levels a stopped describer left open are closed, so the JSON is whole
    while (state->depth > 0u)
    {
        (void)d_internal_desc_json_leave(state,
                                         state->depth - 1u);
    }

    if ((state->flags & D_DESC_JSON_BARE) == 0u)
    {
        if ((state->empty & 1u) == 0u)
        {
            d_internal_desc_json_line(state,
                                      0u);
        }

        (void)d_ostream_write_char(state->os,
                                   '}');
    }

    if ((state->flags & D_DESC_JSON_NEWLINE) != 0u)
    {
        (void)d_ostream_write_char(state->os,
                                   '\n');
    }

    return;
}

// JSON_MACHINE
//   constant: the JSON machine's operations.
static const struct dj_desc_machine JSON_MACHINE =
{
    d_internal_desc_json_begin,
    d_internal_desc_json_fact,
    d_internal_desc_json_enter,
    d_internal_desc_json_leave,
#if D_CFG_DESC_TEXT
    d_internal_desc_json_text,
#else
    NULL,
#endif
    d_internal_desc_json_end
};

#endif  // D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)

/*
d_desc_json_init
  No shape, the flags as given, nothing open: the top level empty, and no text
value. A null state is left alone.
*/
void
d_desc_json_init(
    struct dj_desc_json_state* _state,
    struct dj_ostream*         _os,
    uint32_t                   _flags
)
{
    if (_state == NULL)
    {
        return;
    }

    _state->os       = _os;
    _state->shape    = NULL;
    _state->flags    = _flags;
    _state->depth    = 0u;
    _state->empty    = 1u;
    _state->text     = 0u;
    _state->reserved = 0u;

    return;
}

/*
d_desc_json_shape
  The shape is borrowed: it must last until the machine has begun. A null state
is left alone.
*/
void
d_desc_json_shape(
    struct dj_desc_json_state* _state,
    const char*                _shape
)
{
    if (_state != NULL)
    {
        _state->shape = _shape;
    }

    return;
}

/*
d_desc_json_machine
  The JSON machine's operations, where it is built; `NULL` otherwise.
*/
const struct dj_desc_machine*
d_desc_json_machine(void)
{
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)
    return &JSON_MACHINE;
#else
    return NULL;
#endif
}


//==============================================================================
// 4.  THE COLLECTING MACHINE
//==============================================================================

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)

/**
 * @brief The collecting machine's fact: kept as an item while there is room,
 *        else counted as dropped.
 *
 * @param[in,out] _context  the collecting machine's state.
 * @param[in]     _fact     the fact, copied; its key, label and text are
 *                          borrowed.
 * @return 0: a full array never stops the sink.
 */
static int
d_internal_desc_collect_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_desc_collect_state* const state =
        (struct dj_desc_collect_state*)_context;

    if (state->count < state->capacity)
    {
        state->items[state->count].fact = *_fact;
        state->items[state->count].kind = D_DESC_ITEM_FACT;
        ++state->count;
    }
    else
    {
        ++state->dropped;
    }

    return 0;
}

/**
 * @brief The collecting machine's enter: kept as an item, a fact with no value
 *        at the level's depth; once full, nothing more is kept, so a level left
 *        out holds nothing.
 *
 * @param[in,out] _context  the collecting machine's state.
 * @param[in]     _key      the level's key, borrowed.
 * @param[in]     _label    its label, borrowed.
 * @param[in]     _depth    its depth.
 * @return 0.
 */
static int
d_internal_desc_collect_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    struct dj_desc_collect_state* const state =
        (struct dj_desc_collect_state*)_context;

    // once full, nothing more is kept, so a level left out holds nothing
    if (state->count < state->capacity)
    {
        struct dj_desc_item* const item = &state->items[state->count];

        item->fact.key        = _key;
        item->fact.label      = _label;
        item->fact.value      = d_ostream_value_none();
        item->fact.depth      = _depth;
        item->fact.layer      = (uint16_t)D_DESC_LAYER_CONTENTS;
        item->fact.importance = 0u;
        item->fact.truth      = (uint8_t)D_DESC_TRUTH_OBSERVED;
        item->kind            = D_DESC_ITEM_ENTER;
        ++state->count;
    }

    return 0;
}

// COLLECT_MACHINE
//   constant: the collecting machine's operations; text arrives as facts.
static const struct dj_desc_machine COLLECT_MACHINE =
{
    NULL,
    d_internal_desc_collect_fact,
    d_internal_desc_collect_enter,
    NULL,
    NULL,
    NULL
};

#endif  // D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)

/*
d_desc_collect_init
  A null array holds nothing: its capacity is 0. A null state is left alone.
*/
void
d_desc_collect_init(
    struct dj_desc_collect_state* _state,
    struct dj_desc_item*          _items,
    size_t                        _capacity
)
{
    if (_state == NULL)
    {
        return;
    }

    _state->items    = _items;
    _state->capacity = (_items != NULL) ? _capacity : 0u;
    _state->count    = 0u;
    _state->dropped  = 0u;

    return;
}

/*
d_desc_collect_machine
  The collecting machine's operations, where it is built; `NULL` otherwise.
*/
const struct dj_desc_machine*
d_desc_collect_machine(void)
{
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)
    return &COLLECT_MACHINE;
#else
    return NULL;
#endif
}

/*
d_desc_replay
  Each level closed where the depth falls back, before the item that falls back
to it; the rest closed at the end. An operation the machine does not have is
passed by; one that answers other than 0 stops the replay, which answers 1.
*/
int
d_desc_replay(
    const struct dj_desc_collect_state* _state,
    const struct dj_desc_machine*       _machine,
    void*                               _context
)
{
    uint32_t depth = 0u;

    if ( (_state == NULL) ||
         (_machine == NULL) )
    {
        return 0;
    }

    for (size_t index = 0u; index < _state->count; ++index)
    {
        const struct dj_desc_item* const item = &_state->items[index];

        while (depth > item->fact.depth)
        {
            --depth;

            if ( (_machine->leave != NULL) &&
                 (_machine->leave(_context,
                                  depth) != 0) )
            {
                return 1;
            }
        }

        if (item->kind == D_DESC_ITEM_ENTER)
        {
            if ( (_machine->enter != NULL) &&
                 (_machine->enter(_context,
                                  item->fact.key,
                                  item->fact.label,
                                  item->fact.depth) != 0) )
            {
                return 1;
            }

            depth = item->fact.depth + 1u;
        }
        else if ( (_machine->fact != NULL) &&
                  (_machine->fact(_context,
                                  &item->fact) != 0) )
        {
            return 1;
        }
    }

    while (depth > 0u)
    {
        --depth;

        if ( (_machine->leave != NULL) &&
             (_machine->leave(_context,
                              depth) != 0) )
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 5.  DESCRIBING TO A STREAM
//==============================================================================

/*
d_desc_put_ostream
  The text is written to the stream the context is, as it is.
*/
int
d_desc_put_ostream(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_ostream* const os = (struct dj_ostream*)_context;

    (void)d_ostream_write(os,
                          _text,
                          _size);

    return (d_ostream_is_ok(os) != 0) ? 0 : 1;
}

/**
 * @brief desc.json_utf8's value as the JSON machine's switch: 0 as the stream
 *        says, 1 replace, 2 refuse.
 *
 * @param[in] _option  the option's value.
 * @return D_DESC_JSON_UTF8_REFUSE, D_DESC_JSON_UTF8_REPLACE, or 0.
 */
static uint32_t
d_internal_desc_utf8_flags(
    uint32_t _option
)
{
    if (_option == 2u)
    {
        return D_DESC_JSON_UTF8_REFUSE;
    }

    return (_option == 1u) ? D_DESC_JSON_UTF8_REPLACE : 0u;
}

/*
d_desc_output_init
  D_DESC_CHOICE_OPTION takes desc.format for the type. The text machine takes
desc.text's preset; the JSON machine takes the switches desc.json_integers,
desc.json_nonfinite and desc.json_utf8 add. A format not built leaves the sink
with no machine, and -1. The sink's layers are desc.layers.
*/
int
d_desc_output_init(
    struct dj_desc_output*     _output,
    struct dj_ostream*         _os,
    const struct dj_desc_type* _type,
    uint32_t                   _format,
    uint32_t                   _flags
)
{
    const uint32_t format = (_format == D_DESC_CHOICE_OPTION)
                                ? d_desc_option_format(_type) : _format;
    const struct dj_desc_machine* machine = NULL;
    void*                         context = NULL;

    if ( (_output == NULL) ||
         (_os == NULL) )
    {
        return -1;
    }

    if (format == D_DESC_FORMAT_TEXT)
    {
        machine = d_desc_text_machine();
        d_desc_text_init(&_output->as.text,
                         _os,
                         d_desc_option_text(_type),
                         _flags);
        context = &_output->as.text;
    }
    else if (format == D_DESC_FORMAT_JSON)
    {
        // desc.json_integers, desc.json_nonfinite and desc.json_utf8 add
        // their switches
        machine = d_desc_json_machine();
        d_desc_json_init(
            &_output->as.json,
            _os,
            _flags |
            ((d_desc_option_json_integers(_type) != 0u)
                 ? D_DESC_JSON_INTEGER_STRINGS : 0u) |
            ((d_desc_option_json_nonfinite(_type) != 0u)
                 ? D_DESC_JSON_NONFINITE_STRINGS : 0u) |
            d_internal_desc_utf8_flags(d_desc_option_json_utf8(_type)));
        context = &_output->as.json;
    }

    if (machine == NULL)
    {
        d_desc_sink_init(&_output->sink,
                         NULL,
                         NULL);

        return -1;
    }

    d_desc_sink_init(&_output->sink,
                     machine,
                     context);
    _output->sink.layers = d_desc_option_layers();
    _output->format      = format;
    _output->reserved    = 0u;

    return 0;
}

/*
d_desc_output_shape
  The JSON machine's shape; any other format has none.
*/
void
d_desc_output_shape(
    struct dj_desc_output* _output,
    const char*            _shape
)
{
    if ( (_output != NULL) &&
         (_output->format == D_DESC_FORMAT_JSON) )
    {
        d_desc_json_shape(&_output->as.json,
                          _shape);
    }

    return;
}

/**
 * @brief The switches describe writes with: a line ends in a line break, and
 *        JSON is one value a line.
 *
 * @param[in] _format  the format, D_DESC_FORMAT_*.
 * @return D_DESC_JSON_NEWLINE or D_DESC_TEXT_NEWLINE.
 */
static uint32_t
d_internal_desc_flags(
    uint32_t _format
)
{
    return (_format == D_DESC_FORMAT_JSON) ? D_DESC_JSON_NEWLINE
                                           : D_DESC_TEXT_NEWLINE;
}

/*
d_desc_write
  D_DESC_CHOICE_OPTION takes desc.style for the type, and a style the type
cannot give falls to the other when it can: units without units, facts without
fields or contents. The units engine writes a sentence and a line break; the
facts go through d_desc_output_init's machine for desc.format.
*/
int
d_desc_write(
    struct dj_ostream*         _os,
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _style
)
{
    struct dj_desc_output out = { 0 };
    uint32_t              style = 0u;
    const int             units = ( (D_CFG_DESC_UNITS) &&
                                    (_type != NULL) &&
                                    (_type->unit_count != 0u) );
    const int             facts = ( (D_CFG_DESC_FACTS) &&
                                    (_type != NULL) &&
                                    ( (_type->field_count != 0u) ||
                                      (_type->contents != NULL) ) );

    if ( (_os == NULL) ||
         (_type == NULL) ||
         (_object == NULL) )
    {
        return -1;
    }

    style = (_style == D_DESC_CHOICE_OPTION) ? d_desc_option_style(_type)
                                             : _style;
    style = ( (style == D_DESC_STYLE_UNITS) &&
              (units == 0) &&
              (facts != 0) )
                ? D_DESC_STYLE_FACTS
          : ( (style == D_DESC_STYLE_FACTS) &&
              (facts == 0) &&
              (units != 0) )
                ? D_DESC_STYLE_UNITS
                : style;

    if (style == D_DESC_STYLE_UNITS)
    {
        const int said = d_desc_units_say(_type,
                                          _object,
                                          D_DESC_RING_OPTION,
                                          D_DESC_LAYERS_OPTION,
                                          D_DESC_CAPITAL,
                                          d_desc_put_ostream,
                                          _os);

        if (said == 0)
        {
            (void)d_ostream_write_char(_os,
                                       '\n');
        }

        return (said < 0) ? -1 : ((d_ostream_is_ok(_os) != 0) ? 0 : 1);
    }

    const uint32_t flags =
        d_internal_desc_flags(d_desc_option_format(_type));

    if (d_desc_output_init(&out,
                           _os,
                           _type,
                           D_DESC_CHOICE_OPTION,
                           flags) != 0)
    {
        return -1;
    }

    if (d_desc_run_facts(&out.sink,
                         _type,
                         _object) < 0)
    {
        return -1;
    }

    return (d_ostream_is_ok(_os) != 0) ? 0 : 1;
}

/*
d_desc_write_with
  d_desc_write_shaped with no shape.
*/
int
d_desc_write_with(
    struct dj_ostream*         _os,
    const struct dj_desc_type* _scope,
    fn_desc_describer          _facts,
    fn_desc_text_describer     _text,
    const void*                _object
)
{
    return d_desc_write_shaped(_os,
                               _scope,
                               _facts,
                               _text,
                               _object,
                               NULL);
}

/*
d_desc_write_shaped
  desc.form for the scope chooses the describer, and a form whose describer is
`NULL` falls to the other. The machine is desc.format's, its shape the one
given; the describer's own answer is not kept, only whether the stream is still
sound.
*/
int
d_desc_write_shaped(
    struct dj_ostream*         _os,
    const struct dj_desc_type* _scope,
    fn_desc_describer          _facts,
    fn_desc_text_describer     _text,
    const void*                _object,
    const char*                _shape
)
{
    struct dj_desc_output out = { 0 };
    uint32_t              form = d_desc_option_form(_scope);

    if ( (_os == NULL) ||
         ( (_facts == NULL) &&
           (_text == NULL) ) )
    {
        return -1;
    }

    form = ( (form == D_DESC_FORM_TEXT) &&
             (_text == NULL) )
               ? D_DESC_FORM_FACTS
         : ( (form == D_DESC_FORM_FACTS) &&
             (_facts == NULL) )
               ? D_DESC_FORM_TEXT
               : form;

    const uint32_t flags =
        d_internal_desc_flags(d_desc_option_format(_scope));

    if (d_desc_output_init(&out,
                           _os,
                           _scope,
                           D_DESC_CHOICE_OPTION,
                           flags) != 0)
    {
        return -1;
    }

    d_desc_output_shape(&out,
                        _shape);
    (void)((form == D_DESC_FORM_TEXT)
               ? d_desc_run_text(&out.sink,
                                 _text,
                                 _object)
               : d_desc_run(&out.sink,
                            _facts,
                            _object));

    return (d_ostream_is_ok(_os) != 0) ? 0 : 1;
}
