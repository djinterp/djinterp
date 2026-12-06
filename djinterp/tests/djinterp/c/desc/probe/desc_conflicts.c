/*******************************************************************************
* djinterp [c][desc]                                            desc_conflicts.c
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
* path:      /tests/djinterp/c/desc/probe/desc_conflicts.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.06
*******************************************************************************/
// std
#include <stdio.h>   // printf, fprintf, fopen
#include <stdlib.h>  // malloc, free
#include <string.h>  // strcmp
#include <time.h>    // clock
// djinterp
#include "djinterp/c/desc/desc_en.h"                    // English
#include "djinterp/c/desc/desc_lr.h"                    // the tables
#include "djinterp/c/container/stack/min_stack_desc.h"  // the stack

// the texts a session is given, in turn: the core grammar, then the stack's
static const char* const texts[] =
{
    "res/desc/en/core.gram", "res/desc/en/container.stack.gram"
};

// writes a build's lowered grammar to FOLDER/NAME.bnf
static void
write_bnf(
    const struct dj_desc_lr*   _lr,
    const char*                _folder,
    const char*                _name
)
{
    char     path[1024];
    char*    text;
    size_t   need = d_desc_lr_bnf(_lr, NULL, 0u);
    FILE*    f;

    snprintf(path, sizeof(path), "%s/%s.bnf", _folder, _name);
    text = (char*)malloc(need + 1u);
    f    = fopen(path, "w");

    if ( (text != NULL) && (f != NULL) )
    {
        d_desc_lr_bnf(_lr, text, need + 1u);
        fputs(text, f);
    }
    else
    {
        fprintf(stderr, "desc_conflicts: cannot write %s\n", path);
    }

    if (f != NULL)
    {
        fclose(f);
    }

    free(text);

    return;
}

// one build, its counts and its findings; how many fail, or -1
static long
check(
    const char*   _name,
    int           _stack,
    unsigned      _kind,
    int           _declared,
    const char*   _bnf
)
{
    struct dj_desc*             session = d_desc_new(&d_desc_en);
    struct dj_min_stack_desc*   stack   = NULL;
    struct dj_desc_lr*          lr      = NULL;
    struct dj_desc_lr_counts    counts;
    char*                       report;
    size_t                      need;
    long                        failing;
    clock_t                     start;
    int                         status;

    if ( _stack && (session != NULL) )
    {
        stack = d_min_stack_desc_new(session);
    }

    if ( (session == NULL) || (_stack && (stack == NULL)) )
    {
        fprintf(stderr, "desc_conflicts: no session for %s\n", _name);
        d_min_stack_desc_free(stack);
        d_desc_free(session);

        return -1;
    }

    start  = clock();
    status = d_desc_lr_build(session,
                             _kind | (_declared ? D_DESC_LR_EXAMPLES : 0u),
                             &lr);
    d_desc_lr_counts(lr, &counts);
    printf("%s: %s, %.0f ms: %lu constructions and %lu pieces, %lu rules, "
           "%lu productions, %lu terminals, %lu states; %lu conflicts, %lu "
           "undeclared\n", _name,
           (_kind == D_DESC_LR_LALR) ? "LALR(1)" : "IELR(1)",
           1000.0 * (double)(clock() - start) / (double)CLOCKS_PER_SEC,
           (unsigned long)counts.constructions, (unsigned long)counts.pieces,
           (unsigned long)counts.rules, (unsigned long)counts.productions,
           (unsigned long)counts.terminals, (unsigned long)counts.states,
           (unsigned long)counts.conflicts, (unsigned long)counts.undeclared);
    failing = (lr != NULL) ? (long)d_desc_lr_failing(lr) : -1;
    need    = d_desc_lr_report(lr, texts, 2u, _declared, NULL, 0u);
    report  = (char*)malloc(need + 1u);

    if (report != NULL)
    {
        d_desc_lr_report(lr, texts, 2u, _declared, report, need + 1u);
        fputs(report, stdout);
        free(report);
    }

    if ( (_bnf != NULL) && (lr != NULL) )
    {
        write_bnf(lr, _bnf, _name);
    }

    printf("%s: %s\n\n", _name,
           (status == D_DESC_NO_MEMORY) ? "no memory"
           : (failing == 0) ? "pass" : "FAIL");
    d_desc_lr_free(lr);
    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return failing;
}

int
main(int argc, char** argv)
{
    const char*   bnf      = NULL;
    unsigned      kind     = D_DESC_LR_IELR;
    int           declared = 0;
    long          a;
    long          b;
    int           i;

    for (i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--lalr") == 0)
        {
            kind = D_DESC_LR_LALR;
        }
        else if (strcmp(argv[i], "--declared") == 0)
        {
            declared = 1;
        }
        else if ( (strcmp(argv[i], "--bnf") == 0) && (i + 1 < argc) )
        {
            bnf = argv[++i];
        }
        else
        {
            fprintf(stderr, "usage: desc_conflicts [--lalr] [--declared] "
                    "[--bnf FOLDER]\n");

            return 2;
        }
    }

    a = check("core", 0, kind, declared, bnf);
    b = check("stack", 1, kind, declared, bnf);

    if ( (a < 0) || (b < 0) )
    {
        return 2;
    }

    return ( (a == 0) && (b == 0) ) ? 0 : 1;
}
