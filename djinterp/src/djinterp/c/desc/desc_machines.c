/*******************************************************************************
* djinterp [desc]                                                desc_machines.c
*
*   desc's text, JSON and collecting machines, and describing to a stream as
* the options say. Every key and value a machine writes goes through the
* stream's writer of values (d_ostream_write_value), so JSON is escaped by
* the stream's one escaper; a text describer's words, which arrive in
* pieces, are escaped by it too, a piece at a time, without its quotes.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_machines.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_machines.h"  // corresponding header

// std
#include <errno.h>   // EILSEQ
#include <stddef.h>  // NULL, size_t
#include <string.h>  // strlen
// djinterp
#include "../../../../inc/djinterp/c/text/ostream_template.h"  // values
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint8_t,
                                                       // uint32_t, uint64_t


//==============================================================================
// 1.  WRITING
//==============================================================================

// D_INTERNAL_DESC_CHUNK
//   constant: the most bytes of a text describer's words escaped at once;
// six times it, and two quotes, fit the scratch stream.
#define D_INTERNAL_DESC_CHUNK  128u

// D_INTERNAL_DESC_PENDING
//   constant: the text machine's `open` bit for a report line not yet ended.
#define D_INTERNAL_DESC_PENDING  0x1u

// D_INTERNAL_DESC_QUOTED
//   constant: the text machine's `open` bit for a quoted text value not yet
// closed.
#define D_INTERNAL_DESC_QUOTED  0x2u

// D_INTERNAL_DESC_WRITERS
//   constant: 1 when a machine that writes - text or JSON - is built.
#define D_INTERNAL_DESC_WRITERS                                                \
    ( D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT) ||                              \
      D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON) )

#if D_INTERNAL_DESC_WRITERS
/**
 * @brief Writes one value, raw or converted, by the stream.
 *
 * @param[in,out] _os       the stream written to.
 * @param[in]     _value    the value.
 * @param[in]     _convert  how the stream converts it, D_OSTREAM_CONVERT_*.
 * @param[in]     _utf8     the value's own choice for invalid UTF-8,
 *                          D_OSTREAM_SPEC_UTF8_*, or 0 for the stream's.
 */
static
void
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

#if ( (D_CFG_DESC_TEXT) &&                                                     \
      (D_INTERNAL_DESC_WRITERS) )
/**
 * @brief Writes words escaped as a JSON string's inside, without its quotes.
 *
 * @note Each piece of at most D_INTERNAL_DESC_CHUNK bytes, cut where a UTF-8
 *       character starts, is written by the stream's escaper into a scratch
 *       stream, and what lies between its quotes is copied out.
 *
 * @param[in,out] _os    the stream written to.
 * @param[in]     _text  the words.
 * @param[in]     _size  the words' length in bytes.
 * @param[in]     _utf8  the value's own choice for invalid UTF-8,
 *                       D_OSTREAM_SPEC_UTF8_*, or 0 for the stream's.
 */
static
void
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

    // a chunk at a time, each escaped in the scratch
    while (at < _size)
    {
        size_t take = _size - at;

        // a cut never falls inside a character: back off its continuations
        if (take > D_INTERNAL_DESC_CHUNK)
        {
            take = D_INTERNAL_DESC_CHUNK;

            // never cut a UTF-8 character: back off to its lead byte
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

        // text that is not UTF-8 fails the stream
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
        size_t used = d_ostream_fixed_length(&fixed);

        // the escaped chunk without its quotes, when it fit whole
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

/**
 * @brief Writes what a carry holds, as it is: the start of a character the
 *        text never finished, which the stream's choice for invalid UTF-8
 *        then judges.
 *
 * @param[in,out] _os     the stream written to.
 * @param[in,out] _carry  the carry; 0 on return.
 * @param[in]     _utf8   as d_internal_desc_inner's.
 */
static
void
d_internal_desc_carry_flush(
    struct dj_ostream* _os,
    uint32_t*          _carry,
    uint8_t            _utf8
)
{
    char         bytes[3] = { 0 };
    const size_t count    = (size_t)(*_carry & 0xFFu);

    for (size_t index = 0u; index < count; ++index)
    {
        bytes[index] = (char)((*_carry >> (8u * (index + 1u))) & 0xFFu);
    }

    // nothing held writes nothing
    if (count != 0u)
    {
        d_internal_desc_inner(_os,
                              bytes,
                              count,
                              _utf8);
    }

    *_carry = 0u;

    return;
}

/**
 * @brief The bytes a UTF-8 character takes, by its first byte: 1 for ASCII,
 *        and for a byte that starts no character.
 *
 * @param[in] _lead  the character's first byte.
 * @return 1 to 4.
 */
static
size_t
d_internal_desc_utf8_length(
    unsigned char _lead
)
{
    return ( (_lead >= 0xC2u) &&
             (_lead <= 0xDFu) ) ? 2u
         : ( (_lead >= 0xE0u) &&
             (_lead <= 0xEFu) ) ? 3u
         : ( (_lead >= 0xF0u) &&
             (_lead <= 0xF4u) ) ? 4u
                                : 1u;
}

/**
 * @brief Holds the first bytes of a character a piece cut: their count in the
 *        low byte, the bytes above it, the first lowest.
 *
 * @param[in] _bytes  the bytes, 1 to 3.
 * @param[in] _count  how many.
 * @return the carry.
 */
static
uint32_t
d_internal_desc_carry_pack(
    const char* _bytes,
    size_t      _count
)
{
    uint32_t carry = (uint32_t)_count;

    for (size_t index = 0u; index < _count; ++index)
    {
        carry |= (uint32_t)(unsigned char)_bytes[index] << (8u * (index + 1u));
    }

    return carry;
}

/**
 * @brief d_internal_desc_inner for one piece of a text that comes in pieces:
 *        a character the last piece cut is finished from this one's first
 *        bytes, and one this piece cuts at its end is held for the next.
 *
 * @param[in,out] _os     the stream written to.
 * @param[in]     _text   the piece.
 * @param[in]     _size   its length in bytes.
 * @param[in]     _utf8   as d_internal_desc_inner's.
 * @param[in,out] _carry  the character held between pieces.
 */
static
void
d_internal_desc_inner_piece(
    struct dj_ostream* _os,
    const char*        _text,
    size_t             _size,
    uint8_t            _utf8,
    uint32_t*          _carry
)
{
    char   held[4] = { 0 };
    size_t count   = (size_t)(*_carry & 0xFFu);
    size_t at      = 0u;
    size_t end     = _size;
    size_t lead    = _size;

    // a character the last piece cut, finished from this one's first bytes
    if (count != 0u)
    {
        size_t whole = 0u;

        for (size_t index = 0u; index < count; ++index)
        {
            held[index] = (char)((*_carry >> (8u * (index + 1u))) & 0xFFu);
        }

        whole = d_internal_desc_utf8_length((unsigned char)held[0]);

        while ( (count < whole)  &&
                (at < _size)     &&
                ((((unsigned char)_text[at]) & 0xC0u) == 0x80u) )
        {
            held[count++] = _text[at++];
        }

        // still cut, and the piece spent: held on for the next
        if ( (count < whole) &&
             (at == _size) )
        {
            *_carry = d_internal_desc_carry_pack(held,
                                                 count);

            return;
        }

        // whole, or broken off by a byte that continues nothing: as it is
        d_internal_desc_inner(_os,
                              held,
                              count,
                              _utf8);
        *_carry = 0u;
    }

    // the piece's last character's first byte, three bytes back at most
    while ( (lead > at)            &&
            ((_size - lead) < 3u)  &&
            ((((unsigned char)_text[lead - 1u]) & 0xC0u) == 0x80u) )
    {
        --lead;
    }

    // a character this piece cuts at its end: held for the next
    if ( (lead > at) &&
         ((_size - (lead - 1u)) <
          d_internal_desc_utf8_length((unsigned char)_text[lead - 1u])) )
    {
        end = lead - 1u;
    }

    d_internal_desc_inner(_os,
                          _text + at,
                          end - at,
                          _utf8);

    // what it held back
    if (end < _size)
    {
        *_carry = d_internal_desc_carry_pack(_text + end,
                                             _size - end);
    }

    return;
}
#endif  // D_CFG_DESC_TEXT && D_INTERNAL_DESC_WRITERS

#if ( (!(D_CFG_DESC_TEXT)) &&                                                  \
      (D_INTERNAL_DESC_WRITERS) )
/**
 * @brief With no text describers, no text is ever open: nothing is held, and
 *        nothing is written.
 *
 * @param[in]     _os     unused.
 * @param[in,out] _carry  the carry; 0 on return.
 * @param[in]     _utf8   unused.
 */
static
void
d_internal_desc_carry_flush(
    struct dj_ostream* _os,
    uint32_t*          _carry,
    uint8_t            _utf8
)
{
    (void)_os;
    (void)_utf8;
    *_carry = 0u;

    return;
}
#endif  // !D_CFG_DESC_TEXT && D_INTERNAL_DESC_WRITERS


//==============================================================================
// 2.  THE TEXT MACHINE
//==============================================================================

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)

// dj_internal_desc_truths
//   variable: each kind of truth's words, for D_DESC_TEXT_SHOW_TRUTH.
static const char* const dj_internal_desc_truths[] =
{
    "guaranteed", "implementation", "build", "run time", "observed"
};

// dj_internal_desc_layers
//   variable: each layer's name, for D_DESC_TEXT_SHOW_LAYER.
static const char* const dj_internal_desc_layers[] =
{
    "identity", "type", "state", "intent", "policy", "health",
    "provenance", "contents", "cost"
};

/**
 * @brief Ends what a text describer left open: a quoted value, or a report's
 *        line.
 *
 * @param[in,out] _state  the text machine's state.
 */
static
void
d_internal_desc_text_close(
    struct dj_desc_text_state* _state
)
{
    // a quoted text left open is closed, a character it cut written first
    if ((_state->open & D_INTERNAL_DESC_QUOTED) != 0u)
    {
        d_internal_desc_carry_flush(_state->os,
                                    &_state->carry,
                                    0u);
        (void)d_ostream_write_char(_state->os,
                                   '"');
    }

    // a line of text left open is ended
    if ((_state->open & D_INTERNAL_DESC_PENDING) != 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   '\n');
    }

    _state->open = 0u;

    return;
}

/**
 * @brief Writes a line's key: the open levels' keys, then the fact's, joined
 *        by '.'.
 *
 * @param[in,out] _state  the text machine's state.
 * @param[in]     _key    the fact's key.
 */
static
void
d_internal_desc_text_path(
    struct dj_desc_text_state* _state,
    const char*                _key
)
{
    const uint32_t levels = (_state->depth < D_DESC_TEXT_PATH_MAX)
                                ? _state->depth : D_DESC_TEXT_PATH_MAX;

    // after the first fact, a space between
    if (_state->written != 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   ' ');
    }

    // each level of the path, its key and a dot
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
 * @param[in] _value  the value, a text.
 * @return 1 when it needs none; else 0.
 */
static
int
d_internal_desc_text_bare(
    const struct dj_ostream_value* _value
)
{
    // an empty text needs its quotes
    if (_value->size == 0u)
    {
        return 0;
    }

    // each byte, until one needs quotes
    for (size_t at = 0u; at < _value->size; ++at)
    {
        const unsigned char c = (unsigned char)_value->text[at];

        // a space, a control, =, a quote or a backslash needs quotes
        if ( (c <= 0x20u)  ||
             (c == 0x7Fu)  ||
             (c == '=')    ||
             (c == '"')    ||
             (c == '\\') )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Writes a report's name for a fact or a level: the label, or the key
 *        when asked or when there is none; with its layer before it when
 *        asked.
 *
 * @param[in,out] _state  the text machine's state.
 * @param[in]     _key    the fact's or the level's key.
 * @param[in]     _label  its label, or null.
 * @param[in]     _layer  its layer.
 * @param[in]     _colon  nonzero for a level, whose name ends in a colon.
 */
static
void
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

    // the layer, where the flags show it
    if ( ((_state->flags & D_DESC_TEXT_SHOW_LAYER) != 0u) &&
         (_layer < (uint32_t)D_DESC_LAYER_COUNT) )
    {
        (void)d_ostream_write_char(_state->os,
                                   '[');
        (void)d_ostream_write_cstr(_state->os,
                                   dj_internal_desc_layers[_layer]);
        (void)d_ostream_write(_state->os,
                              "] ",
                              2u);
    }

    (void)d_ostream_write_cstr(_state->os,
                               name);

    // no column to align to: the colon follows the name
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
 * @brief The text machine's begin: no level open, nothing written.
 *
 * @param[in,out] _context  the text machine's state, a dj_desc_text_state.
 * @return 0, always.
 */
static
int
d_internal_desc_text_begin(
    void* _context
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    state->depth   = 0u;
    state->written = 0u;
    state->open    = 0u;
    state->carry   = 0u;

    return 0;
}

/**
 * @brief The text machine's fact: in a line, its dotted key, '=' and its
 *        value, quoted when it must be; in a report, its name, its value and
 *        its truth when asked, a line of its own.
 *
 * @param[in,out] _context  the text machine's state, a dj_desc_text_state.
 * @param[in]     _fact     the fact.
 * @return 0 to go on; 1 when the stream has failed.
 */
static
int
d_internal_desc_text_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    d_internal_desc_text_close(state);

    // on one line, each fact carries its path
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

        // a fact less than guaranteed says so, where the flags show it
        if ( ((state->flags & D_DESC_TEXT_SHOW_TRUTH) != 0u) &&
             (_fact->truth <= (uint8_t)D_DESC_TRUTH_OBSERVED) )
        {
            (void)d_ostream_write(state->os,
                                  " (",
                                  2u);
            (void)d_ostream_write_cstr(state->os,
                                       dj_internal_desc_truths[_fact->truth]);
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
 *        in a report, the level's name and a colon, a line of its own.
 *
 * @param[in,out] _context  the text machine's state, a dj_desc_text_state.
 * @param[in]     _key      the level's key.
 * @param[in]     _label    the level's label, or null.
 * @param[in]     _depth    the level's depth.
 * @return 0 to go on; 1 when the stream has failed.
 */
static
int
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

    // on one line, the key joins the path, as deep as it can hold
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
 * @brief The text machine's leave: what was open is closed, and the depth goes
 *        back.
 *
 * @param[in,out] _context  the text machine's state, a dj_desc_text_state.
 * @param[in]     _depth    the depth left to.
 * @return 0, always.
 */
static
int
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
 * @brief The text machine's text: in a line, a quoted text value, opened at
 *        its first piece; in a report, the words, indented at a line's start.
 *
 * @param[in,out] _context  the text machine's state, a dj_desc_text_state.
 * @param[in]     _text     the words.
 * @param[in]     _size     the words' length in bytes.
 * @return 0 to go on; 1 when the stream has failed.
 */
static
int
d_internal_desc_text_text(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    // an empty text writes nothing
    if (_size == 0u)
    {
        return 0;
    }

    // on one line, a text is one quoted value
    if (state->preset == D_DESC_TEXT_LINE)
    {
        // the quote opens once, before the text's first piece
        if ((state->open & D_INTERNAL_DESC_QUOTED) == 0u)
        {
            d_internal_desc_text_path(state,
                                      "text");
            (void)d_ostream_write_char(state->os,
                                       '"');
            state->open |= D_INTERNAL_DESC_QUOTED;
        }

        d_internal_desc_inner_piece(state->os,
                                    _text,
                                    _size,
                                    0u,
                                    &state->carry);
    }
    else
    {
        // a new line of text starts at its depth's indent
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
 * @brief The text machine's end: what was open is closed, and a line that
 *        asked for it ends in a line break.
 *
 * @param[in,out] _context  the text machine's state, a dj_desc_text_state.
 */
static
void
d_internal_desc_text_end(
    void* _context
)
{
    struct dj_desc_text_state* const state =
        (struct dj_desc_text_state*)_context;

    d_internal_desc_text_close(state);

    // the line ends with a newline, when asked for and something was written
    if ( (state->preset == D_DESC_TEXT_LINE)           &&
         ((state->flags & D_DESC_TEXT_NEWLINE) != 0u)  &&
         (state->written != 0u) )
    {
        (void)d_ostream_write_char(state->os,
                                   '\n');
    }

    return;
}

// dj_internal_desc_text_machine
//   variable: the text machine's operations. A list is a level to it, each
// item under its key.
static const struct dj_desc_machine dj_internal_desc_text_machine =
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
    d_internal_desc_text_end,
    NULL
};

#endif  // D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)

/*
d_desc_text_init
  Sets the state's stream, preset and switches; a preset other than the line is
the report. No level is open, nothing is written, and the path is empty; keys
are padded to 20 columns.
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
    _state->carry     = 0u;

    // the path starts empty
    for (uint32_t level = 0u; level < D_DESC_TEXT_PATH_MAX; ++level)
    {
        _state->path[level] = NULL;
    }

    return;
}

/*
d_desc_text_machine
  The text machine's operations, static; null when it is not built.
*/
const struct dj_desc_machine*
d_desc_text_machine(void)
{
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_TEXT)
    return &dj_internal_desc_text_machine;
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
 * @brief Writes a key as a JSON string.
 *
 * @param[in,out] _os    the stream written to.
 * @param[in]     _key   the key.
 * @param[in]     _utf8  the value's own choice for invalid UTF-8,
 *                       D_OSTREAM_SPEC_UTF8_*, or 0 for the stream's.
 */
static
void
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
 * @brief The JSON machine's own choice for invalid UTF-8 (the log's decision
 *        52).
 *
 * @param[in] _state  the JSON machine's state.
 * @return the choice as a value's D_OSTREAM_SPEC_UTF8_*; 0 leaves it to the
 *         stream.
 */
static
uint8_t
d_internal_desc_json_utf8(
    const struct dj_desc_json_state* _state
)
{
    // invalid UTF-8 refused, when the flags say so
    if ((_state->flags & D_DESC_JSON_UTF8_REFUSE) != 0u)
    {
        return (uint8_t)D_OSTREAM_SPEC_UTF8_REFUSE;
    }

    return ((_state->flags & D_DESC_JSON_UTF8_REPLACE) != 0u)
               ? (uint8_t)D_OSTREAM_SPEC_UTF8_REPLACE : 0u;
}

/**
 * @brief In pretty output, writes a line break and the indent of a level.
 *
 * @param[in,out] _state  the JSON machine's state.
 * @param[in]     _level  the level indented to.
 */
static
void
d_internal_desc_json_line(
    struct dj_desc_json_state* _state,
    uint32_t                   _level
)
{
    // pretty output: each member on a line of its own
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
 *        comma unless it is the first, then its key and a colon, which an
 *        item of a list has not.
 *
 * @param[in,out] _state  the JSON machine's state.
 * @param[in]     _key    the member's key.
 */
static
void
d_internal_desc_json_member(
    struct dj_desc_json_state* _state,
    const char*                _key
)
{
    const uint64_t bit = (uint64_t)1u << _state->depth;

    // a text left open is closed first, a character it cut written first
    if (_state->text != 0u)
    {
        d_internal_desc_carry_flush(_state->os,
                                    &_state->carry,
                                    d_internal_desc_json_utf8(_state));
        (void)d_ostream_write_char(_state->os,
                                   '"');
        _state->text = 0u;
    }

    // a comma before every member but its level's first
    if ((_state->empty & bit) == 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   ',');
    }

    _state->empty &= ~bit;
    d_internal_desc_json_line(_state,
                              _state->depth + 1u);

    // an item of a list is its value alone
    if ((_state->lists & bit) != 0u)
    {
        return;
    }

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
 * @brief Writes a value: an integer as a string when asked, a real that is not
 *        finite as its name when asked, and otherwise as the stream's JSON
 *        writes it.
 *
 * @param[in,out] _state  the JSON machine's state.
 * @param[in]     _value  the value.
 */
static
void
d_internal_desc_json_value(
    struct dj_desc_json_state*     _state,
    const struct dj_ostream_value* _value
)
{
    // an integer as a string, when the flags ask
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
    if ( (_value->kind == (int32_t)D_OSTREAM_VALUE_REAL)          &&
         ((_state->flags & D_DESC_JSON_NONFINITE_STRINGS) != 0u)  &&
         ( (_value->real != _value->real)           ||
           (_value->real > 1.7976931348623157e308)  ||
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
 * @brief The JSON machine's begin: the object's '{', unless bare, and its
 *        format member when a shape is set.
 *
 * @param[in,out] _context  the JSON machine's state, a dj_desc_json_state.
 * @return 0, always.
 */
static
int
d_internal_desc_json_begin(
    void* _context
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    state->depth = 0u;
    state->empty = 1u;
    state->lists = 0u;
    state->text  = 0u;

    // the outer brace, unless the output is bare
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
 * @param[in,out] _context  the JSON machine's state, a dj_desc_json_state.
 * @param[in]     _fact     the fact.
 * @return 0 to go on; 1 when the stream has failed.
 */
static
int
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
 * @brief Opens a member whose value is an object or an array.
 *
 * @param[in,out] _state  the JSON machine's state.
 * @param[in]     _key    the level's key.
 * @param[in]     _depth  the level's depth.
 * @param[in]     _list   1 for an array; 0 for an object.
 * @return 0 to go on; 1 past D_INTERNAL_DESC_JSON_LEVELS levels, or when the
 *         stream has failed.
 */
static
int
d_internal_desc_json_open(
    struct dj_desc_json_state* _state,
    const char*                _key,
    uint32_t                   _depth,
    uint32_t                   _list
)
{
    _state->depth = _depth;

    // deeper than it can track: refused
    if (_depth >= D_INTERNAL_DESC_JSON_LEVELS)
    {
        return 1;
    }

    d_internal_desc_json_member(_state,
                                _key);
    (void)d_ostream_write_char(_state->os,
                               (_list != 0u) ? '[' : '{');
    _state->depth  = _depth + 1u;
    _state->empty |= (uint64_t)1u << _state->depth;
    _state->lists &= ~((uint64_t)1u << _state->depth);
    _state->lists |= (uint64_t)_list << _state->depth;

    return (d_ostream_is_ok(_state->os) != 0) ? 0 : 1;
}

/**
 * @brief The JSON machine's enter: a member whose value is an object, opened.
 *
 * @param[in,out] _context  the JSON machine's state, a dj_desc_json_state.
 * @param[in]     _key      the level's key.
 * @param[in]     _label    the level's label, or null.
 * @param[in]     _depth    the level's depth.
 * @return as d_internal_desc_json_open.
 */
static
int
d_internal_desc_json_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    (void)_label;

    return d_internal_desc_json_open((struct dj_desc_json_state*)_context,
                                     _key,
                                     _depth,
                                     0u);
}

/**
 * @brief The JSON machine's enter_list: a member whose value is an array,
 *        opened.
 *
 * @param[in,out] _context  the JSON machine's state, a dj_desc_json_state.
 * @param[in]     _key      the list's key.
 * @param[in]     _label    the list's label, or null.
 * @param[in]     _depth    the list's depth.
 * @return as d_internal_desc_json_open.
 */
static
int
d_internal_desc_json_enter_list(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    (void)_label;

    return d_internal_desc_json_open((struct dj_desc_json_state*)_context,
                                     _key,
                                     _depth,
                                     1u);
}

/**
 * @brief The JSON machine's leave: an open text value closed, then the level's
 *        object or array.
 *
 * @param[in,out] _context  the JSON machine's state, a dj_desc_json_state.
 * @param[in]     _depth    the depth left to.
 * @return 0 to go on; 1 when the stream has failed.
 */
static
int
d_internal_desc_json_leave(
    void*    _context,
    uint32_t _depth
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;
    const uint64_t bit = (uint64_t)1u << (_depth + 1u);

    // a text left open is closed first, a character it cut written first
    if (state->text != 0u)
    {
        d_internal_desc_carry_flush(state->os,
                                    &state->carry,
                                    d_internal_desc_json_utf8(state));
        (void)d_ostream_write_char(state->os,
                                   '"');
        state->text = 0u;
    }

    // a level with members ends on a line of its own
    if ((state->empty & bit) == 0u)
    {
        d_internal_desc_json_line(state,
                                  _depth + 1u);
    }

    (void)d_ostream_write_char(state->os,
                               ((state->lists & bit) != 0u) ? ']' : '}');
    state->depth = _depth;

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}

#if D_CFG_DESC_TEXT
/**
 * @brief The JSON machine's text: a "text" member's string, opened at its
 *        first piece.
 *
 * @param[in,out] _context  the JSON machine's state, a dj_desc_json_state.
 * @param[in]     _text     the words.
 * @param[in]     _size     the words' length in bytes.
 * @return 0 to go on; 1 when the stream has failed.
 */
static
int
d_internal_desc_json_text(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    // the text's member opens before its first piece
    if (state->text == 0u)
    {
        d_internal_desc_json_member(state,
                                    "text");
        (void)d_ostream_write_char(state->os,
                                   '"');
        state->text = 1u;
    }

    d_internal_desc_inner_piece(state->os,
                                _text,
                                _size,
                                d_internal_desc_json_utf8(state),
                                &state->carry);

    return (d_ostream_is_ok(state->os) != 0) ? 0 : 1;
}
#endif  // D_CFG_DESC_TEXT

/**
 * @brief The JSON machine's end: an open text value and every open level
 *        closed, then the object, unless bare, and a line break when asked.
 *
 * @param[in,out] _context  the JSON machine's state, a dj_desc_json_state.
 */
static
void
d_internal_desc_json_end(
    void* _context
)
{
    struct dj_desc_json_state* const state =
        (struct dj_desc_json_state*)_context;

    // a text left open is closed first, a character it cut written first
    if (state->text != 0u)
    {
        d_internal_desc_carry_flush(state->os,
                                    &state->carry,
                                    d_internal_desc_json_utf8(state));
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

    // the outer brace closes, unless the output is bare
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

    // a newline after it all, when asked for
    if ((state->flags & D_DESC_JSON_NEWLINE) != 0u)
    {
        (void)d_ostream_write_char(state->os,
                                   '\n');
    }

    return;
}

// dj_internal_desc_json_machine
//   variable: the JSON machine's operations.
static const struct dj_desc_machine dj_internal_desc_json_machine =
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
    d_internal_desc_json_end,
    d_internal_desc_json_enter_list
};

#endif  // D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)

/*
d_desc_json_init
  Sets the state's stream and switches; no shape, no level open, and the object
empty.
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
    _state->lists    = 0u;
    _state->text     = 0u;
    _state->carry    = 0u;

    return;
}

/*
d_desc_json_shape
  Sets the shape the next begin writes as its format member; null for none.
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
  The JSON machine's operations, static; null when it is not built.
*/
const struct dj_desc_machine*
d_desc_json_machine(void)
{
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)
    return &dj_internal_desc_json_machine;
#else
    return NULL;
#endif
}


//==============================================================================
// 4.  THE COLLECTING MACHINE
//==============================================================================

#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)

/**
 * @brief The collecting machine's fact: kept while there is room, else counted
 *        as dropped.
 *
 * @param[in,out] _context  the collecting machine's state, a
 *                          dj_desc_collect_state.
 * @param[in]     _fact     the fact.
 * @return 0, always: a full collector drops, and does not stop.
 */
static
int
d_internal_desc_collect_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_desc_collect_state* const state =
        (struct dj_desc_collect_state*)_context;

    // a fact kept while there is room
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
 * @brief Keeps a level opened, or a list, as an item of its own: its key,
 *        label and depth, while there is room.
 *
 * @param[in,out] _state  the collecting machine's state.
 * @param[in]     _key    the level's key.
 * @param[in]     _label  the level's label, or null.
 * @param[in]     _depth  the level's depth.
 * @param[in]     _kind   D_DESC_ITEM_ENTER or D_DESC_ITEM_LIST.
 */
static
void
d_internal_desc_collect_open(
    struct dj_desc_collect_state* _state,
    const char*                   _key,
    const char*                   _label,
    uint32_t                      _depth,
    uint32_t                      _kind
)
{
    // once full, nothing more is kept, so a level left out holds nothing
    if (_state->count < _state->capacity)
    {
        struct dj_desc_item* const item = &_state->items[_state->count];

        item->fact.key        = _key;
        item->fact.label      = _label;
        item->fact.value      = d_ostream_value_none();
        item->fact.depth      = _depth;
        item->fact.layer      = (uint16_t)D_DESC_LAYER_CONTENTS;
        item->fact.importance = 0u;
        item->fact.truth      = (uint8_t)D_DESC_TRUTH_OBSERVED;
        item->kind            = _kind;
        ++_state->count;
    }

    return;
}

/**
 * @brief The collecting machine's enter: the level, kept as an item.
 *
 * @param[in,out] _context  the collecting machine's state, a
 *                          dj_desc_collect_state.
 * @param[in]     _key      the level's key.
 * @param[in]     _label    the level's label, or null.
 * @param[in]     _depth    the level's depth.
 * @return 0, always.
 */
static
int
d_internal_desc_collect_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    d_internal_desc_collect_open((struct dj_desc_collect_state*)_context,
                                 _key,
                                 _label,
                                 _depth,
                                 D_DESC_ITEM_ENTER);

    return 0;
}

/**
 * @brief The collecting machine's enter_list: the list, kept as an item.
 *
 * @param[in,out] _context  the collecting machine's state, a
 *                          dj_desc_collect_state.
 * @param[in]     _key      the list's key.
 * @param[in]     _label    the list's label, or null.
 * @param[in]     _depth    the list's depth.
 * @return 0, always.
 */
static
int
d_internal_desc_collect_enter_list(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    d_internal_desc_collect_open((struct dj_desc_collect_state*)_context,
                                 _key,
                                 _label,
                                 _depth,
                                 D_DESC_ITEM_LIST);

    return 0;
}

// dj_internal_desc_collect_machine
//   variable: the collecting machine's operations; text arrives as facts.
static const struct dj_desc_machine dj_internal_desc_collect_machine =
{
    NULL,
    d_internal_desc_collect_fact,
    d_internal_desc_collect_enter,
    NULL,
    NULL,
    NULL,
    d_internal_desc_collect_enter_list
};

#endif  // D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)

/*
d_desc_collect_init
  Points the state at the caller's items; with no items there is no room.
Nothing is kept, and nothing dropped, yet.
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
  The collecting machine's operations, static; null when it is not built.
*/
const struct dj_desc_machine*
d_desc_collect_machine(void)
{
#if D_DESC_MACHINE_BUILT(D_DESC_FORMAT_COLLECT)
    return &dj_internal_desc_collect_machine;
#else
    return NULL;
#endif
}

/**
 * @brief The operation of a machine that opens a collected level: enter, or
 *        for a list enter_list, where the machine has it.
 *
 * @param[in] _machine  the machine.
 * @param[in] _kind     the item's kind, D_DESC_ITEM_ENTER or
 *                      D_DESC_ITEM_LIST.
 * @return the operation; null when the machine has none.
 */
static
fn_desc_enter
d_internal_desc_replay_enter(
    const struct dj_desc_machine* _machine,
    uint32_t                      _kind
)
{
    return ( (_kind == D_DESC_ITEM_LIST) &&
             (_machine->enter_list != NULL) ) ? _machine->enter_list
                                              : _machine->enter;
}

/*
d_desc_replay
  Each level closed where the depth falls back, before the item that falls
back to it; the rest closed at the end.
*/
int
d_desc_replay(
    const struct dj_desc_collect_state* _state,
    const struct dj_desc_machine*       _machine,
    void*                               _context
)
{
    uint32_t depth = 0u;

    // no state or no machine: nothing to replay
    if ( (_state == NULL) ||
         (_machine == NULL) )
    {
        return 0;
    }

    // each kept item in order, to the machine
    for (size_t index = 0u; index < _state->count; ++index)
    {
        const struct dj_desc_item* const item = &_state->items[index];

        // leave the levels the next item is above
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

        // an item that enters a level, or a list
        if (item->kind != D_DESC_ITEM_FACT)
        {
            const fn_desc_enter enter = d_internal_desc_replay_enter(
                                            _machine,
                                            item->kind);

            if ( (enter != NULL) &&
                 (enter(_context,
                        item->fact.key,
                        item->fact.label,
                        item->fact.depth) != 0) )
            {
                return 1;
            }

            depth = item->fact.depth + 1u;
        }
        // else a fact, which the machine may refuse
        else if ( (_machine->fact != NULL) &&
                  (_machine->fact(_context,
                                  &item->fact) != 0) )
        {
            return 1;
        }
    }

    // leave every level still open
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
  A put that writes the words to the stream its context is.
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
 * @brief desc.json_utf8's value as the JSON machine's switch.
 *
 * @param[in] _option  desc.json_utf8's value: 0 as the stream says, 1 replace,
 *                     2 refuse.
 * @return D_DESC_JSON_UTF8_REPLACE or _REFUSE; 0 for as the stream says.
 */
static
uint32_t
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
  Picks the format, as given or as desc.format says for the type, and sets its
machine's state up with the type's options: the text preset, or the JSON
switches for integers, numbers that are not finite and invalid UTF-8. The sink
takes the machine and desc.layers. A format whose machine is not built leaves
the sink without one.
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

    // an output and a stream are both needed
    if ( (_output == NULL) ||
         (_os == NULL) )
    {
        return -1;
    }

    // the text machine
    if (format == D_DESC_FORMAT_TEXT)
    {
        machine = d_desc_text_machine();
        d_desc_text_init(&_output->as.text,
                         _os,
                         d_desc_option_text(_type),
                         _flags);
        context = &_output->as.text;
    }
    // the JSON machine
    else if (format == D_DESC_FORMAT_JSON)
    {
        // desc.json_integers, desc.json_nonfinite and desc.json_utf8 add
        // their switches
        machine = d_desc_json_machine();
        d_desc_json_init(&_output->as.json,
                         _os,
                         _flags |
                         ((d_desc_option_json_integers(_type) != 0u)
                              ? D_DESC_JSON_INTEGER_STRINGS : 0u) |
                         ((d_desc_option_json_nonfinite(_type) != 0u)
                              ? D_DESC_JSON_NONFINITE_STRINGS : 0u) |
                         d_internal_desc_utf8_flags(
                             d_desc_option_json_utf8(_type)));
        context = &_output->as.json;
    }

    // no machine for the format: a sink that takes nothing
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
  Sets the JSON machine's shape; a text output has none.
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
 * @return D_DESC_JSON_NEWLINE for JSON; else D_DESC_TEXT_NEWLINE.
 */
static
uint32_t
d_internal_desc_flags(
    uint32_t _format
)
{
    return (_format == D_DESC_FORMAT_JSON) ? D_DESC_JSON_NEWLINE
                                           : D_DESC_TEXT_NEWLINE;
}

/*
d_desc_write
  Picks the style, as given or as desc.style says, falling back to the other
where the type has only it. Units are said as a sentence and a line break;
facts go through an output of the format the options choose, bracketed by its
machine's begin and end.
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
    const int             units = ( (D_CFG_DESC_UNITS)  &&
                                    (_type != NULL)     &&
                                    (_type->unit_count != 0u) );
    const int             facts = ( (D_CFG_DESC_FACTS)  &&
                                    (_type != NULL)     &&
                                    ( (_type->field_count != 0u) ||
                                      (_type->contents != NULL) ) );

    // a stream, a type and an object are all needed
    if ( (_os == NULL)    ||
         (_type == NULL)  ||
         (_object == NULL) )
    {
        return -1;
    }

    uint32_t style = (_style == D_DESC_CHOICE_OPTION)
                         ? d_desc_option_style(_type)
                         : _style;
    style = ( (style == D_DESC_STYLE_UNITS)  &&
              (units == 0)                   &&
              (facts != 0) )
                ? D_DESC_STYLE_FACTS
          : ( (style == D_DESC_STYLE_FACTS)  &&
              (facts == 0)                   &&
              (units != 0) )
                ? D_DESC_STYLE_UNITS
                : style;

    // the units' style: a sentence
    if (style == D_DESC_STYLE_UNITS)
    {
        const int said = d_desc_units_say(_type,
                                          _object,
                                          D_DESC_RING_OPTION,
                                          D_DESC_LAYERS_OPTION,
                                          D_DESC_CAPITAL,
                                          d_desc_put_ostream,
                                          _os);

        // a sentence said ends with a newline
        if (said == 0)
        {
            (void)d_ostream_write_char(_os,
                                       '\n');
        }

        return (said < 0) ? -1 : ((d_ostream_is_ok(_os) != 0) ? 0 : 1);
    }

    const uint32_t flags = d_internal_desc_flags(d_desc_option_format(_type));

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
  d_desc_write_shaped, with no shape.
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
  Picks the form, as desc.form says for the scope, falling back to the
describer there is; then runs it through an output of the format the options
choose, its shape set first.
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

    // a stream, and facts or a text, are needed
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

    const uint32_t flags = d_internal_desc_flags(d_desc_option_format(_scope));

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
