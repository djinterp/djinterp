/*******************************************************************************
* djinterp [desc]                                                    desc_time.c
*
*   L19 A, the gate on reading time: the corpus read with desc's English, each
* sentence in D_PROBE_ROUNDS rounds spread over the run, a round reading it
* D_PROBE_REPS times on end; a sentence's time is its fastest round's, a
* reading. Read once each, the corpus's mean time varies by as much as 2.4
* times from one run to the next on a shared machine; taken so, at the fastest
* of 50, it varies far less, but a machine that slows for seconds at a time can
* still put a whole run 20% or more over another (measured: the prototype's
* step5/l19). The mean and the worst of the sentences' times are held to the
* machine's last record, a file: more than 20% over either fails. A run over it
* is timed again, up to D_PROBE_AGAIN times, each sentence keeping its fastest
* of all, so that a slow spell of the machine is not taken for a slower desc. A
* run that passes is the new record; one that fails leaves the record as it
* was; the first run makes it.
*   usage:   desc_time [--stack] RECORD < corpus.txt
*   The record's line: "mean MS worst MS". The exit status is 0 for a run
* that passes, 1 for one that does not, 2 when the record cannot be written.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/probe/desc_time.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // printf, snprintf, fgets, fclose
#include <stdlib.h>  // strtod
#include <string.h>  // strlen, strcmp, strstr, strncmp
#include <time.h>    // clock, CLOCKS_PER_SEC
// djinterp
#include "djinterp/c/filesys/file_open.h"  // d_file_open_stream (DS81 A)
#include "djinterp/c/desc/desc_session.h"  // sessions
#include "djinterp/c/desc/desc_en.h"  // English
#include "djinterp/c/container/stack/min_stack_desc.h"  // the stack


// D_PROBE_ROUNDS
//   constant: the rounds over the run in which each sentence is read.
#define D_PROBE_ROUNDS     10

// D_PROBE_REPS
//   constant: how many times on end a round reads a sentence.
#define D_PROBE_REPS       5

// D_PROBE_AGAIN
//   constant: how many times a run over the record is timed again.
#define D_PROBE_AGAIN      2

// D_PROBE_SENTENCES
//   constant: the most sentences the corpus may have; a run with as many is
// not timed, so that none is left out unsaid.
#define D_PROBE_SENTENCES  2048

// D_PROBE_OVER
//   constant: how far over the record a run fails.
#define D_PROBE_OVER       1.20

// dj_internal_sentence
//   variable: the corpus's sentences.
static char   dj_internal_sentence[D_PROBE_SENTENCES][256];

// dj_internal_fastest
//   variable: each sentence's time so far: its fastest round's, a reading,
// in ms.
static double dj_internal_fastest[D_PROBE_SENTENCES];

/**
 * @brief Reads a record's line, "mean M worst W", its two numbers by strtod,
 *        which MSVC takes where it refuses fscanf (DS81 A).
 *
 * @param[in]  _line   the line.
 * @param[out] _mean   M.
 * @param[out] _worst  W.
 * @return 1 when the line is a record, else 0.
 */
static int
d_internal_record(
    const char* _line,
    double*     _mean,
    double*     _worst
)
{
    char*       end = NULL;
    const char* at  = _line;

    // "mean" and its number
    if (strncmp(at,
                "mean ",
                5u) != 0)
    {
        return 0;
    }

    *_mean = strtod(at + 5,
                    &end);

    // no number
    if (end == at + 5)
    {
        return 0;
    }

    at = end;

    // the spaces before "worst"
    while (*at == ' ')
    {
        ++at;
    }

    // "worst" and its number
    if (strncmp(at,
                "worst ",
                6u) != 0)
    {
        return 0;
    }

    *_worst = strtod(at + 6,
                     &end);

    return (end != at + 6) ? 1 : 0;
}

/**
 * @brief Takes the corpus's sentences from standard input, as corpus.c takes
 *        them: a mark of English's own ambiguity or of not English, and a
 *        canonical form, left out.
 *
 * @return how many sentences there are.
 */
static int
d_internal_take(void)
{
    char line[1024] = { 0 };
    int  n          = 0;

    // each sentence on stdin
    while ( (n < D_PROBE_SENTENCES) &&
            (fgets(line,
                   sizeof(line),
                   stdin)) )
    {
        size_t len = strlen(line);

        // the line's end
        while ( (len != 0u) &&
                ( (line[len - 1] == '\n') ||
                  (line[len - 1] == '\r') ) )
        {
            line[--len] = '\0';
        }

        // an empty line, or a comment
        if ( (len == 0u) ||
             (line[0] == '#') )
        {
            continue;
        }

        char* text = line;

        // a mark of English's own ambiguity, or of not English
        if ( (strncmp(text,
                      "~ ",
                      2) == 0) ||
             (strncmp(text,
                      "x ",
                      2) == 0) )
        {
            text += 2;
        }

        char* arrow = strstr(text,
                             " => ");

        // a canonical form
        if (arrow != NULL)
        {
            *arrow = '\0';
        }

        (void)snprintf(dj_internal_sentence[n++],
                       sizeof(dj_internal_sentence[0]),
                       "%.255s",
                       text);
    }

    return n;
}

/**
 * @brief Reads each sentence D_PROBE_REPS times on end, in each of
 *        D_PROBE_ROUNDS rounds, keeping each one's fastest round's time.
 *
 * @param[in,out] _s  the session.
 * @param[in]     _n  how many sentences there are.
 */
static void
d_internal_time_all(
    struct dj_desc* _s,
    int             _n
)
{
    struct dj_desc_report report = { 0 };

    // each round
    for (int round = 0; round < D_PROBE_ROUNDS; ++round)
    {
        // each sentence: its fastest time
        for (int i = 0; i < _n; ++i)
        {
            const clock_t a = clock();

            // read again and again
            for (int rep = 0; rep < D_PROBE_REPS; ++rep)
            {
                (void)d_desc_read(_s,
                                  dj_internal_sentence[i],
                                  strlen(dj_internal_sentence[i]),
                                  &report);
            }

            const double ms = 1000.0 * (double)(clock() - a) /
                              CLOCKS_PER_SEC / D_PROBE_REPS;

            // a round faster than any before
            if (ms < dj_internal_fastest[i])
            {
                dj_internal_fastest[i] = ms;
            }
        }
    }

    return;
}

/*
main
  The record is read first, when there is one; the corpus is timed, and
timed again while it is over the record, up to D_PROBE_AGAIN times; a run
that passes is written as the new record.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    struct dj_desc*           s         = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc* stack     = NULL;
    const char*               path      = NULL;
    double                    mean      = 0.0;
    double                    worst     = 0.0;
    double                    was_mean  = 0.0;
    double                    was_worst = 0.0;
    int                       had       = 0;
    int                       pass      = 0;
    int                       again     = 0;

    for (int i = 1; i < _argc; ++i)
    {
        // the stack's words, or the record's path
        if (strcmp(_argv[i],
                   "--stack") == 0)
        {
            stack = d_min_stack_desc_new(s);
        }
        else
        {
            path = _argv[i];
        }
    }

    // no session, or no record's path
    if ( (s == NULL) ||
         (path == NULL) )
    {
        fprintf(stderr,
                "usage: desc_time [--stack] RECORD < corpus.txt\n");

        return 2;
    }

    FILE* f = d_file_open_stream(path,
                                 "r");

    // the record, when there is one
    if (f != NULL)
    {
        char line[128] = { 0 };

        had = ( (fgets(line,
                       sizeof(line),
                       f) != NULL) &&
                (d_internal_record(line,
                                   &was_mean,
                                   &was_worst)) );
        fclose(f);
    }

    const int n = d_internal_take();

    // as many as there is room for: some may be left out
    if (n == D_PROBE_SENTENCES)
    {
        fprintf(stderr,
                "desc_time: %d sentences or more: raise D_PROBE_SENTENCES\n",
                n);

        return 2;
    }

    // each sentence's fastest, not yet timed
    for (int i = 0; i < n; ++i)
    {
        dj_internal_fastest[i] = 1e30;
    }

    // rounds, until the times settle
    do
    {
        d_internal_time_all(s,
                            n);
        mean  = 0.0;
        worst = 0.0;

        // the mean of the fastest times
        for (int i = 0; i < n; ++i)
        {
            mean += dj_internal_fastest[i] / n;

            // the slowest sentence
            if (dj_internal_fastest[i] > worst)
            {
                worst = dj_internal_fastest[i];
            }
        }

        pass = ( (!had) ||
                 ( (mean <= was_mean * D_PROBE_OVER) &&
                   (worst <= was_worst * D_PROBE_OVER) ) );
    } while ( (!pass) &&
              (again++ < D_PROBE_AGAIN) );

    printf("%d sentences, the fastest of %d: mean %.3f ms, worst %.3f ms; ",
           n,
           D_PROBE_ROUNDS * D_PROBE_REPS * (again + (pass ? 1 : 0)),
           mean,
           worst);

    // against the record, when there was one
    if (!had)
    {
        printf("no record: this is it\n");
    }
    else
    {
        printf("the record mean %.3f, worst %.3f: %s (%+.0f%%, %+.0f%%)\n",
               was_mean,
               was_worst,
               pass ? "pass" : "FAIL",
               100.0 * (mean / was_mean - 1.0),
               100.0 * (worst / was_worst - 1.0));
    }

    // a run that passes is the new record
    if (pass)
    {
        f = d_file_open_stream(path,
                               "w");

        // a record that does not open
        if (f == NULL)
        {
            return 2;
        }

        fprintf(f,
                "mean %.6f worst %.6f\n",
                mean,
                worst);
        fclose(f);
    }

    d_min_stack_desc_free(stack);
    d_desc_free(s);

    return pass ? 0 : 1;
}
