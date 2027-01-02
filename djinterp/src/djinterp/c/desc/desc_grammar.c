/*******************************************************************************
* djinterp [desc]                                                 desc_grammar.c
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
* expects (DS3 A), for step 4's frontend to check; "open CAT..." the
* categories a pack may add to; and "adjunct [passive] [cost=N]
* PREP[>ROLE]..." the phrases any verb with frames may take besides its
* frames' (DS27 A), a passive line's in a passive clause only (DS32 A). A
* slot's .framed mode takes a verb with frames only (desc_frames.c), its
* .takesobj, .takesthat, .takesto, .takesas, .takescomp and .takesing one with
* a frame that takes each complement named (DS211 A, DS206 A), a verb slot's
* .to=WORD a verb whose lexicon line says to=WORD, .to= one whose line says
* none (DS164 A), its .se=yes, .se=intr, .se= and .se a verb whose
* line's se= says so, and a pronoun slot's .self is its subject's own, which
* no meaning holds (DS170 A); its .obj=to and .obj= a verb whose line's obj=
* says so (DS168 A).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_grammar.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free, malloc, realloc, strtol
#include <string.h>  // memchr, memcmp, memcpy, memset, strchr, strcmp,
                     // strlen
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                       // uint32_t, uint64_t


//==============================================================================
// 1.  CATEGORIES
//==============================================================================

/*
d_desc_internal_category_in
  The category's bit.
*/
int
d_desc_internal_category_in(
    const struct dj_desc_category_set* _set,
    size_t                             _category
)
{
    return ((_set->words[_category / 64u] >> (_category % 64u)) & 1u) != 0u;
}

/**
 * @brief Puts a category in a set.
 *
 * @param[in,out] _set       the set.
 * @param[in]     _category  the category's index.
 */
static void
d_internal_desc_set_add(
    struct dj_desc_category_set* _set,
    size_t                       _category
)
{
    _set->words[_category / 64u] |= (uint64_t)1u << (_category % 64u);

    return;
}

/**
 * @brief Puts each category of a set in another.
 *
 * @param[in,out] _set   the set.
 * @param[in]     _with  the other, which may be the same.
 * @return 1 when it had not every one, else 0.
 */
static int
d_internal_desc_set_unite(
    struct dj_desc_category_set*       _set,
    const struct dj_desc_category_set* _with
)
{
    int more = 0;

    // each 64 of them
    for (size_t w = 0; w < D_DESC_CATEGORY_WORDS; ++w)
    {
        more           |= ((_with->words[w] & ~_set->words[w]) != 0u);
        _set->words[w] |= _with->words[w];
    }

    return more;
}

/*
d_desc_internal_grammar_category
  A category by its name: the grammar's, or a new one at the end; -1 past
D_DESC_CATEGORIES_MOST.
*/
int
d_desc_internal_grammar_category(
    struct dj_desc* _session,
    const char*     _name,
    size_t          _size
)
{
    struct dj_desc_grammar*   g = &_session->grammar;

    const uint32_t symbol = d_desc_symbol(_session,
                                          _name,
                                          _size);

    // each category, for the one named
    for (size_t i = 0; i < g->category_count; ++i)
    {
        if (g->categories[i] == symbol)
        {
            return (int)i;
        }
    }

    // a new one, while there is room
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

// dj_internal_desc_compile
//   struct: a grammar's text being compiled.
struct dj_internal_desc_compile
{
    struct dj_desc*                 session;       // the session
    char*                           why;           // why it was refused
    size_t                          why_capacity;  // its size in bytes
    unsigned                        slots;         // the construction's
                                                   // slots so far
    unsigned                        bits;          // its options' bits so
                                                   // far
    int                             failed;        // 1 once refused
    const struct dj_desc_scope*     scope;         // a pack's; NULL for the
                                                   // core's and the
                                                   // program's
};

/**
 * @brief Refuses a text with why, unless one was refused already: what is
 *        wrong, and the text, 60 bytes of it at most.
 *
 * @param[in,out] _c     the compiling; failed from now on.
 * @param[in]     _what  what is wrong.
 * @param[in]     _text  the text.
 * @param[in]     _size  its size in bytes.
 */
static void
d_internal_desc_refuse(
    struct dj_internal_desc_compile* _c,
    const char*                      _what,
    const char*                      _text,
    size_t                           _size
)
{
    // the first reason refused is the one kept
    if ( (!_c->failed)      &&
         (_c->why != NULL)  &&
         (_c->why_capacity != 0u) )
    {
        snprintf(_c->why,
                 _c->why_capacity,
                 "%s: '%.*s'",
                 _what,
                 (int)((_size > 60u) ? 60u : _size),
                 _text);
    }

    _c->failed = 1;

    return;
}

/**
 * @brief Whether a pack's grammar may use category _id, as a construction's
 *        (_construction 1) or as a slot's (0), refused with why when not: a
 *        construction adds to a category of the core's or the program's only
 *        where the pack extends it, which the core opens
 *        (d_desc_internal_pack_scope checks that), and a slot may take any of
 *        theirs; any later category must be one the pack defines, so no pack
 *        reads another's. With no scope, any.
 *
 * @param[in,out] _c             the compiling.
 * @param[in]     _id            the category.
 * @param[in]     _construction  1 for a construction's, 0 for a slot's.
 * @param[in]     _text          its name, for why.
 * @param[in]     _size          its size in bytes.
 * @return 1 when it may, else 0.
 */
static int
d_internal_desc_scope_lets(
    struct dj_internal_desc_compile* _c,
    int                              _id,
    int                              _construction,
    const char*                      _text,
    size_t                           _size
)
{
    const struct dj_desc_scope*   s = _c->scope;

    // no scope; or a slot of the core's or the program's categories
    if ( (s == NULL) ||
         ( ((size_t)_id < s->base) &&
           (!_construction) ) )
    {
        return 1;
    }

    // a construction of theirs, only where the pack extends the category
    if ((size_t)_id < s->base)
    {
        if (s->extends & ((uint64_t)1u << (unsigned)_id))
        {
            return 1;
        }

        d_internal_desc_refuse(_c,
                               "a category the pack's header does not "
                               "extend",
                               _text,
                               _size);

        return 0;
    }

    const uint32_t symbol = _c->session->grammar.categories[_id];

    // a later category, only where the pack defines it
    for (size_t i = 0; i < s->define_count; ++i)
    {
        if (s->defines[i] == symbol)
        {
            return 1;
        }
    }

    d_internal_desc_refuse(_c,
                           "a category the pack's header does not "
                           "define",
                           _text,
                           _size);

    return 0;
}

/**
 * @brief A construction's name as a session knows it: as written, or, in a
 *        pack's grammar, its pack's name, a colon, and the name:
 *        "container.stack:cmd.call".
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the name.
 * @param[in]     _size  its size in bytes.
 * @return the name's symbol, or 0 when it does not fit a line.
 */
static uint32_t
d_internal_desc_scoped_name(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    char     name[D_CFG_DESC_LINE] = { 0 };

    // no scope: the name as written
    if (_c->scope == NULL)
    {
        return d_desc_symbol(_c->session,
                             _text,
                             _size);
    }

    const size_t prefix = strlen(_c->scope->prefix);

    // no room for the pack's prefix and the name
    if (prefix + 1u + _size >= sizeof(name))
    {
        return 0;
    }

    memcpy(name,
           _c->scope->prefix,
           prefix);
    name[prefix] = ':';
    memcpy(name + prefix + 1u,
           _text,
           _size);

    return d_desc_symbol(_c->session,
                         name,
                         prefix + 1u + _size);
}

/**
 * @brief A new element at the grammar's end, zeroed; the array doubles when it
 *        is full.
 *
 * @param[in,out] _c  the compiling; failed past 0xFFFF elements or with no
 *                    memory.
 * @return the element, or `NULL`.
 */
static struct dj_desc_elem*
d_internal_desc_elem(
    struct dj_internal_desc_compile* _c
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    struct dj_desc_elem*      grown = NULL;
    size_t                    capacity = 0u;

    // too many elements
    if (g->elem_count >= 0xFFFFu)
    {
        _c->failed = 1;

        return NULL;
    }

    // the elements full: their room doubled
    if (g->elem_count == g->elem_capacity)
    {
        capacity = (g->elem_capacity == 0u) ? 256u : g->elem_capacity * 2u;
        grown    = (struct dj_desc_elem*)realloc(g->elems,
                                                 sizeof(*grown) * capacity);

        // no memory for them
        if (grown == NULL)
        {
            _c->failed = 1;

            return NULL;
        }

        g->elems         = grown;
        g->elem_capacity = capacity;
    }

    memset(&g->elems[g->elem_count],
           0,
           sizeof(*grown));

    return &g->elems[g->elem_count++];
}

/**
 * @brief The pattern's next piece: a word, a "quoted" word, {...} or [...],
 *        braces and brackets nested.
 *
 * @param[in]  _text   the pattern.
 * @param[in]  _size   its size in bytes.
 * @param[in]  _at     where to look from.
 * @param[out] _start  where the piece starts, past white space.
 * @param[out] _end    where it ends.
 * @return where the next piece is looked for from.
 */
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

    // the spaces before the piece
    while ( (_at < _size) &&
            ((_text[_at] == ' ') ||
             (_text[_at] == '\t')) )
    {
        ++_at;
    }

    *_start = _at;

    // nothing left
    if (_at >= _size)
    {
        *_end = _at;

        return _at;
    }

    // a brace or bracket: up to the one that closes it
    if ( (_text[_at] == '{') ||
         (_text[_at] == '[') )
    {
        for (; _at < _size; ++_at)
        {
            if ( (_text[_at] == '{') ||
                 (_text[_at] == '[') )
            {
                ++depth;
            }
            else if ( (_text[_at] == '}') ||
                      (_text[_at] == ']') )
            {
                // the one that closes the first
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

    // a quote: up to the one that closes it
    if (_text[_at] == '"')
    {
        for (++_at;
             ( (_at < _size) &&
               (_text[_at] != '"') );
             ++_at)
        {
        }

        *_end = (_at < _size) ? ++_at : _at;

        return _at;
    }

    // else a word, up to a space
    while ( (_at < _size)        &&
            (_text[_at] != ' ')  &&
            (_text[_at] != '\t') )
    {
        ++_at;
    }

    *_end = _at;

    return _at;
}

/**
 * @brief A word of a pattern as an element, folded; a bare "a" is the article,
 *        in a language whose pack chooses one.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the word, perhaps "quoted".
 * @param[in]     _size  its size in bytes; 64 or more, or none, is refused.
 */
static void
d_internal_desc_lit(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    char                   lower[64] = { 0 };

    // a quoted word: its quotes left out
    if ( (_size >= 2u)      &&
         (_text[0] == '"')  &&
         (_text[_size - 1] == '"') )
    {
        ++_text;
        _size -= 2u;
    }

    // an empty word, or one too long
    if ( (_size == 0u) ||
         (_size >= sizeof(lower)) )
    {
        d_internal_desc_refuse(_c,
                               "not a word",
                               _text,
                               _size);

        return;
    }

    d_desc_internal_fold(_text,
                         _size,
                         lower);

    struct dj_desc_elem* e = d_internal_desc_elem(_c);

    // no element for it
    if (e == NULL)
    {
        return;
    }

    // a bare "a" is the article, in a language whose pack chooses one
    if ( (_size == 1u)      &&
         (lower[0] == 'a')  &&
         (_c->session->language->article != NULL) )
    {
        e->type = D_DESC_ELEM_ART;

        return;
    }

    e->type   = D_DESC_ELEM_LIT;
    e->symbol = d_desc_symbol(_c->session,
                              lower,
                              _size);

    return;
}

// dj_internal_desc_takes
//   constant: each word slot's name and what it takes, NULL after the last.
static const struct
{
    const char* name;  // the slot's name in a pattern
    uint16_t    take;  // D_DESC_TAKE_*
} dj_internal_desc_takes[] =
{
    { "noun", D_DESC_TAKE_NOUN },         { "name", D_DESC_TAKE_NAME },
    { "adj", D_DESC_TAKE_ADJ },           { "verb", D_DESC_TAKE_VERB },
    { "number", D_DESC_TAKE_NUMBER },     { "text", D_DESC_TAKE_TEXT },
    { "word", D_DESC_TAKE_WORD },         { "unit", D_DESC_TAKE_UNIT },
    { "pronoun", D_DESC_TAKE_PRONOUN },   { "adv", D_DESC_TAKE_ADV },
    { "prep", D_DESC_TAKE_PREP },         { "modal", D_DESC_TAKE_MODAL },
    { "wh", D_DESC_TAKE_WH },             { NULL, 0 }
};

/**
 * @brief A slot's head, the spec up to its first '.' or '@': {=lemma} a word
 *        by its lemma or sense, a category by its name in capitals, or what a
 *        word slot takes.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the spec.
 * @param[in]     _size  its size in bytes.
 * @param[in]     _n     the head's size in bytes.
 * @param[in,out] _e     the slot's element: its type and symbol for a lemma,
 *                       or its take.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_spec_head(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    size_t                           _n,
    struct dj_desc_elem*             _e
)
{
    size_t   k = 0u;

    // {=lemma}: a word by its lemma or sense
    if ( (_n != 0u) &&
         (_text[0] == '=') )
    {
        // no lemma
        if (_n == 1u)
        {
            d_internal_desc_refuse(_c,
                                   "a lemma slot with no lemma",
                                   _text,
                                   _size);

            return -1;
        }

        _e->type   = D_DESC_ELEM_LEMMA;
        _e->symbol = d_desc_symbol(_c->session,
                                   _text + 1,
                                   _n - 1u);

        return 0;
    }

    // a capital: a category by its name
    if ( (_n != 0u)         &&
         (_text[0] >= 'A')  &&
         (_text[0] <= 'Z') )
    {
        const int id = d_desc_internal_grammar_category(_c->session,
                                                        _text,
                                                        _n);

        // too many categories
        if (id < 0)
        {
            d_internal_desc_refuse(_c,
                                   "too many categories",
                                   _text,
                                   _size);

            return -1;
        }

        // a category the pack's scope does not let it use
        if (!d_internal_desc_scope_lets(_c,
                                        id,
                                        0,
                                        _text,
                                        _n))
        {
            return -1;
        }

        _e->take = (uint16_t)(D_DESC_TAKE_CATEGORY | (unsigned)id);

        return 0;
    }

    // else what a word slot takes, by its name
    for (k = 0;
         ( (dj_internal_desc_takes[k].name != NULL) &&
           ( (strlen(dj_internal_desc_takes[k].name) != _n) ||
             (memcmp(dj_internal_desc_takes[k].name,
                     _text,
                     _n) != 0) ) );
         ++k)
    {
    }

    _e->take = dj_internal_desc_takes[k].take;

    // a take that is no word slot's
    if (_e->take == 0u)
    {
        d_internal_desc_refuse(_c,
                               "not a slot",
                               _text,
                               _size);

        return -1;
    }

    return 0;
}

// dj_internal_desc_slot_modes
//   constant: the modes a slot's spec names, each by its word after a ".".
static const struct
{
    uint32_t    mode;  // D_DESC_MODE_*
    const char* name;  // its word: "new"
}
dj_internal_desc_slot_modes[] =
{
    { D_DESC_MODE_NEW,          "new"          },
    { D_DESC_MODE_BASE,         "base"         },
    { D_DESC_MODE_SILENT,       "silent"       },
    { D_DESC_MODE_FRAMED,       "framed"       },
    { D_DESC_MODE_STATE,        "state"        },
    { D_DESC_MODE_ORDINAL,      "ordinal"      },
    { D_DESC_MODE_UNACCUSATIVE, "unaccusative" },
    { D_DESC_MODE_PASSIVE,      "passive"      },
    { D_DESC_MODE_SELF,         "self"         },
    { D_DESC_MODE_CLITIC,       "clitic"       },
    { D_DESC_MODE_PERSON,       "person"       },
    { D_DESC_MODE_INVERTED,     "inverted"     },
    { D_DESC_MODE_TO_OF,        "to"           },
    { D_DESC_MODE_TAKES_OBJ,    "takesobj"     },
    { D_DESC_MODE_TAKES_THAT,   "takesthat"    },
    { D_DESC_MODE_TAKES_TO,     "takesto"      },
    { D_DESC_MODE_TAKES_AS,     "takesas"      },
    { D_DESC_MODE_TAKES_COMP,   "takescomp"    },
    { D_DESC_MODE_TAKES_ING,    "takesing"     },
    { 0u,                       NULL           }
};

/**
 * @brief A verb slot's .se= (DS170 A): yes, a verb said with its subject's own
 *        pronoun always; intr, one said so where it has no object; none, one
 *        said so never; .se alone, the first two.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the spec, for why.
 * @param[in]     _size  its size in bytes.
 * @param[in]     _word  the word after "se=", or NULL for .se alone.
 * @param[in]     _n     its size in bytes.
 * @param[in,out] _e     the slot's element: its modes and separator.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_spec_se(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    const char*                      _word,
    size_t                           _n,
    struct dj_desc_elem*             _e
)
{
    const uint32_t se = (_word == NULL) ? D_INTERNAL_DESC_SE_ANY
                        : (_n == 0u)    ? D_DESC_SE_NONE
                        : ( (_n == 3u) &&
                            (memcmp(_word,
                                    "yes",
                                    3) == 0) ) ? D_DESC_SE_YES
                        : ( (_n == 4u) &&
                            (memcmp(_word,
                                    "intr",
                                    4) == 0) ) ? D_DESC_SE_INTR
                                               : 0xFFu;

    // a word slot's of a verb only, once, and yes, intr or none
    if ( (_e->type != D_DESC_ELEM_SLOT)       ||
         (_e->take != D_DESC_TAKE_VERB)       ||
         ((_e->mode & D_DESC_MODE_SE) != 0u)  ||
         (se == 0xFFu) )
    {
        d_internal_desc_refuse(_c,
                               (se == 0xFFu)
                                   ? "se= is yes, intr or none"
                                   : "se= is a verb slot's, given once",
                               _text,
                               _size);

        return -1;
    }

    _e->separator = (_e->separator & ~(uint32_t)0xFFu) | se;
    _e->mode     |= D_DESC_MODE_SE;

    return 0;
}

/**
 * @brief A verb slot's .obj= (DS168 A): to, a verb whose object, with an
 *        infinitive, is one given to; none, one whose object is its object.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the spec, for why.
 * @param[in]     _size  its size in bytes.
 * @param[in]     _word  the word after "obj=".
 * @param[in]     _n     its size in bytes.
 * @param[in,out] _e     the slot's element: its modes and separator.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_spec_obj(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    const char*                      _word,
    size_t                           _n,
    struct dj_desc_elem*             _e
)
{
    const uint32_t obj = (_n == 0u) ? D_DESC_OBJ_DIRECT
                         : ( (_n == 2u) &&
                             (memcmp(_word,
                                     "to",
                                     2) == 0) ) ? D_DESC_OBJ_TO
                                                : 0xFFu;

    // a word slot's of a verb only, once, and to or none
    if ( (_e->type != D_DESC_ELEM_SLOT)        ||
         (_e->take != D_DESC_TAKE_VERB)        ||
         ((_e->mode & D_DESC_MODE_OBJ) != 0u)  ||
         (obj == 0xFFu) )
    {
        d_internal_desc_refuse(_c,
                               (obj == 0xFFu)
                                   ? "obj= is to or none"
                                   : "obj= is a verb slot's, given once",
                               _text,
                               _size);

        return -1;
    }

    _e->separator = (_e->separator & ~(uint32_t)0xFF00u) | (obj << 8);
    _e->mode     |= D_DESC_MODE_OBJ;

    return 0;
}

/**
 * @brief Whether a word is written as a preposition is, as to= names one:
 *        lower-case letters, '-' and UTF-8's other characters; none is.
 *
 * @param[in] _word  the word.
 * @param[in] _n     its size in bytes.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_to_word(
    const char* _word,
    size_t      _n
)
{
    // each byte of the word: a lower-case letter, a hyphen or UTF-8's
    for (size_t i = 0; i < _n; ++i)
    {
        const unsigned char b = (unsigned char)_word[i];

        // another
        if (!( ( (b >= (unsigned char)'a') &&
                 (b <= (unsigned char)'z') )  ||
               (b == (unsigned char)'-')      ||
               (b >= 0x80u) ))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief A verb slot's .to= (DS164 A): the word its verb's to= is, after "to=",
 *        or none where it names none; a word written as a preposition is,
 *        lower-case letters, '-' and UTF-8's other characters.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the spec, for why.
 * @param[in]     _size  its size in bytes.
 * @param[in]     _word  the word, after "to=".
 * @param[in]     _n     its size in bytes; 0 for none.
 * @param[in,out] _e     the slot's element: its modes and symbol.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_spec_to(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    const char*                      _word,
    size_t                           _n,
    struct dj_desc_elem*             _e
)
{
    const int word = d_internal_desc_to_word(_word,
                                             _n);

    // a word slot's of a verb only, once, and a word or none
    if ( (_e->type != D_DESC_ELEM_SLOT)       ||
         (_e->take != D_DESC_TAKE_VERB)       ||
         ((_e->mode & D_DESC_MODE_TO) != 0u)  ||
         (!word) )
    {
        d_internal_desc_refuse(_c,
                               (!word) ? "not a word"
                                       : "to= is a verb slot's, given once",
                               _text,
                               _size);

        return -1;
    }

    _e->symbol = (_n != 0u) ? d_desc_symbol(_c->session,
                                            _word,
                                            _n)
                            : 0u;
    _e->mode  |= D_DESC_MODE_TO;

    // no room for the word
    if ( (_n != 0u) &&
         (_e->symbol == 0u) )
    {
        d_internal_desc_refuse(_c,
                               "no memory",
                               _text,
                               _size);

        return -1;
    }

    return 0;
}

/**
 * @brief One of a slot's modes (dj_internal_desc_slot_modes): .new, .base,
 *        .silent, .framed, .state, .ordinal, .unaccusative, .passive, or a
 *        pronoun's .self (DS170 A) or .clitic (DS189 A), a clause's
 *        .inverted (DS193 A), a category's .to (DS196 A), or a verb's
 *        .takesobj and its like (DS211 A); a verb's .to=
 *        (d_internal_desc_spec_to; DS164 A), .se= (d_internal_desc_spec_se;
 *        DS170 A) or .obj= (d_internal_desc_spec_obj; DS168 A); or a feature
 *        it wants by the language's names (pl, acc, imp, 3.sg); English's
 *        three features are the modes they were as well.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the spec, for why.
 * @param[in]     _size  its size in bytes.
 * @param[in]     _mode  the mode, after its '.'.
 * @param[in]     _n     its size in bytes.
 * @param[in,out] _e     the slot's element: its modes and wants.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_spec_mode(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    const char*                      _mode,
    size_t                           _n,
    struct dj_desc_elem*             _e
)
{
    dj_desc_features features = 0u;

    // .to=: the word a verb's to= is, or none (DS164 A)
    if ( (_n >= 3u) &&
         (memcmp(_mode,
                 "to=",
                 3) == 0) )
    {
        return d_internal_desc_spec_to(_c,
                                       _text,
                                       _size,
                                       _mode + 3,
                                       _n - 3u,
                                       _e);
    }

    // .obj=: what a verb's obj= is (DS168 A)
    if ( (_n >= 4u) &&
         (memcmp(_mode,
                 "obj=",
                 4) == 0) )
    {
        return d_internal_desc_spec_obj(_c,
                                        _text,
                                        _size,
                                        _mode + 4,
                                        _n - 4u,
                                        _e);
    }

    // .se= and .se: what a verb's se= is (DS170 A)
    if ( (_n >= 2u)        &&
         (memcmp(_mode,
                 "se",
                 2) == 0)  &&
         ( (_n == 2u) ||
           (_mode[2] == '=') ) )
    {
        return d_internal_desc_spec_se(_c,
                                       _text,
                                       _size,
                                       (_n == 2u) ? NULL : _mode + 3,
                                       (_n == 2u) ? 0u : _n - 3u,
                                       _e);
    }

    // a mode by its name: new, base, silent, framed, state, ordinal,
    // unaccusative, passive, self, clitic, inverted, to, takesobj or one of
    // the other complements
    for (size_t i = 0; dj_internal_desc_slot_modes[i].name != NULL; ++i)
    {
        // this mode's word
        if ( (strlen(dj_internal_desc_slot_modes[i].name) == _n) &&
             (memcmp(_mode,
                     dj_internal_desc_slot_modes[i].name,
                     _n) == 0) )
        {
            _e->mode |= dj_internal_desc_slot_modes[i].mode;

            return 0;
        }
    }

    // else features
    if (d_desc_features_read(_c->session->language,
                             _mode,
                             _n,
                             &features) == 0)
    {
        _e->want  = d_desc_features_merge(_c->session->language,
                                          features,
                                          _e->want);
        _e->mode |= (features == D_DESC_FEATURE_PL) ? D_DESC_MODE_PLURAL
                    : (features == D_DESC_FEATURE_SG) ? D_DESC_MODE_SINGULAR
                    : (features == D_DESC_FEATURE_PAST) ? D_DESC_MODE_PAST
                                                        : 0u;
    }
    else
    {
        d_internal_desc_refuse(_c,
                               "not a mode",
                               _text,
                               _size);

        return -1;
    }

    return 0;
}

/**
 * @brief A slot's spec: what it takes and its modes - noun.new.pl, verb@1, NP;
 *        {=lemma} a word by its lemma or sense (d_internal_desc_spec_head,
 *        d_internal_desc_spec_mode).
 *
 * @note A category named must be one the scope lets a slot take.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the spec.
 * @param[in]     _size  its size in bytes.
 * @param[in,out] _e     the slot's element: its take, symbol, modes, wants and
 *                       agreement are set.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_spec(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    struct dj_desc_elem*             _e
)
{
    size_t   n = 0u;

    // the head, up to a dot or @
    for (n = 0;
         ( (n < _size)        &&
           (_text[n] != '.')  &&
           (_text[n] != '@') );
         ++n)
    {
    }

    // a head that is no slot's
    if (d_internal_desc_spec_head(_c,
                                  _text,
                                  _size,
                                  n,
                                  _e) != 0)
    {
        return -1;
    }

    // each mode or agreement after it
    for (size_t i = n; i < _size; i = n)
    {
        // @N: agrees with slot N
        if (_text[i] == '@')
        {
            _e->agree = (uint8_t)strtol(_text + i + 1,
                                        NULL,
                                        10);

            break;
        }

        // a mode, up to the next dot or @
        for (n = i + 1u;
             ( (n < _size)        &&
               (_text[n] != '.')  &&
               (_text[n] != '@') );
             ++n)
        {
        }

        // a mode that is none
        if (d_internal_desc_spec_mode(_c,
                                      _text,
                                      _size,
                                      _text + i + 1,
                                      n - i - 1u,
                                      _e) != 0)
        {
            return -1;
        }
    }

    // .self: a pronoun slot's that agrees (DS170 A)
    if ( ((_e->mode & D_DESC_MODE_SELF) != 0u) &&
         ( (_e->type != D_DESC_ELEM_SLOT)     ||
           (_e->take != D_DESC_TAKE_PRONOUN)  ||
           (_e->agree == 0u) ) )
    {
        d_internal_desc_refuse(_c,
                               "self is a pronoun slot's that agrees",
                               _text,
                               _size);

        return -1;
    }

    // .to: a category's slot that agrees, with its verb's (DS196 A)
    if ( ((_e->mode & D_DESC_MODE_TO_OF) != 0u) &&
         ( (_e->type != D_DESC_ELEM_SLOT)             ||
           ((_e->take & D_DESC_TAKE_CATEGORY) == 0u)  ||
           (_e->agree == 0u) ) )
    {
        d_internal_desc_refuse(_c,
                               "to is a category slot's that agrees",
                               _text,
                               _size);

        return -1;
    }

    return 0;
}

/**
 * @brief A pattern's pieces compiled in turn: words, {...} by
 *        d_internal_desc_braces, and [...] an option of its own pattern, which
 *        may hold no slot.
 *
 * @param[in,out] _c      the compiling.
 * @param[in]     _text   the pattern.
 * @param[in]     _size   its size in bytes.
 * @param[in]     _inner  1 inside [ ], else 0; not read.
 * @return 0, or -1 once refused.
 */
static int
d_internal_desc_pattern(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    int                              _inner
);

/**
 * @brief An agreement, {is|are@1}: its two forms and the slot it agrees with.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  what is between the braces.
 * @param[in]     _size  its size in bytes.
 * @param[in]     _bar   its '|'.
 * @param[in]     _at    its '@'; one before the '|' is refused.
 */
static void
d_internal_desc_agree_braces(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    const char*                      _bar,
    const char*                      _at
)
{
    struct dj_desc_elem* e = d_internal_desc_elem(_c);

    // an '@' before the '|' leaves no second form
    if ( (e == NULL)   ||
         (_at < _bar)  ||
         (memchr(_bar + 1,
                 '|',
                 (size_t)(_at - _bar - 1)) != NULL) )
    {
        d_internal_desc_refuse(_c,
                               "agreement takes two forms",
                               _text,
                               _size);

        return;
    }

    e->type      = D_DESC_ELEM_AGREE;
    e->symbol    = d_desc_symbol(_c->session,
                                 _text,
                                 (size_t)(_bar - _text));
    e->separator = d_desc_symbol(_c->session,
                                 _bar + 1,
                                 (size_t)(_at - _bar - 1));
    e->agree     = (uint8_t)strtol(_at + 1,
                                   NULL,
                                   10);

    // an agreement with no slot
    if (e->agree == 0u)
    {
        d_internal_desc_refuse(_c,
                               "agreement with no slot",
                               _text,
                               _size);
    }

    return;
}

/**
 * @brief The words of a run, each a word element, spaces between them.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the run's first byte.
 * @param[in]     _size  its size in bytes.
 */
static void
d_internal_desc_words_lit(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    size_t   i = 0;
    size_t   w = 0u;

    // each word of the alternative
    while (i < _size)
    {
        // the spaces before it
        while ( (i < _size) &&
                (_text[i] == ' ') )
        {
            ++i;
        }

        // up to a space
        for (w = i;
             ( (w < _size) &&
               (_text[w] != ' ') );
             ++w)
        {
        }

        // a word: its element
        if (w > i)
        {
            d_internal_desc_lit(_c,
                                _text + i,
                                w - i);
        }

        i = w;
    }

    return;
}

/**
 * @brief A choice, {a|b}: each alternative's words, then a marker, a word
 *        element of symbol 0, between each two; two option bits, 32 at most.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  what is between the braces.
 * @param[in]     _size  its size in bytes.
 */
static void
d_internal_desc_choice_braces(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    struct dj_desc_elem*   e = d_internal_desc_elem(_c);
    struct dj_desc_elem*   mark = NULL;
    size_t                 t = 0u;

    // no element for the choice
    if (e == NULL)
    {
        return;
    }

    e->type   = D_DESC_ELEM_ALT;
    e->bit    = (uint8_t)_c->bits;
    _c->bits += 2u;
    const size_t lo = _c->session->grammar.elem_count;
    e->lo     = (uint16_t)lo;

    // each alternative, between the bars
    for (size_t s = 0; s <= _size; s = t + 1u)
    {
        // up to the next bar
        for (t = s;
             ( (t < _size) &&
               (_text[t] != '|') );
             ++t)
        {
        }

        d_internal_desc_words_lit(_c,
                                  _text + s,
                                  t - s);
        mark = (t < _size) ? d_internal_desc_elem(_c) : NULL;

        // a marker between two alternatives
        if (mark != NULL)
        {
            mark->type = D_DESC_ELEM_LIT;
        }
    }

    e     = &_c->session->grammar.elems[lo - 1u];
    e->hi = (uint16_t)_c->session->grammar.elem_count;

    // more option bits than a construction has
    if (_c->bits > 32u)
    {
        d_internal_desc_refuse(_c,
                               "too many choices",
                               _text,
                               _size);
    }

    return;
}

/**
 * @brief A list, {list SPEC CONJ}, {list1 SPEC CONJ} or {join SPEC SEP}: its
 *        item's spec, its conjunction (folded), and its separator, a comma
 *        but for a join's.
 *
 * @param[in,out] _c      the compiling.
 * @param[in]     _text   what is between the braces.
 * @param[in]     _size   its size in bytes.
 * @param[in]     _words  its three words' first bytes and ends.
 * @param[in,out] _e      the list's element.
 */
static void
d_internal_desc_list_braces(
    struct dj_internal_desc_compile*   _c,
    const char*                        _text,
    size_t                             _size,
    size_t                             _words[3][2],
    struct dj_desc_elem*               _e
)
{
    const size_t   s = _words[0][1] - _words[0][0];
    const size_t   t = _words[2][1] - _words[2][0];
    char           lower[64] = { 0 };

    _e->type = D_DESC_ELEM_LIST;
    d_internal_desc_spec(_c,
                         _text + _words[1][0],
                         _words[1][1] - _words[1][0],
                         _e);

    // a conjunction too long
    if (t >= sizeof(lower))
    {
        d_internal_desc_refuse(_c,
                               "not a word",
                               _text,
                               _size);

        return;
    }

    d_desc_internal_fold(_text + _words[2][0],
                         t,
                         lower);
    _e->symbol    = d_desc_symbol(_c->session,
                                  lower,
                                  t);
    _e->separator = (memcmp(_text + _words[0][0],
                            "join",
                            4) == 0)
                        ? _e->symbol
                        : d_desc_symbol(_c->session,
                                        ",",
                                        1);

    // list1: a list of one item is a list
    if (s == 5u)
    {
        _e->mode |= D_DESC_MODE_ONE;
    }

    return;
}

/**
 * @brief The words between a slot's braces, three at most.
 *
 * @param[in]  _text   what is between the braces.
 * @param[in]  _size   its size in bytes.
 * @param[out] _words  each word's first byte and end.
 * @return how many.
 */
static size_t
d_internal_desc_braced_words(
    const char*   _text,
    size_t        _size,
    size_t        _words[3][2]
)
{
    size_t   n = 0;

    // up to three words
    for (size_t i = 0;
         ( (i < _size) &&
           (n < 3u) );
         n += (_words[n][1] > _words[n][0]) ? 1u : 0u)
    {
        // the spaces before a word
        while ( (i < _size) &&
                (_text[i] == ' ') )
        {
            ++i;
        }

        _words[n][0] = i;

        // the word, up to a space
        while ( (i < _size) &&
                (_text[i] != ' ') )
        {
            ++i;
        }

        _words[n][1] = i;
    }

    return n;
}

/**
 * @brief A slot's braces: {spec}, {many SPEC}, {list SPEC CONJ}, {list1 ...},
 *        {join SPEC SEP} (d_internal_desc_list_braces).
 *
 * @note A slot past D_CFG_DESC_SLOTS is refused; a lemma binds none.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  what is between the braces.
 * @param[in]     _size  its size in bytes.
 */
static void
d_internal_desc_slot_braces(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    size_t words[3][2];  // filled before it is read

    size_t n = d_internal_desc_braced_words(_text,
                                            _size,
                                            words);
    struct dj_desc_elem* e = d_internal_desc_elem(_c);

    // no element for the slot
    if (e == NULL)
    {
        return;
    }

    e->slot = (uint8_t)_c->slots++;
    size_t s = (n != 0u) ? words[0][1] - words[0][0] : 0u;

    // more slots than a construction holds
    if (_c->slots > D_CFG_DESC_SLOTS)
    {
        d_internal_desc_refuse(_c,
                               "too many slots",
                               _text,
                               _size);
    }
    else if (n == 1u)
    {
        e->type = D_DESC_ELEM_SLOT;
        d_internal_desc_spec(_c,
                             _text,
                             _size,
                             e);

        // a lemma binds no slot
        if (e->type == D_DESC_ELEM_LEMMA)
        {
            --_c->slots;
            e->slot = 0;
        }
    }
    else if ( (n == 2u)  &&
              (s == 4u)  &&
              (memcmp(_text + words[0][0],
                      "many",
                      4) == 0) )
    {
        e->type = D_DESC_ELEM_MANY;
        d_internal_desc_spec(_c,
                             _text + words[1][0],
                             words[1][1] - words[1][0],
                             e);
    }
    else if ( (n == 3u) &&
              ( ( (s == 4u) &&
                  (memcmp(_text + words[0][0],
                          "list",
                          4) == 0) )  ||
                ( (s == 5u) &&
                  (memcmp(_text + words[0][0],
                          "list1",
                          5) == 0) )  ||
                ( (s == 4u) &&
                  (memcmp(_text + words[0][0],
                          "join",
                          4) == 0) ) ) )
    {
        d_internal_desc_list_braces(_c,
                                    _text,
                                    _size,
                                    words,
                                    e);
    }
    else
    {
        d_internal_desc_refuse(_c,
                               "not a slot",
                               _text,
                               _size);
    }

    return;
}

/**
 * @brief {spec}, {list SPEC CONJ}, {list1 ...}, {join SPEC SEP}, {many SPEC}
 *        (d_internal_desc_slot_braces), {a|b} (d_internal_desc_choice_braces),
 *        {is|are@1} (d_internal_desc_agree_braces).
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  what is between the braces.
 * @param[in]     _size  its size in bytes.
 */
static void
d_internal_desc_braces(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    const char*   bar = (const char*)memchr(_text,
                                            '|',
                                            _size);
    const char*   at  = (const char*)memchr(_text,
                                            '@',
                                            _size);

    // no bar: a slot, a list, a join or a run
    if (bar == NULL)
    {
        d_internal_desc_slot_braces(_c,
                                    _text,
                                    _size);
    }
    else if (at != NULL)
    {
        d_internal_desc_agree_braces(_c,
                                     _text,
                                     _size,
                                     bar,
                                     at);
    }
    else
    {
        d_internal_desc_choice_braces(_c,
                                      _text,
                                      _size);
    }

    return;
}

/*
d_internal_desc_pattern
  Each piece is checked closed - a quote, a brace, a bracket - before it is
compiled.
*/
static int
d_internal_desc_pattern(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    int                              _inner
)
{
    size_t                 at = 0;
    size_t                 start = 0u;
    size_t                 end = 0u;

    // each piece of the pattern
    while (!_c->failed)
    {
        at = d_internal_desc_piece(_text,
                                   _size,
                                   at,
                                   &start,
                                   &end);

        if (start >= end)
        {
            break;
        }

        // a quote not closed
        if ( (_text[start] == '"') &&
             ((end - start < 2u) ||
              (_text[end - 1] != '"')) )
        {
            d_internal_desc_refuse(_c,
                                   "an unended quote",
                                   _text + start,
                                   end - start);

            break;
        }

        // a brace or bracket not closed
        if ( ((_text[start] == '{') ||
              (_text[start] == '[')) &&
             ( (end - start < 2u) ||
               (_text[end - 1] != ((_text[start] == '{') ? '}' : ']')) ) )
        {
            d_internal_desc_refuse(_c,
                                   "an unclosed { or [",
                                   _text + start,
                                   end - start);

            break;
        }

        // [x]: an optional, its words inside
        if (_text[start] == '[')
        {
            struct dj_desc_elem* e = d_internal_desc_elem(_c);

            // no element for it
            if (e == NULL)
            {
                break;
            }

            const size_t index = _c->session->grammar.elem_count - 1u;
            e->type = D_DESC_ELEM_OPT;
            e->bit  = (uint8_t)_c->bits++;
            e->lo   = (uint16_t)_c->session->grammar.elem_count;
            const size_t slots = _c->slots;
            d_internal_desc_pattern(_c,
                                    _text + start + 1,
                                    end - start - 2u,
                                    1);
            e = &_c->session->grammar.elems[index];
            e->hi = (uint16_t)_c->session->grammar.elem_count;

            // an optional holds no slot
            if (_c->slots != slots)
            {
                d_internal_desc_refuse(_c,
                                       "a slot left out by [ ]",
                                       _text + start,
                                       end - start);
            }

            continue;
        }

        // {...}: a slot, list, run, choice or agreement
        if (_text[start] == '{')
        {
            d_internal_desc_braces(_c,
                                   _text + start + 1,
                                   end - start - 2u);

            continue;
        }

        d_internal_desc_lit(_c,
                            _text + start,
                            end - start);
    }

    (void)_inner;

    return _c->failed ? -1 : 0;
}


//==============================================================================
// 3.  A CONSTRUCTION'S LINE
//==============================================================================

/**
 * @brief The highest slot a meaning names.
 *
 * @param[in] _term  the meaning, or a part of it.
 * @return the slot's number, or -1 for none.
 */
static int
d_internal_desc_highest_slot(
    const struct dj_desc_term* _term
)
{
    int    most = -1;

    // no term holds no slot
    if (_term == NULL)
    {
        return -1;
    }

    // a slot: its number
    if (_term->kind == D_DESC_TERM_SLOT)
    {
        return (int)_term->symbol;
    }

    // a list: the highest of its items'
    if (_term->kind == D_DESC_TERM_LIST)
    {
        for (size_t i = 0; i < _term->count; ++i)
        {
            const int k = d_internal_desc_highest_slot(_term->items[i]);

            // the highest so far
            if (k > most)
            {
                most = k;
            }
        }
    }

    return most;
}

/**
 * @brief How many of a meaning's atoms are not slots: an idiom's whole term is.
 *
 * @param[in] _term  the meaning, or a part of it.
 * @return the count.
 */
static unsigned
d_internal_desc_fixed(
    const struct dj_desc_term* _term
)
{
    unsigned fixed = 0;

    // no term, or a slot: nothing fixed
    if ( (_term == NULL) ||
         (_term->kind == D_DESC_TERM_SLOT) )
    {
        return 0u;
    }

    // anything else but a list: fixed
    if (_term->kind != D_DESC_TERM_LIST)
    {
        return 1u;
    }

    // a list: its items' fixed parts
    for (size_t i = 0; i < _term->count; ++i)
    {
        fixed += d_internal_desc_fixed(_term->items[i]);
    }

    return fixed;
}

/**
 * @brief Where the header's ':' is (the first with a space before it and white
 *        space after it) and where the meaning's "=>" is (the first after
 *        that).
 *
 * @param[in]  _line   the line.
 * @param[in]  _size   its size in bytes.
 * @param[out] _colon  where the ':' is.
 * @param[out] _arrow  where the "=>" is.
 * @return 0, or -1 when either is not there.
 */
static int
d_internal_desc_split(
    const char* _line,
    size_t      _size,
    size_t*     _colon,
    size_t*     _arrow
)
{
    size_t colon = 0u;
    size_t arrow = 0u;

    // the line's ":", with a space after it
    for (colon = 0; colon + 1u < _size; ++colon)
    {
        if ( (_line[colon] == ':')        &&
             ((colon == 0u) ||
              (_line[colon - 1] == ' '))  &&
             ((_line[colon + 1] == ' ') ||
              (_line[colon + 1] == '\t')) )
        {
            break;
        }
    }

    // then its "=>"
    for (arrow = colon; arrow + 1u < _size; ++arrow)
    {
        if ( (_line[arrow] == '=') &&
             (_line[arrow + 1] == '>') )
        {
            break;
        }
    }

    *_colon = colon;
    *_arrow = arrow;

    return ( (colon + 1u >= _size) ||
             (arrow + 1u >= _size) ) ? -1 : 0;
}

/**
 * @brief Whether a word is spelled with _first first and _rest after: "ABC",
 *        "a.b-c".
 *
 * @param[in] _text   the word.
 * @param[in] _size   its size in bytes.
 * @param[in] _first  the bytes its first may be.
 * @param[in] _rest   the bytes the rest may be.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_spelled(
    const char* _text,
    size_t      _size,
    const char* _first,
    const char* _rest
)
{
    // an empty name, or one whose first letter is not one of _first
    if ( (_size == 0u)               ||
         (strchr(_first,
                 _text[0]) == NULL)  ||
         (_text[0] == '\0') )
    {
        return 0;
    }

    // each letter after it, one of _rest
    for (size_t i = 1; i < _size; ++i)
    {
        if ( (_text[i] == '\0') ||
             (strchr(_rest,
                     _text[i]) == NULL) )
        {
            return 0;
        }
    }

    return 1;
}

// D_INTERNAL_DESC_CAPITALS
//   constant: the letters a category's name begins with.
#define D_INTERNAL_DESC_CAPITALS   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"

// D_INTERNAL_DESC_SMALL
//   constant: the letters a construction's name begins with.
#define D_INTERNAL_DESC_SMALL      "abcdefghijklmnopqrstuvwxyz"

// dj_internal_desc_ways
//   constant: the ways of saying a line may be (DS123 B, DS128 A), each by
// its attribute: which field it sets, to what (a D_DESC_ADDRESS_* or
// D_DESC_ASKING_* + 1, or 1).
static const struct
{
    const char* text;   // the attribute: "address=familiar"
    uint8_t     field;  // 0 address, 1 asking, 2 unbound, 3 number, 4 loose
    uint8_t     value;  // what the field is set to
}
dj_internal_desc_ways[] =
{
    { "address=formal",     0u, D_DESC_ADDRESS_FORMAL + 1u     },
    { "address=familiar",   0u, D_DESC_ADDRESS_FAMILIAR + 1u   },
    { "address=infinitive", 0u, D_DESC_ADDRESS_INFINITIVE + 1u },
    { "asking=marked",      1u, D_DESC_ASKING_MARKED + 1u      },
    { "asking=inverted",    1u, D_DESC_ASKING_INVERTED + 1u    },
    { "unbound",            2u, 1u                             },
    { "number=sg",          3u, 1u                             },
    { "number=pl",          3u, 2u                             },
    { "loose",              4u, 1u                             },
    { NULL,                 0u, 0u                             }
};

/**
 * @brief An attribute of a way of saying: address=formal, familiar or
 *        infinitive, and asking=marked or inverted (DS123 B), a line written
 *        only where the style asks for that way; unbound (DS128 A), a line
 *        written only where no noun was written before it in the sentence;
 *        number=sg or pl (DS151 A), the number of what it makes; and loose
 *        (DS222 A), a line whose clause's parts are in an order of its own.
 *
 * @param[in,out] _c     the compiling.
 * @param[in,out] _x     the construction.
 * @param[in]     _text  the attribute.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why for one not known.
 */
static int
d_internal_desc_attribute_way(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_construction*     _x,
    const char*                      _text,
    size_t                           _size
)
{
    // each way, by its attribute
    for (size_t i = 0; dj_internal_desc_ways[i].text != NULL; ++i)
    {
        // this one: its field set
        if ( (strlen(dj_internal_desc_ways[i].text) == _size) &&
             (memcmp(_text,
                     dj_internal_desc_ways[i].text,
                     _size) == 0) )
        {
            uint8_t* const fields[5] = { &_x->address, &_x->asking,
                                         &_x->unbound, &_x->number,
                                         &_x->loose };
            uint8_t* const field     = fields[dj_internal_desc_ways[i].field];

            *field = dj_internal_desc_ways[i].value;

            return 0;
        }
    }

    d_internal_desc_refuse(_c,
                           "not an attribute",
                           _text,
                           _size);

    return -1;
}

/**
 * @brief A line's to= (DS196 A): the word it says before its infinitive, which
 *        a slot's .to holds to its verb's; none for a bare infinitive.
 *
 * @param[in,out] _c     the compiling.
 * @param[in,out] _x     the construction.
 * @param[in]     _word  the word, after "to=".
 * @param[in]     _n     its size in bytes; 0 for none.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_attribute_to(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_construction*     _x,
    const char*                      _word,
    size_t                           _n
)
{
    const int word = d_internal_desc_to_word(_word,
                                             _n);

    _x->led = 1u;
    _x->to  = ( (word) &&
                (_n != 0u) ) ? d_desc_symbol(_c->session,
                                             _word,
                                             _n)
                             : 0u;

    // not a word, or no room for it
    if ( (!word) ||
         ( (_n != 0u) &&
           (_x->to == 0u) ) )
    {
        d_internal_desc_refuse(_c,
                               (!word) ? "not a word" : "no memory",
                               _word,
                               _n);

        return -1;
    }

    return 0;
}

/**
 * @brief An attribute after the name: a tone (terse, plain, elegant), read or
 *        say, rank=N, cost=N, to=WORD (d_internal_desc_attribute_to); else a
 *        way of saying (d_internal_desc_attribute_way).
 *
 * @param[in,out] _c     the compiling.
 * @param[in,out] _x     the construction.
 * @param[in]     _text  the attribute.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why for one not known.
 */
static int
d_internal_desc_attribute(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_construction*     _x,
    const char*                      _text,
    size_t                           _size
)
{
    // an attribute: terse, plain, elegant, read or say
    if ( (_size == 5u) &&
         (memcmp(_text,
                 "terse",
                 5) == 0) )
    {
        _x->tone = D_DESC_TONE_TERSE;
    }
    else if ( (_size == 5u) &&
              (memcmp(_text,
                      "plain",
                      5) == 0) )
    {
        _x->tone = D_DESC_TONE_PLAIN;
    }
    else if ( (_size == 7u) &&
              (memcmp(_text,
                      "elegant",
                      7) == 0) )
    {
        _x->tone = D_DESC_TONE_ELEGANT;
    }
    else if ( (_size == 4u) &&
              (memcmp(_text,
                      "read",
                      4) == 0) )
    {
        _x->use = D_DESC_USE_READ;
    }
    else if ( (_size == 3u) &&
              (memcmp(_text,
                      "say",
                      3) == 0) )
    {
        _x->use = D_DESC_USE_SAY;
    }
    else if ( (_size > 5u) &&
              (memcmp(_text,
                      "rank=",
                      5) == 0) )
    {
        _x->rank = (int16_t)strtol(_text + 5,
                                   NULL,
                                   10);
    }
    else if ( (_size > 5u) &&
              (memcmp(_text,
                      "cost=",
                      5) == 0) )
    {
        _x->cost = (uint8_t)strtol(_text + 5,
                                   NULL,
                                   10);
    }
    else if ( (_size >= 3u) &&
              (memcmp(_text,
                      "to=",
                      3) == 0) )
    {
        return d_internal_desc_attribute_to(_c,
                                            _x,
                                            _text + 3,
                                            _size - 3u);
    }
    else
    {
        return d_internal_desc_attribute_way(_c,
                                             _x,
                                             _text,
                                             _size);
    }

    return 0;
}

/**
 * @brief A header's category: capitals first, one the scope lets the
 *        construction belong to.
 *
 * @param[in,out] _c     the compiling; a category may be added to the
 *                       grammar.
 * @param[in,out] _x     the construction: its category.
 * @param[in]     _text  the category's name.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_header_category(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_construction*     _x,
    const char*                      _text,
    size_t                           _size
)
{
    // a category's name in capitals and digits
    if (!d_internal_desc_spelled(_text,
                                 _size,
                                 D_INTERNAL_DESC_CAPITALS,
                                 D_INTERNAL_DESC_CAPITALS "0123456789"))
    {
        d_internal_desc_refuse(_c,
                               "not a category, capitals first",
                               _text,
                               _size);

        return -1;
    }

    const int category = d_desc_internal_grammar_category(_c->session,
                                                          _text,
                                                          _size);

    // too many categories
    if (category < 0)
    {
        d_internal_desc_refuse(_c,
                               "too many categories",
                               _text,
                               _size);

        return -1;
    }

    // one the pack's scope does not let it add to
    if (!d_internal_desc_scope_lets(_c,
                                    category,
                                    1,
                                    _text,
                                    _size))
    {
        return -1;
    }

    _x->category = (uint16_t)category;

    return 0;
}

/**
 * @brief A header's name: small letters first, named by the pack in a
 *        pack's scope.
 *
 * @param[in,out] _c     the compiling.
 * @param[in,out] _x     the construction: its name.
 * @param[in]     _text  the name.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_header_name(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_construction*     _x,
    const char*                      _text,
    size_t                           _size
)
{
    // a construction's name in small letters, digits, dots and hyphens
    if (!d_internal_desc_spelled(_text,
                                 _size,
                                 D_INTERNAL_DESC_SMALL,
                                 D_INTERNAL_DESC_SMALL "0123456789.-"))
    {
        d_internal_desc_refuse(_c,
                               "not a name, small letters first",
                               _text,
                               _size);

        return -1;
    }

    _x->name = d_internal_desc_scoped_name(_c,
                                           _text,
                                           _size);

    // a name too long with its pack's
    if (_x->name == 0u)
    {
        d_internal_desc_refuse(_c,
                               "a name too long with its pack's",
                               _text,
                               _size);

        return -1;
    }

    return 0;
}

/**
 * @brief Whether a grammar holds a category's most constructions that write
 *        (D_INTERNAL_DESC_ORDERED), so that one more would never be tried.
 *
 * @param[in] _g         the grammar.
 * @param[in] _category  the category.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_category_full(
    const struct dj_desc_grammar* _g,
    unsigned                      _category
)
{
    size_t count = 0u;

    // each construction, where there are as many in all
    for (size_t i = 0u;
         ( (_g->count >= D_INTERNAL_DESC_ORDERED) &&
           (i < _g->count) );
         ++i)
    {
        count += ( (_g->constructions[i].category == _category) &&
                   (_g->constructions[i].use != D_DESC_USE_READ) ) ? 1u : 0u;
    }

    return (count >= D_INTERNAL_DESC_ORDERED);
}

/**
 * @brief The header, up to the ':': its category
 *        (d_internal_desc_header_category), its name
 *        (d_internal_desc_header_name) and its attributes; refused for one more
 *        that writes than its category may have
 *        (d_internal_desc_category_full).
 *
 * @param[in,out] _c      the compiling; a category may be added to the
 *                        grammar.
 * @param[in,out] _x      the construction.
 * @param[in]     _line   the line.
 * @param[in]     _colon  where its ':' is.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_header(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_construction*     _x,
    const char*                      _line,
    size_t                           _colon
)
{
    size_t   at = 0;
    size_t   start = 0u;
    size_t   end = 0u;
    int      field = 0;
    int      bad = 0;

    // each field before the colon: category, name, attributes
    for (field = 0;
         ( (at < _colon) &&
           (!bad) );
         ++field)
    {
        at = d_internal_desc_piece(_line,
                                   _colon,
                                   at,
                                   &start,
                                   &end);

        // nothing left
        if (start >= end)
        {
            break;
        }

        bad = (field == 0) ? d_internal_desc_header_category(_c,
                                                             _x,
                                                             _line + start,
                                                             end - start)
              : (field == 1) ? d_internal_desc_header_name(_c,
                                                           _x,
                                                           _line + start,
                                                           end - start)
                             : d_internal_desc_attribute(_c,
                                                         _x,
                                                         _line + start,
                                                         end - start);
    }

    // a field refused
    if (bad != 0)
    {
        return -1;
    }

    // no category, or no name
    if (field < 2)
    {
        d_internal_desc_refuse(_c,
                               "a construction needs a category and a "
                               "name",
                               _line,
                               _colon);

        return -1;
    }

    // one more that writes than the writer puts in order
    if ( (_x->use != D_DESC_USE_READ) &&
         (d_internal_desc_category_full(&_c->session->grammar,
                                        _x->category)) )
    {
        d_internal_desc_refuse(_c,
                               "too many constructions of a category",
                               _line,
                               _colon);

        return -1;
    }

    return 0;
}

/**
 * @brief The meaning after "=>", read into the session's keep, and what the
 *        reader wants of it: the slot whose features the reading has (the one
 *        the meaning is, or the first it names after its head: (np $3 ...)'s
 *        noun), its head and its fixed atoms.
 *
 * @param[in,out] _c     the compiling.
 * @param[in,out] _x     the construction, its slots counted.
 * @param[in]     _text  the meaning.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why: not a meaning, or one that names a slot the
 *         pattern has not.
 */
static int
d_internal_desc_meaning(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_construction*     _x,
    const char*                      _text,
    size_t                           _size
)
{
    const struct dj_desc_term* m =
        d_desc_internal_term_parse(_c->session,
                                   &_c->session->keep,
                                   _text,
                                   _size,
                                   1);

    // a meaning that does not read
    if (m == NULL)
    {
        d_internal_desc_refuse(_c,
                               "not a meaning",
                               _text,
                               _size);

        return -1;
    }

    _x->meaning = m;
    _x->lead    = 0xFFu;

    // a meaning of a slot alone: the slot leads
    if (m->kind == D_DESC_TERM_SLOT)
    {
        _x->lead = (uint8_t)m->symbol;
    }
    else if ( (m->kind == D_DESC_TERM_LIST)            &&
              (m->count >= 2u)                         &&
              (m->items[1]->kind == D_DESC_TERM_SLOT)  &&
              (!(m->items[1]->flags & D_DESC_TERM_FLAG_SPLICE)) )
    {
        _x->lead = (uint8_t)m->items[1]->symbol;
    }

    // a meaning that names a slot the pattern has not
    if (d_internal_desc_highest_slot(m) >= (int)_x->slots)
    {
        d_internal_desc_refuse(_c,
                               "the meaning names a slot the pattern has "
                               "not",
                               _text,
                               _size);

        return -1;
    }

    // a clause with a gap of its own
    if (d_desc_term_is(_c->session,
                       m,
                       "clause"))
    {
        // each of its parts, for (HEAD (gap))
        for (size_t i = 2u; i < m->count; ++i)
        {
            _x->gapped |= ( (m->items[i]->kind == D_DESC_TERM_LIST)  &&
                            (m->items[i]->count == 2u)               &&
                            (d_desc_term_is(_c->session,
                                            m->items[i]->items[1],
                                            "gap")) ) ? 1u : 0u;
        }
    }

    const unsigned fixed = d_internal_desc_fixed(m);
    _x->head  = d_desc_term_head(m);
    _x->fixed = (uint8_t)((fixed > 255u) ? 255u : fixed);

    return 0;
}

/**
 * @brief A construction's line, CAT name [tone] [read|say] [rank=N] [cost=N]
 *        [address=W] [asking=W] [unbound] : pattern => meaning, compiled at
 *        the grammar's end.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _line  the line.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_construction(
    struct dj_internal_desc_compile* _c,
    const char*                      _line,
    size_t                           _size
)
{
    struct dj_desc_grammar*        g = &_c->session->grammar;
    struct dj_desc_construction*   grown = NULL;
    size_t                         colon = 0u;
    size_t                         arrow = 0u;

    // a line with no ":" or no "=>"
    if (d_internal_desc_split(_line,
                              _size,
                              &colon,
                              &arrow) != 0)
    {
        d_internal_desc_refuse(_c,
                               "not CAT name : pattern => meaning",
                               _line,
                               _size);

        return -1;
    }

    // the constructions full: their room doubled
    if (g->count == g->capacity)
    {
        const size_t capacity = (g->capacity == 0u) ? 64u : g->capacity * 2u;
        grown    =
            (struct dj_desc_construction*)realloc(g->constructions,
                                                  sizeof(*grown) * capacity);

        // no memory for them
        if (grown == NULL)
        {
            _c->failed = 1;

            return -1;
        }

        g->constructions = grown;
        g->capacity      = capacity;
    }

    struct dj_desc_construction* x = &g->constructions[g->count];
    memset(x,
           0,
           sizeof(*x));

    // a header refused
    if (d_internal_desc_header(_c,
                               x,
                               _line,
                               colon) != 0)
    {
        return -1;
    }

    _c->slots = 0;
    _c->bits  = 0;
    x->lo     = (uint16_t)g->elem_count;

    // a pattern refused
    if (d_internal_desc_pattern(_c,
                                _line + colon + 1,
                                arrow - colon - 1u,
                                0) != 0)
    {
        return -1;
    }

    x        = &g->constructions[g->count];
    x->hi    = (uint16_t)g->elem_count;
    x->slots = (uint8_t)_c->slots;
    x->bits  = (uint8_t)_c->bits;

    // a pattern of nothing
    if (x->hi == x->lo)
    {
        d_internal_desc_refuse(_c,
                               "a construction with no pattern",
                               _line,
                               _size);

        return -1;
    }

    // a meaning refused
    if (d_internal_desc_meaning(_c,
                                x,
                                _line + arrow + 2,
                                _size - arrow - 2u) != 0)
    {
        return -1;
    }

    d_desc_internal_frames_plan(_c->session,
                                x);
    ++g->count;

    return 0;
}


//==============================================================================
// 4.  CATEGORIES THAT READ NO WORDS, AND LEFT RECURSION
//==============================================================================

/**
 * @brief The category a slot, a list or a run takes.
 *
 * @param[in] _e  the element.
 * @return its index, or -1 for another element, or one that takes none.
 */
static int
d_internal_desc_category_taken(
    const struct dj_desc_elem* _e
)
{
    return ( ( (_e->type == D_DESC_ELEM_SLOT)  ||
               (_e->type == D_DESC_ELEM_LIST)  ||
               (_e->type == D_DESC_ELEM_MANY) ) &&
             ((_e->take & D_DESC_TAKE_CATEGORY) != 0u) )
               ? (int)(_e->take & 0xFFu) : -1;
}

/**
 * @brief Whether an element may read no words, given the categories that may:
 *        an optional or a run may always, a slot or a list of a category that
 *        may.
 *
 * @param[in] _e      the element.
 * @param[in] _empty  the categories that may read none.
 * @return 1 when it may, else 0.
 */
static int
d_internal_desc_reads_none(
    const struct dj_desc_elem*         _e,
    const struct dj_desc_category_set* _empty
)
{
    const int category = d_internal_desc_category_taken(_e);

    // an optional or a run may read none
    if ( (_e->type == D_DESC_ELEM_OPT) ||
         (_e->type == D_DESC_ELEM_MANY) )
    {
        return 1;
    }

    return ( ( (_e->type == D_DESC_ELEM_SLOT) ||
               (_e->type == D_DESC_ELEM_LIST) )  &&
             (category >= 0)                     &&
             (d_desc_internal_category_in(_empty,
                                          (size_t)category)) );
}

/**
 * @brief Whether an element may read one reading of its category and nothing
 *        more: a slot, a run of one item, a list where a list of one is a list.
 *
 * @param[in] _e  the element.
 * @return 1 when it may, else 0.
 */
static int
d_internal_desc_one_of(
    const struct dj_desc_elem* _e
)
{
    return ( (d_internal_desc_category_taken(_e) >= 0) &&
             ( (_e->type != D_DESC_ELEM_LIST) ||
               ((_e->mode & D_DESC_MODE_ONE) != 0u) ) );
}

/**
 * @brief A construction's elements walked as reading takes them, given the
 *        categories that may read no words: the categories it may begin with,
 *        before a word is read (*_firsts); those it may read and no word
 *        besides (*_alone: one slot, or one item of a run or a list, every
 *        other element empty); and whether it may read no words at all. An
 *        optional's and a choice's words are one element.
 *
 * @param[in]     _g       the grammar.
 * @param[in]     _x       the construction.
 * @param[in]     _empty   the categories that may read none.
 * @param[in,out] _firsts  the categories it may begin with are added.
 * @param[in,out] _alone   those it may read alone are added.
 * @return 1 when it may read no words, else 0.
 */
static int
d_internal_desc_walk(
    const struct dj_desc_grammar*      _g,
    const struct dj_desc_construction* _x,
    const struct dj_desc_category_set* _empty,
    struct dj_desc_category_set*       _firsts,
    struct dj_desc_category_set*       _alone
)
{
    const struct dj_desc_elem*   e = NULL;
    size_t                       words = 0;   // elements that must read some
    int                          leading = 1;
    int                          category = -1;

    // each element, as reading takes it
    for (size_t i = _x->lo;
         i < _x->hi;
         i = d_desc_internal_piece_end(_g,
                                       i))
    {
        e        = &_g->elems[i];
        category = d_internal_desc_category_taken(e);

        // before a word: a category it may begin with
        if ( (leading) &&
             (category >= 0) )
        {
            d_internal_desc_set_add(_firsts,
                                    (size_t)category);
        }

        leading = ( (leading) &&
                    (d_internal_desc_reads_none(e,
                                                _empty)) );

        words += d_internal_desc_reads_none(e,
                                            _empty) ? 0u : 1u;
    }

    // a category element is alone when every other element may read none
    for (size_t i = _x->lo;
         i < _x->hi;
         i = d_desc_internal_piece_end(_g,
                                       i))
    {
        e = &_g->elems[i];

        // one of a category, every other element empty: read alone
        if ( (d_internal_desc_one_of(e)) &&
             (words == (d_internal_desc_reads_none(e,
                                                   _empty) ? 0u : 1u)) )
        {
            d_internal_desc_set_add(
                _alone,
                (size_t)d_internal_desc_category_taken(e));
        }
    }

    return leading;
}

/**
 * @brief Which of the grammar's categories may read no words: those with a
 *        construction of only optionals, runs and such categories, found to a
 *        fixed point. Refuses, naming it, a run, a list or a join of a category
 *        that may read no words, whose items would be nothing.
 *
 * @param[in,out] _c      the compiling.
 * @param[out]    _empty  the categories.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_empties(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_category_set*     _empty
)
{
    const struct dj_desc_grammar*   g       = &_c->session->grammar;
    struct dj_desc_category_set     others  = { { 0u } };
    int                             changed = 1;
    int                             taken   = -1;

    memset(_empty,
           0,
           sizeof(*_empty));

    // until a round finds no more
    while (changed)
    {
        changed = 0;

        // each construction that reads
        for (size_t i = 0; i < g->count; ++i)
        {
            // one of a category not found yet that may read none
            if ( (g->constructions[i].use != D_DESC_USE_SAY)  &&
                 (!d_desc_internal_category_in(
                      _empty,
                      g->constructions[i].category))          &&
                 (d_internal_desc_walk(g,
                                       &g->constructions[i],
                                       _empty,
                                       &others,
                                       &others)) )
            {
                d_internal_desc_set_add(_empty,
                                        g->constructions[i].category);
                changed = 1;
            }
        }
    }

    // a run's, a list's or a join's items must read words
    for (size_t i = 0; i < g->count; ++i)
    {
        // each element
        for (size_t k = g->constructions[i].lo; k < g->constructions[i].hi; ++k)
        {
            taken = d_internal_desc_category_taken(&g->elems[k]);

            // a run, list or join of a category that may read none
            if ( ( (g->elems[k].type == D_DESC_ELEM_MANY) ||
                   (g->elems[k].type == D_DESC_ELEM_LIST) )  &&
                 (taken >= 0)                                &&
                 (d_desc_internal_category_in(_empty,
                                              (size_t)taken)) )
            {
                const char* name =
                    d_desc_symbol_text(_c->session,
                                       g->categories[g->elems[k].take & 0xFFu]);
                d_internal_desc_refuse(_c,
                                       "a run, list or join of a "
                                       "category that can read no words",
                                       name,
                                       strlen(name));

                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief What the grammar's categories may begin with: one that may begin with
 *        itself (left recursion) is read by step 5's parser, and not by the
 *        chart reader, kept as its oracle (grammar.left). Refuses, naming it, a
 *        category that may read itself and nothing more, since every sentence
 *        it reads would read endlessly many ways; and what
 *        d_internal_desc_empties refuses.
 *
 * @param[in,out] _c  the compiling: the grammar's left is set.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_left(
    struct dj_internal_desc_compile* _c
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    struct dj_desc_category_set  reach[D_DESC_CATEGORIES_MOST];
    struct dj_desc_category_set  alone[D_DESC_CATEGORIES_MOST];
    struct dj_desc_category_set  empty = { { 0u } };

    // a run of nothing refused
    if (d_internal_desc_empties(_c,
                                &empty) != 0)
    {
        return -1;
    }

    // no category reaches any yet
    memset(reach,
           0,
           sizeof(reach));
    memset(alone,
           0,
           sizeof(alone));

    // each construction that reads: what it may begin with
    for (size_t i = 0; i < g->count; ++i)
    {
        if (g->constructions[i].use != D_DESC_USE_SAY)
        {
            (void)d_internal_desc_walk(g,
                                       &g->constructions[i],
                                       &empty,
                                       &reach[g->constructions[i].category],
                                       &alone[g->constructions[i].category]);
        }
    }

    // until a round adds no more
    for (int changed = 1; changed; )
    {
        changed = 0;

        // each category: what the ones it may begin with may begin with
        for (size_t i = 0; i < g->category_count; ++i)
        {
            for (size_t k = 0; k < g->category_count; ++k)
            {
                // one it reaches: what that one reaches
                if (d_desc_internal_category_in(&reach[i],
                                                k))
                {
                    changed |= d_internal_desc_set_unite(&reach[i],
                                                         &reach[k]);
                }

                // one it reads alone: what that one reads alone
                if (d_desc_internal_category_in(&alone[i],
                                                k))
                {
                    changed |= d_internal_desc_set_unite(&alone[i],
                                                         &alone[k]);
                }
            }
        }
    }

    g->left = 0u;

    // each category
    for (size_t i = 0; i < g->category_count; ++i)
    {
        const char* name = d_desc_symbol_text(_c->session,
                                              g->categories[i]);

        // one that may read itself alone, endlessly
        if (d_desc_internal_category_in(&alone[i],
                                        i))
        {
            d_internal_desc_refuse(_c,
                                   "a category that can read itself and "
                                   "no word more",
                                   name,
                                   strlen(name));

            return -1;
        }

        // the first that may begin with itself: left recursion
        if ( (g->left == 0u) &&
             (d_desc_internal_category_in(&reach[i],
                                          i)) )
        {
            g->left = g->categories[i];
        }
    }

    return 0;
}


//==============================================================================
// 5.  EXPECT LINES AND TERMINALS
//==============================================================================

/**
 * @brief Puts text after the *_length bytes written, as much as fits with its
 *        NUL, and counts all of it, as snprintf does.
 *
 * @param[out]    _out       the buffer; `NULL` counts alone.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 * @param[in]     _text      the text.
 */
static void
d_internal_desc_put(
    char*       _out,
    size_t      _capacity,
    size_t*     _length,
    const char* _text
)
{
    // each byte, while there is room; the length counts all
    for (; *_text != '\0'; ++_text, ++*_length)
    {
        if ( (_out != NULL) &&
             (*_length + 1u < _capacity) )
        {
            _out[*_length]      = *_text;
            _out[*_length + 1u] = '\0';
        }
    }

    return;
}

/**
 * @brief The features a terminal's name says an element wants: what it
 *        wants, and for a verb slot that agrees, the present indicative where
 *        it says no tense or mood, as the reader reads it
 *        (d_internal_desc_verb_want).
 *
 * @param[in] _session  the session: its language.
 * @param[in] _e        the element.
 * @return the features.
 */
static dj_desc_features
d_internal_desc_terminal_want(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e
)
{
    dj_desc_features want = _e->want;

    // only an agreeing verb slot wants more than it says
    if ( (_e->type != D_DESC_ELEM_SLOT)  ||
         (_e->take != D_DESC_TAKE_VERB)  ||
         (_e->agree == 0u) )
    {
        return want;
    }

    // present, unless said otherwise
    if ((want & D_DESC_DIM(_session->language,
                           TENSE)) == 0u)
    {
        want |= D_DESC_VAL(_session->language,
                           TENSE,
                           PRESENT);
    }

    // and indicative
    if ((want & D_DESC_DIM(_session->language,
                           MOOD)) == 0u)
    {
        want |= D_DESC_VAL(_session->language,
                           MOOD,
                           INDICATIVE);
    }

    return want;
}

// dj_internal_desc_terminal_modes
//   constant: the modes a terminal's name says, in the order it says them.
static const struct
{
    uint32_t    mode;  // D_DESC_MODE_*
    const char* name;  // after the take: ".new"
}
dj_internal_desc_terminal_modes[] =
{
    { D_DESC_MODE_NEW,          ".new"          },
    { D_DESC_MODE_BASE,         ".base"         },
    { D_DESC_MODE_FRAMED,       ".framed"       },
    { D_DESC_MODE_STATE,        ".state"        },
    { D_DESC_MODE_ORDINAL,      ".ordinal"      },
    { D_DESC_MODE_UNACCUSATIVE, ".unaccusative" },
    { D_DESC_MODE_PASSIVE,      ".passive"      },
    { D_DESC_MODE_CLITIC,       ".clitic"       },
    { D_DESC_MODE_PERSON,       ".person"       },
    { D_DESC_MODE_TAKES_OBJ,    ".takesobj"     },
    { D_DESC_MODE_TAKES_THAT,   ".takesthat"    },
    { D_DESC_MODE_TAKES_TO,     ".takesto"      },
    { D_DESC_MODE_TAKES_AS,     ".takesas"      },
    { D_DESC_MODE_TAKES_COMP,   ".takescomp"    },
    { D_DESC_MODE_TAKES_ING,    ".takesing"     },
    { 0u,                       NULL            }
};

/**
 * @brief Puts a word slot's or a lemma's name past what it takes: each mode a
 *        terminal tells apart, in order (dj_internal_desc_terminal_modes),
 *        the features it wants (d_internal_desc_terminal_want), and a verb's
 *        .to= (DS164 A), its word or none.
 *
 * @param[in]     _session   the session.
 * @param[in]     _e         the element.
 * @param[out]    _out       the buffer; `NULL` counts alone.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_terminal_tail(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _length
)
{
    const dj_desc_features want = d_internal_desc_terminal_want(_session,
                                                                _e);
    char                   features[128] = { 0 };

    // each mode a terminal tells apart, in order
    for (size_t k = 0u; dj_internal_desc_terminal_modes[k].name != NULL; ++k)
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            (_e->mode & dj_internal_desc_terminal_modes[k].mode)
                                ? dj_internal_desc_terminal_modes[k].name
                                : "");
    }

    // the features it wants
    if ( (want != 0u) &&
         (d_desc_features_write(_session->language,
                                want,
                                features,
                                sizeof(features)) < sizeof(features)) )
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            ".");
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            features);
    }

    // a verb's to=: its word, or none
    if ( (_e->type == D_DESC_ELEM_SLOT) &&
         ((_e->mode & D_DESC_MODE_TO) != 0u) )
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            ".to=");
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            (_e->symbol != 0u)
                                ? d_desc_symbol_text(_session,
                                                     _e->symbol)
                                : "");
    }

    // a verb's se=: yes, intr, none, or either of the first two (DS170 A)
    if ( (_e->type == D_DESC_ELEM_SLOT) &&
         ((_e->mode & D_DESC_MODE_SE) != 0u) )
    {
        const unsigned se = D_INTERNAL_DESC_SLOT_SE(_e);

        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            (se == D_DESC_SE_YES)    ? ".se=yes"
                            : (se == D_DESC_SE_INTR) ? ".se=intr"
                            : (se == D_DESC_SE_NONE) ? ".se="
                                                     : ".se");
    }

    // a verb's obj=: to, or none (DS168 A)
    if ( (_e->type == D_DESC_ELEM_SLOT) &&
         ((_e->mode & D_DESC_MODE_OBJ) != 0u) )
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            (D_INTERNAL_DESC_SLOT_OBJ(_e) == D_DESC_OBJ_TO)
                                ? ".obj=to"
                                : ".obj=");
    }

    return;
}

/*
d_desc_internal_terminal_name
  A terminal's name, one for each way of reading the same words: a word or a
mark as it is, the article as "a"; a word slot or a lemma in braces, with its
modes, the features it wants and a verb's to= ({noun.new.pl}, {=be.past},
{verb.inf.to=de}; DS164 A). A verb slot that
agrees reads the present indicative where it says no tense or mood
(d_internal_desc_terminal_want): its terminal is that one, and a verb slot that
agrees with nothing and wants nothing, which reads only the lemma, is another.
Anything else is no terminal: 0.
*/
size_t
d_desc_internal_terminal_name(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e,
    char*                      _out,
    size_t                     _capacity
)
{
    size_t length = 0;
    size_t k      = 0u;

    // an empty name first
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // a word or the article: itself
    if ( (_e->type == D_DESC_ELEM_LIT) ||
         (_e->type == D_DESC_ELEM_ART) )
    {
        d_internal_desc_put(_out,
                            _capacity,
                            &length,
                            (_e->type == D_DESC_ELEM_ART)
                                ? "a" : d_desc_symbol_text(_session,
                                                           _e->symbol));

        return length;
    }

    // a slot of a category, or a piece: no terminal
    if ( (_e->type != D_DESC_ELEM_LEMMA) &&
         ( (_e->type != D_DESC_ELEM_SLOT) ||
           (_e->take & D_DESC_TAKE_CATEGORY) ) )
    {
        return 0;
    }

    d_internal_desc_put(_out,
                        _capacity,
                        &length,
                        (_e->type == D_DESC_ELEM_LEMMA) ? "{=" : "{");

    // a word slot: what it takes, by name
    for (k = 0;
         ( (_e->type == D_DESC_ELEM_SLOT)            &&
           (dj_internal_desc_takes[k].name != NULL)  &&
           (dj_internal_desc_takes[k].take != _e->take) );
         ++k)
    {
    }

    d_internal_desc_put(_out,
                        _capacity,
                        &length,
                        (_e->type == D_DESC_ELEM_LEMMA)
                            ? d_desc_symbol_text(_session,
                                                 _e->symbol)
                            : (dj_internal_desc_takes[k].name != NULL)
                                  ? dj_internal_desc_takes[k].name : "?");

    d_internal_desc_terminal_tail(_session,
                                  _e,
                                  _out,
                                  _capacity,
                                  &length);
    d_internal_desc_put(_out,
                        _capacity,
                        &length,
                        "}");

    return length;
}

/*
d_desc_internal_to_takes
  The slot's word is its symbol, 0 for none; a verb's to= is its entry's, NULL
for none, so that a verb no lexicon has says none.
*/
int
d_desc_internal_to_takes(
    const struct dj_desc*       _session,
    const struct dj_desc_elem*  _e,
    const struct dj_desc_entry* _entry
)
{
    const char* to = (_entry != NULL) ? _entry->to : NULL;

    // no .to=: any verb
    if ((_e->mode & D_DESC_MODE_TO) == 0u)
    {
        return 1;
    }

    // .to= naming none: a verb that says none
    if (_e->symbol == 0u)
    {
        return (to == NULL);
    }

    return ( (to != NULL) &&
             (strcmp(to,
                     d_desc_symbol_text(_session,
                                        _e->symbol)) == 0) );
}

/*
d_desc_internal_se_takes
  The slot's se= is its separator; a verb's is its entry's, none for a verb no
lexicon has.
*/
int
d_desc_internal_se_takes(
    const struct dj_desc_elem*  _e,
    const struct dj_desc_entry* _entry
)
{
    const unsigned se = (_entry != NULL) ? _entry->se : D_DESC_SE_NONE;

    // no .se=: any verb
    if ((_e->mode & D_DESC_MODE_SE) == 0u)
    {
        return 1;
    }

    // .se: a verb said with its subject's own pronoun, always or not
    if (D_INTERNAL_DESC_SLOT_SE(_e) == D_INTERNAL_DESC_SE_ANY)
    {
        return (se != D_DESC_SE_NONE);
    }

    return (se == D_INTERNAL_DESC_SLOT_SE(_e));
}

/*
d_desc_internal_obj_takes
  The slot's obj= is its separator's second byte; a verb's is its entry's, its
object its object for a verb no lexicon has.
*/
int
d_desc_internal_obj_takes(
    const struct dj_desc_elem*  _e,
    const struct dj_desc_entry* _entry
)
{
    const unsigned obj = (_entry != NULL) ? _entry->obj : D_DESC_OBJ_DIRECT;

    // no .obj=: any verb
    if ((_e->mode & D_DESC_MODE_OBJ) == 0u)
    {
        return 1;
    }

    return (obj == D_INTERNAL_DESC_SLOT_OBJ(_e));
}

/*
d_desc_internal_piece_end
  An option's or a choice's elements are one piece with it: the element after
them; any other piece, the next element.
*/
size_t
d_desc_internal_piece_end(
    const struct dj_desc_grammar* _grammar,
    size_t                        _index
)
{
    const struct dj_desc_elem*   e = &_grammar->elems[_index];

    return ( (e->type == D_DESC_ELEM_OPT) ||
             (e->type == D_DESC_ELEM_ALT) )
               ? (size_t)e->hi : _index + 1u;
}

/**
 * @brief What a {many X} or a list takes, as a piece's name writes it: a
 *        category's name, without the features it wants, which a reduction
 *        checks; a word slot's terminal name, without its braces.
 *
 * @param[in]     _session   the session.
 * @param[in]     _e         the run's or list's element.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_item_name(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _length
)
{
    struct dj_desc_elem   slot = *_e;
    char                  name[256] = { 0 };

    // a category's item: its name
    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            d_desc_symbol_text(
                                _session,
                                _session->grammar.categories[_e->take &
                                                             0xFFu]));

        return;
    }

    slot.type = D_DESC_ELEM_SLOT;
    const size_t n = d_desc_internal_terminal_name(_session,
                                                   &slot,
                                                   name,
                                                   sizeof(name));

    // the spec's closing brace left out
    if ( (n >= 2u) &&
         (n < sizeof(name)) )
    {
        name[n - 1u] = '\0';
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            name + 1);
    }

    return;
}

/**
 * @brief The pieces of elements _lo to _hi, one space apart.
 *
 * @param[in]     _session   the session.
 * @param[in]     _lo        the first element.
 * @param[in]     _hi        one past the last.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_run_name(
    const struct dj_desc* _session,
    size_t                _lo,
    size_t                _hi,
    char*                 _out,
    size_t                _capacity,
    size_t*               _length
);

/**
 * @brief An ALT's name: its runs of words, split at the LIT elements whose
 *        symbol is 0, between braces and bars.
 *
 * @param[in]     _session   the session.
 * @param[in]     _e         the choice's element.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_choice_name(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _length
)
{
    const struct dj_desc_elem*   elems = _session->grammar.elems;
    size_t                       lo = 0u;
    size_t                       i = 0u;

    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        "{");

    // each word of the choice; an empty one ends an alternative
    for (lo = _e->lo, i = _e->lo; i <= _e->hi; ++i)
    {
        if ( (i < _e->hi) &&
             (!( (elems[i].type == D_DESC_ELEM_LIT) &&
                 (elems[i].symbol == 0u) )) )
        {
            continue;
        }

        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            (lo != _e->lo) ? "|" : "");
        d_internal_desc_run_name(_session,
                                 lo,
                                 i,
                                 _out,
                                 _capacity,
                                 _length);
        lo = i + 1u;
    }

    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        "}");

    return;
}

/**
 * @brief An agreement's name after the *_length bytes written: {is|are},
 *        without the slot it agrees with.
 *
 * @param[in]     _session   the session.
 * @param[in]     _e         the agreement.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_agree_name(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _length
)
{
    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        "{");
    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        d_desc_symbol_text(_session,
                                           _e->symbol));
    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        "|");
    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        d_desc_symbol_text(_session,
                                           _e->separator));
    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        "}");

    return;
}

/**
 * @brief A run's or a list's name after the *_length bytes written:
 *        {many X}, {list X w}, {list1 X w} or {join X w}.
 *
 * @param[in]     _session   the session.
 * @param[in]     _e         the run or the list.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_items_name(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _length
)
{
    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        (_e->type == D_DESC_ELEM_MANY) ? "{many "
                        : (_e->symbol == _e->separator) ? "{join "
                        : (_e->mode & D_DESC_MODE_ONE) ? "{list1 "
                                                       : "{list ");
    d_internal_desc_item_name(_session,
                              _e,
                              _out,
                              _capacity,
                              _length);

    // a list's conjunction, or a join's word
    if (_e->type == D_DESC_ELEM_LIST)
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            " ");
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            d_desc_symbol_text(_session,
                                               _e->symbol));
    }

    d_internal_desc_put(_out,
                        _capacity,
                        _length,
                        "}");

    return;
}

/**
 * @brief One piece's name after the *_length bytes written
 *        (d_desc_internal_piece_name): [...], {a|b}, {is|are}, {many X},
 *        {list X w}, {list1 X w}, {join X w}, {CATEGORY}, or a terminal's
 *        name.
 *
 * @param[in]     _session   the session.
 * @param[in]     _index     the piece's element.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_piece_name(
    const struct dj_desc* _session,
    size_t                _index,
    char*                 _out,
    size_t                _capacity,
    size_t*               _length
)
{
    const struct dj_desc_elem*   e = &_session->grammar.elems[_index];
    char                         name[256] = { 0 };

    // a piece: [ ], a choice, a list, a run, or a slot
    switch (e->type)
    {
        case D_DESC_ELEM_OPT:
            d_internal_desc_put(_out,
                                _capacity,
                                _length,
                                "[");
            d_internal_desc_run_name(_session,
                                     e->lo,
                                     e->hi,
                                     _out,
                                     _capacity,
                                     _length);
            d_internal_desc_put(_out,
                                _capacity,
                                _length,
                                "]");
            break;

        case D_DESC_ELEM_ALT:
            d_internal_desc_choice_name(_session,
                                        e,
                                        _out,
                                        _capacity,
                                        _length);
            break;

        case D_DESC_ELEM_AGREE:
            d_internal_desc_agree_name(_session,
                                       e,
                                       _out,
                                       _capacity,
                                       _length);
            break;

        case D_DESC_ELEM_MANY:
        case D_DESC_ELEM_LIST:
            d_internal_desc_items_name(_session,
                                       e,
                                       _out,
                                       _capacity,
                                       _length);
            break;

        default:
            // a slot of a category: its name
            if ( (e->type == D_DESC_ELEM_SLOT) &&
                 (e->take & D_DESC_TAKE_CATEGORY) )
            {
                d_internal_desc_put(_out,
                                    _capacity,
                                    _length,
                                    "{");
                d_internal_desc_item_name(_session,
                                          e,
                                          _out,
                                          _capacity,
                                          _length);
                d_internal_desc_put(_out,
                                    _capacity,
                                    _length,
                                    "}");
            }
            else if (d_desc_internal_terminal_name(_session,
                                                   e,
                                                   name,
                                                   sizeof(name)) < sizeof(name))
            {
                d_internal_desc_put(_out,
                                    _capacity,
                                    _length,
                                    name);
            }

            break;
    }

    return;
}

/*
d_internal_desc_run_name
  Each piece's name by d_internal_desc_piece_name, a space before each but the
first.
*/
static void
d_internal_desc_run_name(
    const struct dj_desc* _session,
    size_t                _lo,
    size_t                _hi,
    char*                 _out,
    size_t                _capacity,
    size_t*               _length
)
{
    // each piece of the run, named
    for (size_t i = _lo;
         i < _hi;
         i = d_desc_internal_piece_end(&_session->grammar,
                                       i))
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _length,
                            (i != _lo) ? " " : "");
        d_internal_desc_piece_name(_session,
                                   i,
                                   _out,
                                   _capacity,
                                   _length);
    }

    return;
}

/*
d_desc_internal_piece_name
  The piece's name by d_internal_desc_piece_name, from "": one name for every
way of writing the same piece. It answers the bytes the name needs, as snprintf
counts them.
*/
size_t
d_desc_internal_piece_name(
    const struct dj_desc* _session,
    size_t                _index,
    char*                 _out,
    size_t                _capacity
)
{
    size_t   length = 0;

    // an empty name first
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    d_internal_desc_piece_name(_session,
                               _index,
                               _out,
                               _capacity,
                               &length);

    return length;
}

/**
 * @brief The next item of an expect line: a run of characters to white space
 *        outside brackets and braces.
 *
 * @param[in]     _line   the line.
 * @param[in]     _size   its size in bytes.
 * @param[in,out] _at     where to look from; moved past it.
 * @param[out]    _start  where it starts.
 * @return its length, 0 at the line's end.
 */
static size_t
d_internal_desc_item(
    const char* _line,
    size_t      _size,
    size_t*     _at,
    size_t*     _start
)
{
    size_t   depth = 0;
    size_t   i = 0u;

    // the spaces before the item
    while ( (*_at < _size) &&
            ( (_line[*_at] == ' ') ||
              (_line[*_at] == '\t') ) )
    {
        ++*_at;
    }

    // the item, up to a space outside braces and brackets
    for (*_start = *_at, i = *_at; i < _size; ++i)
    {
        // a brace or bracket opened
        if ( (_line[i] == '[') ||
             (_line[i] == '{') )
        {
            ++depth;
        }
        else if ( ( (_line[i] == ']') ||
                    (_line[i] == '}') ) &&
                  (depth != 0u) )
        {
            --depth;
        }
        else if ( ( (_line[i] == ' ') ||
                    (_line[i] == '\t') ) &&
                  (depth == 0u) )
        {
            break;
        }
    }

    *_at = i;

    return i - *_start;
}

/**
 * @brief An expect line's construction, as a symbol: in a pack's grammar, the
 *        pack's own of that name if it has one, else the core's or the
 *        program's.
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the name.
 * @param[in]     _size  its size in bytes.
 * @return the symbol.
 */
static uint32_t
d_internal_desc_expect_own(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    const struct dj_desc_grammar* g = &_c->session->grammar;

    uint32_t own = (_c->scope != NULL) ? d_internal_desc_scoped_name(_c,
                                                                     _text,
                                                                     _size)
                                       : 0u;

    // a construction of the pack's own, by its scoped name
    for (size_t i = 0;
         ( (own != 0u) &&
           (i < g->count) );
         ++i)
    {
        if (g->constructions[i].name == own)
        {
            return own;
        }
    }

    return d_desc_symbol(_c->session,
                         _text,
                         _size);
}

/**
 * @brief An expect line's A or B, as a symbol: a construction's name, or a
 *        piece ([that], {many PRE}) by its name, one way for every way of
 *        writing it (d_desc_internal_piece_name): the piece is compiled as a
 *        pattern of one piece, named, and taken back, with any category it
 *        named first.
 *
 * @param[in,out] _c     the compiling; failed when the piece is no piece.
 * @param[in]     _text  the name or the piece.
 * @param[in]     _size  its size in bytes.
 * @return the symbol, or 0 for neither, refused with why when the piece is no
 *         piece.
 */
static uint32_t
d_internal_desc_expect_name(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    struct dj_desc_grammar*           g = &_c->session->grammar;
    struct dj_internal_desc_compile   piece = *_c;
    const size_t                      elems      = g->elem_count;
    const size_t                      categories = g->category_count;
    char                              name[D_CFG_DESC_LINE] = { 0 };
    uint32_t                          symbol = 0;

    // an empty name, or one too long
    if ( (_size == 0u) ||
         (_size >= D_CFG_DESC_LINE) )
    {
        return 0;
    }

    // a name: small letters, digits, dots and hyphens
    if ( (_text[0] != '[') &&
         (_text[0] != '{') )
    {
        for (size_t i = 0; i < _size; ++i)
        {
            if ( !( ( (_text[i] >= 'a') &&
                      (_text[i] <= 'z') ) ||
                    ( (i != 0u) &&
                      ( ( (_text[i] >= '0') &&
                          (_text[i] <= '9') )  ||
                        (_text[i] == '.')      ||
                        (_text[i] == '-') ) ) ) )
            {
                return 0;
            }
        }

        return d_internal_desc_expect_own(_c,
                                          _text,
                                          _size);
    }

    piece.slots = 0;
    piece.bits  = 0;

    // a piece: compiled alone, named, and taken back
    if ( (d_internal_desc_pattern(&piece,
                                  _text,
                                  _size,
                                  0) == 0)  &&
         (g->elem_count > elems)            &&
         (d_desc_internal_piece_end(g,
                                    elems) == g->elem_count) )
    {
        const size_t n = d_desc_internal_piece_name(_c->session,
                                                    elems,
                                                    name,
                                                    sizeof(name));
        symbol = (n < sizeof(name)) ? d_desc_symbol(_c->session,
                                                    name,
                                                    n)
                                    : 0u;
    }
    else if (!piece.failed)
    {
        d_internal_desc_refuse(&piece,
                               "not one piece",
                               _text,
                               _size);
    }

    _c->failed        = piece.failed;
    g->elem_count     = elems;
    g->category_count = categories;

    return symbol;
}

/**
 * @brief An expect line's word, as a terminal's name
 *        (d_desc_internal_terminal_name), as a symbol: a word or a mark,
 *        folded, or "quoted"; a word slot or a lemma in braces ({noun.sg},
 *        {=be.past}).
 *
 * @param[in,out] _c     the compiling.
 * @param[in]     _text  the word.
 * @param[in]     _size  its size in bytes.
 * @return the symbol, or 0, refused, for anything else.
 */
static uint32_t
d_internal_desc_expect_word(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size
)
{
    struct dj_desc_elem   e = { 0 };
    char                  name[256] = { 0 };

    memset(&e,
           0,
           sizeof(e));
    e.type = D_DESC_ELEM_LIT;

    // a word slot or lemma in braces
    if ( (_size >= 2u)      &&
         (_text[0] == '{')  &&
         (_text[_size - 1] == '}') )
    {
        e.type = D_DESC_ELEM_SLOT;

        // no spec, a category, or a spec that is no terminal
        if ( (_size == 2u)          ||
             ( (_text[1] >= 'A') &&
               (_text[1] <= 'Z') )  ||
             (d_internal_desc_spec(_c,
                                   _text + 1,
                                   _size - 2u,
                                   &e) != 0) )
        {
            d_internal_desc_refuse(_c,
                                   "an expected word that is no "
                                   "terminal",
                                   _text,
                                   _size);

            return 0;
        }
    }
    else
    {
        // a quoted word: its quotes left out
        if ( (_size >= 2u)      &&
             (_text[0] == '"')  &&
             (_text[_size - 1] == '"') )
        {
            ++_text;
            _size -= 2u;
        }

        // an empty word, one too long, or a piece
        if ( (_size == 0u)            ||
             (_size >= sizeof(name))  ||
             (_text[0] == '[')        ||
             (_text[0] == '{') )
        {
            d_internal_desc_refuse(_c,
                                   "not a word",
                                   _text,
                                   _size);

            return 0;
        }

        d_desc_internal_fold(_text,
                             _size,
                             name);
        e.symbol = d_desc_symbol(_c->session,
                                 name,
                                 _size);
    }

    const size_t n = d_desc_internal_terminal_name(_c->session,
                                                   &e,
                                                   name,
                                                   sizeof(name));

    return ( (n == 0u) ||
             (n >= sizeof(name)) )
               ? 0u : d_desc_symbol(_c->session,
                                    name,
                                    n);
}

/**
 * @brief Room for one more expect line and _words more words.
 *
 * @param[in,out] _g      the grammar.
 * @param[in]     _words  the words wanted.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_expect_grow(
    struct dj_desc_grammar* _g,
    size_t                  _words
)
{
    struct dj_desc_expect*   lines = NULL;
    uint32_t*                words = NULL;
    size_t                   capacity = 0u;

    // the lines full: their room doubled
    if (_g->expect_count == _g->expect_capacity)
    {
        capacity = (_g->expect_capacity == 0u) ? 32u
                                               : _g->expect_capacity * 2u;
        lines    = (struct dj_desc_expect*)realloc(_g->expects,
                                                   sizeof(*lines) * capacity);

        // no memory for them
        if (lines == NULL)
        {
            return -1;
        }

        _g->expects         = lines;
        _g->expect_capacity = capacity;
    }

    // the words full: room for these and more
    if (_g->expect_word_count + _words > _g->expect_word_capacity)
    {
        capacity = _g->expect_word_capacity + _words + 64u;
        words    = (uint32_t*)realloc(_g->expect_words,
                                      sizeof(*words) * capacity);

        // no memory for them
        if (words == NULL)
        {
            return -1;
        }

        _g->expect_words         = words;
        _g->expect_word_capacity = capacity;
    }

    return 0;
}

/**
 * @brief An expect line's words after its "on", each a terminal, and the line
 *        kept.
 *
 * @param[in,out] _c     the compiling: its grammar's expect lines and words.
 * @param[in,out] _x     the line, its words counted.
 * @param[in]     _line  the line, its note left out.
 * @param[in]     _size  its size in bytes.
 * @param[in]     _at    where its words begin.
 * @return 0, or -1 for a word that is no terminal, or no memory.
 */
static int
d_internal_desc_expect_words(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_expect*           _x,
    const char*                      _line,
    size_t                           _size,
    size_t                           _at
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    size_t                    at = _at;
    size_t                    start = 0u;
    size_t                    n = 0u;

    // each word
    while ( (n = d_internal_desc_item(_line,
                                      _size,
                                      &at,
                                      &start)) != 0u )
    {
        const uint32_t word = d_internal_desc_expect_word(_c,
                                                          _line + start,
                                                          n);

        // a word that is no terminal, or no memory
        if ( (word == 0u) ||
             (d_internal_desc_expect_grow(g,
                                          1u) != 0) )
        {
            _c->failed = 1;

            return -1;
        }

        g->expect_words[g->expect_word_count++] = word;
        ++_x->word_count;
    }

    // no memory for the line
    if (d_internal_desc_expect_grow(g,
                                    0u) != 0)
    {
        _c->failed = 1;

        return -1;
    }

    g->expects[g->expect_count++] = *_x;

    return 0;
}

/**
 * @brief A like line, "expect NAME like CORE" (DS143 A), after "like": CORE, a
 *        construction's name, and nothing after it; NAME is read.
 *
 * @param[in,out] _c       the compiling.
 * @param[in,out] _x       the line: its first name read; its CORE, like and
 *                         place set.
 * @param[in]     _line    the line, its note left out.
 * @param[in]     _size    its size in bytes.
 * @param[in]     _at      where the line goes on after "like".
 * @param[in]     _number  its line number.
 * @return 0 for a like line, kept; -1 for one refused, with why, or no
 *         memory; 1 where an "on" follows, "like" a construction's name.
 */
static int
d_internal_desc_expect_like(
    struct dj_internal_desc_compile* _c,
    struct dj_desc_expect*           _x,
    const char*                      _line,
    size_t                           _size,
    size_t                           _at,
    int                              _number
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    size_t                    at = _at;
    size_t                    start = 0u;
    size_t                    end = 0u;
    const size_t              n = d_internal_desc_item(_line,
                                                       _size,
                                                       &at,
                                                       &start);
    size_t                    after = at;

    // "on" next: "like" is a construction's name
    if ( (n == 2u) &&
         (memcmp(_line + start,
                 "on",
                 2) == 0) )
    {
        return 1;
    }

    _x->second = (n != 0u) ? d_internal_desc_expect_name(_c,
                                                          _line + start,
                                                          n)
                           : 0u;

    // no CORE, a piece, or more after it
    if ( (_x->second == 0u)     ||
         (_line[start] == '[')  ||
         (_line[start] == '{')  ||
         (d_internal_desc_item(_line,
                               _size,
                               &after,
                               &end) != 0u) )
    {
        d_internal_desc_refuse(_c,
                               "not expect NAME like CORE",
                               _line,
                               _size);

        return -1;
    }

    _x->like  = 1u;
    _x->line  = (uint32_t)_number;
    _x->text  = (uint16_t)( (g->texts > 0xFFFFu) ? 0xFFFFu : g->texts - 1u );
    _x->words = (uint32_t)g->expect_word_count;

    // no memory for the line
    if (d_internal_desc_expect_grow(g,
                                    0u) != 0)
    {
        _c->failed = 1;

        return -1;
    }

    g->expects[g->expect_count++] = *_x;

    return 0;
}

/**
 * @brief An expect line: "expect A B on W..." or "expect A shift on W...", its
 *        comment already gone. Kept, for step 4's frontend to check its names
 *        and words against the tables.
 *
 * @param[in,out] _c       the compiling.
 * @param[in]     _line    the line.
 * @param[in]     _size    its size in bytes.
 * @param[in]     _number  its line's number in the text.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_expect(
    struct dj_internal_desc_compile* _c,
    const char*                      _line,
    size_t                           _size,
    int                              _number
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    struct dj_desc_expect     x = { 0 };
    size_t                    at = 0;
    size_t                    start = 0u;

    memset(&x,
           0,
           sizeof(x));
    (void)d_internal_desc_item(_line,
                               _size,
                               &at,
                               &start);   // "expect"
    size_t n = d_internal_desc_item(_line,
                                    _size,
                                    &at,
                                    &start);
    x.first = d_internal_desc_expect_name(_c,
                                          _line + start,
                                          n);
    n       = d_internal_desc_item(_line,
                                   _size,
                                   &at,
                                   &start);

    // "like CORE" and no more: a like line (DS143 A)
    if ( (x.first != 0u)  &&
         (n == 4u)        &&
         (memcmp(_line + start,
                 "like",
                 4) == 0) )
    {
        const int like = d_internal_desc_expect_like(_c,
                                                     &x,
                                                     _line,
                                                     _size,
                                                     at,
                                                     _number);

        // a like line, read or refused; else "like" names a construction
        if (like != 1)
        {
            return like;
        }
    }

    // not shift: B, a name
    if ( (n != 5u) ||
         (memcmp(_line + start,
                 "shift",
                 5) != 0) )
    {
        x.second = d_internal_desc_expect_name(_c,
                                               _line + start,
                                               n);
    }

    // not expect A B|shift on WORD...
    if ( (x.first == 0u)                       ||
         ( (x.second == 0u) &&
           ( (n != 5u) ||
             (memcmp(_line + start,
                     "shift",
                     5) != 0) ) )              ||
         (d_internal_desc_item(_line,
                               _size,
                               &at,
                               &start) != 2u)  ||
         (memcmp(_line + start,
                 "on",
                 2) != 0)                      ||
         (at >= _size) )
    {
        d_internal_desc_refuse(_c,
                               "not expect A B|shift on WORD...",
                               _line,
                               _size);

        return -1;
    }

    x.line  = (uint32_t)_number;
    x.text  = (uint16_t)( (g->texts > 0xFFFFu) ? 0xFFFFu : g->texts - 1u );
    x.words = (uint32_t)g->expect_word_count;

    return d_internal_desc_expect_words(_c,
                                        &x,
                                        _line,
                                        _size,
                                        at);
}

/**
 * @brief An open line: "open CAT ...", the categories a pack may add
 *        constructions to (desc_pack.h), each one the grammar has by now, one
 *        at least; it opens them for every pack. A pack's own grammar opens
 *        none.
 *
 * @param[in,out] _c     the compiling: the grammar's open bits.
 * @param[in]     _line  the line.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_open(
    struct dj_internal_desc_compile* _c,
    const char*                      _line,
    size_t                           _size
)
{
    struct dj_desc_grammar*   g = &_c->session->grammar;
    size_t                    at = 0;
    size_t                    start = 0u;
    size_t                    n = 0u;
    size_t                    i = 0u;
    size_t                    opened = 0u;

    // a pack opens no category
    if (_c->scope != NULL)
    {
        d_internal_desc_refuse(_c,
                               "a pack's grammar opens no category",
                               _line,
                               _size);

        return -1;
    }

    (void)d_internal_desc_item(_line,
                               _size,
                               &at,
                               &start);   // "open"

    // each category named
    while ( (n = d_internal_desc_item(_line,
                                      _size,
                                      &at,
                                      &start)) != 0u )
    {
        const uint32_t symbol = d_desc_symbol(_c->session,
                                              _line + start,
                                              n);

        // the category among the grammar's
        for (i = 0;
             ( (i < g->category_count) &&
               (g->categories[i] != symbol) );
             ++i)
        {
        }

        // one not defined, or not spelled as a category
        if ( (i == g->category_count) ||
             (!d_internal_desc_spelled(_line + start,
                                       n,
                                       D_INTERNAL_DESC_CAPITALS,
                                       D_INTERNAL_DESC_CAPITALS
                                       "0123456789")) )
        {
            d_internal_desc_refuse(_c,
                                   "open names no category the grammar "
                                   "has",
                                   _line + start,
                                   n);

            return -1;
        }

        d_internal_desc_set_add(&g->open,
                                i);
        ++opened;
    }

    // a line that opens nothing
    if (opened == 0u)
    {
        d_internal_desc_refuse(_c,
                               "an open line names a category",
                               _line,
                               _size);

        return -1;
    }

    return 0;
}

/**
 * @brief Whether a text is a word an adjunct line names: small letters,
 *        hyphens and the bytes of characters past ASCII, one at least.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_adjunct_word(
    const char* _text,
    size_t      _size
)
{
    // an empty word
    if (_size == 0u)
    {
        return 0;
    }

    // each byte of the word
    for (size_t i = 0; i < _size; ++i)
    {
        const unsigned char c = (unsigned char)_text[i];

        // a byte that is no small letter, hyphen or UTF-8
        if ( (!( (c >= 'a') &&
                 (c <= 'z') ))  &&
             (c != '-')         &&
             (c < 0x80u) )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief One phrase of an adjunct line, PREPOSITION or PREPOSITION>ROLE, kept
 *        at the cost given, a passive's where its line is (DS32 A).
 *
 * @note "passive" is no preposition: it says, first, that the line is a
 *       passive's.
 *
 * @param[in,out] _c        the compiling: the grammar's adjuncts.
 * @param[in]     _text     the item.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _cost     what it costs on a verb.
 * @param[in]     _passive  1 for a passive's line.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_adjunct_item(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    size_t                           _size,
    unsigned                         _cost,
    int                              _passive
)
{
    struct dj_desc_grammar* g = &_c->session->grammar;
    const char*             arrow = (const char*)memchr(_text,
                                                        '>',
                                                        _size);
    const size_t            marker = (arrow != NULL) ? (size_t)(arrow - _text)
                                                     : _size;
    const char*             role = (arrow != NULL) ? arrow + 1 : _text;
    const size_t            role_size = (arrow != NULL) ? _size - marker - 1u
                                                        : _size;

    // a marker or role that is no word
    if ( (!d_internal_desc_adjunct_word(_text,
                                        marker)) ||
         (!d_internal_desc_adjunct_word(role,
                                        role_size)) )
    {
        d_internal_desc_refuse(_c,
                               "an adjunct is PREPOSITION or "
                               "PREPOSITION>ROLE",
                               _text,
                               _size);

        return -1;
    }

    // "passive" says what the line is, and only first
    if ( (marker == 7u) &&
         (memcmp(_text,
                 "passive",
                 7) == 0) )
    {
        d_internal_desc_refuse(_c,
                               "passive is no preposition: it comes first, "
                               "and says the line is a passive's",
                               _text,
                               _size);

        return -1;
    }

    if (g->adjunct_count == g->adjunct_capacity)
    {
        const size_t capacity = (g->adjunct_capacity == 0u)
                                    ? 32u : g->adjunct_capacity * 2u;
        struct dj_desc_adjunct* grown =
            (struct dj_desc_adjunct*)realloc(g->adjuncts,
                                             sizeof(*grown) * capacity);

        // no memory for the adjunct
        if (grown == NULL)
        {
            _c->failed = 1;

            return -1;
        }

        g->adjuncts         = grown;
        g->adjunct_capacity = capacity;
    }

    struct dj_desc_adjunct* a = &g->adjuncts[g->adjunct_count++];
    a->marker = d_desc_symbol(_c->session,
                              _text,
                              marker);
    a->role   = d_desc_symbol(_c->session,
                              role,
                              role_size);
    a->cost    = (uint8_t)_cost;
    a->passive = (uint8_t)(_passive != 0);

    return 0;
}

/**
 * @brief An adjunct line: "adjunct [passive] [cost=N] PREP[>ROLE] ...", the
 *        phrases any verb may take besides its frames' (DS27 A), each in the
 *        role it marks, at the cost given, D_DESC_ADJUNCT_COST by default; a
 *        passive line's, a passive's agent, in a passive clause only (DS32
 *        A). A pack's grammar adds none.
 *
 * @param[in,out] _c     the compiling: the grammar's adjuncts.
 * @param[in]     _line  the line.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_adjunct(
    struct dj_internal_desc_compile* _c,
    const char*                      _line,
    size_t                           _size
)
{
    size_t     at = 0;
    size_t     start = 0u;
    size_t     n = 0u;
    unsigned   cost = D_DESC_ADJUNCT_COST;
    unsigned   items = 0u;
    int        passive = 0;
    int        costed = 0;

    // a pack adds no adjunct
    if (_c->scope != NULL)
    {
        d_internal_desc_refuse(_c,
                               "a pack's grammar adds no adjunct",
                               _line,
                               _size);

        return -1;
    }

    (void)d_internal_desc_item(_line,
                               _size,
                               &at,
                               &start);   // "adjunct"

    // each item of the line
    while ( (n = d_internal_desc_item(_line,
                                      _size,
                                      &at,
                                      &start)) != 0u )
    {
        // passive, first: the line is a passive's (DS32 A)
        if ( (items == 0u)  &&
             (!passive)     &&
             (!costed)      &&
             (n == 7u)      &&
             (memcmp(_line + start,
                     "passive",
                     7) == 0) )
        {
            passive = 1;

            continue;
        }

        if ( (items == 0u)  &&
             (n > 5u)       &&
             (memcmp(_line + start,
                     "cost=",
                     5) == 0) )
        {
            cost   = 0u;
            costed = 1;

            for (size_t i = start + 5u; i < start + n; ++i)
            {
                cost = ( (_line[i] >= '0')  &&
                         (_line[i] <= '9')  &&
                         (cost <= 25u) ) ? cost * 10u +
                                           (unsigned)(_line[i] - '0')
                                         : 256u;
            }

            if (cost > 255u)
            {
                d_internal_desc_refuse(_c,
                                       "cost= is a number to 255",
                                       _line + start,
                                       n);

                return -1;
            }

            continue;
        }

        if (d_internal_desc_adjunct_item(_c,
                                         _line + start,
                                         n,
                                         cost,
                                         passive) != 0)
        {
            return -1;
        }

        ++items;
    }

    if (items == 0u)
    {
        d_internal_desc_refuse(_c,
                               "an adjunct line names a preposition",
                               _line,
                               _size);

        return -1;
    }

    return 0;
}


//==============================================================================
// 6.  LOADING A GRAMMAR
//==============================================================================

// D_INTERNAL_DESC_LINE_*
//   constants: what a logical line is.

// D_INTERNAL_DESC_LINE_NONE
//   constant: nothing: blank, or a comment.
#define D_INTERNAL_DESC_LINE_NONE      0

// D_INTERNAL_DESC_LINE_SAYS
//   constant: a construction, an expect line or an open line.
#define D_INTERNAL_DESC_LINE_SAYS      1

// D_INTERNAL_DESC_LINE_ORPHAN
//   constant: a line that begins with white space, and so carries on none.
#define D_INTERNAL_DESC_LINE_ORPHAN    2

// D_INTERNAL_DESC_IN_QUOTE
//   constant: what a construction's lines left, for the next: a quote open.
#define D_INTERNAL_DESC_IN_QUOTE      1u

// D_INTERNAL_DESC_IN_MEANING
//   constant: what they left: the meaning's "=>" passed.
#define D_INTERNAL_DESC_IN_MEANING    2u

/**
 * @brief One line's text appended to _line at *_n, its \r dropped.
 *
 * @param[in]     _text      the text.
 * @param[in]     _from      where the line starts.
 * @param[in]     _to        where it ends.
 * @param[out]    _line      the logical line so far.
 * @param[in,out] _n         its length.
 * @param[in]     _capacity  its size in bytes, its NUL among them.
 * @return 0, or -1 when it does not fit.
 */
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
    // the carriage return left out
    if ( (_to > _from) &&
         (_text[_to - 1] == '\r') )
    {
        --_to;
    }

    // no room for the line
    if (*_n + (_to - _from) + 1u > _capacity)
    {
        return -1;
    }

    memcpy(_line + *_n,
           _text + _from,
           _to - _from);
    *_n += _to - _from;

    return 0;
}

/**
 * @brief Where the text of a line, _from to _to, ends: at a # after white space
 *        and outside quotes, which begins a comment that runs to the line's
 *        end, with the white space before it dropped; or at _to.
 *
 * @note *_state carries what the construction's lines before it left:
 *       D_INTERNAL_DESC_IN_QUOTE, a quote open; D_INTERNAL_DESC_IN_MEANING, its
 *       "=>" passed, after which a backslash in a quote takes the character
 *       after it, as a term's text does. A pattern's quoted word has no
 *       escapes.
 *
 * @param[in]     _text   the text.
 * @param[in]     _from   where the line starts.
 * @param[in]     _to     where it ends.
 * @param[in,out] _state  what the lines before it left.
 * @return where its text ends.
 */
static size_t
d_internal_desc_uncomment(
    const char* _text,
    size_t      _from,
    size_t      _to,
    unsigned*   _state
)
{
    // each byte: quotes, the meaning's start, and a comment
    for (size_t i = _from; i < _to; ++i)
    {
        if (*_state & D_INTERNAL_DESC_IN_QUOTE)
        {
            if ( (_text[i] == '\\')  &&
                 (i + 1u < _to)      &&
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
        else if ( (_text[i] == '=')  &&
                  (i + 1u < _to)     &&
                  (_text[i + 1] == '>') )
        {
            *_state |= D_INTERNAL_DESC_IN_MEANING;
        }
        else if ( (_text[i] == '#')  &&
                  (i > _from)        &&
                  ((_text[i - 1] == ' ') ||
                   (_text[i - 1] == '\t')) )
        {
            // the spaces before the comment
            while ( (i > _from) &&
                    ((_text[i - 1] == ' ') ||
                     (_text[i - 1] == '\t')) )
            {
                --i;
            }

            return i;
        }
    }

    return _to;
}

/**
 * @brief A logical line at _at: the line, and, if it is a construction, each
 *        line after it that begins with a space or a tab, joined to it by one
 *        space (a blank one or a comment skipped). A comment or a blank line
 *        carries nothing on, and each line's comment after its text is dropped
 *        (d_internal_desc_uncomment).
 *
 * @param[in]  _text      the text.
 * @param[in]  _size      its size in bytes.
 * @param[in]  _at        where the line starts.
 * @param[out] _line      the logical line.
 * @param[in]  _capacity  its size in bytes.
 * @param[out] _n         its length; 0 when it is longer than _capacity.
 * @param[out] _kind      what it is, D_INTERNAL_DESC_LINE_*.
 * @param[out] _lines     how many lines it took.
 * @return where the next logical line begins.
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
    size_t   end = 0u;
    size_t   next = 0u;
    size_t   first = 0u;
    unsigned state = 0u;

    // the line's end
    for (end = _at;
         ( (end < _size) &&
           (_text[end] != '\n') );
         ++end)
    {
    }

    // the spaces before its first word
    for (first = _at;
         ( (first < end) &&
           ((_text[first] == ' ')   ||
            (_text[first] == '\t')  ||
            (_text[first] == '\r')) );
         ++first)
    {
    }

    *_n     = 0;
    *_lines = 1;
    *_kind  = ( (first == end) ||
                (_text[first] == '#') )
                  ? D_INTERNAL_DESC_LINE_NONE
                  : (first != _at) ? D_INTERNAL_DESC_LINE_ORPHAN
                                   : D_INTERNAL_DESC_LINE_SAYS;
    int fits = (d_internal_desc_copy_line(_text,
                                          _at,
                                          d_internal_desc_uncomment(_text,
                                                                    _at,
                                                                    end,
                                                                    &state),
                                          _line,
                                          _n,
                                          _capacity) == 0);

    // a construction's line goes on into each indented line
    while ( (*_kind == D_INTERNAL_DESC_LINE_SAYS)  &&
            (end + 1u < _size)                     &&
            ((_text[end + 1] == ' ') ||
             (_text[end + 1] == '\t')) )
    {
        // the next line's end
        for (next = end + 1u;
             ( (next < _size) &&
               (_text[next] != '\n') );
             ++next)
        {
        }

        // the spaces before its first word
        for (first = end + 1u;
             ( (first < next) &&
               ((_text[first] == ' ')   ||
                (_text[first] == '\t')  ||
                (_text[first] == '\r')) );
             ++first)
        {
        }

        // one with words: joined with a space, if it fits
        if ( (first < next)         &&
             (_text[first] != '#')  &&
             (fits) )
        {
            _line[(*_n)++] = ' ';
            fits = (d_internal_desc_copy_line(_text,
                                              first,
                                              d_internal_desc_uncomment(_text,
                                                                        first,
                                                                        next,
                                                                        &state),
                                              _line,
                                              _n,
                                              _capacity) == 0);
        }

        ++*_lines;
        end = next;
    }

    // too long for the buffer
    if (!fits)
    {
        *_n = 0;
    }

    return end + 1u;
}

/**
 * @brief Whether a line's first word is _word, alone or followed by white
 *        space: a line of the word alone is that kind of line, and its reader
 *        says what it lacks.
 *
 * @param[in] _line  the line.
 * @param[in] _size  its size in bytes.
 * @param[in] _word  the word.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_led(
    const char* _line,
    size_t      _size,
    const char* _word
)
{
    size_t n = strlen(_word);

    return ( (_size >= n)      &&
             (memcmp(_line,
                     _word,
                     n) == 0)  &&
             ( (_size == n)       ||
               (_line[n] == ' ')  ||
               (_line[n] == '\t') ) );
}

/**
 * @brief The slots a fold's meaning names, a bit each, and whether it splices
 *        a slot only as a list's last item.
 *
 * @param[in]  _t      the meaning.
 * @param[out] _slots  its slots' bits, added to.
 * @return 0, or -1 for a splice before a list's last item.
 */
static int
d_internal_desc_fold_slots(
    const struct dj_desc_term* _t,
    uint32_t*                  _slots
)
{
    // a slot: its bit
    if (_t->kind == D_DESC_TERM_SLOT)
    {
        *_slots |= (uint32_t)(1u << _t->symbol);

        return 0;
    }

    // each item of a list, a splice last alone
    for (size_t i = 0;
         ( (_t->kind == D_DESC_TERM_LIST) &&
           (i < _t->count) );
         ++i)
    {
        const struct dj_desc_term* item = _t->items[i];

        // a splice before the last item, or a part with one
        if ( ( (item->kind == D_DESC_TERM_SLOT)                 &&
               ((item->flags & D_DESC_TERM_FLAG_SPLICE) != 0u)  &&
               (i + 1u != _t->count) ) ||
             (d_internal_desc_fold_slots(item,
                                         _slots) != 0) )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Where a run of bytes is in a line, from a place on.
 *
 * @param[in] _line  the line.
 * @param[in] _size  its size in bytes.
 * @param[in] _from  where to look from.
 * @param[in] _run   the run, terminated.
 * @return its place, or _size where it is not there.
 */
static size_t
d_internal_desc_fold_find(
    const char* _line,
    size_t      _size,
    size_t      _from,
    const char* _run
)
{
    const size_t n = strlen(_run);

    // each place it could start
    for (size_t at = _from; at + n <= _size; ++at)
    {
        // found
        if (memcmp(_line + at,
                   _run,
                   n) == 0)
        {
            return at;
        }
    }

    return _size;
}

/**
 * @brief A class a fold's slot names, "{noun.kind}" (DS145 C): a lexicon
 *        category, then, after a dot, a flag's name or a domain, or nothing.
 *
 * @param[in] _class  the class, its braces left out.
 * @param[in] _size   its size in bytes.
 * @return 1 when it is one, else 0.
 */
static int
d_internal_desc_fold_class_ok(
    const char* _class,
    size_t      _size
)
{
    const char*  dot = (const char*)memchr(_class,
                                           '.',
                                           _size);
    const size_t cat = (dot != NULL) ? (size_t)(dot - _class) : _size;

    return ( (d_desc_internal_category_find(_class,
                                            cat) != 0u) &&
             ( (dot == NULL) ||
               (cat + 1u < _size) ) );
}

/**
 * @brief A fold's variant with its slots' classes taken out, "$1:{noun.kind}"
 *        becoming "$1" (DS145 C), each class kept as a symbol for its slot.
 *
 * @param[in,out] _c         the compiling: the session's symbols.
 * @param[in]     _variant   the variant's text.
 * @param[in]     _size      its size in bytes.
 * @param[out]    _out       the text without them, D_CFG_DESC_LINE bytes.
 * @param[out]    _fold      the fold: its classes.
 * @return the text's size, or _size + 1 for a class that is none, or a slot
 *         with two.
 */
static size_t
d_internal_desc_fold_classes(
    struct dj_internal_desc_compile* _c,
    const char*                      _variant,
    size_t                           _size,
    char*                            _out,
    struct dj_desc_fold*             _fold
)
{
    size_t n = 0u;

    // each byte, a slot's class taken out
    for (size_t i = 0; i < _size; ++i)
    {
        unsigned slot = 0u;
        size_t   at   = i + 1u;

        _out[n++] = _variant[i];

        // a slot's number, after its $
        while ( (_variant[i] == '$')   &&
                (at < _size)           &&
                (_variant[at] >= '0')  &&
                (_variant[at] <= '9') )
        {
            slot = slot * 10u + (unsigned)(_variant[at++] - '0');
        }

        // no class after it
        if ( (slot == 0u)           ||
             (at + 2u >= _size)     ||
             (_variant[at] != ':')  ||
             (_variant[at + 1u] != '{') )
        {
            continue;
        }

        const char* close = (const char*)memchr(_variant + at + 2u,
                                                '}',
                                                _size - at - 2u);
        const size_t length = (close != NULL)
                                  ? (size_t)(close - _variant) - at - 2u
                                  : 0u;

        // a class that is none, a slot past the slots, or one with two
        if ( (close == NULL)                    ||
             (slot > D_CFG_DESC_SLOTS)          ||
             (_fold->classes[slot - 1u] != 0u)  ||
             (!d_internal_desc_fold_class_ok(_variant + at + 2u,
                                             length)) )
        {
            return _size + 1u;
        }

        _fold->classes[slot - 1u] = d_desc_symbol(_c->session,
                                                  _variant + at + 2u,
                                                  length);

        // the slot's number, then past its class
        memcpy(_out + n,
               _variant + i + 1u,
               at - i - 1u);
        n += at - i - 1u;
        i  = (size_t)(close - _variant);
    }

    return n;
}

/**
 * @brief A fold line's two meanings read into the session's keep: the
 *        variant, and the fact, which names no slot the variant does not and
 *        splices a slot only last in a list, as the variant does.
 *
 * @param[in,out] _c        the compiling.
 * @param[in]     _variant  the variant's text.
 * @param[in]     _vsize    its size in bytes.
 * @param[in]     _fact     the fact's text.
 * @param[in]     _fsize    its size in bytes.
 * @param[out]    _fold     the fold: its two meanings.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_fold_terms(
    struct dj_internal_desc_compile* _c,
    const char*                      _variant,
    size_t                           _vsize,
    const char*                      _fact,
    size_t                           _fsize,
    struct dj_desc_fold*             _fold
)
{
    uint32_t     vslots = 0u;
    uint32_t     fslots = 0u;
    char         plain[D_CFG_DESC_LINE];  // filled before it is read
    const size_t size   = d_internal_desc_fold_classes(_c,
                                                       _variant,
                                                       _vsize,
                                                       plain,
                                                       _fold);

    _fold->variant = (size <= _vsize)
                         ? d_desc_internal_term_parse(_c->session,
                                                      &_c->session->keep,
                                                      plain,
                                                      size,
                                                      1)
                         : NULL;
    _fold->fact    = d_desc_internal_term_parse(_c->session,
                                                &_c->session->keep,
                                                _fact,
                                                _fsize,
                                                1);

    // a meaning that does not read, or slots out of place
    if ( (_fold->variant == NULL)                    ||
         (_fold->fact == NULL)                       ||
         (d_internal_desc_fold_slots(_fold->variant,
                                     &vslots) != 0)  ||
         (d_internal_desc_fold_slots(_fold->fact,
                                     &fslots) != 0)  ||
         ((fslots & ~vslots) != 0u) )
    {
        d_internal_desc_refuse(_c,
                               "a fold is VARIANT => FACT, two meanings, the "
                               "fact naming the variant's slots alone, a "
                               "splice last in its list, a slot's class "
                               "{category} or {category.flag-or-domain}",
                               _variant,
                               _vsize);

        return -1;
    }

    return 0;
}

/**
 * @brief Where a fold line says it applies, after its name (DS146 A): "at
 *        top", "under HEAD", or nothing, every depth; the name's end set
 *        before it.
 *
 * @param[in,out] _c      the compiling.
 * @param[in]     _line   the line.
 * @param[in]     _start  where its name starts.
 * @param[in,out] _end    where its name ends: at the colon, then before
 *                        "at" or "under".
 * @param[out]    _fold   the fold: its scope and its head.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_fold_scope(
    struct dj_internal_desc_compile* _c,
    const char*                      _line,
    size_t                           _start,
    size_t*                          _end,
    struct dj_desc_fold*             _fold
)
{
    size_t name = _start;

    _fold->scope = D_DESC_FOLD_EVERYWHERE;
    _fold->under = 0u;

    // the name: up to a space
    while ( (name < *_end) &&
            (_line[name] != ' ') )
    {
        ++name;
    }

    const char*  rest = _line + name;
    const size_t left = *_end - name;

    // "at top"
    if ( (left == 7u) &&
         (memcmp(rest,
                 " at top",
                 7u) == 0) )
    {
        _fold->scope = D_DESC_FOLD_TOP;
        *_end        = name;
    }
    // "under HEAD"
    else if ( (left > 7u)        &&
              (memcmp(rest,
                      " under ",
                      7u) == 0)  &&
              (memchr(rest + 7u,
                      ' ',
                      left - 7u) == NULL) )
    {
        _fold->scope = D_DESC_FOLD_UNDER;
        _fold->under = d_desc_symbol(_c->session,
                                     rest + 7u,
                                     left - 7u);
        *_end        = name;
    }
    // anything else after the name
    else if (left != 0u)
    {
        d_internal_desc_refuse(_c,
                               "a fold's name is one word, then \"at top\" "
                               "or \"under HEAD\" or nothing",
                               _line,
                               *_end);

        return -1;
    }

    return 0;
}

/**
 * @brief A fold line, "fold NAME : VARIANT => FACT" (DS137 C): a meaning that
 *        says a fact another way, and the fact's one meaning, made of what
 *        the variant's slots bind; a pack's named after the pack, as its
 *        constructions are. "fold NAME at top : ..." folds a statement's
 *        clause alone, and "fold NAME under HEAD : ..." only within a term
 *        headed HEAD (DS146 A).
 *
 * @param[in,out] _c     the compiling: the grammar's folds.
 * @param[in]     _line  the line.
 * @param[in]     _size  its size in bytes.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_fold(
    struct dj_internal_desc_compile* _c,
    const char*                      _line,
    size_t                           _size
)
{
    struct dj_desc_grammar* g     = &_c->session->grammar;
    const size_t            colon = d_internal_desc_fold_find(_line,
                                                              _size,
                                                              4u,
                                                              " : ");
    const size_t            arrow = d_internal_desc_fold_find(_line,
                                                              _size,
                                                              colon + 3u,
                                                              " => ");
    size_t                  start = 4u;
    size_t                  end   = colon;
    char                    named[128];  // filled before it is read
    struct dj_desc_fold     fold;

    memset(&fold,
           0,
           sizeof(fold));

    // the name, after "fold" and its spaces
    while ( (start < colon) &&
            (_line[start] == ' ') )
    {
        ++start;
    }

    // no name, no " : " or no " => "
    if ( (start >= colon) ||
         (arrow >= _size) )
    {
        d_internal_desc_refuse(_c,
                               "a fold line is fold NAME : VARIANT => FACT",
                               _line,
                               _size);

        return -1;
    }

    // where it applies, then its meanings
    if ( (d_internal_desc_fold_scope(_c,
                                     _line,
                                     start,
                                     &end,
                                     &fold) != 0) ||
         (d_internal_desc_fold_terms(_c,
                                     _line + colon + 3u,
                                     arrow - colon - 3u,
                                     _line + arrow + 4u,
                                     _size - arrow - 4u,
                                     &fold) != 0) )
    {
        return -1;
    }

    (void)snprintf(named,
                   sizeof(named),
                   "%s%s%.*s",
                   (_c->scope != NULL) ? _c->scope->prefix : "",
                   (_c->scope != NULL) ? ":" : "",
                   (int)(end - start),
                   _line + start);
    fold.name = d_desc_symbol(_c->session,
                              named,
                              strlen(named));

    // room for it
    if (g->fold_count == g->fold_capacity)
    {
        const size_t capacity = (g->fold_capacity == 0u)
                                    ? 16u : g->fold_capacity * 2u;
        struct dj_desc_fold* grown =
            (struct dj_desc_fold*)realloc(g->folds,
                                          sizeof(*grown) * capacity);

        // no memory for the fold
        if (grown == NULL)
        {
            _c->failed = 1;

            return -1;
        }

        g->folds         = grown;
        g->fold_capacity = capacity;
    }

    g->folds[g->fold_count++] = fold;

    return 0;
}

/**
 * @brief The session's grammar as it was before a text that failed: its counts
 *        and its open bits put back; what the text added past them is left, and
 *        written over.
 *
 * @param[in,out] _g    the grammar.
 * @param[in]     _was  the grammar as it was.
 */
static void
d_internal_desc_grammar_back(
    struct dj_desc_grammar*       _g,
    const struct dj_desc_grammar* _was
)
{
    _g->count             = _was->count;
    _g->elem_count        = _was->elem_count;
    _g->expect_count      = _was->expect_count;
    _g->expect_word_count = _was->expect_word_count;
    _g->category_count    = _was->category_count;
    _g->open              = _was->open;
    _g->adjunct_count     = _was->adjunct_count;
    _g->fold_count        = _was->fold_count;

    return;
}

/**
 * @brief One logical line of a grammar's text: refused when it begins with
 *        white space and carries on no construction, or is longer than
 *        D_CFG_DESC_LINE; else an expect line, an open line, an adjunct
 *        line, a fold line, or a construction.
 *
 * @param[in,out] _c       the compiling.
 * @param[in]     _text    the text, for why.
 * @param[in,out] _line    the line; its spaces at the end are cut off.
 * @param[in]     _n       its size in bytes.
 * @param[in]     _kind    what d_internal_desc_logical found it to be.
 * @param[in]     _number  the number of its first line in the text.
 * @return 0, or 1 once refused.
 */
static int
d_internal_desc_grammar_line(
    struct dj_internal_desc_compile* _c,
    const char*                      _text,
    char*                            _line,
    size_t                           _n,
    int                              _kind,
    int                              _number
)
{
    size_t   first = 0u;
    size_t   n = _n;

    // an indented line with nothing before it
    if (_kind == D_INTERNAL_DESC_LINE_ORPHAN)
    {
        d_internal_desc_refuse(_c,
                               "a line that begins with white space "
                               "carries on no construction",
                               _line,
                               n);

        return 1;
    }

    // an empty line, or a comment
    if (_kind != D_INTERNAL_DESC_LINE_SAYS)
    {
        return 0;
    }

    // a line too long
    if (n == 0u)
    {
        d_internal_desc_refuse(_c,
                               "a line longer than a line may be "
                               "(D_CFG_DESC_LINE), its carried lines joined",
                               _text,
                               0u);

        return 1;
    }

    // the spaces before
    for (first = 0;
         ( (first < n) &&
           (_line[first] == ' ') );
         ++first)
    {
    }

    // and after
    while ( (n > first) &&
            (_line[n - 1] == ' ') )
    {
        --n;
    }

    // an expect line
    if (d_internal_desc_led(_line + first,
                            n - first,
                            "expect"))
    {
        return (d_internal_desc_expect(_c,
                                       _line + first,
                                       n - first,
                                       _number) != 0);
    }

    // an open line
    if (d_internal_desc_led(_line + first,
                            n - first,
                            "open"))
    {
        return (d_internal_desc_open(_c,
                                     _line + first,
                                     n - first) != 0);
    }

    // an adjunct line
    if (d_internal_desc_led(_line + first,
                            n - first,
                            "adjunct"))
    {
        return (d_internal_desc_adjunct(_c,
                                        _line + first,
                                        n - first) != 0);
    }

    // a fold line (DS137 C)
    if (d_internal_desc_led(_line + first,
                            n - first,
                            "fold"))
    {
        return (d_internal_desc_fold(_c,
                                     _line + first,
                                     n - first) != 0);
    }

    return (d_internal_desc_construction(_c,
                                         _line + first,
                                         n - first) != 0);
}

/*
d_desc_internal_grammar_scoped
  Logical line by logical line (d_internal_desc_grammar_line): an expect line,
an open line, or a construction; a line that begins with white space carries on
none, and one longer than D_CFG_DESC_LINE is refused. Then the categories that
read no words and left recursion are checked. A text refused leaves the grammar
as it was, and answers the line it was refused at, or -1.
*/
int
d_desc_internal_grammar_scoped(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    const struct dj_desc_scope* _scope,
    char*                       _why,
    size_t                      _why_capacity
)
{
    struct dj_internal_desc_compile   c = { 0 };
    size_t                            at = 0;
    size_t                            n = 0u;
    char                              line[D_CFG_DESC_LINE] = { 0 };
    int                               number = 0;
    int                               lines = 0;
    int                               kind = 0;
    int                               bad = 0;

    // a session and a text
    if ( (_session == NULL) ||
         (_text == NULL) )
    {
        return -1;
    }

    c.session      = _session;
    c.why          = _why;
    c.why_capacity = _why_capacity;
    c.failed       = 0;
    c.scope        = _scope;
    ++_session->grammar.texts;
    struct dj_desc_grammar was = _session->grammar;

    // an empty reason first
    if ( (_why != NULL) &&
         (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    // each logical line, until one is refused
    while ( (at < _size) &&
            (!bad) )
    {
        at      = d_internal_desc_logical(_text,
                                          _size,
                                          at,
                                          line,
                                          sizeof(line) - 1u,
                                          &n,
                                          &kind,
                                          &lines);
        number += lines;
        bad     = d_internal_desc_grammar_line(&c,
                                               _text,
                                               line,
                                               n,
                                               kind,
                                               number - lines + 1);
        number -= bad ? (lines - 1) : 0;
    }

    // a line refused, or a left recursion refused: the grammar as it was
    if ( (bad) ||
         (d_internal_desc_left(&c) != 0) )
    {
        d_internal_desc_grammar_back(&_session->grammar,
                                     &was);

        return (number != 0) ? number : -1;
    }

    return 0;
}


//==============================================================================
// 7.  THE INDEX
//==============================================================================

/**
 * @brief Where a name is looked for first in the table of names.
 *
 * @param[in] _name  the name, a symbol.
 * @param[in] _size  the table's entries, a power of 2.
 * @return the entry.
 */
static size_t
d_internal_desc_named_slot(
    uint32_t _name,
    size_t   _size
)
{
    // Knuth's multiplier, its high bits folded onto the low ones kept
    const uint32_t mixed = _name * 2654435761u;

    return (size_t)(mixed ^ (mixed >> 16)) & (_size - 1u);
}

/**
 * @brief The table of names filled: each construction at its name's entry or
 *        the next free one; of several of one name, the first.
 *
 * @param[in,out] _g  the grammar: its table, every entry 0, and no fuller than
 *                    half.
 */
static void
d_internal_desc_index_names(
    struct dj_desc_grammar* _g
)
{
    // each construction
    for (size_t i = 0; i < _g->count; ++i)
    {
        size_t at = d_internal_desc_named_slot(_g->constructions[i].name,
                                               _g->named_size);

        // past the entries of other names
        while ( (_g->named[at] != 0u) &&
                (_g->constructions[_g->named[at] - 1u].name !=
                 _g->constructions[i].name) )
        {
            at = (at + 1u) & (_g->named_size - 1u);
        }

        // the first of its name
        if (_g->named[at] == 0u)
        {
            _g->named[at] = (uint32_t)i + 1u;
        }
    }

    return;
}

/**
 * @brief The lines filled: each category's constructions that write, those with
 *        the more of their meaning fixed first, then by rank, then as the
 *        grammar has them.
 *
 * @param[in,out] _g  the grammar: its lines have room for each construction.
 */
static void
d_internal_desc_index_lines(
    struct dj_desc_grammar* _g
)
{
    uint32_t used = 0u;

    // each category a grammar may have
    for (size_t category = 0; category < D_DESC_CATEGORIES_MOST; ++category)
    {
        const uint32_t first = used;

        _g->line_first[category] = first;

        // each construction of it that writes, moved back to its place
        for (size_t i = 0; i < _g->count; ++i)
        {
            const struct dj_desc_construction* const x =
                &_g->constructions[i];
            uint32_t                                 k = used;

            // another category's, or a reader's
            if ( (x->category != category) ||
                 (x->use == D_DESC_USE_READ) )
            {
                continue;
            }

            // past those it goes before
            for (; k > first; --k)
            {
                const struct dj_desc_construction* const before =
                    &_g->constructions[_g->lines[k - 1u]];

                // one it goes after
                if ( (before->fixed > x->fixed) ||
                     ( (before->fixed == x->fixed) &&
                       (before->rank <= x->rank) ) )
                {
                    break;
                }

                _g->lines[k] = _g->lines[k - 1u];
            }

            _g->lines[k] = (uint16_t)i;
            ++used;
        }
    }

    _g->line_first[D_DESC_CATEGORIES_MOST] = used;

    return;
}

/*
d_desc_internal_grammar_index
  Kept by the set's digest, as the parsers are: a set that changes is indexed
again at its next use.
*/
int
d_desc_internal_grammar_index(
    struct dj_desc* _session
)
{
    struct dj_desc_grammar* const g      = &_session->grammar;
    const uint64_t                digest = d_desc_internal_grammar_digest(
                                               _session);
    size_t                        size   = 64u;

    // made already
    if (g->indexed == digest)
    {
        return 0;
    }

    // the names' table no fuller than half
    while (size < g->count * 2u)
    {
        size *= 2u;
    }

    free(g->named);
    free(g->lines);
    g->named      = (uint32_t*)malloc(size * sizeof(*g->named));
    g->lines      = (uint16_t*)malloc((g->count + 1u) * sizeof(*g->lines));
    g->named_size = size;
    g->indexed    = 0u;

    // no memory: none
    if ( (g->named == NULL) ||
         (g->lines == NULL) )
    {
        free(g->named);
        free(g->lines);
        g->named = NULL;
        g->lines = NULL;

        return -1;
    }

    memset(g->named,
           0,
           size * sizeof(*g->named));
    d_internal_desc_index_names(g);
    d_internal_desc_index_lines(g);
    g->indexed = digest;

    return 0;
}

/*
d_desc_internal_grammar_named
  Through the table; with none, through the constructions.
*/
size_t
d_desc_internal_grammar_named(
    const struct dj_desc_grammar* _g,
    uint32_t                      _name
)
{
    // through the table, where there is one
    if (_g->named != NULL)
    {
        size_t at = d_internal_desc_named_slot(_name,
                                               _g->named_size);

        // past the entries of other names, to its own or a free one
        while ( (_g->named[at] != 0u) &&
                (_g->constructions[_g->named[at] - 1u].name != _name) )
        {
            at = (at + 1u) & (_g->named_size - 1u);
        }

        return (_g->named[at] != 0u) ? (size_t)_g->named[at] - 1u
                                     : _g->count;
    }

    // each construction, for the one named
    for (size_t i = 0; i < _g->count; ++i)
    {
        if (_g->constructions[i].name == _name)
        {
            return i;
        }
    }

    return _g->count;
}
