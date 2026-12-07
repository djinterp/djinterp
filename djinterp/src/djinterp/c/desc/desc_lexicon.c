/*******************************************************************************
* djinterp [c][desc]                                              desc_lexicon.c
*
*   desc's lexicons: entries, every form of each indexed by its key (the form
* lower-cased, its words joined by single spaces), the .lex text read and
* written, and lexicons merged and split. An entry replaced is marked dead, not
* moved, so the index needs no rebuilding; the text written skips it.
*
*
* path:      /src/djinterp/c/desc/desc_lexicon.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free, qsort
#include <string.h>  // memcpy, memcmp, strcmp, strlen


//==============================================================================
// 1.  CATEGORIES AND FORMS
//==============================================================================

static const char* const d_internal_desc_categories[D_DESC_CATEGORIES] =
{
    "", "noun", "name", "pronoun", "verb", "aux", "adj", "adv", "det",
    "prep", "conj", "wh", "filler", "unit", "particle", "modal", "op"
};

const char*
d_desc_category_name(
    unsigned _category
)
{
    return (_category < D_DESC_CATEGORIES)
               ? d_internal_desc_categories[_category] : "";
}

unsigned
d_desc_category_find(
    const char* _name,
    size_t      _size
)
{
    unsigned c;

    for (c = 1; c < D_DESC_CATEGORIES; ++c)
    {
        if ( (strlen(d_internal_desc_categories[c]) == _size) &&
             (memcmp(d_internal_desc_categories[c], _name, _size) == 0) )
        {
            return c;
        }
    }

    return 0;
}

/*
d_desc_form_spec, d_desc_form_named
  A form of a category of the language, by its number or by its .lex name;
NULL when the pack lists none. Form 0, the lemma, is every category's,
listed or not: a category the pack lists no forms for has it alone.
*/
const struct dj_desc_form_spec*
d_desc_form_spec(
    const struct dj_desc_language*   _language,
    unsigned                         _category,
    unsigned                         _form
)
{
    const struct dj_desc_form_spec* spec;

    if ( (_language == NULL) || (_language->forms == NULL) )
    {
        return NULL;
    }

    for (spec = _language->forms; spec->category != 0u; ++spec)
    {
        if ( (spec->category == _category) && (spec->form == _form) )
        {
            return spec;
        }
    }

    return NULL;
}

const struct dj_desc_form_spec*
d_desc_form_named(
    const struct dj_desc_language*   _language,
    unsigned                         _category,
    const char*                      _name,
    size_t                           _size
)
{
    const struct dj_desc_form_spec* spec;

    if ( (_language == NULL) || (_language->forms == NULL) )
    {
        return NULL;
    }

    for (spec = _language->forms; spec->category != 0u; ++spec)
    {
        if ( (spec->category == _category) && (spec->name != NULL) &&
             (strlen(spec->name) == _size) &&
             (memcmp(spec->name, _name, _size) == 0) )
        {
            return spec;
        }
    }

    return NULL;
}

/*
d_desc_form_features
  What a form of an entry is: its form's features, with the entry's own
where the form says nothing (a noun's gender).
*/
dj_desc_features
d_desc_form_features(
    const struct dj_desc_language*   _language,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form
)
{
    const struct dj_desc_form_spec* spec;

    if (_entry == NULL)
    {
        return 0u;
    }

    spec = d_desc_form_spec(_language, _entry->category, _form);

    return d_desc_features_merge(_language,
                                 (spec != NULL) ? spec->features : 0u,
                                 _entry->features);
}

// whether an entry has a form: its lemma; one it lists; one its language's
// rules make for its category (or its pack's own hook may). An auxiliary
// has only those it lists: be's "am", which do has not
static int
d_internal_desc_has_form(
    const struct dj_desc_language*   _language,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form
)
{
    const struct dj_desc_rule_set* set;

    if ( (_form == D_DESC_WORD_FORM_BASE) || (_entry->forms[_form] != NULL) ||
         (_language->inflect != NULL) )
    {
        return 1;
    }

    if ( (_language->morphology == NULL) ||
         (_language->morphology->sets == NULL) )
    {
        return 0;
    }

    for (set = _language->morphology->sets; set->category != 0u; ++set)
    {
        if ( (set->category == _entry->category) && (set->form == _form) &&
             !set->reverse )
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_form_choose
  The form of an entry that says the features wanted: of the forms the
entry has that agree with them, the one that says the most of them, and of
those the first. Form 0 when none agrees. Writing chooses so, and reading
agreement asks whether the form read is the one writing would choose.
*/
unsigned
d_desc_form_choose(
    const struct dj_desc_language*   _language,
    const struct dj_desc_entry*      _entry,
    dj_desc_features                 _wanted
)
{
    const struct dj_desc_form_spec*   spec;
    const dj_desc_features*           dimensions;
    dj_desc_features                  have;
    unsigned                          best       = 0u;
    int                               best_score = -1;
    int                               score;
    size_t                            d;

    if ( (_entry == NULL) || (_language == NULL) ||
         (_language->forms == NULL) || (_language->layout == NULL) )
    {
        return 0u;
    }

    dimensions = _language->layout->dims;

    for (spec = _language->forms; spec->category != 0u; ++spec)
    {
        if ( (spec->category != _entry->category) ||
             !d_internal_desc_has_form(_language, _entry, spec->form) )
        {
            continue;
        }

        have = d_desc_features_merge(_language, spec->features,
                                     _entry->features);

        if (!d_desc_features_agree(_language, have, _wanted))
        {
            continue;
        }

        // a dimension said by both counts for the form; one the form says
        // and the wanted does not counts against it, so the plainest form
        // that says what is wanted is chosen
        score = 0;

        for (d = 0; d < D_DESC_DIMENSIONS; ++d)
        {
            if (dimensions[d] == 0u)
            {
                continue;
            }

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

// no language, or none with a layout: a word of no fields
static const struct dj_desc_layout*
d_internal_desc_layout(
    const struct dj_desc_language* _language
)
{
    static const struct dj_desc_layout none =
    {
        0u, 0u, 0u, { 0u }, NULL, 0u
    };

    return ( (_language != NULL) && (_language->layout != NULL) )
               ? _language->layout : &none;
}

int
d_desc_features_agree(
    const struct dj_desc_language*   _language,
    dj_desc_features                 _a,
    dj_desc_features                 _b
)
{
    const struct dj_desc_layout* l = d_internal_desc_layout(_language);

    return D_DESC_AGREE(_a, _b, l->fields, l->lo, l->hi) ? 1 : 0;
}

dj_desc_features
d_desc_features_merge(
    const struct dj_desc_language*   _language,
    dj_desc_features                 _a,
    dj_desc_features                 _b
)
{
    const struct dj_desc_layout*   l   = d_internal_desc_layout(_language);
    dj_desc_features               out = _a & l->fields;
    size_t                         d;

    for (d = 0; d < D_DESC_DIMENSIONS; ++d)
    {
        if ( (l->dims[d] != 0u) && ((_a & l->dims[d]) == 0u) )
        {
            out |= (_b & l->dims[d]);
        }
    }

    return out;
}

dj_desc_features
d_desc_dimension(
    const struct dj_desc_language*   _language,
    unsigned                         _dimension
)
{
    return (_dimension < D_DESC_DIMENSIONS)
               ? d_internal_desc_layout(_language)->dims[_dimension] : 0u;
}

int
d_desc_features_read(
    const struct dj_desc_language*   _language,
    const char*                      _names,
    size_t                           _size,
    dj_desc_features*                _out
)
{
    const struct dj_desc_feature_name*   names;
    dj_desc_features                     features = 0u;
    size_t                               at       = 0;
    size_t                               end;
    size_t                               k;

    names = d_internal_desc_layout(_language)->names;

    if (names == NULL)
    {
        return (_size == 0u) ? 0 : -1;
    }

    while (at < _size)
    {
        for (end = at; (end < _size) && (_names[end] != '.'); ++end)
        {
        }

        for (k = 0; names[k].name != NULL; ++k)
        {
            if ( (strlen(names[k].name) == end - at) &&
                 (memcmp(names[k].name, _names + at, end - at) == 0) )
            {
                break;
            }
        }

        if (names[k].name == NULL)
        {
            return -1;
        }

        features = (features & ~names[k].mask) | names[k].value;
        at       = end + 1u;
    }

    if (_out != NULL)
    {
        *_out = features;
    }

    return 0;
}

size_t
d_desc_features_write(
    const struct dj_desc_language*   _language,
    dj_desc_features                 _features,
    char*                            _out,
    size_t                           _capacity
)
{
    const struct dj_desc_feature_name*   names;
    size_t                               at = 0;
    size_t                               k;
    size_t                               n;

    names = d_internal_desc_layout(_language)->names;

    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    for (k = 0; (names != NULL) && (names[k].name != NULL); ++k)
    {
        if ((_features & names[k].mask) != names[k].value)
        {
            continue;
        }

        n = strlen(names[k].name);

        if ( (at != 0u) && (at + 1u < _capacity) )
        {
            _out[at] = '.';
        }

        at += (at != 0u) ? 1u : 0u;

        if (at + n < _capacity)
        {
            memcpy(_out + at, names[k].name, n);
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

struct dj_desc_lexicon*
d_desc_lexicon_new(
    const struct dj_desc_language*   _language,
    const char*                      _name
)
{
    struct dj_desc_lexicon*   lexicon;
    size_t                    i;

    if (_language == NULL)
    {
        return NULL;
    }

    lexicon = (struct dj_desc_lexicon*)malloc(sizeof(*lexicon));

    if (lexicon == NULL)
    {
        return NULL;
    }

    memset(lexicon, 0, sizeof(*lexicon));
    lexicon->language = _language;
    (void)d_arena_init(&lexicon->arena, NULL);
    lexicon->name = d_desc_arena_text(&lexicon->arena,
                                      (_name != NULL) ? _name : "",
                                      (_name != NULL) ? strlen(_name) : 0u);
    lexicon->bucket_count = 64;
    lexicon->buckets = (uint32_t*)malloc(sizeof(uint32_t) * 64u);

    if ( (lexicon->name == NULL) || (lexicon->buckets == NULL) )
    {
        d_desc_lexicon_free(lexicon);

        return NULL;
    }

    for (i = 0; i < 64u; ++i)
    {
        lexicon->buckets[i] = D_DESC_NO_ITEM;
    }

    return lexicon;
}

void
d_desc_lexicon_free(
    struct dj_desc_lexicon* _lexicon
)
{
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

// a text as the index keys it: lower-cased (d_desc_fold), a run of spaces
// and tabs one space, none before the first word; its length as snprintf
// counts it, what fits never cut inside a character, and in *_words how
// many words it has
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
    size_t w;
    int    space = 0;

    *_words = 1;

    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    for (; i < _size; i += w)
    {
        w = d_desc_char_at(_text, _size, i, NULL);

        if ( (_text[i] == ' ') || (_text[i] == '\t') )
        {
            space = 1;

            continue;
        }

        if ( (space != 0) && (n != 0u) )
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

        if (n + w < _capacity)
        {
            d_desc_fold(_text + i, w, _out + n);
            _out[n + w] = '\0';
        }

        n += w;
    }

    return n;
}

static int
d_internal_desc_rehash(
    struct dj_desc_lexicon* _lexicon
)
{
    uint32_t* buckets;
    size_t    count = _lexicon->bucket_count * 2u;
    size_t    i;
    size_t    b;

    buckets = (uint32_t*)malloc(sizeof(uint32_t) * count);

    if (buckets == NULL)
    {
        return -1;
    }

    for (i = 0; i < count; ++i)
    {
        buckets[i] = D_DESC_NO_ITEM;
    }

    for (i = 0; i < _lexicon->item_count; ++i)
    {
        b = (size_t)(_lexicon->items[i].hash & (count - 1u));
        _lexicon->items[i].next = buckets[b];
        buckets[b] = (uint32_t)i;
    }

    free(_lexicon->buckets);
    _lexicon->buckets      = buckets;
    _lexicon->bucket_count = count;

    return 0;
}

static int
d_internal_desc_index(
    struct dj_desc_lexicon*   _lexicon,
    const char*               _form,
    uint32_t                  _entry,
    uint16_t                  _which
)
{
    struct dj_desc_index_item* item;
    struct dj_desc_index_item*   grown;
    char                         key[256];
    size_t                       size;
    size_t                       b;
    uint16_t                     words;
    uint32_t                     i;

    size = d_internal_desc_key(_form, strlen(_form), key, sizeof(key),
                               &words);

    if ( (size == 0u) || (size >= sizeof(key)) )
    {
        return (size == 0u) ? 0 : -1;
    }

    // a form already indexed for this entry (an invariant plural) once
    b = (size_t)(d_desc_fnv(key, size, D_DESC_FNV_OFFSET) &
                 (_lexicon->bucket_count - 1u));

    for (i = _lexicon->buckets[b]; i != D_DESC_NO_ITEM;
         i = _lexicon->items[i].next)
    {
        if ( (_lexicon->items[i].entry == _entry) &&
             (_lexicon->items[i].form == _which) &&
             (_lexicon->items[i].size == size) &&
             (memcmp(_lexicon->items[i].key, key, size) == 0) )
        {
            return 0;
        }
    }

    if (_lexicon->item_count == _lexicon->item_capacity)
    {
        size  = (_lexicon->item_capacity == 0u) ? 64u
                                                : _lexicon->item_capacity * 2u;
        grown = (struct dj_desc_index_item*)realloc(
                    _lexicon->items, sizeof(*grown) * size);

        if (grown == NULL)
        {
            return -1;
        }

        _lexicon->items         = grown;
        _lexicon->item_capacity = size;
        size = d_internal_desc_key(_form, strlen(_form), key, sizeof(key),
                                   &words);
    }

    item        = &_lexicon->items[_lexicon->item_count];
    item->key   = d_desc_arena_text(&_lexicon->arena, key, size);
    item->size  = (uint32_t)size;
    item->hash  = d_desc_fnv(key, size, D_DESC_FNV_OFFSET);
    item->entry = _entry;
    item->form  = _which;
    item->words = words;

    if (item->key == NULL)
    {
        return -1;
    }

    b = (size_t)(item->hash & (_lexicon->bucket_count - 1u));
    item->next = _lexicon->buckets[b];
    _lexicon->buckets[b] = (uint32_t)_lexicon->item_count;
    ++_lexicon->item_count;

    if (words > _lexicon->words_most)
    {
        _lexicon->words_most = words;
    }

    if (_lexicon->item_count > _lexicon->bucket_count * 2u)
    {
        return d_internal_desc_rehash(_lexicon);
    }

    return 0;
}


//==============================================================================
// 5.  ADDING
//==============================================================================

static long
d_internal_desc_find_live(
    const struct dj_desc_lexicon*   _lexicon,
    const char*                     _lemma,
    unsigned                        _category
)
{
    char     key[256];
    size_t   size;
    uint16_t words;
    uint64_t hash;
    uint32_t i;
    const struct dj_desc_entry* entry;

    size = d_internal_desc_key(_lemma, strlen(_lemma), key, sizeof(key),
                               &words);

    if (size >= sizeof(key))
    {
        return -1;
    }

    hash = d_desc_fnv(key, size, D_DESC_FNV_OFFSET);

    for (i = _lexicon->buckets[hash & (_lexicon->bucket_count - 1u)];
         i != D_DESC_NO_ITEM; i = _lexicon->items[i].next)
    {
        if ( (_lexicon->items[i].hash != hash) ||
             (_lexicon->items[i].form != D_DESC_WORD_FORM_BASE) ||
             (_lexicon->dead[_lexicon->items[i].entry] != 0u) )
        {
            continue;
        }

        entry = &_lexicon->entries[_lexicon->items[i].entry];

        if ( ((_category == 0u) || (entry->category == _category)) &&
             d_desc_same_word(entry->lemma, _lemma) )
        {
            return (long)_lexicon->items[i].entry;
        }
    }

    return -1;
}

static const char*
d_internal_desc_copy(
    struct dj_desc_lexicon*   _lexicon,
    const char*               _text,
    int*                      _failed
)
{
    const char* copy;

    if (_text == NULL)
    {
        return NULL;
    }

    copy = d_desc_arena_text(&_lexicon->arena, _text, strlen(_text));

    if (copy == NULL)
    {
        *_failed = 1;
    }

    return copy;
}

int
d_desc_lexicon_add(
    struct dj_desc_lexicon*       _lexicon,
    const struct dj_desc_entry*   _entry,
    unsigned                      _policy
)
{
    struct dj_desc_entry* entry;
    struct dj_desc_entry*   grown;
    uint8_t*                dead;
    char                    form[256];
    size_t                  capacity;
    long                    there;
    unsigned                f;
    int                     failed = 0;
    uint32_t                index;

    if ( (_lexicon == NULL) || (_entry == NULL) || (_entry->lemma == NULL) ||
         (_entry->lemma[0] == '\0') || (_entry->category == 0u) ||
         (_entry->category >= D_DESC_CATEGORIES) )
    {
        return -1;
    }

    there = d_internal_desc_find_live(_lexicon, _entry->lemma,
                                      _entry->category);

    if (there >= 0)
    {
        if (_policy != D_DESC_POLICY_REPLACE)
        {
            return 1;
        }

        _lexicon->dead[there] = 1;
        --_lexicon->live;
    }

    if (_lexicon->count == _lexicon->capacity)
    {
        capacity = (_lexicon->capacity == 0u) ? 32u : _lexicon->capacity * 2u;
        grown    = (struct dj_desc_entry*)realloc(
                       _lexicon->entries, sizeof(*grown) * capacity);

        if (grown == NULL)
        {
            return -1;
        }

        _lexicon->entries = grown;
        dead = (uint8_t*)realloc(_lexicon->dead, capacity);

        if (dead == NULL)
        {
            return -1;
        }

        _lexicon->dead     = dead;
        _lexicon->capacity = capacity;
    }

    index        = (uint32_t)_lexicon->count;
    entry        = &_lexicon->entries[index];
    *entry       = *_entry;
    entry->lemma = d_internal_desc_copy(_lexicon, _entry->lemma, &failed);

    for (f = 0; f < D_DESC_FORMS; ++f)
    {
        entry->forms[f] = d_internal_desc_copy(_lexicon, _entry->forms[f],
                                               &failed);
    }

    entry->sense  = d_internal_desc_copy(_lexicon, _entry->sense, &failed);
    entry->domain = d_internal_desc_copy(_lexicon, _entry->domain, &failed);
    entry->gloss  = d_internal_desc_copy(_lexicon, _entry->gloss, &failed);

    if (failed)
    {
        return -1;
    }

    _lexicon->dead[index] = 0;
    ++_lexicon->count;
    ++_lexicon->live;

    // every form the category has, the entry's or the rule's
    for (f = 0; f < D_DESC_FORMS; ++f)
    {
        if ( (f != D_DESC_WORD_FORM_BASE) &&
             (d_desc_form_spec(_lexicon->language, entry->category, f) ==
              NULL) )
        {
            continue;
        }

        if (d_desc_lexicon_form(_lexicon, entry, f, form, sizeof(form)) >=
            sizeof(form))
        {
            continue;
        }

        if ( (form[0] != '\0') &&
             (d_internal_desc_index(_lexicon, form, index,
                                    (uint16_t)f) != 0) )
        {
            return -1;
        }
    }

    return 0;
}

size_t
d_desc_lexicon_form(
    const struct dj_desc_lexicon*   _lexicon,
    const struct dj_desc_entry*     _entry,
    unsigned                        _form,
    char*                           _out,
    size_t                          _capacity
)
{
    if (_lexicon == NULL)
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    return d_desc_entry_form(_lexicon->language, _entry, _form, _out,
                             _capacity);
}

/*
d_desc_entry_form
  An entry's form, as its language writes it: the one it lists, or the
rule's; 0 for a form its category does not have.
*/
size_t
d_desc_entry_form(
    const struct dj_desc_language*   _language,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
)
{
    const char* given;
    size_t      size;

    if ( (_language == NULL) || (_entry == NULL) || (_form >= D_DESC_FORMS) )
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    given = (_form == D_DESC_WORD_FORM_BASE) ? _entry->lemma
                                             : _entry->forms[_form];

    // a form its category does not have, unless the entry lists it
    if ( (given == NULL) && (_form != D_DESC_WORD_FORM_BASE) &&
         (d_desc_form_spec(_language, _entry->category, _form) == NULL) )
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    if (given == NULL)
    {
        return d_desc_inflect(_language, _entry, _form, _out, _capacity);
    }

    size = strlen(given);

    if (_capacity != 0u)
    {
        memcpy(_out, given, (size < _capacity) ? size : _capacity - 1u);
        _out[(size < _capacity) ? size : _capacity - 1u] = '\0';
    }

    return size;
}


//==============================================================================
// 6.  THE .LEX TEXT
//==============================================================================

struct dj_internal_desc_field
{
    const char* text;
    size_t      size;
};

static const char* const d_internal_desc_flag_names[] =
{
    "an", "a", "invariant", "plural-only", "mass", "the", "double",
    "function", "spelled", "aspirate", NULL
};

// a field: a word, or a quoted text, or key="quoted text". Returns how many
// fields, or _capacity + 1 when the line has more; *_unended is set when a
// field's quote is not closed
static size_t
d_internal_desc_fields(
    const char*                      _line,
    size_t                           _size,
    struct dj_internal_desc_field*   _out,
    size_t                           _capacity,
    int*                             _unended
)
{
    size_t i = 0;
    size_t n = 0;
    size_t start;
    int    quoted;

    *_unended = 0;

    while (i < _size)
    {
        while ( (i < _size) && ((_line[i] == ' ') || (_line[i] == '\t')) )
        {
            ++i;
        }

        if ( (i >= _size) || (_line[i] == '#') )
        {
            break;
        }

        if (n >= _capacity)
        {
            return _capacity + 1u;
        }

        start  = i;
        quoted = 0;

        while (i < _size)
        {
            if (_line[i] == '"')
            {
                quoted = !quoted;
            }
            else if ( !quoted && ((_line[i] == ' ') || (_line[i] == '\t')) )
            {
                break;
            }

            ++i;
        }

        *_unended      = *_unended || quoted;
        _out[n].text = _line + start;
        _out[n].size = i - start;
        ++n;
    }

    return n;
}

static char*
d_internal_desc_unquote(
    struct dj_desc_lexicon*   _lexicon,
    const char*               _text,
    size_t                    _size
)
{
    if ( (_size >= 2u) && (_text[0] == '"') && (_text[_size - 1] == '"') )
    {
        return d_desc_arena_text(&_lexicon->arena, _text + 1, _size - 2u);
    }

    return d_desc_arena_text(&_lexicon->arena, _text, _size);
}

static int
d_internal_desc_why(
    char*       _why,
    size_t      _capacity,
    const char* _what,
    const char* _text,
    size_t      _size
)
{
    if ( (_why != NULL) && (_capacity != 0u) )
    {
        snprintf(_why, _capacity, "%s: '%.*s'", _what,
                 (int)((_size > 60u) ? 60u : _size), _text);
    }

    return -1;
}

// a decimal number, all digits and at most _most; 0 when read, else -1
static int
d_internal_desc_count(
    const char* _text,
    size_t      _size,
    uint32_t    _most,
    uint32_t*   _out
)
{
    uint32_t value = 0u;
    size_t   i;

    if (_size == 0u)
    {
        return -1;
    }

    for (i = 0; i < _size; ++i)
    {
        if ( (_text[i] < '0') || (_text[i] > '9') ||
             (value > (_most - (uint32_t)(_text[i] - '0')) / 10u) )
        {
            return -1;
        }

        value = value * 10u + (uint32_t)(_text[i] - '0');
    }

    *_out = value;

    return 0;
}

// a lemma's words: one, and one more for each space
static size_t
d_internal_desc_words(
    const char* _lemma
)
{
    size_t n = 1u;

    for (; *_lemma != '\0'; ++_lemma)
    {
        n += (*_lemma == ' ') ? 1u : 0u;
    }

    return n;
}

// a field with no "=": a flag, or the word's own features ("f", "1.sg")
static int
d_internal_desc_flagged(
    struct dj_desc_lexicon*                _lexicon,
    struct dj_desc_entry*                  _entry,
    const struct dj_internal_desc_field*   _field,
    char*                                  _why,
    size_t                                 _why_capacity
)
{
    dj_desc_features   features;
    size_t             k;

    for (k = 0; d_internal_desc_flag_names[k] != NULL; ++k)
    {
        if ( (strlen(d_internal_desc_flag_names[k]) == _field->size) &&
             (memcmp(d_internal_desc_flag_names[k], _field->text,
                     _field->size) == 0) )
        {
            _entry->flags |= (uint16_t)(1u << k);

            return 0;
        }
    }

    if (d_desc_features_read(_lexicon->language, _field->text, _field->size,
                             &features) != 0)
    {
        return d_internal_desc_why(_why, _why_capacity, "not a flag",
                                   _field->text, _field->size);
    }

    _entry->features = d_desc_features_merge(_lexicon->language, features,
                                             _entry->features);

    return 0;
}

// a field KEY=VALUE: a form the rules do not give, or sense, gloss, domain,
// class or rank
static int
d_internal_desc_keyed(
    struct dj_desc_lexicon*                _lexicon,
    struct dj_desc_entry*                  _entry,
    const struct dj_internal_desc_field*   _field,
    size_t                                 _eq,
    char*                                  _why,
    size_t                                 _why_capacity
)
{
    const struct dj_desc_form_spec*   spec;
    const char*                       key  = _field->text;
    const char*                       text = _field->text + _eq + 1u;
    size_t                            size = _field->size - _eq - 1u;
    const char*                       value;
    uint32_t                          count;

    spec = d_desc_form_named(_lexicon->language, _entry->category, key, _eq);

    if ( ((spec == NULL) || (spec->form == D_DESC_WORD_FORM_BASE)) &&
         ( ((_eq == 5u) && (memcmp(key, "class", 5) == 0)) ||
           ((_eq == 4u) && (memcmp(key, "rank", 4) == 0)) ) )
    {
        if (d_internal_desc_count(text, size, (_eq == 5u) ? 255u
                                  : 0xFFFFFFFFu, &count) != 0)
        {
            return d_internal_desc_why(_why, _why_capacity, "not a number",
                                       key, _field->size);
        }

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

    value = d_internal_desc_unquote(_lexicon, text, size);

    if (value == NULL)
    {
        return -1;
    }

    if ( (spec != NULL) && (spec->form != D_DESC_WORD_FORM_BASE) )
    {
        _entry->forms[spec->form] = value;
    }
    else if ( (_eq == 5u) && (memcmp(key, "sense", 5) == 0) )
    {
        _entry->sense = value;
    }
    else if ( (_eq == 5u) && (memcmp(key, "gloss", 5) == 0) )
    {
        _entry->gloss = value;
    }
    else if ( (_eq == 6u) && (memcmp(key, "domain", 6) == 0) )
    {
        _entry->domain = value;
    }
    else
    {
        return d_internal_desc_why(_why, _why_capacity, "not a field", key,
                                   _field->size);
    }

    return 0;
}

// the line's first field, @domain: the domain of the entries after it
static int
d_internal_desc_domain(
    struct dj_desc_lexicon*                _lexicon,
    const struct dj_internal_desc_field*   _fields,
    size_t                                 _n,
    const char**                           _domain
)
{
    if (_n != 2u)
    {
        return 1;
    }

    *_domain = d_internal_desc_unquote(_lexicon, _fields[1].text,
                                       _fields[1].size);

    return (*_domain == NULL) ? -1 : 0;
}

static int
d_internal_desc_line(
    struct dj_desc_lexicon*   _lexicon,
    const char*               _line,
    size_t                    _size,
    const char**              _domain,
    char*                     _why,
    size_t                    _why_capacity
)
{
    struct dj_internal_desc_field   fields[D_DESC_LEX_FIELDS];
    struct dj_desc_entry            entry;
    size_t                          n;
    size_t                          i;
    size_t                          eq;
    int                             unended;
    int                             r;

    n = d_internal_desc_fields(_line, _size, fields, D_DESC_LEX_FIELDS,
                               &unended);

    if (n > D_DESC_LEX_FIELDS)
    {
        return d_internal_desc_why(_why, _why_capacity,
                                   "more fields than a line holds", _line,
                                   _size);
    }

    if (unended)
    {
        return d_internal_desc_why(_why, _why_capacity, "an unended quote",
                                   _line, _size);
    }

    if (n == 0u)
    {
        return 0;
    }

    if ( (fields[0].size == 7u) && (memcmp(fields[0].text, "@domain", 7) == 0) )
    {
        r = d_internal_desc_domain(_lexicon, fields, n, _domain);

        return (r > 0) ? d_internal_desc_why(_why, _why_capacity,
                                             "@domain takes one name", _line,
                                             _size)
                       : r;
    }

    memset(&entry, 0, sizeof(entry));
    entry.category = (uint16_t)d_desc_category_find(fields[0].text,
                                                    fields[0].size);
    entry.domain   = *_domain;

    if ( (entry.category == 0u) || (n < 2u) )
    {
        return d_internal_desc_why(_why, _why_capacity,
                                   "not a category and a word", _line,
                                   _size);
    }

    entry.lemma = d_internal_desc_unquote(_lexicon, fields[1].text,
                                          fields[1].size);

    if (entry.lemma == NULL)
    {
        return -1;
    }

    if (d_internal_desc_words(entry.lemma) > D_DESC_LEMMA_WORDS)
    {
        return d_internal_desc_why(_why, _why_capacity,
                                   "a lemma of more words than a reading "
                                   "looks up", fields[1].text,
                                   fields[1].size);
    }

    for (i = 2; i < n; ++i)
    {
        for (eq = 0; (eq < fields[i].size) && (fields[i].text[eq] != '=');
             ++eq)
        {
        }

        r = (eq == fields[i].size)
                ? d_internal_desc_flagged(_lexicon, &entry, &fields[i], _why,
                                          _why_capacity)
                : d_internal_desc_keyed(_lexicon, &entry, &fields[i], eq,
                                        _why, _why_capacity);

        if (r != 0)
        {
            return r;
        }
    }

    return (d_desc_lexicon_add(_lexicon, &entry,
                               D_DESC_POLICY_REPLACE) < 0) ? -1 : 0;
}

int
d_desc_lexicon_load(
    struct dj_desc_lexicon*   _lexicon,
    const char*               _text,
    size_t                    _size,
    char*                     _why,
    size_t                    _why_capacity
)
{
    const char* domain = NULL;
    size_t      at     = 0;
    size_t      end;
    int         line   = 0;

    if ( (_lexicon == NULL) || (_text == NULL) )
    {
        return -1;
    }

    if ( (_why != NULL) && (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    while (at < _size)
    {
        ++line;

        for (end = at; (end < _size) && (_text[end] != '\n'); ++end)
        {
        }

        if (d_internal_desc_line(_lexicon, _text + at,
                                 ((end > at) && (_text[end - 1] == '\r'))
                                       ? end - at - 1u : end - at,
                                   &domain, _why, _why_capacity) != 0)
        {
            return line;
        }

        at = end + 1u;
    }

    return 0;
}

// lines joined, each ended by a newline, into memory the caller frees
char*
d_desc_join_lines(
    const char* const* _lines,
    size_t*            _size
)
{
    char*  text;
    size_t total = 0;
    size_t at    = 0;
    size_t n;
    size_t i;

    for (i = 0; (_lines != NULL) && (_lines[i] != NULL); ++i)
    {
        total += strlen(_lines[i]) + 1u;
    }

    text = (char*)malloc(total + 1u);

    if (text == NULL)
    {
        return NULL;
    }

    for (i = 0; (_lines != NULL) && (_lines[i] != NULL); ++i)
    {
        n = strlen(_lines[i]);
        memcpy(text + at, _lines[i], n);
        at += n;
        text[at++] = '\n';
    }

    text[at] = '\0';
    *_size   = at;

    return text;
}

int
d_desc_lexicon_load_lines(
    struct dj_desc_lexicon*   _lexicon,
    const char* const*        _lines,
    char*                     _why,
    size_t                    _why_capacity
)
{
    char*  text;
    size_t size = 0;
    int    line;

    if ( (_lexicon == NULL) || (_lines == NULL) )
    {
        return -1;
    }

    text = d_desc_join_lines(_lines, &size);

    if (text == NULL)
    {
        return -1;
    }

    line = d_desc_lexicon_load(_lexicon, text, size, _why, _why_capacity);
    free(text);

    return line;
}



//==============================================================================
// 7.  MERGING, SPLITTING AND READING
//==============================================================================

int
d_desc_lexicon_merge(
    struct dj_desc_lexicon*         _into,
    const struct dj_desc_lexicon*   _from,
    unsigned                        _policy
)
{
    size_t i;
    int    kept = 0;
    int    r;

    if ( (_into == NULL) || (_from == NULL) ||
         (_into->language != _from->language) )
    {
        return -1;
    }

    for (i = 0; i < _from->count; ++i)
    {
        if (_from->dead[i] != 0u)
        {
            continue;
        }

        r = d_desc_lexicon_add(_into, &_from->entries[i], _policy);

        if (r < 0)
        {
            return -1;
        }

        kept += r;
    }

    return kept;
}

static int
d_internal_desc_within(
    const char* _domain,
    const char* _prefix
)
{
    size_t n;

    if (_prefix == NULL)
    {
        return ( (_domain == NULL) || (strcmp(_domain, "core") == 0) ) ? 1 : 0;
    }

    if (_domain == NULL)
    {
        return 0;
    }

    n = strlen(_prefix);

    return ( (strncmp(_domain, _prefix, n) == 0) &&
             ((_domain[n] == '\0') || (_domain[n] == '.')) ) ? 1 : 0;
}

int
d_desc_lexicon_split(
    struct dj_desc_lexicon*         _into,
    const struct dj_desc_lexicon*   _from,
    const char*                     _domain
)
{
    size_t i;
    int    added = 0;
    int    r;

    if ( (_into == NULL) || (_from == NULL) ||
         (_into->language != _from->language) )
    {
        return -1;
    }

    for (i = 0; i < _from->count; ++i)
    {
        if ( (_from->dead[i] != 0u) ||
             !d_internal_desc_within(_from->entries[i].domain, _domain) )
        {
            continue;
        }

        r = d_desc_lexicon_add(_into, &_from->entries[i],
                               D_DESC_POLICY_REPLACE);

        if (r < 0)
        {
            return -1;
        }

        added += (r == 0) ? 1 : 0;
    }

    return added;
}

// a source's entry by index, or NULL: past its last, or no source
static const struct dj_desc_entry*
d_internal_desc_sourced(
    const struct dj_desc_lexicon*   _lexicon,
    size_t                          _index
)
{
    if ( (_lexicon->source == NULL) || (_lexicon->source->entry == NULL) )
    {
        return NULL;
    }

    return _lexicon->source->entry(_lexicon->source->context, _index);
}

/*
d_internal_desc_analyse_source
  The ways a key (d_internal_desc_key's) is a form of a source's entry:
each entry's forms made as the lexicon's own are, by its language, and
compared by their keys.
*/
static size_t
d_internal_desc_analyse_source(
    const struct dj_desc_lexicon*   _lexicon,
    const char*                     _key,
    size_t                          _size,
    uint16_t                        _words,
    struct dj_desc_analysis*        _out,
    size_t                          _capacity
)
{
    const struct dj_desc_entry*       entry;
    const struct dj_desc_form_spec*   spec;
    char                              text[256];
    char                              key[256];
    size_t                            n = 0;
    size_t                            k;
    size_t                            size;
    unsigned                          form;
    uint16_t                          words;

    for (k = 0; (entry = d_internal_desc_sourced(_lexicon, k)) != NULL; ++k)
    {
        for (form = 0; form < D_DESC_FORMS; ++form)
        {
            spec = d_desc_form_spec(_lexicon->language, entry->category,
                                    form);

            if ( (form != D_DESC_WORD_FORM_BASE) && (spec == NULL) &&
                 (entry->forms[form] == NULL) )
            {
                continue;
            }

            size = d_desc_entry_form(_lexicon->language, entry, form, text,
                                     sizeof(text));

            if ( (size == 0u) || (size >= sizeof(text)) )
            {
                continue;
            }

            size = d_internal_desc_key(text, size, key, sizeof(key),
                                       &words);

            if ( (size != _size) || (memcmp(key, _key, size) != 0) )
            {
                continue;
            }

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

size_t
d_desc_lexicon_count(
    const struct dj_desc_lexicon* _lexicon
)
{
    size_t n = 0;

    if (_lexicon == NULL)
    {
        return 0u;
    }

    while (d_internal_desc_sourced(_lexicon, n) != NULL)
    {
        ++n;
    }

    return _lexicon->live + n;
}

const char*
d_desc_lexicon_name(
    const struct dj_desc_lexicon* _lexicon
)
{
    return (_lexicon != NULL) ? _lexicon->name : "";
}

const struct dj_desc_entry*
d_desc_lexicon_entry(
    const struct dj_desc_lexicon*   _lexicon,
    size_t                          _index
)
{
    size_t i;

    if (_lexicon == NULL)
    {
        return NULL;
    }

    for (i = 0; i < _lexicon->count; ++i)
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

    return d_internal_desc_sourced(_lexicon, _index);
}

const struct dj_desc_entry*
d_desc_lexicon_find(
    const struct dj_desc_lexicon*   _lexicon,
    const char*                     _lemma,
    unsigned                        _category
)
{
    const struct dj_desc_entry*   entry;
    long                          i;
    size_t                        k;

    if ( (_lexicon == NULL) || (_lemma == NULL) )
    {
        return NULL;
    }

    i = d_internal_desc_find_live(_lexicon, _lemma, _category);

    if (i >= 0)
    {
        return &_lexicon->entries[i];
    }

    for (k = 0; (entry = d_internal_desc_sourced(_lexicon, k)) != NULL; ++k)
    {
        if ( ((_category == 0u) || (entry->category == _category)) &&
             (entry->lemma != NULL) && (strcmp(entry->lemma, _lemma) == 0) )
        {
            return entry;
        }
    }

    return NULL;
}

size_t
d_desc_lexicon_analyse(
    const struct dj_desc_lexicon*   _lexicon,
    const char*                     _text,
    size_t                          _size,
    struct dj_desc_analysis*        _out,
    size_t                          _capacity
)
{
    char     key[256];
    size_t   size;
    size_t   n = 0;
    uint16_t words;
    uint64_t hash;
    uint32_t i;

    if ( (_lexicon == NULL) || (_text == NULL) )
    {
        return 0;
    }

    size = d_internal_desc_key(_text, _size, key, sizeof(key), &words);

    if ( (size == 0u) || (size >= sizeof(key)) )
    {
        return 0;
    }

    hash = d_desc_fnv(key, size, D_DESC_FNV_OFFSET);

    for (i = _lexicon->buckets[hash & (_lexicon->bucket_count - 1u)];
         i != D_DESC_NO_ITEM; i = _lexicon->items[i].next)
    {
        if ( (_lexicon->items[i].hash != hash) ||
             (_lexicon->items[i].size != size) ||
             (memcmp(_lexicon->items[i].key, key, size) != 0) ||
             (_lexicon->dead[_lexicon->items[i].entry] != 0u) )
        {
            continue;
        }

        if (n < _capacity)
        {
            _out[n].entry = &_lexicon->entries[_lexicon->items[i].entry];
            _out[n].form  = _lexicon->items[i].form;
            _out[n].words = words;
        }

        ++n;
    }

    return n + d_internal_desc_analyse_source(_lexicon, key, size, words,
                                              (n < _capacity)   ? _out + n
                                                                : NULL,
                                                (n < _capacity)
                                                    ? _capacity - n : 0u);
}

void
d_desc_lexicon_source(
    struct dj_desc_lexicon*        _lexicon,
    const struct dj_desc_source*   _source
)
{
    if (_lexicon != NULL)
    {
        _lexicon->source = _source;
    }

    return;
}


//==============================================================================
// 8.  WRITING
//==============================================================================

static void
d_internal_desc_append_text(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text
)
{
    size_t n = strlen(_text);
    size_t i;

    for (i = 0; i < n; ++i)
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
d_internal_desc_put_value(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text
)
{
    int quote = (strchr(_text, ' ') != NULL) || (_text[0] == '\0');

    if (quote)
    {
        d_internal_desc_append_text(_out, _capacity, _at, "\"");
    }

    d_internal_desc_append_text(_out, _capacity, _at, _text);

    if (quote)
    {
        d_internal_desc_append_text(_out, _capacity, _at, "\"");
    }

    return;
}

static int
d_internal_desc_order(
    const void* _a,
    const void* _b
)
{
    const struct dj_desc_entry* a = *(const struct dj_desc_entry* const*)_a;
    const struct dj_desc_entry*   b = *(const struct dj_desc_entry* const*)_b;
    int                           c;

    if (a->category != b->category)
    {
        return (a->category < b->category) ? -1 : 1;
    }

    c = strcmp(a->lemma, b->lemma);

    if (c != 0)
    {
        return c;
    }

    return strcmp((a->domain != NULL) ? a->domain : "",
                  (b->domain != NULL) ? b->domain : "");
}

size_t
d_desc_lexicon_write(
    const struct dj_desc_lexicon*   _lexicon,
    char*                           _out,
    size_t                          _capacity
)
{
    const struct dj_desc_entry**      sorted;
    const struct dj_desc_entry*       e;
    const struct dj_desc_form_spec*   spec;
    char                              number[64];
    size_t                         at = 0;
    size_t                         n  = 0;
    size_t                         i;
    unsigned                       k;

    if (_lexicon == NULL)
    {
        return 0;
    }

    sorted = (const struct dj_desc_entry**)malloc(
                 sizeof(*sorted) * (_lexicon->count + 1u));

    if (sorted == NULL)
    {
        return 0;
    }

    for (i = 0; i < _lexicon->count; ++i)
    {
        if (_lexicon->dead[i] == 0u)
        {
            sorted[n++] = &_lexicon->entries[i];
        }
    }

    qsort((void*)sorted, n, sizeof(*sorted), d_internal_desc_order);

    for (i = 0; i < n; ++i)
    {
        e = sorted[i];
        d_internal_desc_append_text(_out, _capacity, &at,
                                    d_desc_category_name(e->category));
        d_internal_desc_append_text(_out, _capacity, &at, " ");
        d_internal_desc_put_value(_out, _capacity, &at, e->lemma);

        for (k = 0; d_internal_desc_flag_names[k] != NULL; ++k)
        {
            if (e->flags & (1u << k))
            {
                d_internal_desc_append_text(_out, _capacity, &at, " ");
                d_internal_desc_append_text(_out, _capacity, &at,
                                            d_internal_desc_flag_names[k]);
            }
        }

        if (e->features != 0u)
        {
            (void)d_desc_features_write(_lexicon->language, e->features,
                                        number, sizeof(number));
            d_internal_desc_append_text(_out, _capacity, &at, " ");
            d_internal_desc_append_text(_out, _capacity, &at, number);
        }

        if (e->inflection != 0u)
        {
            snprintf(number, sizeof(number), " class=%u",
                     (unsigned)e->inflection);
            d_internal_desc_append_text(_out, _capacity, &at, number);
        }

        for (k = 1; k < D_DESC_FORMS; ++k)
        {
            spec = d_desc_form_spec(_lexicon->language, e->category,
                                    (unsigned)k);

            if ( (e->forms[k] != NULL) && (spec != NULL) &&
                 (spec->name != NULL) )
            {
                d_internal_desc_append_text(_out, _capacity, &at, " ");
                d_internal_desc_append_text(_out, _capacity, &at, spec->name);
                d_internal_desc_append_text(_out, _capacity, &at, "=");
                d_internal_desc_put_value(_out, _capacity, &at, e->forms[k]);
            }
        }

        if (e->sense != NULL)
        {
            d_internal_desc_append_text(_out, _capacity, &at, " sense=");
            d_internal_desc_put_value(_out, _capacity, &at, e->sense);
        }

        if ( (e->domain != NULL) && (strcmp(e->domain, "core") != 0) )
        {
            d_internal_desc_append_text(_out, _capacity, &at, " domain=");
            d_internal_desc_put_value(_out, _capacity, &at, e->domain);
        }

        if (e->rank != 0u)
        {
            snprintf(number, sizeof(number), " rank=%lu",
                     (unsigned long)e->rank);
            d_internal_desc_append_text(_out, _capacity, &at, number);
        }

        if (e->gloss != NULL)
        {
            d_internal_desc_append_text(_out, _capacity, &at, " gloss=");
            d_internal_desc_put_value(_out, _capacity, &at, e->gloss);
        }

        d_internal_desc_append_text(_out, _capacity, &at, "\n");
    }

    free((void*)sorted);

    if (_capacity != 0u)
    {
        _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
    }

    return at;
}

uint64_t
d_desc_lexicon_hash(
    const struct dj_desc_lexicon* _lexicon
)
{
    char*    text;
    size_t   size;
    uint64_t hash;

    size = d_desc_lexicon_write(_lexicon, NULL, 0);
    text = (char*)malloc(size + 1u);

    if (text == NULL)
    {
        return 0;
    }

    d_desc_lexicon_write(_lexicon, text, size + 1u);
    hash = d_desc_fnv(text, size, D_DESC_FNV_OFFSET);
    free(text);

    return hash;
}
