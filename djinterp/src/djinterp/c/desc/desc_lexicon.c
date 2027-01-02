/*******************************************************************************
* djinterp [desc]                                                 desc_lexicon.c
*
*   desc's lexicons: entries, every form of each indexed by its key (the form
* lower-cased, its words joined by single spaces), the .lex text read and
* written, and lexicons merged and split. An entry replaced is marked dead, not
* moved, so the index needs no rebuilding; the text written skips it. A verb's
* frame= fields (DS26 A) are read as frames and kept on its entry, "|"
* between, and written back as they were; its refuses= field (DS37 A), the
* phrases any verb may take that it does not, is kept one space apart, its
* to= (DS164 A) is the word said before its infinitive, or a name its
* grammar's lines give one said with none, English's bare (DS207 A), its se=
* (DS170 A) whether it is said with its subject's own pronoun, and its obj=to
* (DS168 A) that its object, with an infinitive, is one given to. A line is
* placed in a .lex text where a person would put it (DS51 B), the rest of the
* text kept byte for byte.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_lexicon.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free, qsort
#include <string.h>  // memchr, memcpy, memcmp, strchr, strcmp, strlen
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                       // uint32_t, uint64_t


//==============================================================================
// 1.  CATEGORIES AND FORMS
//==============================================================================

// dj_internal_desc_categories
//   constant: each category's .lex name, by its number; 0 has none.
static const char* const dj_internal_desc_categories[D_DESC_CATEGORIES] =
{
    "", "noun", "name", "pronoun", "verb", "aux", "adj", "adv", "det",
    "prep", "conj", "wh", "filler", "unit", "particle", "modal", "op"
};

/*
d_desc_internal_category_name
  The category's .lex name in dj_internal_desc_categories; "" past the last, and
for 0.
*/
const char*
d_desc_internal_category_name(
    unsigned _category
)
{
    return (_category < D_DESC_CATEGORIES)
               ? dj_internal_desc_categories[_category] : "";
}

/*
d_desc_internal_category_find
  The categories' names compared with the counted name, byte for byte; 0 for
none.
*/
unsigned
d_desc_internal_category_find(
    const char* _name,
    size_t      _size
)
{
    // each category's name, for the one named
    for (unsigned c = 1; c < D_DESC_CATEGORIES; ++c)
    {
        if ( (strlen(dj_internal_desc_categories[c]) == _size) &&
             (memcmp(dj_internal_desc_categories[c],
                     _name,
                     _size) == 0) )
        {
            return c;
        }
    }

    return 0;
}

/*
d_desc_internal_form_spec
  A form of a category of the language, by its number; `NULL` when the pack
lists none. Form 0, the lemma, is every category's, listed or not: a category
the pack lists no forms for has it alone.
*/
const struct dj_desc_form_spec*
d_desc_internal_form_spec(
    const struct dj_desc_language* _language,
    unsigned                       _category,
    unsigned                       _form
)
{
    // no language, or one with no forms
    if ( (_language == NULL) ||
         (_language->forms == NULL) )
    {
        return NULL;
    }

    // each form of the language, for the one asked
    for (const struct dj_desc_form_spec* spec = _language->forms;
         spec->category != 0u;
         ++spec)
    {
        if ( (spec->category == _category) &&
             (spec->form == _form) )
        {
            return spec;
        }
    }

    return NULL;
}

/*
d_desc_internal_form_named
  A form of a category of the language, by its .lex name, compared byte for
byte; `NULL` when the pack lists none.
*/
const struct dj_desc_form_spec*
d_desc_internal_form_named(
    const struct dj_desc_language* _language,
    unsigned                       _category,
    const char*                    _name,
    size_t                         _size
)
{
    // no language, or one with no forms
    if ( (_language == NULL) ||
         (_language->forms == NULL) )
    {
        return NULL;
    }

    // each form of the language, for the one named
    for (const struct dj_desc_form_spec* spec = _language->forms;
         spec->category != 0u;
         ++spec)
    {
        if ( (spec->category == _category)  &&
             (spec->name != NULL)           &&
             (strlen(spec->name) == _size)  &&
             (memcmp(spec->name,
                     _name,
                     _size) == 0) )
        {
            return spec;
        }
    }

    return NULL;
}

/*
d_desc_internal_form_features
  What a form of an entry is: its form's features, with the entry's own where
the form says nothing (a noun's gender).
*/
dj_desc_features
d_desc_internal_form_features(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form
)
{
    // no entry: no features
    if (_entry == NULL)
    {
        return 0u;
    }

    const struct dj_desc_form_spec* spec =
        d_desc_internal_form_spec(_language,
                                  _entry->category,
                                  _form);

    return d_desc_features_merge(_language,
                                 (spec != NULL) ? spec->features : 0u,
                                 _entry->features);
}

/**
 * @brief Whether an entry has a form: its lemma; one it lists; one its
 *        language's rules make for its category (or its language's own hook
 *        may).
 *        An auxiliary has only those it lists: be's "am", which do has not.
 *
 * @param[in] _language  the language: its hook and its rules.
 * @param[in] _entry     the entry.
 * @param[in] _form      the form.
 * @return 1 when it has it, else 0.
 */
static int
d_internal_desc_has_form(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form
)
{
    // its lemma, a form it lists, or one the language's hook makes
    if ( (_form == D_DESC_WORD_FORM_BASE)  ||
         (_entry->forms[_form] != NULL)    ||
         (_language->inflect != NULL) )
    {
        return 1;
    }

    // no rules to make one
    if ( (_language->morphology == NULL) ||
         (_language->morphology->sets == NULL) )
    {
        return 0;
    }

    // each rule set, for one that makes the form for the category
    for (const struct dj_desc_rule_set* set = _language->morphology->sets;
         set->category != 0u;
         ++set)
    {
        if ( (set->category == _entry->category)  &&
             (set->form == _form)                 &&
             (set->reverse == D_DESC_RULES_TO_FORM) )
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_internal_form_choose
  The form of an entry that says the features wanted: of the forms the entry has
that agree with them, the one that says the most of them, and of those the
first. A dimension both say counts 2 for the form, and one the form says that is
not wanted counts -1 against it, so the plainest form that says what is wanted
is chosen. Form 0 when none agrees. Writing chooses so, and reading agreement
asks whether the form read is the one writing would choose.
*/
unsigned
d_desc_internal_form_choose(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    dj_desc_features               _wanted
)
{
    unsigned                          best       = 0u;
    int                               best_score = -1;

    // no entry, no language, no forms, or no layout
    if ( (_entry == NULL)            ||
         (_language == NULL)         ||
         (_language->forms == NULL)  ||
         (_language->layout == NULL) )
    {
        return 0u;
    }

    const dj_desc_features* dimensions = _language->layout->dims;

    // each form of the entry's category it has
    for (const struct dj_desc_form_spec* spec = _language->forms;
         spec->category != 0u;
         ++spec)
    {
        if ( (spec->category != _entry->category) ||
             (!d_internal_desc_has_form(_language,
                                        _entry,
                                        spec->form)) )
        {
            continue;
        }

        const dj_desc_features have = d_desc_features_merge(_language,
                                                            spec->features,
                                                            _entry->features);

        // a form that disagrees with what is wanted
        if (!d_desc_features_agree(_language,
                                   have,
                                   _wanted))
        {
            continue;
        }

        // a dimension said by both counts for the form; one the form says
        // and the wanted does not counts against it, so the plainest form
        // that says what is wanted is chosen
        int score = 0;

        // each dimension, scored
        for (size_t d = 0; d < D_DESC_DIMENSIONS; ++d)
        {
            if (dimensions[d] == 0u)
            {
                continue;
            }

            // said by both: for the form
            if ( ((spec->features & dimensions[d]) != 0u) &&
                 ((_wanted & dimensions[d]) != 0u) )
            {
                score += 2;
            }
            else if ( ((spec->features & dimensions[d]) != 0u) &&
                      ((_wanted & dimensions[d]) == 0u) )
            {
                score -= 1;
            }
        }

        // the best so far; the first on a tie
        if (score > best_score)
        {
            best_score = score;
            best       = spec->form;
        }
    }

    return best;
}


//==============================================================================
// 2.  FEATURES
//==============================================================================

/**
 * @brief The language's layout of features; with no language, or none with a
 *        layout, a layout of no fields.
 *
 * @param[in] _language  the language, or `NULL`.
 * @return the layout, never `NULL`.
 */
static const struct dj_desc_layout*
d_internal_desc_layout(
    const struct dj_desc_language* _language
)
{
    static const struct dj_desc_layout none =
    {
        0u, 0u, 0u, { 0u }, NULL, 0u
    };

    return ( (_language != NULL) &&
             (_language->layout != NULL) )
               ? _language->layout : &none;
}

/*
d_desc_features_agree
  D_DESC_AGREE over the language's layout: each field both say must say the
same.
*/
int
d_desc_features_agree(
    const struct dj_desc_language* _language,
    dj_desc_features               _a,
    dj_desc_features               _b
)
{
    const struct dj_desc_layout* l = d_internal_desc_layout(_language);

    return D_DESC_AGREE(_a,
                        _b,
                        l->fields,
                        l->lo,
                        l->hi) ? 1 : 0;
}

/*
d_desc_features_merge
  _a's fields, and for each dimension _a says nothing of, _b's.
*/
dj_desc_features
d_desc_features_merge(
    const struct dj_desc_language* _language,
    dj_desc_features               _a,
    dj_desc_features               _b
)
{
    const struct dj_desc_layout*   l   = d_internal_desc_layout(_language);
    dj_desc_features               out = _a & l->fields;

    // each dimension _a leaves unsaid: _b's
    for (size_t d = 0; d < D_DESC_DIMENSIONS; ++d)
    {
        if ( (l->dims[d] != 0u) &&
             ((_a & l->dims[d]) == 0u) )
        {
            out |= (_b & l->dims[d]);
        }
    }

    return out;
}

/*
d_desc_internal_features_say
  Each dimension _want says, _features say the same; one _want says nothing of
is not looked at.
*/
int
d_desc_internal_features_say(
    const struct dj_desc_language* _language,
    dj_desc_features               _features,
    dj_desc_features               _want
)
{
    const struct dj_desc_layout* l = d_internal_desc_layout(_language);

    // each dimension wanted, said so
    for (size_t d = 0; d < D_DESC_DIMENSIONS; ++d)
    {
        if ( ((_want & l->dims[d]) != 0u) &&
             ((_features & l->dims[d]) != (_want & l->dims[d])) )
        {
            return 0;
        }
    }

    return 1;
}

/*
d_desc_dimension
  A dimension's mask in the language's layout; 0 past the last.
*/
dj_desc_features
d_desc_dimension(
    const struct dj_desc_language* _language,
    unsigned                       _dimension
)
{
    return (_dimension < D_DESC_DIMENSIONS)
               ? d_internal_desc_layout(_language)->dims[_dimension] : 0u;
}

/*
d_desc_features_read
  Names joined by '.', each the layout's: each sets its field, a later one over
an earlier. A name the layout does not have refuses the text, _out not written;
a language with no names reads only the empty text.
*/
int
d_desc_features_read(
    const struct dj_desc_language* _language,
    const char*                    _names,
    size_t                         _size,
    dj_desc_features*              _out
)
{
    dj_desc_features features = 0u;
    size_t           at       = 0;
    size_t           end      = 0u;
    size_t           k        = 0u;

    const struct dj_desc_feature_name* names =
        d_internal_desc_layout(_language)->names;

    // a language with no feature names reads only nothing
    if (names == NULL)
    {
        return (_size == 0u) ? 0 : -1;
    }

    // each name between the dots
    while (at < _size)
    {
        // up to the next dot
        for (end = at;
             ( (end < _size) &&
               (_names[end] != '.') );
             ++end)
        {
        }

        // the language's feature names, for this one
        for (k = 0; names[k].name != NULL; ++k)
        {
            if ( (strlen(names[k].name) == end - at) &&
                 (memcmp(names[k].name,
                         _names + at,
                         end - at) == 0) )
            {
                break;
            }
        }

        // a name it has not
        if (names[k].name == NULL)
        {
            return -1;
        }

        features = (features & ~names[k].mask) | names[k].value;
        at       = end + 1u;
    }

    // the features, where asked
    if (_out != NULL)
    {
        *_out = features;
    }

    return 0;
}

/*
d_desc_features_write
  Each of the layout's names whose value the features have, in the layout's
order, joined by '.'. It answers the bytes the text needs, the NUL aside, as
snprintf counts them, and what fits is always terminated.
*/
size_t
d_desc_features_write(
    const struct dj_desc_language* _language,
    dj_desc_features               _features,
    char*                          _out,
    size_t                         _capacity
)
{
    size_t at = 0;

    const struct dj_desc_feature_name* names =
        d_internal_desc_layout(_language)->names;

    // an empty text first
    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    // each feature name the features say
    for (size_t k = 0;
         ( (names != NULL) &&
           (names[k].name != NULL) );
         ++k)
    {
        if ((_features & names[k].mask) != names[k].value)
        {
            continue;
        }

        const size_t n = strlen(names[k].name);

        // a dot between names
        if ( (at != 0u) &&
             (at + 1u < _capacity) )
        {
            _out[at] = '.';
        }

        at += (at != 0u) ? 1u : 0u;

        // the name, where it fits
        if (at + n < _capacity)
        {
            memcpy(_out + at,
                   names[k].name,
                   n);
            _out[at + n] = '\0';
        }
        else if (_capacity != 0u)
        {
            _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
        }

        at += n;
    }

    return at;
}


//==============================================================================
// 3.  MAKING AND FREEING
//==============================================================================

/*
d_desc_lexicon_new
  A lexicon for the language, its own arena holding its texts, its name copied
there, and an index of 64 buckets, all empty; its frames may list as many
phrases as D_CFG_DESC_FRAME_PHRASES. Memory that cannot be had frees what was
made: `NULL`.
*/
struct dj_desc_lexicon*
d_desc_lexicon_new(
    const struct dj_desc_language* _language,
    const char*                    _name
)
{
    // no language
    if (_language == NULL)
    {
        return NULL;
    }

    struct dj_desc_lexicon* lexicon =
        (struct dj_desc_lexicon*)malloc(sizeof(*lexicon));

    // no memory for the lexicon
    if (lexicon == NULL)
    {
        return NULL;
    }

    memset(lexicon,
           0,
           sizeof(*lexicon));
    lexicon->object.meta   = &dj_desc_lexicon_meta;
    lexicon->language      = _language;
    lexicon->frame_phrases = (uint8_t)D_DESC_FRAME_MARKS;
    (void)d_arena_init(&lexicon->arena,
                       NULL);
    lexicon->name =
        d_desc_internal_arena_text(&lexicon->arena,
                                   (_name != NULL) ? _name : "",
                                   (_name != NULL) ? strlen(_name) : 0u);
    lexicon->bucket_count = 64;
    lexicon->buckets = (uint32_t*)malloc(sizeof(uint32_t) * 64u);

    // no memory for its name or its buckets
    if ( (lexicon->name == NULL) ||
         (lexicon->buckets == NULL) )
    {
        d_desc_lexicon_free(lexicon);

        return NULL;
    }

    // each bucket empty
    for (size_t i = 0; i < 64u; ++i)
    {
        lexicon->buckets[i] = D_DESC_NO_ITEM;
    }

    return lexicon;
}

/*
d_desc_lexicon_free
  The entries, their dead marks, the index and the arena, then the lexicon.
`NULL` is left alone.
*/
void
d_desc_lexicon_free(
    struct dj_desc_lexicon* _lexicon
)
{
    // nothing to free
    if (_lexicon == NULL)
    {
        return;
    }

    free(_lexicon->entries);
    free(_lexicon->dead);
    free(_lexicon->items);
    free(_lexicon->buckets);
    d_arena_release(&_lexicon->arena);
    free(_lexicon);

    return;
}


//==============================================================================
// 4.  THE INDEX
//==============================================================================

/**
 * @brief A text as the index keys it: lower-cased (d_desc_internal_fold), a run
 *        of spaces and tabs one space, none before the first word.
 *
 * @param[in]  _text      the text.
 * @param[in]  _size      its size in bytes.
 * @param[out] _out       the key, terminated; what fits is never cut inside a
 *                        character.
 * @param[in]  _capacity  its size in bytes.
 * @param[out] _words     how many words it has.
 * @return its length, as snprintf counts it.
 */
static size_t
d_internal_desc_key(
    const char* _text,
    size_t      _size,
    char*       _out,
    size_t      _capacity,
    uint16_t*   _words
)
{
    size_t i     = 0;
    size_t n     = 0;
    size_t w = 0u;
    int    space = 0;

    *_words = 1;

    // an empty key first
    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    // each character: spaces made one, the rest folded
    for (; i < _size; i += w)
    {
        w = d_desc_internal_char_at(_text,
                                    _size,
                                    i,
                                    NULL);

        // a space or tab: noted
        if ( (_text[i] == ' ') ||
             (_text[i] == '\t') )
        {
            space = 1;

            continue;
        }

        // a space between words: one, where it fits
        if ( (space != 0) &&
             (n != 0u) )
        {
            if (n + 1u < _capacity)
            {
                _out[n]      = ' ';
                _out[n + 1u] = '\0';
            }

            ++n;
            ++*_words;
        }

        space = 0;

        // the character, lowered, where it fits
        if (n + w < _capacity)
        {
            d_desc_internal_fold(_text + i,
                                 w,
                                 _out + n);
            _out[n + w] = '\0';
        }

        n += w;
    }

    return n;
}

/**
 * @brief The index's buckets doubled, every item hashed into them again.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @return 0, or -1 when the memory cannot be had, the index as it was.
 */
static int
d_internal_desc_rehash(
    struct dj_desc_lexicon* _lexicon
)
{
    size_t    count = _lexicon->bucket_count * 2u;

    uint32_t* buckets = (uint32_t*)malloc(sizeof(uint32_t) * count);

    // no memory for the buckets
    if (buckets == NULL)
    {
        return -1;
    }

    // each bucket empty
    for (size_t i = 0; i < count; ++i)
    {
        buckets[i] = D_DESC_NO_ITEM;
    }

    // each item, hashed into the new buckets
    for (size_t i = 0; i < _lexicon->item_count; ++i)
    {
        const size_t b = (size_t)(_lexicon->items[i].hash & (count - 1u));
        _lexicon->items[i].next = buckets[b];
        buckets[b] = (uint32_t)i;
    }

    free(_lexicon->buckets);
    _lexicon->buckets      = buckets;
    _lexicon->bucket_count = count;

    return 0;
}

/**
 * @brief One form of an entry into the index, by its key.
 *
 * @note A form already indexed for the entry once (an invariant plural) is not
 *       again. The buckets double when the items pass twice their count.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @param[in]     _form     the form, terminated.
 * @param[in]     _entry    the entry's index.
 * @param[in]     _which    the form's number.
 * @return 0, also for a form whose key is empty; -1 for a key of 256 bytes or
 *         more, or memory that cannot be had.
 */
static int
d_internal_desc_index(
    struct dj_desc_lexicon* _lexicon,
    const char*             _form,
    uint32_t                _entry,
    uint16_t                _which
)
{
    struct dj_desc_index_item*   grown = NULL;
    char                         key[256] = { 0 };
    uint16_t                     words = 0u;

    size_t size = d_internal_desc_key(_form,
                                      strlen(_form),
                                      key,
                                      sizeof(key),
                                      &words);

    // an empty form is not indexed; one too long is refused
    if ( (size == 0u) ||
         (size >= sizeof(key)) )
    {
        return (size == 0u) ? 0 : -1;
    }

    // a form already indexed for this entry (an invariant plural) once
    size_t b = (size_t)(d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                             key,
                                             size) &
                        (_lexicon->bucket_count - 1u));

    // the bucket's items, for the same form indexed already
    for (uint32_t i = _lexicon->buckets[b];
         i != D_DESC_NO_ITEM;
         i = _lexicon->items[i].next)
    {
        // the same entry, form and text
        if ( (_lexicon->items[i].entry == _entry)  &&
             (_lexicon->items[i].form == _which)   &&
             (_lexicon->items[i].size == size)     &&
             (memcmp(_lexicon->items[i].key,
                     key,
                     size) == 0) )
        {
            return 0;
        }
    }

    // the items full: their room doubled
    if (_lexicon->item_count == _lexicon->item_capacity)
    {
        size  = (_lexicon->item_capacity == 0u) ? 64u
                                                : _lexicon->item_capacity * 2u;
        grown = (struct dj_desc_index_item*)realloc(_lexicon->items,
                                                    sizeof(*grown) * size);

        if (grown == NULL)
        {
            return -1;
        }

        _lexicon->items         = grown;
        _lexicon->item_capacity = size;
        size = d_internal_desc_key(_form,
                                   strlen(_form),
                                   key,
                                   sizeof(key),
                                   &words);
    }

    struct dj_desc_index_item* item = &_lexicon->items[_lexicon->item_count];
    item->key   = d_desc_internal_arena_text(&_lexicon->arena,
                                             key,
                                             size);
    item->size  = (uint32_t)size;
    item->hash  = d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                       key,
                                       size);
    item->entry = _entry;
    item->form  = _which;
    item->words = words;

    // no memory for the key
    if (item->key == NULL)
    {
        return -1;
    }

    b = (size_t)(item->hash & (_lexicon->bucket_count - 1u));
    item->next = _lexicon->buckets[b];
    _lexicon->buckets[b] = (uint32_t)_lexicon->item_count;
    ++_lexicon->item_count;

    // the most words a key has
    if (words > _lexicon->words_most)
    {
        _lexicon->words_most = words;
    }

    // more than two items a bucket: the buckets doubled
    if (_lexicon->item_count > _lexicon->bucket_count * 2u)
    {
        return d_internal_desc_rehash(_lexicon);
    }

    return 0;
}


//==============================================================================
// 5.  ADDING
//==============================================================================

/**
 * @brief Whether two entries of one word say one thing one way: the same
 *        sense, its sense= or else its lemma (DS181 A), and the same to=, or
 *        neither one (DS206 A: French's "arrêter de" and "s'arrêter pour").
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return 1 when they do, else 0.
 */
static int
d_internal_desc_entry_like(
    const struct dj_desc_entry* _a,
    const struct dj_desc_entry* _b
)
{
    const char* const a = (_a->sense != NULL) ? _a->sense : _a->lemma;
    const char* const b = (_b->sense != NULL) ? _b->sense : _b->lemma;

    return ( (strcmp(a,
                     b) == 0) &&
             (d_desc_internal_to_same(_a,
                                      _b)) );
}

/**
 * @brief An entry the lexicon holds and has not replaced, by its lemma's key
 *        and its category, and its sense and its to= where one of another
 *        entry's is asked.
 *
 * @param[in] _lexicon   the lexicon.
 * @param[in] _lemma     the lemma, compared as d_desc_internal_same_word
 *                       compares.
 * @param[in] _category  the category, or 0 for any.
 * @param[in] _like      an entry whose sense, its sense= or else its lemma,
 *                       and whose to= it has, byte for byte (DS181 A, DS206
 *                       A); `NULL` for any, one written and never read only
 *                       where there is no other (DS191 A).
 * @return the entry's index, or -1 for none.
 */
static long
d_internal_desc_find_live(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _lemma,
    unsigned                      _category,
    const struct dj_desc_entry*   _like
)
{
    // filled before it is read, on the reading path: not zeroed
    char     key[256];
    uint16_t words = 0u;
    long     said  = -1;
    const struct dj_desc_entry* entry = NULL;

    const size_t size = d_internal_desc_key(_lemma,
                                            strlen(_lemma),
                                            key,
                                            sizeof(key),
                                            &words);

    // a lemma too long for a key
    if (size >= sizeof(key))
    {
        return -1;
    }

    const uint64_t hash = d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                               key,
                                               size);

    // the bucket's items, for a live base form
    for (uint32_t i = _lexicon->buckets[hash & (_lexicon->bucket_count - 1u)];
         i != D_DESC_NO_ITEM;
         i = _lexicon->items[i].next)
    {
        // another hash, not a base form, a dead entry, or another key
        if ( (_lexicon->items[i].hash != hash)                   ||
             (_lexicon->items[i].form != D_DESC_WORD_FORM_BASE)  ||
             (_lexicon->dead[_lexicon->items[i].entry] != 0u) )
        {
            continue;
        }

        entry = &_lexicon->entries[_lexicon->items[i].entry];

        // of the category asked, the same lemma, and the sense and to= asked
        if ( ((_category == 0u) ||
              (entry->category == _category))     &&
             (d_desc_internal_same_word(entry->lemma,
                                        _lemma))  &&
             ( (_like == NULL) ||
               (d_internal_desc_entry_like(entry,
                                           _like)) ) )
        {
            // read as well as written, or of the sense asked
            if ( (_like != NULL) ||
                 ((entry->flags & D_DESC_FLAG_SAY) == 0u) )
            {
                return (long)_lexicon->items[i].entry;
            }

            said = (long)_lexicon->items[i].entry;
        }
    }

    return said;
}

/**
 * @brief A text copied into the lexicon's arena.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @param[in]     _text     the text, or `NULL`.
 * @param[in,out] _failed   set to 1 when the arena could not meet it; left as
 *                          it was otherwise.
 * @return the copy, or `NULL` for `NULL` and for a copy that failed.
 */
static const char*
d_internal_desc_copy(
    struct dj_desc_lexicon* _lexicon,
    const char*             _text,
    int*                    _failed
)
{
    // no text: none
    if (_text == NULL)
    {
        return NULL;
    }

    const char* copy = d_desc_internal_arena_text(&_lexicon->arena,
                                                  _text,
                                                  strlen(_text));

    // no memory: noted
    if (copy == NULL)
    {
        *_failed = 1;
    }

    return copy;
}

/**
 * @brief Room for one entry more: the entries and their dead marks grown
 *        together, to 32 first and twice as many after.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @return 0, or -1 when memory cannot be had; what was grown is kept.
 */
static int
d_internal_desc_lexicon_grow(
    struct dj_desc_lexicon* _lexicon
)
{
    size_t capacity = 0u;

    // room still: nothing to do
    if (_lexicon->count != _lexicon->capacity)
    {
        return 0;
    }

    capacity = (_lexicon->capacity == 0u) ? 32u : _lexicon->capacity * 2u;
    struct dj_desc_entry* grown =
        (struct dj_desc_entry*)realloc(_lexicon->entries,
                                       sizeof(*grown) * capacity);

    // no memory for the entries
    if (grown == NULL)
    {
        return -1;
    }

    _lexicon->entries = grown;
    uint8_t* dead = (uint8_t*)realloc(_lexicon->dead,
                                      capacity);

    // no memory for their dead marks
    if (dead == NULL)
    {
        return -1;
    }

    _lexicon->dead     = dead;
    _lexicon->capacity = capacity;

    return 0;
}

/**
 * @brief Indexes every form an entry's category has, the entry's own or the
 *        rule's, and its other spelling where its language spells it two
 *        ways (DS173 A); a form too long for 256 bytes, or empty, is not
 *        indexed.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @param[in]     _index    the entry, by its place.
 * @return 0, or -1 when memory cannot be had.
 */
static int
d_internal_desc_index_forms(
    struct dj_desc_lexicon* _lexicon,
    uint32_t                _index
)
{
    const struct dj_desc_entry*   entry = &_lexicon->entries[_index];
    char                          form[256] = { 0 };

    // each form of the entry
    for (unsigned f = 0; f < D_DESC_FORMS; ++f)
    {
        // a form its category has not, or one too long
        if ( ( (f != D_DESC_WORD_FORM_BASE) &&
               (d_desc_internal_form_spec(_lexicon->language,
                                          entry->category,
                                          f) == NULL) ) ||
             (d_desc_lexicon_form(_lexicon,
                                  entry,
                                  f,
                                  form,
                                  sizeof(form)) >= sizeof(form)) )
        {
            continue;
        }

        // a form that cannot be indexed
        if ( (form[0] != '\0') &&
             (d_internal_desc_index(_lexicon,
                                    form,
                                    _index,
                                    (uint16_t)f) != 0) )
        {
            return -1;
        }

        const size_t other = d_desc_lexicon_form_other(_lexicon,
                                                       entry,
                                                       f,
                                                       form,
                                                       sizeof(form));

        // its other spelling, read as the form is: "paye" as "paie"
        if ( (other != 0u)           &&
             (other < sizeof(form))  &&
             (d_internal_desc_index(_lexicon,
                                    form,
                                    _index,
                                    (uint16_t)f) != 0) )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief How many words a list holds, one space or more apart.
 *
 * @param[in] _list  the list, or NULL.
 * @param[in] _size  its size in bytes.
 * @return the count; 0 for none.
 */
static size_t
d_internal_desc_words_in(
    const char* _list,
    size_t      _size
)
{
    size_t count = 0u;

    // each byte that starts a word
    for (size_t at = 0u; at < _size; ++at)
    {
        count += ( (_list[at] != ' ') &&
                   ( (at == 0u) ||
                     (_list[at - 1u] == ' ') ) ) ? 1u : 0u;
    }

    return count;
}

/**
 * @brief Whether an entry's frames and refuses= are within its lexicon's
 *        limit (DS67 A): each frame reads, and lists no more phrases than the
 *        lexicon takes, and refuses= names no more words.
 *
 * @param[in] _lexicon  the lexicon: its limit.
 * @param[in] _frames   the frames, "|" between, or NULL for none.
 * @param[in] _refuses  the words refused, or NULL for none.
 * @return 1 when they are, else 0.
 */
static int
d_internal_desc_frames_within(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _frames,
    const char*                   _refuses
)
{
    struct dj_desc_frame frame;  // filled before it is read
    int                  within = 1;

    // each frame, between bars, while those before it are within
    for (const char* at = _frames;
         (at != NULL) &&
         within;
         )
    {
        const char*  bar  = strchr(at,
                                   '|');
        const size_t size = (bar != NULL) ? (size_t)(bar - at) : strlen(at);

        within = ( (d_desc_internal_frame_phrases(
                        at,
                        size) <= _lexicon->frame_phrases) &&
                   (d_desc_internal_frame_read(at,
                                               size,
                                               &frame) == 0) );
        at     = (bar != NULL) ? bar + 1 : NULL;
    }

    return ( (within) &&
             ( (_refuses == NULL) ||
               (d_internal_desc_words_in(_refuses,
                                         strlen(_refuses)) <=
                _lexicon->frame_phrases) ) );
}

/*
d_desc_lexicon_add
  An entry whose frames or refuses= are past the lexicon's limit, or whose
frames do not read, is refused (d_internal_desc_frames_within). One whose lemma
and category the lexicon holds already is kept (1), or replaced under
D_DESC_POLICY_REPLACE: the old one is marked dead, not moved; under
D_DESC_POLICY_SENSE, one of its lemma, category, sense and to= is replaced so,
and one of another sense, or of another word before its infinitive, is another
entry beside it (DS181 A, DS206 A). The new one is copied in
(d_internal_desc_lexicon_grow), its texts into the lexicon's arena, and every
form its category has, the entry's own or the rule's, is indexed
(d_internal_desc_index_forms).
*/
int
d_desc_lexicon_add(
    struct dj_desc_lexicon*     _lexicon,
    const struct dj_desc_entry* _entry,
    unsigned                    _policy
)
{
    int                     failed = 0;

    // a lexicon, and an entry with a lemma and a category, its frames within
    // the lexicon's limit
    if ( (_lexicon == NULL)                       ||
         (_entry == NULL)                         ||
         (_entry->lemma == NULL)                  ||
         (_entry->lemma[0] == '\0')               ||
         (_entry->category == 0u)                 ||
         (_entry->category >= D_DESC_CATEGORIES)  ||
         (!d_internal_desc_frames_within(_lexicon,
                                         _entry->frames,
                                         _entry->refuses)) )
    {
        return -1;
    }

    const int  sense = (_policy == D_DESC_POLICY_SENSE);
    const long there = d_internal_desc_find_live(
                           _lexicon,
                           _entry->lemma,
                           _entry->category,
                           (sense) ? _entry : NULL);

    // an entry with the same lemma and category, and the same sense and to=
    // where the policy asks it
    if (there >= 0)
    {
        // kept as it was, unless the policy replaces it
        if ( (_policy != D_DESC_POLICY_REPLACE) &&
             (!sense) )
        {
            return 1;
        }

        _lexicon->dead[there] = 1;
        --_lexicon->live;
    }

    // no memory for another entry
    if (d_internal_desc_lexicon_grow(_lexicon) != 0)
    {
        return -1;
    }

    const uint32_t index = (uint32_t)_lexicon->count;
    struct dj_desc_entry* entry = &_lexicon->entries[index];
    *entry       = *_entry;
    entry->lemma = d_internal_desc_copy(_lexicon,
                                        _entry->lemma,
                                        &failed);

    // each form it lists, copied
    for (unsigned f = 0; f < D_DESC_FORMS; ++f)
    {
        entry->forms[f] = d_internal_desc_copy(_lexicon,
                                               _entry->forms[f],
                                               &failed);
    }

    entry->sense  = d_internal_desc_copy(_lexicon,
                                         _entry->sense,
                                         &failed);
    entry->domain = d_internal_desc_copy(_lexicon,
                                         _entry->domain,
                                         &failed);
    entry->gloss  = d_internal_desc_copy(_lexicon,
                                         _entry->gloss,
                                         &failed);
    entry->frames = d_internal_desc_copy(_lexicon,
                                         _entry->frames,
                                         &failed);
    entry->refuses = d_internal_desc_copy(_lexicon,
                                          _entry->refuses,
                                          &failed);
    entry->to      = d_internal_desc_copy(_lexicon,
                                          _entry->to,
                                          &failed);

    // no memory for a copy
    if (failed)
    {
        return -1;
    }

    _lexicon->dead[index] = 0;
    ++_lexicon->count;
    ++_lexicon->live;
    _lexicon->framed += (entry->frames != NULL) ? 1u : 0u;

    return d_internal_desc_index_forms(_lexicon,
                                       index);
}

/*
d_desc_lexicon_set_frame_phrases
  0 is D_DESC_FRAME_MARKS, the knob's. A limit past it is refused, since no
frame read has room for more; so is one that an entry the lexicon holds is
past (d_internal_desc_frames_within), the limit then left as it was.
*/
int
d_desc_lexicon_set_frame_phrases(
    struct dj_desc_lexicon* _lexicon,
    unsigned                _phrases
)
{
    const unsigned phrases = (_phrases != 0u) ? _phrases : D_DESC_FRAME_MARKS;

    // a lexicon, and a limit the frames read have room for
    if ( (_lexicon == NULL) ||
         (phrases > D_DESC_FRAME_MARKS) )
    {
        return -1;
    }

    const uint8_t was = _lexicon->frame_phrases;

    _lexicon->frame_phrases = (uint8_t)phrases;

    // each live entry held to the new limit; one past it keeps the old
    for (size_t i = 0; i < _lexicon->count; ++i)
    {
        if ( (_lexicon->dead[i] == 0u) &&
             (!d_internal_desc_frames_within(_lexicon,
                                             _lexicon->entries[i].frames,
                                             _lexicon->entries[i].refuses)) )
        {
            _lexicon->frame_phrases = was;

            return -1;
        }
    }

    return 0;
}

/*
d_desc_lexicon_frame_phrases
  The limit the lexicon keeps; 0 for none.
*/
unsigned
d_desc_lexicon_frame_phrases(
    const struct dj_desc_lexicon* _lexicon
)
{
    return (_lexicon != NULL) ? (unsigned)_lexicon->frame_phrases : 0u;
}

/*
d_desc_lexicon_form
  d_desc_internal_entry_form, in the lexicon's language; with no lexicon, an
empty text and 0.
*/
size_t
d_desc_lexicon_form(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_entry*   _entry,
    unsigned                      _form,
    char*                         _out,
    size_t                        _capacity
)
{
    // no lexicon: an empty form
    if (_lexicon == NULL)
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    return d_desc_internal_entry_form(_lexicon->language,
                                      _entry,
                                      _form,
                                      _out,
                                      _capacity);
}

/*
d_desc_lexicon_form_other
  d_desc_internal_entry_form_other, in the lexicon's language; with no lexicon,
an empty text and 0.
*/
size_t
d_desc_lexicon_form_other(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_entry*   _entry,
    unsigned                      _form,
    char*                         _out,
    size_t                        _capacity
)
{
    // no lexicon: no form
    if (_lexicon == NULL)
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    return d_desc_internal_entry_form_other(_lexicon->language,
                                            _entry,
                                            _form,
                                            _out,
                                            _capacity);
}

/*
d_desc_internal_entry_form
  An entry's form, as its language writes it: the one it lists, or the rule's
(d_desc_inflect); 0 and an empty text for a form its category does not have. It
answers the bytes the form needs, as snprintf counts them.
*/
size_t
d_desc_internal_entry_form(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
)
{
    // no language, no entry, or no such form
    if ( (_language == NULL)  ||
         (_entry == NULL)     ||
         (_form >= D_DESC_FORMS) )
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    const char* given = (_form == D_DESC_WORD_FORM_BASE) ? _entry->lemma
                                                         : _entry->forms[_form];

    // a form its category does not have, unless the entry lists it
    if ( (given == NULL)                   &&
         (_form != D_DESC_WORD_FORM_BASE)  &&
         (d_desc_internal_form_spec(_language,
                                    _entry->category,
                                    _form) == NULL) )
    {
        // a form it has not: empty
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    if (given == NULL)
    {
        return d_desc_inflect(_language,
                              _entry,
                              _form,
                              _out,
                              _capacity);
    }

    const size_t size = strlen(given);

    // the form, where it fits
    if (_capacity != 0u)
    {
        memcpy(_out,
               given,
               (size < _capacity) ? size : _capacity - 1u);
        _out[(size < _capacity) ? size : _capacity - 1u] = '\0';
    }

    return size;
}

/*
d_desc_internal_entry_form_other
  A form the entry lists, its lemma among them, is spelled one way; one its
category does not have is none; else d_desc_inflect_other's.
*/
size_t
d_desc_internal_entry_form_other(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
)
{
    // no language, no entry, a form it lists, or one it has not: none
    if ( (_language == NULL)               ||
         (_entry == NULL)                  ||
         (_form == D_DESC_WORD_FORM_BASE)  ||
         (_form >= D_DESC_FORMS)           ||
         (_entry->forms[_form] != NULL)    ||
         (d_desc_internal_form_spec(_language,
                                    _entry->category,
                                    _form) == NULL) )
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    return d_desc_inflect_other(_language,
                                _entry,
                                _form,
                                _out,
                                _capacity);
}


//==============================================================================
// 6.  THE .LEX TEXT
//==============================================================================

// dj_internal_desc_field
//   struct: a field of a .lex line, where it stands in the line.
struct dj_internal_desc_field
{
    const char* text;  // its first byte
    size_t      size;  // its size in bytes
};

// dj_internal_desc_flag_names
//   constant: each flag's .lex name, by its bit: D_DESC_FLAG_AN is bit 0.
static const char* const dj_internal_desc_flag_names[] =
{
    "an", "a", "invariant", "plural-only", "mass", "the", "double",
    "function", "spelled", "aspirate", "ungraded", "more", "state",
    "familiar", "unaccusative", "read", "say", "clitic", "person", NULL
};

/*
d_desc_internal_flag_find
  The flags' names compared with the counted name, byte for byte; 0 for none.
*/
unsigned
d_desc_internal_flag_find(
    const char* _name,
    size_t      _size
)
{
    // each flag's name, for the one named
    for (unsigned k = 0; dj_internal_desc_flag_names[k] != NULL; ++k)
    {
        if ( (strlen(dj_internal_desc_flag_names[k]) == _size) &&
             (memcmp(dj_internal_desc_flag_names[k],
                     _name,
                     _size) == 0) )
        {
            return 1u << k;
        }
    }

    return 0u;
}

/**
 * @brief A .lex line's fields: a word, a quoted text, or key="quoted text",
 *        each up to a space or a tab outside quotes; a '#' where a field would
 *        start ends the line.
 *
 * @param[in]  _line      the line.
 * @param[in]  _size      its size in bytes.
 * @param[out] _out       the fields.
 * @param[in]  _capacity  how many _out holds.
 * @param[out] _unended   1 when a field's quote is not closed, else 0.
 * @return how many fields, or _capacity + 1 when the line has more.
 */
static size_t
d_internal_desc_fields(
    const char*                    _line,
    size_t                         _size,
    struct dj_internal_desc_field* _out,
    size_t                         _capacity,
    int*                           _unended
)
{
    size_t i = 0;
    size_t n = 0;

    *_unended = 0;

    // each field of the line
    while (i < _size)
    {
        // the spaces before it
        while ( (i < _size) &&
                ((_line[i] == ' ') ||
                 (_line[i] == '\t')) )
        {
            ++i;
        }

        // the line's end, or a comment
        if ( (i >= _size) ||
             (_line[i] == '#') )
        {
            break;
        }

        // too many fields
        if (n >= _capacity)
        {
            return _capacity + 1u;
        }

        const size_t start = i;
        int quoted = 0;

        // up to a space outside quotes
        while (i < _size)
        {
            if (_line[i] == '"')
            {
                quoted = !quoted;
            }
            else if ( (!quoted) &&
                      ((_line[i] == ' ') ||
                       (_line[i] == '\t')) )
            {
                break;
            }

            ++i;
        }

        *_unended    = *_unended ||
                       quoted;
        _out[n].text = _line + start;
        _out[n].size = i - start;
        ++n;
    }

    return n;
}

/**
 * @brief A field's text copied into the lexicon's arena, its quotes taken off
 *        when it has them.
 *
 * @param[in,out] _lexicon  the lexicon.
 * @param[in]     _text     the text.
 * @param[in]     _size     its size in bytes.
 * @return the copy, or `NULL` when the arena could not meet it.
 */
static char*
d_internal_desc_unquote(
    struct dj_desc_lexicon* _lexicon,
    const char*             _text,
    size_t                  _size
)
{
    // a quoted value: its escapes undone
    if ( (_size >= 2u)      &&
         (_text[0] == '"')  &&
         (_text[_size - 1] == '"') )
    {
        return d_desc_internal_arena_text(&_lexicon->arena,
                                          _text + 1,
                                          _size - 2u);
    }

    return d_desc_internal_arena_text(&_lexicon->arena,
                                      _text,
                                      _size);
}

/**
 * @brief Says why a line is refused: what is wrong, and the text, 60 bytes of
 *        it at most.
 *
 * @param[out] _why       the reason; `NULL` writes none.
 * @param[in]  _capacity  its size in bytes.
 * @param[in]  _what      what is wrong.
 * @param[in]  _text      the text.
 * @param[in]  _size      its size in bytes.
 * @return -1.
 */
static int
d_internal_desc_why(
    char*       _why,
    size_t      _capacity,
    const char* _what,
    const char* _text,
    size_t      _size
)
{
    // why, where there is a buffer for it
    if ( (_why != NULL) &&
         (_capacity != 0u) )
    {
        snprintf(_why,
                 _capacity,
                 "%s: '%.*s'",
                 _what,
                 (int)((_size > 60u) ? 60u : _size),
                 _text);
    }

    return -1;
}

/**
 * @brief Says why a frame or a refuses= is refused for listing more than its
 *        lexicon takes (DS67 A): how many it lists, and how many it may.
 *
 * @param[out] _why       the reason; `NULL` writes none.
 * @param[in]  _capacity  its size in bytes.
 * @param[in]  _head      what lists them: "a frame", "refuses=".
 * @param[in]  _items     what it lists: "phrases", "prepositions".
 * @param[in]  _listed    how many it lists.
 * @param[in]  _most      how many the lexicon takes.
 * @param[in]  _text      the text.
 * @param[in]  _size      its size in bytes.
 * @return -1.
 */
static int
d_internal_desc_past_limit(
    char*       _why,
    size_t      _capacity,
    const char* _head,
    const char* _items,
    size_t      _listed,
    unsigned    _most,
    const char* _text,
    size_t      _size
)
{
    char what[96] = { 0 };

    (void)snprintf(what,
                   sizeof(what),
                   "%s of %lu %s, more than the %u this lexicon takes",
                   _head,
                   (unsigned long)_listed,
                   _items,
                   _most);

    return d_internal_desc_why(_why,
                               _capacity,
                               what,
                               _text,
                               _size);
}

/**
 * @brief A decimal number, all digits and at most _most.
 *
 * @param[in]  _text  the digits.
 * @param[in]  _size  their count; 0 is no number.
 * @param[in]  _most  the largest it may be.
 * @param[out] _out   the number; written only when it is read.
 * @return 0 when read, else -1.
 */
static int
d_internal_desc_count(
    const char* _text,
    size_t      _size,
    uint32_t    _most,
    uint32_t*   _out
)
{
    uint32_t value = 0u;

    // no digits
    if (_size == 0u)
    {
        return -1;
    }

    // each digit, while the value is within the most
    for (size_t i = 0; i < _size; ++i)
    {
        if ( (_text[i] < '0')  ||
             (_text[i] > '9')  ||
             (value > (_most - (uint32_t)(_text[i] - '0')) / 10u) )
        {
            return -1;
        }

        value = value * 10u + (uint32_t)(_text[i] - '0');
    }

    *_out = value;

    return 0;
}

/**
 * @brief A lemma's words: one, and one more for each space.
 *
 * @param[in] _lemma  the lemma.
 * @return the count.
 */
static size_t
d_internal_desc_words(
    const char* _lemma
)
{
    size_t n = 1u;

    // the spaces between the lemma's words
    for (; *_lemma != '\0'; ++_lemma)
    {
        n += (*_lemma == ' ') ? 1u : 0u;
    }

    return n;
}

/**
 * @brief A field with no "=": a flag, or the word's own features ("f", "1.sg").
 *
 * @param[in,out] _lexicon       the lexicon: its language.
 * @param[in,out] _entry         the entry being read; its flags or features
 *                               grow.
 * @param[in]     _field         the field.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 when it is neither.
 */
static int
d_internal_desc_flagged(
    struct dj_desc_lexicon*              _lexicon,
    struct dj_desc_entry*                _entry,
    const struct dj_internal_desc_field* _field,
    char*                                _why,
    size_t                               _why_capacity
)
{
    dj_desc_features   features = 0u;

    // each flag's name, for the field's
    for (size_t k = 0; dj_internal_desc_flag_names[k] != NULL; ++k)
    {
        if ( (strlen(dj_internal_desc_flag_names[k]) == _field->size) &&
             (memcmp(dj_internal_desc_flag_names[k],
                     _field->text,
                     _field->size) == 0) )
        {
            _entry->flags |= (uint32_t)1u << k;

            return 0;
        }
    }

    // else the field is features, or refused
    if (d_desc_features_read(_lexicon->language,
                             _field->text,
                             _field->size,
                             &features) != 0)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not a flag",
                                   _field->text,
                                   _field->size);
    }

    _entry->features = d_desc_features_merge(_lexicon->language,
                                             features,
                                             _entry->features);

    return 0;
}

/**
 * @brief A verb's frame= field (DS26 A): its value, its quotes off, read as a
 *        frame (d_desc_internal_frame_read) and kept after the entry's others,
 *        "|" between; one listing more phrases than the lexicon takes, or
 *        longer than D_DESC_FRAME_TEXT, refused with how many (DS67 A).
 *
 * @param[in,out] _lexicon       the lexicon: its arena keeps the frames.
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _text          the value.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 for an entry not a verb's, a value no frame, or a full
 *         arena.
 */
static int
d_internal_desc_frame_field(
    struct dj_desc_lexicon* _lexicon,
    struct dj_desc_entry*   _entry,
    const char*             _text,
    size_t                  _size,
    char*                   _why,
    size_t                  _why_capacity
)
{
    struct dj_desc_frame frame;  // filled before it is read
    const int            quoted = ( (_size >= 2u)      &&
                                    (_text[0] == '"')  &&
                                    (_text[_size - 1u] == '"') );
    const char*          value  = quoted ? _text + 1 : _text;
    const size_t         size   = quoted ? _size - 2u : _size;
    const size_t         listed = d_desc_internal_frame_phrases(value,
                                                                size);
    char                 what[96] = { 0 };

    // only a verb has frames
    if (_entry->category != D_DESC_CATEGORY_VERB)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "a frame is a verb's",
                                   _text,
                                   _size);
    }

    // more phrases than the lexicon takes (DS67 A): said with how many
    if (listed > _lexicon->frame_phrases)
    {
        return d_internal_desc_past_limit(_why,
                                          _why_capacity,
                                          "a frame",
                                          "phrases",
                                          listed,
                                          _lexicon->frame_phrases,
                                          _text,
                                          _size);
    }

    // more bytes than a frame may have: said with how many
    if (size > D_DESC_FRAME_TEXT)
    {
        (void)snprintf(what,
                       sizeof(what),
                       "a frame of %lu bytes, more than the %lu a frame may "
                       "have",
                       (unsigned long)size,
                       (unsigned long)D_DESC_FRAME_TEXT);

        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   what,
                                   _text,
                                   _size);
    }

    // an empty, barred or unreadable frame
    if ( ( (!quoted) &&
           (size == 0u) )        ||
         (memchr(value,
                 '|',
                 size) != NULL)  ||
         (d_desc_internal_frame_read(value,
                                     size,
                                     &frame) != 0) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not a frame",
                                   _text,
                                   _size);
    }

    const size_t was  = (_entry->frames != NULL) ? strlen(_entry->frames)
                                                 : 0u;
    char*        kept = (char*)d_desc_internal_arena_get(&_lexicon->arena,
                                                         was + size + 2u);

    // no memory for the frames
    if (kept == NULL)
    {
        return -1;
    }

    // frames before: kept, a bar after them
    if (_entry->frames != NULL)
    {
        memcpy(kept,
               _entry->frames,
               was);
        kept[was] = '|';
    }

    memcpy(kept + was + (_entry->frames != NULL),
           value,
           size);
    kept[was + (_entry->frames != NULL) + size] = '\0';
    _entry->frames = kept;

    return 0;
}

/**
 * @brief Whether a word of a refuses= field is one: lower-case letters, '-'
 *        and the bytes of UTF-8's other characters, as a frame's
 *        prepositions are.
 *
 * @param[in] _word  the word.
 * @param[in] _size  its size in bytes, more than 0.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_refused_word(
    const char* _word,
    size_t      _size
)
{
    // each byte of the word
    for (size_t i = 0; i < _size; ++i)
    {
        const unsigned char c = (unsigned char)_word[i];

        // a byte that is no lower-case letter, hyphen or UTF-8
        if ( !( ((c >= (unsigned char)'a') &&
                 (c <= (unsigned char)'z'))  ||
                (c == (unsigned char)'-')    ||
                (c >= 0x80u) ) )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Whether a word is among the first of a list's words, those before
 *        it, one space apart.
 *
 * @param[in] _list  the list so far.
 * @param[in] _size  its size in bytes.
 * @param[in] _word  the word.
 * @param[in] _n     the word's size in bytes.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_refused_twice(
    const char* _list,
    size_t      _size,
    const char* _word,
    size_t      _n
)
{
    size_t at = 0u;

    // each word of the list
    while (at < _size)
    {
        size_t end = at;

        // up to a space
        while ( (end < _size) &&
                (_list[end] != ' ') )
        {
            ++end;
        }

        // the same word
        if ( (end - at == _n) &&
             (memcmp(_list + at,
                     _word,
                     _n) == 0) )
        {
            return 1;
        }

        at = end + 1u;
    }

    return 0;
}

/**
 * @brief Keeps the words of a refuses= field one space apart, each checked as
 *        it is kept: written as a preposition is, and not twice.
 *
 * @param[in]  _value  the field's value, its quotes off.
 * @param[in]  _size   its size in bytes.
 * @param[out] _kept   the words, room for _size bytes and an end.
 * @return the bytes kept, their end written; (size_t)-1 for a word not
 *         written as one, or one twice.
 */
static size_t
d_internal_desc_refused_keep(
    const char* _value,
    size_t      _size,
    char*       _kept
)
{
    size_t n = 0u;

    // each word refused
    for (size_t at = 0u; at < _size; )
    {
        size_t end = at;

        // a space between words
        if (_value[at] == ' ')
        {
            ++at;

            continue;
        }

        while ( (end < _size) &&
                (_value[end] != ' ') )
        {
            ++end;
        }

        // a word not written as one, or one twice
        if ( (!d_internal_desc_refused_word(_value + at,
                                            end - at)) ||
             (d_internal_desc_refused_twice(_kept,
                                            n,
                                            _value + at,
                                            end - at)) )
        {
            return (size_t)-1;
        }

        // a space between words kept
        if (n != 0u)
        {
            _kept[n++] = ' ';
        }

        memcpy(_kept + n,
               _value + at,
               end - at);
        n  += end - at;
        at  = end;
    }

    _kept[n] = '\0';

    return n;
}

/**
 * @brief A verb's refuses= field (DS37 A): the phrases any verb may take that
 *        this one does not, by their prepositions, kept one space apart.
 *
 * @note One field an entry; a word or more, each a preposition's spelling,
 *       none twice, no more than the lexicon's frames may list (DS67 A).
 *       Whether each is on the language's list is the grammar's to know, not
 *       the lexicon's.
 *
 * @param[in,out] _lexicon       the lexicon: its arena keeps the list.
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _text          the value.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 for an entry not a verb's, a second field, a value no list
 *         of words, or a full arena.
 */
static int
d_internal_desc_refuses_field(
    struct dj_desc_lexicon* _lexicon,
    struct dj_desc_entry*   _entry,
    const char*             _text,
    size_t                  _size,
    char*                   _why,
    size_t                  _why_capacity
)
{
    const int    quoted = ( (_size >= 2u)      &&
                            (_text[0] == '"')  &&
                            (_text[_size - 1u] == '"') );
    const char*  value  = quoted ? _text + 1 : _text;
    const size_t size   = quoted ? _size - 2u : _size;
    const size_t words  = d_internal_desc_words_in(value,
                                                   size);

    // only a verb refuses words
    if (_entry->category != D_DESC_CATEGORY_VERB)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "refuses= is a verb's",
                                   _text,
                                   _size);
    }

    // a second refuses= on the line
    if (_entry->refuses != NULL)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "refuses= is given once",
                                   _text,
                                   _size);
    }

    // more prepositions than the lexicon takes (DS67 A), said with how many
    if (words > _lexicon->frame_phrases)
    {
        return d_internal_desc_past_limit(_why,
                                          _why_capacity,
                                          "refuses=",
                                          "prepositions",
                                          words,
                                          _lexicon->frame_phrases,
                                          _text,
                                          _size);
    }

    char* kept = (char*)d_desc_internal_arena_get(&_lexicon->arena,
                                                  size + 1u);

    // no memory for the list
    if (kept == NULL)
    {
        return -1;
    }

    // no word at all, or a word not written as one or given twice
    if ( (words == 0u) ||
         (d_internal_desc_refused_keep(value,
                                       size,
                                       kept) == (size_t)-1) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not a list of prepositions",
                                   _text,
                                   _size);
    }

    _entry->refuses = kept;

    return 0;
}

/**
 * @brief A verb's to= field (DS164 A): the word its language says before its
 *        infinitive, French's de for essayer, quoted or not; or a name for
 *        none said, English's bare, "make it stop" (DS207 A).
 *
 * @note One field an entry, one word, written as a preposition is
 *       (d_internal_desc_refused_word). Whether the language's grammar has
 *       a line for it is the grammar's to know, not the lexicon's: a verb
 *       whose word no line says takes no infinitive there.
 *
 * @param[in,out] _lexicon       the lexicon: its arena keeps the word.
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _text          the value.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 for an entry not a verb's, a second field, a value not one
 *         word, or a full arena.
 */
static int
d_internal_desc_to_field(
    struct dj_desc_lexicon* _lexicon,
    struct dj_desc_entry*   _entry,
    const char*             _text,
    size_t                  _size,
    char*                   _why,
    size_t                  _why_capacity
)
{
    // only a verb says a word before its infinitive
    if (_entry->category != D_DESC_CATEGORY_VERB)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "to= is a verb's",
                                   _text,
                                   _size);
    }

    // a second to= on the line
    if (_entry->to != NULL)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "to= is given once",
                                   _text,
                                   _size);
    }

    const char* value = d_internal_desc_unquote(_lexicon,
                                                _text,
                                                _size);

    // no memory for the word
    if (value == NULL)
    {
        return -1;
    }

    // no word, or one not written as one
    if ( (value[0] == '\0') ||
         (!d_internal_desc_refused_word(value,
                                        strlen(value))) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not a word",
                                   _text,
                                   _size);
    }

    _entry->to = value;

    return 0;
}

/**
 * @brief A verb's se= field (DS170 A): yes, said with its subject's own
 *        pronoun always (D_DESC_SE_YES), or intr, only where it has no
 *        object (D_DESC_SE_INTR); quoted or not.
 *
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _text          the value.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 for an entry not a verb's, a second field, or a value
 *         neither yes nor intr.
 */
static int
d_internal_desc_se_field(
    struct dj_desc_entry* _entry,
    const char*           _text,
    size_t                _size,
    char*                 _why,
    size_t                _why_capacity
)
{
    const int    quoted = ( (_size >= 2u)      &&
                            (_text[0] == '"')  &&
                            (_text[_size - 1u] == '"') );
    const char*  value  = quoted ? _text + 1 : _text;
    const size_t n      = quoted ? _size - 2u : _size;

    // only a verb is said with its subject's own pronoun, and once
    if ( (_entry->category != D_DESC_CATEGORY_VERB) ||
         (_entry->se != D_DESC_SE_NONE) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   (_entry->category != D_DESC_CATEGORY_VERB)
                                       ? "se= is a verb's"
                                       : "se= is given once",
                                   _text,
                                   _size);
    }

    // yes, or intr
    if ( (n == 3u) &&
         (memcmp(value,
                 "yes",
                 3) == 0) )
    {
        _entry->se = (uint8_t)D_DESC_SE_YES;

        return 0;
    }

    if ( (n == 4u) &&
         (memcmp(value,
                 "intr",
                 4) == 0) )
    {
        _entry->se = (uint8_t)D_DESC_SE_INTR;

        return 0;
    }

    return d_internal_desc_why(_why,
                               _why_capacity,
                               "se= is yes or intr",
                               _text,
                               _size);
}

/**
 * @brief A verb's obj= field (DS168 A): to, its object, where it has an
 *        infinitive too, one given to (D_DESC_OBJ_TO); quoted or not.
 *
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _text          the value.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 for an entry not a verb's, a second field, or a value not
 *         to.
 */
static int
d_internal_desc_obj_field(
    struct dj_desc_entry* _entry,
    const char*           _text,
    size_t                _size,
    char*                 _why,
    size_t                _why_capacity
)
{
    const int    quoted = ( (_size >= 2u)      &&
                            (_text[0] == '"')  &&
                            (_text[_size - 1u] == '"') );
    const char*  value  = quoted ? _text + 1 : _text;
    const size_t n      = quoted ? _size - 2u : _size;

    // only a verb's object is one given to, and once
    if ( (_entry->category != D_DESC_CATEGORY_VERB) ||
         (_entry->obj != D_DESC_OBJ_DIRECT) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   (_entry->category != D_DESC_CATEGORY_VERB)
                                       ? "obj= is a verb's"
                                       : "obj= is given once",
                                   _text,
                                   _size);
    }

    // to
    if ( (n == 2u) &&
         (memcmp(value,
                 "to",
                 2) == 0) )
    {
        _entry->obj = (uint8_t)D_DESC_OBJ_TO;

        return 0;
    }

    return d_internal_desc_why(_why,
                               _why_capacity,
                               "obj= is to",
                               _text,
                               _size);
}

/**
 * @brief A verb's field, read as its own: a frame (d_internal_desc_frame_field;
 *        DS26 A), the words it refuses (d_internal_desc_refuses_field; DS37
 *        A), the word before its infinitive (d_internal_desc_to_field;
 *        DS164 A), whether it is said with its subject's own pronoun
 *        (d_internal_desc_se_field; DS170 A), or its object one given to
 *        (d_internal_desc_obj_field; DS168 A).
 *
 * @param[in,out] _lexicon       the lexicon.
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _key           the field's key.
 * @param[in]     _eq            its size in bytes.
 * @param[in]     _text          the value.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 as the field's reader refuses it; 1 for a key that is
 *         none of frame, refuses, to, se and obj.
 */
static int
d_internal_desc_verb_keyed(
    struct dj_desc_lexicon* _lexicon,
    struct dj_desc_entry*   _entry,
    const char*             _key,
    size_t                  _eq,
    const char*             _text,
    size_t                  _size,
    char*                   _why,
    size_t                  _why_capacity
)
{
    // frame=: a frame
    if ( (_eq == 5u) &&
         (memcmp(_key,
                 "frame",
                 5) == 0) )
    {
        return d_internal_desc_frame_field(_lexicon,
                                           _entry,
                                           _text,
                                           _size,
                                           _why,
                                           _why_capacity);
    }

    // refuses=: the phrases it does not take
    if ( (_eq == 7u) &&
         (memcmp(_key,
                 "refuses",
                 7) == 0) )
    {
        return d_internal_desc_refuses_field(_lexicon,
                                             _entry,
                                             _text,
                                             _size,
                                             _why,
                                             _why_capacity);
    }

    // to=: the word before its infinitive
    if ( (_eq == 2u) &&
         (memcmp(_key,
                 "to",
                 2) == 0) )
    {
        return d_internal_desc_to_field(_lexicon,
                                        _entry,
                                        _text,
                                        _size,
                                        _why,
                                        _why_capacity);
    }

    // se=: said with its subject's own pronoun
    if ( (_eq == 2u) &&
         (memcmp(_key,
                 "se",
                 2) == 0) )
    {
        return d_internal_desc_se_field(_entry,
                                        _text,
                                        _size,
                                        _why,
                                        _why_capacity);
    }

    // obj=: its object, with an infinitive, one given to
    if ( (_eq == 3u) &&
         (memcmp(_key,
                 "obj",
                 3) == 0) )
    {
        return d_internal_desc_obj_field(_entry,
                                         _text,
                                         _size,
                                         _why,
                                         _why_capacity);
    }

    return 1;
}

/**
 * @brief A number field's value: class=, a number to 255, or rank=, one to
 *        0xFFFFFFFF.
 *
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _field         the field.
 * @param[in]     _eq            where its "=" stands: 5 for class, 4 for rank.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 for a value that is no such number.
 */
static int
d_internal_desc_keyed_number(
    struct dj_desc_entry*                _entry,
    const struct dj_internal_desc_field* _field,
    size_t                               _eq,
    char*                                _why,
    size_t                               _why_capacity
)
{
    uint32_t count = 0u;

    // a class or rank that is no number in range
    if (d_internal_desc_count(_field->text + _eq + 1u,
                              _field->size - _eq - 1u,
                              (_eq == 5u) ? 255u : 0xFFFFFFFFu,
                              &count) != 0)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not a number",
                                   _field->text,
                                   _field->size);
    }

    // class 0 to 255, or rank
    if (_eq == 5u)
    {
        _entry->inflection = (uint8_t)count;
    }
    else
    {
        _entry->rank = count;
    }

    return 0;
}

/**
 * @brief A field KEY=VALUE: a form the rules do not give, or sense, gloss,
 *        domain, class, rank, or a verb's frame, refuses, to, se or obj.
 *
 * @note class is a number to 255, rank one to 0xFFFFFFFF
 *       (d_internal_desc_keyed_number); a verb's frame, refuses, to, se and
 *       obj are read as theirs (d_internal_desc_verb_keyed); the others'
 *       values are copied into the lexicon's arena, their quotes off.
 *
 * @param[in,out] _lexicon       the lexicon.
 * @param[in,out] _entry         the entry being read.
 * @param[in]     _field         the field.
 * @param[in]     _eq            where its "=" stands.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 for a key not known, a number that is not one, or a full
 *         arena.
 */
static int
d_internal_desc_keyed(
    struct dj_desc_lexicon*              _lexicon,
    struct dj_desc_entry*                _entry,
    const struct dj_internal_desc_field* _field,
    size_t                               _eq,
    char*                                _why,
    size_t                               _why_capacity
)
{
    const char*                       key  = _field->text;
    const char*                       text = _field->text + _eq + 1u;
    size_t                            size = _field->size - _eq - 1u;

    const struct dj_desc_form_spec* spec =
        d_desc_internal_form_named(_lexicon->language,
                                   _entry->category,
                                   key,
                                   _eq);

    // class= or rank=, where no form is so named: a number
    if ( ((spec == NULL) ||
          (spec->form == D_DESC_WORD_FORM_BASE)) &&
         ( ((_eq == 5u) &&
            (memcmp(key,
                    "class",
                    5) == 0)) ||
           ((_eq == 4u) &&
            (memcmp(key,
                    "rank",
                    4) == 0)) ) )
    {
        return d_internal_desc_keyed_number(_entry,
                                            _field,
                                            _eq,
                                            _why,
                                            _why_capacity);
    }

    // a verb's frame, refuses or to, where no form is so named
    if ( (spec == NULL) ||
         (spec->form == D_DESC_WORD_FORM_BASE) )
    {
        const int verbal = d_internal_desc_verb_keyed(_lexicon,
                                                      _entry,
                                                      key,
                                                      _eq,
                                                      text,
                                                      size,
                                                      _why,
                                                      _why_capacity);

        // one of them, read or refused
        if (verbal != 1)
        {
            return verbal;
        }
    }

    const char* value = d_internal_desc_unquote(_lexicon,
                                                text,
                                                size);

    // no memory for the value
    if (value == NULL)
    {
        return -1;
    }

    // a form named: the form; else sense, gloss or domain
    if ( (spec != NULL) &&
         (spec->form != D_DESC_WORD_FORM_BASE) )
    {
        _entry->forms[spec->form] = value;
    }
    else if ( (_eq == 5u) &&
              (memcmp(key,
                      "sense",
                      5) == 0) )
    {
        _entry->sense = value;
    }
    else if ( (_eq == 5u) &&
              (memcmp(key,
                      "gloss",
                      5) == 0) )
    {
        _entry->gloss = value;
    }
    else if ( (_eq == 6u) &&
              (memcmp(key,
                      "domain",
                      6) == 0) )
    {
        _entry->domain = value;
    }
    else
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not a field",
                                   key,
                                   _field->size);
    }

    return 0;
}

/**
 * @brief The line's first field, @domain: the domain of the entries after it.
 *
 * @param[in,out] _lexicon  the lexicon, whose arena keeps the name.
 * @param[in]     _fields   the line's fields.
 * @param[in]     _n        how many.
 * @param[out]    _domain   the domain; written only for a line of two fields.
 * @return 0; 1 for a line of other than two fields; -1 for a full arena.
 */
static int
d_internal_desc_domain(
    struct dj_desc_lexicon*              _lexicon,
    const struct dj_internal_desc_field* _fields,
    size_t                               _n,
    const char**                         _domain
)
{
    // a line of more than @domain and its name
    if (_n != 2u)
    {
        return 1;
    }

    *_domain = d_internal_desc_unquote(_lexicon,
                                       _fields[1].text,
                                       _fields[1].size);

    return (*_domain == NULL) ? -1 : 0;
}

/**
 * @brief A .lex line's fields after its category and lemma, each a flag or a
 *        key=value, into the entry.
 *
 * @param[in,out] _lexicon       the lexicon: the texts it keeps.
 * @param[in,out] _entry         the entry.
 * @param[in]     _fields        the line's fields.
 * @param[in]     _n             how many.
 * @param[out]    _why           why a field is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 when a field is refused or memory cannot be had.
 */
static int
d_internal_desc_entry_fields(
    struct dj_desc_lexicon*              _lexicon,
    struct dj_desc_entry*                _entry,
    const struct dj_internal_desc_field* _fields,
    size_t                               _n,
    char*                                _why,
    size_t                               _why_capacity
)
{
    size_t   eq = 0u;

    // each field after the lemma and category
    for (size_t i = 2; i < _n; ++i)
    {
        // its key, up to =
        for (eq = 0;
             ( (eq < _fields[i].size) &&
               (_fields[i].text[eq] != '=') );
             ++eq)
        {
        }

        const int r = (eq == _fields[i].size)
                          ? d_internal_desc_flagged(_lexicon,
                                                    _entry,
                                                    &_fields[i],
                                                    _why,
                                                    _why_capacity)
                          : d_internal_desc_keyed(_lexicon,
                                                  _entry,
                                                  &_fields[i],
                                                  eq,
                                                  _why,
                                                  _why_capacity);

        // a field refused
        if (r != 0)
        {
            return r;
        }
    }

    return 0;
}

/**
 * @brief One .lex line: nothing, @domain, or a category, a lemma and its
 *        fields (d_internal_desc_entry_fields), the entry added with
 *        D_DESC_POLICY_SENSE: a line of a word's lemma and category replaces
 *        an earlier of its sense, and one of another sense is another
 *        entry, its second sense (DS181 A).
 *
 * @param[in,out] _lexicon       the lexicon.
 * @param[in]     _line          the line, without its line break.
 * @param[in]     _size          its size in bytes.
 * @param[in,out] _domain        the domain in force; @domain sets it.
 * @param[out]    _why           why the line is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or -1 when the line is refused or memory cannot be had.
 */
static int
d_internal_desc_line(
    struct dj_desc_lexicon* _lexicon,
    const char*             _line,
    size_t                  _size,
    const char**            _domain,
    char*                   _why,
    size_t                  _why_capacity
)
{
    struct dj_internal_desc_field   fields[D_DESC_LEX_FIELDS] = { 0 };
    struct dj_desc_entry            entry = { 0 };
    int                             unended = 0;
    int                             r = 0;

    // a control character but a tab, which desc_lex.abnf gives no line: a
    // zero byte would end a value kept as a text
    for (size_t i = 0; i < _size; ++i)
    {
        const unsigned char b = (unsigned char)_line[i];

        if ( ( (b < 0x20u) &&
               (b != (unsigned char)'\t') ) ||
             (b == 0x7Fu) )
        {
            return d_internal_desc_why(_why,
                                       _why_capacity,
                                       "a control character after",
                                       _line,
                                       i);
        }
    }

    const size_t n = d_internal_desc_fields(_line,
                                            _size,
                                            fields,
                                            D_DESC_LEX_FIELDS,
                                            &unended);

    if ( (n > D_DESC_LEX_FIELDS) ||
         (unended) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   (n > D_DESC_LEX_FIELDS)
                                       ? "more fields than a line holds"
                                       : "an unended quote",
                                   _line,
                                   _size);
    }

    if (n == 0u)
    {
        return 0;
    }

    // @domain: the domain of the entries after it
    if ( (fields[0].size == 7u) &&
         (memcmp(fields[0].text,
                 "@domain",
                 7) == 0) )
    {
        r = d_internal_desc_domain(_lexicon,
                                   fields,
                                   n,
                                   _domain);

        return (r > 0) ? d_internal_desc_why(_why,
                                             _why_capacity,
                                             "@domain takes one name",
                                             _line,
                                             _size)
                       : r;
    }

    memset(&entry,
           0,
           sizeof(entry));
    entry.category = (uint16_t)d_desc_internal_category_find(fields[0].text,
                                                             fields[0].size);
    entry.domain   = *_domain;

    if ( (entry.category == 0u) ||
         (n < 2u) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not a category and a word",
                                   _line,
                                   _size);
    }

    entry.lemma = d_internal_desc_unquote(_lexicon,
                                          fields[1].text,
                                          fields[1].size);

    if (entry.lemma == NULL)
    {
        return -1;
    }

    if (d_internal_desc_words(entry.lemma) > D_DESC_LEMMA_WORDS)
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "a lemma of more words than a reading "
                                   "looks up",
                                   fields[1].text,
                                   fields[1].size);
    }

    r = d_internal_desc_entry_fields(_lexicon,
                                     &entry,
                                     fields,
                                     n,
                                     _why,
                                     _why_capacity);

    if (r != 0)
    {
        return r;
    }

    return (d_desc_lexicon_add(_lexicon,
                               &entry,
                               D_DESC_POLICY_SENSE) < 0) ? -1 : 0;
}

/*
d_desc_lexicon_load
  Line by line, each read by d_internal_desc_line, a "\r" before a line break
dropped. The first line refused stops the reading, its number answered and why
it was refused written; the lines before it stay added.
*/
int
d_desc_lexicon_load(
    struct dj_desc_lexicon* _lexicon,
    const char*             _text,
    size_t                  _size,
    char*                   _why,
    size_t                  _why_capacity
)
{
    const char* domain = NULL;
    size_t      at     = 0;
    size_t      end = 0u;
    int         line   = 0;

    // a lexicon and a text
    if ( (_lexicon == NULL) ||
         (_text == NULL) )
    {
        return -1;
    }

    // an empty reason first
    if ( (_why != NULL) &&
         (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    // each line
    while (at < _size)
    {
        ++line;

        // up to its end
        for (end = at;
             ( (end < _size) &&
               (_text[end] != '\n') );
             ++end)
        {
        }

        // a line refused: its number
        if (d_internal_desc_line(_lexicon,
                                 _text + at,
                                 ((end > at) &&
                                  (_text[end - 1] == '\r'))
                                       ? end - at - 1u : end - at,
                                 &domain,
                                 _why,
                                 _why_capacity) != 0)
        {
            return line;
        }

        at = end + 1u;
    }

    return 0;
}

/*
d_desc_internal_join_lines
  Lines joined, each ended by a newline, into memory the caller frees with
free(); `NULL` when it cannot be had.
*/
char*
d_desc_internal_join_lines(
    const char* const* _lines,
    size_t*            _size
)
{
    size_t total = 0;
    size_t at    = 0;

    // the lines' length, a newline each
    for (size_t i = 0;
         ( (_lines != NULL) &&
           (_lines[i] != NULL) );
         ++i)
    {
        total += strlen(_lines[i]) + 1u;
    }

    char* text = (char*)malloc(total + 1u);

    // no memory: no text
    if (text == NULL)
    {
        return NULL;
    }

    // each line, and its newline
    for (size_t i = 0;
         ( (_lines != NULL) &&
           (_lines[i] != NULL) );
         ++i)
    {
        const size_t n = strlen(_lines[i]);
        memcpy(text + at,
               _lines[i],
               n);
        at += n;
        text[at++] = '\n';
    }

    text[at] = '\0';
    *_size   = at;

    return text;
}

/*
d_desc_lexicon_load_lines
  The lines joined by d_desc_internal_join_lines, and the text read by
d_desc_lexicon_load.
*/
int
d_desc_lexicon_load_lines(
    struct dj_desc_lexicon* _lexicon,
    const char* const*      _lines,
    char*                   _why,
    size_t                  _why_capacity
)
{
    size_t size = 0;

    // a lexicon and lines
    if ( (_lexicon == NULL) ||
         (_lines == NULL) )
    {
        return -1;
    }

    char* text = d_desc_internal_join_lines(_lines,
                                            &size);

    // no memory for the text
    if (text == NULL)
    {
        return -1;
    }

    const int line = d_desc_lexicon_load(_lexicon,
                                         text,
                                         size,
                                         _why,
                                         _why_capacity);
    free(text);

    return line;
}


//==============================================================================
// 7.  MERGING, SPLITTING AND READING
//==============================================================================

/*
d_desc_lexicon_merge
  Each entry of _from that is not dead is added to _into under the policy, and
those kept rather than added are counted. Lexicons of different languages are
refused.
*/
int
d_desc_lexicon_merge(
    struct dj_desc_lexicon*       _into,
    const struct dj_desc_lexicon* _from,
    unsigned                      _policy
)
{
    int    kept = 0;

    // two lexicons of one language
    if ( (_into == NULL)  ||
         (_from == NULL)  ||
         (_into->language != _from->language) )
    {
        return -1;
    }

    // each live entry, added
    for (size_t i = 0; i < _from->count; ++i)
    {
        if (_from->dead[i] != 0u)
        {
            continue;
        }

        const int r = d_desc_lexicon_add(_into,
                                         &_from->entries[i],
                                         _policy);

        // no memory, or an entry _into refuses
        if (r < 0)
        {
            return -1;
        }

        kept += r;
    }

    return kept;
}

/**
 * @brief Whether an entry's domain is under a prefix: the prefix itself, or a
 *        name that goes on after it with a '.'. With no prefix, the core alone:
 *        no domain, or "core".
 *
 * @param[in] _domain  the entry's domain, or `NULL`.
 * @param[in] _prefix  the prefix, or `NULL`.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_within(
    const char* _domain,
    const char* _prefix
)
{
    // no prefix: the core alone
    if (_prefix == NULL)
    {
        return ( (_domain == NULL) ||
                 (strcmp(_domain,
                         "core") == 0) ) ? 1 : 0;
    }

    // an entry of no domain is under no prefix
    if (_domain == NULL)
    {
        return 0;
    }

    const size_t n = strlen(_prefix);

    return ( (strncmp(_domain,
                      _prefix,
                      n) == 0) &&
             ((_domain[n] == '\0') ||
              (_domain[n] == '.')) ) ? 1 : 0;
}

/*
d_desc_lexicon_split
  Each entry of _from under the domain (d_internal_desc_within) and not dead is
added to _into, replacing any it holds, and counted. Lexicons of different
languages are refused.
*/
int
d_desc_lexicon_split(
    struct dj_desc_lexicon*       _into,
    const struct dj_desc_lexicon* _from,
    const char*                   _domain
)
{
    int    added = 0;

    // two lexicons of one language
    if ( (_into == NULL)  ||
         (_from == NULL)  ||
         (_into->language != _from->language) )
    {
        return -1;
    }

    // each live entry under the domain, added
    for (size_t i = 0; i < _from->count; ++i)
    {
        if ( (_from->dead[i] != 0u) ||
             (!d_internal_desc_within(_from->entries[i].domain,
                                      _domain)) )
        {
            continue;
        }

        const int r = d_desc_lexicon_add(_into,
                                         &_from->entries[i],
                                         D_DESC_POLICY_SENSE);

        // no memory, or an entry _into refuses
        if (r < 0)
        {
            return -1;
        }

        added += (r == 0) ? 1 : 0;
    }

    return added;
}

/**
 * @brief A source's entry by index.
 *
 * @param[in] _lexicon  the lexicon, its source or none.
 * @param[in] _index    the index.
 * @return the entry, or `NULL`: past its last, or no source.
 */
static const struct dj_desc_entry*
d_internal_desc_sourced(
    const struct dj_desc_lexicon* _lexicon,
    size_t                        _index
)
{
    // no source, or one with no entries
    if ( (_lexicon->source == NULL) ||
         (_lexicon->source->entry == NULL) )
    {
        return NULL;
    }

    return _lexicon->source->entry(_lexicon->source->context,
                                   _index);
}

/**
 * @brief The ways a key (d_internal_desc_key's) is a form of a source's entry:
 *        each entry's forms made as the lexicon's own are, by its language, and
 *        compared by their keys.
 *
 * @param[in]  _lexicon   the lexicon, its source or none.
 * @param[in]  _key       the key.
 * @param[in]  _size      its size in bytes.
 * @param[in]  _words     how many words it has.
 * @param[out] _out       the ways; `NULL` with a capacity of 0.
 * @param[in]  _capacity  how many _out holds.
 * @return how many ways there are, those that did not fit too.
 */
static size_t
d_internal_desc_analyse_source(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _key,
    size_t                        _size,
    uint16_t                      _words,
    struct dj_desc_analysis*      _out,
    size_t                        _capacity
)
{
    const struct dj_desc_entry*       entry = NULL;
    const struct dj_desc_form_spec*   spec = NULL;
    // filled before it is read, on the reading path: not zeroed
    char                              text[256];
    char                              key[256];
    size_t                            n = 0;
    uint16_t                          words = 0u;

    // each entry of the source
    for (size_t k = 0;
         (entry = d_internal_desc_sourced(_lexicon,
                                          k)) != NULL;
         ++k)
    {
        // each of its forms
        for (unsigned form = 0; form < D_DESC_FORMS; ++form)
        {
            spec = d_desc_internal_form_spec(_lexicon->language,
                                             entry->category,
                                             form);

            // a form its category has not, and it does not list
            if ( (form != D_DESC_WORD_FORM_BASE)  &&
                 (spec == NULL)                   &&
                 (entry->forms[form] == NULL) )
            {
                continue;
            }

            size_t size = d_desc_internal_entry_form(_lexicon->language,
                                                     entry,
                                                     form,
                                                     text,
                                                     sizeof(text));

            // no form, or one too long
            if ( (size == 0u) ||
                 (size >= sizeof(text)) )
            {
                continue;
            }

            size = d_internal_desc_key(text,
                                       size,
                                       key,
                                       sizeof(key),
                                       &words);

            // not the key asked
            if ( (size != _size) ||
                 (memcmp(key,
                         _key,
                         size) != 0) )
            {
                continue;
            }

            // an analysis, while there is room
            if (n < _capacity)
            {
                _out[n].entry = entry;
                _out[n].form  = (uint16_t)form;
                _out[n].words = _words;
            }

            ++n;
        }
    }

    return n;
}

/*
d_desc_lexicon_count
  The live entries, and the source's, counted by walking it.
*/
size_t
d_desc_lexicon_count(
    const struct dj_desc_lexicon* _lexicon
)
{
    size_t n = 0;

    // no lexicon: no entries
    if (_lexicon == NULL)
    {
        return 0u;
    }

    // a source's entries, counted
    while (d_internal_desc_sourced(_lexicon,
                                   n) != NULL)
    {
        ++n;
    }

    return _lexicon->live + n;
}

/*
d_desc_lexicon_name
  The lexicon's name; "" without one.
*/
const char*
d_desc_lexicon_name(
    const struct dj_desc_lexicon* _lexicon
)
{
    return (_lexicon != NULL) ? _lexicon->name : "";
}

/*
d_desc_lexicon_entry
  The live entries in order, then the source's: at once where none was replaced,
so a walk of a lexicon by index takes a step for each entry, not each one before
it.
*/
const struct dj_desc_entry*
d_desc_lexicon_entry(
    const struct dj_desc_lexicon* _lexicon,
    size_t                        _index
)
{
    // no lexicon
    if (_lexicon == NULL)
    {
        return NULL;
    }

    // none replaced: the live entries are the first, in order
    if (_lexicon->live == _lexicon->count)
    {
        return (_index < _lexicon->count)
                   ? &_lexicon->entries[_index]
                   : d_internal_desc_sourced(_lexicon,
                                             _index - _lexicon->count);
    }

    // each live entry, to the one indexed
    for (size_t i = 0; i < _lexicon->count; ++i)
    {
        if (_lexicon->dead[i] != 0u)
        {
            continue;
        }

        if (_index-- == 0u)
        {
            return &_lexicon->entries[i];
        }
    }

    return d_internal_desc_sourced(_lexicon,
                                   _index);
}

/*
d_desc_lexicon_find
  A live entry by its lemma's key and category (d_internal_desc_find_live), else
the source's first whose lemma is the same, byte for byte.
*/
const struct dj_desc_entry*
d_desc_lexicon_find(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _lemma,
    unsigned                      _category
)
{
    const struct dj_desc_entry*   entry = NULL;

    // a lexicon and a lemma
    if ( (_lexicon == NULL) ||
         (_lemma == NULL) )
    {
        return NULL;
    }

    const long i = d_internal_desc_find_live(_lexicon,
                                             _lemma,
                                             _category,
                                             NULL);

    // an entry of its own
    if (i >= 0)
    {
        return &_lexicon->entries[i];
    }

    // else the source's
    for (size_t k = 0;
         (entry = d_internal_desc_sourced(_lexicon,
                                          k)) != NULL;
         ++k)
    {
        if ( ((_category == 0u) ||
              (entry->category == _category))  &&
             (entry->lemma != NULL)            &&
             (strcmp(entry->lemma,
                     _lemma) == 0) )
        {
            return entry;
        }
    }

    return NULL;
}

/*
d_desc_internal_lexicon_find_own
  A live entry by its lemma's key and category (d_internal_desc_find_live);
a source is not read.
*/
const struct dj_desc_entry*
d_desc_internal_lexicon_find_own(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _lemma,
    unsigned                      _category
)
{
    // a lexicon and a lemma
    if ( (_lexicon == NULL) ||
         (_lemma == NULL) )
    {
        return NULL;
    }

    const long i = d_internal_desc_find_live(_lexicon,
                                             _lemma,
                                             _category,
                                             NULL);

    return (i >= 0) ? &_lexicon->entries[i] : NULL;
}

/*
d_desc_internal_key_begin
  The text is left as it was: it is its size that says it has nothing.
*/
void
d_desc_internal_key_begin(
    struct dj_desc_key* _key
)
{
    _key->hash    = D_HASH_FNV1A64_BASIS;
    _key->size    = 0u;
    _key->words   = 0u;
    _key->text[0] = '\0';

    return;
}

/*
d_desc_internal_key_add
  The hash goes on over what is put in, so a key that grows a word at a time is
folded and hashed once.
*/
int
d_desc_internal_key_add(
    struct dj_desc_key* _key,
    int                 _space,
    const char*         _text,
    size_t              _size
)
{
    const size_t gap   = ( (_space != 0) &&
                           (_key->size != 0u) ) ? 1u : 0u;
    const size_t at    = _key->size + gap;
    uint16_t     words = 0u;

    // no room for the space and an end
    if (at >= sizeof(_key->text))
    {
        return -1;
    }

    // the space between
    if (gap != 0u)
    {
        _key->text[at - 1u] = ' ';
    }

    const size_t n = d_internal_desc_key(_text,
                                         _size,
                                         _key->text + at,
                                         sizeof(_key->text) - at,
                                         &words);

    // too long for a key
    if (at + n >= sizeof(_key->text))
    {
        return -1;
    }

    _key->hash  = d_hash_fnv1a64_bytes(_key->hash,
                                       _key->text + (at - gap),
                                       n + gap);
    _key->size  = at + n;
    _key->words = (uint16_t)(_key->words + words);

    return 0;
}

/*
d_desc_internal_key_analyse
  The index's items whose key it is, and whose entry is live and read; then the
source's, by d_internal_desc_analyse_source. One written and never read has none
(DS191 A).
*/
size_t
d_desc_internal_key_analyse(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_key*     _key,
    struct dj_desc_analysis*      _out,
    size_t                        _capacity
)
{
    size_t n = 0;

    // the bucket's items, for the word
    for (uint32_t i = _lexicon->buckets[_key->hash &
                                        (_lexicon->bucket_count - 1u)];
         i != D_DESC_NO_ITEM;
         i = _lexicon->items[i].next)
    {
        // another hash, size or key, or a dead entry, or one never read
        if ( (_lexicon->items[i].hash != _key->hash)           ||
             (_lexicon->items[i].size != _key->size)           ||
             (memcmp(_lexicon->items[i].key,
                     _key->text,
                     _key->size) != 0)                         ||
             (_lexicon->dead[_lexicon->items[i].entry] != 0u)  ||
             ( (_lexicon->entries[_lexicon->items[i].entry].flags &
                D_DESC_FLAG_SAY) != 0u ) )
        {
            continue;
        }

        // an analysis, while there is room
        if (n < _capacity)
        {
            _out[n].entry = &_lexicon->entries[_lexicon->items[i].entry];
            _out[n].form  = _lexicon->items[i].form;
            _out[n].words = _key->words;
        }

        ++n;
    }

    return n + d_internal_desc_analyse_source(_lexicon,
                                              _key->text,
                                              _key->size,
                                              _key->words,
                                              (n < _capacity) ? _out + n
                                                              : NULL,
                                              (n < _capacity) ? _capacity - n
                                                              : 0u);
}

/*
d_desc_lexicon_analyse
  The text's key, analysed (d_desc_internal_key_analyse): a text whose key is
empty, or 256 bytes or more, has no analysis.
*/
size_t
d_desc_lexicon_analyse(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _text,
    size_t                        _size,
    struct dj_desc_analysis*      _out,
    size_t                        _capacity
)
{
    // filled before it is read, on the reading path: not zeroed
    struct dj_desc_key key;

    // a lexicon and a text
    if ( (_lexicon == NULL) ||
         (_text == NULL) )
    {
        return 0;
    }

    d_desc_internal_key_begin(&key);

    // one too long, or an empty word
    if ( (d_desc_internal_key_add(&key,
                                  0,
                                  _text,
                                  _size) != 0) ||
         (key.size == 0u) )
    {
        return 0;
    }

    return d_desc_internal_key_analyse(_lexicon,
                                       &key,
                                       _out,
                                       _capacity);
}

/*
d_desc_lexicon_source
  The source is borrowed, and replaces any before it; `NULL` takes it away.
*/
void
d_desc_lexicon_source(
    struct dj_desc_lexicon*      _lexicon,
    const struct dj_desc_source* _source
)
{
    // the source, where there is a lexicon
    if (_lexicon != NULL)
    {
        _lexicon->source = _source;
    }

    return;
}


//==============================================================================
// 8.  WRITING
//==============================================================================

/**
 * @brief Appends a text to a buffer, counting what does not fit, as snprintf
 *        counts.
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes; its last is kept for the NUL.
 * @param[in,out] _at        the bytes counted so far.
 * @param[in]     _text      the text.
 */
static void
d_internal_desc_append_text(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text
)
{
    size_t n = strlen(_text);

    // each byte, while there is room
    for (size_t i = 0; i < n; ++i)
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
 * @brief How a .lex line holds a value: as it is, or in quotes. A line's
 *        fields end at a space or a tab outside quotes, each quote opening or
 *        closing one (d_internal_desc_fields), and a value in quotes loses
 *        them (d_internal_desc_unquote).
 *
 * @note A value's own quotes stay in it, so they change which form holds it:
 *       a"b c" is one field as it is, and a "b" c in quotes.
 *
 * @param[in] _text  the value.
 * @return 0 as it is; 1 in quotes, which one that is empty, holds a space, or
 *         begins with '#' or has quotes around it needs; -1 for one no
 *         line holds: a quote of it not closed, a space both inside its
 *         quotes and outside them, or a line's end in it.
 */
static int
d_internal_desc_value_form(
    const char* _text
)
{
    const size_t size = strlen(_text);
    int          open = 0;  // inside a quote of its own

    // it may stand as it is: not empty, and no quotes around it, which would
    // be taken off
    int plain  = ( (size != 0u) &&
                   ( (_text[0] != '"') ||
                     (_text[size - 1u] != '"') ) );
    int quoted = 1;         // it may stand in quotes

    // each byte of the value
    for (const char* at = _text; *at != '\0'; ++at)
    {
        // a line's end, which no field holds
        if (*at == '\n')
        {
            return -1;
        }

        // a quote; or a space, which must be inside quotes, the value's own
        // or those around it
        if (*at == '"')
        {
            open = !open;
        }
        else if ( (*at == ' ') ||
                  (*at == '\t') )
        {
            plain  = plain && open;
            quoted = quoted && (!open);
        }
    }

    // a quote not closed, or no form that holds it
    if ( (open) ||
         ( (!plain) &&
           (!quoted) ) )
    {
        return -1;
    }

    // as it is, but for a '#', which would begin a comment where a field does
    return ( (!plain) ||
             ( (quoted) &&
               (_text[0] == '#') ) );
}

/**
 * @brief A field's value, in quotes where it needs them
 *        (d_internal_desc_value_form).
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes counted so far.
 * @param[in]     _text      the value.
 */
static void
d_internal_desc_put_value(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text
)
{
    const int quote = (d_internal_desc_value_form(_text) != 0);

    // its opening quote
    if (quote)
    {
        d_internal_desc_append_text(_out,
                                    _capacity,
                                    _at,
                                    "\"");
    }

    d_internal_desc_append_text(_out,
                                _capacity,
                                _at,
                                _text);

    // its closing quote
    if (quote)
    {
        d_internal_desc_append_text(_out,
                                    _capacity,
                                    _at,
                                    "\"");
    }

    return;
}

/**
 * @brief qsort's order for entries: by category, then lemma, then domain, none
 *        first.
 *
 * @param[in] _a  one entry's place.
 * @param[in] _b  the other's.
 * @return below 0, 0 or above 0, as strcmp answers.
 */
static int
d_internal_desc_order(
    const void* _a,
    const void* _b
)
{
    const struct dj_desc_entry*   a = *(const struct dj_desc_entry* const*)_a;
    const struct dj_desc_entry*   b = *(const struct dj_desc_entry* const*)_b;

    // by category, then by lemma
    if (a->category != b->category)
    {
        return (a->category < b->category) ? -1 : 1;
    }

    const int c = strcmp(a->lemma,
                         b->lemma);

    if (c != 0)
    {
        return c;
    }

    return strcmp((a->domain != NULL) ? a->domain : "",
                  (b->domain != NULL) ? b->domain : "");
}

/**
 * @brief Writes a field " key=value" of a .lex line, the value quoted where it
 *        must be (d_internal_desc_put_value).
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 * @param[in]     _key       the key.
 * @param[in]     _value     the value.
 */
static void
d_internal_desc_put_pair(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _key,
    const char* _value
)
{
    d_internal_desc_append_text(_out,
                                _capacity,
                                _at,
                                " ");
    d_internal_desc_append_text(_out,
                                _capacity,
                                _at,
                                _key);
    d_internal_desc_append_text(_out,
                                _capacity,
                                _at,
                                "=");
    d_internal_desc_put_value(_out,
                              _capacity,
                              _at,
                              _value);

    return;
}

/**
 * @brief Writes a verb's frames, a frame= field each, as the entry keeps
 *        them, "|" between.
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 * @param[in]     _frames    the frames.
 */
static void
d_internal_desc_put_frames(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _frames
)
{
    char frame[D_DESC_FRAME_TEXT + 1u] = { 0 };

    // each frame, a field of its own
    for (const char* at = _frames; at != NULL; )
    {
        const char*  bar  = strchr(at,
                                   '|');
        const size_t size = (bar != NULL) ? (size_t)(bar - at) : strlen(at);
        const size_t kept = (size < sizeof(frame)) ? size
                                                   : sizeof(frame) - 1u;

        memcpy(frame,
               at,
               kept);
        frame[kept] = '\0';
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "frame",
                                 frame);
        at = (bar != NULL) ? bar + 1 : NULL;
    }

    return;
}

/**
 * @brief Writes the head of an entry's .lex line: its category and lemma, its
 *        flags, its features and its class.
 *
 * @param[in]     _lexicon   the lexicon: its language.
 * @param[in]     _e         the entry.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static void
d_internal_desc_entry_head(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_entry*   _e,
    char*                         _out,
    size_t                        _capacity,
    size_t*                       _at
)
{
    char       number[64] = { 0 };

    d_internal_desc_append_text(_out,
                                _capacity,
                                _at,
                                d_desc_internal_category_name(_e->category));
    d_internal_desc_append_text(_out,
                                _capacity,
                                _at,
                                " ");
    d_internal_desc_put_value(_out,
                              _capacity,
                              _at,
                              _e->lemma);

    // each flag set
    for (unsigned k = 0; dj_internal_desc_flag_names[k] != NULL; ++k)
    {
        if (_e->flags & (1u << k))
        {
            d_internal_desc_append_text(_out,
                                        _capacity,
                                        _at,
                                        " ");
            d_internal_desc_append_text(_out,
                                        _capacity,
                                        _at,
                                        dj_internal_desc_flag_names[k]);
        }
    }

    // the features
    if (_e->features != 0u)
    {
        (void)d_desc_features_write(_lexicon->language,
                                    _e->features,
                                    number,
                                    sizeof(number));
        d_internal_desc_append_text(_out,
                                    _capacity,
                                    _at,
                                    " ");
        d_internal_desc_append_text(_out,
                                    _capacity,
                                    _at,
                                    number);
    }

    // the class
    if (_e->inflection != 0u)
    {
        (void)snprintf(number,
                       sizeof(number),
                       " class=%u",
                       (unsigned)_e->inflection);
        d_internal_desc_append_text(_out,
                                    _capacity,
                                    _at,
                                    number);
    }

    return;
}

/**
 * @brief Writes a verb's own fields of its .lex line: its frames, a frame=
 *        each (DS26 A), its refuses= (DS37 A), its to= (DS164 A), its se=
 *        (DS170 A) and its obj= (DS168 A).
 *
 * @param[in]     _e         the entry.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static void
d_internal_desc_put_verbal(
    const struct dj_desc_entry* _e,
    char*                       _out,
    size_t                      _capacity,
    size_t*                     _at
)
{
    // the frames
    if (_e->frames != NULL)
    {
        d_internal_desc_put_frames(_out,
                                   _capacity,
                                   _at,
                                   _e->frames);
    }

    // the words refused
    if (_e->refuses != NULL)
    {
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "refuses",
                                 _e->refuses);
    }

    // the word before its infinitive
    if (_e->to != NULL)
    {
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "to",
                                 _e->to);
    }

    // said with its subject's own pronoun
    if (_e->se != D_DESC_SE_NONE)
    {
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "se",
                                 (_e->se == D_DESC_SE_YES) ? "yes" : "intr");
    }

    // its object, with an infinitive, one given to
    if (_e->obj == D_DESC_OBJ_TO)
    {
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "obj",
                                 "to");
    }

    return;
}

/**
 * @brief Writes an entry's .lex line: its head (d_internal_desc_entry_head),
 *        its forms that are not the rules', its sense, its domain but core,
 *        its rank, its frames, refuses=, to=, se= and obj=
 *        (d_internal_desc_put_verbal),
 *        its gloss, and the line's end.
 *
 * @param[in]     _lexicon   the lexicon: its language.
 * @param[in]     _e         the entry.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes asked for so far.
 */
static void
d_internal_desc_entry_write(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_entry*   _e,
    char*                         _out,
    size_t                        _capacity,
    size_t*                       _at
)
{
    const struct dj_desc_form_spec*   spec = NULL;
    char                              number[64] = { 0 };

    d_internal_desc_entry_head(_lexicon,
                               _e,
                               _out,
                               _capacity,
                               _at);

    // each form it lists, named
    for (unsigned k = 1; k < D_DESC_FORMS; ++k)
    {
        spec = d_desc_internal_form_spec(_lexicon->language,
                                         _e->category,
                                         (unsigned)k);

        if ( (_e->forms[k] != NULL)  &&
             (spec != NULL)          &&
             (spec->name != NULL) )
        {
            d_internal_desc_put_pair(_out,
                                     _capacity,
                                     _at,
                                     spec->name,
                                     _e->forms[k]);
        }
    }

    // the sense
    if (_e->sense != NULL)
    {
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "sense",
                                 _e->sense);
    }

    // the domain, unless it is the core
    if ( (_e->domain != NULL) &&
         (strcmp(_e->domain,
                 "core") != 0) )
    {
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "domain",
                                 _e->domain);
    }

    // the rank
    if (_e->rank != 0u)
    {
        (void)snprintf(number,
                       sizeof(number),
                       " rank=%lu",
                       (unsigned long)_e->rank);
        d_internal_desc_append_text(_out,
                                    _capacity,
                                    _at,
                                    number);
    }

    d_internal_desc_put_verbal(_e,
                               _out,
                               _capacity,
                               _at);

    // the gloss
    if (_e->gloss != NULL)
    {
        d_internal_desc_put_pair(_out,
                                 _capacity,
                                 _at,
                                 "gloss",
                                 _e->gloss);
    }

    d_internal_desc_append_text(_out,
                                _capacity,
                                _at,
                                "\n");

    return;
}

/*
d_desc_lexicon_write
  The live entries, sorted by d_internal_desc_order, a line each
(d_internal_desc_entry_write). It answers the bytes the text needs, as snprintf
counts them; 0 when the memory to sort cannot be had.
*/
size_t
d_desc_lexicon_write(
    const struct dj_desc_lexicon* _lexicon,
    char*                         _out,
    size_t                        _capacity
)
{
    size_t at = 0;
    size_t n  = 0;

    // no lexicon: nothing written
    if (_lexicon == NULL)
    {
        return 0;
    }

    const struct dj_desc_entry** sorted = (const struct dj_desc_entry**)malloc(
        sizeof(*sorted) * (_lexicon->count + 1u));

    // no memory to sort
    if (sorted == NULL)
    {
        return 0;
    }

    // each live entry
    for (size_t i = 0; i < _lexicon->count; ++i)
    {
        if (_lexicon->dead[i] == 0u)
        {
            sorted[n++] = &_lexicon->entries[i];
        }
    }

    qsort((void*)sorted,
          n,
          sizeof(*sorted),
          d_internal_desc_order);

    // each, in order
    for (size_t i = 0; i < n; ++i)
    {
        d_internal_desc_entry_write(_lexicon,
                                    sorted[i],
                                    _out,
                                    _capacity,
                                    &at);
    }

    free((void*)sorted);

    // the text ended, cut where the buffer is short
    if (_capacity != 0u)
    {
        _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
    }

    return at;
}

/*
d_desc_lexicon_hash
  FNV-1a 64 over the text d_desc_lexicon_write makes, so two lexicons that write
the same hash the same; 0 when the memory cannot be had.
*/
uint64_t
d_desc_lexicon_hash(
    const struct dj_desc_lexicon* _lexicon
)
{
    const size_t size = d_desc_lexicon_write(_lexicon,
                                             NULL,
                                             0);
    char* text = (char*)malloc(size + 1u);

    // no memory to write it
    if (text == NULL)
    {
        return 0;
    }

    d_desc_lexicon_write(_lexicon,
                         text,
                         size + 1u);
    const uint64_t hash = d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                               text,
                                               size);
    free(text);

    return hash;
}


//==============================================================================
// 9.  PLACING A LINE
//==============================================================================

// D_INTERNAL_DESC_PLACE_NONE
//   constant: no place found.
#define D_INTERNAL_DESC_PLACE_NONE  ((size_t)-1)

// D_INTERNAL_DESC_PLACE_KEY
//   constant: the room for a lemma's key while a text is scanned.
#define D_INTERNAL_DESC_PLACE_KEY   256u

// dj_internal_desc_place
//   struct: what a scan of a .lex text found for a line to be placed, each an
// offset into the text: the line with its word, and that line's end before
// its break; in the part, the first entry of its category whose key comes
// after its own, and the end of the last entry of its category, its break
// included; and the end of the part's last line that is not blank, its break
// included.
struct dj_internal_desc_place
{
    size_t same;
    size_t same_end;
    size_t before;
    size_t after;
    size_t part_end;
};

/**
 * @brief A .lex line's category and its lemma's key, where the line is an
 *        entry: a category and a lemma, quoted or not, first.
 *
 * @param[in]  _line      the line, without its break.
 * @param[in]  _size      its size in bytes.
 * @param[out] _category  its category, D_DESC_CATEGORY_*.
 * @param[out] _key       its lemma's key, as the index keys it.
 * @param[in]  _capacity  _key's size in bytes.
 * @return 1 for an entry whose key fits _key; 0 for any other line.
 */
static
int
d_internal_desc_place_entry(
    const char* _line,
    size_t      _size,
    unsigned*   _category,
    char*       _key,
    size_t      _capacity
)
{
    struct dj_internal_desc_field fields[2] = { { NULL, 0u }, { NULL, 0u } };
    int                           unended   = 0;
    uint16_t                      words     = 0u;
    const size_t                  count     = d_internal_desc_fields(_line,
                                                                     _size,
                                                                     fields,
                                                                     2u,
                                                                     &unended);
    const char*                   lemma     = fields[1].text;
    size_t                        length    = fields[1].size;

    *_category = (count >= 2u)
        ? d_desc_internal_category_find(fields[0].text,
                                        fields[0].size)
        : 0u;

    // a category and a lemma first
    if (*_category == 0u)
    {
        return 0;
    }

    // a quoted lemma's quotes taken off
    if ( (length >= 2u)     &&
         (lemma[0] == '"')  &&
         (lemma[length - 1u] == '"') )
    {
        ++lemma;
        length -= 2u;
    }

    return (d_internal_desc_key(lemma,
                                length,
                                _key,
                                _capacity,
                                &words) < _capacity) ? 1 : 0;
}

/**
 * @brief Whether a line is a part's heading, "# ==== NAME ====", and whether
 *        NAME is a given one.
 *
 * @param[in] _line  the line, without its break.
 * @param[in] _size  its size in bytes.
 * @param[in] _part  the NAME looked for.
 * @return 1 for a heading of that NAME; 2 for another heading; 0 for a line
 *         that is no heading.
 */
static
int
d_internal_desc_place_heading(
    const char* _line,
    size_t      _size,
    const char* _part
)
{
    size_t start = 6u;
    size_t end   = _size;

    // "# ====" first
    if ( (_size < 6u) ||
         (memcmp(_line,
                 "# ====",
                 6u) != 0) )
    {
        return 0;
    }

    // its NAME: between the run of '=' and spaces it starts with and the one
    // it ends with
    while ( (start < end) &&
            ( (_line[start] == '=') ||
              (_line[start] == ' ') ) )
    {
        ++start;
    }

    // the run of = and spaces it ends with
    while ( (end > start) &&
            ( (_line[end - 1u] == '=')  ||
              (_line[end - 1u] == ' ')  ||
              (_line[end - 1u] == '\t') ) )
    {
        --end;
    }

    return ( (strlen(_part) == end - start) &&
             (memcmp(_line + start,
                     _part,
                     end - start) == 0) ) ? 1 : 2;
}

/**
 * @brief Whether a line holds anything but spaces, tabs and a carriage
 *        return.
 *
 * @param[in] _line  the line.
 * @param[in] _size  its size in bytes.
 * @return 1 when it does, else 0.
 */
static
int
d_internal_desc_place_filled(
    const char* _line,
    size_t      _size
)
{
    // each byte, for one not a space
    for (size_t i = 0u; i < _size; ++i)
    {
        if ( (_line[i] != ' ')   &&
             (_line[i] != '\t')  &&
             (_line[i] != '\r') )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Scans a .lex text for where a line goes (dj_internal_desc_place):
 *        its word's line anywhere in the text, and its category's entries in
 *        the part.
 *
 * @param[in]  _text      the text.
 * @param[in]  _size      its size in bytes.
 * @param[in]  _category  the line's category.
 * @param[in]  _key       its lemma's key.
 * @param[in]  _part      the part's NAME; `NULL` for the whole text.
 * @param[out] _place     what the scan found.
 * @return 1 when the text has the part's heading, or no part is named; else 0.
 */
static
int
d_internal_desc_place_scan(
    const char*                    _text,
    size_t                         _size,
    unsigned                       _category,
    const char*                    _key,
    const char*                    _part,
    struct dj_internal_desc_place* _place
)
{
    char   key[D_INTERNAL_DESC_PLACE_KEY] = { 0 };
    size_t at                             = 0u;
    int    in_part                        = (_part == NULL) ? 1 : 0;
    int    found                          = in_part;

    _place->same     = D_INTERNAL_DESC_PLACE_NONE;
    _place->same_end = D_INTERNAL_DESC_PLACE_NONE;
    _place->before   = D_INTERNAL_DESC_PLACE_NONE;
    _place->after    = D_INTERNAL_DESC_PLACE_NONE;
    _place->part_end = 0u;

    // each line: its end, past its break, and its end without its '\r'
    while (at < _size)
    {
        const char* const brk      = (const char*)memchr(_text + at,
                                                         '\n',
                                                         _size - at);
        const size_t      end      = (brk != NULL) ? (size_t)(brk - _text)
                                                   : _size;
        const size_t      next     = (brk != NULL) ? end + 1u : end;
        const size_t      bare     = ( (end > at) &&
                                       (_text[end - 1u] == '\r') ) ? end - 1u
                                                                   : end;
        const int         heading  = (_part != NULL)
            ? d_internal_desc_place_heading(_text + at,
                                            bare - at,
                                            _part)
            : 0;
        unsigned          category = 0u;

        // a heading starts a part, or ends one
        if (heading != 0)
        {
            in_part = (heading == 1) ? 1 : 0;
            found   = ( (found != 0) ||
                        (in_part != 0) );
        }
        else if (d_internal_desc_place_entry(_text + at,
                                             bare - at,
                                             &category,
                                             key,
                                             sizeof(key)) != 0)
        {
            // its word's line, anywhere
            if ( (category == _category)                       &&
                 (_place->same == D_INTERNAL_DESC_PLACE_NONE)  &&
                 (strcmp(key,
                         _key) == 0) )
            {
                _place->same     = at;
                _place->same_end = bare;
            }

            // its category's entries in the part
            if ( (in_part != 0) &&
                 (category == _category) )
            {
                _place->before = ( (_place->before ==
                                    D_INTERNAL_DESC_PLACE_NONE) &&
                                   (strcmp(key,
                                           _key) > 0) )
                    ? at
                    : _place->before;
                _place->after  = next;
            }
        }

        _place->part_end = ( (in_part != 0) &&
                             (d_internal_desc_place_filled(_text + at,
                                                           bare - at) != 0) )
            ? next
            : _place->part_end;
        at = next;
    }

    return found;
}

/**
 * @brief The line, from 1, that an offset into a text is on.
 *
 * @param[in] _text  the text.
 * @param[in] _at    the offset.
 * @return the line.
 */
static
size_t
d_internal_desc_place_line(
    const char* _text,
    size_t      _at
)
{
    size_t line = 1u;

    // the lines before the place
    for (size_t i = 0u; i < _at; ++i)
    {
        line += (_text[i] == '\n') ? 1u : 0u;
    }

    return line;
}

/**
 * @brief Writes a text with a line put in at an offset, cutting bytes there
 *        first: the line takes the text's own break, "\r\n" where its first
 *        line ends so, else "\n", except where it replaces a line, whose break
 *        it keeps; after a last line with no break, one comes first.
 *
 * @param[in]  _text      the text.
 * @param[in]  _size      its size in bytes.
 * @param[in]  _at        the offset.
 * @param[in]  _cut       how many bytes to cut there: 0 to add a line.
 * @param[in]  _line      the line, with no break.
 * @param[in]  _length    its size in bytes.
 * @param[out] _out       the new text, malloc'd, NUL-ended.
 * @param[out] _out_size  its size in bytes, the NUL not counted.
 * @return the offset the line starts at in the new text; -1 for no memory.
 */
static
long
d_internal_desc_place_write(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t      _cut,
    const char* _line,
    size_t      _length,
    char**      _out,
    size_t*     _out_size
)
{
    const char* const brk  = (_size != 0u) ? (const char*)memchr(_text,
                                                                 '\n',
                                                                 _size)
                                           : NULL;
    const char* const eol  = (_cut != 0u) ? ""
                           : ( (brk != NULL)  &&
                               (brk > _text)  &&
                               (brk[-1] == '\r') ) ? "\r\n"
                                                   : "\n";
    const char* const lead = ( (_cut == 0u)  &&
                               (_at > 0u)    &&
                               (_text[_at - 1u] != '\n') )
        ? ( (eol[0] == '\r') ? "\r\n" : "\n" )
        : "";
    const size_t      put  = strlen(lead) + _length + strlen(eol);
    char* const       out  = (char*)malloc(_size - _cut + put + 1u);

    // no memory for the new text
    if (out == NULL)
    {
        return -1;
    }

    // the text before, the line, the text after
    if (_at != 0u)
    {
        memcpy(out,
               _text,
               _at);
    }

    (void)snprintf(out + _at,
                   put + 1u,
                   "%s%s%s",
                   lead,
                   _line,
                   eol);

    // the text after, where there is any
    if (_size - _at - _cut != 0u)
    {
        memcpy(out + _at + put,
               _text + _at + _cut,
               _size - _at - _cut);
    }

    *_out_size       = _size - _cut + put;
    out[*_out_size]  = '\0';
    *_out            = out;

    return (long)(_at + strlen(lead));
}

/*
d_desc_lexicon_place
  The line's category and key read (d_internal_desc_place_entry), the text
scanned in the part named, or whole where it has no heading for it
(d_internal_desc_place_scan). A text that has the word gives 1, or, at
D_DESC_PLACE_REPLACE, its line is cut out and the new one put there. Else the
line goes before the first of its category that comes after it, else after
the last of them, else at the part's end (d_internal_desc_place_write).
*/
int
d_desc_lexicon_place(
    const char* _text,
    size_t      _size,
    const char* _line,
    const char* _part,
    unsigned    _how,
    char**      _out,
    size_t*     _out_size,
    size_t*     _at,
    char*       _why,
    size_t      _why_capacity
)
{
    struct dj_internal_desc_place place                          = { 0 };
    char                          key[D_INTERNAL_DESC_PLACE_KEY] = { 0 };
    unsigned                      category                       = 0u;

    // the arguments
    if ( (_line == NULL)      ||
         (_out == NULL)       ||
         (_out_size == NULL)  ||
         (_at == NULL)        ||
         ( (_text == NULL) &&
           (_size != 0u) ) )
    {
        return -1;
    }

    *_out      = NULL;
    *_out_size = 0u;
    *_at       = 0u;
    size_t length = strlen(_line);

    // a line that is one entry
    if ( (strchr(_line,
                 '\n') != NULL)  ||
         (strchr(_line,
                 '\r') != NULL)  ||
         (d_internal_desc_place_entry(_line,
                                      length,
                                      &category,
                                      key,
                                      sizeof(key)) == 0) )
    {
        return d_internal_desc_why(_why,
                                   _why_capacity,
                                   "not one line of a category and a word",
                                   _line,
                                   length);
    }

    // its place: in the part, or the whole text where it has no such part
    if (d_internal_desc_place_scan(_text,
                                   _size,
                                   category,
                                   key,
                                   _part,
                                   &place) == 0)
    {
        (void)d_internal_desc_place_scan(_text,
                                         _size,
                                         category,
                                         key,
                                         NULL,
                                         &place);
    }

    // a text that has the word: refused, else its line replaced
    if ( (place.same != D_INTERNAL_DESC_PLACE_NONE) &&
         (_how != D_DESC_PLACE_REPLACE) )
    {
        *_at = d_internal_desc_place_line(_text,
                                          place.same);
        (void)d_internal_desc_why(_why,
                                  _why_capacity,
                                  "the lexicon has the word already",
                                  _text + place.same,
                                  place.same_end - place.same);

        return 1;
    }

    size_t at    =
        (place.same != D_INTERNAL_DESC_PLACE_NONE)     ? place.same
        : (place.before != D_INTERNAL_DESC_PLACE_NONE) ? place.before
        : (place.after != D_INTERNAL_DESC_PLACE_NONE)  ? place.after
                                                       : place.part_end;
    long   start = d_internal_desc_place_write(_text,
                                               _size,
                                               at,
                                               (place.same !=
                                                D_INTERNAL_DESC_PLACE_NONE)
                                                   ? place.same_end - place.same
                                                   : 0u,
                                               _line,
                                               length,
                                               _out,
                                               _out_size);

    // no memory
    if (start < 0)
    {
        return -1;
    }

    *_at = d_internal_desc_place_line(*_out,
                                      (size_t)start);

    return 0;
}
