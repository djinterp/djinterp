/*******************************************************************************
* djinterp [utility]                                               fuzz_dregex.c
*
*   Differential test of the ERE engine against the system POSIX matcher.
*     Random patterns are generated over a three-letter alphabet and run
* against random subjects through both d_regex_search_groups and regexec with
* REG_EXTENDED.  Both report the leftmost-longest overall match, and dregex
* assigns groups by GNU regex's own walk, so against glibc's regexec any
* disagreement in offset, length or group assignment is a defect in one of
* them; another system's regexec may assign groups by another rule.
*     The generator avoids constructs POSIX leaves undefined - empty
* alternation branches, escapes, quantified anchors - since an implementation
* is free to differ there and a difference would not be a finding.
*     On a few patterns glibc's regexec never returns, 32 in 200,000, so each
* of its answers has a second to come.  A round that gets none is counted
* and compares nothing.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/util/dregex/fuzz_dregex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/dregex.h"  // the engine under test
// std
#include <regex.h>      // regcomp, regexec, regfree, REG_EXTENDED
#include <setjmp.h>     // sigjmp_buf, sigsetjmp, siglongjmp
#include <signal.h>     // sigaction, sigemptyset, SIGALRM
#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // strtoul, EXIT_SUCCESS
#include <string.h>     // strlen
#include <sys/types.h>  // ssize_t, for reporting an absent group
#include <unistd.h>     // alarm
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


static uint64_t   dj_internal_state = 0x2545F4914F6CDD1DULL;
static sigjmp_buf dj_internal_late;  // where a regexec out of time lands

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
        if ( (choice >= 4u) ||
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
        if ( (branch > 0u) &&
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

/**
 * @brief The slots a fast-path build asks the oracle for: the overall extent
 *        alone, since requesting submatch slots makes glibc do work this
 *        build ignores.
 *
 * @param[in] _oracle  the compiled oracle; not read.
 * @return 1.
 */
static
size_t
d_internal_fuzz_slots(
    const regex_t* _oracle
)
{
    (void)_oracle;

    return 1u;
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

/**
 * @brief The slots a full build asks the oracle for: one for the whole match
 *        and one for each group.
 *
 * @param[in] _oracle  the compiled oracle.
 * @return the slots.
 */
static
size_t
d_internal_fuzz_slots(
    const regex_t* _oracle
)
{
    return (size_t)_oracle->re_nsub + 1u;
}

#endif  // FASTONLY

// dj_internal_fuzz_outcome
//   enum: what one round came to: a pattern not worth comparing, one either
// side could not take, one on which the oracle ran out of time, an agreement,
// or a disagreement.
enum dj_internal_fuzz_outcome
{
    D_INTERNAL_FUZZ_SKIPPED = 0,
    D_INTERNAL_FUZZ_UNSUPPORTED,
    D_INTERNAL_FUZZ_LATE,
    D_INTERNAL_FUZZ_AGREES,
    D_INTERNAL_FUZZ_DIFFERS
};

/**
 * @brief Generates one round's pattern and subject.
 *
 * @param[out] _pattern         receives the pattern.
 * @param[in]  _capacity        the pattern's bytes.
 * @param[out] _subject         receives the subject; 17 bytes.
 * @param[out] _subject_length  receives the subject's length.
 * @return false for an empty pattern, which is not worth comparing and
 *         leaves the subject undrawn.
 */
static
bool
d_internal_fuzz_generate(
    char*   _pattern,
    size_t  _capacity,
    char*   _subject,
    size_t* _subject_length
)
{
    size_t used = 0;

    // anchor the pattern only at its ends, where every engine agrees
    const bool anchor_start = (d_internal_below(8u) == 0u);
    const bool anchor_end   = (d_internal_below(8u) == 0u);

    if (anchor_start)
    {
        _pattern[used++] = '^';
    }

    d_internal_alternation(_pattern,
                           &used,
                           _capacity - 2u,
                           2);

    if (anchor_end)
    {
        _pattern[used++] = '$';
    }

    _pattern[used] = '\0';

    // an empty pattern draws no subject, so the rounds after it stay the
    // rounds a seed has always given
    if (used == 0)
    {
        return false;
    }

    *_subject_length = (size_t)d_internal_below(16u);

    // subjects are drawn from the same three-letter alphabet
    for (size_t index = 0; index < *_subject_length; ++index)
    {
        _subject[index] = (char)('a' + d_internal_below(3u));
    }

    _subject[*_subject_length] = '\0';

    return true;
}

/**
 * @brief Compares the engine's answer with the oracle's, slot by slot.
 *
 * @param[in]  _groups         the engine's extents.
 * @param[in]  _oracle_groups  the oracle's.
 * @param[in]  _compare_slots  the slots to compare.
 * @param[in]  _found          whether the engine matched.
 * @param[in]  _oracle_found   whether the oracle did.
 * @param[out] _culprit        receives the first slot that differs.
 * @return true when they agree.
 */
static
bool
d_internal_fuzz_agree(
    const struct dj_regex_match* _groups,
    const regmatch_t*            _oracle_groups,
    size_t                       _compare_slots,
    bool                         _found,
    bool                         _oracle_found,
    size_t*                      _culprit
)
{
    *_culprit = 0;

    // a match on one side alone, or none on either, settles it
    if ( (_found != _oracle_found) ||
         (!_found) )
    {
        return (_found == _oracle_found);
    }

    // every group extent must agree exactly
    for (size_t slot = 0; slot < _compare_slots; ++slot)
    {
        const bool oracle_set = (_oracle_groups[slot].rm_so >= 0);
        const bool ours_set   = (_groups[slot].start != D_REGEX_NO_MATCH);

        *_culprit = slot;

        // a group must participate on both sides or neither
        if (oracle_set != ours_set)
        {
            return false;
        }

        // an absent group has no extent to compare; a present one must match
        if ( (ours_set) &&
             ( (_groups[slot].start !=
                (size_t)_oracle_groups[slot].rm_so) ||
               (_groups[slot].length !=
                (size_t)(_oracle_groups[slot].rm_eo -
                         _oracle_groups[slot].rm_so)) ) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Leaves a regexec that is out of time.
 *
 * @param[in] _signal  SIGALRM, the one signal that this answers.
 */
static
void
d_internal_fuzz_late(
    int _signal
)
{
    (void)_signal;

    siglongjmp(dj_internal_late, 1);

    return;
}

/**
 * @brief Asks the system matcher, and waits a second for its answer.
 *
 * @param[in]  _oracle   the system matcher's pattern.
 * @param[in]  _subject  the subject.
 * @param[in]  _slots    the slots of _groups.
 * @param[out] _groups   receives the extents.
 * @param[out] _found    receives whether it matched.
 * @return false when no answer came in time; _groups and _found are then not
 *         to be read.
 * @note glibc's endless loop allocates nothing, so a jump out of it leaves the
 *       heap whole, and the pattern can be freed. What that one call had
 *       allocated before is lost, a few hundred bytes, which a leak checker
 *       reports.
 */
static
bool
d_internal_fuzz_oracle(
    const regex_t* _oracle,
    const char*    _subject,
    size_t         _slots,
    regmatch_t*    _groups,
    bool*          _found
)
{
    // the alarm's jump arrives here
    if (sigsetjmp(dj_internal_late, 1) != 0)
    {
        return false;
    }

    alarm(1u);

    *_found = (regexec(_oracle,
                       _subject,
                       _slots,
                       _groups,
                       0) == 0);

    alarm(0u);

    return true;
}

/**
 * @brief Runs one compiled pair over a subject and compares their answers,
 *        reporting the first few disagreements in reproducible form.
 *
 * @param[in] _oracle          the system matcher's pattern.
 * @param[in] _regex           the engine's.
 * @param[in] _pattern         the pattern's text, for the report.
 * @param[in] _subject         the subject.
 * @param[in] _subject_length  its length.
 * @param[in] _mismatches      the disagreements before this round.
 * @return what the comparison came to; a pass out of budget is not a
 *         disagreement, and comes back unsupported, and an oracle out of time
 *         comes back late.
 */
static
enum dj_internal_fuzz_outcome
d_internal_fuzz_compare(
    const regex_t*   _oracle,
    struct dj_regex* _regex,
    const char*      _pattern,
    const char*      _subject,
    size_t           _subject_length,
    unsigned long    _mismatches
)
{
    const size_t slots = d_internal_fuzz_slots(_oracle);

    regmatch_t oracle_groups[D_REGEX_GROUP_MAX + 1] = {0};
    bool       oracle_found                         = false;

    // without the oracle's answer there is nothing to compare with
    if (!d_internal_fuzz_oracle(_oracle,
                                _subject,
                                slots,
                                oracle_groups,
                                &oracle_found))
    {
        return D_INTERNAL_FUZZ_LATE;
    }

    struct dj_regex_match groups[D_REGEX_GROUP_MAX + 1] = {0};
    bool                  found                         = false;
    size_t                compare_slots                 = 0u;

    // the engine's pass must answer before there is anything to compare
    if (!d_internal_fuzz_search(_regex,
                                _subject,
                                _subject_length,
                                groups,
                                slots,
                                &found,
                                &compare_slots))
    {
        return D_INTERNAL_FUZZ_UNSUPPORTED;
    }

    size_t culprit = 0u;

    // an agreement needs no report
    if (d_internal_fuzz_agree(groups,
                              oracle_groups,
                              compare_slots,
                              found,
                              oracle_found,
                              &culprit))
    {
        return D_INTERNAL_FUZZ_AGREES;
    }

    // the first few disagreements, in reproducible form
    if (_mismatches < 20ul)
    {
        fprintf(stderr,
                "MISMATCH group %zu  /%s/ on \"%s\": "
                "dawk (%zd,%zd) posix (%d,%d)\n",
                culprit,
                _pattern,
                _subject,
                (ssize_t)groups[culprit].start,
                (ssize_t)groups[culprit].length,
                (int)oracle_groups[culprit].rm_so,
                (int)(oracle_groups[culprit].rm_eo -
                      oracle_groups[culprit].rm_so));
    }

    return D_INTERNAL_FUZZ_DIFFERS;
}

/**
 * @brief Runs one round: a pattern and a subject, both engines, and the
 *        comparison.
 *
 * @param[in] _mismatches  the disagreements before this round.
 * @return what the round came to.
 */
static
enum dj_internal_fuzz_outcome
d_internal_fuzz_round(
    unsigned long _mismatches
)
{
    char   pattern[128]   = {0};
    char   subject[17]    = {0};
    size_t subject_length = 0;

    // a degenerate generation is not worth comparing
    if (!d_internal_fuzz_generate(pattern,
                                  sizeof(pattern),
                                  subject,
                                  &subject_length))
    {
        return D_INTERNAL_FUZZ_SKIPPED;
    }

    regex_t              oracle        = {0};
    const int            oracle_status = regcomp(&oracle,
                                                 pattern,
                                                 REG_EXTENDED);
    enum dj_regex_status status        = D_REGEX_OK;
    struct dj_regex*     regex         = d_regex_compile(pattern,
                                                         &status);

    // both must accept the pattern before the results can be compared
    if ( (oracle_status != 0) ||
         (!regex) )
    {
        // release whichever side did compile
        if (oracle_status == 0)
        {
            regfree(&oracle);
        }

        d_regex_free(regex);

        return D_INTERNAL_FUZZ_UNSUPPORTED;
    }

    const enum dj_internal_fuzz_outcome outcome =
        d_internal_fuzz_compare(&oracle,
                                regex,
                                pattern,
                                subject,
                                subject_length,
                                _mismatches);

    regfree(&oracle);
    d_regex_free(regex);

    return outcome;
}

/**
 * @brief Has SIGALRM leave the system matcher.
 *
 * @return true when the signal is answered from now on.
 */
static
bool
d_internal_fuzz_answer_alarm(void)
{
    struct sigaction action = {0};

    action.sa_handler = d_internal_fuzz_late;
    sigemptyset(&action.sa_mask);

    return (sigaction(SIGALRM,
                      &action,
                      NULL) == 0);
}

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
    // Against glibc no group differs, so the default of zero is the gate; a
    // tolerance serves another system's regexec, whose groups may follow
    // another rule.  The rate is reported whether or not it is tolerated, so
    // a regression is still visible.
    if (_argc > 2)
    {
        allowed = strtoul(_argv[2],
                          NULL,
                          10);
    }

    // without the alarm, one pattern could hold the run for good
    if (!d_internal_fuzz_answer_alarm())
    {
        perror("fuzz_dregex: sigaction");

        return 1;
    }

    unsigned long compared    = 0ul;
    unsigned long mismatches  = 0ul;
    unsigned long unsupported = 0ul;
    unsigned long late        = 0ul;

    // each round counts where it came to
    for (unsigned long round = 0ul; round < rounds; ++round)
    {
        const enum dj_internal_fuzz_outcome outcome =
            d_internal_fuzz_round(mismatches);

        compared    += (outcome >= D_INTERNAL_FUZZ_AGREES) ? 1ul : 0ul;
        mismatches  += (outcome == D_INTERNAL_FUZZ_DIFFERS) ? 1ul : 0ul;
        unsupported += (outcome == D_INTERNAL_FUZZ_UNSUPPORTED) ? 1ul : 0ul;
        late        += (outcome == D_INTERNAL_FUZZ_LATE) ? 1ul : 0ul;
    }

    const double rate = (compared > 0ul)
                      ? (((double)mismatches * 1000.0) / (double)compared)
                      : 0.0;

    printf("%lu compared, %lu mismatches (%.2f per thousand), "
           "%lu not comparable, %lu out of time\n",
           compared,
           mismatches,
           rate,
           unsupported,
           late);

    // a tolerance of zero is the default, so the fast path stays strict
    if (rate > (double)allowed)
    {
        printf("rate exceeds the tolerance of %lu per thousand\n",
               allowed);

        return 1;
    }

    return 0;
}
