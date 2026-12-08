/*******************************************************************************
* djinterp [c][desc]                                                 desc_term.c
*
*   desc's terms: made in an arena, copied, read from and written as
* s-expressions, compared, and searched for a part by its head. Symbols are the
* session's, through djinterp's interning table; symbol 0 is the empty name, so
* 0 is never a real one.
*
*
* path:      /src/djinterp/c/desc/desc_term.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.08
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy, strlen


//==============================================================================
// 1.  SYMBOLS
//==============================================================================

uint32_t
d_desc_symbol(
    struct dj_desc*   _session,
    const char*       _text,
    size_t            _size
)
{
    uint32_t symbol;

    if ( (_session == NULL) || (_text == NULL) )
    {
        return 0;
    }

    symbol = d_text_intern_add(_session->names, _text, _size);

    return (symbol == D_TEXT_INTERN_NONE) ? 0u : symbol;
}

uint32_t
d_desc_symbol_find(
    const struct dj_desc*   _session,
    const char*             _text,
    size_t                  _size
)
{
    uint32_t symbol;

    if ( (_session == NULL) || (_text == NULL) )
    {
        return 0;
    }

    symbol = d_text_intern_find(_session->names, _text, _size);

    return (symbol == D_TEXT_INTERN_NONE) ? 0u : symbol;
}

const char*
d_desc_symbol_text(
    const struct dj_desc*   _session,
    uint32_t                _symbol
)
{
    if (_session == NULL)
    {
        return "";
    }

    return d_text_intern_text(_session->names, _symbol);
}


//==============================================================================
// 2.  MAKING AND COPYING
//==============================================================================

struct dj_desc_term*
d_desc_term_new(
    struct dj_arena* _arena,
    unsigned         _kind
)
{
    struct dj_desc_term* term;

    term = (struct dj_desc_term*)d_desc_arena_get(
               _arena, sizeof(struct dj_desc_term));

    if (term != NULL)
    {
        term->kind = (uint8_t)_kind;
    }

    return term;
}

const struct dj_desc_term*
d_desc_term_copy(
    struct dj_arena*             _arena,
    const struct dj_desc_term*   _term
)
{
    struct dj_desc_term*          copy;
    const struct dj_desc_term**   items;
    size_t                        i;

    if (_term == NULL)
    {
        return NULL;
    }

    copy = d_desc_term_new(_arena, _term->kind);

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
        items = (const struct dj_desc_term**)d_desc_arena_get(
                    _arena, sizeof(*items) * _term->count);

        if (items == NULL)
        {
            return NULL;
        }

        for (i = 0; i < _term->count; ++i)
        {
            items[i] = d_desc_term_copy(_arena, _term->items[i]);

            if (items[i] == NULL)
            {
                return NULL;
            }
        }

        copy->items = items;
    }

    return copy;
}

const struct dj_desc_term*
d_desc_term_symbol(
    struct dj_desc*   _session,
    const char*       _name
)
{
    struct dj_desc_term* term;

    if ( (_session == NULL) || (_name == NULL) )
    {
        return NULL;
    }

    term = d_desc_term_new(_session->scratch, D_DESC_TERM_SYMBOL);

    if (term != NULL)
    {
        term->symbol = d_desc_symbol(_session, _name, strlen(_name));
    }

    return term;
}

const struct dj_desc_term*
d_desc_term_integer(
    struct dj_desc*   _session,
    int64_t           _value
)
{
    struct dj_desc_term* term;

    if (_session == NULL)
    {
        return NULL;
    }

    term = d_desc_term_new(_session->scratch, D_DESC_TERM_NUMBER);

    if (term != NULL)
    {
        term->number.digits = _value;
    }

    return term;
}

const struct dj_desc_term*
d_desc_term_number(
    struct dj_desc*                _session,
    const struct dj_desc_number*   _value
)
{
    struct dj_desc_term* term;

    if ( (_session == NULL) || (_value == NULL) )
    {
        return NULL;
    }

    term = d_desc_term_new(_session->scratch, D_DESC_TERM_NUMBER);

    if (term != NULL)
    {
        term->number = *_value;
    }

    return term;
}

const struct dj_desc_term*
d_desc_term_text(
    struct dj_desc*   _session,
    const char*       _text,
    size_t            _size
)
{
    struct dj_desc_term* term;

    if ( (_session == NULL) || (_text == NULL) )
    {
        return NULL;
    }

    term = d_desc_term_new(_session->scratch, D_DESC_TERM_TEXT);

    if (term != NULL)
    {
        term->symbol = d_desc_symbol(_session, _text, _size);
    }

    return term;
}

const struct dj_desc_term*
d_desc_term_list(
    struct dj_desc*                     _session,
    const struct dj_desc_term* const*   _items,
    size_t                              _count
)
{
    struct dj_desc_term*          term;
    const struct dj_desc_term**   items;
    size_t                        i;

    if ( (_session == NULL) || ((_items == NULL) && (_count != 0u)) ||
         (_count > 0xFFFFu) )
    {
        return NULL;
    }

    term  = d_desc_term_new(_session->scratch, D_DESC_TERM_LIST);
    items = (const struct dj_desc_term**)d_desc_arena_get(
                _session->scratch, sizeof(*items) * (_count + 1u));

    if ( (term == NULL) || (items == NULL) )
    {
        return NULL;
    }

    for (i = 0; i < _count; ++i)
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

const struct dj_desc_term*
d_desc_term_keep(
    struct dj_desc*              _session,
    const struct dj_desc_term*   _term
)
{
    if (_session == NULL)
    {
        return NULL;
    }

    return d_desc_term_copy(&_session->keep, _term);
}


//==============================================================================
// 3.  READING
//==============================================================================

struct dj_internal_desc_sexp
{
    struct dj_desc*   session;
    struct dj_arena*  arena;
    const char*       text;
    size_t            size;
    size_t            at;
    int               slots;
    int                     depth;
};

static void
d_internal_desc_sexp_space(
    struct dj_internal_desc_sexp* _s
)
{
    while ( (_s->at < _s->size) &&
            ( (_s->text[_s->at] == ' ') || (_s->text[_s->at] == '\t') ||
              (_s->text[_s->at] == '\n') || (_s->text[_s->at] == '\r') ) )
    {
        ++_s->at;
    }

    return;
}

static int
d_internal_desc_sexp_stop(
    char _c
)
{
    return ( (_c == ' ') || (_c == '\t') || (_c == '\n') || (_c == '\r') ||
             (_c == '(') || (_c == ')') || (_c == '"') ) ? 1 : 0;
}

static const struct dj_desc_term*
d_internal_desc_sexp_text(
    struct dj_internal_desc_sexp* _s
)
{
    struct dj_desc_term*   term;
    char*                  buffer;
    size_t                 n = 0;

    buffer = (char*)d_desc_arena_get(_s->arena, _s->size + 1u);

    if (buffer == NULL)
    {
        return NULL;
    }

    ++_s->at;

    while ( (_s->at < _s->size) && (_s->text[_s->at] != '"') )
    {
        if ( (_s->text[_s->at] == '\\') && (_s->at + 1u < _s->size) )
        {
            ++_s->at;
        }

        buffer[n++] = _s->text[_s->at++];
    }

    if (_s->at >= _s->size)
    {
        return NULL;
    }

    ++_s->at;
    term = d_desc_term_new(_s->arena, D_DESC_TERM_TEXT);

    if (term != NULL)
    {
        term->symbol = d_desc_symbol(_s->session, buffer, n);
    }

    return term;
}

static const struct dj_desc_term* d_internal_desc_sexp_term(
    struct dj_internal_desc_sexp* _s);

static const struct dj_desc_term*
d_internal_desc_sexp_list(
    struct dj_internal_desc_sexp* _s
)
{
    const struct dj_desc_term*    items[64];
    const struct dj_desc_term**   kept;
    struct dj_desc_term*          term;
    size_t                        count = 0;

    if (++_s->depth > 32)
    {
        return NULL;
    }

    ++_s->at;

    for (;;)
    {
        d_internal_desc_sexp_space(_s);

        if (_s->at >= _s->size)
        {
            return NULL;
        }

        if (_s->text[_s->at] == ')')
        {
            ++_s->at;

            break;
        }

        if (count >= 64u)
        {
            return NULL;
        }

        items[count] = d_internal_desc_sexp_term(_s);

        if (items[count] == NULL)
        {
            return NULL;
        }

        ++count;
    }

    --_s->depth;
    term = d_desc_term_new(_s->arena, D_DESC_TERM_LIST);
    kept = (const struct dj_desc_term**)d_desc_arena_get(
               _s->arena, sizeof(*kept) * (count + 1u));

    if ( (term == NULL) || (kept == NULL) )
    {
        return NULL;
    }

    if (count != 0u)
    {
        memcpy((void*)kept, (const void*)items, sizeof(*kept) * count);
    }

    term->count = (uint16_t)count;
    term->items = kept;

    return term;
}

static const struct dj_desc_term*
d_internal_desc_sexp_term(
    struct dj_internal_desc_sexp* _s
)
{
    struct dj_desc_term*   term;
    size_t                 start;
    size_t                 end;
    unsigned               n;

    d_internal_desc_sexp_space(_s);

    if (_s->at >= _s->size)
    {
        return NULL;
    }

    if (_s->text[_s->at] == '(')
    {
        return d_internal_desc_sexp_list(_s);
    }

    if (_s->text[_s->at] == '"')
    {
        return d_internal_desc_sexp_text(_s);
    }

    start = _s->at;

    while ( (_s->at < _s->size) &&
            !d_internal_desc_sexp_stop(_s->text[_s->at]) )
    {
        ++_s->at;
    }

    end = _s->at;

    if ( (end == start) || (_s->text[start] == ')') )
    {
        return NULL;
    }

    // $1 or $1...
    if ( (_s->slots != 0) && (_s->text[start] == '$') )
    {
        term = d_desc_term_new(_s->arena, D_DESC_TERM_SLOT);

        if (term == NULL)
        {
            return NULL;
        }

        n = 0;

        for (++start; (start < end) && (_s->text[start] >= '0') &&
                      (_s->text[start] <= '9'); ++start)
        {
            n = n * 10u + (unsigned)(_s->text[start] - '0');
        }

        if ( (n == 0u) || (n > D_CFG_DESC_SLOTS) )
        {
            return NULL;
        }

        term->symbol = n - 1u;

        if ( (end - start == 3u) && (memcmp(_s->text + start, "...", 3) == 0) )
        {
            term->flags |= D_DESC_TERM_FLAG_SPLICE;
        }
        else if (start != end)
        {
            return NULL;
        }

        return term;
    }

    if ( ((_s->text[start] >= '0') && (_s->text[start] <= '9')) ||
         ((_s->text[start] == '-') && (end - start > 1u) &&
          (_s->text[start + 1] >= '0') && (_s->text[start + 1] <= '9')) )
    {
        term = d_desc_term_new(_s->arena, D_DESC_TERM_NUMBER);

        if ( (term == NULL) ||
             (d_desc_number_digits(_s->text + start, end - start, "\x01",
                                   ".", &term->number) != 0) )
        {
            return NULL;
        }

        term->number.form = 0;

        return term;
    }

    term = d_desc_term_new(_s->arena, D_DESC_TERM_SYMBOL);

    if (term == NULL)
    {
        return NULL;
    }

    if ( (end - start > 1u) && (_s->text[end - 1] == '*') )
    {
        term->flags |= D_DESC_TERM_FLAG_NEW;
        --end;
    }

    term->symbol = d_desc_symbol(_s->session, _s->text + start,
                                 end - start);

    return term;
}

const struct dj_desc_term*
d_desc_term_parse(
    struct dj_desc*   _session,
    struct dj_arena*  _arena,
    const char*       _text,
    size_t            _size,
    int               _slots
)
{
    struct dj_internal_desc_sexp   s;
    const struct dj_desc_term*     term;

    s.session = _session;
    s.arena   = _arena;
    s.text    = _text;
    s.size    = _size;
    s.at      = 0;
    s.slots   = _slots;
    s.depth   = 0;
    term      = d_internal_desc_sexp_term(&s);
    d_internal_desc_sexp_space(&s);

    return (s.at == s.size) ? term : NULL;
}

const struct dj_desc_term*
d_desc_term_read(
    struct dj_desc*   _session,
    const char*       _text,
    size_t            _size
)
{
    if ( (_session == NULL) || (_text == NULL) )
    {
        return NULL;
    }

    return d_desc_term_parse(_session, _session->scratch, _text, _size, 1);
}


//==============================================================================
// 4.  WRITING
//==============================================================================

static void
d_internal_desc_out(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _size
)
{
    size_t i;

    for (i = 0; i < _size; ++i)
    {
        if (*_at + 1u < _capacity)
        {
            _out[*_at] = _text[i];
        }

        ++*_at;
    }

    return;
}

static void
d_internal_desc_term_out(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    char*                        _out,
    size_t                       _capacity,
    size_t*                      _at
)
{
    char        number[64];
    const char* text;
    size_t      i;
    size_t      n;

    if (_term == NULL)
    {
        d_internal_desc_out(_out, _capacity, _at, "?", 1);

        return;
    }

    switch (_term->kind)
    {
        case D_DESC_TERM_SYMBOL:
            text = d_desc_symbol_text(_session, _term->symbol);
            d_internal_desc_out(_out, _capacity, _at, text, strlen(text));

            if (_term->flags & D_DESC_TERM_FLAG_NEW)
            {
                d_internal_desc_out(_out, _capacity, _at, "*", 1);
            }

            break;

        case D_DESC_TERM_NUMBER:
            n = d_desc_number_write_digits(&_term->number, ",", ".", 0,
                                              number, sizeof(number));
            d_internal_desc_out(_out, _capacity, _at, number, n);

            break;

        case D_DESC_TERM_TEXT:
            text = d_desc_symbol_text(_session, _term->symbol);
            d_internal_desc_out(_out, _capacity, _at, "\"", 1);

            for (; *text != '\0'; ++text)
            {
                if ( (*text == '"') || (*text == '\\') )
                {
                    d_internal_desc_out(_out, _capacity, _at, "\\", 1);
                }

                d_internal_desc_out(_out, _capacity, _at, text, 1);
            }

            d_internal_desc_out(_out, _capacity, _at, "\"", 1);

            break;

        case D_DESC_TERM_SLOT:
            n = (size_t)snprintf(number, sizeof(number), "$%u",
                                 (unsigned)_term->symbol + 1u);
            d_internal_desc_out(_out, _capacity, _at, number, n);

            if (_term->flags & D_DESC_TERM_FLAG_SPLICE)
            {
                d_internal_desc_out(_out, _capacity, _at, "...", 3);
            }

            break;

        default:
            d_internal_desc_out(_out, _capacity, _at, "(", 1);

            for (i = 0; i < _term->count; ++i)
            {
                if (i != 0u)
                {
                    d_internal_desc_out(_out, _capacity, _at, " ", 1);
                }

                d_internal_desc_term_out(_session, _term->items[i], _out,
                                         _capacity, _at);
            }

            d_internal_desc_out(_out, _capacity, _at, ")", 1);

            break;
    }

    return;
}

size_t
d_desc_term_write(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    char*                        _out,
    size_t                       _capacity
)
{
    size_t at = 0;

    d_internal_desc_term_out(_session, _term, _out, _capacity, &at);

    if (_capacity != 0u)
    {
        _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
    }

    return at;
}


//==============================================================================
// 5.  COMPARING AND FINDING
//==============================================================================

static void
d_internal_desc_normal(
    const struct dj_desc_number*   _in,
    int64_t*                       _digits,
    int*                           _exponent
)
{
    *_digits   = _in->digits;
    *_exponent = _in->exponent;

    while ( (*_exponent < 0) && (*_digits % 10 == 0) && (*_digits != 0) )
    {
        *_digits /= 10;
        ++*_exponent;
    }

    if (*_digits == 0)
    {
        *_exponent = 0;
    }

    return;
}

int
d_desc_term_equal(
    const struct dj_desc_term* _a,
    const struct dj_desc_term* _b
)
{
    int64_t da;
    int64_t db;
    int     ea;
    int     eb;
    size_t  i;

    if (_a == _b)
    {
        return 1;
    }

    if ( (_a == NULL) || (_b == NULL) || (_a->kind != _b->kind) ||
         (_a->flags != _b->flags) )
    {
        return 0;
    }

    switch (_a->kind)
    {
        case D_DESC_TERM_NUMBER:
            d_internal_desc_normal(&_a->number, &da, &ea);
            d_internal_desc_normal(&_b->number, &db, &eb);

            return ( (da == db) && (ea == eb) &&
                     (_a->number.ordinal == _b->number.ordinal) ) ? 1 : 0;

        case D_DESC_TERM_LIST:
            if (_a->count != _b->count)
            {
                return 0;
            }

            for (i = 0; i < _a->count; ++i)
            {
                if (!d_desc_term_equal(_a->items[i], _b->items[i]))
                {
                    return 0;
                }
            }

            return 1;

        default:
            return (_a->symbol == _b->symbol) ? 1 : 0;
    }
}

int
d_desc_term_integer_of(
    const struct dj_desc_term*   _term,
    int64_t*                     _out
)
{
    if ( (_term == NULL) || (_out == NULL) ||
         (_term->kind != D_DESC_TERM_NUMBER) )
    {
        return -1;
    }

    return d_desc_number_integer(&_term->number, _out);
}

uint32_t
d_desc_term_head(
    const struct dj_desc_term* _term
)
{
    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_LIST) ||
         (_term->count == 0u) ||
         (_term->items[0]->kind != D_DESC_TERM_SYMBOL) )
    {
        return 0;
    }

    return _term->items[0]->symbol;
}

int
d_desc_term_is(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    const char*                  _head
)
{
    uint32_t head = d_desc_term_head(_term);

    if ( (head == 0u) || (_head == NULL) )
    {
        return 0;
    }

    return (strcmp(d_desc_symbol_text(_session, head), _head) == 0) ? 1 : 0;
}

const struct dj_desc_term*
d_desc_term_part(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    const char*                  _head
)
{
    size_t i;

    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_LIST) )
    {
        return NULL;
    }

    for (i = 1; i < _term->count; ++i)
    {
        if (d_desc_term_is(_session, _term->items[i], _head))
        {
            return _term->items[i];
        }
    }

    return NULL;
}

const struct dj_desc_term*
d_desc_term_item(
    const struct dj_desc_term*   _term,
    size_t                       _index
)
{
    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_LIST) ||
         (_index >= _term->count) )
    {
        return NULL;
    }

    return _term->items[_index];
}
