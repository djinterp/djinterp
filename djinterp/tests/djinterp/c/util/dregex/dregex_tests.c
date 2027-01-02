/*******************************************************************************
* djinterp [utility]                                              dregex_tests.c
*
*   The suite of the POSIX ERE engine in dregex.h, in DTest's C face.
*     The cases that matter most are the leftmost-longest ones: a backtracking
* engine passes almost everything here except those, so they are grouped first
* and stated explicitly against the alternative a Perl-style engine would give.
* Each expectation is one check, named by its pattern and subject; a failure
* notes what the engine gave instead.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dregex/dregex_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./dregex_tests.h"  // corresponding header
// std
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdio.h>   // vsnprintf
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, strlen, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/util/dregex.h"  // the engine under test


//==============================================================================
// 1.  HARNESS
//==============================================================================

// dj_internal_suite
//   state: the suite every check goes to, set by the section.
static struct dj_test_suite* dj_internal_suite = NULL;

/**
 * @brief Records one check, named by a formatted description of what was
 *        expected.
 *
 * @param[in] _ok      whether the expectation held.
 * @param[in] _line    the line of the expectation.
 * @param[in] _format  the description, as printf formats it.
 * @return `_ok`.
 */
static
bool
d_tests_dregex_check(
    bool        _ok,
    int         _line,
    const char* _format,
    ...
)
{
    char    what[256] = {0};
    va_list args;  // filled before it is read

    va_start(args,
             _format);
    (void)vsnprintf(what,
                    sizeof(what),
                    _format,
                    args);
    va_end(args);

    return d_test_suite_check(dj_internal_suite,
                              _ok,
                              what,
                              __FILE__,
                              _line);
}

/**
 * @brief Opens a test.
 *
 * @param[in] _name  the test's name.
 */
static
void
d_tests_dregex_start(
    const char* _name
)
{
    (void)d_test_suite_test(dj_internal_suite,
                            _name);

    return;
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/**
 * @brief Compares one located match against the expected extent and records the
 *        outcome.
 *
 * @param[in] _pattern  the pattern under test.
 * @param[in] _subject  the subject text.
 * @param[in] _expect   true when a match is expected.
 * @param[in] _start    expected offset; ignored when no match is expected.
 * @param[in] _length   expected length; ignored when no match is expected.
 */
static
void
d_tests_expect(
    const char* _pattern,
    const char* _subject,
    bool        _expect,
    size_t      _start,
    size_t      _length
)
{
    enum dj_regex_status status = D_REGEX_OK;
    struct dj_regex*     regex  = d_regex_compile(_pattern,
                                                  &status);

    // a pattern that fails to compile cannot be evaluated
    if (!d_tests_dregex_check((regex != NULL),
                              __LINE__,
                              "/%s/ compiles",
                              _pattern))
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "%s",
                                d_regex_status_text(status));

        return;
    }

    struct dj_regex_match match = { 0, 0 };

    const bool found = d_regex_search(regex,
                                      _subject,
                                      strlen(_subject),
                                      0,
                                      &match);
    const bool ok    = ( (found == _expect) &&
                         ( (!_expect) ||
                           ((match.start == _start) &&
                            (match.length == _length)) ) );

    // compare the outcome against the expectation
    if (_expect)
    {
        (void)d_tests_dregex_check(ok,
                                   __LINE__,
                                   "/%s/ on \"%s\" matches at (%zu,%zu)",
                                   _pattern,
                                   _subject,
                                   _start,
                                   _length);
    }
    else
    {
        (void)d_tests_dregex_check(ok,
                                   __LINE__,
                                   "/%s/ on \"%s\" does not match",
                                   _pattern,
                                   _subject);
    }

    // say what the engine gave instead
    if ( (!ok) &&
         (found) )
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "got (%zu,%zu)",
                                match.start,
                                match.length);
    }
    else if (!ok)
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "got no match");
    }

    d_regex_free(regex);

    return;
}

/**
 * @brief Asserts that a pattern is rejected at compile time.
 *
 * @param[in] _pattern  the pattern under test.
 */
static
void
d_tests_expect_error(
    const char* _pattern
)
{
    enum dj_regex_status status = D_REGEX_OK;
    struct dj_regex*     regex  = d_regex_compile(_pattern,
                                                  &status);

    // the pattern should not have compiled
    (void)d_tests_dregex_check((regex == NULL),
                               __LINE__,
                               "/%s/ is refused",
                               _pattern);
    d_regex_free(regex);

    return;
}

/*
d_tests_leftmost_longest
  Tests the following:
  - alternation prefers the longest branch, not the first
  - the leftmost start wins even when a later start matches more
  - concatenated alternations maximise the whole match
  - repetition is greedy across an alternation boundary
*/
static
void
d_tests_leftmost_longest(void)
{
    d_tests_dregex_start("leftmost-longest");

    // a backtracking engine reports (0,1) for each of the next three
    d_tests_expect("a|ab",
                   "abc",
                   true,
                   0,
                   2);
    d_tests_expect("a|ab|abc",
                   "abcd",
                   true,
                   0,
                   3);
    d_tests_expect("(a|ab)(c|bcd)",
                   "abcd",
                   true,
                   0,
                   4);

    // the leftmost start wins regardless of the length available later
    d_tests_expect("a+",
                   "aa baaa",
                   true,
                   0,
                   2);
    d_tests_expect("x|yyy",
                   "zyyy",
                   true,
                   1,
                   3);

    // an empty branch still permits a longer alternative to win
    d_tests_expect("|ab",
                   "ab",
                   true,
                   0,
                   2);
    d_tests_expect("(a*)(ab)?",
                   "aab",
                   true,
                   0,
                   3);

    return;
}

/*
d_tests_basics
  Tests the following:
  - literal text, the wildcard, and simple repetition
  - the wildcard matches a newline, as POSIX requires
  - anchors bind to the ends of the subject only
  - an empty match is distinguished from no match
*/
static
void
d_tests_basics(void)
{
    d_tests_dregex_start("basics");

    d_tests_expect("abc",
                   "xxabcyy",
                   true,
                   2,
                   3);
    d_tests_expect("abc",
                   "xxabyy",
                   false,
                   0,
                   0);
    d_tests_expect("a.c",
                   "xabcx",
                   true,
                   1,
                   3);
    d_tests_expect("a.c",
                   "xa\ncx",
                   true,
                   1,
                   3);
    d_tests_expect("^abc",
                   "abcx",
                   true,
                   0,
                   3);
    d_tests_expect("^abc",
                   "xabc",
                   false,
                   0,
                   0);
    d_tests_expect("abc$",
                   "xabc",
                   true,
                   1,
                   3);
    d_tests_expect("abc$",
                   "abcx",
                   false,
                   0,
                   0);
    d_tests_expect("^$",
                   "",
                   true,
                   0,
                   0);
    d_tests_expect("^a*$",
                   "aaa",
                   true,
                   0,
                   3);
    d_tests_expect("b*",
                   "aaa",
                   true,
                   0,
                   0);
    d_tests_expect("x*",
                   "",
                   true,
                   0,
                   0);

    return;
}

/*
d_tests_classes
  Tests the following:
  - bracket ranges, negation, and a literal bracket in first position
  - POSIX named classes inside a bracket expression
  - a hyphen in final position is a literal member
  - escapes are honoured inside a bracket expression
*/
static
void
d_tests_classes(void)
{
    d_tests_dregex_start("bracket expressions");

    d_tests_expect("[a-c]+",
                   "xxabcyy",
                   true,
                   2,
                   3);
    d_tests_expect("[^a-c]+",
                   "abcxyz",
                   true,
                   3,
                   3);
    d_tests_expect("[]]",
                   "x]y",
                   true,
                   1,
                   1);
    d_tests_expect("[[:digit:]]+",
                   "ab1234cd",
                   true,
                   2,
                   4);
    d_tests_expect("[[:space:]]",
                   "ab cd",
                   true,
                   2,
                   1);
    d_tests_expect("[[:alpha:]]+",
                   "12abc34",
                   true,
                   2,
                   3);
    d_tests_expect("[a-]",
                   "x-y",
                   true,
                   1,
                   1);
    d_tests_expect("[\\t]",
                   "a\tb",
                   true,
                   1,
                   1);
    d_tests_expect("[^[:digit:]]",
                   "123a",
                   true,
                   3,
                   1);

    return;
}

/*
d_tests_intervals
  Tests the following:
  - exact, open and bounded repetition counts
  - a bounded interval still matches greedily
  - a malformed brace is treated as a literal rather than an error
*/
static
void
d_tests_intervals(void)
{
    d_tests_dregex_start("intervals");

    d_tests_expect("a{3}",
                   "aaaaa",
                   true,
                   0,
                   3);
    d_tests_expect("a{2,}",
                   "aaaa",
                   true,
                   0,
                   4);
    d_tests_expect("a{2,3}",
                   "aaaaa",
                   true,
                   0,
                   3);
    d_tests_expect("a{0,2}",
                   "bbb",
                   true,
                   0,
                   0);
    d_tests_expect("(ab){2}",
                   "ababab",
                   true,
                   0,
                   4);
    d_tests_expect("a{1,2}b",
                   "xaab",
                   true,
                   1,
                   3);
    d_tests_expect("a{x}",
                   "a{x}",
                   true,
                   0,
                   4);

    return;
}

/*
d_tests_escapes
  Tests the following:
  - C escapes resolve to their control characters
  - a backslash before a metacharacter yields the literal
  - octal escapes resolve to the corresponding byte
*/
static
void
d_tests_escapes(void)
{
    d_tests_dregex_start("escapes");

    d_tests_expect("a\\tb",
                   "xa\tb",
                   true,
                   1,
                   3);
    d_tests_expect("a\\nb",
                   "a\nb",
                   true,
                   0,
                   3);
    d_tests_expect("a\\.b",
                   "axb",
                   false,
                   0,
                   0);
    d_tests_expect("a\\.b",
                   "a.b",
                   true,
                   0,
                   3);
    d_tests_expect("\\*",
                   "x*y",
                   true,
                   1,
                   1);
    d_tests_expect("\\101",
                   "xAy",
                   true,
                   1,
                   1);
    d_tests_expect("a\\\\b",
                   "a\\b",
                   true,
                   0,
                   3);

    return;
}

/*
d_tests_errors
  Tests the following:
  - unbalanced parentheses are rejected
  - an unterminated bracket expression is rejected
  - a quantifier with no preceding atom is rejected
  - an inverted range is rejected
*/
static
void
d_tests_errors(void)
{
    d_tests_dregex_start("rejections");

    d_tests_expect_error("(ab");
    d_tests_expect_error("ab)");
    d_tests_expect_error("[abc");
    d_tests_expect_error("*ab");
    d_tests_expect_error("+");
    d_tests_expect_error("[z-a]");
    d_tests_expect_error("a\\");

    return;
}

/*
d_tests_iteration
  Tests the following:
  - repeated search from an advancing offset, as gsub performs it
  - a null match does not stall the scan
  - the count of non-overlapping matches matches awk's gsub return
*/
static
void
d_tests_iteration(void)
{
    d_tests_dregex_start("iteration");

    enum dj_regex_status status  = D_REGEX_OK;
    struct dj_regex*     regex   = d_regex_compile("x*",
                                                   &status);
    const char* const    subject = "abc";
    const size_t         length  = strlen(subject);

    // the engine must compile before the scan can run
    if (!d_tests_dregex_check((regex != NULL),
                              __LINE__,
                              "/x*/ compiles"))
    {
        return;
    }

    size_t position = 0;
    int    matches  = 0;

    // scan as gsub does, advancing one byte past every empty match
    while (position <= length)
    {
        struct dj_regex_match match = { 0, 0 };

        // stop when no further match is available
        if (!d_regex_search(regex,
                            subject,
                            length,
                            position,
                            &match))
        {
            break;
        }

        matches++;

        // an empty match must advance the cursor to terminate
        if (match.length == 0)
        {
            position = match.start + 1;
        }
        else
        {
            position = match.start + match.length;
        }
    }

    // gsub(/x*/, "-", "abc") replaces four times, giving "-a-b-c-"
    if (!d_tests_dregex_check((matches == 4),
                              __LINE__,
                              "/x*/ over \"abc\" matches 4 times"))
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "got %d",
                                matches);
    }

    d_regex_free(regex);

    return;
}

/*
d_tests_offsets
  Tests the following:
  - a search beginning past an earlier match finds the next one
  - an anchored match reports only what begins at the offset
*/
static
void
d_tests_offsets(void)
{
    d_tests_dregex_start("offsets");

    enum dj_regex_status status = D_REGEX_OK;
    struct dj_regex*     regex  = d_regex_compile("ab",
                                                  &status);
    const char* const    text   = "abxxab";

    // the engine must compile before the offsets can be probed
    if (!d_tests_dregex_check((regex != NULL),
                              __LINE__,
                              "/ab/ compiles"))
    {
        return;
    }

    struct dj_regex_match match = { 0, 0 };

    // a search from the middle skips the first occurrence
    (void)d_tests_dregex_check( (d_regex_search(regex,
                                                text,
                                                6,
                                                1,
                                                &match)) &&
                                (match.start == 4),
                                __LINE__,
                                "/ab/ from offset 1 finds the match at 4");

    size_t extent = 0;

    // an anchored probe succeeds exactly where the text begins with it
    (void)d_tests_dregex_check((d_regex_match_at(regex,
                                                 text,
                                                 6,
                                                 0,
                                                 &extent)) &&
                               (extent == 2),
                               __LINE__,
                               "/ab/ anchored at 0 matches 2 bytes");

    // an anchored probe fails where the text does not begin with it
    (void)d_tests_dregex_check(!d_regex_match_at(regex,
                                                 text,
                                                 6,
                                                 1,
                                                 &extent),
                               __LINE__,
                               "/ab/ anchored at 1 does not match");

    d_regex_free(regex);

    return;
}

/**
 * @brief Compares a located group assignment against an expected list and
 *        records the outcome.
 *
 * @param[in] _pattern   the pattern under test.
 * @param[in] _subject   the subject text.
 * @param[in] _expected  alternating start and length values, one pair per
 *                       group.
 * @param[in] _count     the number of pairs, including the whole match at index
 *                       zero.
 *
 * An expected start of D_REGEX_NO_MATCH asserts that the group did not
 * participate.
 */
static
void
d_tests_expect_groups(
    const char*   _pattern,
    const char*   _subject,
    const size_t* _expected,
    size_t        _count
)
{
    enum dj_regex_status status = D_REGEX_OK;
    struct dj_regex*     regex  = d_regex_compile(_pattern,
                                                  &status);

    // a pattern that fails to compile cannot be evaluated
    if (!d_tests_dregex_check((regex != NULL),
                              __LINE__,
                              "/%s/ compiles",
                              _pattern))
    {
        return;
    }

    struct dj_regex_match groups[D_REGEX_GROUP_MAX + 1] = {0};

    status = d_regex_search_groups(regex,
                                   _subject,
                                   strlen(_subject),
                                   0,
                                   groups,
                                   _count);

    // the pass must complete before the assignment can be compared
    if (!d_tests_dregex_check((status == D_REGEX_OK),
                              __LINE__,
                              "/%s/ on \"%s\" assigns its groups",
                              _pattern,
                              _subject))
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "%s",
                                d_regex_status_text(status));
        d_regex_free(regex);

        return;
    }

    size_t wrong = _count;

    // compare each group against its expected extent
    for (size_t group = 0; group < _count; ++group)
    {
        const size_t want_start  = _expected[group * 2u];
        const size_t want_length = _expected[(group * 2u) + 1u];

        if ( (groups[group].start != want_start) ||
             ((want_start != D_REGEX_NO_MATCH) &&
              (groups[group].length != want_length)) )
        {
            wrong = group;
            break;
        }
    }

    // every group as expected; the first that is not, noted
    if (!d_tests_dregex_check((wrong == _count),
                              __LINE__,
                              "/%s/ on \"%s\": each group where expected",
                              _pattern,
                              _subject))
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "group %zu: expected start %zu, length %zu; "
                                "got start %zu, length %zu (%zu is none)",
                                wrong,
                                _expected[wrong * 2u],
                                _expected[(wrong * 2u) + 1u],
                                groups[wrong].start,
                                groups[wrong].length,
                                (size_t)D_REGEX_NO_MATCH);
    }

    d_regex_free(regex);

    return;
}

/*
d_tests_captures
  Tests the following:
  - group extents are reported for simple and nested groups
  - a group inside an unmatched alternative is reported as absent
  - a pattern with no groups still reports the whole match at index zero
  - an unmatched pattern reports OK with an absent whole match
*/
static
void
d_tests_captures(void)
{
    d_tests_dregex_start("capture extents");

    static const size_t simple[]  = { 0, 2,  0, 1,  1, 1 };
    static const size_t nested[]  = { 1, 3,  1, 2,  1, 1,  2, 1 };
    static const size_t absent[]  = { 0, 1,  0, 1,  D_REGEX_NO_MATCH, 0 };
    static const size_t repeat[]  = { 0, 6,  4, 2 };
    static const size_t whole[]   = { 2, 3 };

    d_tests_expect_groups("(a)(b)",
                          "ab",
                          simple,
                          3);
    d_tests_expect_groups("((a)(b))c",
                          "xabc",
                          nested,
                          4);
    d_tests_expect_groups("(a)|(b)",
                          "a",
                          absent,
                          3);
    d_tests_expect_groups("(ab){3}",
                          "ababab",
                          repeat,
                          2);
    d_tests_expect_groups("abc",
                          "xxabc",
                          whole,
                          1);

    // an unmatched pattern reports OK with an absent whole match
    enum dj_regex_status  status    = D_REGEX_OK;
    struct dj_regex*      regex     = d_regex_compile("(z)",
                                                      &status);
    struct dj_regex_match groups[2] = {0};

    // the pattern must compile before the absent case can be probed
    if (!d_tests_dregex_check((regex != NULL),
                              __LINE__,
                              "/(z)/ compiles"))
    {
        return;
    }

    (void)d_tests_dregex_check((d_regex_search_groups(regex,
                                                      "ab",
                                                      2,
                                                      0,
                                                      groups,
                                                      2) == D_REGEX_OK) &&
                               (groups[0].start == D_REGEX_NO_MATCH),
                               __LINE__,
                               "/(z)/ on \"ab\": OK, with no match");

    d_regex_free(regex);

    return;
}

/*
d_tests_preferences
  Tests the following:
  - the earlier alternative is preferred, as GNU prefers it, not the longest
  - the last iteration of a repeated group is the one reported
  - an iteration that consumes nothing ends its loop
  - an empty iteration is kept only when no iteration consumed
  - a bounded repetition's copies are GNU's
*/
static
void
d_tests_preferences(void)
{
    d_tests_dregex_start("capture preferences");

    // GNU regex, which gawk uses, prefers the earlier alternative rather than
    // the longest one, so /(a|ab)(b?)/ on "ab" gives ("a", "b").  Strict POSIX
    // would give ("ab", ""); gensub compatibility decides the case.
    static const size_t gnu_pref[] = { 0, 2,  0, 1,  1, 1 };

    d_tests_expect_groups("(a|ab)(b?)",
                          "ab",
                          gnu_pref,
                          3);

    // a repeated group reports its last iteration, and an iteration that
    // consumes nothing ends the loop rather than spinning at the subject end
    static const size_t last_iter[]  = { 0, 3,  2, 1 };
    static const size_t empty_iter[] = { 0, 2,  1, 1 };

    d_tests_expect_groups("(a)*",
                          "aaa",
                          last_iter,
                          2);
    d_tests_expect_groups("(a?)*",
                          "aa",
                          empty_iter,
                          2);

    // the classic POSIX example: the whole match wins, then groups left to
    // right; group 1 cannot be "ab" because no branch of group 2 matches "cd"
    static const size_t classic[] = { 0, 4,  0, 1,  1, 3 };

    d_tests_expect_groups("(a|ab)(c|bcd)",
                          "abcd",
                          classic,
                          3);

    // an empty iteration is kept only when no iteration consumed
    static const size_t only_empty[] = { 0, 1,  0, 0 };
    static const size_t plus_last[]  = { 0, 3,  1, 1 };

    d_tests_expect_groups("(a{0,1})*b",
                          "b",
                          only_empty,
                          2);
    d_tests_expect_groups("([abc]|a?)+b",
                          "aabc",
                          plus_last,
                          2);

    // a bounded repetition is written out as GNU writes it, copies of the
    // group with the optional ones nested, and of those only the first copy
    // marked optional.  So in /(b{0,0}[^c]?){1,2}b*/ on "accacc" that copy's
    // empty match puts the first copy's (0,1) back, while in
    // /[^c](b|a?){1,3}c/ on "abbccb" the last copy, unmarked, keeps its own
    // empty match, (3,0).
    static const size_t bounded_skip[] = { 0, 1,  0, 1 };
    static const size_t bounded_take[] = { 0, 4,  3, 0 };

    d_tests_expect_groups("(b{0,0}[^c]?){1,2}b*",
                          "accacc",
                          bounded_skip,
                          2);
    d_tests_expect_groups("[^c](b|a?){1,3}c",
                          "abbccb",
                          bounded_take,
                          2);

    // the last of two or more copies that every match takes is marked too, and
    // no copy before it: in /((b|)|[ab]){2,3}/ on "ba" the second copy matches
    // empty by (b|), which is undone, and in /((b|)|[ab]){3,4}/ on "baa" it
    // does the same and is not
    static const size_t last_needed[]   = { 0, 2,  1, 1,  0, 1 };
    static const size_t before_needed[] = { 0, 3,  2, 1,  1, 0 };

    d_tests_expect_groups("((b|)|[ab]){2,3}",
                          "ba",
                          last_needed,
                          3);
    d_tests_expect_groups("((b|)|[ab]){3,4}",
                          "baa",
                          before_needed,
                          3);

    return;
}

/*
d_tests_groups
  Tests the following:
  - capturing groups are counted by opening parenthesis, including nested ones
  - compiling group boundaries does not alter the overall match
  - a pattern exceeding D_REGEX_GROUP_MAX is rejected
  - d_regex_search_groups fails loudly rather than reporting wrong extents
*/
static
void
d_tests_groups(void)
{
    d_tests_dregex_start("capture groups");

    static const struct
    {
        const char* pattern;
        size_t      count;
    }
    counts[] =
    {
        { "abc",            0 },
        { "(a)(b)",         2 },
        { "((a)(b))",       3 },
        { "(a|(b))(c)",     3 },
        { "[(]a[)]",        0 }
    };

    // the group count must follow opening-parenthesis order
    const size_t total = (sizeof(counts) / sizeof(counts[0]));

    for (size_t index = 0; index < total; ++index)
    {
        enum dj_regex_status status = D_REGEX_OK;
        struct dj_regex*     regex  = d_regex_compile(counts[index].pattern,
                                                      &status);

        // a pattern that fails to compile cannot be counted
        if (!d_tests_dregex_check((regex != NULL),
                                  __LINE__,
                                  "/%s/ compiles",
                                  counts[index].pattern))
        {
            continue;
        }

        // compare the reported count against the expectation
        (void)d_tests_dregex_check(
            (d_regex_group_count(regex) == counts[index].count),
            __LINE__,
            "/%s/ has %zu groups",
            counts[index].pattern,
            counts[index].count);

        d_regex_free(regex);
    }

    // emitting group boundaries must not perturb the overall match
    d_tests_expect("(a|ab)",
                   "abc",
                   true,
                   0,
                   2);
    d_tests_expect("((a)(b))c",
                   "xabc",
                   true,
                   1,
                   3);
    d_tests_expect("(a*)(b*)",
                   "aabb",
                   true,
                   0,
                   4);

    // a pattern beyond the group limit is rejected rather than truncated
    char   many[(D_REGEX_GROUP_MAX * 3) + 8] = {0};
    size_t used                              = 0;

    for (int group = 0; group < (D_REGEX_GROUP_MAX + 1); ++group)
    {
        many[used++] = '(';
        many[used++] = 'a';
        many[used++] = ')';
    }

    many[used] = '\0';
    d_tests_expect_error(many);

    return;
}

/*
d_tests_walk
  GNU's walk through its own automaton decides every group; each case is one
  where a simpler rule gives another answer, checked against glibc's.
  Tests the following:
  - an empty first branch loses to one that consumes, in a star
  - a plus's first iteration takes its branches in order, an empty one too
  - an empty group in a star keeps its first iteration's match
  - the walk ends at GNU's own end node, which an anchored branch's is not
  - a group that is the whole of another reports the outer one's extent
  - after a newline the line-start context holds, as GNU's matcher has it
  - a window far past the backtracking budget is assigned
  - a pattern too large for the automaton still has its groups
*/
static
void
d_tests_walk(void)
{
    d_tests_dregex_start("GNU's walk");

    static const size_t empty_first[] = { 0, 4,  1, 3,  3, 1 };
    static const size_t plus_first[]  = { 0, 4,  1, 3,  1, 0,  1, 3 };
    static const size_t empty_group[] = { 0, 2,  1, 1,  0, 0 };
    static const size_t own_end[]     = { 0, 0,  D_REGEX_NO_MATCH, 0 };
    static const size_t folded[]      = { 0, 1,  0, 1,  0, 1,  0, 1 };
    static const size_t restored[]    = { 0, 2,  1, 1,  1, 1 };
    static const size_t newline[]     = { 0, 2,  1, 0 };
    static const size_t too_large[]   = { 0, 2,  0, 2,  1, 1 };

    d_tests_expect_groups("(.(c{0}|b)*)*",
                          "cabb",
                          empty_first,
                          3);
    d_tests_expect_groups("c((c*|b)+(.+)*)",
                          "cbbb",
                          plus_first,
                          4);
    d_tests_expect_groups("(()|b)*",
                          "bb",
                          empty_group,
                          3);
    d_tests_expect_groups("^(b*)|c*",
                          "ac",
                          own_end,
                          2);
    d_tests_expect_groups("(((a)))",
                          "a",
                          folded,
                          4);
    d_tests_expect_groups("((a?))*",
                          "aa",
                          restored,
                          3);
    d_tests_expect_groups("\n(^)?y",
                          "\ny",
                          newline,
                          2);
    d_tests_expect_groups("((a|b){1,200}){1,20}",
                          "ab",
                          too_large,
                          3);

    static char long_text[100001];

    // a window of 100,000 bytes: the backtracking pass's budget ran out
    for (size_t at = 0; at < (sizeof(long_text) - 1u); ++at)
    {
        long_text[at] = ((at % 3u) == 0u) ? 'b' : 'a';
    }

    enum dj_regex_status  status    = D_REGEX_OK;
    struct dj_regex*      regex     = d_regex_compile("(a|b)*",
                                                      &status);
    struct dj_regex_match groups[2] = {0};

    // the pattern must compile before the window can be assigned
    if (!d_tests_dregex_check((regex != NULL),
                              __LINE__,
                              "/(a|b)*/ compiles"))
    {
        return;
    }

    const size_t               length = sizeof(long_text) - 1u;
    const enum dj_regex_status walked = d_regex_search_groups(regex,
                                                              long_text,
                                                              length,
                                                              0,
                                                              groups,
                                                              2);

    (void)d_tests_dregex_check((walked == D_REGEX_OK)              &&
                               (groups[0].length == length)        &&
                               (groups[1].start == (length - 1u))  &&
                               (groups[1].length == 1u),
                               __LINE__,
                               "/(a|b)*/ on 100,000 bytes: the last byte");

    d_regex_free(regex);

    return;
}

/**
 * @brief Makes a pattern of a text, a piece said over and over, and a text
 *        after it.
 *
 * @param[in] _first  what the pattern begins with.
 * @param[in] _piece  the piece.
 * @param[in] _count  how often it is said.
 * @param[in] _last   what the pattern ends with.
 * @return the pattern, which the caller frees; NULL when memory ran out.
 */
static
char*
d_tests_repeated(
    const char* _first,
    const char* _piece,
    size_t      _count,
    const char* _last
)
{
    const size_t first = strlen(_first);
    const size_t piece = strlen(_piece);
    const size_t last  = strlen(_last);
    char*        text  = malloc(first + (piece * _count) + last + 1u);

    // the caller checks what it was given
    if (!text)
    {
        return NULL;
    }

    memcpy(text,
           _first,
           first);

    for (size_t at = 0; at < _count; ++at)
    {
        memcpy(text + first + (at * piece),
               _piece,
               piece);
    }

    memcpy(text + first + (_count * piece),
           _last,
           last + 1u);

    return text;
}

/**
 * @brief Checks that a pattern made by d_tests_repeated compiles and matches a
 *        whole subject, with its first group where it is expected.
 *
 * @param[in] _pattern  the pattern, which is freed here.
 * @param[in] _subject  the subject, all of which must match.
 * @param[in] _start    where group 1 must begin.
 * @param[in] _length   how long it must be.
 * @param[in] _what     what the check is called.
 */
static
void
d_tests_expect_long(
    char*       _pattern,
    const char* _subject,
    size_t      _start,
    size_t      _length,
    const char* _what
)
{
    enum dj_regex_status  status    = D_REGEX_ERR_MEMORY;
    struct dj_regex*      regex     = d_regex_compile(_pattern,
                                                      &status);
    struct dj_regex_match groups[2] = {0};
    const size_t          length    = strlen(_subject);

    free(_pattern);

    const enum dj_regex_status found = (regex)
                                       ? d_regex_search_groups(regex,
                                                               _subject,
                                                               length,
                                                               0,
                                                               groups,
                                                               2)
                                       : status;

    (void)d_tests_dregex_check((found == D_REGEX_OK)         &&
                               (groups[0].start == 0u)       &&
                               (groups[0].length == length)  &&
                               (groups[1].start == _start)   &&
                               (groups[1].length == _length),
                               __LINE__,
                               "%s",
                               _what);
    d_regex_free(regex);

    return;
}

/*
d_tests_lengths
  A pattern may be as long as memory allows; what it nests is bounded, and so
is the work its groups' automaton costs.
  Tests the following:
  - 200,000 pieces in a row, and as many alternatives, compile and match
  - a group before or among them has its extent
  - thousands of optional pieces, whose closures hold one another, compile
  - groups and repetitions nest as deep as D_REGEX_NEST_MAX, and no deeper
  - repeated empty pieces inside one another compile, and soon
*/
static
void
d_tests_lengths(void)
{
    d_tests_dregex_start("long and deep patterns");

    const size_t pieces  = 200000u;
    char*        subject = d_tests_repeated("x",
                                            "b",
                                            pieces,
                                            "");

    // the subject is the longest text here
    if (!d_tests_dregex_check((subject != NULL),
                              __LINE__,
                              "the subject is made"))
    {
        return;
    }

    d_tests_expect_long(d_tests_repeated("(x)", "b", pieces, ""),
                        subject,
                        0u,
                        1u,
                        "200,000 pieces after a group");
    d_tests_expect_long(d_tests_repeated("x", "b", pieces - 1u, "(b)"),
                        subject,
                        pieces,
                        1u,
                        "200,000 pieces before a group");
    free(subject);
    d_tests_expect_long(d_tests_repeated("(", "a|", pieces, "z)"),
                        "z",
                        0u,
                        1u,
                        "the last of 200,000 alternatives");
    d_tests_expect_long(d_tests_repeated("(a)", "b?", 5000u, ""),
                        "abbb",
                        0u,
                        1u,
                        "5,000 optional pieces after a group");
    d_tests_expect_long(d_tests_repeated("(a", "*", D_REGEX_NEST_MAX - 1u, ")"),
                        "aaa",
                        0u,
                        3u,
                        "D_REGEX_NEST_MAX levels");

    const char* const deeper[2] = { "(a", "a" };
    const char* const after[2]  = { ")",  "*" };

    // one level more is refused, be it a group or a repetition
    for (size_t at = 0; at < 2u; ++at)
    {
        enum dj_regex_status status  = D_REGEX_OK;
        char*                pattern = d_tests_repeated(deeper[at],
                                                        "*",
                                                        D_REGEX_NEST_MAX,
                                                        after[at]);
        struct dj_regex*     regex   = d_regex_compile(pattern,
                                                       &status);

        (void)d_tests_dregex_check((regex == NULL) &&
                                   (status == D_REGEX_ERR_RANGE),
                                   __LINE__,
                                   "one level past it, a %s, is refused",
                                   (at == 0u) ? "group"
                                              : "repetition");
        d_regex_free(regex);
        free(pattern);
    }

    // the closures of this one doubled with every copy of its empty pieces
    d_tests_expect_long(d_tests_repeated("(a)((|b|b+*^*^c*+)^c*c*()|(^*)"
                                         "(ba^?)a|)",
                                         "{1,2}",
                                         2u,
                                         "{2,}"),
                        "a",
                        0u,
                        1u,
                        "repeated empty pieces, one inside another");

    return;
}


//==============================================================================
// 3.  RUN
//==============================================================================

/*
d_tests_dregex
  The suite's section: every test, in order, under the module dregex.
  Tests the following:
  - leftmost-longest matching
  - the basics, classes, intervals and escapes
  - the errors a pattern can raise
  - iteration over matches, and their offsets
  - groups, and the captures they make, by GNU's walk
  - patterns of any length, and how deep one may nest
*/
void
d_tests_dregex(
    struct dj_test_suite* _suite
)
{
    dj_internal_suite = _suite;

    (void)d_test_suite_module(_suite,
                              "dregex");
    (void)d_test_suite_describe(_suite,
                                "c/util/dregex: POSIX EREs, leftmost-longest");
    (void)d_test_suite_block(_suite,
                             "dregex");

    d_tests_leftmost_longest();
    d_tests_basics();
    d_tests_classes();
    d_tests_intervals();
    d_tests_escapes();
    d_tests_errors();
    d_tests_iteration();
    d_tests_offsets();
    d_tests_groups();
    d_tests_captures();
    d_tests_preferences();
    d_tests_walk();
    d_tests_lengths();

    dj_internal_suite = NULL;

    return;
}
