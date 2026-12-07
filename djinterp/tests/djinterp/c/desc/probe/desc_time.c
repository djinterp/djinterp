/*******************************************************************************
* djinterp [c][desc]                                                 desc_time.c
*
*   L19 A, the gate on reading time: the corpus read with desc's English,
* each sentence in ROUNDS rounds spread over the run, a round reading it
* REPS times on end; a sentence's time is its fastest round's, a reading.
* Read once each, the corpus's mean time varies by as much as 2.4 times from
* one run to the next on a shared machine; taken so, at the fastest of 50,
* it varies far less, but a machine that slows for seconds at a time can
* still put a whole run 20% or more over another (measured: the prototype's
* step5/l19). The mean and the worst of the sentences' times are held to the
* machine's last record, a file: more than 20% over either fails. A run over
* it is timed again, up to AGAIN times, each sentence keeping its fastest of
* all, so that a slow spell of the machine is not taken for a slower desc.
* A run that passes is the new record; one that fails leaves the record as
* it was; the first run makes it.
*   usage:   desc_time [--stack] RECORD < corpus.txt
*   The record's line: "mean MS worst MS". The exit status is 0 for a run
* that passes, 1 for one that does not, 2 when the record cannot be written.
*
*
* path:      /tests/djinterp/c/desc/probe/desc_time.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.06
*******************************************************************************/
// std
#include <stdio.h>   // printf, snprintf, fgets, fopen, fscanf
#include <string.h>  // strlen, strcmp, strstr, strncmp
#include <time.h>    // clock, CLOCKS_PER_SEC
// djinterp
#include "djinterp/c/desc/desc_session.h"  // sessions
#include "djinterp/c/desc/desc_en.h"  // English
#include "djinterp/c/container/stack/min_stack_desc.h"  // the stack

#define ROUNDS     10
#define REPS       5
#define AGAIN      2
#define SENTENCES  1024
#define OVER       1.20   /* how far over the record fails */

static char   sentence[SENTENCES][256];
static double fastest[SENTENCES];

/* the corpus's sentences, as corpus.c takes them: a mark of English's own
   ambiguity or of not English, and a canonical form, left out */
static int
take(void)
{
    char  line[1024];
    char* text;
    char* arrow;
    int   n = 0;

    while ( (n < SENTENCES) && fgets(line, sizeof line, stdin) )
    {
        size_t len = strlen(line);

        while (len && ( (line[len - 1] == '\n') || (line[len - 1] == '\r') ))
            line[--len] = '\0';
        if (!len || (line[0] == '#')) continue;
        text = line;
        if (!strncmp(text, "~ ", 2) || !strncmp(text, "x ", 2)) text += 2;
        if ( (arrow = strstr(text, " => ")) != NULL ) *arrow = '\0';
        snprintf(sentence[n++], sizeof sentence[0], "%.255s", text);
    }

    return n;
}

/* each sentence's time: its fastest round's so far, a reading, in ms */
static void
time_all(struct dj_desc* _s, int _n)
{
    struct dj_desc_report report;
    clock_t               a;
    double                ms;
    int                   round, rep, i;

    for (round = 0; round < ROUNDS; ++round)
    {
        for (i = 0; i < _n; ++i)
        {
            a = clock();
            for (rep = 0; rep < REPS; ++rep)
                (void)d_desc_read(_s, sentence[i], strlen(sentence[i]),
                                  &report);
            ms = 1000.0 * (double)(clock() - a) / CLOCKS_PER_SEC / REPS;
            if (ms < fastest[i]) fastest[i] = ms;
        }
    }
}

int
main(int argc, char** argv)
{
    struct dj_desc*             s = d_desc_new(&d_desc_en);
    struct dj_min_stack_desc*   stack = NULL;
    const char*                 path = NULL;
    double                      mean = 0.0, worst = 0.0;
    double                      was_mean = 0.0, was_worst = 0.0;
    FILE*                       f;
    int                         i, n, had = 0, pass, again = 0;

    for (i = 1; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--stack")) stack = d_min_stack_desc_new(s);
        else path = argv[i];
    }
    if ( (s == NULL) || (path == NULL) )
    {
        fprintf(stderr, "usage: desc_time [--stack] RECORD < corpus.txt\n");
        return 2;
    }

    if ( (f = fopen(path, "r")) != NULL )
    {
        had = (fscanf(f, "mean %lf worst %lf", &was_mean, &was_worst) == 2);
        fclose(f);
    }

    n = take();
    for (i = 0; i < n; ++i) fastest[i] = 1e30;
    do
    {
        time_all(s, n);
        mean  = 0.0;
        worst = 0.0;
        for (i = 0; i < n; ++i)
        {
            mean += fastest[i] / n;
            if (fastest[i] > worst) worst = fastest[i];
        }
        pass = !had || ( (mean <= was_mean * OVER) &&
                         (worst <= was_worst * OVER) );
    } while (!pass && (again++ < AGAIN));

    printf("%d sentences, the fastest of %d: mean %.3f ms, worst %.3f ms; ",
           n, ROUNDS * REPS * (again + (pass ? 1 : 0)), mean, worst);
    if (!had) printf("no record: this is it\n");
    else printf("the record mean %.3f, worst %.3f: %s (%+.0f%%, %+.0f%%)\n",
                was_mean, was_worst, pass ? "pass" : "FAIL",
                100.0 * (mean / was_mean - 1.0),
                100.0 * (worst / was_worst - 1.0));

    if (pass)
    {
        if ( (f = fopen(path, "w")) == NULL ) return 2;
        fprintf(f, "mean %.6f worst %.6f\n", mean, worst);
        fclose(f);
    }

    d_min_stack_desc_free(stack);
    d_desc_free(s);
    return pass ? 0 : 1;
}
