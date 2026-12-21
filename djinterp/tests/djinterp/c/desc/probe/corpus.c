/*******************************************************************************
* djinterp [desc]                                                       corpus.c
*
*   A corpus of sentences against desc's English, each read and written back.
* A line is a sentence; "#" a comment, "## title" a heading. For each sentence:
* how many meanings it reads with (at the best cost, and the first rank
* the session's ties give: a tie the rules part is one meaning), and what the
* first meaning writes back as. A sentence passes when it reads one meaning,
* writes back as itself (its first letter's case and its last mark aside), and
* its writing reads back to the same meaning. A line "TEXT => WRITTEN" passes
* when TEXT writes back as WRITTEN instead: a sentence with a canonical form
* other than itself. A line "~ TEXT" is English's own ambiguity, kept on
* record: it passes when it reads two meanings or more, the rules parting
* neither. A line "x TEXT" is not English: it passes when nothing reads it
* without a penalty (a reader that forgives "I is ready" still charges for
* it).
*   --stack also makes a min_stack, for its words; --terms prints each meaning;
* --uses FILE writes, for each sentence that passes, a line per construction
* its reading used: the construction's name, a tab, the sentence. The last
* lines count the ties the rules parted, by the rule that did. corpus.sh
* builds and runs it.
*   --oracle is step 5's gate (desc's parser plan): each sentence is read
* again by the chart reader step 5's parser replaced (d_desc_set_reader),
* and a sentence the two read to other meanings, or in another order, or
* with another status, is printed (ORACLE) and fails; the last line counts
* those that read alike, and of them those with the same penalties and
* ranks, the same parts, and, where neither reads, those that stop at the
* same token and those that say the same of it - the parser says why itself
* (DS8 A), so its words may differ.
*   usage:   corpus [--lang TAG] [--stack] [--terms] [--uses FILE] [--oracle]
*                   < corpus.txt
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/probe/corpus.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <ctype.h>   // isspace, tolower
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // printf, fprintf, snprintf, fgets, fclose
#include <string.h>  // strlen, strcmp, memcpy, strchr, strstr
// djinterp
#include "djinterp/c/filesys/file_open.h"  // d_file_open_stream (DS81 A)
#include "djinterp/c/desc/desc_session.h"               // sessions
#include "djinterp/c/desc/desc_en.h"                    // English
#include "djinterp/c/desc/desc_fr.h"                    // French
#include "djinterp/c/container/stack/min_stack_desc.h"  // the stack


//==============================================================================
// 1.  READINGS
//==============================================================================

// D_INTERNAL_PROBE_COST
//   macro: a reading's cost, by which readings are ranked: its penalty and
// the filler words it left out (DS6 A).
// A macro, so that it reads the cost of any reading that has a penalty and a
// left_out.
#define D_INTERNAL_PROBE_COST(_r) ((unsigned)(_r).penalty + (_r).left_out)

/**
 * @brief A sentence, its first letter lower case and its last mark gone.
 *
 * @param[in]  _in   the sentence.
 * @param[out] _out  the buffer.
 * @param[in]  _cap  its size in bytes.
 */
static void
d_internal_bare(
    const char* _in,
    char*       _out,
    size_t      _cap
)
{
    (void)snprintf(_out,
                   _cap,
                   "%s",
                   _in);

    size_t n = strlen(_out);

    // the space at its end
    while ( (n != 0u) &&
            (isspace((unsigned char)_out[n - 1])) )
    {
        _out[--n] = '\0';
    }

    // its last mark
    if ( (n != 0u) &&
         (strchr(".?!",
                 _out[n - 1]) != NULL) )
    {
        _out[--n] = '\0';
    }

    // its first letter
    if (_out[0] != '\0')
    {
        _out[0] = (char)tolower((unsigned char)_out[0]);
    }

    return;
}

/**
 * @brief The meanings a report holds at its best cost and first rank, told
 *        apart by text.
 *
 * @param[in]  _s      the session.
 * @param[in]  _r      the report.
 * @param[out] _first  the first meaning, written, when there is one.
 * @return how many, at most 8.
 */
static unsigned
d_internal_meanings(
    struct dj_desc*              _s,
    const struct dj_desc_report* _r,
    char                         _first[2048]
)
{
    char     seen[8][2048] = { 0 };
    unsigned n = 0u;

    // each reading at the best cost and first rank
    for (unsigned i = 0u; i < _r->count; ++i)
    {
        // past the best cost, or the first rank
        if ( (D_INTERNAL_PROBE_COST(_r->readings[i]) !=
              D_INTERNAL_PROBE_COST(_r->readings[0])) ||
             (_r->readings[i].rank != 0u) )
        {
            break;
        }

        char*    one = seen[(n < 8u) ? n : 7u];
        unsigned k   = 0u;

        (void)d_desc_term_write(_s,
                                _r->readings[i].meaning,
                                one,
                                sizeof(seen[0]));

        // a meaning seen already
        while ( (k < n) &&
                (strcmp(seen[k],
                        one) != 0) )
        {
            ++k;
        }

        // a meaning not seen before
        if ( (k == n) &&
             (n < 8u) )
        {
            ++n;
        }
    }

    if (n != 0u)
    {
        memcpy(_first,
               seen[0],
               sizeof(seen[0]));
    }

    return n;
}


//==============================================================================
// 2.  THE ORACLE
//==============================================================================

// look
//   struct: what a reader read a sentence to, for --oracle.
struct dj_internal_look
{
    int      status;          // its status
    unsigned stop;            // where it stopped, when nothing reads
    char     meanings[4096];  // its readings' meanings, in order
    char     ranks[512];      // their penalties and ranks
    char     parts[2048];     // the first reading's parts
    char     message[600];    // the message, when nothing reads
};

// tally
//   struct: what --oracle counts.
struct dj_internal_tally
{
    unsigned same;      // sentences read alike: status, meanings in order
    unsigned ranks;     // of them, with the same penalties and ranks
    unsigned parts;     // of them, with the same parts
    unsigned unread;    // sentences the chart reader does not read
    unsigned stops;     // of them, where both stop at the same token
    unsigned messages;  // of them, where both say the same of it
};

/**
 * @brief What a reader reads a sentence to.
 *
 * @param[in,out] _s       the session; its reader is the parser after.
 * @param[in]     _reader  the reader: D_DESC_READER_GLR or _CHART.
 * @param[in]     _text    the sentence.
 * @param[out]    _out     what it read.
 */
static void
d_internal_look_at(
    struct dj_desc*          _s,
    unsigned                 _reader,
    const char*              _text,
    struct dj_internal_look* _out
)
{
    struct dj_desc_report r = { 0 };
    size_t                at = 0u;
    size_t                rk = 0u;
    size_t                pt = 0u;

    memset(_out,
           0,
           sizeof(*_out));
    (void)d_desc_set_reader(_s,
                            _reader);
    _out->status = d_desc_read(_s,
                               _text,
                               strlen(_text),
                               &r);
    (void)d_desc_set_reader(_s,
                            D_DESC_READER_GLR);

    // each reading, written
    for (unsigned k = 0u; k < r.count; ++k)
    {
        char one[2048] = { 0 };

        (void)d_desc_term_write(_s,
                                r.readings[k].meaning,
                                one,
                                sizeof(one));
        at += (size_t)snprintf(_out->meanings + at,
                               (at < sizeof(_out->meanings))
                                   ? sizeof(_out->meanings) - at : 0u,
                               "%s%s",
                               (k != 0u) ? " | " : "",
                               one);
        rk += (size_t)snprintf(_out->ranks + rk,
                               (rk < sizeof(_out->ranks))
                                   ? sizeof(_out->ranks) - rk : 0u,
                               " %u/%u",
                               r.readings[k].penalty,
                               r.readings[k].rank);
    }

    // each part of the first reading
    for (unsigned k = 0u;
         ( (r.count != 0u) &&
           (k < r.readings[0].part_count) );
         ++k)
    {
        const struct dj_desc_part* part = &r.readings[0].parts[k];

        pt += (size_t)snprintf(_out->parts + pt,
                               (pt < sizeof(_out->parts))
                                   ? sizeof(_out->parts) - pt : 0u,
                               " %s[%u,%u)^%u",
                               d_desc_symbol_text(_s,
                                                  part->name),
                               part->start,
                               part->end,
                               part->parent);
    }

    // nothing read: why, and where it stopped
    if (r.count == 0u)
    {
        (void)snprintf(_out->message,
                       sizeof(_out->message),
                       "%s",
                       r.message);
        _out->stop = (unsigned)r.stop;
    }

    return;
}

/**
 * @brief A sentence read by step 5's parser and by the chart reader, and
 *        counted; one they read to other meanings is printed (ORACLE).
 *
 * @param[in,out] _s     the session.
 * @param[in]     _text  the sentence.
 * @param[in,out] _t     the counts.
 * @return 1 when they read it to the same meanings, in order, else 0.
 */
static int
d_internal_oracle(
    struct dj_desc*           _s,
    const char*               _text,
    struct dj_internal_tally* _t
)
{
    static struct dj_internal_look parser = { 0 };
    static struct dj_internal_look chart = { 0 };

    d_internal_look_at(_s,
                       D_DESC_READER_GLR,
                       _text,
                       &parser);
    d_internal_look_at(_s,
                       D_DESC_READER_CHART,
                       _text,
                       &chart);

    const int alike = ( (parser.status == chart.status) &&
                        (strcmp(parser.meanings,
                                chart.meanings) == 0) );
    const int unread = (chart.status != D_DESC_OK);

    _t->same     += alike ? 1u : 0u;
    _t->ranks    += ( (alike) &&
                      (strcmp(parser.ranks,
                              chart.ranks) == 0) ) ? 1u : 0u;
    _t->parts    += ( (alike) &&
                      (strcmp(parser.parts,
                              chart.parts) == 0) ) ? 1u : 0u;
    _t->unread   += unread ? 1u : 0u;
    _t->stops    += ( (unread) &&
                      (parser.stop == chart.stop) ) ? 1u : 0u;
    _t->messages += ( (unread) &&
                      (strcmp(parser.message,
                              chart.message) == 0) ) ? 1u : 0u;

    // two readers that differ
    if (!alike)
    {
        printf("ORACLE  %s\n        parser %d: %s\n        chart  %d: %s\n",
               _text,
               parser.status,
               parser.meanings,
               chart.status,
               chart.meanings);
    }

    return alike;
}


//==============================================================================
// 3.  THE PROGRAM
//==============================================================================

/**
 * @brief Prints a report's readings, a line each: penalty/rank, name, meaning.
 *
 * @param[in] _s  the session.
 * @param[in] _r  the report.
 */
static void
d_internal_readings(
    struct dj_desc*              _s,
    const struct dj_desc_report* _r
)
{
    // each reading, read back
    for (unsigned k = 0u; k < _r->count; ++k)
    {
        char again[2048] = { 0 };

        (void)d_desc_term_write(_s,
                                _r->readings[k].meaning,
                                again,
                                sizeof(again));
        printf("        [%u/%u %s] %s\n",
               _r->readings[k].penalty,
               _r->readings[k].rank,
               d_desc_symbol_text(_s,
                                  _r->readings[k].name),
               again);
    }

    return;
}

/**
 * @brief A sentence marked "x " (not English): it must not read without a
 *        slip seen past.
 *
 * @param[in,out] _s     the session.
 * @param[in]     _text  the sentence, its mark gone.
 * @return 1 when it passes, else 0.
 */
static int
d_internal_not_english(
    struct dj_desc* _s,
    const char*     _text
)
{
    struct dj_desc_report report = { 0 };

    // a sentence that does not read, or only at a penalty
    if ( ( (d_desc_read(_s,
                        _text,
                        strlen(_text),
                        &report) != D_DESC_OK) &&
           (report.count == 0u) ) ||
         (report.readings[0].penalty > 0u) )
    {
        printf("ok-x    %s\n",
               _text);

        return 1;
    }

    char again[2048] = { 0 };

    (void)d_desc_term_write(_s,
                            report.readings[0].meaning,
                            again,
                            sizeof(again));
    printf("READS   %s\n        %s\n",
           _text,
           again);

    return 0;
}

/**
 * @brief A sentence marked "~ " (English's own ambiguity): it must read two
 *        ways or more.
 *
 * @param[in,out] _s      the session.
 * @param[in]     _text   the sentence, its mark gone.
 * @param[in]     _terms  nonzero to print each reading.
 * @return 1 when it passes, else 0.
 */
static int
d_internal_ambiguous(
    struct dj_desc* _s,
    const char*     _text,
    int             _terms
)
{
    struct dj_desc_report report = { 0 };
    char                  term[2048] = { 0 };
    unsigned              n = 0u;

    // a sentence that reads: its meanings counted
    if ( (d_desc_read(_s,
                      _text,
                      strlen(_text),
                      &report) == D_DESC_OK) ||
         (report.count != 0u) )
    {
        n = d_internal_meanings(_s,
                                &report,
                                term);
    }

    // two or more
    if (n >= 2u)
    {
        printf("ok~%u   %s\n",
               n,
               _text);
    }
    else
    {
        printf("NOTAMBIG %s\n",
               _text);
    }

    // the terms, where asked
    if (_terms)
    {
        d_internal_readings(_s,
                            &report);
    }

    return (n >= 2u) ? 1 : 0;
}

/*
main
  The options are read; then each line of the corpus is read, as English,
as not English ("x "), or as English's own ambiguity ("~ "): a sentence of
one meaning is written back and read again, and must be as it was written,
or as its canonical form after " => ", and read back the same. The last
lines count what passed, the ties the rules parted and, with --oracle, how
the two readers compare. The exit status is 0 when every sentence passes
and the readers read every one alike, else 1.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    struct dj_desc*           s      = NULL;
    struct dj_min_stack_desc* stack  = NULL;
    int                       terms  = 0;
    int                       check  = 0;
    FILE*                     uses   = NULL;
    unsigned                  total  = 0u;
    unsigned                  pass   = 0u;
    unsigned                  apart  = 0u;
    unsigned                  parted[D_DESC_TIE_RULE_COUNT] = { 0 };
    struct dj_internal_tally  alike  = { 0 };
    char                      line[1024] = { 0 };

    const struct dj_desc_language* language = &dj_desc_en;

    // the language first: --lang fr, en-GB, en (DS120)
    for (int i = 1; i + 1 < _argc; ++i)
    {
        if (strcmp(_argv[i],
                   "--lang") == 0)
        {
            language = (strcmp(_argv[i + 1],
                               "fr") == 0)    ? &dj_desc_fr
                     : (strcmp(_argv[i + 1],
                               "en-GB") == 0) ? &dj_desc_en_gb
                                              : &dj_desc_en;
        }
    }

    s = d_desc_new(language);

    for (int i = 1; i < _argc; ++i)
    {
        // each option
        if (strcmp(_argv[i],
                   "--stack") == 0)
        {
            stack = d_min_stack_desc_new(s);
        }

        if (strcmp(_argv[i],
                   "--terms") == 0)
        {
            terms = 1;
        }

        if ( (strcmp(_argv[i],
                     "--uses") == 0) &&
             (i + 1 < _argc) )
        {
            uses = d_file_open_stream(_argv[++i],
                                      "w");
        }

        if (strcmp(_argv[i],
                   "--oracle") == 0)
        {
            check = 1;
        }
    }

    // each line of the corpus
    while (fgets(line,
                 sizeof(line),
                 stdin) != NULL)
    {
        size_t len = strlen(line);
        char   text[1024] = { 0 };
        char   want[1024] = { 0 };

        // the line's end
        while ( (len != 0u) &&
                ( (line[len - 1] == '\n') ||
                  (line[len - 1] == '\r') ) )
        {
            line[--len] = '\0';
        }

        if (len == 0u)
        {
            continue;
        }

        // a comment; "##" a heading, printed
        if (line[0] == '#')
        {
            // a heading
            if (line[1] == '#')
            {
                printf("\n%s\n",
                       line);
            }

            continue;
        }

        char* arrow = strstr(line,
                             " => ");

        // the two readers, on the sentence without its mark or its form
        if (check)
        {
            (void)snprintf(text,
                           sizeof(text),
                           "%.*s",
                           (arrow != NULL) ? (int)(arrow - line) : (int)len,
                           line);
            apart += d_internal_oracle(s,
                                       ( (text[0] != '\0')          &&
                                         (strchr("x~",
                                                 text[0]) != NULL)  &&
                                         (text[1] == ' ') ) ? text + 2 : text,
                                       &alike) ? 0u : 1u;
        }

        // not English
        if ( (line[0] == 'x') &&
             (line[1] == ' ') )
        {
            ++total;
            pass += (unsigned)d_internal_not_english(s,
                                                     line + 2);

            continue;
        }

        // English's own ambiguity
        if ( (line[0] == '~') &&
             (line[1] == ' ') )
        {
            ++total;
            pass += (unsigned)d_internal_ambiguous(s,
                                                   line + 2,
                                                   terms);

            continue;
        }

        // the canonical form, when it has one
        if (arrow != NULL)
        {
            *arrow = '\0';
            (void)snprintf(want,
                           sizeof(want),
                           "%s",
                           arrow + 4);
        }
        else
        {
            (void)snprintf(want,
                           sizeof(want),
                           "%s",
                           line);
        }

        (void)snprintf(text,
                       sizeof(text),
                       "%s",
                       line);
        ++total;

        struct dj_desc_report report = { 0 };

        // a sentence that does not read
        if ( (d_desc_read(s,
                          text,
                          strlen(text),
                          &report) != D_DESC_OK) &&
             (report.count == 0u) )
        {
            printf("NOREAD  %s\n        %s\n",
                   text,
                   report.message);

            continue;
        }

        char           term[2048] = { 0 };
        const unsigned n = d_internal_meanings(s,
                                               &report,
                                               term);

        // a tie the rules parted, by the rule that did
        if ( (n == 1u) &&
             (report.tied != 0u) )
        {
            ++parted[(report.parted < D_DESC_TIE_RULE_COUNT) ? report.parted
                                                             : 0u];
        }

        if (n != 1u)
        {
            printf("AMBIG%u  %s\n",
                   n,
                   text);
            d_internal_readings(s,
                                &report);

            continue;
        }

        char                          said[1024] = { 0 };
        const struct dj_desc_evidence seen = report.seen;

        (void)d_desc_say(s,
                         report.readings[0].meaning,
                         NULL,
                         said,
                         sizeof(said));

        // with --uses, each construction the sentence used
        for (unsigned k = 0u;
             ( (uses != NULL) &&
               (k < seen.used) );
             ++k)
        {
            fprintf(uses,
                    "%s\t%s\n",
                    d_desc_symbol_text(s,
                                       seen.names[k]),
                    text);
        }

        char a[1024]     = { 0 };
        char b[1024]     = { 0 };
        char again[2048] = { 0 };

        d_internal_bare(said,
                        a,
                        sizeof(a));
        d_internal_bare(want,
                        b,
                        sizeof(b));

        // the writing, read back
        if ( (d_desc_read(s,
                          said,
                          strlen(said),
                          &report) == D_DESC_OK) ||
             (report.count != 0u) )
        {
            (void)d_internal_meanings(s,
                                      &report,
                                      again);
        }
        else
        {
            again[0] = '\0';
        }

        // written otherwise, read back otherwise, or as it was
        if (strcmp(a,
                   b) != 0)
        {
            printf("WRITES  %s\n        as: %s\n",
                   text,
                   said);
        }
        else if (strcmp(again,
                        term) != 0)
        {
            printf("DRIFTS  %s\n        %s\n        %s\n",
                   text,
                   term,
                   again);
        }
        else
        {
            ++pass;
            printf("ok      %s\n",
                   text);
        }

        if (terms)
        {
            printf("        %s\n",
                   term);
        }
    }

    printf("\n%u of %u sentences: one meaning, written back as they were, "
           "read back the same\n",
           pass,
           total);

    int ties = 0;

    // each rule: how many it parted
    for (unsigned n = 1u; n < D_DESC_TIE_RULE_COUNT; ++n)
    {
        ties += (int)parted[n];
    }

    printf("%d ties parted by the rules:",
           ties);

    for (unsigned n = 1u; n < D_DESC_TIE_RULE_COUNT; ++n)
    {
        // each rule that parted one
        if (parted[n] != 0u)
        {
            printf(" %s %u",
                   d_desc_tie_name(n),
                   parted[n]);
        }
    }

    printf("\n");

    // the oracle's count, where asked
    if (check)
    {
        printf("oracle: %u of %u sentences read alike by step 5's parser "
               "and the chart reader (status, meanings in order); of them %u "
               "with the same penalties and ranks, %u the same parts; of "
               "the %u the chart reader does not read, %u stop at the same "
               "token, and %u say the same of it\n",
               alike.same,
               total,
               alike.ranks,
               alike.parts,
               alike.unread,
               alike.stops,
               alike.messages);
    }

    // the uses file, closed where it was opened
    if (uses != NULL)
    {
        fclose(uses);
    }

    d_min_stack_desc_free(stack);
    d_desc_free(s);

    return ( (pass == total) &&
             (apart == 0u) ) ? 0 : 1;
}
