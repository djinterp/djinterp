/*******************************************************************************
* djinterp [c][desc]                                              abnf_readers.c
*
*   Hands a text to the engine's own reader for its kind, to see whether the
* reader takes it. term: d_desc_term_read, with an English session; gram:
* d_desc_grammar, into an English session beside the core grammar; lex:
* d_desc_lexicon_load, into a new English lexicon. Prints "taken" and exits
* 0, or "refused: why" and exits 1. abnf_differential.py, beside it, runs it
* over the ABNF self-test's cases.
*   usage:   abnf_readers term|gram|lex < TEXT
*
*
* path:      /tests/djinterp/c/desc/probe/abnf_readers.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
*                                                            revised: 2026.11.30
*******************************************************************************/
// std
#include <stdio.h>  // fprintf, stderr, stdin
#include <string.h>  // strcmp, strcpy
// djinterp
#include "djinterp/c/desc/desc_session.h"  // sessions, receivers
#include "djinterp/c/desc/desc_en.h"  // English
#include "djinterp/c/desc/desc_lexicon.h"  // lexicons
#include "djinterp/c/desc/desc_term.h"  // terms

static char text[1 << 16];

int
main(int argc, char** argv)
{
    struct dj_desc*           session;
    struct dj_desc_lexicon*   words;
    char                      why[512];
    size_t                    size;
    int                       line = 0;

    if (argc != 2)
    {
        fprintf(stderr, "usage: abnf_readers term|gram|lex < TEXT\n");

        return 2;
    }

    size = fread(text, 1, sizeof(text) - 1u, stdin);
    text[size] = '\0';
    why[0] = '\0';
    session = d_desc_new(&d_desc_en);

    if (session == NULL)
    {
        printf("refused: no session\n");

        return 2;
    }

    if (strcmp(argv[1], "term") == 0)
    {
        line = (d_desc_term_read(session, text, size) == NULL) ? 1 : 0;
        strcpy(why, "not a term");
    }
    else if (strcmp(argv[1], "gram") == 0)
    {
        line = d_desc_grammar(session, text, size, why, sizeof(why));
    }
    else if (strcmp(argv[1], "lex") == 0)
    {
        words = d_desc_lexicon_new(&d_desc_en, "probe");
        line  = (words == NULL) ? -1 : d_desc_lexicon_load(words, text, size,
                                                           why, sizeof(why));
        d_desc_lexicon_free(words);
    }
    else
    {
        fprintf(stderr, "abnf_readers: no kind %s\n", argv[1]);
        d_desc_free(session);

        return 2;
    }

    d_desc_free(session);

    if (line != 0)
    {
        printf("refused: line %d: %s\n", line, why);

        return 1;
    }

    printf("taken\n");

    return 0;
}
