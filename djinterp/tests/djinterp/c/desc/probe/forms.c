/*******************************************************************************
* djinterp [c][desc]                                                     forms.c
*
*   Every entry of English's core lexicon, and the stack's, with every form its
* category has, as the rules and the entry make them: a line a word, its fields
* separated by tabs - domain, category, lemma, flags, features, forms, gloss -
* where forms is name=form for each form but the lemma's. A binding checks its
* new words' forms with it (the bindings guide, T5).
*   Built against a djinterp tree with desc in it (ROOT), as corpus.sh builds
* corpus.c, with -I ROOT/src/djinterp/c/container/stack beside -I ROOT/inc.
*
*
* path:      /tests/djinterp/c/desc/probe/forms.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.26
*                                                            revised: 2026.11.30
*******************************************************************************/
// std
#include <stdio.h>  // fprintf, snprintf, stderr
#include <string.h>  // string.h
// djinterp
#include "djinterp/c/desc/desc_session.h"  // sessions, receivers
#include "djinterp/c/desc/desc_en.h"  // English
#include "djinterp/c/desc/desc_lexicon.h"  // lexicons
#include "min_stack_desc_data.h"  // the stack's words

static const char* const CATEGORY[] = { "?", "noun", "name", "pronoun",
    "verb", "aux", "adj", "adv", "det", "prep", "conj", "wh", "filler",
    "unit", "particle", "modal" };
static const char* const FLAG[] = { "an", "a", "invariant", "plural-only",
    "mass", "the", "double", "function", "spelled", "aspirate" };

static void dump(struct dj_desc_lexicon* _l)
{
    const struct dj_desc_entry*       e;
    const struct dj_desc_form_spec*   spec;
    char   text[256], flags[128], features[64];
    size_t i, k;

    for (i = 0; (e = d_desc_lexicon_entry(_l, i)) != NULL; ++i)
    {
        flags[0] = '\0';
        for (k = 0; k < 10u; ++k)
            if (e->flags & (1u << k))
            {
                if (flags[0]) strcat(flags, " ");
                strcat(flags, FLAG[k]);
            }
        features[0] = '\0';
        if (e->features)
            (void)d_desc_features_write(&d_desc_en, e->features, features,
                                        sizeof features);
        printf("%s\t%s\t%s\t%s\t%s\t", e->domain ? e->domain : "core",
               CATEGORY[e->category < 16u ? e->category : 0], e->lemma, flags,
               features);
        k = 0;
        for (spec = d_desc_en.forms; spec->category != 0u; ++spec)
        {
            if ((spec->category != e->category) || (spec->form == 0u)) continue;
            text[0] = '\0';
            if (d_desc_lexicon_form(_l, e, spec->form, text,
                                    sizeof text) == 0u)
                snprintf(text, sizeof text, "-");
            printf("%s%s=%s", k++ ? " " : "", spec->name, text);
        }
        printf("\t%s\n", e->gloss ? e->gloss : "");
    }
}

int main(void)
{
    char                      why[256];
    struct dj_desc_lexicon*   core;
    struct dj_desc_lexicon*   stack;
    int                       r;

    core  = d_desc_lexicon_new(&d_desc_en, "core");
    stack = d_desc_lexicon_new(&d_desc_en, "stack");

    r = d_desc_lexicon_load_lines(core, d_desc_en.lexicon, why, sizeof why);
    if (r != 0) { fprintf(stderr, "core: line %d: %s\n", r, why); return 1; }
    r = d_desc_lexicon_load_lines(stack,
                                  d_internal_min_stack_tongues[0].lexicon,
                                  why, sizeof why);
    if (r != 0) { fprintf(stderr, "stack: line %d: %s\n", r, why); return 1; }
    dump(core);
    dump(stack);
    d_desc_lexicon_free(core);
    d_desc_lexicon_free(stack);
    return 0;
}
