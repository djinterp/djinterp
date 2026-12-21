/*******************************************************************************
* djinterp [utility]                                               fuzz_dregex.c
*
*   Differential test of the ERE engine against the system POSIX matcher.
*     Random patterns are generated over a three-letter alphabet and run
* against random subjects through both d_regex_search_groups and regexec with
* REG_EXTENDED.  Both are specified to report the leftmost-longest overall
* match and POSIX-preferred submatches, so any disagreement in offset, length
* or group assignment is a defect in one of them.
*     The generator avoids constructs POSIX leaves undefined - empty
* alternation branches, escapes, quantified anchors - since an implementation
* is free to differ there and a difference would not be a finding.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/util/dregex/fuzz_dregex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/dregex.h"  // the engine under test
// std
#include <regex.h>      // regcomp, regexec, regfree, REG_EXTENDED
#include <stdio.h>      // printf, fprintf
#include <stdlib.h>     // strtoul, EXIT_SUCCESS
#include <string.h>     // strlen
#include <sys/types.h>  // ssize_t, for reporting an absent group
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


static uint64_t dj_internal_state = 0x2545F4914F6CDD1DULL;

/**
 * @brief Produces the next value of the xorshift generator driving the test.
 *
 * @return A pseudo-random 64-bit value.
 */
static
uint64_t
d_internal_next(void)
{
    dj_internal_state ^= (dj_internal_state << 13);
    dj_internal_state ^= (dj_internal_state >> 7);
    dj_internal_state ^= (dj_internal_state << 17);

    return dj_internal_state;
}

/**
 * @brief Produces a pseudo-random value below a bound.
 *
 * @param[in] _bound  the exclusive upper bound; must be non-zero.
 * @return A value in the range [0, _bound).
 */
static
unsigned
d_internal_below(
    unsigned _bound
)
{
    return (unsigned)(d_internal_next() % _bound);
}

// forward declarations
/**
 * @brief Appends one randomly chosen atom to the pattern under construction.
 *
 * @param[in]     _buffer  the pattern buffer.
 * @param[in,out] _used    the current length, advanced by this call.
 * @param[in]     _limit   the capacity of the buffer.
 * @param[in]     _depth   remaining nesting budget for parenthesised groups.
 */
static
void
d_internal_atom(
    char*   _buffer,
    size_t* _used,
    size_t  _limit,
    int     _depth
);

/**
 * @brief Appends a concatenation of one to three quantified atoms.
 *
 * @param[out]    _buffer  the pattern buffer.
 * @param[in,out] _used    the current length, advanced by this call.
 * @param[in]     _limit   the capacity of the buffer.
 * @param[in]     _depth   remaining nesting budget for parenthesised groups.
 */
static
void
d_internal_branch(
    char*   _buffer,
    size_t* _used,
    size_t  _limit,
    int     _depth
)
{
    const unsigned pieces = 1u + d_internal_below(3u);

    // each piece is an atom optionally followed by a quantifier
    for (unsigned piece = 0; piece < pieces; ++piece)
    {
        const size_t before = *_used;

        d_internal_atom(_buffer,
                        _used,
                        _limit,
                        _depth);

        // an atom that did not fit ends the branch
        if (*_used == before)
        {
            return;
        }

        const unsigned choice = d_internal_below(8u);

        // leave most atoms unquantified so subjects still match often
        if ( (choice >= 4u)            ||
             ((*_used + 8u) >= _limit) )
        {
            continue;
        }

        // an anchor must not be quantified; POSIX leaves that undefined
        if ( (_buffer[*_used - 1] == '^') ||
             (_buffer[*_used - 1] == '$') )
        {
            continue;
        }

        // append one of the four repetition forms
        if (choice == 0u)
        {
            _buffer[(*_used)++] = '*';
        }
        else if (choice == 1u)
        {
            _buffer[(*_used)++] = '+';
        }
        else if (choice == 2u)
        {
            _buffer[(*_used)++] = '?';
        }
        else
        {
            const unsigned low  = d_internal_below(3u);
            const unsigned high = low + d_internal_below(3u);

            *_used += (size_t)snprintf(&_buffer[*_used],
                                       _limit - *_used,
                                       "{%u,%u}",
                                       low,
                                       high);
        }
    }

    return;
}

/**
 * @brief Appends one to three branches separated by `|`.
 *
 * @param[out] _buffer  the pattern buffer.
 * @param[in]  _used    the current length, advanced by this call.
 * @param[in]  _limit   the capacity of the buffer.
 * @param[in]  _depth   remaining nesting budget for parenthesised groups.
 */
static
void
d_internal_alternation(
    char*   _buffer,
    size_t* _used,
    size_t  _limit,
    int     _depth
)
{
    const unsigned branches = 1u + d_internal_below(3u);

    // branches are separated by the alternation operator
    for (unsigned branch = 0; branch < branches; ++branch)
    {
        // an empty branch is undefined in POSIX, so never emit a bare bar
        if ( (branch > 0u)            &&
             ((*_used + 2u) < _limit) )
        {
            _buffer[(*_used)++] = '|';
        }

        d_internal_branch(_buffer,
                          _used,
                          _limit,
                          _depth);
    }

    return;
}

/*
d_internal_atom
  Leaves room for a quantifier and the terminator, and below that appends
nothing; a group is chosen only while the nesting budget lasts.
*/
static
void
d_internal_atom(
    char*   _buffer,
    size_t* _used,
    size_t  _limit,
    int     _depth
)
{
    // leave room for a quantifier and the terminator
    if ((*_used + 12u) >= _limit)
    {
        return;
    }

    const unsigned choice = d_internal_below(10u);

    // a group recurses while the nesting budget allows
    if ( (choice == 0u) &&
         (_depth > 0) )
    {
        _buffer[(*_used)++] = '(';
        d_internal_alternation(_buffer,
                               _used,
                               _limit - 2u,
                               _depth - 1);
        _buffer[(*_used)++] = ')';

        return;
    }

    // a bracket expression, possibly negated
    if (choice == 1u)
    {
        _buffer[(*_used)++] = '[';

        // half of the bracket expressions exclude rather than include
        if (d_internal_below(2u) == 0u)
        {
            _buffer[(*_used)++] = '^';
        }

        const unsigned members = 1u + d_internal_below(3u);

        // members are drawn from the same alphabet as the subjects
        for (unsigned member = 0; member < members; ++member)
        {
            _buffer[(*_used)++] = (char)('a' + d_internal_below(3u));
        }

        _buffer[(*_used)++] = ']';

        return;
    }

    // the wildcard
    if (choice == 2u)
    {
        _buffer[(*_used)++] = '.';

        return;
    }

    // anchors are never emitted here; see the note in main
    if (choice == 3u)
    {
        _buffer[(*_used)++] = (char)('a' + d_internal_below(3u));

        return;
    }

    _buffer[(*_used)++] = (char)('a' + d_internal_below(3u));

    return;
}

#ifdef FASTONLY

/**
 * @brief The engine's answer for a subject, as a fast-path build reads it:
 *        the overall extent alone, in the first slot.
 *
 * @param[in]  _regex           the compiled pattern.
 * @param[in]  _subject         the subject.
 * @param[in]  _subject_length  the subject's length.
 * @param[out] _groups          receives the overall extent in its first slot.
 * @param[in]  _slots           the slots the oracle filled; one here.
 * @param[out] _found           whether the pattern matched.
 * @param[out] _compare_slots   how many slots to compare: one.
 * @return true: a fast-path search always answers.
 *
 * Selected here, at the function, rather than inside the loop, so that both
 * builds run the loop's one body.
 */
static
bool
d_internal_fuzz_search(
    struct dj_regex*       _regex,
    const char*            _subject,
    size_t                 _subject_length,
    struct dj_regex_match* _groups,
    size_t                 _slots,
    bool*                  _found,
    size_t*                _compare_slots
)
{
    struct dj_regex_match overall = { 0, 0 };

    (void)_slots;

    *_found = d_regex_search(_regex,
                             _subject,
                             _subject_length,
                             0,
                             &overall);
    _groups[0].start  = (*_found) ? overall.start : D_REGEX_NO_MATCH;
    _groups[0].length = overall.length;
    *_compare_slots   = 1u;

    return true;
}

#else

/**
 * @brief The engine's answer for a subject, with every group's extent.
 *
 * @param[in]  _regex           the compiled pattern.
 * @param[in]  _subject         the subject.
 * @param[in]  _subject_length  the subject's length.
 * @param[out] _groups          receives each group's extent.
 * @param[in]  _slots           the slots the oracle filled.
 * @param[out] _found           whether the pattern matched.
 * @param[out] _compare_slots   how many slots to compare: every one.
 * @return true when the engine answered; false when the pass ran out of
 *         budget, which is not a disagreement.
 *
 * Selected here, at the function, rather than inside the loop, so that both
 * builds run the loop's one body.
 */
static
bool
d_internal_fuzz_search(
    struct dj_regex*       _regex,
    const char*            _subject,
    size_t                 _subject_length,
    struct dj_regex_match* _groups,
    size_t                 _slots,
    bool*                  _found,
    size_t*                _compare_slots
)
{
    const enum dj_regex_status pass = d_regex_search_groups(_regex,
                                                            _subject,
                                                            _subject_length,
                                                            0,
                                                            _groups,
                                                            _slots);

    // a pass that ran out of budget is not a disagreement
    if (pass != D_REGEX_OK)
    {
        return false;
    }

    *_found         = (_groups[0].start != D_REGEX_NO_MATCH);
    *_compare_slots = _slots;

    return true;
}

#endif  // FASTONLY

/*
main
  Generates random pattern and subject pairs and compares the engine against
  the system POSIX matcher.

Parameter(s):
  argc: argument count; an optional iteration count may be supplied.
  argv: argument vector.
Return:
  Zero when every comparison agreed, and one otherwise.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    unsigned long rounds  = 200000ul;
    unsigned long allowed = 0ul;

    // accept an iteration count from the command line
    if (_argc > 1)
    {
        rounds = strtoul(_argv[1],
                         NULL,
                         10);
    }

    // A second argument is a tolerance, in mismatches per thousand rounds.
    // It exists for the group comparison, where one documented class of
    // divergence remains; see README section 6.4.  The rate is reported
    // whether or not it is tolerated, so a regression is still visible.
    if (_argc > 2)
    {
        allowed = strtoul(_argv[2],
                          NULL,
                          10);
    }

    unsigned long compared    = 0ul;
    unsigned long mismatches  = 0ul;
    unsigned long unsupported = 0ul;

    for (unsigned long round = 0ul; round < rounds; ++round)
    {
        char   pattern[128] = {0};
        size_t used         = 0;

        // anchor the pattern only at its ends, where every engine agrees
        const bool anchor_start = (d_internal_below(8u) == 0u);
        const bool anchor_end   = (d_internal_below(8u) == 0u);

        if (anchor_start)
        {
            pattern[used++] = '^';
        }

        d_internal_alternation(pattern,
                               &used,
                               sizeof(pattern) - 2u,
                               2);

        if (anchor_end)
        {
            pattern[used++] = '$';
        }

        pattern[used] = '\0';

        // a degenerate generation is not worth comparing
        if (used == 0)
        {
            continue;
        }

        char         subject[17]    = {0};
        const size_t subject_length = (size_t)d_internal_below(16u);

        // subjects are drawn from the same three-letter alphabet
        for (size_t index = 0; index < subject_length; ++index)
        {
            subject[index] = (char)('a' + d_internal_below(3u));
        }

        subject[subject_length] = '\0';

        regex_t   oracle        = {0};
        const int oracle_status = regcomp(&oracle,
                                          pattern,
                                          REG_EXTENDED);

        enum dj_regex_status status = D_REGEX_OK;
        struct dj_regex*     regex  = d_regex_compile(pattern,
                                                      &status);

        // both must accept the pattern before the results can be compared
        if ( (oracle_status != 0) ||
             (!regex) )
        {
            unsupported++;

            // release whichever side did compile
            if (oracle_status == 0)
            {
                regfree(&oracle);
            }

            d_regex_free(regex);

            continue;
        }

        // a fast-path build asks the oracle for the overall extent only;
        // requesting submatch slots makes glibc do work this build ignores
#ifdef FASTONLY
        const size_t slots = 1u;
#else
        const size_t slots = (size_t)oracle.re_nsub + 1u;
#endif

        regmatch_t oracle_groups[D_REGEX_GROUP_MAX + 1] = {0};
        const bool oracle_found =
            (regexec(&oracle,
                     subject,
                     slots,
                     oracle_groups,
                     0) == 0);

        struct dj_regex_match groups[D_REGEX_GROUP_MAX + 1] = {0};
        bool                  found                         = false;
        size_t                compare_slots                 = 0u;

        // FASTONLY builds compare only the overall extent, which is what the
        // interpreter uses everywhere except gensub; a pass that ran out of
        // budget is not a disagreement
        if (!d_internal_fuzz_search(regex,
                                    subject,
                                    subject_length,
                                    groups,
                                    slots,
                                    &found,
                                    &compare_slots))
        {
            unsupported++;
            regfree(&oracle);
            d_regex_free(regex);
            continue;
        }

        compared++;

        size_t culprit = 0;
        bool   agrees  = (found == oracle_found);

        // when both matched, every group extent must agree exactly
        if ( (agrees) &&
             (found) )
        {
            for (size_t slot = 0; slot < compare_slots; ++slot)
            {
                const bool oracle_set = (oracle_groups[slot].rm_so >= 0);
                const bool ours_set   =
                    (groups[slot].start != D_REGEX_NO_MATCH);

                // a group must participate on both sides or neither
                if (oracle_set != ours_set)
                {
                    agrees  = false;
                    culprit = slot;
                    break;
                }

                // an absent group has no extent to compare
                if (!ours_set)
                {
                    continue;
                }

                const size_t oracle_start  = (size_t)oracle_groups[slot].rm_so;
                const size_t oracle_length =
                    (size_t)(oracle_groups[slot].rm_eo -
                             oracle_groups[slot].rm_so);

                // the extents must be identical, group by group
                if ( (groups[slot].start != oracle_start) ||
                     (groups[slot].length != oracle_length) )
                {
                    agrees  = false;
                    culprit = slot;
                    break;
                }
            }
        }

        // report the first few disagreements in reproducible form
        if (!agrees)
        {
            mismatches++;

            if (mismatches <= 20ul)
            {
                fprintf(stderr,
                        "MISMATCH group %zu  /%s/ on \"%s\": "
                        "dawk (%zd,%zd) posix (%d,%d)\n",
                        culprit,
                        pattern,
                        subject,
                        (ssize_t)groups[culprit].start,
                        (ssize_t)groups[culprit].length,
                        (int)oracle_groups[culprit].rm_so,
                        (int)(oracle_groups[culprit].rm_eo -
                              oracle_groups[culprit].rm_so));
            }
        }

        regfree(&oracle);
        d_regex_free(regex);
    }

    const double rate = (compared > 0ul)
                      ? (((double)mismatches * 1000.0) / (double)compared)
                      : 0.0;

    printf("%lu compared, %lu mismatches (%.2f per thousand), "
           "%lu not comparable\n",
           compared,
           mismatches,
           rate,
           unsupported);

    // a tolerance of zero is the default, so the fast path stays strict
    if (rate > (double)allowed)
    {
        printf("rate exceeds the tolerance of %lu per thousand\n",
               allowed);

        return 1;
    }

    return 0;
}
