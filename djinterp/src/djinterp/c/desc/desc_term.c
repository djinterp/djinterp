/*******************************************************************************
* djinterp [desc]                                                    desc_term.c
*
*   desc's terms: made in an arena, copied, read from and written as
* s-expressions, compared, and searched for a part by its head. Symbols are the
* session's, through djinterp's interning table; symbol 0 is the empty name, so
* 0 is never a real one.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_term.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy, strlen
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t,
                                                       // uint16_t, uint32_t


//==============================================================================
// 1.  SYMBOLS
//==============================================================================

/*
d_desc_symbol
  The text is interned in the session's names, which keep their own copy. A
table that cannot grow answers 0, the empty name, which is never a real symbol;
so do a null session and a null text.
*/
uint32_t
d_desc_symbol(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size
)
{
    // a session and a text are both needed
    if ( (_session == NULL) ||
         (_text == NULL) )
    {
        return 0;
    }

    const uint32_t symbol = d_text_intern_add(_session->names,
                                              _text,
                                              _size);

    return (symbol == D_TEXT_INTERN_NONE) ? 0u : symbol;
}

/*
d_desc_symbol_find
  The session's names are searched and never grown: 0 for a text never interned.
*/
uint32_t
d_desc_symbol_find(
    const struct dj_desc* _session,
    const char*           _text,
    size_t                _size
)
{
    // a session and a text are both needed
    if ( (_session == NULL) ||
         (_text == NULL) )
    {
        return 0;
    }

    const uint32_t symbol = d_text_intern_find(_session->names,
                                               _text,
                                               _size);

    return (symbol == D_TEXT_INTERN_NONE) ? 0u : symbol;
}

/*
d_desc_symbol_text
  The symbol's text in the session's names: "" for one they do not hold, and for
every one without a session.
*/
const char*
d_desc_symbol_text(
    const struct dj_desc* _session,
    uint32_t              _symbol
)
{
    // no session: no text
    if (_session == NULL)
    {
        return "";
    }

    return d_text_intern_text(_session->names,
                              _symbol);
}


//==============================================================================
// 2.  MAKING AND COPYING
//==============================================================================

/*
d_desc_internal_term_new
  A term of the kind from the arena, which gives it zeroed: no flags, no symbol,
no items.
*/
struct dj_desc_term*
d_desc_internal_term_new(
    struct dj_arena* _arena,
    unsigned         _kind
)
{
    struct dj_desc_term* term = (struct dj_desc_term*)d_desc_internal_arena_get(
                                    _arena,
                                    sizeof(struct dj_desc_term));

    // a new term, its kind set and the rest zero
    if (term != NULL)
    {
        term->kind = (uint8_t)_kind;
    }

    return term;
}

/*
d_desc_internal_term_copy
  The term is copied whole into the arena, and so are a list's items, and a
word's senses in other domains, each in turn: a copy shares nothing with the
term. A copy the arena cannot finish is `NULL`, and what it made of it stays in
the arena.
*/
const struct dj_desc_term*
d_desc_internal_term_copy(
    struct dj_arena*           _arena,
    const struct dj_desc_term* _term
)
{
    const struct dj_desc_term**   items = NULL;

    // nothing to copy
    if (_term == NULL)
    {
        return NULL;
    }

    struct dj_desc_term* copy = d_desc_internal_term_new(_arena,
                                                         _term->kind);

    // a spent arena makes no copy
    if (copy == NULL)
    {
        return NULL;
    }

    *copy = *_term;

    // a list's items, or a word's senses in other domains
    if ( ( (_term->kind == D_DESC_TERM_LIST) ||
           (_term->flags & D_DESC_TERM_FLAG_SENSES) ) &&
         (_term->count != 0u) )
    {
        items = (const struct dj_desc_term**)d_desc_internal_arena_get(
                    _arena,
                    sizeof(*items) * _term->count);

        // a spent arena makes no list
        if (items == NULL)
        {
            return NULL;
        }

        // each item, copied in turn
        for (size_t i = 0; i < _term->count; ++i)
        {
            items[i] = d_desc_internal_term_copy(_arena,
                                                 _term->items[i]);

            // an item that could not be copied: no copy
            if (items[i] == NULL)
            {
                return NULL;
            }
        }

        copy->items = items;
    }

    return copy;
}

/*
d_desc_term_symbol
  A symbol term in the session's scratch, its name interned.
*/
const struct dj_desc_term*
d_desc_term_symbol(
    struct dj_desc* _session,
    const char*     _name
)
{
    // a session and a name are both needed
    if ( (_session == NULL) ||
         (_name == NULL) )
    {
        return NULL;
    }

    struct dj_desc_term* term = d_desc_internal_term_new(_session->scratch,
                                                         D_DESC_TERM_SYMBOL);

    if (term != NULL)
    {
        term->symbol = d_desc_symbol(_session,
                                     _name,
                                     strlen(_name));
    }

    return term;
}

/*
d_desc_term_integer
  A number term in the session's scratch: the integer as its digits, its
exponent 0.
*/
const struct dj_desc_term*
d_desc_term_integer(
    struct dj_desc* _session,
    int64_t         _value
)
{
    // no session: no term
    if (_session == NULL)
    {
        return NULL;
    }

    struct dj_desc_term* term = d_desc_internal_term_new(_session->scratch,
                                                         D_DESC_TERM_NUMBER);

    if (term != NULL)
    {
        term->number.digits = _value;
    }

    return term;
}

/*
d_desc_term_number
  A number term in the session's scratch, the number copied.
*/
const struct dj_desc_term*
d_desc_term_number(
    struct dj_desc*              _session,
    const struct dj_desc_number* _value
)
{
    // a session and a value are both needed
    if ( (_session == NULL) ||
         (_value == NULL) )
    {
        return NULL;
    }

    struct dj_desc_term* term = d_desc_internal_term_new(_session->scratch,
                                                         D_DESC_TERM_NUMBER);

    if (term != NULL)
    {
        term->number = *_value;
    }

    return term;
}

/*
d_desc_term_text
  A text term in the session's scratch, its text interned as a symbol is.
*/
const struct dj_desc_term*
d_desc_term_text(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size
)
{
    // a session and a text are both needed
    if ( (_session == NULL) ||
         (_text == NULL) )
    {
        return NULL;
    }

    struct dj_desc_term* term = d_desc_internal_term_new(_session->scratch,
                                                         D_DESC_TERM_TEXT);

    if (term != NULL)
    {
        term->symbol = d_desc_symbol(_session,
                                     _text,
                                     _size);
    }

    return term;
}

/*
d_desc_term_list
  A list term in the session's scratch. Its items are not copied, only their
places: an array of _count + 1 is made, and a null item refuses the list. More
than 0xFFFF items do not fit a term's count.
*/
const struct dj_desc_term*
d_desc_term_list(
    struct dj_desc*                   _session,
    const struct dj_desc_term* const* _items,
    size_t                            _count
)
{
    // a session, items where any are counted, and a count a list can hold
    if ( (_session == NULL)  ||
         ((_items == NULL) &&
          (_count != 0u))    ||
         (_count > 0xFFFFu) )
    {
        return NULL;
    }

    struct dj_desc_term* term = d_desc_internal_term_new(_session->scratch,
                                                         D_DESC_TERM_LIST);
    const struct dj_desc_term** items =
        (const struct dj_desc_term**)d_desc_internal_arena_get(
            _session->scratch,
            sizeof(*items) * (_count + 1u));

    // a spent arena makes no list
    if ( (term == NULL) ||
         (items == NULL) )
    {
        return NULL;
    }

    // each item must be a term
    for (size_t i = 0; i < _count; ++i)
    {
        if (_items[i] == NULL)
        {
            return NULL;
        }

        items[i] = _items[i];
    }

    term->count = (uint16_t)_count;
    term->items = items;

    return term;
}

/*
d_desc_term_keep
  d_desc_internal_term_copy into the session's keep, which outlives the scratch.
*/
const struct dj_desc_term*
d_desc_term_keep(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
)
{
    // no session: nothing to keep
    if (_session == NULL)
    {
        return NULL;
    }

    return d_desc_internal_term_copy(&_session->keep,
                                     _term);
}


//==============================================================================
// 3.  READING
//==============================================================================

// dj_internal_desc_sexp
//   struct: an s-expression being read.
struct dj_internal_desc_sexp
{
    struct dj_desc*   session;  // its symbols' names
    struct dj_arena*  arena;    // where the terms are made
    const char*       text;     // the text
    size_t            size;     // its size in bytes
    size_t            at;       // where reading stands
    int               slots;    // 1 when $1, $2... are slots, else 0
    int               depth;    // the lists open, 32 at most
};

/**
 * @brief Moves past white space: spaces, tabs and line ends.
 *
 * @param[in,out] _s  the reading.
 */
static void
d_internal_desc_sexp_space(
    struct dj_internal_desc_sexp* _s
)
{
    // spaces, tabs and line ends are passed over
    while ( (_s->at < _s->size) &&
            ( (_s->text[_s->at] == ' ')   ||
              (_s->text[_s->at] == '\t')  ||
              (_s->text[_s->at] == '\n')  ||
              (_s->text[_s->at] == '\r') ) )
    {
        ++_s->at;
    }

    return;
}

/**
 * @brief Whether a byte ends a bare word: white space, a parenthesis or a
 *        quote.
 *
 * @param[in] _c  the byte.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_sexp_stop(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\r')  ||
             (_c == '(')   ||
             (_c == ')')   ||
             (_c == '"') ) ? 1 : 0;
}

/**
 * @brief Reads a quoted text, its opening quote where the reading stands; a
 *        backslash keeps the byte after it.
 *
 * @param[in,out] _s  the reading; it ends past the closing quote.
 * @return a text term, its text interned; `NULL` when no quote closes it or the
 *         arena is spent.
 */
static const struct dj_desc_term*
d_internal_desc_sexp_text(
    struct dj_internal_desc_sexp* _s
)
{
    size_t                 n = 0;

    char* buffer = (char*)d_desc_internal_arena_get(_s->arena,
                                                    _s->size + 1u);

    // a spent arena reads no text
    if (buffer == NULL)
    {
        return NULL;
    }

    ++_s->at;

    // the text up to its closing quote
    while ( (_s->at < _s->size) &&
            (_s->text[_s->at] != '"') )
    {
        // a backslash keeps the byte after it
        if ( (_s->text[_s->at] == '\\') &&
             (_s->at + 1u < _s->size) )
        {
            ++_s->at;
        }

        buffer[n++] = _s->text[_s->at++];
    }

    // a text with no closing quote does not read
    if (_s->at >= _s->size)
    {
        return NULL;
    }

    ++_s->at;
    struct dj_desc_term* term = d_desc_internal_term_new(_s->arena,
                                                         D_DESC_TERM_TEXT);

    if (term != NULL)
    {
        term->symbol = d_desc_symbol(_s->session,
                                     buffer,
                                     n);
    }

    return term;
}

/**
 * @brief Reads one term: a list, a quoted text, a slot, a number or a symbol.
 *
 * @note A slot is $N, 1 to D_CFG_DESC_SLOTS, where slots are read, and $N...
 *       splices; a number begins with a digit, or with "-" and a digit; a
 *       symbol that ends with "*" is marked new.
 *
 * @param[in,out] _s  the reading; it ends after the term.
 * @return the term, or `NULL` when none can be read there, or the arena is
 *         spent.
 */
static const struct dj_desc_term*
d_internal_desc_sexp_term(
    struct dj_internal_desc_sexp* _s
);

/**
 * @brief Reads a list, its "(" where the reading stands, to its ")".
 *
 * @note A list holds 64 terms at most, and lists nest 32 deep at most; the
 *       items are copied into the arena when the list closes.
 *
 * @param[in,out] _s  the reading; it ends past the ")".
 * @return the list term, or `NULL` when it is not one or the arena is spent.
 */
static const struct dj_desc_term*
d_internal_desc_sexp_list(
    struct dj_internal_desc_sexp* _s
)
{
    const struct dj_desc_term*    items[64] = { 0 };
    size_t                        count = 0;

    // lists nested deeper than 32 do not read
    if (++_s->depth > 32)
    {
        return NULL;
    }

    ++_s->at;

    // each item, until the list closes
    for (;;)
    {
        d_internal_desc_sexp_space(_s);

        // a list with no closing parenthesis does not read
        if (_s->at >= _s->size)
        {
            return NULL;
        }

        // the list closes
        if (_s->text[_s->at] == ')')
        {
            ++_s->at;

            break;
        }

        // a list of more than 64 items does not read
        if (count >= 64u)
        {
            return NULL;
        }

        items[count] = d_internal_desc_sexp_term(_s);

        // an item that does not read: the list does not
        if (items[count] == NULL)
        {
            return NULL;
        }

        ++count;
    }

    --_s->depth;
    struct dj_desc_term* term = d_desc_internal_term_new(_s->arena,
                                                         D_DESC_TERM_LIST);
    const struct dj_desc_term** kept =
        (const struct dj_desc_term**)d_desc_internal_arena_get(
            _s->arena,
            sizeof(*kept) * (count + 1u));

    // a spent arena keeps no list
    if ( (term == NULL) ||
         (kept == NULL) )
    {
        return NULL;
    }

    // a list's items, kept in the arena
    if (count != 0u)
    {
        memcpy((void*)kept,
               (const void*)items,
               sizeof(*kept) * count);
    }

    term->count = (uint16_t)count;
    term->items = kept;

    return term;
}

/**
 * @brief Reads a slot from a bare word: $N, 1 to D_CFG_DESC_SLOTS, and $N...
 *        that splices.
 *
 * @param[in,out] _s      the reading: its arena.
 * @param[in]     _start  the word's first byte, its "$".
 * @param[in]     _end    the byte past its last.
 * @return the slot, or `NULL` for a word that is no slot, or a spent arena.
 */
static const struct dj_desc_term*
d_internal_desc_sexp_slot(
    struct dj_internal_desc_sexp* _s,
    size_t                        _start,
    size_t                        _end
)
{
    size_t                 at = 0u;
    unsigned               n = 0;

    struct dj_desc_term* term = d_desc_internal_term_new(_s->arena,
                                                         D_DESC_TERM_SLOT);

    if (term == NULL)
    {
        return NULL;
    }

    // the slot's number, after its $, no further than past the slots
    for (at = _start + 1u;
         ( (at < _end)              &&
           (n <= D_CFG_DESC_SLOTS)  &&
           (_s->text[at] >= '0')    &&
           (_s->text[at] <= '9') );
         ++at)
    {
        n = n * 10u + (unsigned)(_s->text[at] - '0');
    }

    // a slot numbered 0, or past the slots a construction has, is none
    if ( (n == 0u) ||
         (n > D_CFG_DESC_SLOTS) )
    {
        return NULL;
    }

    term->symbol = n - 1u;

    // a slot written $N... is spliced into the list that holds it
    if ( (_end - at == 3u) &&
         (memcmp(_s->text + at,
                 "...",
                 3) == 0) )
    {
        term->flags |= D_DESC_TERM_FLAG_SPLICE;
    }
    else if (at != _end)
    {
        return NULL;
    }

    return term;
}

/**
 * @brief Whether a bare word is a number: it begins with a digit, or with
 *        "-" and a digit.
 *
 * @param[in] _text  the word.
 * @param[in] _size  its size in bytes, not 0.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_sexp_numeric(
    const char* _text,
    size_t      _size
)
{
    return ( ( (_text[0] >= '0') &&
               (_text[0] <= '9') ) ||
             ( (_text[0] == '-')  &&
               (_size > 1u)       &&
               (_text[1] >= '0')  &&
               (_text[1] <= '9') ) );
}

/*
d_internal_desc_sexp_term
  White space first, then what the next byte says: "(" a list, a quote a text,
else a bare word read to its stop: a slot (d_internal_desc_sexp_slot), a number
(d_internal_desc_sexp_numeric), else a symbol.
*/
static const struct dj_desc_term*
d_internal_desc_sexp_term(
    struct dj_internal_desc_sexp* _s
)
{
    struct dj_desc_term*   term = NULL;

    d_internal_desc_sexp_space(_s);

    // nothing left to read
    if (_s->at >= _s->size)
    {
        return NULL;
    }

    // a parenthesis opens a list
    if (_s->text[_s->at] == '(')
    {
        return d_internal_desc_sexp_list(_s);
    }

    // a quote opens a text
    if (_s->text[_s->at] == '"')
    {
        return d_internal_desc_sexp_text(_s);
    }

    const size_t start = _s->at;

    // a word, up to a space or a parenthesis
    while ( (_s->at < _s->size) &&
            (!d_internal_desc_sexp_stop(_s->text[_s->at])) )
    {
        ++_s->at;
    }

    size_t end = _s->at;

    // no word, or a stray closing parenthesis, does not read
    if ( (end == start) ||
         (_s->text[start] == ')') )
    {
        return NULL;
    }

    // $1 or $1...
    if ( (_s->slots != 0) &&
         (_s->text[start] == '$') )
    {
        return d_internal_desc_sexp_slot(_s,
                                         start,
                                         end);
    }

    if (d_internal_desc_sexp_numeric(_s->text + start,
                                     end - start))
    {
        term = d_desc_internal_term_new(_s->arena,
                                        D_DESC_TERM_NUMBER);

        // a number, read as its digits; one that does not read is no term
        if ( (term == NULL) ||
             (d_desc_internal_number_digits(_s->text + start,
                                            end - start,
                                            "\x01",
                                            ".",
                                            &term->number) != 0) )
        {
            return NULL;
        }

        term->number.form = 0;

        return term;
    }

    term = d_desc_internal_term_new(_s->arena,
                                    D_DESC_TERM_SYMBOL);

    if (term == NULL)
    {
        return NULL;
    }

    // a word written with a * after it is one no lexicon had
    if ( (end - start > 1u) &&
         (_s->text[end - 1] == '*') )
    {
        term->flags |= D_DESC_TERM_FLAG_NEW;
        --end;
    }

    term->symbol = d_desc_symbol(_s->session,
                                 _s->text + start,
                                 end - start);

    return term;
}

/*
d_desc_internal_term_parse
  One term, by d_internal_desc_sexp_term, then white space; anything after it
refuses the text, and so does a control character that is no white space,
which desc_term.abnf gives no term: a zero byte would end a symbol's name.
*/
const struct dj_desc_term*
d_desc_internal_term_parse(
    struct dj_desc*  _session,
    struct dj_arena* _arena,
    const char*      _text,
    size_t           _size,
    int              _slots
)
{
    struct dj_internal_desc_sexp   s = { 0 };

    // no control character but white space
    for (size_t i = 0; i < _size; ++i)
    {
        const unsigned char b = (unsigned char)_text[i];

        if ( ( (b < 0x20u) &&
               (!d_internal_desc_sexp_stop(_text[i])) ) ||
             (b == 0x7Fu) )
        {
            return NULL;
        }
    }

    s.session = _session;
    s.arena   = _arena;
    s.text    = _text;
    s.size    = _size;
    s.at      = 0;
    s.slots   = _slots;
    s.depth   = 0;
    const struct dj_desc_term* term = d_internal_desc_sexp_term(&s);
    d_internal_desc_sexp_space(&s);

    return (s.at == s.size) ? term : NULL;
}

/*
d_desc_term_read
  d_desc_internal_term_parse into the session's scratch, slots read.
*/
const struct dj_desc_term*
d_desc_term_read(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size
)
{
    // a session and a text are both needed
    if ( (_session == NULL) ||
         (_text == NULL) )
    {
        return NULL;
    }

    return d_desc_internal_term_parse(_session,
                                      _session->scratch,
                                      _text,
                                      _size,
                                      1);
}


//==============================================================================
// 4.  WRITING
//==============================================================================

/**
 * @brief Appends bytes to a buffer, counting those that do not fit.
 *
 * @note The count goes on past the buffer, as snprintf's does; the buffer's
 *       last byte is kept for the NUL.
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 * @param[in]     _text      the bytes.
 * @param[in]     _size      how many.
 */
static void
d_internal_desc_out(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _size
)
{
    // each byte that fits, the last kept for the NUL
    for (size_t i = 0; i < _size; ++i)
    {
        if (*_at + 1u < _capacity)
        {
            _out[*_at] = _text[i];
        }

        ++*_at;
    }

    return;
}

/**
 * @brief Writes a text quoted, a quote or a backslash in it after a
 *        backslash.
 *
 * @param[in]     _text      the text, terminated.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static void
d_internal_desc_quoted_out(
    const char* _text,
    char*       _out,
    size_t      _capacity,
    size_t*     _at
)
{
    d_internal_desc_out(_out,
                        _capacity,
                        _at,
                        "\"",
                        1);

    // each byte, a quote and a backslash escaped
    for (const char* text = _text; *text != '\0'; ++text)
    {
        if ( (*text == '"') ||
             (*text == '\\') )
        {
            d_internal_desc_out(_out,
                                _capacity,
                                _at,
                                "\\",
                                1);
        }

        d_internal_desc_out(_out,
                            _capacity,
                            _at,
                            text,
                            1);
    }

    d_internal_desc_out(_out,
                        _capacity,
                        _at,
                        "\"",
                        1);

    return;
}

/**
 * @brief Writes a symbol, and "*" after it when it is new.
 *
 * @param[in]     _session   the session, for the symbol's name.
 * @param[in]     _term      the symbol.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static void
d_internal_desc_symbol_out(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _at
)
{
    const char* text = d_desc_symbol_text(_session,
                                          _term->symbol);

    d_internal_desc_out(_out,
                        _capacity,
                        _at,
                        text,
                        strlen(text));

    // a word no lexicon had is written with its *
    if (_term->flags & D_DESC_TERM_FLAG_NEW)
    {
        d_internal_desc_out(_out,
                            _capacity,
                            _at,
                            "*",
                            1);
    }

    return;
}

/**
 * @brief Writes a slot: $N, and "..." when it splices.
 *
 * @param[in]     _term      the slot.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static void
d_internal_desc_slot_out(
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _at
)
{
    char     number[24] = { 0 };

    const size_t n = (size_t)snprintf(number,
                                      sizeof(number),
                                      "$%u",
                                      (unsigned)_term->symbol + 1u);
    d_internal_desc_out(_out,
                        _capacity,
                        _at,
                        number,
                        n);

    // a spliced slot is written ?N...
    if (_term->flags & D_DESC_TERM_FLAG_SPLICE)
    {
        d_internal_desc_out(_out,
                            _capacity,
                            _at,
                            "...",
                            3);
    }

    return;
}

/**
 * @brief Writes a term as an s-expression: a symbol (and "*" when new), a
 *        number's digits, a quoted text (d_internal_desc_quoted_out), a slot
 *        ($N, and "..." when it splices), or a list in parentheses.
 *
 * @note A null term is written "?".
 *
 * @param[in]     _session   the session, for the symbols' names.
 * @param[in]     _term      the term, or `NULL`.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static void
d_internal_desc_term_out(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _at
)
{
    char          number[64] = { 0 };
    size_t        n = 0u;

    // no term is written ?
    if (_term == NULL)
    {
        d_internal_desc_out(_out,
                            _capacity,
                            _at,
                            "?",
                            1);

        return;
    }

    // each kind written as the reader reads it back
    switch (_term->kind)
    {
        case D_DESC_TERM_SYMBOL:
            d_internal_desc_symbol_out(_session,
                                       _term,
                                       _out,
                                       _capacity,
                                       _at);
            break;

        case D_DESC_TERM_NUMBER:
            n = d_desc_internal_number_write_digits(&_term->number,
                                                    ",",
                                                    ".",
                                                    0,
                                                    number,
                                                    sizeof(number));
            d_internal_desc_out(_out,
                                _capacity,
                                _at,
                                number,
                                n);
            break;

        case D_DESC_TERM_TEXT:
            d_internal_desc_quoted_out(d_desc_symbol_text(_session,
                                                          _term->symbol),
                                       _out,
                                       _capacity,
                                       _at);
            break;

        case D_DESC_TERM_SLOT:
            d_internal_desc_slot_out(_term,
                                     _out,
                                     _capacity,
                                     _at);
            break;

        default:
            d_internal_desc_out(_out,
                                _capacity,
                                _at,
                                "(",
                                1);

            // a list's items, a space between
            for (size_t i = 0; i < _term->count; ++i)
            {
                if (i != 0u)
                {
                    d_internal_desc_out(_out,
                                        _capacity,
                                        _at,
                                        " ",
                                        1);
                }

                d_internal_desc_term_out(_session,
                                         _term->items[i],
                                         _out,
                                         _capacity,
                                         _at);
            }

            d_internal_desc_out(_out,
                                _capacity,
                                _at,
                                ")",
                                1);
            break;
    }

    return;
}

/*
d_desc_term_write
  d_internal_desc_term_out into the buffer, then its NUL: after the text, or in
the buffer's last byte when it ran over.
*/
size_t
d_desc_term_write(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity
)
{
    size_t at = 0;

    d_internal_desc_term_out(_session,
                             _term,
                             _out,
                             _capacity,
                             &at);

    // the text ends, where the buffer has room for it
    if (_capacity != 0u)
    {
        _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
    }

    return at;
}


//==============================================================================
// 5.  COMPARING AND FINDING
//==============================================================================

/**
 * @brief A number's digits and exponent with the zeros at its end taken into
 *        the exponent, so 1.50 and 1.5 compare equal; zero's exponent is 0.
 *
 * @param[in]  _in        the number.
 * @param[out] _digits    its digits.
 * @param[out] _exponent  its exponent.
 */
static void
d_internal_desc_normal(
    const struct dj_desc_number* _in,
    int64_t*                     _digits,
    int*                         _exponent
)
{
    *_digits   = _in->digits;
    *_exponent = _in->exponent;

    // trailing zeros after the point dropped: 1.50 is 1.5
    while ( (*_exponent < 0)      &&
            (*_digits % 10 == 0)  &&
            (*_digits != 0) )
    {
        *_digits /= 10;
        ++*_exponent;
    }

    // zero has no exponent
    if (*_digits == 0)
    {
        *_exponent = 0;
    }

    return;
}

/*
d_desc_term_equal
  The same term is equal to itself, and null to nothing else. Terms of different
kinds or flags differ. Numbers are compared by their normal forms, and as
ordinals or not; lists item by item; symbols, texts and slots by their symbol.
*/
int
d_desc_term_equal(
    const struct dj_desc_term* _a,
    const struct dj_desc_term* _b
)
{
    int64_t da = 0;
    int64_t db = 0;
    int     ea = 0;
    int     eb = 0;

    // a term is equal to itself
    if (_a == _b)
    {
        return 1;
    }

    // a term and none, or terms of two kinds or flags, differ
    if ( (_a == NULL)            ||
         (_b == NULL)            ||
         (_a->kind != _b->kind)  ||
         (_a->flags != _b->flags) )
    {
        return 0;
    }

    // each kind compared by what makes it what it is
    switch (_a->kind)
    {
        case D_DESC_TERM_NUMBER:
            d_internal_desc_normal(&_a->number,
                                   &da,
                                   &ea);
            d_internal_desc_normal(&_b->number,
                                   &db,
                                   &eb);

            return ( (da == db)  &&
                     (ea == eb)  &&
                     (_a->number.ordinal == _b->number.ordinal) ) ? 1 : 0;

        case D_DESC_TERM_LIST:
            // lists of two lengths differ
            if (_a->count != _b->count)
            {
                return 0;
            }

            // each item, compared in turn
            for (size_t i = 0; i < _a->count; ++i)
            {
                if (!d_desc_term_equal(_a->items[i],
                                       _b->items[i]))
                {
                    return 0;
                }
            }

            return 1;

        default:
            return (_a->symbol == _b->symbol) ? 1 : 0;
    }
}

/*
d_desc_term_integer_of
  A number term's integer, by d_desc_internal_number_integer.
*/
int
d_desc_term_integer_of(
    const struct dj_desc_term* _term,
    int64_t*                   _out
)
{
    // only a number has an integer
    if ( (_term == NULL)  ||
         (_out == NULL)   ||
         (_term->kind != D_DESC_TERM_NUMBER) )
    {
        return -1;
    }

    return d_desc_internal_number_integer(&_term->number,
                                          _out);
}

/*
d_desc_term_head
  A list's first item's symbol, when it is a symbol; 0 otherwise.
*/
uint32_t
d_desc_term_head(
    const struct dj_desc_term* _term
)
{
    // only a list headed by a symbol has a head
    if ( (_term == NULL)                    ||
         (_term->kind != D_DESC_TERM_LIST)  ||
         (_term->count == 0u)               ||
         (_term->items[0]->kind != D_DESC_TERM_SYMBOL) )
    {
        return 0;
    }

    return _term->items[0]->symbol;
}

/*
d_desc_term_is
  The term's head symbol's text, compared with the name.
*/
int
d_desc_term_is(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _head
)
{
    uint32_t head = d_desc_term_head(_term);

    if ( (head == 0u) ||
         (_head == NULL) )
    {
        return 0;
    }

    return (strcmp(d_desc_symbol_text(_session,
                                      head),
                   _head) == 0) ? 1 : 0;
}

/*
d_desc_term_part
  The list's items after its head are searched in order; the first whose head is
the name is the part.
*/
const struct dj_desc_term*
d_desc_term_part(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _head
)
{
    // only a list has parts
    if ( (_term == NULL) ||
         (_term->kind != D_DESC_TERM_LIST) )
    {
        return NULL;
    }

    // its items after the head, the first headed by the name
    for (size_t i = 1; i < _term->count; ++i)
    {
        if (d_desc_term_is(_session,
                           _term->items[i],
                           _head))
        {
            return _term->items[i];
        }
    }

    return NULL;
}

/*
d_desc_term_item
  A list's item at the index, its head at 0.
*/
const struct dj_desc_term*
d_desc_term_item(
    const struct dj_desc_term* _term,
    size_t                     _index
)
{
    // only a list has items, and only as many as it holds
    if ( (_term == NULL)                    ||
         (_term->kind != D_DESC_TERM_LIST)  ||
         (_index >= _term->count) )
    {
        return NULL;
    }

    return _term->items[_index];
}
