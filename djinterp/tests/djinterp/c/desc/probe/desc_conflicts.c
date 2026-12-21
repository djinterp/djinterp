/*******************************************************************************
* djinterp [desc]                                               desc_conflicts.c
*
*   Step 4's gate (desc's parser plan): English's grammars as parsegen's, and
* their LR tables (desc_lr.h) - the core grammar alone, then with the stack's
* - and what each build found. It fails on a conflict no expect line
* declares, an expect line's word with no conflict left on it, a name or a
* word a line gives that is nothing, and a construction no reading can use.
*   usage:   desc_conflicts [--lalr] [--declared] [--bnf FOLDER]
*     --lalr      LALR(1) tables, not IELR(1)'s
*     --declared  write the declared conflicts too, each with its sentence
*     --bnf       write core.bnf and stack.bnf, the lowered grammars, there
*   exit:    0 when nothing fails; 1 when something does; 2 when it cannot run.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/probe/desc_conflicts.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // printf, fprintf, fclose
#include <stdlib.h>  // malloc, free
#include <string.h>  // strcmp
#include <time.h>    // clock
// djinterp
#include "djinterp/c/filesys/file_open.h"  // d_file_open_stream (DS81 A)
#include "djinterp/c/desc/desc_en.h"                    // English
#include "djinterp/c/desc/desc_fr.h"                    // French
#include "djinterp/c/desc/desc_lr.h"                    // the tables
#include "djinterp/c/container/stack/min_stack_desc.h"  // the stack


// the texts a session is given, in turn: the core grammar, then the stack's
static const char* const dj_internal_texts[] =
{
    "res/desc/en/core.gram", "res/desc/en/container.stack.gram"
};

// dj_internal_texts_fr
//   constant: French's grammars' files, for the report's places (DS120).
static const char* const dj_internal_texts_fr[] =
{
    "res/desc/fr/core.gram", "res/desc/fr/container.stack.gram"
};

/**
 * @brief Writes a build's lowered grammar to FOLDER/NAME.bnf.
 *
 * @param[in] _lr      the build.
 * @param[in] _folder  the folder.
 * @param[in] _name    the file's name, without .bnf.
 */
static void
d_internal_write_bnf(
    const struct dj_desc_lr* _lr,
    const char*              _folder,
    const char*              _name
)
{
    char     path[1024] = { 0 };
    size_t   need = d_desc_lr_bnf(_lr,
                                  NULL,
                                  0u);

    snprintf(path,
             sizeof(path),
             "%s/%s.bnf",
             _folder,
             _name);
    char* text = (char*)malloc(need + 1u);
    FILE* f = d_file_open_stream(path,
                                 "w");

    // the BNF, where there is memory and a file
    if ( (text != NULL) &&
         (f != NULL) )
    {
        d_desc_lr_bnf(_lr,
                      text,
                      need + 1u);
        fputs(text,
              f);
    }
    else
    {
        fprintf(stderr,
                "desc_conflicts: cannot write %s\n",
                path);
    }

    // the file, closed where it was opened
    if (f != NULL)
    {
        fclose(f);
    }

    free(text);

    return;
}

/**
 * @brief One build, its counts and its findings, on standard output.
 *
 * @param[in] _name      the build's name, as printed.
 * @param[in] _language  the language.
 * @param[in] _stack     nonzero for the stack's grammar, else the core's.
 * @param[in] _kind      the tables' kind: IELR(1) or LALR(1).
 * @param[in] _declared  nonzero to report the declared conflicts too, each with
 *                       a sentence.
 * @param[in] _bnf       a folder to write the lowered grammar to, or `NULL`.
 * @return how many findings fail, or -1 when the build fails.
 */
static long
d_internal_check(
    const char*                    _name,
    const struct dj_desc_language* _language,
    int                            _stack,
    unsigned                       _kind,
    int                            _declared,
    const char*                    _bnf
)
{
    struct dj_desc*             session = d_desc_new(_language);
    struct dj_min_stack_desc*   stack   = NULL;
    struct dj_desc_lr*          lr      = NULL;
    struct dj_desc_lr_counts    counts = { 0 };

    // the stack's words, where asked
    if ( (_stack) &&
         (session != NULL) )
    {
        stack = d_min_stack_desc_new(session);
    }

    // no session, or no stack where asked
    if ( (session == NULL) ||
         ((_stack) &&
          (stack == NULL)) )
    {
        fprintf(stderr,
                "desc_conflicts: no session for %s\n",
                _name);
        d_min_stack_desc_free(stack);
        d_desc_free(session);

        return -1;
    }

    clock_t start = clock();
    int status = d_desc_lr_build(session,
                                 _kind | (_declared ? D_DESC_LR_EXAMPLES : 0u),
                                 &lr);
    d_desc_lr_counts(lr,
                     &counts);
    printf("%s: %s, %.0f ms: %lu constructions and %lu pieces, %lu rules, "
           "%lu productions, %lu terminals, %lu states; %lu conflicts, %lu "
           "undeclared\n",
           _name,
           (_kind == D_DESC_LR_LALR) ? "LALR(1)" : "IELR(1)",
           1000.0 * (double)(clock() - start) / (double)CLOCKS_PER_SEC,
           (unsigned long)counts.constructions,
           (unsigned long)counts.pieces,
           (unsigned long)counts.rules,
           (unsigned long)counts.productions,
           (unsigned long)counts.terminals,
           (unsigned long)counts.states,
           (unsigned long)counts.conflicts,
           (unsigned long)counts.undeclared);
    const long failing = (lr != NULL) ? (long)d_desc_lr_failing(lr) : -1;
    const size_t need = d_desc_lr_report(lr,
                                         (_language == &dj_desc_fr)
                                             ? dj_internal_texts_fr
                                             : dj_internal_texts,
                                         2u,
                                         _declared,
                                         NULL,
                                         0u);
    char* report = (char*)malloc(need + 1u);

    // the report, where there is memory
    if (report != NULL)
    {
        d_desc_lr_report(lr,
                         (_language == &dj_desc_fr) ? dj_internal_texts_fr
                                                    : dj_internal_texts,
                         2u,
                         _declared,
                         report,
                         need + 1u);
        fputs(report,
              stdout);
        free(report);
    }

    // the BNF, where asked and built
    if ( (_bnf != NULL) &&
         (lr != NULL) )
    {
        d_internal_write_bnf(lr,
                             _bnf,
                             _name);
    }

    printf("%s: %s\n\n",
           _name,
           (status == D_DESC_NO_MEMORY) ? "no memory"
           : (failing == 0) ? "pass" : "FAIL");
    d_desc_lr_free(lr);
    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return failing;
}

/*
main
  The options are read, then the core grammar's build is checked, and the
core with the stack's: 0 when both pass, 1 when either fails, 2 for an
option there is not or a build that fails.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const char*   bnf      = NULL;
    unsigned      kind     = D_DESC_LR_IELR;
    int           declared = 0;

    // each argument
    for (int i = 1; i < _argc; ++i)
    {
        // --lalr
        if (strcmp(_argv[i],
                   "--lalr") == 0)
        {
            kind = D_DESC_LR_LALR;
        }
        else if (strcmp(_argv[i],
                        "--declared") == 0)
        {
            declared = 1;
        }
        else if ( (strcmp(_argv[i],
                          "--bnf") == 0) &&
                  (i + 1 < _argc) )
        {
            bnf = _argv[++i];
        }
        else
        {
            fprintf(stderr,
                    "usage: desc_conflicts [--lalr] [--declared] "
                    "[--bnf FOLDER]\n");

            return 2;
        }
    }

    const long a = d_internal_check("core",
                                    &dj_desc_en,
                                    0,
                                    kind,
                                    declared,
                                    bnf);
    const long b = d_internal_check("stack",
                                    &dj_desc_en,
                                    1,
                                    kind,
                                    declared,
                                    bnf);
    const long c = d_internal_check("fr.core",
                                    &dj_desc_fr,
                                    0,
                                    kind,
                                    declared,
                                    bnf);
    const long d = d_internal_check("fr.stack",
                                    &dj_desc_fr,
                                    1,
                                    kind,
                                    declared,
                                    bnf);

    // a check with no session, or no stack
    if ( (a < 0)  ||
         (b < 0)  ||
         (c < 0)  ||
         (d < 0) )
    {
        return 2;
    }

    return ( (a == 0)  &&
             (b == 0)  &&
             (c == 0)  &&
             (d == 0) ) ? 0 : 1;
}
