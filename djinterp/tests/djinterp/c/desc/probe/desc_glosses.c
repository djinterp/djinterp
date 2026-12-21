/*******************************************************************************
* djinterp [desc]                                                 desc_glosses.c
*
*   L23 A's gate: every gloss of every lexicon named, read into one English
* session with its core (or a French one, with --lang fr: DS120), held to the
* rule the word form holds a gloss typed to (d_desc_elicit_gloss): each word
* one a lexicon has, or a number word. Prints each gloss that is not, with its
* first word no lexicon has, then a count; exits 1 when any is not.
*   usage:   desc_glosses [--lang fr] LEX...
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/probe/desc_glosses.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // FILE, fread, printf
#include <stdlib.h>  // free, malloc
#include <string.h>  // strcmp
// djinterp
#include "djinterp/c/filesys/file_open.h"  // d_file_open_stream (DS81 A)
#include "djinterp/c/desc/desc_elicit.h"   // d_desc_elicit_gloss
#include "djinterp/c/desc/desc_en.h"       // English
#include "djinterp/c/desc/desc_fr.h"       // French
#include "djinterp/c/desc/desc_lexicon.h"  // lexicons
#include "djinterp/c/desc/desc_session.h"  // sessions


// D_INTERNAL_PROBE_LEXICONS
//   constant: the most lexicons the gate reads.
#define D_INTERNAL_PROBE_LEXICONS 16

/**
 * @brief A file's text, read whole.
 *
 * @param[in]  _path  the file.
 * @param[out] _size  its size in bytes.
 * @return the text, ended, the caller's to free; NULL where it does not read.
 */
static char*
d_internal_probe_file(
    const char* _path,
    size_t*     _size
)
{
    FILE* f    = d_file_open_stream(_path,
                                    "rb");
    char* text = NULL;
    long  n    = 0;

    // a file that does not open
    if (f == NULL)
    {
        return NULL;
    }

    // the whole file, read
    if ( (fseek(f,
                0,
                SEEK_END) == 0)  &&
         ((n = ftell(f)) >= 0)   &&
         (fseek(f,
                0,
                SEEK_SET) == 0)  &&
         ((text = (char*)malloc((size_t)n + 1u)) != NULL) )
    {
        *_size       = fread(text,
                             1u,
                             (size_t)n,
                             f);
        text[*_size] = '\0';
    }

    fclose(f);

    return text;
}

/*
main
  Each lexicon named, loaded and used by one English session; then each
entry's gloss of each, held to the rule.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const int                      french = ( (_argc > 2)              &&
                                              (strcmp(_argv[1],
                                                      "--lang") == 0)  &&
                                              (strcmp(_argv[2],
                                                      "fr") == 0) );
    const struct dj_desc_language* language = french ? &dj_desc_fr
                                                     : &dj_desc_en;
    const int                      first = french ? 3 : 1;
    struct dj_desc*         session = d_desc_new(language);
    struct dj_desc_lexicon* words[D_INTERNAL_PROBE_LEXICONS] = { NULL };
    char*                   texts[D_INTERNAL_PROBE_LEXICONS] = { NULL };
    int                     n       = 0;
    unsigned long           glosses = 0u;
    unsigned long           bad     = 0u;

    // no session, no lexicon named, or too many
    if ( (session == NULL)    ||
         (_argc < first + 1)  ||
         (_argc - first > D_INTERNAL_PROBE_LEXICONS) )
    {
        fprintf(stderr,
                "usage: desc_glosses [--lang fr] LEX...\n");

        return 2;
    }

    // each lexicon named
    for (int i = first; i < _argc; ++i)
    {
        size_t size     = 0u;
        char   why[256] = { 0 };

        texts[n] = d_internal_probe_file(_argv[i],
                                         &size);
        words[n] = d_desc_lexicon_new(language,
                                      _argv[i]);

        // one that cannot be read or does not load
        if ( (texts[n] == NULL)                       ||
             (words[n] == NULL)                       ||
             (d_desc_lexicon_load(words[n],
                                  texts[n],
                                  size,
                                  why,
                                  sizeof(why)) != 0)  ||
             (d_desc_use(session,
                         words[n]) != D_DESC_OK) )
        {
            printf("%s: does not load: %s\n",
                   _argv[i],
                   why);

            return 2;
        }

        ++n;
    }

    // each lexicon
    for (int k = 0; k < n; ++k)
    {
        // each entry
        for (size_t i = 0; i < d_desc_lexicon_count(words[k]); ++i)
        {
            const struct dj_desc_entry* e = d_desc_lexicon_entry(words[k],
                                                                 i);
            char word[64] = { 0 };

            // none, or one with no gloss
            if ( (e == NULL) ||
                 (e->gloss == NULL) )
            {
                continue;
            }

            ++glosses;

            // a gloss with a word no lexicon has
            if (!d_desc_elicit_gloss(session,
                                     e->gloss,
                                     word,
                                     sizeof(word)))
            {
                printf("%s %s: \"%s\" lacks '%s'\n",
                       _argv[k + first],
                       e->lemma,
                       e->gloss,
                       word);
                ++bad;
            }
        }
    }

    printf("glosses: %lu of %lu in words a lexicon has\n",
           glosses - bad,
           glosses);
    d_desc_free(session);

    // each lexicon, freed
    for (int k = 0; k < n; ++k)
    {
        d_desc_lexicon_free(words[k]);
        free(texts[k]);
    }

    return (bad == 0u) ? 0 : 1;
}
