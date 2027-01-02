/*******************************************************************************
* djinterp [tools]                                           desc_gen_concepts.c
*
*   desc_gen's concepts (DS136 B): the names a word's sense may give. The first
* step names one for each English lemma, as it is: every sense an English
* lexicon's entry gives - its sense=, else its lemma - is a concept, and so is
* each line of res/desc/core.concepts and of a module's
* res/desc/<domain>.concepts, the concepts no English word names. Each word of
* a language other than English names one by its sense: an entry that gives
* sense=, and one of a category a meaning takes a word's sense from (noun,
* verb, adj, adv, prep, pronoun, modal, op); another that gives none is said
* as its grammar writes it, and names none. A lexicon's file names the core's
* concepts and those of its own name: fr/container.stack.lex names English's
* core.lex's and container.stack.lex's senses, and core.concepts' and
* container.stack.concepts' lines.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_concepts.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <string.h>  // strcmp, strlen, strncmp


/*
TABLE OF CONTENTS
=================
1.  A LINE'S FIELDS
2.  A CONCEPTS FILE
3.  THE CHECK
*/


//==============================================================================
// 1.  A LINE'S FIELDS
//==============================================================================

// D_DESC_GEN_RES
//   constant: where the languages are, under the root.
#define D_DESC_GEN_RES "res/desc"

// D_INTERNAL_DESC_GEN_NAME_WORDS
//   constant: the most words a quoted name holds, as a lexicon's quoted lemma
// does (D_DESC_LEMMA_WORDS).
#define D_INTERNAL_DESC_GEN_NAME_WORDS 6u

// dj_internal_desc_gen_concept
//   struct: a concept as it is named: its name, and the domain whose files
// name it - core, or a module's stem.
struct dj_internal_desc_gen_concept
{
    const char* name;
    const char* domain;
};

// dj_internal_desc_gen_sense
//   struct: what a lexicon's line names: its number and text, its category,
// its sense - its sense=, else its lemma - and whether it gave sense=.
struct dj_internal_desc_gen_sense
{
    size_t      number;
    const char* text;
    const char* category;
    const char* names;
    int         given;
};

// dj_internal_desc_gen_concept_kinds
//   constant: the categories a meaning takes a word's sense from: those the
// grammars' slots take ({noun...}, {verb...}), and op, which the calculator
// reads.
static const char* const dj_internal_desc_gen_concept_kinds[] =
{
    "noun",
    "verb",
    "adj",
    "adv",
    "prep",
    "pronoun",
    "modal",
    "op",
    NULL
};

/**
 * @brief A line's fields, as a lexicon's are read: runs of other than space
 *        and tab, a "quoted" part's white space kept in its field, up to a #
 *        that begins a field outside a quote.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in]     _line    the line.
 * @param[out]    _fields  its fields (const char*), put at its end.
 * @param[out]    _open    1 where a quote is left open at its end, else 0.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_fields(
    struct dj_desc_gen*       _gen,
    const char*               _line,
    struct dj_desc_gen_array* _fields,
    int*                      _open
)
{
    size_t i    = 0u;
    int    held = 0;

    *_open = 0;

    // each field, until the line or a comment ends it
    while ( (held == 0) &&
            (_line[i] != '\0') )
    {
        size_t start  = 0u;
        int    quoted = 0;

        // the white space before it
        while ( (_line[i] == ' ') ||
                (_line[i] == '\t') )
        {
            ++i;
        }

        // the line's end, or a comment
        if ( (_line[i] == '\0') ||
             (_line[i] == '#') )
        {
            break;
        }

        start = i;

        // its bytes, a quote's white space among them
        while ( (_line[i] != '\0') &&
                ( (quoted != 0) ||
                  ( (_line[i] != ' ') &&
                    (_line[i] != '\t') ) ) )
        {
            quoted = (_line[i] == '"') ? !quoted : quoted;
            ++i;
        }

        *_open = quoted;
        held   = d_desc_gen_push_str(_gen,
                                     _fields,
                                     d_desc_gen_copy(_gen,
                                                     _line + start,
                                                     i - start));
    }

    return held;
}

/**
 * @brief A field's text, its quotes taken off where it is quoted whole.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the field, or what follows its key's "=".
 * @return the text, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_unquote(
    struct dj_desc_gen* _gen,
    const char*         _text
)
{
    const size_t size = strlen(_text);

    // quoted whole: what is between its quotes
    if ( (size >= 2u)       &&
         (_text[0] == '"')  &&
         (_text[size - 1u] == '"') )
    {
        return d_desc_gen_copy(_gen,
                               _text + 1u,
                               size - 2u);
    }

    return _text;
}

/**
 * @brief Whether a byte may stand in a word of a name, as a lexicon's lemma's
 *        may (desc_lex.abnf's lex-wchar): visible ASCII but the quote, or
 *        any byte of a character past ASCII.
 *
 * @param[in] _c  the byte.
 * @return 1 where it may, else 0.
 */
static
int
d_internal_desc_gen_name_byte(
    char _c
)
{
    const unsigned char c = (unsigned char)_c;

    return ( (c >= 0x80u) ||
             ( (c > 0x20u)  &&
               (c < 0x7Fu)  &&
               (c != '"') ) ) ? 1 : 0;
}

/**
 * @brief Whether a field is a name, as a lexicon's lemma is
 *        (desc_lex.abnf's lex-lemma): a word, or up to six words quoted,
 *        one space between each.
 *
 * @param[in] _field  the field.
 * @return 1 where it is, else 0.
 */
static
int
d_internal_desc_gen_name_is(
    const char* _field
)
{
    const size_t size  = strlen(_field);
    size_t       words = 1u;
    size_t       i     = 0u;

    // a word: each byte one a word may hold
    if (_field[0] != '"')
    {
        // each byte
        for (i = 0u; i < size; ++i)
        {
            // one no word holds
            if (d_internal_desc_gen_name_byte(_field[i]) == 0)
            {
                return 0;
            }
        }

        return (size > 0u) ? 1 : 0;
    }

    // quoted: words between its quotes, one space between each
    if ( (size < 3u) ||
         (_field[size - 1u] != '"') )
    {
        return 0;
    }

    // each byte between them
    for (i = 1u; i + 1u < size; ++i)
    {
        // a space: one, between two words
        if (_field[i] == ' ')
        {
            if ( (i == 1u)         ||
                 (i + 2u == size)  ||
                 (_field[i + 1u] == ' ') )
            {
                return 0;
            }

            ++words;
        }
        // another byte: one a word holds
        else if (d_internal_desc_gen_name_byte(_field[i]) == 0)
        {
            return 0;
        }
    }

    return (words <= D_INTERNAL_DESC_GEN_NAME_WORDS) ? 1 : 0;
}


//==============================================================================
// 2.  A CONCEPTS FILE
//==============================================================================

/**
 * @brief Whether a run of lines named a text already.
 *
 * @param[in] _lines  the lines (dj_desc_gen_line).
 * @param[in] _text   the text.
 * @return the line that named it, or NULL.
 */
static
const struct dj_desc_gen_line*
d_internal_desc_gen_named_line(
    const struct dj_desc_gen_array* _lines,
    const char*                     _text
)
{
    size_t i = 0u;

    // each line, for the text
    for (i = 0u; i < _lines->count; ++i)
    {
        const struct dj_desc_gen_line* const line =
            (const struct dj_desc_gen_line*)d_desc_gen_at(_lines,
                                                          i);

        // the text: the line
        if (strcmp(line->text,
                   _text) == 0)
        {
            return line;
        }
    }

    return NULL;
}

/**
 * @brief One line of a concepts file: nothing, a comment, or concept NAME,
 *        its name put at the run's end.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _path    the file, for why.
 * @param[in]     _number  the line's number.
 * @param[in]     _line    the line.
 * @param[in,out] _names   the names (dj_desc_gen_line) read so far.
 * @return 0, or -1 for a line of another shape, a name named twice, or no
 *         memory, said.
 */
static
int
d_internal_desc_gen_concept_line(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    size_t                    _number,
    const char*               _line,
    struct dj_desc_gen_array* _names
)
{
    struct dj_desc_gen_array fields;  // filled before it is read
    struct dj_desc_gen_line* named = NULL;
    const char*              name  = NULL;
    int                      open  = 0;

    d_desc_gen_array_init(&fields,
                          sizeof(const char*));

    // its fields, read
    if (d_internal_desc_gen_fields(_gen,
                                   _line,
                                   &fields,
                                   &open) != 0)
    {
        return -1;
    }

    // none: a blank line, or a comment's
    if (fields.count == 0u)
    {
        return 0;
    }

    // concept NAME, and nothing after it but a comment
    if ( (open != 0)               ||
         (fields.count != 2u)      ||
         (strcmp(d_desc_gen_str(&fields,
                                0u),
                 "concept") != 0)  ||
         (d_internal_desc_gen_name_is(d_desc_gen_str(&fields,
                                                     1u)) == 0) )
    {
        return d_desc_gen_fail(_gen,
                               "%s:%lu: a line is concept NAME, a word or "
                               "up to six words quoted (DS136 B)",
                               d_desc_gen_rel(_gen,
                                              _path),
                               (unsigned long)_number);
    }

    name = d_internal_desc_gen_unquote(_gen,
                                       d_desc_gen_str(&fields,
                                                      1u));

    // a name named twice
    if ( (name != NULL) &&
         (d_internal_desc_gen_named_line(_names,
                                         name) != NULL) )
    {
        return d_desc_gen_fail(_gen,
                               "%s:%lu: concept %s is named twice (DS136 B)",
                               d_desc_gen_rel(_gen,
                                              _path),
                               (unsigned long)_number,
                               name);
    }

    named = (name != NULL)
                ? (struct dj_desc_gen_line*)d_desc_gen_push(_gen,
                                                            _names)
                : NULL;

    // no memory: said
    if (named == NULL)
    {
        return -1;
    }

    named->number = _number;
    named->text   = name;

    return 0;
}

/*
d_desc_gen_read_concepts
  Reads a concepts file (DS136 B): each line nothing, a comment, or concept
NAME, NAME a word or up to six words quoted as a lexicon's lemma is, and a
comment after it; a name once.
*/
int
d_desc_gen_read_concepts(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _names
)
{
    struct dj_desc_gen_array lines;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&lines,
                          sizeof(const char*));
    held = d_desc_gen_raw_lines(_gen,
                                _path,
                                &lines);

    // each line, numbered from 1
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        held = d_internal_desc_gen_concept_line(_gen,
                                                _path,
                                                i + 1u,
                                                d_desc_gen_str(&lines,
                                                               i),
                                                _names);
    }

    return held;
}


//==============================================================================
// 3.  THE CHECK
//==============================================================================

/**
 * @brief Whether a category is one a meaning takes a word's sense from.
 *
 * @param[in] _category  the category.
 * @return 1 where it is, else 0.
 */
static
int
d_internal_desc_gen_concept_kind(
    const char* _category
)
{
    size_t i = 0u;

    // each such category
    for (i = 0u; dj_internal_desc_gen_concept_kinds[i] != NULL; ++i)
    {
        // the category: one
        if (strcmp(dj_internal_desc_gen_concept_kinds[i],
                   _category) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief What one lexicon line names: its category, and its sense - its
 *        sense=, else its lemma; nothing for a blank line, a comment, a
 *        @domain line, or a line of one field.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _number  the line's number.
 * @param[in]     _line    the line.
 * @param[in,out] _senses  what the lines name (dj_internal_desc_gen_sense).
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_sense_line(
    struct dj_desc_gen*       _gen,
    size_t                    _number,
    const char*               _line,
    struct dj_desc_gen_array* _senses
)
{
    struct dj_desc_gen_array           fields;  // filled before it is read
    struct dj_internal_desc_gen_sense* sense = NULL;
    size_t                             k     = 0u;
    int                                open  = 0;

    d_desc_gen_array_init(&fields,
                          sizeof(const char*));

    // its fields, read
    if (d_internal_desc_gen_fields(_gen,
                                   _line,
                                   &fields,
                                   &open) != 0)
    {
        return -1;
    }

    // not an entry's, its category and lemma first: nothing
    if ( (fields.count < 2u) ||
         (d_desc_gen_str(&fields,
                         0u)[0] == '@') )
    {
        return 0;
    }

    sense = (struct dj_internal_desc_gen_sense*)d_desc_gen_push(_gen,
                                                                _senses);

    // no memory: said
    if (sense == NULL)
    {
        return -1;
    }

    sense->number   = _number;
    sense->text     = _line;
    sense->category = d_desc_gen_str(&fields,
                                     0u);
    sense->names    = d_internal_desc_gen_unquote(_gen,
                                                  d_desc_gen_str(&fields,
                                                                 1u));

    // its sense=, where it gives one: the last, as the reader keeps it
    for (k = 2u; k < fields.count; ++k)
    {
        const char* const field = d_desc_gen_str(&fields,
                                                 k);

        // sense=: its value, quoted or not
        if (strncmp(field,
                    "sense=",
                    6u) == 0)
        {
            sense->names = d_internal_desc_gen_unquote(_gen,
                                                       field + 6u);
            sense->given = 1;
        }
    }

    return (sense->names != NULL) ? 0 : -1;
}

/**
 * @brief What a lexicon's lines name, each line's (DS136 B).
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _path    the lexicon.
 * @param[out]    _senses  what they name (dj_internal_desc_gen_sense), put
 *                         at its end.
 * @return 0, or -1 for a file not read or no memory, said.
 */
static
int
d_internal_desc_gen_senses(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _senses
)
{
    struct dj_desc_gen_array lines;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&lines,
                          sizeof(const char*));
    held = d_desc_gen_raw_lines(_gen,
                                _path,
                                &lines);

    // each line, numbered from 1
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        held = d_internal_desc_gen_sense_line(_gen,
                                              i + 1u,
                                              d_desc_gen_str(&lines,
                                                             i),
                                              _senses);
    }

    return held;
}

/**
 * @brief The stem of a file's name with an ending, as a copy: "core" of
 *        "core.lex".
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in]     _name    the file's name.
 * @param[in]     _ending  the ending, ".lex" or ".concepts".
 * @return the stem, or NULL for a name of another ending or no memory.
 */
static
const char*
d_internal_desc_gen_stem(
    struct dj_desc_gen* _gen,
    const char*         _name,
    const char*         _ending
)
{
    const size_t size = strlen(_name);
    const size_t end  = strlen(_ending);

    return ( (size > end) &&
             (strcmp(_name + size - end,
                     _ending) == 0) ) ? d_desc_gen_copy(_gen,
                                                        _name,
                                                        size - end)
                                      : NULL;
}

/**
 * @brief Whether a run of concepts holds a name, as the core's or as a
 *        domain's.
 *
 * @param[in] _concepts  the concepts (dj_internal_desc_gen_concept).
 * @param[in] _domain    the domain asked of besides the core, or NULL.
 * @param[in] _name      the name.
 * @return 1 where it does, else 0.
 */
static
int
d_internal_desc_gen_concept_has(
    const struct dj_desc_gen_array* _concepts,
    const char*                     _domain,
    const char*                     _name
)
{
    size_t i = 0u;

    // each concept: the name, in the core or in the domain
    for (i = 0u; i < _concepts->count; ++i)
    {
        const struct dj_internal_desc_gen_concept* const c =
            (const struct dj_internal_desc_gen_concept*)d_desc_gen_at(
                _concepts,
                i);

        // the name, the core's or the domain's
        if ( (strcmp(c->name,
                     _name) == 0) &&
             ( (strcmp(c->domain,
                       "core") == 0) ||
               ( (_domain != NULL) &&
                 (strcmp(c->domain,
                         _domain) == 0) ) ) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief English's concepts: every sense each English lexicon's entry gives,
 *        its sense=, else its lemma, as its file's stem's; none where the
 *        tree has no English.
 *
 * @param[in,out] _gen       the run.
 * @param[in]     _res       the tree's folder.
 * @param[in]     _data      the tree's languages.
 * @param[out]    _concepts  the concepts (dj_internal_desc_gen_concept), put
 *                           at its end.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_english(
    struct dj_desc_gen*            _gen,
    const char*                    _res,
    const struct dj_desc_gen_data* _data,
    struct dj_desc_gen_array*      _concepts
)
{
    char                     folder[D_DESC_GEN_PATH] = { 0 };
    struct dj_desc_gen_array names;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = -1;

    d_desc_gen_array_init(&names,
                          sizeof(const char*));

    // the language tagged en
    for (i = 0u;
         ( (held != 0) &&
           (i < _data->langs.count) );
         ++i)
    {
        held = (strcmp(d_desc_gen_lang(_data,
                                       i)->tag,
                       "en") == 0) ? 0 : -1;
    }

    // no English: no concept of its words
    if (held != 0)
    {
        return 0;
    }

    held = (d_desc_gen_path(_gen,
                            folder,
                            _res,
                            "en") == 0) ? d_desc_gen_listdir(_gen,
                                                             folder,
                                                             &names)
                                        : -1;

    // each of its lexicons
    for (i = 0u;
         ( (held == 0) &&
           (i < names.count) );
         ++i)
    {
        const char* const        stem = d_internal_desc_gen_stem(
                                            _gen,
                                            d_desc_gen_str(&names,
                                                           i),
                                            ".lex");
        char                     path[D_DESC_GEN_PATH] = { 0 };
        struct dj_desc_gen_array senses;  // filled before it is read
        size_t                   k    = 0u;

        // a file of another kind
        if (stem == NULL)
        {
            continue;
        }

        d_desc_gen_array_init(&senses,
                              sizeof(struct dj_internal_desc_gen_sense));
        held = (d_desc_gen_path(_gen,
                                path,
                                folder,
                                d_desc_gen_str(&names,
                                               i)) == 0)
                   ? d_internal_desc_gen_senses(_gen,
                                                path,
                                                &senses)
                   : -1;

        // each entry's sense, a concept of its file's stem
        for (k = 0u;
             ( (held == 0) &&
               (k < senses.count) );
             ++k)
        {
            struct dj_internal_desc_gen_concept* const c =
                (struct dj_internal_desc_gen_concept*)d_desc_gen_push(
                    _gen,
                    _concepts);

            held = (c != NULL) ? 0 : -1;

            // room: the sense, as its stem's
            if (c != NULL)
            {
                c->name   = ((const struct dj_internal_desc_gen_sense*)
                                d_desc_gen_at(&senses,
                                              k))->names;
                c->domain = stem;
            }
        }
    }

    return held;
}

/**
 * @brief The concepts each concepts file lists, res/desc/core.concepts and a
 *        module's res/desc/<domain>.concepts, as its stem's; a module's
 *        concept that core.concepts lists too is refused.
 *
 * @param[in,out] _gen       the run.
 * @param[in]     _res       the tree's folder.
 * @param[out]    _concepts  the concepts (dj_internal_desc_gen_concept), put
 *                           at its end.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_listed(
    struct dj_desc_gen*       _gen,
    const char*               _res,
    struct dj_desc_gen_array* _concepts
)
{
    struct dj_desc_gen_array names;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&names,
                          sizeof(const char*));
    held = d_desc_gen_listdir(_gen,
                              _res,
                              &names);

    // each concepts file
    for (i = 0u;
         ( (held == 0) &&
           (i < names.count) );
         ++i)
    {
        const char* const        stem = d_internal_desc_gen_stem(
                                            _gen,
                                            d_desc_gen_str(&names,
                                                           i),
                                            ".concepts");
        char                     path[D_DESC_GEN_PATH] = { 0 };
        struct dj_desc_gen_array lines;  // filled before it is read
        size_t                   k    = 0u;

        // a file of another kind
        if (stem == NULL)
        {
            continue;
        }

        d_desc_gen_array_init(&lines,
                              sizeof(struct dj_desc_gen_line));
        held = (d_desc_gen_path(_gen,
                                path,
                                _res,
                                d_desc_gen_str(&names,
                                               i)) == 0)
                   ? d_desc_gen_read_concepts(_gen,
                                              path,
                                              &lines)
                   : -1;

        // each concept it lists, as its stem's
        for (k = 0u;
             ( (held == 0) &&
               (k < lines.count) );
             ++k)
        {
            struct dj_internal_desc_gen_concept* const c =
                (struct dj_internal_desc_gen_concept*)d_desc_gen_push(
                    _gen,
                    _concepts);

            held = (c != NULL) ? 0 : -1;

            // room: the name, as its stem's
            if (c != NULL)
            {
                c->name   = ((const struct dj_desc_gen_line*)
                                d_desc_gen_at(&lines,
                                              k))->text;
                c->domain = stem;
            }
        }
    }

    return held;
}

/**
 * @brief Whether a module's concepts file lists a concept core.concepts
 *        lists too, which it may not (DS136 B).
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _listed  the files' concepts (dj_internal_desc_gen_concept).
 * @return 0, or -1 for one listed twice, said.
 */
static
int
d_internal_desc_gen_listed_once(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _listed
)
{
    size_t i = 0u;

    // each module's concept: not the core's too
    for (i = 0u; i < _listed->count; ++i)
    {
        const struct dj_internal_desc_gen_concept* const c =
            (const struct dj_internal_desc_gen_concept*)d_desc_gen_at(_listed,
                                                                      i);

        // a module's that core.concepts lists: refused, said
        if ( (strcmp(c->domain,
                     "core") != 0) &&
             (d_internal_desc_gen_concept_has(_listed,
                                              NULL,
                                              c->name) != 0) )
        {
            return d_desc_gen_fail(_gen,
                                   D_DESC_GEN_RES "/%s.concepts: concept %s "
                                   "is " D_DESC_GEN_RES "/core.concepts' "
                                   "already (DS136 B)",
                                   c->domain,
                                   c->name);
        }
    }

    return 0;
}

/**
 * @brief Whether each line of one lexicon of a language other than English
 *        names a concept by its sense, where it must (DS136 B).
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _tag      the language's tag.
 * @param[in]     _name     the lexicon's file's name.
 * @param[in]     _stem     its stem.
 * @param[in]     _senses   what its lines name (dj_internal_desc_gen_sense).
 * @param[in]     _english  English's concepts.
 * @param[in]     _listed   the concepts files' concepts.
 * @return 0, or -1 for a line that names none, said.
 */
static
int
d_internal_desc_gen_names_concepts(
    struct dj_desc_gen*             _gen,
    const char*                     _tag,
    const char*                     _name,
    const char*                     _stem,
    const struct dj_desc_gen_array* _senses,
    const struct dj_desc_gen_array* _english,
    const struct dj_desc_gen_array* _listed
)
{
    const int core = (strcmp(_stem,
                             "core") == 0) ? 1 : 0;
    size_t    k    = 0u;

    // each line that must name one: named by English or a concepts file
    for (k = 0u; k < _senses->count; ++k)
    {
        const struct dj_internal_desc_gen_sense* const s =
            (const struct dj_internal_desc_gen_sense*)d_desc_gen_at(_senses,
                                                                    k);

        // one that names none: refused, said
        if ( ( (s->given != 0) ||
               (d_internal_desc_gen_concept_kind(s->category) != 0) )  &&
             (d_internal_desc_gen_concept_has(_english,
                                              _stem,
                                              s->names) == 0)          &&
             (d_internal_desc_gen_concept_has(_listed,
                                              _stem,
                                              s->names) == 0) )
        {
            return (core != 0)
                       ? d_desc_gen_fail(_gen,
                                         D_DESC_GEN_RES "/%s/%s:%lu: '%.48s' "
                                         "names no concept (DS136 B): %s is "
                                         "no English entry's sense in "
                                         D_DESC_GEN_RES "/en/core.lex, nor "
                                         "a line of " D_DESC_GEN_RES
                                         "/core.concepts",
                                         _tag,
                                         _name,
                                         (unsigned long)s->number,
                                         s->text,
                                         s->names)
                       : d_desc_gen_fail(_gen,
                                         D_DESC_GEN_RES "/%s/%s:%lu: '%.48s' "
                                         "names no concept (DS136 B): %s is "
                                         "no English entry's sense in "
                                         D_DESC_GEN_RES "/en/core.lex or "
                                         D_DESC_GEN_RES "/en/%s, nor a line "
                                         "of " D_DESC_GEN_RES "/core.concepts "
                                         "or " D_DESC_GEN_RES "/%s.concepts",
                                         _tag,
                                         _name,
                                         (unsigned long)s->number,
                                         s->text,
                                         s->names,
                                         _name,
                                         _stem);
        }
    }

    return 0;
}

/**
 * @brief Whether each lexicon of one language other than English names its
 *        concepts (DS136 B).
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _res      the tree's folder.
 * @param[in]     _tag      the language's tag.
 * @param[in]     _english  English's concepts.
 * @param[in]     _listed   the concepts files' concepts.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_language_concepts(
    struct dj_desc_gen*             _gen,
    const char*                     _res,
    const char*                     _tag,
    const struct dj_desc_gen_array* _english,
    const struct dj_desc_gen_array* _listed
)
{
    char                     folder[D_DESC_GEN_PATH] = { 0 };
    struct dj_desc_gen_array names;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = d_desc_gen_path(_gen,
                                                    folder,
                                                    _res,
                                                    _tag);

    d_desc_gen_array_init(&names,
                          sizeof(const char*));
    held = (held == 0) ? d_desc_gen_listdir(_gen,
                                            folder,
                                            &names)
                       : -1;

    // each of its lexicons
    for (i = 0u;
         ( (held == 0) &&
           (i < names.count) );
         ++i)
    {
        const char* const        name = d_desc_gen_str(&names,
                                                       i);
        const char* const        stem = d_internal_desc_gen_stem(_gen,
                                                                 name,
                                                                 ".lex");
        char                     path[D_DESC_GEN_PATH] = { 0 };
        struct dj_desc_gen_array senses;  // filled before it is read

        // a file of another kind
        if (stem == NULL)
        {
            continue;
        }

        d_desc_gen_array_init(&senses,
                              sizeof(struct dj_internal_desc_gen_sense));
        held = (d_desc_gen_path(_gen,
                                path,
                                folder,
                                name) == 0)
                   ? d_internal_desc_gen_senses(_gen,
                                                path,
                                                &senses)
                   : -1;
        held = (held == 0) ? d_internal_desc_gen_names_concepts(_gen,
                                                                _tag,
                                                                name,
                                                                stem,
                                                                &senses,
                                                                _english,
                                                                _listed)
                           : -1;
    }

    return held;
}

/*
d_desc_gen_check_concepts
  Whether each word of each language other than English names a concept by its
sense (DS136 B): English's entries' senses, and the concepts files' lines, read
first.
*/
int
d_desc_gen_check_concepts(
    struct dj_desc_gen*            _gen,
    const char*                    _res,
    const struct dj_desc_gen_data* _data
)
{
    struct dj_desc_gen_array english;  // filled before it is read
    struct dj_desc_gen_array listed;  // filled before it is read
    size_t                   t    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&english,
                          sizeof(struct dj_internal_desc_gen_concept));
    d_desc_gen_array_init(&listed,
                          sizeof(struct dj_internal_desc_gen_concept));
    held = d_internal_desc_gen_english(_gen,
                                       _res,
                                       _data,
                                       &english);
    held = (held == 0) ? d_internal_desc_gen_listed(_gen,
                                                    _res,
                                                    &listed)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_listed_once(_gen,
                                                         &listed)
                       : -1;

    // each language but English and its variants, in tag order
    for (t = 0u;
         ( (held == 0) &&
           (t < _data->langs.count) );
         ++t)
    {
        const char* const tag = d_desc_gen_lang(_data,
                                                t)->tag;

        // English, or a variant of it: its words name its concepts
        if ( (strncmp(tag,
                      "en",
                      2u) == 0) &&
             ( (tag[2] == '\0') ||
               (tag[2] == '-') ) )
        {
            continue;
        }

        held = d_internal_desc_gen_language_concepts(_gen,
                                                     _res,
                                                     tag,
                                                     &english,
                                                     &listed);
    }

    return held;
}
