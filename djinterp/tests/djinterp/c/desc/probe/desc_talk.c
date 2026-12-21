/*******************************************************************************
* djinterp [desc]                                                    desc_talk.c
*
*   A min_stack you talk to, a line at a time, in English: each line is read as
* one or more sentences, offered to the stack, and the stack's replies are
* written back, indented, in the session's language. With --echo the replies
* follow how the conversation has been written (number forms, the serial comma,
* digit grouping). english.txt, beside it, gives english.expected.
*   usage:   desc_talk [--echo] [--lang TAG] < SENTENCES
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/probe/desc_talk.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // fprintf, fgets, stderr, stdin
#include <string.h>  // strlen, strcmp
// djinterp
#include "djinterp/c/desc/desc_en.h"                    // English
#include "djinterp/c/desc/desc_fr.h"                    // French
#include "djinterp/c/container/stack/min_stack_desc.h"  // the stack
// re_std
#include "re_std/c/cstdint/dstdint.h"  // uint8_t


/**
 * @brief A put that writes each line to standard output, indented.
 *
 * @param[in] _context  unread.
 * @param[in] _text     the line.
 * @param[in] _size     its size, in bytes.
 * @return 0: go on.
 */
static int
d_internal_put(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    (void)_context;
    printf("   %.*s\n",
           (int)_size,
           _text);

    return 0;
}

/*
main
  The options are read, then each line of standard input is run as
sentences to the stack, its replies written back indented.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const struct dj_desc_language*   language = &dj_desc_en;
    struct dj_desc_style             style = { 0 };
    char                             line[512] = { 0 };
    int                              echo = 0;

    // each argument
    for (int i = 1; i < _argc; ++i)
    {
        // --echo
        if (strcmp(_argv[i],
                   "--echo") == 0)
        {
            echo = 1;
        }
        // --lang fr, en-GB, en (DS120)
        else if ( (strcmp(_argv[i],
                          "--lang") == 0) &&
                  (i + 1 < _argc) )
        {
            ++i;
            language = (strcmp(_argv[i],
                               "fr") == 0)    ? &dj_desc_fr
                     : (strcmp(_argv[i],
                               "en-GB") == 0) ? &dj_desc_en_gb
                                              : &dj_desc_en;
        }
        else
        {
            fprintf(stderr,
                    "usage: desc_talk [--echo] [--lang TAG]\n");

            return 2;
        }
    }

    struct dj_desc* session = d_desc_new(language);
    struct dj_min_stack_desc* stack = (session != NULL) ? d_min_stack_desc_new(
                                                              session) : NULL;

    // no stack
    if (stack == NULL)
    {
        fprintf(stderr,
                "desc_talk: no session or no stack\n");
        d_desc_free(session);

        return 1;
    }

    d_desc_style_init(&style);
    style.echo = (uint8_t)echo;

    // each line on stdin
    while (fgets(line,
                 sizeof(line),
                 stdin) != NULL)
    {
        size_t n = strlen(line);

        // its line break
        while ( (n != 0u) &&
                ((line[n - 1u] == '\n') ||
                 (line[n - 1u] == '\r')) )
        {
            line[--n] = '\0';
        }

        // an empty line
        if (n == 0u)
        {
            continue;
        }

        printf("> %s\n",
               line);
        (void)d_desc_converse(session,
                              line,
                              n,
                              d_min_stack_desc_receiver(stack),
                              &style,
                              d_internal_put,
                              NULL);
    }

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return 0;
}
