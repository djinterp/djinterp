/*******************************************************************************
* djinterp [desc]                                                        forms.c
*
*   Every entry of English's core lexicon, and the stack's, with every form its
* category has, as the rules and the entry make them: a line a word, its fields
* separated by tabs - domain, category, lemma, flags, features, forms, gloss -
* where forms is name=form for each form but the lemma's. A binding checks its
* new words' forms with it (the bindings guide, T5). The stack's words are its
* pack's (min_stack_desc_data.h), loaded into a session of English.
*   Built against a djinterp tree with desc in it (ROOT), as corpus.sh builds
* corpus.c, with -I ROOT/src/djinterp/c/container/stack beside -I ROOT/inc.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/probe/forms.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.26
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // printf, fprintf, snprintf, stderr
#include <stdlib.h>  // malloc, free
#include <string.h>  // strcat, strlen, memcpy
// djinterp
#include "djinterp/c/desc/desc_session.h"  // sessions
#include "djinterp/c/desc/desc_en.h"       // English
#include "djinterp/c/desc/desc_lexicon.h"  // lexicons
#include "djinterp/c/desc/desc_pack.h"     // packs
#include "min_stack_desc_data.h"           // the stack's pack


//==============================================================================
// 1.  NAMES
//==============================================================================

// D_PROBE_CATEGORIES
//   constant: how many categories dj_internal_category names, 0 (none) among
// them.
#define D_PROBE_CATEGORIES 16u

// D_PROBE_FLAGS
//   constant: how many entry flags dj_internal_flag names, from bit 0.
#define D_PROBE_FLAGS      16u

// dj_internal_category
//   constant: each category's name, by its D_DESC_CATEGORY_* number.
static const char* const dj_internal_category[D_PROBE_CATEGORIES] =
{
    "?",    "noun", "name", "pronoun", "verb",   "aux",      "adj",  "adv",
    "det",  "prep", "conj", "wh",      "filler", "unit",    "particle",
    "modal"
};

// dj_internal_flag
//   constant: each entry flag's name, by its bit.
static const char* const dj_internal_flag[D_PROBE_FLAGS] =
{
    "an",   "a",    "invariant", "plural-only", "mass", "the", "double",
    "function", "spelled", "aspirate", "ungraded", "more", "state",
    "familiar", "unaccusative", "read"
};


//==============================================================================
// 2.  THE DUMP
//==============================================================================

/**
 * @brief Writes an entry's flags' names, a space between each two.
 *
 * @param[in]  _flags     the entry's flags.
 * @param[out] _out       the buffer: "" for none.
 * @param[in]  _capacity  its size in bytes, room for every name.
 */
static void
d_internal_flags(
    unsigned _flags,
    char*    _out,
    size_t   _capacity
)
{
    size_t at = 0u;

    _out[0] = '\0';

    // each flag the entry has
    for (unsigned k = 0u; k < D_PROBE_FLAGS; ++k)
    {
        // each flag the entry has, after a space when not the first
        if ( (_flags & (1u << k)) &&
             (at + strlen(dj_internal_flag[k]) + 2u < _capacity) )
        {
            // a space between flags
            if (at != 0u)
            {
                _out[at++] = ' ';
            }

            memcpy(_out + at,
                   dj_internal_flag[k],
                   strlen(dj_internal_flag[k]) + 1u);
            at += strlen(dj_internal_flag[k]);
        }
    }

    return;
}

/**
 * @brief Prints an entry's forms, each name=form but the lemma's, a space
 *        between each two; "-" for a form the entry does not make.
 *
 * @param[in] _lexicon  the lexicon the entry is in.
 * @param[in] _entry    the entry.
 */
static void
d_internal_forms(
    struct dj_desc_lexicon*     _lexicon,
    const struct dj_desc_entry* _entry
)
{
    size_t k = 0u;

    // each form of the entry's category
    for (const struct dj_desc_form_spec* spec = dj_desc_en.forms;
         spec->category != 0u;
         ++spec)
    {
        // the entry's category's forms, the lemma's left out
        if ( (spec->category != _entry->category) ||
             (spec->form == 0u) )
        {
            continue;
        }

        char text[256] = { 0 };

        // no form: a dash
        if (d_desc_lexicon_form(_lexicon,
                                _entry,
                                spec->form,
                                text,
                                sizeof(text)) == 0u)
        {
            (void)snprintf(text,
                           sizeof(text),
                           "-");
        }

        printf("%s%s=%s",
               (k++ != 0u) ? " " : "",
               spec->name,
               text);
    }

    return;
}

/**
 * @brief Prints every entry of a lexicon, a line each: domain, category,
 *        lemma, flags, features, forms and gloss, tab-separated.
 *
 * @param[in] _lexicon  the lexicon.
 */
static void
d_internal_dump(
    struct dj_desc_lexicon* _lexicon
)
{
    const struct dj_desc_entry* e = NULL;

    // each entry
    for (size_t i = 0u;
         (e = d_desc_lexicon_entry(_lexicon,
                                   i)) != NULL;
         ++i)
    {
        char flags[128]   = { 0 };
        char features[64] = { 0 };

        d_internal_flags(e->flags,
                         flags,
                         sizeof(flags));

        // its features, when it has any, in English's names
        if (e->features != 0u)
        {
            (void)d_desc_features_write(&dj_desc_en,
                                        e->features,
                                        features,
                                        sizeof(features));
        }

        printf("%s\t%s\t%s\t%s\t%s\t",
               (e->domain != NULL) ? e->domain : "core",
               dj_internal_category[(e->category < D_PROBE_CATEGORIES)
                                        ? e->category
                                        : 0u],
               e->lemma,
               flags,
               features);
        d_internal_forms(_lexicon,
                         e);
        printf("\t%s\n",
               (e->gloss != NULL) ? e->gloss : "");
    }

    return;
}


//==============================================================================
// 3.  THE PROGRAM
//==============================================================================

/**
 * @brief The stack's English pack, its lines joined, each ended by a newline.
 *
 * @param[out] _size  the text's size in bytes.
 * @return the text, in malloc's memory, or `NULL` with no memory.
 */
static char*
d_internal_stack_pack(
    size_t* _size
)
{
    const char* const* lines = dj_internal_min_stack_tongues[0].pack;
    size_t             size  = 0u;

    // the pack's length
    for (size_t i = 0u; lines[i] != NULL; ++i)
    {
        size += strlen(lines[i]) + 1u;
    }

    char* text = (char*)malloc(size + 1u);

    // the pack, joined
    if (text != NULL)
    {
        size_t at = 0u;

        // each line, and its newline
        for (size_t i = 0u; lines[i] != NULL; ++i)
        {
            memcpy(text + at,
                   lines[i],
                   strlen(lines[i]));
            at         += strlen(lines[i]);
            text[at++]  = '\n';
        }

        text[at] = '\0';
    }

    *_size = size;

    return text;
}

/*
main
  English's core lexicon is loaded from its lines, the stack's words from its
pack in a session of English; each is dumped, the core's first. 0, or 1 with
why on standard error when either does not load.
*/
int
main(void)
{
    char                    why[256] = { 0 };
    size_t                  size     = 0u;
    struct dj_desc_lexicon* core     = d_desc_lexicon_new(&dj_desc_en,
                                                          "core");
    struct dj_desc*         session  = d_desc_new(&dj_desc_en);
    struct dj_desc_pack*    pack     = NULL;
    char*                   text     = d_internal_stack_pack(&size);

    // the core's words, from English's own lines
    int status = d_desc_lexicon_load_lines(core,
                                           dj_desc_en.lexicon,
                                           why,
                                           sizeof(why));

    // a lexicon that does not load
    if (status != 0)
    {
        fprintf(stderr,
                "core: line %d: %s\n",
                status,
                why);
    }

    // the stack's words, from its pack
    if ( (status == 0) &&
         ( (text == NULL)     ||
           (session == NULL)  ||
           (d_desc_pack_load(session,
                             text,
                             size,
                             D_DESC_PACK_TRUSTED,
                             NULL,
                             &pack,
                             why,
                             sizeof(why)) != D_DESC_OK) ) )
    {
        fprintf(stderr,
                "stack: %s\n",
                (why[0] != '\0') ? why : "no memory");
        status = 1;
    }

    // loaded: each entry written
    if (status == 0)
    {
        d_internal_dump(core);
        d_internal_dump(d_desc_pack_words(pack));
    }

    free(text);
    d_desc_free(session);
    d_desc_lexicon_free(core);

    return (status == 0) ? 0 : 1;
}
