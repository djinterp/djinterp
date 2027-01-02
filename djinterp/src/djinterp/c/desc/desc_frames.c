/*******************************************************************************
* djinterp [desc]                                                  desc_frames.c
*
*   desc's verb frames (DS26 A; L31 B, L32 B, L59 B): a verb's frame= fields
* read, a construction planned for them when its grammar is compiled, and a
* clause held to them as it is read. A frame says what its verb takes besides
* its subject - an object, a "that" clause, "to" and a verb, a name as, an
* adjective after its object (DS207 A), another verb's -ing form (DS206 A) -
* and the phrases it takes, each a preposition and the role it marks. A clause
* of a verb with frames reads only as one of them lets: what it takes is the
* frame's, each phrase is in its frame's role ("push 5 on the stack": (onto
* stack)), and a phrase the frame does not list is an adjunct, one any verb may
* take (DS27 A; the grammar's adjunct lines), at its line's cost, or the clause
* is not read so: the phrase is read with the noun before it, where there is
* one; but not a phrase its verb's refuses= names (DS37 A). A passive clause
* takes a passive line's phrase first, its agent, at that line's cost (DS32 A),
* whatever its verb refuses. A relative clause's verb takes only its frame's
* phrases, no adjunct (L32 B), each read by a PP slot, so that an adverb after
* it is the outer clause's. A verb with no frame reads as it did, but takes no
* phrase in a relative clause (L32 A, until its frames come). A mark with "+"
* lets what it marks be said first, as an object ("give me the box", DS97 A), in
* the mark's role: "to>to+", or "for>for+", "get me a number", (for (pronoun I))
* (DS117 A), written back as said where it is a pronoun; and a preposition alone
* after the object, a particle ("take the top off"), is read only by a mark in
* its own role ("off>off"); neither is ever an adjunct, nor read for a verb with
* no frames.
* Frames are a lexicon line's: a word a lexicon's source gives
* takes none and hides none, so the session keeps each lookup of a word as a
* verb or a preposition while its layers stay as they were.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_frames.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"  // the engine
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memchr, memcmp, memcpy, memset, strchr, strcmp,
                     // strlen
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                       // uint32_t, uint64_t


//==============================================================================
// 1.  A FRAME'S TEXT
//==============================================================================

// D_INTERNAL_DESC_FRAME_TAKES
//   constant: how many complements a frame may name.
#define D_INTERNAL_DESC_FRAME_TAKES 6u

// dj_internal_desc_frame_takes
//   constant: the complements a frame names, by their bits' order
// (D_DESC_FRAME_OBJ to D_DESC_FRAME_ING).
static const char* const
dj_internal_desc_frame_takes[D_INTERNAL_DESC_FRAME_TAKES] =
{
    "obj", "that", "to", "as", "comp", "ing"
};

/**
 * @brief Whether a byte may be in a frame's word, a preposition or a role: a
 *        small letter, a hyphen, or a byte of a character past ASCII.
 *
 * @param[in] _c  the byte.
 * @return 1 when it may, else 0.
 */
static int
d_internal_desc_frame_char(
    unsigned char _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             (_c == '-')      ||
             (_c >= 0x80u) );
}

/**
 * @brief A frame's word: at least one byte, every one a word's.
 *
 * @param[in] _text  the word.
 * @param[in] _size  its size in bytes.
 * @return 1 when it is one, else 0.
 */
static int
d_internal_desc_frame_word(
    const char* _text,
    size_t      _size
)
{
    // a word of a frame is 1 to 255 bytes
    if ( (_size == 0u) ||
         (_size > 255u) )
    {
        return 0;
    }

    // each byte must be one a frame's word may hold
    for (size_t i = 0; i < _size; ++i)
    {
        if (!d_internal_desc_frame_char((unsigned char)_text[i]))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief A frame's complement by its name: its bit, or 0 for no complement.
 *
 * @param[in] _text  the name.
 * @param[in] _size  its size in bytes.
 * @return D_DESC_FRAME_OBJ to D_DESC_FRAME_ING, or 0.
 */
static unsigned
d_internal_desc_frame_take(
    const char* _text,
    size_t      _size
)
{
    // the takes, obj, iobj and the rest, each a bit
    for (unsigned k = 0; k < D_INTERNAL_DESC_FRAME_TAKES; ++k)
    {
        if ( (strlen(dj_internal_desc_frame_takes[k]) == _size) &&
             (memcmp(dj_internal_desc_frame_takes[k],
                     _text,
                     _size) == 0) )
        {
            return 1u << k;
        }
    }

    return 0u;
}

/**
 * @brief One item of a frame into it: a complement, with "?" when it may be
 *        left out, or a phrase, PREPOSITION>ROLE, with "!" when the clause
 *        must have it (DS79 A) and "+" when what it marks may be said first,
 *        as an object (DS97 A: "to>to+", give me the box), in either order.
 *
 * @param[in]     _text   the item.
 * @param[in]     _size   its size in bytes.
 * @param[in,out] _frame  the frame so far.
 * @return 0, or -1 when it is no item, or one the frame has already.
 */
static int
d_internal_desc_frame_item(
    const char*           _text,
    size_t                _size,
    struct dj_desc_frame* _frame
)
{
    const char* arrow = (const char*)memchr(_text,
                                            '>',
                                            _size);

    // no arrow: a take, obj or obj? when optional
    if (arrow == NULL)
    {
        const int      optional = ( (_size > 1u) &&
                                    (_text[_size - 1u] == '?') );
        const unsigned take     = d_internal_desc_frame_take(_text,
                                                             _size -
                                                             (optional ? 1u
                                                                       : 0u));

        // a take not known, or one the frame has already, is refused
        if ( (take == 0u) ||
             ((_frame->need | _frame->may) & take) )
        {
            return -1;
        }

        // an optional take may be there; any other must
        if (optional)
        {
            _frame->may |= (uint8_t)take;
        }
        else
        {
            _frame->need |= (uint8_t)take;
        }

        return 0;
    }

    const size_t marker = (size_t)(arrow - _text);
    size_t       end    = _size;
    int          needed = 0;
    int          dative = 0;

    // "!" and "+" after the role, each once, in either order
    while ( (end > marker + 1u) &&
            ( ( (_text[end - 1u] == '!') &&
                (!needed) ) ||
              ( (_text[end - 1u] == '+') &&
                (!dative) ) ) )
    {
        needed |= (_text[end - 1u] == '!');
        dative |= (_text[end - 1u] == '+');
        --end;
    }

    const size_t role   = end - marker - 1u;

    // a marker>role item, "!" after it where the clause must have it: room
    // for it, and both its words well made
    if ( (_frame->count >= D_DESC_FRAME_MARKS)  ||
         (!d_internal_desc_frame_word(_text,
                                      marker))  ||
         (!d_internal_desc_frame_word(arrow + 1,
                                      role)) )
    {
        return -1;
    }

    // a marker the frame has already is refused
    for (unsigned k = 0; k < _frame->count; ++k)
    {
        if ( (_frame->marks[k].marker_size == marker) &&
             (memcmp(_frame->marks[k].marker,
                     _text,
                     marker) == 0) )
        {
            return -1;
        }
    }

    struct dj_desc_frame_mark* m = &_frame->marks[_frame->count++];
    m->marker      = _text;
    m->marker_size = (uint8_t)marker;
    m->role        = arrow + 1;
    m->role_size   = (uint8_t)role;
    m->needed      = (uint8_t)(needed ? 1u : 0u);
    m->dative      = (uint8_t)(dative ? 1u : 0u);

    return 0;
}

/*
d_desc_internal_frame_read
  Item by item, as runs of anything but a space; an empty frame, or one of
spaces, takes nothing. A frame longer than D_DESC_FRAME_TEXT is refused. Only
what it needs and may take and its count are cleared first, not its marks:
none is read past the count, and a frame is read each time a verb is fitted.
*/
int
d_desc_internal_frame_read(
    const char*           _text,
    size_t                _size,
    struct dj_desc_frame* _frame
)
{
    size_t at = 0u;

    // a frame, a text where it has a size, and a size a frame may hold
    if ( (_frame == NULL)  ||
         ((_text == NULL) &&
          (_size != 0u))   ||
         (_size > D_DESC_FRAME_TEXT) )
    {
        return -1;
    }

    _frame->need  = 0u;
    _frame->may   = 0u;
    _frame->count = 0u;

    // each item between spaces
    while (at < _size)
    {
        // spaces between items are passed over
        if (_text[at] == ' ')
        {
            ++at;

            continue;
        }

        size_t end = at;

        while ( (end < _size) &&
                (_text[end] != ' ') )
        {
            ++end;
        }

        // an item that does not read: the frame does not
        if (d_internal_desc_frame_item(_text + at,
                                       end - at,
                                       _frame) != 0)
        {
            return -1;
        }

        at = end;
    }

    return 0;
}

/*
d_desc_internal_frame_phrases
  The items between spaces that hold a '>', counted without reading them.
*/
size_t
d_desc_internal_frame_phrases(
    const char* _text,
    size_t      _size
)
{
    size_t count = 0u;
    int    arrow = 0;

    // each byte: an item ends at a space, or at the text's end
    for (size_t at = 0u; at <= _size; ++at)
    {
        // an item's end: counted where it held an arrow
        if ( (at == _size) ||
             (_text[at] == ' ') )
        {
            count += (arrow != 0) ? 1u : 0u;
            arrow  = 0;
        }
        else
        {
            arrow |= (_text[at] == '>');
        }
    }

    return count;
}


//==============================================================================
// 2.  A CONSTRUCTION'S PLAN
//==============================================================================

/**
 * @brief Whether a term is a list whose head is the symbol given.
 *
 * @param[in] _term    the term.
 * @param[in] _symbol  the symbol.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_frames_headed(
    const struct dj_desc_term* _term,
    uint32_t                   _symbol
)
{
    return ( (_term != NULL)                                &&
             (_symbol != 0u)                                &&
             (_term->kind == D_DESC_TERM_LIST)              &&
             (_term->count >= 1u)                           &&
             (_term->items[0]->kind == D_DESC_TERM_SYMBOL)  &&
             (_term->items[0]->symbol == _symbol) );
}

/**
 * @brief Where a meaning says a clause of its own: the meaning itself, or one
 *        of its items before any it splices, since what a splice brings
 *        moves the items after it.
 *
 * @param[in] _meaning  the meaning.
 * @param[in] _clause   the symbol clause.
 * @return 1 for the meaning, 2 + i for its item i, or 0 for none.
 */
static unsigned
d_internal_desc_frames_where(
    const struct dj_desc_term* _meaning,
    uint32_t                   _clause
)
{
    // only a list holds a clause
    if ( (_meaning == NULL) ||
         (_meaning->kind != D_DESC_TERM_LIST) )
    {
        return 0u;
    }

    // the meaning is itself the clause
    if (d_internal_desc_frames_headed(_meaning,
                                      _clause))
    {
        return (_meaning->count >= 2u) ? 1u : 0u;
    }

    // or one of its items is
    for (size_t i = 1;
         ( (i < _meaning->count) &&
           (i + 2u < 0x80u) );
         ++i)
    {
        const struct dj_desc_term* item = _meaning->items[i];

        // a spliced slot hides where the clause is
        if ( (item->kind == D_DESC_TERM_SLOT) &&
             (item->flags & D_DESC_TERM_FLAG_SPLICE) )
        {
            return 0u;
        }

        if ( (d_internal_desc_frames_headed(item,
                                            _clause)) &&
             (item->count >= 2u) )
        {
            return (unsigned)(2u + i);
        }
    }

    return 0u;
}

/**
 * @brief Whether a clause's meaning has an item (HEAD VALUE), both symbols:
 *        (voice passive).
 *
 * @param[in,out] _session  the session: its symbols.
 * @param[in]     _clause   the clause's meaning.
 * @param[in]     _head     the item's head.
 * @param[in]     _value    its value.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_frames_said(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    const char*                _head,
    const char*                _value
)
{
    const uint32_t head  = d_desc_symbol(_session,
                                         _head,
                                         strlen(_head));
    const uint32_t value = d_desc_symbol(_session,
                                         _value,
                                         strlen(_value));

    // each of the clause's items, for a part headed by the role
    for (size_t i = 0; i < _clause->count; ++i)
    {
        const struct dj_desc_term* item = _clause->items[i];

        if ( (item->kind == D_DESC_TERM_LIST)              &&
             (item->count == 2u)                           &&
             (item->items[0]->kind == D_DESC_TERM_SYMBOL)  &&
             (item->items[0]->symbol == head)              &&
             (item->items[1]->kind == D_DESC_TERM_SYMBOL)  &&
             (item->items[1]->symbol == value) )
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_internal_frames_plan
  The clause's place (d_internal_desc_frames_where), marked relative under
(rel ...) where a slot reads its verb, and passive where the clause says
(voice passive); and each slot element that takes the category ARG, PP or DAT,
by its slot, among the first 16, a DAT's a dative too (DS97 A).
*/
void
d_desc_internal_frames_plan(
    struct dj_desc*              _session,
    struct dj_desc_construction* _x
)
{
    const struct dj_desc_grammar* g = &_session->grammar;
    const uint32_t                clause = d_desc_symbol(_session,
                                                         "clause",
                                                         6u);
    const uint32_t                rel    = d_desc_symbol(_session,
                                                         "rel",
                                                         3u);
    const uint32_t                arg    = d_desc_symbol(_session,
                                                         "ARG",
                                                         3u);
    const uint32_t                pp     = d_desc_symbol(_session,
                                                         "PP",
                                                         2u);
    const uint32_t                dat    = d_desc_symbol(_session,
                                                         "DAT",
                                                         3u);
    const unsigned                found  =
        d_internal_desc_frames_where(_x->meaning,
                                     clause);
    const unsigned                where  = (found <= D_DESC_CLAUSE_WHERE)
                                           ? found : 0u;

    _x->clause  = (uint8_t)where;
    _x->phrases = 0u;
    _x->datives = 0u;
    _x->takes   = 0u;

    // a construction that makes no clause has no plan
    if (where == 0u)
    {
        return;
    }

    const struct dj_desc_term* said = (where == 1u)
        ? _x->meaning : _x->meaning->items[where - 2u];

    // a relative clause whose verb a slot reads; be's are the grammar's own
    if ( (d_internal_desc_frames_headed(_x->meaning,
                                        rel)) &&
         (said->items[1]->kind == D_DESC_TERM_SLOT) )
    {
        _x->clause |= (uint8_t)D_DESC_CLAUSE_RELATIVE;
    }

    // a passive's: (voice passive) among its items (DS32 A)
    if (d_internal_desc_frames_said(_session,
                                    said,
                                    "voice",
                                    "passive"))
    {
        _x->clause |= (uint8_t)D_DESC_CLAUSE_PASSIVE;
    }

    // the elements in the clause's span: each slot of a category its phrases
    for (size_t i = _x->lo; i < _x->hi; ++i)
    {
        const struct dj_desc_elem* e = &g->elems[i];
        const unsigned             category = e->take & 0xFFu;

        if ( ( (e->type == D_DESC_ELEM_SLOT) ||
               (e->type == D_DESC_ELEM_MANY) )     &&
             (e->take & D_DESC_TAKE_CATEGORY)      &&
             (category < g->category_count)        &&
             ( (g->categories[category] == arg)  ||
               (g->categories[category] == pp)   ||
               (g->categories[category] == dat) )  &&
             (e->slot < 16u) )
        {
            _x->phrases |= (uint16_t)(1u << e->slot);
            _x->datives |= (uint16_t)( (g->categories[category] == dat)
                                       ? (1u << e->slot) : 0u );
        }

        // a slot of what the verb takes (DS196 A)
        if ( (e->mode & D_DESC_MODE_TO_OF) &&
             (e->slot < 16u) )
        {
            _x->takes |= (uint16_t)(1u << e->slot);
        }
    }

    return;
}


//==============================================================================
// 3.  A CLAUSE HELD TO ITS VERB'S FRAMES
//==============================================================================

// D_INTERNAL_DESC_CLAUSE_PHRASES
//   constant: the most phrases a clause held to frames may have,
// D_CFG_DESC_CLAUSE_PHRASES; one with more is not read so.
#define D_INTERNAL_DESC_CLAUSE_PHRASES ((unsigned)D_CFG_DESC_CLAUSE_PHRASES)

// dj_internal_desc_phrase
//   struct: a phrase of a clause a frame governs: where it is among the
// clause's items, its preposition, and the role and cost a frame gives it.
struct dj_internal_desc_phrase
{
    uint16_t      at;           // its item's index in the clause
    uint32_t      marker;       // its preposition's symbol
    const char*   head;         // its preposition, as text
    size_t        head_size;    // its size in bytes
    const char*   role;         // the role a frame gives it
    size_t        role_size;    // its size in bytes
    unsigned      cost;         // what that costs: an adjunct's, or 0
    uint8_t       bare;         // 1 for its preposition alone, a particle
                                // ("take the top off", DS97 A)
    uint8_t       dative;       // 1 where it was said first, as an object
                                // ("give me the box", DS97 A)
};

// dj_internal_desc_clause
//   struct: what a clause says that its verb's frames govern: the
// complements it has (D_DESC_FRAME_*) and its phrases.
struct dj_internal_desc_clause
{
    unsigned                         present;  // its complements
    unsigned                         count;    // how many phrases
    uint16_t                         to;       // its infinitive's index in the
                                               // clause, 0 for none
    int                              doing;    // 1 where that says what
                                               // English's -ing form does
    int                              relative; // a relative clause's
    int                              passive;  // a passive clause's
    int                              gapped;   // one with a gap (DS222 A)
    const char*                      refuses;  // its verb's refuses=, or
                                               // NULL (DS37 A)
    struct dj_internal_desc_phrase   phrases[D_INTERNAL_DESC_CLAUSE_PHRASES];
};

// D_INTERNAL_DESC_FRAMES_MIX
//   constant: what a layer stamp's value is multiplied by before the next part
// of a layer is mixed in: FNV-1a's prime, odd, so no part is lost.
#define D_INTERNAL_DESC_FRAMES_MIX 0x100000001B3ull

// D_INTERNAL_DESC_FRAMES_SPREAD
//   constant: what a word's address is multiplied by to pick its slot, its top
// bits taken: 2^64 over the golden ratio, odd, which spreads addresses a
// power of two apart.
#define D_INTERNAL_DESC_FRAMES_SPREAD 0x9E3779B97F4A7C15ull

/**
 * @brief The stamp of a session's layers: each lexicon's address and how many
 *        entries it has, live and in all, so that a lookup kept from before a
 *        layer changed is not taken for one of now.
 *
 * @note A lookup reads it, so it is mixed by multiplying, not hashed byte by
 *       byte; an address is copied into 64 bits, as wide as any target's.
 *
 * @param[in] _session  the session.
 * @return the stamp, never 0.
 */
static uint64_t
d_internal_desc_frames_stamp(
    const struct dj_desc* _session
)
{
    uint64_t stamp = (uint64_t)_session->layer_count;

    // each layer's address and counts, mixed into the stamp
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        const struct dj_desc_lexicon* layer = _session->layers[l];
        uint64_t                      at    = 0u;

        memcpy(&at,
               &layer,
               (sizeof(layer) < sizeof(at)) ? sizeof(layer) : sizeof(at));
        stamp = (stamp ^ at) * D_INTERNAL_DESC_FRAMES_MIX;
        stamp = (stamp ^ (uint64_t)layer->count) * D_INTERNAL_DESC_FRAMES_MIX;
        stamp = (stamp ^ (uint64_t)layer->live) * D_INTERNAL_DESC_FRAMES_MIX;
    }

    return (stamp == 0u) ? 1u : stamp;
}

/**
 * @brief The entry a lemma names in a category, the first of the session's
 *        layers' own entries, by lemma; else the first whose sense the lemma
 *        is (a verb's with frames), as a language whose words are not
 *        English's has (DS126). A frame is a lemma's, and a lexicon line's.
 *        Kept by the text's address while the layers stay as they were
 *        (d_internal_desc_frames_stamp).
 *
 * @param[in,out] _session   the session: the lookups it keeps.
 * @param[in]     _lemma     the lemma, as an entry or a symbol holds it.
 * @param[in]     _category  the category.
 * @return the entry, or NULL for none.
 */
static const struct dj_desc_entry*
d_internal_desc_frames_word(
    struct dj_desc* _session,
    const char*     _lemma,
    unsigned        _category
)
{
    const uint64_t stamp = d_internal_desc_frames_stamp(_session);

    // a layer changed: nothing kept holds
    if (stamp != _session->seen_stamp)
    {
        memset(_session->seen,
               0,
               sizeof(_session->seen));
        _session->seen_stamp = stamp;
    }

    uint64_t                      at = 0u;

    memcpy(&at,
           &_lemma,
           (sizeof(_lemma) < sizeof(at)) ? sizeof(_lemma) : sizeof(at));

    // the address and the category spread, and the top bits taken
    const uint64_t                hash = ( (at ^ _category) *
                                           D_INTERNAL_DESC_FRAMES_SPREAD ) >>
                                         (64u -
                                          D_INTERNAL_DESC_FRAMES_SEEN_BITS);
    struct dj_internal_desc_seen* seen = &_session->seen[hash];

    // a word looked up already in this reading
    if ( (seen->text == _lemma) &&
         (seen->category == _category) )
    {
        return seen->found;
    }

    seen->text     = _lemma;
    seen->category = _category;
    seen->found    = NULL;

    // the session's layers, topmost first, for the word
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        const struct dj_desc_entry* entry =
            d_desc_internal_lexicon_find_own(_session->layers[l],
                                             _lemma,
                                             _category);

        if (entry != NULL)
        {
            seen->found = entry;

            break;
        }
    }

    // none by lemma: the first whose sense it is, a verb with frames, in a
    // language whose words are not English's (DS126: "empiler" for push,
    // "à" for to)
    for (size_t l = 0;
         ( (seen->found == NULL) &&
           (l < _session->layer_count) );
         ++l)
    {
        const struct dj_desc_entry* entry = NULL;

        for (size_t i = 0;
             ( (seen->found == NULL) &&
               ( (entry = d_desc_lexicon_entry(_session->layers[l],
                                               i)) != NULL ) );
             ++i)
        {
            // of the category, a verb with frames, and the sense asked
            if ( (entry->category == _category)  &&
                 ( (_category != D_DESC_CATEGORY_VERB) ||
                   (entry->frames != NULL) )     &&
                 (entry->sense != NULL)          &&
                 (strcmp(entry->sense,
                         _lemma) == 0) )
            {
                seen->found = entry;
            }
        }
    }

    return seen->found;
}

/*
d_desc_internal_frames_mode
  Its lemma's entry as a verb (d_internal_desc_frames_word), and its frames, one
after another, until one takes what the modes name.
*/
int
d_desc_internal_frames_mode(
    struct dj_desc* _session,
    uint32_t        _mode,
    const char*     _lemma
)
{
    const unsigned       takes = D_INTERNAL_DESC_MODE_TAKES(_mode);
    struct dj_desc_frame frame;  // filled before it is read

    // no mode of a verb's frames: any word
    if ( (takes == 0u) &&
         ((_mode & D_DESC_MODE_FRAMED) == 0u) )
    {
        return 1;
    }

    const struct dj_desc_entry* const verb =
        d_internal_desc_frames_word(_session,
                                    _lemma,
                                    D_DESC_CATEGORY_VERB);
    const char*                       at   = (verb != NULL) ? verb->frames
                                                            : NULL;

    // one with any frames
    if (takes == 0u)
    {
        return (at != NULL);
    }

    // each of the verb's frames
    while (at != NULL)
    {
        const char* const bar  = strchr(at,
                                        '|');
        const size_t      size = (bar != NULL) ? (size_t)(bar - at)
                                               : strlen(at);

        // one that takes them all
        if ( (d_desc_internal_frame_read(at,
                                         size,
                                         &frame) == 0) &&
             (((unsigned)(frame.need | frame.may) & takes) == takes) )
        {
            return 1;
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    return 0;
}

/**
 * @brief A phrase among a clause's items, when it is one its frames govern:
 *        a list headed by a preposition, through the session's layers
 *        (d_internal_desc_frames_word), alone where it is a particle (DS97
 *        A); an adverb or another part is not.
 *
 * @param[in,out] _session  the session: the lookups it keeps.
 * @param[in]     _item     the item.
 * @param[in]     _at       its index.
 * @param[in,out] _c        the clause: the phrase is added.
 * @return 0, or -1 for more phrases than a clause may have.
 */
static int
d_internal_desc_frames_phrase(
    struct dj_desc*                 _session,
    const struct dj_desc_term*      _item,
    size_t                          _at,
    struct dj_internal_desc_clause* _c
)
{
    // only a part headed by a symbol is a phrase
    if ( (_item == NULL)                    ||
         (_item->kind != D_DESC_TERM_LIST)  ||
         (_item->count < 1u)                ||
         (_item->items[0]->kind != D_DESC_TERM_SYMBOL) )
    {
        return 0;
    }

    const char* head = d_desc_symbol_text(_session,
                                          _item->items[0]->symbol);

    // a phrase is headed by a preposition the lexicons have
    if (d_internal_desc_frames_word(_session,
                                    head,
                                    D_DESC_CATEGORY_PREP) == NULL)
    {
        return 0;
    }

    // too many phrases for one clause: the clause is not fitted
    if (_c->count >= D_INTERNAL_DESC_CLAUSE_PHRASES)
    {
        return -1;
    }

    struct dj_internal_desc_phrase* p = &_c->phrases[_c->count++];
    memset(p,
           0,
           sizeof(*p));
    p->at        = (uint16_t)_at;
    p->marker    = _item->items[0]->symbol;
    p->head      = head;
    p->head_size = strlen(head);
    p->bare      = (uint8_t)( (_item->count == 1u) ? 1u : 0u );

    return 0;
}

/**
 * @brief The complement a construction writes as an item of its clause, (obj
 *        $2), (that $3): its bit, or 0 for any other item.
 *
 * @param[in] _session  the session.
 * @param[in] _item     the meaning's item.
 * @return D_DESC_FRAME_OBJ to D_DESC_FRAME_ING, or 0.
 */
static unsigned
d_internal_desc_frames_complement(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _item
)
{
    // only a part headed by a symbol and holding a word is a complement
    if ( (_item->kind != D_DESC_TERM_LIST)  ||
         (_item->count < 2u)                ||
         (_item->items[0]->kind != D_DESC_TERM_SYMBOL) )
    {
        return 0u;
    }

    const char* name = d_desc_symbol_text(_session,
                                          _item->items[0]->symbol);

    return d_internal_desc_frame_take(name,
                                      strlen(name));
}

/**
 * @brief Notes the complement a clause's item is, if it is one
 *        (d_internal_desc_frames_complement), and where its infinitive is.
 *
 * @param[in]     _session  the session.
 * @param[in]     _item     the item, as its meaning or its slot says it.
 * @param[in]     _at       its index in the clause.
 * @param[in,out] _c        what the clause says.
 */
static void
d_internal_desc_frames_part(
    const struct dj_desc*           _session,
    const struct dj_desc_term*      _item,
    size_t                          _at,
    struct dj_internal_desc_clause* _c
)
{
    const unsigned bit = d_internal_desc_frames_complement(_session,
                                                           _item);

    _c->present |= bit;

    // an infinitive: where it is
    if (bit == D_DESC_FRAME_TO)
    {
        _c->to = (uint16_t)_at;
    }

    return;
}

/**
 * @brief Whether a part a construction writes as an item of its clause is a
 *        phrase, not a complement: one given to, a pronoun, (to (pronoun $2)),
 *        as French says it before its verb, "vous lui montrez la pile" (DS197
 *        A), where (to CLAUSE) is what the verb takes.
 *
 * @param[in] _session  the session.
 * @param[in] _part     the part made.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_frames_given(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _part
)
{
    return ( (_part->kind == D_DESC_TERM_LIST)  &&
             (_part->count == 2u)               &&
             (d_desc_term_is(_session,
                             _part,
                             "to"))             &&
             (d_desc_term_is(_session,
                             _part->items[1],
                             "pronoun")) );
}

/**
 * @brief The parts an ARG or a PP slot put in a made clause, each a phrase;
 *        but one said with as is a complement, however it is said, as
 *        English's as is: "sauvegardez-le comme un fichier" (DS222 A).
 *
 * @param[in,out] _session  the session: the lookups it keeps.
 * @param[in]     _made     the made clause.
 * @param[in]     _at       where the slot's parts begin in it.
 * @param[in]     _count    how many it put.
 * @param[in]     _dative   1 for one said first, as an object: a dative (DS97
 *                          A).
 * @param[out]    _c        what the clause says.
 * @return 0, or -1 for more phrases than a clause may have.
 */
static int
d_internal_desc_frames_filled(
    struct dj_desc*                 _session,
    const struct dj_desc_term*      _made,
    size_t                          _at,
    size_t                          _count,
    int                             _dative,
    struct dj_internal_desc_clause* _c
)
{
    // each part the slot was filled with
    for (size_t k = _at;
         ( (k < _at + _count) &&
           (k < _made->count) );
         ++k)
    {
        const unsigned before = _c->count;

        // what a thing is taken as: a complement
        if (d_desc_term_is(_session,
                           _made->items[k],
                           "as"))
        {
            d_internal_desc_frames_part(_session,
                                        _made->items[k],
                                        k,
                                        _c);

            continue;
        }

        // more phrases than a clause may have
        if (d_internal_desc_frames_phrase(_session,
                                          _made->items[k],
                                          k,
                                          _c) != 0)
        {
            return -1;
        }

        // said first, as an object: a dative
        if ( (_dative) &&
             (_c->count > before) )
        {
            _c->phrases[before].dative = 1u;
        }
    }

    return 0;
}

/**
 * @brief What a clause says that frames govern, its meaning's items walked
 *        beside the made clause's: a complement where the meaning writes one,
 *        or a phrase where that is one given to (d_internal_desc_frames_given),
 *        or a .to slot put one (DS196 A), and a phrase where a slot that
 *        reads ARG or PP put one, spliced or not; one said with
 *        as is a complement there too.
 *
 * @param[in,out] _session  the session: the lookups it keeps.
 * @param[in]     _x        the construction.
 * @param[in]     _slots    the slots' terms.
 * @param[in]     _meaning  the meaning's clause.
 * @param[in]     _made     the made clause.
 * @param[out]    _c        what it says.
 * @return 0, or -1 for more phrases than a clause may have.
 */
static int
d_internal_desc_frames_parts(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term* const*  _slots,
    const struct dj_desc_term*         _meaning,
    const struct dj_desc_term*         _made,
    struct dj_internal_desc_clause*    _c
)
{
    size_t at = 0u;

    // the meaning's items, each matched to what made it
    for (size_t i = 0;
         ( (i < _meaning->count) &&
           (at < _made->count) );
         ++i)
    {
        const struct dj_desc_term* item = _meaning->items[i];

        // a part that is no slot is a complement, or one given to
        if (item->kind != D_DESC_TERM_SLOT)
        {
            // one given to: a phrase
            if (d_internal_desc_frames_given(_session,
                                             _made->items[at]))
            {
                // more phrases than a clause may have
                if (d_internal_desc_frames_phrase(_session,
                                                  _made->items[at],
                                                  at,
                                                  _c) != 0)
                {
                    return -1;
                }

                ++at;

                continue;
            }

            d_internal_desc_frames_part(_session,
                                        item,
                                        at,
                                        _c);
            ++at;

            continue;
        }

        const struct dj_desc_term* filled = _slots[item->symbol];
        const int                  phrase = ( (item->symbol < 16u) &&
                                              (_x->phrases &
                                               (1u << item->symbol)) );
        const int                  dative = ( (item->symbol < 16u) &&
                                              (_x->datives &
                                               (1u << item->symbol)) );
        size_t                     n = 1u;

        // what the verb takes, as its slot says it: (to CLAUSE)
        if ( (item->symbol < 16u)                        &&
             ((_x->takes & (1u << item->symbol)) != 0u)  &&
             (filled != NULL) )
        {
            d_internal_desc_frames_part(_session,
                                        filled,
                                        at,
                                        _c);
        }

        // a spliced slot stands for as many parts as it was filled with
        if (item->flags & D_DESC_TERM_FLAG_SPLICE)
        {
            n = (filled == NULL) ? 0u
                : (filled->kind == D_DESC_TERM_LIST) ? filled->count : 1u;
        }

        // each part the slot was filled with, as a phrase
        if ( (phrase) &&
             (d_internal_desc_frames_filled(_session,
                                            _made,
                                            at,
                                            n,
                                            dative,
                                            _c) != 0) )
        {
            return -1;
        }

        at += n;
    }

    return 0;
}

/**
 * @brief The adjunct line's phrase a preposition marks in a clause: in a
 *        passive one, a passive line's first (DS32 A); else, and in an active
 *        one only, another line's; last given first in each.
 *
 * @param[in] _session  the session: its grammar.
 * @param[in] _marker   the preposition's symbol.
 * @param[in] _passive  1 for a passive clause.
 * @return the adjunct, or NULL.
 */
static const struct dj_desc_adjunct*
d_internal_desc_frames_adjunct(
    const struct dj_desc* _session,
    uint32_t              _marker,
    int                   _passive
)
{
    const struct dj_desc_grammar* g = &_session->grammar;

    // the passive's adjuncts first, then the active's
    for (int pass = _passive ? 1 : 0; pass >= 0; --pass)
    {
        // the grammar's adjuncts, from the last, for one with this marker
        for (size_t k = g->adjunct_count; k > 0u; --k)
        {
            if ( (g->adjuncts[k - 1u].marker == _marker) &&
                 (g->adjuncts[k - 1u].passive == (uint8_t)pass) )
            {
                return &g->adjuncts[k - 1u];
            }
        }
    }

    return NULL;
}

/**
 * @brief The adjunct line a clause's phrase may be read by: a passive's, or
 *        another line's whose preposition its verb does not refuse (DS37
 *        A); none in a relative clause.
 *
 * @param[in] _session  the session: its grammar.
 * @param[in] _c        the clause.
 * @param[in] _k        the phrase.
 * @return the adjunct, or NULL.
 */
static const struct dj_desc_adjunct*
d_internal_desc_frames_free(
    const struct dj_desc*                 _session,
    const struct dj_internal_desc_clause* _c,
    unsigned                              _k
)
{
    const struct dj_internal_desc_phrase* p = &_c->phrases[_k];
    const struct dj_desc_adjunct*         a = _c->relative ? NULL
        : d_internal_desc_frames_adjunct(_session,
                                         p->marker,
                                         _c->passive);

    // no adjunct, a passive's, or a verb that refuses none: as found
    if ( (a == NULL)   ||
         (a->passive)  ||
         (_c->refuses == NULL) )
    {
        return a;
    }

    const char* const marks = d_desc_symbol_text(_session,
                                                 a->role);

    // each preposition the verb refuses, between spaces
    for (const char* at = _c->refuses; *at != '\0'; )
    {
        const char*  space = strchr(at,
                                    ' ');
        const size_t n     = (space != NULL) ? (size_t)(space - at)
                                             : strlen(at);

        // a refused preposition, or what its line says it marks, "at" of
        // "to>at": the phrase is not free
        if ( ( (n == p->head_size) &&
               (memcmp(at,
                       p->head,
                       n) == 0) ) ||
             ( (n == strlen(marks)) &&
               (memcmp(at,
                       marks,
                       n) == 0) ) )
        {
            return NULL;
        }

        at += n + ((space != NULL) ? 1u : 0u);
    }

    return a;
}

/**
 * @brief Whether a phrase's role is one an earlier phrase took from the same
 *        frame: a frame's role is filled once.
 *
 * @param[in] _c  the clause.
 * @param[in] _k  the phrase.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_frames_taken(
    const struct dj_internal_desc_clause* _c,
    unsigned                              _k
)
{
    // each phrase before this one, for one that took the same role
    for (unsigned j = 0; j < _k; ++j)
    {
        if ( (_c->phrases[j].cost == 0u)                              &&
             (_c->phrases[j].role_size == _c->phrases[_k].role_size)  &&
             (memcmp(_c->phrases[j].role,
                     _c->phrases[_k].role,
                     _c->phrases[_k].role_size) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The first phrase a frame needs (a mark with "!", DS79 A) that no
 *        phrase of the clause has the preposition of.
 *
 * @param[in] _frame  the frame.
 * @param[in] _c      the clause.
 * @return the mark's index; the frame's count when it lacks none.
 */
static unsigned
d_internal_desc_frames_lacking(
    const struct dj_desc_frame*           _frame,
    const struct dj_internal_desc_clause* _c
)
{
    // each mark the frame needs, for one no phrase of the clause has
    for (unsigned m = 0; m < _frame->count; ++m)
    {
        unsigned k = 0u;

        // a mark the clause may leave out
        if (!_frame->marks[m].needed)
        {
            continue;
        }

        // the clause's phrase with the mark's preposition
        for (k = 0;
             ( (k < _c->count) &&
               ( (_c->phrases[k].head_size != _frame->marks[m].marker_size) ||
                 (memcmp(_c->phrases[k].head,
                         _frame->marks[m].marker,
                         _frame->marks[m].marker_size) != 0) ) );
             ++k)
        {
        }

        // none: the frame lacks it
        if (k == _c->count)
        {
            return m;
        }
    }

    return _frame->count;
}

/**
 * @brief The mark of a frame's for a phrase: the mark for its preposition;
 *        for a receiver said first, its mark with "+", "to>to+", or another
 *        with "+", "for>for+", where it has none for "to" (DS117 A): "get me
 *        a number" in the role for.
 *
 * @param[in] _frame   the frame.
 * @param[in] _phrase  the phrase.
 * @return the mark's index, or the frame's count where it has none.
 */
static unsigned
d_internal_desc_frames_mark(
    const struct dj_desc_frame*           _frame,
    const struct dj_internal_desc_phrase* _phrase
)
{
    unsigned other = _frame->count;

    // each mark, for the phrase's preposition, or another with "+"
    for (unsigned m = 0; m < _frame->count; ++m)
    {
        const int same = ( (_frame->marks[m].marker_size ==
                            _phrase->head_size) &&
                           (memcmp(_frame->marks[m].marker,
                                   _phrase->head,
                                   _phrase->head_size) == 0) );

        // its preposition's: said first only with "+"
        if (same)
        {
            return ( (!_phrase->dative) ||
                     (_frame->marks[m].dative) ) ? m : _frame->count;
        }

        // another with "+", for a receiver said first
        if ( (_phrase->dative)          &&
             (_frame->marks[m].dative)  &&
             (other == _frame->count) )
        {
            other = m;
        }
    }

    return other;
}

/**
 * @brief Whether a frame lets each of a clause's phrases be: one it lists, in
 *        its role once, or an adjunct (not in a relative clause), at its cost;
 *        each phrase's role and cost are set.
 *
 * @param[in]     _session  the session.
 * @param[in]     _frame    the frame.
 * @param[in,out] _c        the clause.
 * @param[out]    _cost     what the adjuncts cost.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_frames_phrases(
    const struct dj_desc*           _session,
    const struct dj_desc_frame*     _frame,
    struct dj_internal_desc_clause* _c,
    unsigned*                       _cost
)
{
    *_cost = 0u;

    // each phrase: a mark of the frame, or else a free adjunct
    for (unsigned k = 0; k < _c->count; ++k)
    {
        struct dj_internal_desc_phrase* p = &_c->phrases[k];
        // the frame's mark for the phrase (DS117 A)
        const unsigned                  m = d_internal_desc_frames_mark(
                                                _frame,
                                                p);

        // a particle only by a mark in its own role ("off>off"), and a
        // receiver said first only by a mark with "+" (DS97 A): never an
        // adjunct
        if ( ( (p->bare) &&
               ( (m == _frame->count)                          ||
                 (_frame->marks[m].role_size != p->head_size)  ||
                 (memcmp(_frame->marks[m].role,
                         p->head,
                         p->head_size) != 0) ) ) ||
             ( (p->dative) &&
               ( (m == _frame->count) ||
                 (!_frame->marks[m].dative) ) ) )
        {
            return 0;
        }

        // a mark of the frame: its role, at no cost
        if (m < _frame->count)
        {
            p->role      = _frame->marks[m].role;
            p->role_size = _frame->marks[m].role_size;
            p->cost      = 0u;

            // two phrases in one role: not this frame
            if (d_internal_desc_frames_taken(_c,
                                             k))
            {
                return 0;
            }

            continue;
        }

        const struct dj_desc_adjunct* a = d_internal_desc_frames_free(_session,
                                                                      _c,
                                                                      k);

        // a phrase no mark and no adjunct takes: not this frame
        if (a == NULL)
        {
            return 0;
        }

        p->role      = d_desc_symbol_text(_session,
                                          a->role);
        p->role_size = strlen(p->role);
        p->cost      = a->cost;
        *_cost      += a->cost;
    }

    return 1;
}

/**
 * @brief Whether a clause is one a frame lets be: the complements it must
 *        take and no other, each phrase one it lists, in its role once, or an
 *        adjunct (not in a relative clause), at its cost, and each phrase it
 *        needs; each phrase's role and cost are set.
 *
 * @param[in]     _session  the session.
 * @param[in]     _frame    the frame.
 * @param[in,out] _c        the clause.
 * @param[out]    _cost     what the adjuncts cost.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_frames_try(
    const struct dj_desc*           _session,
    const struct dj_desc_frame*     _frame,
    struct dj_internal_desc_clause* _c,
    unsigned*                       _cost
)
{
    // a part the frame does not take, or one it needs that is missing: not this
    // frame
    if ( (_c->present & ~(unsigned)(_frame->need | _frame->may)) ||
         ((unsigned)_frame->need & ~_c->present) )
    {
        return 0;
    }

    // a phrase it does not let be
    if (!d_internal_desc_frames_phrases(_session,
                                        _frame,
                                        _c,
                                        _cost))
    {
        return 0;
    }

    // a phrase the frame needs and the clause lacks: not this frame
    if (d_internal_desc_frames_lacking(_frame,
                                       _c) != _frame->count)
    {
        return 0;
    }

    return 1;
}

/**
 * @brief The cheapest of a verb's frames that lets the clause be, the first of
 *        those as cheap; each phrase's role and cost set as it gives them.
 *
 * @param[in]     _session  the session.
 * @param[in]     _frames   the verb's frames, "|" between.
 * @param[in,out] _c        the clause.
 * @param[out]    _cost     what the adjuncts cost in it.
 * @return 1 when one fits, else 0.
 */
static int
d_internal_desc_frames_best(
    const struct dj_desc*           _session,
    const char*                     _frames,
    struct dj_internal_desc_clause* _c,
    unsigned*                       _cost
)
{
    struct dj_desc_frame            frame;  // filled before it is read
    struct dj_internal_desc_clause  best = { 0 };
    unsigned                        cost = 0u;
    int                             found = 0;

    // each of the verb's frames, between bars, for the cheapest that lets the
    // clause be
    for (const char* at = _frames; at != NULL; )
    {
        const char*  bar  = strchr(at,
                                   '|');
        const size_t size = (bar != NULL) ? (size_t)(bar - at) : strlen(at);

        if ( (d_desc_internal_frame_read(at,
                                         size,
                                         &frame) == 0)  &&
             (d_internal_desc_frames_try(_session,
                                         &frame,
                                         _c,
                                         &cost))        &&
             ( (!found) ||
               (cost < *_cost) ) )
        {
            best   = *_c;
            *_cost = cost;
            found  = 1;
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    // the best frame's roles, where any frame let it be
    if (found)
    {
        *_c = best;
    }

    return found;
}

/**
 * @brief Writes a part's role over in the clause, as a list new in the scratch:
 *        the role, then what the part has after its own.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in,out] _made     the clause, made new.
 * @param[in]     _at       the part's index in it.
 * @param[in]     _role     the role.
 * @param[in]     _size     its size in bytes, under 256.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_frames_rename(
    struct dj_desc*      _session,
    struct dj_desc_term* _made,
    size_t               _at,
    const char*          _role,
    size_t               _size
)
{
    // filled before it is read: the role, not zeroed
    char role[256];

    const struct dj_desc_term* was = _made->items[_at];
    memcpy(role,
           _role,
           _size);
    role[_size] = '\0';

    const struct dj_desc_term* head = d_desc_term_symbol(_session,
                                                         role);
    struct dj_desc_term*       mapped =
        d_desc_internal_term_new(_session->scratch,
                                 D_DESC_TERM_LIST);
    const struct dj_desc_term** items = (const struct dj_desc_term**)
        d_desc_internal_arena_get(_session->scratch,
                                  sizeof(*items) * (was->count + 1u));

    // a spent arena: no clause
    if ( (head == NULL)    ||
         (mapped == NULL)  ||
         (items == NULL) )
    {
        return -1;
    }

    memcpy((void*)items,
           (const void*)was->items,
           sizeof(*items) * was->count);
    items[0]      = head;
    *mapped       = *was;
    mapped->items = items;
    ((const struct dj_desc_term**)_made->items)[_at] = mapped;

    return 0;
}

/**
 * @brief Each phrase whose role is not its preposition written over in the
 *        clause (d_internal_desc_frames_rename), where the phrase was read;
 *        and an infinitive that says what English's -ing form does (DS206 A),
 *        (ing CLAUSE).
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in,out] _made     the clause, made new.
 * @param[in]     _c        its phrases.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_frames_map(
    struct dj_desc*                       _session,
    struct dj_desc_term*                  _made,
    const struct dj_internal_desc_clause* _c
)
{
    // each phrase whose role is not its preposition is renamed
    for (unsigned k = 0; k < _c->count; ++k)
    {
        const struct dj_internal_desc_phrase* p = &_c->phrases[k];

        if ( ( (p->role_size != p->head_size) ||
               (memcmp(p->role,
                       p->head,
                       p->head_size) != 0) ) &&
             (d_internal_desc_frames_rename(_session,
                                            _made,
                                            p->at,
                                            p->role,
                                            p->role_size) != 0) )
        {
            return -1;
        }
    }

    return (!_c->doing) ? 0 : d_internal_desc_frames_rename(_session,
                                                            _made,
                                                            _c->to,
                                                            "ing",
                                                            3u);
}

/**
 * @brief The clause's phrases a frame lists: bit k set where a mark of the
 *        frame names phrase k's head.
 *
 * @param[in] _frame  the frame.
 * @param[in] _c      the clause.
 *
 * @return the bits of the phrases listed.
 */
static uint16_t
d_internal_desc_frames_listed(
    const struct dj_desc_frame*           _frame,
    const struct dj_internal_desc_clause* _c
)
{
    uint16_t listed = 0u;

    // each phrase a mark of the frame lists (DS117 A)
    for (unsigned k = 0; k < _c->count; ++k)
    {
        if (d_internal_desc_frames_mark(_frame,
                                        &_c->phrases[k]) < _frame->count)
        {
            listed |= (uint16_t)(1u << k);
        }
    }

    return listed;
}

/**
 * @brief Of a frame that takes every complement the clause has: what it
 *        needs and the clause lacks, a complement into _others, or else the
 *        first phrase it needs (DS79 A), into _lacking where none is there
 *        yet.
 *
 * @param[in]     _frame         the frame.
 * @param[in]     _c             the clause.
 * @param[in,out] _others        the complements frames lack.
 * @param[in,out] _lacking       a phrase's preposition a frame lacks, or NULL.
 * @param[in,out] _lacking_size  its size in bytes.
 */
static void
d_internal_desc_frames_short(
    const struct dj_desc_frame*           _frame,
    const struct dj_internal_desc_clause* _c,
    unsigned*                             _others,
    const char**                          _lacking,
    uint8_t*                              _lacking_size
)
{
    const unsigned lack = (unsigned)_frame->need & ~_c->present;

    // a complement said that the frame does not take: nothing it lacks
    // says why
    if (_c->present & ~(unsigned)(_frame->need | _frame->may))
    {
        return;
    }

    // a complement it needs: one the others lack
    if (lack != 0u)
    {
        *_others |= lack;

        return;
    }

    const unsigned m = d_internal_desc_frames_lacking(_frame,
                                                      _c);

    // a phrase it needs, the first found
    if ( (m < _frame->count) &&
         (*_lacking == NULL) )
    {
        *_lacking      = _frame->marks[m].marker;
        *_lacking_size = _frame->marks[m].marker_size;
    }

    return;
}

/**
 * @brief The phrases of a clause said first, as an object, that a frame
 *        lets so: a mark for its preposition with "+" (DS109 C), or another
 *        with "+" (DS117 A).
 *
 * @param[in] _frame  the frame.
 * @param[in] _c      the clause.
 * @return a bit for each such phrase, by its index.
 */
static uint16_t
d_internal_desc_frames_dative_let(
    const struct dj_desc_frame*           _frame,
    const struct dj_internal_desc_clause* _c
)
{
    uint16_t let = 0u;

    // each phrase said first, for a mark with "+" (DS117 A)
    for (unsigned k = 0; k < _c->count; ++k)
    {
        if ( (_c->phrases[k].dative) &&
             (d_internal_desc_frames_mark(_frame,
                                          &_c->phrases[k]) < _frame->count) )
        {
            let |= (uint16_t)(1u << k);
        }
    }

    return let;
}

/**
 * @brief What is to blame when none of a verb's frames lets a clause be: a
 *        receiver said first that no frame's "+" lets (DS109 C); else a
 *        phrase none of them lists that is no adjunct there; else a
 *        complement said that none takes; else one each of them needs and
 *        the clause lacks; else a phrase one of them needs and the clause
 *        lacks, with the complements the others lack (DS79 A). None of these
 *        when the parts fit apart and no one frame takes them together.
 *
 * @param[in]  _session  the session: its grammar's adjunct lines.
 * @param[in]  _frames   the verb's frames, "|" between.
 * @param[in]  _c        the clause.
 * @param[out] _why      the part to blame, its other fields left.
 * @return 1 when a part is to blame, else 0.
 */
static int
d_internal_desc_frames_blame(
    const struct dj_desc*                 _session,
    const char*                           _frames,
    const struct dj_internal_desc_clause* _c,
    struct dj_desc_refusal*               _why
)
{
    struct dj_desc_frame   frame;  // filled before it is read
    unsigned               takes = 0u;
    unsigned               needs = 0xFFu;
    unsigned               others = 0u;
    uint16_t               listed = 0u;
    uint16_t               let = 0u;
    const char*            lacking = NULL;
    uint8_t                lacking_size = 0u;

    // each of the verb's frames: what any takes and what all need, and
    // what each lacks
    for (const char* at = _frames; at != NULL; )
    {
        const char*  bar  = strchr(at,
                                   '|');
        const size_t size = (bar != NULL) ? (size_t)(bar - at) : strlen(at);

        if (d_desc_internal_frame_read(at,
                                       size,
                                       &frame) == 0)
        {
            takes  |= (unsigned)(frame.need | frame.may);
            needs  &= (unsigned)frame.need;
            listed |= d_internal_desc_frames_listed(&frame,
                                                    _c);
            let    |= d_internal_desc_frames_dative_let(&frame,
                                                        _c);
            d_internal_desc_frames_short(&frame,
                                         _c,
                                         &others,
                                         &lacking,
                                         &lacking_size);
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    // a receiver said first that no frame's "+" lets is to blame (DS109 C)
    for (unsigned k = 0; k < _c->count; ++k)
    {
        if ( (_c->phrases[k].dative) &&
             (!(let & (1u << k))) )
        {
            _why->dative = 1u;

            return 1;
        }
    }

    // each phrase no frame lists and no adjunct takes is to blame
    for (unsigned k = 0; k < _c->count; ++k)
    {
        if ( (!(listed & (1u << k))) &&
             (d_internal_desc_frames_free(_session,
                                          _c,
                                          k) == NULL) )
        {
            _why->marker = _c->phrases[k].marker;

            return 1;
        }
    }

    // the lowest bit of each: what a message names first
    const unsigned extra = _c->present & ~takes;
    const unsigned lacks = needs & ~_c->present & 0x3Fu;

    _why->extra = (uint8_t)(extra & (0u - extra));
    _why->needs = (extra != 0u) ? 0u : (uint8_t)(lacks & (0u - lacks));

    // nothing else to blame: a phrase a frame needs, and the complements the
    // other frames lack
    if ( (_why->extra == 0u)  &&
         (_why->needs == 0u)  &&
         (lacking != NULL) )
    {
        _why->lacking      = lacking;
        _why->lacking_size = lacking_size;
        _why->needs        = (uint8_t)(others & 0x3Fu);
    }

    return ( (_why->extra != 0u)  ||
             (_why->needs != 0u)  ||
             (_why->lacking != NULL) );
}

/**
 * @brief A clause no frame of its verb lets be: what to blame, when one part
 *        is (d_internal_desc_frames_blame), and the verb's frames.
 *
 * @param[in,out] _session  the session: its symbols.
 * @param[in]     _frames   the verb's frames, "|" between.
 * @param[in]     _verb     the verb's entry.
 * @param[in]     _c        the clause.
 * @param[out]    _why      why, or `NULL`.
 * @return 1: the clause is not read so.
 */
static int
d_internal_desc_frames_refused(
    struct dj_desc*                       _session,
    const char*                           _frames,
    const struct dj_desc_entry*           _verb,
    const struct dj_internal_desc_clause* _c,
    struct dj_desc_refusal*               _why
)
{
    // what to blame, when one part is
    if (_why != NULL)
    {
        memset(_why,
               0,
               sizeof(*_why));
        _why->verb   = d_internal_desc_frames_blame(_session,
                                                    _frames,
                                                    _c,
                                                    _why)
                       ? _verb->lemma : NULL;
        _why->frames = _frames;
    }

    return 1;
}

/**
 * @brief Whether a clause no frame governs says what only a frame lets be
 *        (DS97 A): a receiver said first, which a frame's "+" lets, or a
 *        preposition alone, which a frame's mark in its own role lets.
 *
 * @param[in,out] _session  the session: the lookups it keeps.
 * @param[in]     _x        the construction.
 * @param[in]     _made     the made clause.
 * @return 1 when it says one, else 0.
 */
static int
d_internal_desc_frames_unframed(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _made
)
{
    // a receiver said first
    if (_x->datives != 0u)
    {
        return 1;
    }

    // no slot reads a phrase: no preposition alone
    if (_x->phrases == 0u)
    {
        return 0;
    }

    // each part after the verb, for a preposition alone
    for (size_t i = 2u; i < _made->count; ++i)
    {
        const struct dj_desc_term* item = _made->items[i];

        if ( (item->kind == D_DESC_TERM_LIST)              &&
             (item->count == 1u)                           &&
             (item->items[0]->kind == D_DESC_TERM_SYMBOL)  &&
             (d_internal_desc_frames_word(
                  _session,
                  d_desc_symbol_text(_session,
                                     item->items[0]->symbol),
                  D_DESC_CATEGORY_PREP) != NULL) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Where something is, said of be and of there is, which have no frames:
 *        a phrase before a thing takes the role its adjunct line gives it
 *        where that is another, so that French's "5 est à la fin" is at the
 *        end, and not to it (DS221 A).
 *
 * @param[in,out] _session  the session: its grammar and scratch.
 * @param[in,out] _made     the made clause.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_frames_stands(
    struct dj_desc*      _session,
    struct dj_desc_term* _made
)
{
    const char* const verb = d_desc_symbol_text(_session,
                                                _made->items[1]->symbol);

    // another verb: as it is said
    if ( (strcmp(verb,
                 "be") != 0) &&
         (strcmp(verb,
                 "exist") != 0) )
    {
        return 0;
    }

    // each part after the verb, for a phrase before a thing
    for (size_t i = 2u; i < _made->count; ++i)
    {
        const struct dj_desc_term* item  = _made->items[i];
        const int                  thing =
            ( (item->kind == D_DESC_TERM_LIST)              &&
              (item->count == 2u)                           &&
              (item->items[0]->kind == D_DESC_TERM_SYMBOL)  &&
              (!d_desc_term_is(_session,
                               item->items[1],
                               "pronoun")) );
        const struct dj_desc_adjunct* const a =
            thing ? d_internal_desc_frames_adjunct(_session,
                                                   item->items[0]->symbol,
                                                   0)
                  : NULL;

        // one whose line gives it another role
        if ( (a != NULL) &&
             (a->role != a->marker) )
        {
            const char* const role = d_desc_symbol_text(_session,
                                                        a->role);

            if (d_internal_desc_frames_rename(_session,
                                              _made,
                                              i,
                                              role,
                                              strlen(role)) != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Whether the word read is another of its clause's verb's sense than the
 *        one the sense names first, whose frames may let what that one's do not
 *        (DS195 A): rendre, "rendez la pile vide", where make's first is
 *        faire.
 *
 * @param[in] _first  the entry the sense names first.
 * @param[in] _word   the last verb read, or `NULL`.
 * @return 1 when it is, and has frames; else 0.
 */
static int
d_internal_desc_frames_another(
    const struct dj_desc_entry* _first,
    const struct dj_desc_entry* _word
)
{
    return ( (_word != NULL)                                         &&
             (_word->sense != NULL)                                  &&
             (_word->frames != NULL)                                 &&
             (strcmp(_word->sense,
                     (_first->sense != NULL) ? _first->sense
                                             : _first->lemma) == 0)  &&
             (strcmp(_word->lemma,
                     _first->lemma) != 0) );
}

/**
 * @brief The line of a clause's verb that was read: the word read, where it is
 *        the verb the sense names first, its lemma and its sense, on another
 *        line, which says another word before its infinitive (DS206 A):
 *        arrêter's with de, "arrêtez d'empiler 5", and not its with pour.
 *
 * @param[in] _first  the entry the sense names first.
 * @param[in] _word   the last verb read, or `NULL`.
 * @return the word's entry, or else the first.
 */
static const struct dj_desc_entry*
d_internal_desc_frames_line(
    const struct dj_desc_entry* _first,
    const struct dj_desc_entry* _word
)
{
    return ( (_word != NULL)                     &&
             (_word->sense != NULL)              &&
             (_first->sense != NULL)             &&
             (_word->frames != NULL)             &&
             (!d_desc_internal_to_same(_word,
                                       _first))  &&
             (strcmp(_word->sense,
                     _first->sense) == 0)        &&
             (strcmp(_word->lemma,
                     _first->lemma) == 0) ) ? _word : _first;
}

/**
 * @brief The best of a verb's frames that lets a clause be
 *        (d_internal_desc_frames_best); or, where none does and the verb says a
 *        word before its infinitive (to=), the best that takes what English's
 *        -ing form says where the clause has the infinitive (DS206 A): "vous
 *        finissez d'empiler 5", finir's frame taking ing and not to, (ing
 *        (clause push (obj 5))).
 *
 * @param[in]     _session  the session.
 * @param[in]     _verb     the verb, with frames.
 * @param[in,out] _c        the clause.
 * @param[out]    _cost     what the adjuncts cost in it.
 * @return 1 when one fits, else 0.
 */
static int
d_internal_desc_frames_any(
    const struct dj_desc*           _session,
    const struct dj_desc_entry*     _verb,
    struct dj_internal_desc_clause* _c,
    unsigned*                       _cost
)
{
    const unsigned was  = _c->present;
    int            fits = 0;

    _c->refuses = _verb->refuses;
    fits        = d_internal_desc_frames_best(_session,
                                              _verb->frames,
                                              _c,
                                              _cost);

    // none as it is said: its infinitive as what an -ing form says
    if ( (!fits)                          &&
         (_verb->to != NULL)              &&
         ((was & D_DESC_FRAME_TO) != 0u)  &&
         ((was & D_DESC_FRAME_ING) == 0u) )
    {
        _c->present = (was & ~D_DESC_FRAME_TO) | D_DESC_FRAME_ING;
        _c->doing   = 1;
        fits        = d_internal_desc_frames_best(_session,
                                                  _verb->frames,
                                                  _c,
                                                  _cost);

        // nor so: as it is said, for what is to blame
        if (!fits)
        {
            _c->present = was;
            _c->doing   = 0;
        }
    }

    return fits;
}

/**
 * @brief A clause's parts held to its verb's frames: the best that fits
 *        (d_internal_desc_frames_any), of the line of it that was read
 *        (d_internal_desc_frames_line); else, where the word read is another
 *        of the verb's sense (d_internal_desc_frames_another), the best of its
 *        own, as where that costs less: French's s'interroger sur is wonder
 *        about, which se demander, wonder's first, would take as on (DS221
 *        A); and where none does, the part to blame
 *        (d_internal_desc_frames_refused).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _verb     the entry the sense names first, with frames.
 * @param[in]     _word     the last verb read, or `NULL`.
 * @param[in,out] _c        the clause's parts.
 * @param[in,out] _added    the cost, the frame's added.
 * @param[out]    _why      the refusal, or `NULL`.
 * @return 0 when a frame lets it be, 1 when none does, -1 with no memory.
 */
static int
d_internal_desc_frames_held(
    struct dj_desc*                 _session,
    const struct dj_desc_entry*     _verb,
    const struct dj_desc_entry*     _word,
    struct dj_internal_desc_clause* _c,
    unsigned*                       _added,
    struct dj_desc_refusal*         _why
)
{
    const struct dj_desc_entry* verb = d_internal_desc_frames_line(_verb,
                                                                   _word);
    unsigned                    cost = 0u;
    int                         fits = d_internal_desc_frames_any(_session,
                                                                  verb,
                                                                  _c,
                                                                  &cost);

    // refused by the frames of the sense's first word, or let with a phrase
    // that any verb may take: the word's own, where they let it, or for less
    if ( ( (!fits) ||
           (cost != 0u) ) &&
         (d_internal_desc_frames_another(verb,
                                         _word)) )
    {
        const struct dj_internal_desc_clause first = *_c;
        const unsigned                       was   = cost;
        const int                            own   =
            d_internal_desc_frames_any(_session,
                                       _word,
                                       _c,
                                       &cost);

        // the first word's stand: theirs cost no more
        if ( (fits) &&
             ( (!own) ||
               (cost >= was) ) )
        {
            *_c  = first;
            cost = was;
        }
        else
        {
            verb = _word;
            fits = own;
        }
    }

    // a clause none lets be: the part to blame
    if (!fits)
    {
        return d_internal_desc_frames_refused(_session,
                                              verb->frames,
                                              verb,
                                              _c,
                                              _why);
    }

    // a phrase any verb may take costs one more where the clause has a gap: of
    // "la pile qui contient 5 avant le test" and the clause it is in, that
    // one's (DS222 A)
    *_added += cost + ( ( (_c->gapped) &&
                          (cost != 0u) ) ? 1u : 0u );

    return 0;
}

/*
d_desc_internal_frames_fit
  The clause where the construction's plan says; its verb's frames, through
the session's layers, when one of them has any. A verb with none reads as it
did, but a relative clause's takes no phrase. Else its parts
(d_internal_desc_frames_parts), held to the frames
(d_internal_desc_frames_held), and its phrases' roles written in
(d_internal_desc_frames_map).
Long as it takes those steps in their order, each a call, with its check
between.
*/
int
d_desc_internal_frames_fit(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term* const*  _slots,
    const struct dj_desc_entry*        _word,
    struct dj_desc_term*               _made,
    unsigned*                          _added,
    struct dj_desc_refusal*            _why
)
{
    struct dj_internal_desc_clause  c = { 0 };
    const unsigned                  where = _x->clause &
                                            D_DESC_CLAUSE_WHERE;
    const struct dj_desc_term*      meaning = (where == 1u)
        ? _x->meaning : _x->meaning->items[where - 2u];
    struct dj_desc_term*            made = (where == 1u)
        ? _made : (struct dj_desc_term*)_made->items[where - 2u];
    size_t                          l = 0u;

    // no layer with a frame: nothing to hold the clause to
    for (l = 0;
         ( (l < _session->layer_count) &&
           (_session->layers[l]->framed == 0u) );
         ++l)
    {
    }

    c.relative = (_x->clause & D_DESC_CLAUSE_RELATIVE) != 0u;
    c.passive  = (_x->clause & D_DESC_CLAUSE_PASSIVE) != 0u;
    c.gapped   = _x->gapped != 0u;

    if ( (made == NULL)                    ||
         (made->kind != D_DESC_TERM_LIST)  ||
         (made->count < 2u)                ||
         (made->items[1]->kind != D_DESC_TERM_SYMBOL) )
    {
        return 0;
    }

    // no layer has frames: what only a frame lets be is not read (DS97 A)
    if ( (!c.relative) &&
         (l == _session->layer_count) )
    {
        return d_internal_desc_frames_unframed(_session,
                                               _x,
                                               made);
    }

    const struct dj_desc_entry* verb = (l == _session->layer_count) ? NULL
        : d_internal_desc_frames_word(_session,
                                      d_desc_symbol_text(
                                          _session,
                                          made->items[1]->symbol),
                                      D_DESC_CATEGORY_VERB);
    const char*                 frames = (verb != NULL) ? verb->frames
                                                        : NULL;

    // a verb with no frame reads as it did, but takes no phrase in a
    // relative clause (L32 A, until its frames come), and nothing only a
    // frame lets be (DS97 A)
    if ( (frames == NULL) &&
         (!c.relative) )
    {
        return d_internal_desc_frames_unframed(_session,
                                               _x,
                                               made)
                   ? 1
                   : d_internal_desc_frames_stands(_session,
                                                   made);
    }

    if (d_internal_desc_frames_parts(_session,
                                     _x,
                                     _slots,
                                     meaning,
                                     made,
                                     &c) != 0)
    {
        return 1;
    }

    if (frames == NULL)
    {
        return (c.count != 0u) ? 1 : 0;
    }

    const int held = d_internal_desc_frames_held(_session,
                                                 verb,
                                                 _word,
                                                 &c,
                                                 _added,
                                                 _why);

    // refused
    if (held != 0)
    {
        return held;
    }

    return (d_internal_desc_frames_map(_session,
                                       made,
                                       &c) != 0) ? -1 : 0;
}


//==============================================================================
// 4.  A CLAUSE WRITTEN
//==============================================================================

/*
d_desc_internal_frames_clause
  Where the construction's plan says (d_desc_internal_frames_plan).
*/
const struct dj_desc_term*
d_desc_internal_frames_clause(
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _term
)
{
    const unsigned where = _x->clause &
                           D_DESC_CLAUSE_WHERE;

    // no clause where the construction says
    if ( (where == 0u)                      ||
         (_term == NULL)                    ||
         (_term->kind != D_DESC_TERM_LIST)  ||
         ( (where > 1u) &&
           (_term->count + 2u <= where) ) )
    {
        return NULL;
    }

    const struct dj_desc_term* const clause = (where == 1u)
        ? _term : _term->items[where - 2u];

    return ( (clause->kind != D_DESC_TERM_LIST)  ||
             (clause->count < 2u)                ||
             (clause->items[1]->kind != D_DESC_TERM_SYMBOL) ) ? NULL : clause;
}

/**
 * @brief A list copied in the scratch, its items the same but one.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _list     the list.
 * @param[in]     _at       the item's index.
 * @param[in]     _item     what stands there in the copy.
 * @return the copy, or `NULL` when the scratch is spent.
 */
static struct dj_desc_term*
d_internal_desc_frames_with(
    struct dj_desc*            _session,
    const struct dj_desc_term* _list,
    size_t                     _at,
    const struct dj_desc_term* _item
)
{
    struct dj_desc_term*        copy =
        d_desc_internal_term_new(_session->scratch,
                                 D_DESC_TERM_LIST);
    const struct dj_desc_term** items = (const struct dj_desc_term**)
        d_desc_internal_arena_get(_session->scratch,
                                  sizeof(*items) * (_list->count + 1u));

    // a spent arena: no copy
    if ( (copy == NULL) ||
         (items == NULL) )
    {
        return NULL;
    }

    memcpy((void*)items,
           (const void*)_list->items,
           sizeof(*items) * _list->count);
    items[_at]  = _item;
    *copy       = *_list;
    copy->items = items;

    return copy;
}

/*
d_desc_internal_clause_made
  The first part that is (HEAD (gap)) with what fills it in its place; or the
clause with the part after the others, then put in its place
(d_desc_internal_clause_order), where no part of its has the same head.
*/
struct dj_desc_term*
d_desc_internal_clause_made(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _part,
    int                        _add
)
{
    size_t at = 2u;

    // no clause, or no part
    if ( (_part == NULL)              ||
         (!d_desc_term_is(_session,
                          _clause,
                          "clause"))  ||
         ( (_add) &&
           ( (_part->kind != D_DESC_TERM_LIST) ||
             (_part->count == 0u) ) ) )
    {
        return NULL;
    }

    // each part of the clause, for the gap, or for one of the same head, which
    // only an adverb may have beside it
    while ( (at < _clause->count) &&
            ( _add ? (d_desc_term_is(_session,
                                     _part,
                                     "adv"))                         ||
                     (_clause->items[at]->kind != D_DESC_TERM_LIST)  ||
                     (_clause->items[at]->items[0]->symbol !=
                      _part->items[0]->symbol)
                   : (_clause->items[at]->kind != D_DESC_TERM_LIST)  ||
                     (_clause->items[at]->count != 2u)               ||
                     (!d_desc_term_is(_session,
                                      _clause->items[at]->items[1],
                                      "gap")) ) )
    {
        ++at;
    }

    // no gap to fill, or the part there already
    if ((at < _clause->count) == (_add != 0))
    {
        return NULL;
    }

    // what fills it, in its place
    if (!_add)
    {
        const struct dj_desc_term* const filled =
            d_internal_desc_frames_with(_session,
                                        _clause->items[at],
                                        1u,
                                        _part);

        return (filled == NULL) ? NULL
                                : d_internal_desc_frames_with(_session,
                                                              _clause,
                                                              at,
                                                              filled);
    }

    struct dj_desc_term* const  made  =
        d_desc_internal_term_new(_session->scratch,
                                 D_DESC_TERM_LIST);
    const struct dj_desc_term** items = (const struct dj_desc_term**)
        d_desc_internal_arena_get(_session->scratch,
                                  sizeof(*items) * (_clause->count + 1u));

    // a spent arena: no clause
    if ( (made == NULL) ||
         (items == NULL) )
    {
        return NULL;
    }

    memcpy((void*)items,
           (const void*)_clause->items,
           sizeof(*items) * _clause->count);
    items[_clause->count] = _part;
    *made                 = *_clause;
    made->items           = items;
    made->count           = (uint16_t)(_clause->count + 1u);
    d_desc_internal_clause_order(_session,
                                 items,
                                 made->count);

    return made;
}

/*
d_desc_internal_clause_less
  The other parts as they stand; or the part with (gap) where what fills it
was.
*/
const struct dj_desc_term*
d_desc_internal_clause_less(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    size_t                     _at,
    int                        _add
)
{
    // a gap in the part
    if (!_add)
    {
        const struct dj_desc_term* const gap  = d_desc_term_symbol(_session,
                                                                   "gap");
        const struct dj_desc_term* const list =
            (gap != NULL) ? d_desc_term_list(_session,
                                             &gap,
                                             1u) : NULL;
        const struct dj_desc_term* const part =
            (list != NULL) ? d_internal_desc_frames_with(_session,
                                                         _clause->items[_at],
                                                         1u,
                                                         list) : NULL;

        return (part == NULL) ? NULL
                              : d_internal_desc_frames_with(_session,
                                                            _clause,
                                                            _at,
                                                            part);
    }

    struct dj_desc_term* const  made  =
        d_desc_internal_term_new(_session->scratch,
                                 D_DESC_TERM_LIST);
    const struct dj_desc_term** items = (const struct dj_desc_term**)
        d_desc_internal_arena_get(_session->scratch,
                                  sizeof(*items) * _clause->count);

    // a spent arena: no clause
    if ( (made == NULL) ||
         (items == NULL) )
    {
        return NULL;
    }

    memcpy((void*)items,
           (const void*)_clause->items,
           sizeof(*items) * _at);
    memcpy((void*)(items + _at),
           (const void*)(_clause->items + _at + 1u),
           sizeof(*items) * (_clause->count - _at - 1u));
    *made       = *_clause;
    made->items = items;
    made->count = (uint16_t)(_clause->count - 1u);

    return made;
}

/*
d_desc_internal_frames_let
  The clause's parts as reading finds them (d_internal_desc_frames_parts), its
complements and its phrases held to each frame's, and a phrase none lists to
the adjunct lines (DS221 A). A name as, which reading finds a complement, a line
may write as a phrase, "comme le sommet".
*/
int
d_desc_internal_frames_let(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term* const*  _slots,
    const struct dj_desc_term*         _said,
    const struct dj_desc_entry*        _verb
)
{
    struct dj_internal_desc_clause  c = { 0 };
    struct dj_desc_frame            frame;  // filled before it is read
    const unsigned                  where = _x->clause &
                                            D_DESC_CLAUSE_WHERE;
    const struct dj_desc_term*      clause =
        d_desc_internal_frames_clause(_x,
                                      _said);
    unsigned                        cost = 0u;
    int                             let = 0;

    // no clause, or a verb with no frames
    if ( (clause == NULL)  ||
         (_verb == NULL)   ||
         (_verb->frames == NULL) )
    {
        return 2;
    }

    // more phrases than a clause may have
    if (d_internal_desc_frames_parts(_session,
                                     _x,
                                     _slots,
                                     (where == 1u)
                                         ? _x->meaning
                                         : _x->meaning->items[where - 2u],
                                     clause,
                                     &c) != 0)
    {
        return 0;
    }

    c.relative = (_x->clause & D_DESC_CLAUSE_RELATIVE) != 0u;
    c.passive  = (_x->clause & D_DESC_CLAUSE_PASSIVE) != 0u;
    c.refuses  = _verb->refuses;

    // a name as, written as a phrase: the complement it is, and no phrase
    for (unsigned k = 0; k < c.count; ++k)
    {
        // as, and no other
        if (d_internal_desc_frame_take(c.phrases[k].head,
                                       c.phrases[k].head_size) ==
            D_DESC_FRAME_AS)
        {
            c.present |= D_DESC_FRAME_AS;
            --c.count;
            memmove(&c.phrases[k],
                    &c.phrases[k + 1u],
                    sizeof(c.phrases[0]) * (c.count - k));
            --k;
        }
    }

    // each of the verb's frames, between bars, for one that takes them all
    for (const char* at = _verb->frames; at != NULL; )
    {
        const char* const  bar  = strchr(at,
                                         '|');
        const size_t       size = (bar != NULL) ? (size_t)(bar - at)
                                                : strlen(at);

        // one that takes each complement and each phrase said
        if ( (d_desc_internal_frame_read(at,
                                         size,
                                         &frame) == 0)                  &&
             ((c.present & ~(unsigned)(frame.need | frame.may)) == 0u)  &&
             (d_internal_desc_frames_phrases(_session,
                                             &frame,
                                             &c,
                                             &cost)) )
        {
            let = ( (let == 2) ||
                    ( (((unsigned)frame.need & ~c.present) == 0u) &&
                      (d_internal_desc_frames_lacking(&frame,
                                                      &c) ==
                       frame.count) ) ) ? 2 : 1;
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    return let;
}

/**
 * @brief The preposition an adjunct line marks a role with: a passive line's
 *        first in a passive clause, and none of them in an active one; last
 *        given first.
 *
 * @param[in] _grammar  the grammar, with its adjunct lines.
 * @param[in] _role     the role.
 * @param[in] _passive  1 for a passive clause.
 * @return the preposition's symbol, 0 when no line has the role.
 */
static uint32_t
d_internal_desc_frames_adjunct_marker(
    const struct dj_desc_grammar* _grammar,
    uint32_t                      _role,
    int                           _passive
)
{
    // the passive's adjuncts first, then the active's
    for (int pass = _passive ? 1 : 0; pass >= 0; --pass)
    {
        // each line, the last given first, for the role
        for (size_t k = _grammar->adjunct_count; k > 0u; --k)
        {
            if ( (_grammar->adjuncts[k - 1u].role == _role) &&
                 (_grammar->adjuncts[k - 1u].passive == (uint8_t)pass) )
            {
                return _grammar->adjuncts[k - 1u].marker;
            }
        }
    }

    return 0u;
}

/**
 * @brief The preposition to write a role with, as a verb's frames mark it:
 *        none where a frame marks it with itself ("onto>onto") and the
 *        language has a preposition for it, else the first a frame marks it
 *        with that it has ("on>surface"; French's "in>into", dans, as it has
 *        no into; DS129 B), else an adjunct line's, as reading finds it: a
 *        passive line's first in a passive clause, and none in an active
 *        one; last given first.
 *
 * @param[in,out] _session  the session: its symbols.
 * @param[in]     _frames   the verb's frames, "|" between.
 * @param[in]     _role     the role.
 * @param[in]     _passive  1 for a passive clause.
 * @return the preposition's symbol; 0 for the role written as itself.
 */
static uint32_t
d_internal_desc_frames_marker(
    struct dj_desc* _session,
    const char*     _frames,
    uint32_t        _role,
    int             _passive
)
{
    const char*                   role = d_desc_symbol_text(_session,
                                                            _role);
    const size_t                  size = strlen(role);
    struct dj_desc_frame          frame;  // filled before it is read
    uint32_t                      first = 0u;
    const char*                   marker = NULL;  // the first mark's
    size_t                        marker_size = 0u;
    const struct dj_desc_lexicon* layer = NULL;
    int                           own = -1;  // found when first asked

    // each of the verb's frames, between bars, for the role's marker
    for (const char* at = _frames; at != NULL; )
    {
        const char*    bar    = strchr(at,
                                       '|');
        const size_t   span   = (bar != NULL) ? (size_t)(bar - at)
                                              : strlen(at);
        const unsigned listed = (d_desc_internal_frame_read(at,
                                                            span,
                                                            &frame) == 0)
                                    ? frame.count
                                    : 0u;

        // each phrase the frame lists, if it reads, for the role
        for (unsigned m = 0; m < listed; ++m)
        {
            if ( (frame.marks[m].role_size != size) ||
                 (memcmp(frame.marks[m].role,
                         role,
                         size) != 0) )
            {
                continue;
            }

            const int itself = (frame.marks[m].marker_size == size) &&
                               (memcmp(frame.marks[m].marker,
                                       role,
                                       size) == 0);

            // marked with itself: whether the language has the word, found
            // once, as a word's sense is looked for in each entry
            own = ( (itself) &&
                    (own < 0) ) ? (d_desc_internal_find_word(
                                       _session,
                                       role,
                                       D_DESC_CATEGORY_PREP,
                                       &layer) != NULL)
                                : own;

            // marked with itself, and a word of the language's: as it is
            if ( (itself) &&
                 (own > 0) )
            {
                return 0u;
            }

            // marked with itself, a word the language lacks: the next mark
            if (itself)
            {
                continue;
            }

            // the first mark's, kept
            if (marker == NULL)
            {
                marker      = frame.marks[m].marker;
                marker_size = frame.marks[m].marker_size;
            }
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    // its symbol once the role is read no more: a name added may move the
    // role's
    if (marker != NULL)
    {
        first = d_desc_symbol(_session,
                              marker,
                              marker_size);
    }

    // else an adjunct line's
    if (first == 0u)
    {
        first = d_internal_desc_frames_adjunct_marker(&_session->grammar,
                                                      _role,
                                                      _passive);
    }

    return (first == _role) ? 0u : first;
}

/**
 * @brief A clause's phrase written with the preposition its verb's frames
 *        mark its role with (d_internal_desc_frames_marker), where that is
 *        another: in copies of the phrase and the clause
 *        (d_internal_desc_frames_with).
 *
 * @param[in,out] _session  the session: its symbols and scratch.
 * @param[in]     _frames   the clause's verb's frames, "|" between.
 * @param[in]     _clause   the clause.
 * @param[in]     _at       the item's index.
 * @param[in]     _passive  1 for a passive clause.
 * @return the clause, copied or as it was; `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_frames_unmap_item(
    struct dj_desc*            _session,
    const char*                _frames,
    const struct dj_desc_term* _clause,
    size_t                     _at,
    int                        _passive
)
{
    const struct dj_desc_term* item = _clause->items[_at];

    // a phrase: a role, and what it marks
    if ( (item->kind != D_DESC_TERM_LIST)  ||
         (item->count < 2u)                ||
         (item->items[0]->kind != D_DESC_TERM_SYMBOL) )
    {
        return _clause;
    }

    const uint32_t marker =
        d_internal_desc_frames_marker(_session,
                                      _frames,
                                      item->items[0]->symbol,
                                      _passive);

    // a role no frame marks: the clause as it is
    if (marker == 0u)
    {
        return _clause;
    }

    struct dj_desc_term* head = d_desc_internal_term_new(_session->scratch,
                                                         D_DESC_TERM_SYMBOL);

    // a spent arena: no clause
    if (head == NULL)
    {
        return NULL;
    }

    *head        = *item->items[0];
    head->symbol = marker;

    const struct dj_desc_term* phrase = d_internal_desc_frames_with(_session,
                                                                    item,
                                                                    0u,
                                                                    head);

    return (phrase == NULL) ? NULL
        : d_internal_desc_frames_with(_session,
                                      _clause,
                                      _at,
                                      phrase);
}

/**
 * @brief Where a clause has the phrase a frame of its verb's lets be said
 *        first, as an object: a mark with "+" in the phrase's role, "to>to+"
 *        (DS109 C) or "for>for+" (DS117 A).
 *
 * @param[in] _session  the session: its symbols.
 * @param[in] _frames   the verb's frames, "|" between.
 * @param[in] _clause   the clause, its phrases in their roles.
 * @return the phrase's index in the clause, or 0 where it has none.
 */
static size_t
d_internal_desc_frames_dative_at(
    const struct dj_desc*      _session,
    const char*                _frames,
    const struct dj_desc_term* _clause
)
{
    struct dj_desc_frame frame;  // filled before it is read

    // each of the verb's frames, between bars, for a mark with "+"
    for (const char* at = _frames; at != NULL; )
    {
        const char*    bar    = strchr(at,
                                       '|');
        const size_t   span   = (bar != NULL) ? (size_t)(bar - at)
                                              : strlen(at);
        const unsigned listed = (d_desc_internal_frame_read(at,
                                                            span,
                                                            &frame) == 0)
                                    ? frame.count
                                    : 0u;

        // each mark the frame lists with "+", for a phrase in its role
        for (unsigned m = 0; m < listed; ++m)
        {
            // each of the clause's parts, where the mark has "+"
            for (size_t i = 2;
                 ( (frame.marks[m].dative) &&
                   (i < _clause->count) );
                 ++i)
            {
                const struct dj_desc_term* item = _clause->items[i];
                const char*                role = NULL;

                // a phrase: a role, and what it marks
                if ( (item->kind != D_DESC_TERM_LIST)  ||
                     (item->count < 2u)                ||
                     (item->items[0]->kind != D_DESC_TERM_SYMBOL) )
                {
                    continue;
                }

                role = d_desc_symbol_text(_session,
                                          item->items[0]->symbol);

                // the mark's role
                if ( (strlen(role) == frame.marks[m].role_size) &&
                     (memcmp(role,
                             frame.marks[m].role,
                             frame.marks[m].role_size) == 0) )
                {
                    return i;
                }
            }
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    return 0u;
}

/**
 * @brief A receiver said first written as the grammar's receiver says it,
 *        (to X), where its role is another, "for" (DS117 A): "Get me a
 *        number." for (for (pronoun I)).
 *
 * @param[in,out] _session  the session: its symbols and scratch.
 * @param[in]     _clause   the clause.
 * @param[in]     _at       the receiver's index in it.
 * @return the clause, copied or as it was; `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_frames_dative_said(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    size_t                     _at
)
{
    const struct dj_desc_term* item = _clause->items[_at];

    // already "to"
    if (strcmp(d_desc_symbol_text(_session,
                                  item->items[0]->symbol),
               "to") == 0)
    {
        return _clause;
    }

    const struct dj_desc_term* to     = d_desc_term_symbol(_session,
                                                           "to");
    const struct dj_desc_term* phrase = (to == NULL) ? NULL
        : d_internal_desc_frames_with(_session,
                                      item,
                                      0u,
                                      to);

    return (phrase == NULL) ? NULL
        : d_internal_desc_frames_with(_session,
                                      _clause,
                                      _at,
                                      phrase);
}

/**
 * @brief Where the receiver a construction says first is in a clause: the
 *        phrase in the role a frame of its verb's marks with "+", "to>to+"
 *        (DS109 C) or "for>for+" (DS117 A).
 *
 * @param[in] _session  the session: its symbols.
 * @param[in] _x        the construction.
 * @param[in] _verb     the clause's verb's entry, or `NULL`.
 * @param[in] _clause   the clause.
 * @return its index; 0 for a construction that says none first; (size_t)-1
 *         where the clause has none such.
 */
static size_t
d_internal_desc_frames_dative_of(
    const struct dj_desc*              _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_entry*        _verb,
    const struct dj_desc_term*         _clause
)
{
    const size_t at = ( (_x->datives != 0u)  &&
                        (_verb != NULL)      &&
                        (_verb->frames != NULL) )
        ? d_internal_desc_frames_dative_at(_session,
                                           _verb->frames,
                                           _clause)
        : 0u;

    return ( (_x->datives != 0u) &&
             (at == 0u) ) ? (size_t)-1 : at;
}

/*
d_desc_internal_frames_unmap
  The clause where the construction's plan says, and its verb's frames
through the layers; each of its phrases written as they mark its role
(d_internal_desc_frames_unmap_item), and the term around the clause copied
with it (d_internal_desc_frames_with).
*/
const struct dj_desc_term*
d_desc_internal_frames_unmap(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _term,
    const struct dj_desc_entry*        _verb
)
{
    const unsigned                    where  = _x->clause &
                                               D_DESC_CLAUSE_WHERE;
    const struct dj_desc_term* const  clause =
        d_desc_internal_frames_clause(_x,
                                      _term);

    // a term with no clause where its construction says, as it is
    if (clause == NULL)
    {
        return _term;
    }

    const size_t dative = d_internal_desc_frames_dative_of(_session,
                                                           _x,
                                                           _verb,
                                                           clause);

    // a receiver said first only where a frame marks its role with "+":
    // another construction says the clause
    if (dative == (size_t)-1)
    {
        return NULL;
    }

    // a verb with no frames: the term as it is
    if ( (_verb == NULL) ||
         (_verb->frames == NULL) )
    {
        return _term;
    }

    const struct dj_desc_term* said = clause;

    // each of the clause's parts, its role back to its preposition
    for (size_t i = 2;
         ( (said != NULL) &&
           (i < said->count) );
         ++i)
    {
        said = d_internal_desc_frames_unmap_item(
                   _session,
                   _verb->frames,
                   said,
                   i,
                   (_x->clause & D_DESC_CLAUSE_PASSIVE) != 0u);
    }

    // a receiver said first, as the grammar's receiver says it (DS117 A)
    if ( (said != NULL) &&
         (dative != 0u) )
    {
        said = d_internal_desc_frames_dative_said(_session,
                                                  said,
                                                  dative);
    }

    // a spent arena: no term
    if (said == NULL)
    {
        return NULL;
    }

    // nothing written over: the term as it was
    if (said == clause)
    {
        return _term;
    }

    if (where == 1u)
    {
        return said;
    }

    return d_internal_desc_frames_with(_session,
                                       _term,
                                       where - 2u,
                                       said);
}
