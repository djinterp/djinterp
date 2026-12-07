/*******************************************************************************
* djinterp [c][desc]                                                    corpus.c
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
*   usage:   corpus [--stack] [--terms] [--uses FILE] [--oracle] < corpus.txt
*
*
* path:      /tests/djinterp/c/desc/probe/corpus.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.06
*******************************************************************************/
// std
#include <ctype.h>  // isspace, tolower
#include <stdio.h>  // fprintf, snprintf, fgets, fopen
#include <string.h>  // strlen, strcmp, memcpy, strchr
// djinterp
#include "djinterp/c/desc/desc_session.h"  // sessions, receivers
#include "djinterp/c/desc/desc_en.h"  // English
#include "djinterp/c/container/stack/min_stack_desc.h"  // the stack

/* a sentence, its first letter lower case and its last mark gone */
static void
bare(const char* _in, char* _out, size_t _cap)
{
    size_t n;

    snprintf(_out, _cap, "%s", _in);
    n = strlen(_out);
    while (n && isspace((unsigned char)_out[n - 1])) _out[--n] = '\0';
    if (n && strchr(".?!", _out[n - 1])) _out[--n] = '\0';
    if (_out[0]) _out[0] = (char)tolower((unsigned char)_out[0]);
}

/* a reading's cost, by which readings are ranked: its penalty and the
   filler words it left out (DS6 A) */
#define COST(_r) ((unsigned)(_r).penalty + (_r).left_out)

/* the meanings a report holds at its best cost and first rank, told apart
   by text */
static unsigned
meanings(struct dj_desc* _s, const struct dj_desc_report* _r,
         char _first[2048])
{
    char     seen[8][2048];
    unsigned n = 0, i, k;

    for (i = 0; i < _r->count; ++i)
    {
        if ( (COST(_r->readings[i]) != COST(_r->readings[0])) ||
             (_r->readings[i].rank != 0u) ) break;
        (void)d_desc_term_write(_s, _r->readings[i].meaning,
                                seen[n < 8 ? n : 7],
                                sizeof(seen[0]));
        for (k = 0; k < n && strcmp(seen[k], seen[n < 8 ? n : 7]) != 0; ++k) {}
        if (k == n && n < 8) ++n;
    }
    if (n) memcpy(_first, seen[0], sizeof(seen[0]));
    return n;
}

/* what a reader read a sentence to, for --oracle: its status; its
   readings' meanings in order; their penalties and ranks; the first one's
   parts; and, where nothing reads, the message and where it stopped */
struct look
{
    int      status;
    unsigned stop;
    char     meanings[4096];
    char     ranks[512];
    char     parts[2048];
    char     message[600];
};

static void
look_at(struct dj_desc* _s, unsigned _reader, const char* _text,
        struct look* _out)
{
    struct dj_desc_report r;
    char                  one[2048];
    size_t                at = 0, rk = 0, pt = 0;
    unsigned              k;

    memset(_out, 0, sizeof(*_out));
    (void)d_desc_set_reader(_s, _reader);
    _out->status = d_desc_read(_s, _text, strlen(_text), &r);
    (void)d_desc_set_reader(_s, D_DESC_READER_GLR);
    for (k = 0; k < r.count; ++k)
    {
        (void)d_desc_term_write(_s, r.readings[k].meaning, one, sizeof one);
        at += (size_t)snprintf(_out->meanings + at,
                               (at < sizeof(_out->meanings))
                                   ? sizeof(_out->meanings) - at : 0u,
                               "%s%s", k ? " | " : "", one);
        rk += (size_t)snprintf(_out->ranks + rk,
                               (rk < sizeof(_out->ranks))
                                   ? sizeof(_out->ranks) - rk : 0u,
                               " %u/%u", r.readings[k].penalty,
                               r.readings[k].rank);
    }
    for (k = 0; (r.count != 0u) && (k < r.readings[0].part_count); ++k)
        pt += (size_t)snprintf(_out->parts + pt,
                               (pt < sizeof(_out->parts))
                                   ? sizeof(_out->parts) - pt : 0u,
                               " %s[%u,%u)^%u",
                               d_desc_symbol_text(_s,
                                                  r.readings[0].parts[k].name),
                               r.readings[0].parts[k].start,
                               r.readings[0].parts[k].end,
                               r.readings[0].parts[k].parent);
    if (r.count == 0u)
    {
        snprintf(_out->message, sizeof _out->message, "%s", r.message);
        _out->stop = (unsigned)r.stop;
    }
}

/* --oracle: a sentence read by step 5's parser and by the chart reader;
   returns 1 when they read it to the same meanings, in order */
struct tally
{
    unsigned same, ranks, parts, unread, stops, messages;
};

static int
oracle(struct dj_desc* _s, const char* _text, struct tally* _t)
{
    static struct look parser, chart;
    int alike;

    look_at(_s, D_DESC_READER_GLR, _text, &parser);
    look_at(_s, D_DESC_READER_CHART, _text, &chart);
    alike = (parser.status == chart.status) &&
            (strcmp(parser.meanings, chart.meanings) == 0);
    _t->same     += alike ? 1u : 0u;
    _t->ranks    += (alike && !strcmp(parser.ranks, chart.ranks)) ? 1u : 0u;
    _t->parts    += (alike && !strcmp(parser.parts, chart.parts)) ? 1u : 0u;
    _t->unread   += (chart.status != D_DESC_OK) ? 1u : 0u;
    _t->stops    += ( (chart.status != D_DESC_OK) &&
                      (parser.stop == chart.stop) ) ? 1u : 0u;
    _t->messages += ( (chart.status != D_DESC_OK) &&
                      !strcmp(parser.message, chart.message) ) ? 1u : 0u;
    if (!alike)
        printf("ORACLE  %s\n        parser %d: %s\n        chart  %d: %s\n",
               _text, parser.status, parser.meanings, chart.status,
               chart.meanings);
    return alike;
}

int
main(int argc, char** argv)
{
    struct dj_desc*             s = d_desc_new(&d_desc_en);
    struct dj_min_stack_desc*   stack = NULL;
    struct dj_desc_report       report;
    char  line[1024], text[1024], want[1024], said[1024], a[1024], b[1024];
    char  term[2048], again[2048];
    int   terms = 0, check = 0, i;
    FILE* uses = NULL;
    unsigned total = 0, pass = 0, n, apart = 0;
    unsigned parted[D_DESC_TIE_RULE_COUNT] = { 0 };
    struct tally alike;

    memset(&alike, 0, sizeof alike);

    for (i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--stack") == 0) stack = d_min_stack_desc_new(s);
        if (strcmp(argv[i], "--terms") == 0) terms = 1;
        if ((strcmp(argv[i], "--uses") == 0) && (i + 1 < argc))
            uses = fopen(argv[++i], "w");
        if (strcmp(argv[i], "--oracle") == 0) check = 1;
    }

    while (fgets(line, sizeof(line), stdin))
    {
        char* arrow;
        size_t len = strlen(line);

        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = 0;
        if (len == 0) continue;
        if (line[0] == '#')
        {
            if (line[1] == '#') printf("\n%s\n", line);
            continue;
        }

        if (check)
        {
            arrow = strstr(line, " => ");
            snprintf(text, sizeof text, "%.*s",
                     arrow ? (int)(arrow - line) : (int)len, line);
            apart += oracle(s, (text[0] && strchr("x~", text[0]) &&
                                text[1] == ' ') ? text + 2 : text,
                            &alike) ? 0u : 1u;
        }

        if (line[0] == 'x' && line[1] == ' ')
        {
            snprintf(text, sizeof text, "%s", line + 2);
            ++total;
            if ((d_desc_read(s, text, strlen(text), &report) != D_DESC_OK &&
                 report.count == 0) || report.readings[0].penalty > 0)
            {
                ++pass;
                printf("ok-x    %s\n", text);
            }
            else
            {
                (void)d_desc_term_write(s, report.readings[0].meaning,
                                        again, sizeof again);
                printf("READS   %s\n        %s\n", text, again);
            }
            continue;
        }

        if (line[0] == '~' && line[1] == ' ')
        {
            unsigned k;
            snprintf(text, sizeof text, "%s", line + 2);
            ++total;
            if (d_desc_read(s, text, strlen(text), &report) != D_DESC_OK &&
                report.count == 0) n = 0;
            else n = meanings(s, &report, term);
            if (n >= 2) { ++pass; printf("ok~%u   %s\n", n, text); }
            else printf("NOTAMBIG %s\n", text);
            if (terms) for (k = 0; k < report.count; ++k)
            {
                (void)d_desc_term_write(s, report.readings[k].meaning,
                                        again, sizeof again);
                printf("        [%u/%u %s] %s\n", report.readings[k].penalty,
                       report.readings[k].rank,
                       d_desc_symbol_text(s, report.readings[k].name), again);
            }
            continue;
        }

        arrow = strstr(line, " => ");
        if (arrow) { *arrow = 0; snprintf(want, sizeof want, "%s", arrow + 4); }
        else snprintf(want, sizeof want, "%s", line);
        snprintf(text, sizeof text, "%s", line);
        ++total;

        if (d_desc_read(s, text, strlen(text), &report) != D_DESC_OK &&
            report.count == 0)
        {
            printf("NOREAD  %s\n        %s\n", text, report.message);
            continue;
        }

        n = meanings(s, &report, term);
        if ( (n == 1) && (report.tied != 0u) )
            ++parted[report.parted < D_DESC_TIE_RULE_COUNT ? report.parted
                                                           : 0];
        if (n != 1)
        {
            unsigned k;
            printf("AMBIG%u  %s\n", n, text);
            for (k = 0; k < report.count; ++k)
            {
                (void)d_desc_term_write(s, report.readings[k].meaning,
                                        again, sizeof again);
                printf("        [%u/%u %s] %s\n", report.readings[k].penalty,
                       report.readings[k].rank,
                       d_desc_symbol_text(s, report.readings[k].name), again);
            }
            continue;
        }

        {
            struct dj_desc_evidence seen = report.seen;
            unsigned k;

            (void)d_desc_say(s, report.readings[0].meaning, NULL, said,
                             sizeof said);
            if (uses) for (k = 0; k < seen.used; ++k)
                fprintf(uses, "%s\t%s\n",
                        d_desc_symbol_text(s, seen.names[k]), text);
        }
        bare(said, a, sizeof a);
        bare(want, b, sizeof b);

        /* the writing, read back */
        if (d_desc_read(s, said, strlen(said), &report) == D_DESC_OK ||
            report.count != 0)
        {
            (void)meanings(s, &report, again);
        }
        else
        {
            again[0] = '\0';
        }

        if (strcmp(a, b) != 0)
            printf("WRITES  %s\n        as: %s\n", text, said);
        else if (strcmp(again, term) != 0)
            printf("DRIFTS  %s\n        %s\n        %s\n", text, term, again);
        else
        {
            ++pass;
            printf("ok      %s\n", text);
        }
        if (terms) printf("        %s\n", term);
    }

    printf("\n%u of %u sentences: one meaning, written back as they were, "
           "read back the same\n", pass, total);
    for (n = 1, i = 0; n < D_DESC_TIE_RULE_COUNT; ++n) i += (int)parted[n];
    printf("%d ties parted by the rules:", i);
    for (n = 1; n < D_DESC_TIE_RULE_COUNT; ++n)
        if (parted[n]) printf(" %s %u", d_desc_tie_name(n), parted[n]);
    printf("\n");
    if (check)
        printf("oracle: %u of %u sentences read alike by step 5's parser "
               "and the chart reader (status, meanings in order); of them %u "
               "with the same penalties and ranks, %u the same parts; of "
               "the %u the chart reader does not read, %u stop at the same "
               "token, and %u say the same of it\n", alike.same, total,
               alike.ranks, alike.parts, alike.unread, alike.stops,
               alike.messages);
    if (uses) fclose(uses);
    d_min_stack_desc_free(stack);
    d_desc_free(s);
    return ( (pass == total) && (apart == 0u) ) ? 0 : 1;
}
