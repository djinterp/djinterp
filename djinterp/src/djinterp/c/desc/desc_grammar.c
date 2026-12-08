/*******************************************************************************
* djinterp [c][desc]                                              desc_grammar.c
*
*   desc's grammar: a grammar's text compiled into constructions. A
* construction is a line - CAT name [tone] [read|say] [rank=N] : pattern =>
* meaning - whose pattern is words, marks and slots, and whose meaning is the
* term the words mean, with $1, $2 for what the slots read and $1... for a
* list's items. A category may begin with itself (left recursion), which
* step 5's parser reads (DS8 A); a category that may read itself and no word
* more, and a run, a list or a join of a category that may read no words, are
* refused, naming the category, so every sentence reads a finite number of
* ways. A line "expect A B on W... # why" declares a conflict the grammar
* expects (DS3 A), for step 4's frontend to check.
*
*
* path:      /src/djinterp/c/desc/desc_grammar.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // realloc, strtol
#include <string.h>  // memcmp, strlen


//==============================================================================
// 1.  CATEGORIES
//==============================================================================

int
d_desc_grammar_category(
    struct dj_desc*   _session,
    const char*       _name,
    size_t            _size
)
{
    struct dj_desc_grammar*   g = &_session->grammar;
    uint32_t                  symbol;
    size_t                    i;

    symbol = d_desc_symbol(_session, _name, _size);

    for (i = 0; i < g->category_count; ++i)
    {
        if (g->categories[i] == symbol)
        {
            return (int)i;
        }
    }

    if (g->category_count >= D_DESC_CATEGORIES_MOST)
    {
        return -1;
    }

    g->categories[g->category_count] = symbol;

    return (int)g->category_count++;
}


//==============================================================================
// 2.  THE PATTERN
//==============================================================================

struct dj_internal_desc_compile
{
    struct dj_desc*                 session;
    char*                           why;
    size_t                          why_capacity;
    unsigned                        slots;
    unsigned                        bits;
    int                             failed;
    const struct dj_desc_scope*     scope;   // a pack's; NULL for the
                                             // core's and the program's
};

static void
d_internal_desc_refuse(
    struct dj_internal_desc_compile*   _c,
    const char*                        _what,
    const char*                        _text,
    size_t                             _size
)
{
    if ( !_c->failed && (_c->why != NULL) && (_c->why_capacity != 0u) )
    {
        snprintf(_c->why, _c->why_capacity, "%s: '%.*s'", _what,
                 (int)((_size > 60u) ? 60u : _size), _text);
    }

    _c->failed = 1;

    return;
}

/*
d_internal_desc_scope_lets
  Whether a pack's grammar may use category _id, as a construction's
(_construction 1) or as a slot's (0), refused with why when not: a
construction adds to a category of the core's or the program's only where the
pack extends it, which the core opens (d_desc_pack_scope checks that), and a
slot may take any of theirs; any later category must be one the pack
defines, so no pack reads another's. With no scope, any.
*/
static int
d_internal_desc_scope_lets(
    struct dj_internal_desc_compile*   _c,
    int                                _id,
    int                                _construction,
    const char*                        _text,
    size_t                             _size
)
{
    const struct dj_desc_scope*   s = _c->scope;
    uint32_t                      symbol;
    size_t                        i;

    if ( (s == NULL) || ( ((size_t)_id < s->base) && !_construction ) )
    {
        return 1;
    }

    if ((size_t)_id < s->base)
    {
        if (s->extends & ((uint64_t)1u << (unsigned)_id))
        {
            return 1;
        }

        d_internal_desc_refuse(_c, "a category the pack's header does not "
                               "extend", _text, _size);

        return 0;
    }

    symbol = _c->session->grammar.categories[_id];

    for (i = 0; i < s->define_count; ++i)
    {
        if (s->defines[i] == symbol)
        {
            return 1;
        }
    }

    d_internal_desc_refuse(_c, "a category the pack's header does not "
                           "define", _text, _size);

    return 0;
}

/*
d_internal_desc_scoped_name
  A construction's name as a session knows it: as written, or, in a pack's
grammar, its pack's name, a colon, and the name: "container.stack:cmd.call".
0 when it does not fit a line.
*/
static uint32_t
d_internal_desc_scoped_name(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size
)
{
    char     name[D_CFG_DESC_LINE];
    size_t   prefix;

    if (_c->scope == NULL)
    {
        return d_desc_symbol(_c->session, _text, _size);
    }

    prefix = strlen(_c->scope->prefix);

    if (prefix + 1u + _size >= sizeof(name))
    {
        return 0;
    }

    memcpy(name, _c->scope->prefix, prefix);
    name[prefix] = ':';
    memcpy(name + prefix + 1u, _text, _size);

    return d_desc_symbol(_c->session, name, prefix + 1u + _size);
}

static struct dj_desc_elem*
d_internal_desc_elem(
    struct dj_internal_desc_compile* _c
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    struct dj_desc_elem*      grown;
    size_t                    capacity;

    if (g->elem_count >= 0xFFFFu)
    {
        _c->failed = 1;

        return NULL;
    }

    if (g->elem_count == g->elem_capacity)
    {
        capacity = (g->elem_capacity == 0u) ? 256u : g->elem_capacity * 2u;
        grown    = (struct dj_desc_elem*)realloc(g->elems,
                                                 sizeof(*grown) * capacity);

        if (grown == NULL)
        {
            _c->failed = 1;

            return NULL;
        }

        g->elems         = grown;
        g->elem_capacity = capacity;
    }

    memset(&g->elems[g->elem_count], 0, sizeof(*grown));

    return &g->elems[g->elem_count++];
}

// the pattern's pieces: a word, a "quoted" word, {...} or [...]
static size_t
d_internal_desc_piece(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _start,
    size_t*     _end
)
{
    int depth = 0;

    while ( (_at < _size) && ((_text[_at] == ' ') || (_text[_at] == '\t')) )
    {
        ++_at;
    }

    *_start = _at;

    if (_at >= _size)
    {
        *_end = _at;

        return _at;
    }

    if ( (_text[_at] == '{') || (_text[_at] == '[') )
    {
        for (; _at < _size; ++_at)
        {
            if ( (_text[_at] == '{') || (_text[_at] == '[') )
            {
                ++depth;
            }
            else if ( (_text[_at] == '}') || (_text[_at] == ']') )
            {
                if (--depth == 0)
                {
                    ++_at;

                    break;
                }
            }
        }

        *_end = _at;

        return _at;
    }

    if (_text[_at] == '"')
    {
        for (++_at; (_at < _size) && (_text[_at] != '"'); ++_at)
        {
        }

        *_end = (_at < _size) ? ++_at : _at;

        return _at;
    }

    while ( (_at < _size) && (_text[_at] != ' ') && (_text[_at] != '\t') )
    {
        ++_at;
    }

    *_end = _at;

    return _at;
}

static void
d_internal_desc_lit(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size
)
{
    struct dj_desc_elem*   e;
    char                   lower[64];

    if ( (_size >= 2u) && (_text[0] == '"') && (_text[_size - 1] == '"') )
    {
        ++_text;
        _size -= 2u;
    }

    if ( (_size == 0u) || (_size >= sizeof(lower)) )
    {
        d_internal_desc_refuse(_c, "not a word", _text, _size);

        return;
    }

    d_desc_fold(_text, _size, lower);

    e = d_internal_desc_elem(_c);

    if (e == NULL)
    {
        return;
    }

    // a bare "a" is the article, in a language whose pack chooses one
    if ( (_size == 1u) && (lower[0] == 'a') &&
         (_c->session->language->article != NULL) )
    {
        e->type = D_DESC_ELEM_ART;

        return;
    }

    e->type   = D_DESC_ELEM_LIT;
    e->symbol = d_desc_symbol(_c->session, lower, _size);

    return;
}

static const struct
{
    const char* name;
    uint16_t    take;
} d_internal_desc_takes[] =
{
    { "noun", D_DESC_TAKE_NOUN },         { "name", D_DESC_TAKE_NAME },
    { "adj", D_DESC_TAKE_ADJ },           { "verb", D_DESC_TAKE_VERB },
    { "number", D_DESC_TAKE_NUMBER },     { "text", D_DESC_TAKE_TEXT },
    { "word", D_DESC_TAKE_WORD },         { "unit", D_DESC_TAKE_UNIT },
    { "pronoun", D_DESC_TAKE_PRONOUN },   { "adv", D_DESC_TAKE_ADV },
    { "prep", D_DESC_TAKE_PREP },         { "modal", D_DESC_TAKE_MODAL },
    { "wh", D_DESC_TAKE_WH },             { NULL, 0 }
};

/*
d_internal_desc_spec
  A slot's spec: what it takes and its modes - noun.new.pl, verb@1, NP.
*/
static int
d_internal_desc_spec(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size,
    struct dj_desc_elem*               _e
)
{
    dj_desc_features   features;
    size_t             i;
    size_t             n;
    size_t             k;
    int                id;

    for (n = 0; (n < _size) && (_text[n] != '.') && (_text[n] != '@'); ++n)
    {
    }

    // {=lemma...}: a word by its lemma or sense
    if ( (n != 0u) && (_text[0] == '=') )
    {
        if (n == 1u)
        {
            d_internal_desc_refuse(_c, "a lemma slot with no lemma", _text,
                                   _size);

            return -1;
        }

        _e->type   = D_DESC_ELEM_LEMMA;
        _e->symbol = d_desc_symbol(_c->session, _text + 1, n - 1u);
    }
    else if ( (n != 0u) && (_text[0] >= 'A') && (_text[0] <= 'Z') )
    {
        id = d_desc_grammar_category(_c->session, _text, n);

        if (id < 0)
        {
            d_internal_desc_refuse(_c, "too many categories", _text, _size);

            return -1;
        }

        if (!d_internal_desc_scope_lets(_c, id, 0, _text, n))
        {
            return -1;
        }

        _e->take = (uint16_t)(D_DESC_TAKE_CATEGORY | (unsigned)id);
    }
    else
    {
        for (k = 0; d_internal_desc_takes[k].name != NULL; ++k)
        {
            if ( (strlen(d_internal_desc_takes[k].name) == n) &&
                 (memcmp(d_internal_desc_takes[k].name, _text, n) == 0) )
            {
                _e->take = d_internal_desc_takes[k].take;

                break;
            }
        }

        if (_e->take == 0u)
        {
            d_internal_desc_refuse(_c, "not a slot", _text, _size);

            return -1;
        }
    }

    for (i = n; i < _size;)
    {
        if (_text[i] == '@')
        {
            _e->agree = (uint8_t)strtol(_text + i + 1, NULL, 10);

            break;
        }

        for (n = i + 1u; (n < _size) && (_text[n] != '.') && (_text[n] != '@');
             ++n)
        {
        }

        if ( (n - i - 1u == 3u) && (memcmp(_text + i + 1, "new", 3) == 0) )
        {
            _e->mode |= D_DESC_MODE_NEW;
        }
        else if ( (n - i - 1u == 4u) &&
                  (memcmp(_text + i + 1, "base", 4) == 0) )
        {
            _e->mode |= D_DESC_MODE_BASE;
        }
        else if ( (n - i - 1u == 6u) &&
                  (memcmp(_text + i + 1, "silent", 6) == 0) )
        {
            _e->mode |= D_DESC_MODE_SILENT;
        }
        else if (d_desc_features_read(_c->session->language, _text + i + 1,
                                      n - i - 1u, &features) == 0)
        {
            // a feature wanted: pl, acc, imp, 3.sg; English's three as
            // the modes they were as well
            _e->want = d_desc_features_merge(_c->session->language, features,
                                             _e->want);

            if (features == D_DESC_FEATURE_PL)
            {
                _e->mode |= D_DESC_MODE_PLURAL;
            }
            else if (features == D_DESC_FEATURE_SG)
            {
                _e->mode |= D_DESC_MODE_SINGULAR;
            }
            else if (features == D_DESC_FEATURE_PAST)
            {
                _e->mode |= D_DESC_MODE_PAST;
            }
        }
        else
        {
            d_internal_desc_refuse(_c, "not a mode", _text, _size);

            return -1;
        }

        i = n;
    }

    return 0;
}

static int d_internal_desc_pattern(struct dj_internal_desc_compile* _c,
                                   const char* _text, size_t _size,
                                   int _inner);

/*
d_internal_desc_braces
  {spec}, {list SPEC CONJ}, {list1 ...}, {join SPEC SEP}, {many SPEC},
{a|b}, {is|are@1}.
*/
static void
d_internal_desc_braces(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size
)
{
    struct dj_desc_elem*   e;
    const char*            bar;
    const char*            at;
    size_t                 words[3][2];
    size_t                 n = 0;
    size_t                 i;
    size_t                 s;
    size_t                 t;
    char                   lower[64];

    if (memchr(_text, '|', _size) != NULL)
    {
        at  = (const char*)memchr(_text, '@', _size);
        bar = (const char*)memchr(_text, '|', _size);

        if (at != NULL)
        {
            e = d_internal_desc_elem(_c);

            if ( (e == NULL) || (memchr(bar + 1, '|', (size_t)(at - bar - 1))
                                 != NULL) )
            {
                d_internal_desc_refuse(_c, "agreement takes two forms",
                                       _text, _size);

                return;
            }

            e->type      = D_DESC_ELEM_AGREE;
            e->symbol    = d_desc_symbol(_c->session, _text,
                                         (size_t)(bar - _text));
            e->separator = d_desc_symbol(_c->session, bar + 1,
                                         (size_t)(at - bar - 1));
            e->agree     = (uint8_t)strtol(at + 1, NULL, 10);

            if (e->agree == 0u)
            {
                d_internal_desc_refuse(_c, "agreement with no slot", _text,
                                       _size);
            }

            return;
        }

        e = d_internal_desc_elem(_c);

        if (e == NULL)
        {
            return;
        }

        e->type = D_DESC_ELEM_ALT;
        e->bit  = (uint8_t)_c->bits;
        _c->bits += 2u;
        e->lo   = (uint16_t)_c->session->grammar.elem_count;

        for (s = 0; s <= _size;)
        {
            for (t = s; (t < _size) && (_text[t] != '|'); ++t)
            {
            }

            // each alternative's words, then a marker
            for (i = s; i < t;)
            {
                size_t w;

                while ( (i < t) && (_text[i] == ' ') )
                {
                    ++i;
                }

                for (w = i; (w < t) && (_text[w] != ' '); ++w)
                {
                }

                if (w > i)
                {
                    d_internal_desc_lit(_c, _text + i, w - i);
                }

                i = w;
            }

            if (t < _size)
            {
                struct dj_desc_elem* mark = d_internal_desc_elem(_c);

                if (mark != NULL)
                {
                    mark->type = D_DESC_ELEM_LIT;
                }
            }

            s = t + 1u;
        }

        e = &_c->session->grammar.elems[e->lo - 1u];
        e->hi = (uint16_t)_c->session->grammar.elem_count;

        if (_c->bits > 32u)
        {
            d_internal_desc_refuse(_c, "too many choices", _text, _size);
        }

        return;
    }

    // the words inside
    for (i = 0; (i < _size) && (n < 3u);)
    {
        while ( (i < _size) && (_text[i] == ' ') )
        {
            ++i;
        }

        words[n][0] = i;

        while ( (i < _size) && (_text[i] != ' ') )
        {
            ++i;
        }

        words[n][1] = i;

        if (words[n][1] > words[n][0])
        {
            ++n;
        }
    }

    e = d_internal_desc_elem(_c);

    if (e == NULL)
    {
        return;
    }

    e->slot = (uint8_t)_c->slots++;

    if (_c->slots > D_CFG_DESC_SLOTS)
    {
        d_internal_desc_refuse(_c, "too many slots", _text, _size);

        return;
    }

    if (n == 1u)
    {
        e->type = D_DESC_ELEM_SLOT;
        d_internal_desc_spec(_c, _text, _size, e);

        // a lemma binds no slot
        if (e->type == D_DESC_ELEM_LEMMA)
        {
            --_c->slots;
            e->slot = 0;
        }

        return;
    }

    s = words[0][1] - words[0][0];

    if ( (n == 2u) && (s == 4u) &&
         (memcmp(_text + words[0][0], "many", 4) == 0) )
    {
        e->type = D_DESC_ELEM_MANY;
        d_internal_desc_spec(_c, _text + words[1][0],
                             words[1][1] - words[1][0], e);

        return;
    }

    if ( (n == 3u) &&
         ( ((s == 4u) && (memcmp(_text + words[0][0], "list", 4) == 0)) ||
           ((s == 5u) && (memcmp(_text + words[0][0], "list1", 5) == 0)) ||
           ((s == 4u) && (memcmp(_text + words[0][0], "join", 4) == 0)) ) )
    {
        e->type = D_DESC_ELEM_LIST;
        d_internal_desc_spec(_c, _text + words[1][0],
                             words[1][1] - words[1][0], e);
        t = words[2][1] - words[2][0];

        if (t >= sizeof(lower))
        {
            d_internal_desc_refuse(_c, "not a word", _text, _size);

            return;
        }

        d_desc_fold(_text + words[2][0], t, lower);

        e->symbol = d_desc_symbol(_c->session, lower, t);

        if (memcmp(_text + words[0][0], "join", 4) == 0)
        {
            e->separator = e->symbol;
        }
        else
        {
            e->separator = d_desc_symbol(_c->session, ",", 1);
        }

        if (s == 5u)
        {
            e->mode |= D_DESC_MODE_ONE;
        }

        return;
    }

    d_internal_desc_refuse(_c, "not a slot", _text, _size);

    return;
}

static int
d_internal_desc_pattern(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size,
    int                                _inner
)
{
    struct dj_desc_elem*   e;
    size_t                 at = 0;
    size_t                 start;
    size_t                 end;
    size_t                 slots;
    size_t                 index;

    while (!_c->failed)
    {
        at = d_internal_desc_piece(_text, _size, at, &start, &end);

        if (start >= end)
        {
            break;
        }

        if ( (_text[start] == '"') &&
             ((end - start < 2u) || (_text[end - 1] != '"')) )
        {
            d_internal_desc_refuse(_c, "an unended quote", _text + start,
                                   end - start);

            break;
        }

        if ( ((_text[start] == '{') || (_text[start] == '[')) &&
             ( (end - start < 2u) ||
               (_text[end - 1] != ((_text[start] == '{') ? '}' : ']')) ) )
        {
            d_internal_desc_refuse(_c, "an unclosed { or [", _text + start,
                                   end - start);

            break;
        }

        if (_text[start] == '[')
        {
            e = d_internal_desc_elem(_c);

            if (e == NULL)
            {
                break;
            }

            index   = _c->session->grammar.elem_count - 1u;
            e->type = D_DESC_ELEM_OPT;
            e->bit  = (uint8_t)_c->bits++;
            e->lo   = (uint16_t)_c->session->grammar.elem_count;
            slots   = _c->slots;
            d_internal_desc_pattern(_c, _text + start + 1, end - start - 2u,
                                    1);
            e = &_c->session->grammar.elems[index];
            e->hi = (uint16_t)_c->session->grammar.elem_count;

            if (_c->slots != slots)
            {
                d_internal_desc_refuse(_c, "a slot left out by [ ]",
                                       _text + start, end - start);
            }

            continue;
        }

        if (_text[start] == '{')
        {
            d_internal_desc_braces(_c, _text + start + 1, end - start - 2u);

            continue;
        }

        d_internal_desc_lit(_c, _text + start, end - start);
    }

    (void)_inner;

    return _c->failed ? -1 : 0;
}

//==============================================================================
// 3.  A CONSTRUCTION'S LINE
//==============================================================================

static int
d_internal_desc_highest_slot(
    const struct dj_desc_term* _term
)
{
    int    most = -1;
    int    k;
    size_t i;

    if (_term == NULL)
    {
        return -1;
    }

    if (_term->kind == D_DESC_TERM_SLOT)
    {
        return (int)_term->symbol;
    }

    if (_term->kind == D_DESC_TERM_LIST)
    {
        for (i = 0; i < _term->count; ++i)
        {
            k = d_internal_desc_highest_slot(_term->items[i]);

            if (k > most)
            {
                most = k;
            }
        }
    }

    return most;
}

// how many of a meaning's atoms are not slots: an idiom's whole term is
static unsigned
d_internal_desc_fixed(
    const struct dj_desc_term* _term
)
{
    unsigned fixed = 0;
    size_t   i;

    if ( (_term == NULL) || (_term->kind == D_DESC_TERM_SLOT) )
    {
        return 0u;
    }

    if (_term->kind != D_DESC_TERM_LIST)
    {
        return 1u;
    }

    for (i = 0; i < _term->count; ++i)
    {
        fixed += d_internal_desc_fixed(_term->items[i]);
    }

    return fixed;
}

// where the header's ':' is (the first with a space before it and white space
// after it) and where the meaning's "=>" is (the first after that); -1 when
// either is not there
static int
d_internal_desc_split(
    const char* _line,
    size_t      _size,
    size_t*     _colon,
    size_t*     _arrow
)
{
    size_t colon;
    size_t arrow;

    for (colon = 0; colon + 1u < _size; ++colon)
    {
        if ( (_line[colon] == ':') &&
             ((colon == 0u) || (_line[colon - 1] == ' ')) &&
             ((_line[colon + 1] == ' ') || (_line[colon + 1] == '\t')) )
        {
            break;
        }
    }

    for (arrow = colon; arrow + 1u < _size; ++arrow)
    {
        if ( (_line[arrow] == '=') && (_line[arrow + 1] == '>') )
        {
            break;
        }
    }

    *_colon = colon;
    *_arrow = arrow;

    return ( (colon + 1u >= _size) || (arrow + 1u >= _size) ) ? -1 : 0;
}

// a word spelled with _first first and _rest after: "ABC", "a.b-c"
static int
d_internal_desc_spelled(
    const char* _text,
    size_t      _size,
    const char* _first,
    const char* _rest
)
{
    size_t i;

    if ( (_size == 0u) || (strchr(_first, _text[0]) == NULL) ||
         (_text[0] == '\0') )
    {
        return 0;
    }

    for (i = 1; i < _size; ++i)
    {
        if ( (_text[i] == '\0') || (strchr(_rest, _text[i]) == NULL) )
        {
            return 0;
        }
    }

    return 1;
}

#define D_INTERNAL_DESC_CAPITALS   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define D_INTERNAL_DESC_SMALL      "abcdefghijklmnopqrstuvwxyz"

// an attribute after the name: a tone, read or say, rank=N, cost=N
static int
d_internal_desc_attribute(
    struct dj_internal_desc_compile*   _c,
    struct dj_desc_construction*       _x,
    const char*                        _text,
    size_t                             _size
)
{
    if ( (_size == 5u) && (memcmp(_text, "terse", 5) == 0) )
    {
        _x->tone = D_DESC_TONE_TERSE;
    }
    else if ( (_size == 5u) && (memcmp(_text, "plain", 5) == 0) )
    {
        _x->tone = D_DESC_TONE_PLAIN;
    }
    else if ( (_size == 7u) && (memcmp(_text, "elegant", 7) == 0) )
    {
        _x->tone = D_DESC_TONE_ELEGANT;
    }
    else if ( (_size == 4u) && (memcmp(_text, "read", 4) == 0) )
    {
        _x->use = D_DESC_USE_READ;
    }
    else if ( (_size == 3u) && (memcmp(_text, "say", 3) == 0) )
    {
        _x->use = D_DESC_USE_SAY;
    }
    else if ( (_size > 5u) && (memcmp(_text, "rank=", 5) == 0) )
    {
        _x->rank = (int16_t)strtol(_text + 5, NULL, 10);
    }
    else if ( (_size > 5u) && (memcmp(_text, "cost=", 5) == 0) )
    {
        _x->cost = (uint8_t)strtol(_text + 5, NULL, 10);
    }
    else
    {
        d_internal_desc_refuse(_c, "not an attribute", _text, _size);

        return -1;
    }

    return 0;
}

// the header, up to the ':': its category, its name and its attributes
static int
d_internal_desc_header(
    struct dj_internal_desc_compile*   _c,
    struct dj_desc_construction*       _x,
    const char*                        _line,
    size_t                             _colon
)
{
    size_t at = 0;
    size_t start;
    size_t end;
    int    category;
    int    field = 0;

    while (at < _colon)
    {
        at = d_internal_desc_piece(_line, _colon, at, &start, &end);

        if (start >= end)
        {
            break;
        }

        if ( (field == 0) &&
             !d_internal_desc_spelled(_line + start, end - start,
                                      D_INTERNAL_DESC_CAPITALS,
                                      D_INTERNAL_DESC_CAPITALS
                                      "0123456789") )
        {
            d_internal_desc_refuse(_c, "not a category, capitals first",
                                   _line + start, end - start);

            return -1;
        }

        if (field == 0)
        {
            category = d_desc_grammar_category(_c->session, _line + start,
                                               end - start);

            if (category < 0)
            {
                d_internal_desc_refuse(_c, "too many categories",
                                       _line + start, end - start);

                return -1;
            }

            if (!d_internal_desc_scope_lets(_c, category, 1, _line + start,
                                            end - start))
            {
                return -1;
            }

            _x->category = (uint16_t)category;
        }
        else if (field == 1)
        {
            if (!d_internal_desc_spelled(_line + start, end - start,
                                         D_INTERNAL_DESC_SMALL,
                                         D_INTERNAL_DESC_SMALL
                                         "0123456789.-"))
            {
                d_internal_desc_refuse(_c, "not a name, small letters "
                                       "first", _line + start, end - start);

                return -1;
            }

            _x->name = d_internal_desc_scoped_name(_c, _line + start,
                                                   end - start);

            if (_x->name == 0u)
            {
                d_internal_desc_refuse(_c, "a name too long with its "
                                       "pack's", _line + start, end - start);

                return -1;
            }
        }
        else if (d_internal_desc_attribute(_c, _x, _line + start,
                                           end - start) != 0)
        {
            return -1;
        }

        ++field;
    }

    if (field < 2)
    {
        d_internal_desc_refuse(_c, "a construction needs a category and a "
                               "name", _line, _colon);

        return -1;
    }

    return 0;
}

// the meaning after "=>", and what the reader wants of it: the slot whose
// features the reading has (the one the meaning is, or the first it names
// after its head: (np $3 ...)'s noun), its head and its fixed atoms
static int
d_internal_desc_meaning(
    struct dj_internal_desc_compile*   _c,
    struct dj_desc_construction*       _x,
    const char*                        _text,
    size_t                             _size
)
{
    const struct dj_desc_term*   m;
    unsigned                     fixed;

    m = d_desc_term_parse(_c->session, &_c->session->keep, _text, _size, 1);

    if (m == NULL)
    {
        d_internal_desc_refuse(_c, "not a meaning", _text, _size);

        return -1;
    }

    _x->meaning = m;
    _x->lead    = 0xFFu;

    if (m->kind == D_DESC_TERM_SLOT)
    {
        _x->lead = (uint8_t)m->symbol;
    }
    else if ( (m->kind == D_DESC_TERM_LIST) && (m->count >= 2u) &&
              (m->items[1]->kind == D_DESC_TERM_SLOT) &&
              !(m->items[1]->flags & D_DESC_TERM_FLAG_SPLICE) )
    {
        _x->lead = (uint8_t)m->items[1]->symbol;
    }

    if (d_internal_desc_highest_slot(m) >= (int)_x->slots)
    {
        d_internal_desc_refuse(_c, "the meaning names a slot the pattern has "
                               "not", _text, _size);

        return -1;
    }

    fixed     = d_internal_desc_fixed(m);
    _x->head  = d_desc_term_head(m);
    _x->fixed = (uint8_t)((fixed > 255u) ? 255u : fixed);

    return 0;
}

static int
d_internal_desc_construction(
    struct dj_internal_desc_compile*   _c,
    const char*                        _line,
    size_t                             _size
)
{
    struct dj_desc_grammar*        g = &_c->session->grammar;
    struct dj_desc_construction*   x;
    struct dj_desc_construction*   grown;
    size_t                         colon;
    size_t                         arrow;
    size_t                         capacity;

    if (d_internal_desc_split(_line, _size, &colon, &arrow) != 0)
    {
        d_internal_desc_refuse(_c, "not CAT name : pattern => meaning", _line,
                               _size);

        return -1;
    }

    if (g->count == g->capacity)
    {
        capacity = (g->capacity == 0u) ? 64u : g->capacity * 2u;
        grown    = (struct dj_desc_construction*)realloc(
                       g->constructions, sizeof(*grown) * capacity);

        if (grown == NULL)
        {
            _c->failed = 1;

            return -1;
        }

        g->constructions = grown;
        g->capacity      = capacity;
    }

    x = &g->constructions[g->count];
    memset(x, 0, sizeof(*x));

    if (d_internal_desc_header(_c, x, _line, colon) != 0)
    {
        return -1;
    }

    _c->slots = 0;
    _c->bits  = 0;
    x->lo     = (uint16_t)g->elem_count;

    if (d_internal_desc_pattern(_c, _line + colon + 1, arrow - colon - 1u,
                                0) != 0)
    {
        return -1;
    }

    x        = &g->constructions[g->count];
    x->hi    = (uint16_t)g->elem_count;
    x->slots = (uint8_t)_c->slots;
    x->bits  = (uint8_t)_c->bits;

    if (x->hi == x->lo)
    {
        d_internal_desc_refuse(_c, "a construction with no pattern", _line,
                               _size);

        return -1;
    }

    if (d_internal_desc_meaning(_c, x, _line + arrow + 2,
                                _size - arrow - 2u) != 0)
    {
        return -1;
    }

    ++g->count;

    return 0;
}


//==============================================================================
// 4.  CATEGORIES THAT READ NO WORDS, AND LEFT RECURSION
//==============================================================================

// a category's bit among a grammar's, the slot's category for one that takes
// a category, 0 for another element
static uint64_t
d_internal_desc_category_bit(
    const struct dj_desc_elem* _e
)
{
    if ( ( (_e->type == D_DESC_ELEM_SLOT) ||
           (_e->type == D_DESC_ELEM_LIST) ||
           (_e->type == D_DESC_ELEM_MANY) ) &&
         (_e->take & D_DESC_TAKE_CATEGORY) )
    {
        return (uint64_t)1 << (_e->take & 0xFFu);
    }

    return 0u;
}

// whether an element may read no words, given the categories that may: an
// optional or a run may always, a slot or a list of a category that may
static int
d_internal_desc_reads_none(
    const struct dj_desc_elem*   _e,
    uint64_t                     _empty
)
{
    if ( (_e->type == D_DESC_ELEM_OPT) || (_e->type == D_DESC_ELEM_MANY) )
    {
        return 1;
    }

    return ( (_e->type == D_DESC_ELEM_SLOT) ||
             (_e->type == D_DESC_ELEM_LIST) ) &&
           ( (d_internal_desc_category_bit(_e) & _empty) != 0u );
}

// whether an element may read one reading of its category and nothing more:
// a slot, a run of one item, a list where a list of one is a list
static int
d_internal_desc_one_of(
    const struct dj_desc_elem* _e
)
{
    return (d_internal_desc_category_bit(_e) != 0u) &&
           ( (_e->type != D_DESC_ELEM_LIST) ||
             ((_e->mode & D_DESC_MODE_ONE) != 0u) );
}

/*
d_internal_desc_walk
  A construction's elements walked as reading takes them, given the
categories that may read no words: the categories it may begin with, before
a word is read (*_firsts); those it may read and no word besides (*_alone:
one slot, or one item of a run or a list, every other element empty); and
whether it may read no words at all. An optional's and a choice's words are
one element.
*/
static int
d_internal_desc_walk(
    const struct dj_desc_grammar*         _g,
    const struct dj_desc_construction*    _x,
    uint64_t                              _empty,
    uint64_t*                             _firsts,
    uint64_t*                             _alone
)
{
    const struct dj_desc_elem*   e;
    size_t                       i;
    size_t                       words = 0;   // elements that must read some
    int                          leading = 1;

    for (i = _x->lo; i < _x->hi; i = d_desc_piece_end(_g, i))
    {
        e = &_g->elems[i];

        if (leading)
        {
            *_firsts |= d_internal_desc_category_bit(e);
            leading   = d_internal_desc_reads_none(e, _empty);
        }

        words += d_internal_desc_reads_none(e, _empty) ? 0u : 1u;
    }

    // a category element is alone when every other element may read none
    for (i = _x->lo; i < _x->hi; i = d_desc_piece_end(_g, i))
    {
        e = &_g->elems[i];

        if ( d_internal_desc_one_of(e) &&
             (words == (d_internal_desc_reads_none(e, _empty) ? 0u : 1u)) )
        {
            *_alone |= d_internal_desc_category_bit(e);
        }
    }

    return leading;
}

/*
d_internal_desc_empties
  Which of the grammar's categories may read no words: those with a
construction of only optionals, runs and such categories, found to a fixed
point. Refuses, naming it, a run, a list or a join of a category that may
read no words, whose items would be nothing: -1, else 0, with the
categories' bits in *_empty.
*/
static int
d_internal_desc_empties(
    struct dj_internal_desc_compile*   _c,
    uint64_t*                          _empty
)
{
    const struct dj_desc_grammar*   g = &_c->session->grammar;
    const char*                     name;
    uint64_t                        firsts;
    uint64_t                        ones;
    size_t                          i;
    size_t                          k;
    int                             changed = 1;

    *_empty = 0u;

    while (changed)
    {
        changed = 0;

        for (i = 0; i < g->count; ++i)
        {
            firsts = 0u;
            ones   = 0u;

            if ( (g->constructions[i].use != D_DESC_USE_SAY) &&
                 !(*_empty & ((uint64_t)1 << g->constructions[i].category)) &&
                 d_internal_desc_walk(g, &g->constructions[i], *_empty,
                                      &firsts, &ones) )
            {
                *_empty |= (uint64_t)1 << g->constructions[i].category;
                changed  = 1;
            }
        }
    }

    // a run's, a list's or a join's items must read words
    for (i = 0; i < g->count; ++i)
    {
        for (k = g->constructions[i].lo; k < g->constructions[i].hi; ++k)
        {
            if ( ( (g->elems[k].type == D_DESC_ELEM_MANY) ||
                   (g->elems[k].type == D_DESC_ELEM_LIST) ) &&
                 (d_internal_desc_category_bit(&g->elems[k]) & *_empty) )
            {
                name = d_desc_symbol_text(
                           _c->session,
                           g->categories[g->elems[k].take & 0xFFu]);
                d_internal_desc_refuse(_c, "a run, list or join of a "
                                       "category that can read no words",
                                       name, strlen(name));

                return -1;
            }
        }
    }

    return 0;
}

/*
d_internal_desc_left
  What the grammar's categories may begin with: one that may begin with
itself (left recursion) is read by step 5's parser, and not by the chart
reader, kept as its oracle (grammar.left). Refuses, naming it, a category
that may read itself and nothing more, since every sentence it reads would
read endlessly many ways; and what d_internal_desc_empties refuses.
*/
static int
d_internal_desc_left(
    struct dj_internal_desc_compile* _c
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    uint64_t                  reach[D_DESC_CATEGORIES_MOST];
    uint64_t                  alone[D_DESC_CATEGORIES_MOST];
    uint64_t                  empty;
    uint64_t                  before;
    const char*               name;
    size_t                    i;
    size_t                    k;
    int                       changed;

    if (d_internal_desc_empties(_c, &empty) != 0)
    {
        return -1;
    }

    for (i = 0; i < D_DESC_CATEGORIES_MOST; ++i)
    {
        reach[i] = 0u;
        alone[i] = 0u;
    }

    for (i = 0; i < g->count; ++i)
    {
        if (g->constructions[i].use != D_DESC_USE_SAY)
        {
            (void)d_internal_desc_walk(g, &g->constructions[i], empty,
                                       &reach[g->constructions[i].category],
                                       &alone[g->constructions[i].category]);
        }
    }

    for (changed = 1; changed; )
    {
        changed = 0;

        for (i = 0; i < g->category_count; ++i)
        {
            for (k = 0; k < g->category_count; ++k)
            {
                if (reach[i] & ((uint64_t)1 << k))
                {
                    before    = reach[i];
                    reach[i] |= reach[k];
                    changed  |= (reach[i] != before);
                }

                if (alone[i] & ((uint64_t)1 << k))
                {
                    before    = alone[i];
                    alone[i] |= alone[k];
                    changed  |= (alone[i] != before);
                }
            }
        }
    }

    g->left = 0u;

    for (i = 0; i < g->category_count; ++i)
    {
        name = d_desc_symbol_text(_c->session, g->categories[i]);

        if (alone[i] & ((uint64_t)1 << i))
        {
            d_internal_desc_refuse(_c, "a category that can read itself and "
                                   "no word more", name, strlen(name));

            return -1;
        }

        if ( (g->left == 0u) && (reach[i] & ((uint64_t)1 << i)) )
        {
            g->left = g->categories[i];
        }
    }

    return 0;
}


//==============================================================================
// 5.  EXPECT LINES AND TERMINALS
//==============================================================================

/*
d_internal_desc_put
  Puts text after the *_length bytes written, as much as fits with its NUL,
and counts all of it, as snprintf does.
*/
static void
d_internal_desc_put(
    char*         _out,
    size_t        _capacity,
    size_t*       _length,
    const char*   _text
)
{
    for (; *_text != '\0'; ++_text, ++*_length)
    {
        if ( (_out != NULL) && (*_length + 1u < _capacity) )
        {
            _out[*_length]      = *_text;
            _out[*_length + 1u] = '\0';
        }
    }

    return;
}

size_t
d_desc_terminal_name(
    const struct dj_desc*        _session,
    const struct dj_desc_elem*   _e,
    char*                        _out,
    size_t                       _capacity
)
{
    char               features[128];
    size_t             length = 0;
    size_t             k;
    dj_desc_features   want   = _e->want;

    if ( (_out != NULL) && (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // a verb slot that agrees reads the present indicative where it says no
    // tense or mood, as the reader reads it (d_internal_desc_verb_want): its
    // terminal is that one, and a verb slot that agrees with nothing and
    // wants nothing, which reads only the lemma, is another
    if ( (_e->type == D_DESC_ELEM_SLOT) && (_e->take == D_DESC_TAKE_VERB) &&
         (_e->agree != 0u) )
    {
        if ((want & D_DESC_DIM(_session->language, TENSE)) == 0u)
        {
            want |= D_DESC_VAL(_session->language, TENSE, PRESENT);
        }

        if ((want & D_DESC_DIM(_session->language, MOOD)) == 0u)
        {
            want |= D_DESC_VAL(_session->language, MOOD, INDICATIVE);
        }
    }

    if ( (_e->type == D_DESC_ELEM_LIT) || (_e->type == D_DESC_ELEM_ART) )
    {
        d_internal_desc_put(_out, _capacity, &length,
                            (_e->type == D_DESC_ELEM_ART)
                                ? "a" : d_desc_symbol_text(_session,
                                                           _e->symbol));

        return length;
    }

    if ( (_e->type != D_DESC_ELEM_LEMMA) &&
         ( (_e->type != D_DESC_ELEM_SLOT) ||
           (_e->take & D_DESC_TAKE_CATEGORY) ) )
    {
        return 0;
    }

    d_internal_desc_put(_out, _capacity, &length,
                        (_e->type == D_DESC_ELEM_LEMMA) ? "{=" : "{");

    for (k = 0; (_e->type == D_DESC_ELEM_SLOT) &&
                (d_internal_desc_takes[k].name != NULL) &&
                (d_internal_desc_takes[k].take != _e->take); ++k)
    {
    }

    d_internal_desc_put(_out, _capacity, &length,
                        (_e->type == D_DESC_ELEM_LEMMA)
                            ? d_desc_symbol_text(_session, _e->symbol)
                            : (d_internal_desc_takes[k].name != NULL)
                                  ? d_internal_desc_takes[k].name : "?");
    d_internal_desc_put(_out, _capacity, &length,
                        (_e->mode & D_DESC_MODE_NEW) ? ".new" : "");
    d_internal_desc_put(_out, _capacity, &length,
                        (_e->mode & D_DESC_MODE_BASE) ? ".base" : "");

    if ( (want != 0u) &&
         (d_desc_features_write(_session->language, want, features,
                                sizeof(features)) < sizeof(features)) )
    {
        d_internal_desc_put(_out, _capacity, &length, ".");
        d_internal_desc_put(_out, _capacity, &length, features);
    }

    d_internal_desc_put(_out, _capacity, &length, "}");

    return length;
}

size_t
d_desc_piece_end(
    const struct dj_desc_grammar*   _grammar,
    size_t                          _index
)
{
    const struct dj_desc_elem*   e = &_grammar->elems[_index];

    return ( (e->type == D_DESC_ELEM_OPT) || (e->type == D_DESC_ELEM_ALT) )
               ? (size_t)e->hi : _index + 1u;
}

/*
d_internal_desc_item_name
  What a {many X} or a list takes, as a piece's name writes it: a category's
name, without the features it wants, which a reduction checks; a word slot's
terminal name, without its braces.
*/
static void
d_internal_desc_item_name(
    const struct dj_desc*        _session,
    const struct dj_desc_elem*   _e,
    char*                        _out,
    size_t                       _capacity,
    size_t*                      _length
)
{
    struct dj_desc_elem   slot = *_e;
    char                  name[256];
    size_t                n;

    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        d_internal_desc_put(_out, _capacity, _length,
                            d_desc_symbol_text(
                                _session,
                                _session->grammar.categories[_e->take &
                                                             0xFFu]));

        return;
    }

    slot.type = D_DESC_ELEM_SLOT;
    n         = d_desc_terminal_name(_session, &slot, name, sizeof(name));

    if ( (n >= 2u) && (n < sizeof(name)) )
    {
        name[n - 1u] = '\0';
        d_internal_desc_put(_out, _capacity, _length, name + 1);
    }

    return;
}

static void
d_internal_desc_run_name(
    const struct dj_desc*   _session,
    size_t                  _lo,
    size_t                  _hi,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _length
);

/*
d_internal_desc_choice_name
  An ALT's name: its runs of words, split at the LIT elements whose symbol is
0, between braces and bars.
*/
static void
d_internal_desc_choice_name(
    const struct dj_desc*        _session,
    const struct dj_desc_elem*   _e,
    char*                        _out,
    size_t                       _capacity,
    size_t*                      _length
)
{
    const struct dj_desc_elem*   elems = _session->grammar.elems;
    size_t                       lo;
    size_t                       i;

    d_internal_desc_put(_out, _capacity, _length, "{");

    for (lo = _e->lo, i = _e->lo; i <= _e->hi; ++i)
    {
        if ( (i < _e->hi) &&
             !( (elems[i].type == D_DESC_ELEM_LIT) &&
                (elems[i].symbol == 0u) ) )
        {
            continue;
        }

        d_internal_desc_put(_out, _capacity, _length,
                            (lo != _e->lo) ? "|" : "");
        d_internal_desc_run_name(_session, lo, i, _out, _capacity, _length);
        lo = i + 1u;
    }

    d_internal_desc_put(_out, _capacity, _length, "}");

    return;
}

/*
d_internal_desc_piece_name
  One piece's name after the *_length bytes written (d_desc_piece_name).
*/
static void
d_internal_desc_piece_name(
    const struct dj_desc*   _session,
    size_t                  _index,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _length
)
{
    const struct dj_desc_elem*   e = &_session->grammar.elems[_index];
    char                         name[256];

    switch (e->type)
    {
        case D_DESC_ELEM_OPT:
            d_internal_desc_put(_out, _capacity, _length, "[");
            d_internal_desc_run_name(_session, e->lo, e->hi, _out, _capacity,
                                     _length);
            d_internal_desc_put(_out, _capacity, _length, "]");
            break;

        case D_DESC_ELEM_ALT:
            d_internal_desc_choice_name(_session, e, _out, _capacity,
                                        _length);
            break;

        case D_DESC_ELEM_AGREE:
            d_internal_desc_put(_out, _capacity, _length, "{");
            d_internal_desc_put(_out, _capacity, _length,
                                d_desc_symbol_text(_session, e->symbol));
            d_internal_desc_put(_out, _capacity, _length, "|");
            d_internal_desc_put(_out, _capacity, _length,
                                d_desc_symbol_text(_session, e->separator));
            d_internal_desc_put(_out, _capacity, _length, "}");
            break;

        case D_DESC_ELEM_MANY:
        case D_DESC_ELEM_LIST:
            d_internal_desc_put(_out, _capacity, _length,
                                (e->type == D_DESC_ELEM_MANY)
                                    ? "{many "
                                    : (e->symbol == e->separator)
                                          ? "{join "
                                          : (e->mode & D_DESC_MODE_ONE)
                                                ? "{list1 " : "{list ");
            d_internal_desc_item_name(_session, e, _out, _capacity, _length);

            if (e->type == D_DESC_ELEM_LIST)
            {
                d_internal_desc_put(_out, _capacity, _length, " ");
                d_internal_desc_put(_out, _capacity, _length,
                                    d_desc_symbol_text(_session, e->symbol));
            }

            d_internal_desc_put(_out, _capacity, _length, "}");
            break;

        default:
            if ( (e->type == D_DESC_ELEM_SLOT) &&
                 (e->take & D_DESC_TAKE_CATEGORY) )
            {
                d_internal_desc_put(_out, _capacity, _length, "{");
                d_internal_desc_item_name(_session, e, _out, _capacity,
                                          _length);
                d_internal_desc_put(_out, _capacity, _length, "}");

                break;
            }

            if (d_desc_terminal_name(_session, e, name, sizeof(name)) <
                sizeof(name))
            {
                d_internal_desc_put(_out, _capacity, _length, name);
            }

            break;
    }

    return;
}

/*
d_internal_desc_run_name
  The pieces of elements _lo to _hi, one space apart.
*/
static void
d_internal_desc_run_name(
    const struct dj_desc*   _session,
    size_t                  _lo,
    size_t                  _hi,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _length
)
{
    size_t   i;

    for (i = _lo; i < _hi; i = d_desc_piece_end(&_session->grammar, i))
    {
        d_internal_desc_put(_out, _capacity, _length, (i != _lo) ? " " : "");
        d_internal_desc_piece_name(_session, i, _out, _capacity, _length);
    }

    return;
}

size_t
d_desc_piece_name(
    const struct dj_desc*   _session,
    size_t                  _index,
    char*                   _out,
    size_t                  _capacity
)
{
    size_t   length = 0;

    if ( (_out != NULL) && (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    d_internal_desc_piece_name(_session, _index, _out, _capacity, &length);

    return length;
}

/*
d_internal_desc_item
  The next item of an expect line, from *_at: a run of characters to white
space outside brackets and braces, its start in *_start. Returns its length,
0 at the line's end, and moves *_at past it.
*/
static size_t
d_internal_desc_item(
    const char*   _line,
    size_t        _size,
    size_t*       _at,
    size_t*       _start
)
{
    size_t   depth = 0;
    size_t   i;

    while ( (*_at < _size) &&
            ( (_line[*_at] == ' ') || (_line[*_at] == '\t') ) )
    {
        ++*_at;
    }

    for (*_start = *_at, i = *_at; i < _size; ++i)
    {
        if ( (_line[i] == '[') || (_line[i] == '{') )
        {
            ++depth;
        }
        else if ( ( (_line[i] == ']') || (_line[i] == '}') ) &&
                  (depth != 0u) )
        {
            --depth;
        }
        else if ( ( (_line[i] == ' ') || (_line[i] == '\t') ) &&
                  (depth == 0u) )
        {
            break;
        }
    }

    *_at = i;

    return i - *_start;
}

/*
d_internal_desc_expect_own
  An expect line's construction, as a symbol: in a pack's grammar, the
pack's own of that name if it has one, else the core's or the program's.
*/
static uint32_t
d_internal_desc_expect_own(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size
)
{
    const struct dj_desc_grammar*   g = &_c->session->grammar;
    uint32_t                        own;
    size_t                          i;

    own = (_c->scope != NULL) ? d_internal_desc_scoped_name(_c, _text, _size)
                              : 0u;

    for (i = 0; (own != 0u) && (i < g->count); ++i)
    {
        if (g->constructions[i].name == own)
        {
            return own;
        }
    }

    return d_desc_symbol(_c->session, _text, _size);
}

/*
d_internal_desc_expect_name
  An expect line's A or B, as a symbol: a construction's name, or a piece
([that], {many PRE}) by its name, one way for every way of writing it
(d_desc_piece_name): the piece is compiled as a pattern of one piece, named,
and taken back, with any category it named first. 0 for neither, refused
with why when the piece is no piece.
*/
static uint32_t
d_internal_desc_expect_name(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size
)
{
    struct dj_desc_grammar*           g = &_c->session->grammar;
    struct dj_internal_desc_compile   piece = *_c;
    const size_t                      elems      = g->elem_count;
    const size_t                      categories = g->category_count;
    char                              name[D_CFG_DESC_LINE];
    uint32_t                          symbol = 0;
    size_t                            n;
    size_t                            i;

    if ( (_size == 0u) || (_size >= D_CFG_DESC_LINE) )
    {
        return 0;
    }

    if ( (_text[0] != '[') && (_text[0] != '{') )
    {
        for (i = 0; i < _size; ++i)
        {
            if ( !( ( (_text[i] >= 'a') && (_text[i] <= 'z') ) ||
                    ( (i != 0u) &&
                      ( ( (_text[i] >= '0') && (_text[i] <= '9') ) ||
                        (_text[i] == '.') || (_text[i] == '-') ) ) ) )
            {
                return 0;
            }
        }

        return d_internal_desc_expect_own(_c, _text, _size);
    }

    piece.slots = 0;
    piece.bits  = 0;

    if ( (d_internal_desc_pattern(&piece, _text, _size, 0) == 0) &&
         (g->elem_count > elems) &&
         (d_desc_piece_end(g, elems) == g->elem_count) )
    {
        n      = d_desc_piece_name(_c->session, elems, name, sizeof(name));
        symbol = (n < sizeof(name)) ? d_desc_symbol(_c->session, name, n)
                                    : 0u;
    }
    else if (!piece.failed)
    {
        d_internal_desc_refuse(&piece, "not one piece", _text, _size);
    }

    _c->failed        = piece.failed;
    g->elem_count     = elems;
    g->category_count = categories;

    return symbol;
}

/*
d_internal_desc_expect_word
  An expect line's word, as a terminal's name (d_desc_terminal_name), as a
symbol: a word or a mark, folded, or "quoted"; a word slot or a lemma in
braces ({noun.sg}, {=be.past}). 0, refused, for anything else.
*/
static uint32_t
d_internal_desc_expect_word(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size
)
{
    struct dj_desc_elem   e;
    char                  name[256];
    size_t                n;

    memset(&e, 0, sizeof(e));
    e.type = D_DESC_ELEM_LIT;

    if ( (_size >= 2u) && (_text[0] == '{') && (_text[_size - 1] == '}') )
    {
        e.type = D_DESC_ELEM_SLOT;

        if ( (_size == 2u) || ( (_text[1] >= 'A') && (_text[1] <= 'Z') ) ||
             (d_internal_desc_spec(_c, _text + 1, _size - 2u, &e) != 0) )
        {
            d_internal_desc_refuse(_c, "an expected word that is no "
                                   "terminal", _text, _size);

            return 0;
        }
    }
    else
    {
        if ( (_size >= 2u) && (_text[0] == '"') &&
             (_text[_size - 1] == '"') )
        {
            ++_text;
            _size -= 2u;
        }

        if ( (_size == 0u) || (_size >= sizeof(name)) || (_text[0] == '[') ||
             (_text[0] == '{') )
        {
            d_internal_desc_refuse(_c, "not a word", _text, _size);

            return 0;
        }

        d_desc_fold(_text, _size, name);
        e.symbol = d_desc_symbol(_c->session, name, _size);
    }

    n = d_desc_terminal_name(_c->session, &e, name, sizeof(name));

    return ( (n == 0u) || (n >= sizeof(name)) )
               ? 0u : d_desc_symbol(_c->session, name, n);
}

/*
d_internal_desc_expect_grow
  Room for one more expect line and _words more words.
*/
static int
d_internal_desc_expect_grow(
    struct dj_desc_grammar*   _g,
    size_t                    _words
)
{
    struct dj_desc_expect*   lines;
    uint32_t*                words;
    size_t                   capacity;

    if (_g->expect_count == _g->expect_capacity)
    {
        capacity = (_g->expect_capacity == 0u) ? 32u
                                               : _g->expect_capacity * 2u;
        lines    = (struct dj_desc_expect*)realloc(_g->expects,
                                                   sizeof(*lines) * capacity);

        if (lines == NULL)
        {
            return -1;
        }

        _g->expects         = lines;
        _g->expect_capacity = capacity;
    }

    if (_g->expect_word_count + _words > _g->expect_word_capacity)
    {
        capacity = _g->expect_word_capacity + _words + 64u;
        words    = (uint32_t*)realloc(_g->expect_words,
                                      sizeof(*words) * capacity);

        if (words == NULL)
        {
            return -1;
        }

        _g->expect_words         = words;
        _g->expect_word_capacity = capacity;
    }

    return 0;
}

/*
d_internal_desc_expect
  An expect line: "expect A B on W..." or "expect A shift on W...", its
comment already gone. Kept, for step 4's frontend to check its names and
words against the tables.
*/
static int
d_internal_desc_expect(
    struct dj_internal_desc_compile*   _c,
    const char*                        _line,
    size_t                             _size,
    int                                _number
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    struct dj_desc_expect     x;
    size_t                    at = 0;
    size_t                    start;
    size_t                    n;
    uint32_t                  word;

    memset(&x, 0, sizeof(x));
    (void)d_internal_desc_item(_line, _size, &at, &start);   // "expect"
    n       = d_internal_desc_item(_line, _size, &at, &start);
    x.first = d_internal_desc_expect_name(_c, _line + start, n);
    n       = d_internal_desc_item(_line, _size, &at, &start);

    if ( (n != 5u) || (memcmp(_line + start, "shift", 5) != 0) )
    {
        x.second = d_internal_desc_expect_name(_c, _line + start, n);
    }

    if ( (x.first == 0u) ||
         ( (x.second == 0u) &&
           ( (n != 5u) || (memcmp(_line + start, "shift", 5) != 0) ) ) ||
         (d_internal_desc_item(_line, _size, &at, &start) != 2u) ||
         (memcmp(_line + start, "on", 2) != 0) || (at >= _size) )
    {
        d_internal_desc_refuse(_c, "not expect A B|shift on WORD...", _line,
                               _size);

        return -1;
    }

    x.line  = (uint32_t)_number;
    x.text  = (uint16_t)( (g->texts > 0xFFFFu) ? 0xFFFFu : g->texts - 1u );
    x.words = (uint32_t)g->expect_word_count;

    while ( (n = d_internal_desc_item(_line, _size, &at, &start)) != 0u )
    {
        word = d_internal_desc_expect_word(_c, _line + start, n);

        if ( (word == 0u) || (d_internal_desc_expect_grow(g, 1u) != 0) )
        {
            _c->failed = 1;

            return -1;
        }

        g->expect_words[g->expect_word_count++] = word;
        ++x.word_count;
    }

    if (d_internal_desc_expect_grow(g, 0u) != 0)
    {
        _c->failed = 1;

        return -1;
    }

    g->expects[g->expect_count++] = x;

    return 0;
}


/*
d_internal_desc_open
  An open line: "open CAT ...", the categories a pack may add constructions
to (desc_pack.h), each one the grammar has by now; it opens them for every
pack. A pack's own grammar opens none.
*/
static int
d_internal_desc_open(
    struct dj_internal_desc_compile*   _c,
    const char*                        _line,
    size_t                             _size
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    uint32_t                  symbol;
    size_t                    at = 0;
    size_t                    start;
    size_t                    n;
    size_t                    i;

    if (_c->scope != NULL)
    {
        d_internal_desc_refuse(_c, "a pack's grammar opens no category",
                               _line, _size);

        return -1;
    }

    (void)d_internal_desc_item(_line, _size, &at, &start);   // "open"

    while ( (n = d_internal_desc_item(_line, _size, &at, &start)) != 0u )
    {
        symbol = d_desc_symbol(_c->session, _line + start, n);

        for (i = 0; (i < g->category_count) &&
                    (g->categories[i] != symbol); ++i)
        {
        }

        if ( (i == g->category_count) ||
             !d_internal_desc_spelled(_line + start, n,
                                      D_INTERNAL_DESC_CAPITALS,
                                      D_INTERNAL_DESC_CAPITALS
                                      "0123456789") )
        {
            d_internal_desc_refuse(_c, "open names no category the grammar "
                                   "has", _line + start, n);

            return -1;
        }

        g->open |= (uint64_t)1u << (unsigned)i;
    }

    return 0;
}


//==============================================================================
// 6.  LOADING A GRAMMAR
//==============================================================================

// what a logical line is: nothing (blank, or a comment), a construction, or
// a line that begins with white space and so carries on none
#define D_INTERNAL_DESC_LINE_NONE      0
#define D_INTERNAL_DESC_LINE_SAYS      1
#define D_INTERNAL_DESC_LINE_ORPHAN    2

// one line's text into _line from _n, its \r dropped; 0, or -1 when it does
// not fit
static int
d_internal_desc_copy_line(
    const char* _text,
    size_t      _from,
    size_t      _to,
    char*       _line,
    size_t*     _n,
    size_t      _capacity
)
{
    if ( (_to > _from) && (_text[_to - 1] == '\r') )
    {
        --_to;
    }

    if (*_n + (_to - _from) + 1u > _capacity)
    {
        return -1;
    }

    memcpy(_line + *_n, _text + _from, _to - _from);
    *_n += _to - _from;

    return 0;
}

/*
d_internal_desc_uncomment
  Where the text of a line, _from to _to, ends: at a # after white space and
outside quotes, which begins a comment that runs to the line's end, with the
white space before it dropped; or at _to. *_state carries what the
construction's lines before it left: D_INTERNAL_DESC_IN_QUOTE, a quote open;
D_INTERNAL_DESC_IN_MEANING, its "=>" passed, after which a backslash in a
quote takes the character after it, as a term's text does. A pattern's quoted
word has no escapes.
*/
#define D_INTERNAL_DESC_IN_QUOTE      1u
#define D_INTERNAL_DESC_IN_MEANING    2u

static size_t
d_internal_desc_uncomment(
    const char* _text,
    size_t      _from,
    size_t      _to,
    unsigned*   _state
)
{
    size_t i;

    for (i = _from; i < _to; ++i)
    {
        if (*_state & D_INTERNAL_DESC_IN_QUOTE)
        {
            if ( (_text[i] == '\\') && (i + 1u < _to) &&
                 (*_state & D_INTERNAL_DESC_IN_MEANING) )
            {
                ++i;
            }
            else if (_text[i] == '"')
            {
                *_state &= ~D_INTERNAL_DESC_IN_QUOTE;
            }
        }
        else if (_text[i] == '"')
        {
            *_state |= D_INTERNAL_DESC_IN_QUOTE;
        }
        else if ( (_text[i] == '=') && (i + 1u < _to) && (_text[i + 1] == '>') )
        {
            *_state |= D_INTERNAL_DESC_IN_MEANING;
        }
        else if ( (_text[i] == '#') && (i > _from) &&
                  ((_text[i - 1] == ' ') || (_text[i - 1] == '\t')) )
        {
            while ( (i > _from) &&
                    ((_text[i - 1] == ' ') || (_text[i - 1] == '\t')) )
            {
                --i;
            }

            return i;
        }
    }

    return _to;
}

/*
d_internal_desc_logical
  A logical line at _at: the line, and, if it is a construction, each line
after it that begins with a space or a tab, joined to it by one space (a
blank one or a comment skipped). A comment or a blank line carries nothing
on, and each line's comment after its text is dropped
(d_internal_desc_uncomment). Returns where the next logical line begins;
*_kind is what this one is, *_lines how many lines it took, and *_n its
length, or 0 with *_kind D_INTERNAL_DESC_LINE_SAYS and *_lines 0 when it
is longer than _capacity.
*/
static size_t
d_internal_desc_logical(
    const char* _text,
    size_t      _size,
    size_t      _at,
    char*       _line,
    size_t      _capacity,
    size_t*     _n,
    int*        _kind,
    int*        _lines
)
{
    size_t   end;
    size_t   next;
    size_t   first;
    unsigned state = 0u;
    int      fits;

    for (end = _at; (end < _size) && (_text[end] != '\n'); ++end)
    {
    }

    for (first = _at; (first < end) &&
         ((_text[first] == ' ') || (_text[first] == '\t') ||
          (_text[first] == '\r')); ++first)
    {
    }

    *_n     = 0;
    *_lines = 1;
    *_kind  = ( (first == end) || (_text[first] == '#') )
                  ? D_INTERNAL_DESC_LINE_NONE
                  : (first != _at) ? D_INTERNAL_DESC_LINE_ORPHAN
                                   : D_INTERNAL_DESC_LINE_SAYS;
    fits    = (d_internal_desc_copy_line(_text, _at,
                   d_internal_desc_uncomment(_text, _at, end, &state),
                   _line, _n, _capacity) == 0);

    while ( (*_kind == D_INTERNAL_DESC_LINE_SAYS) && (end + 1u < _size) &&
            ((_text[end + 1] == ' ') || (_text[end + 1] == '\t')) )
    {
        for (next = end + 1u; (next < _size) && (_text[next] != '\n'); ++next)
        {
        }

        for (first = end + 1u; (first < next) &&
             ((_text[first] == ' ') || (_text[first] == '\t') ||
              (_text[first] == '\r')); ++first)
        {
        }

        if ( (first < next) && (_text[first] != '#') && fits )
        {
            _line[(*_n)++] = ' ';
            fits = (d_internal_desc_copy_line(_text, first,
                        d_internal_desc_uncomment(_text, first, next,
                                                  &state),
                        _line, _n, _capacity) == 0);
        }

        ++*_lines;
        end = next;
    }

    if (!fits)
    {
        *_n = 0;
    }

    return end + 1u;
}

// a line's first word, when it is _word followed by white space
static int
d_internal_desc_led(
    const char*   _line,
    size_t        _size,
    const char*   _word
)
{
    size_t n = strlen(_word);

    return (_size > n + 1u) && (memcmp(_line, _word, n) == 0) &&
           ( (_line[n] == ' ') || (_line[n] == '\t') );
}

// the session's grammar as it was before a text that failed
static void
d_internal_desc_grammar_back(
    struct dj_desc_grammar*         _g,
    const struct dj_desc_grammar*   _was
)
{
    _g->count             = _was->count;
    _g->elem_count        = _was->elem_count;
    _g->expect_count      = _was->expect_count;
    _g->expect_word_count = _was->expect_word_count;
    _g->category_count    = _was->category_count;
    _g->open              = _was->open;

    return;
}

int
d_desc_grammar_scoped(
    struct dj_desc*                 _session,
    const char*                     _text,
    size_t                          _size,
    const struct dj_desc_scope*     _scope,
    char*                           _why,
    size_t                          _why_capacity
)
{
    struct dj_internal_desc_compile   c;
    struct dj_desc_grammar            was;
    size_t                            at = 0;
    size_t                            n;
    size_t                            first;
    char                              line[D_CFG_DESC_LINE];
    int                               number = 0;
    int                               lines;
    int                               kind;
    int                               bad = 0;

    if ( (_session == NULL) || (_text == NULL) )
    {
        return -1;
    }

    c.session      = _session;
    c.why          = _why;
    c.why_capacity = _why_capacity;
    c.failed       = 0;
    c.scope        = _scope;
    ++_session->grammar.texts;
    was            = _session->grammar;

    if ( (_why != NULL) && (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    while ( (at < _size) && !bad )
    {
        at = d_internal_desc_logical(_text, _size, at, line,
                                     sizeof(line) - 1u, &n, &kind, &lines);
        number += lines;

        for (first = 0; (first < n) && (line[first] == ' '); ++first)
        {
        }

        if (kind == D_INTERNAL_DESC_LINE_ORPHAN)
        {
            d_internal_desc_refuse(&c, "a line that begins with white space "
                                   "carries on no construction", line, n);
            bad = 1;
        }
        else if ( (kind == D_INTERNAL_DESC_LINE_SAYS) && (n == 0u) )
        {
            d_internal_desc_refuse(&c, "a line longer than a line may be "
                                   "(D_CFG_DESC_LINE), its "
                                   "carried lines joined", _text, 0u);
            bad = 1;
        }
        else if (kind == D_INTERNAL_DESC_LINE_SAYS)
        {
            while ( (n > first) && (line[n - 1] == ' ') )
            {
                --n;
            }

            bad = d_internal_desc_led(line + first, n - first, "expect")
                      ? (d_internal_desc_expect(&c, line + first, n - first,
                                                number - lines + 1) != 0)
                  : d_internal_desc_led(line + first, n - first, "open")
                      ? (d_internal_desc_open(&c, line + first,
                                              n - first) != 0)
                      : (d_internal_desc_construction(&c, line + first,
                                                      n - first) != 0);
        }

        number -= bad ? (lines - 1) : 0;
    }

    if ( bad || (d_internal_desc_left(&c) != 0) )
    {
        d_internal_desc_grammar_back(&_session->grammar, &was);

        return (number != 0) ? number : -1;
    }

    return 0;
}
