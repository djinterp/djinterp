/*******************************************************************************
* djinterp [functional]                              interpolate_tests_scanner.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/interpolate_tests_scanner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <string.h>  // strcmp, memcmp
// djinterp
#include "./interpolate_tests.h"          // the sections
#include "./interpolate_tests_helpers.h"  // bindings, scan, render


/**
 * @brief How many of the first `_count` pieces are keys.
 *
 * @param[in] _pieces  the pieces.
 * @param[in] _count   how many of them to look at.
 * @return the number of keys among them.
 */
static
size_t
d_internal_tests_interp_keys(
    const struct dj_interp_piece* _pieces,
    size_t                        _count
)
{
    size_t keys = 0;

    for (size_t index = 0; index < _count; index = index + 1)
    {
        if (_pieces[index].kind == D_INTERP_KEY)
        {
            keys = keys + 1;
        }
    }

    return keys;
}

/**
 * @brief Part 1 of d_tests_interp_brace_scanner: a placeholder between two
 *        literal runs, the empty text, and the unusable requests.
 *
 * @param[in,out] _suite  the test suite the results go to.
 * @return `true` if every check passed.
 */
static
bool
d_internal_tests_interp_brace_scanner_part1(
    struct dj_test_suite* _suite
)
{
    struct dj_interp_piece pieces[8] = {0};

    bool        result = true;
    const char* text   = "x{ name }y";

    struct dj_interp_scanner state = {0};

    size_t n = interp_scan(d_interp_brace_scanner(&state,
                                                  text,
                                                  10),
                           pieces,
                           8);
    bool ok = n == 3;
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_count",
                               ok,
                               "a literal, a key and a literal");
    ok      = ( (n == 3) &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_KEY,
                                 "name",
                                 "{ name }")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_key_trimmed",
                               ok,
                               "the key's name is trimmed; its placeholder "
                               "is as written");
    ok      = ( (n == 3)                     &&
                (pieces[1].raw == text + 1)  &&
                (pieces[1].begin == text + 3) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_points_into_text",
                               ok,
                               "nothing is copied at scan time");
    ok      = ( (n == 3)                &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "x",
                                 "x"))  &&
                (interp_piece_is(&pieces[2],
                                 D_INTERP_LITERAL,
                                 "y",
                                 "y")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_literals",
                               ok,
                               "a literal's placeholder text is the run "
                               "itself");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "",
                                           0),
                    pieces,
                    8);
    ok      = n == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_empty_text",
                               ok,
                               "the empty text yields no piece");

    n = interp_scan(d_interp_brace_scanner(NULL,
                                           text,
                                           10),
                    pieces,
                    8);
    ok      = n == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_null_state",
                               ok,
                               "a NULL state yields the empty producer");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           NULL,
                                           10),
                    pieces,
                    8);
    ok      = n == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_null_text",
                               ok,
                               "a NULL text yields the empty producer");

    return result;
}

/**
 * @brief Part 2 of d_tests_interp_brace_scanner: empty and blank keys, an
 *        opener never closed, a lone closer, a key holding an opener, and
 *        adjacent keys.
 *
 * @param[in,out] _suite  the test suite the results go to.
 * @return `true` if every check passed.
 */
static
bool
d_internal_tests_interp_brace_scanner_part2(
    struct dj_test_suite* _suite
)
{
    struct dj_interp_piece pieces[8] = {0};

    bool result = true;

    struct dj_interp_scanner state = {0};

    size_t n = interp_scan(d_interp_brace_scanner(&state,
                                                  "{}",
                                                  2),
                           pieces,
                           8);
    bool ok = ( (n == 1) &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_KEY,
                                 "",
                                 "{}")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_empty_key",
                               ok,
                               "an empty placeholder is a key with an empty "
                               "name");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "{ \t\r\n}",
                                           6),
                    pieces,
                    8);
    ok      = ( (n == 1) &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_KEY,
                                 "",
                                 "{ \t\r\n}")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_blank_key",
                               ok,
                               "spaces, tabs and line ends trim to an empty "
                               "name");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "ab {c {d",
                                           8),
                    pieces,
                    8);
    ok      = ( (n == 3) &&
                (d_internal_tests_interp_keys(pieces,
                                              n) == 0) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_unclosed_opener",
                               ok,
                               "an opener never closed is literal text");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "a } b",
                                           5),
                    pieces,
                    8);
    ok      = ( (n == 1) &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "a } b",
                                 "a } b")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_lone_closer",
                               ok,
                               "a lone closer stays in its literal run");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "{a {b}",
                                           6),
                    pieces,
                    8);
    ok      = ( (n == 1) &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_KEY,
                                 "a {b",
                                 "{a {b}")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_first_closer",
                               ok,
                               "the first closer ends the key; there is no "
                               "nesting");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "{a}{b}",
                                           6),
                    pieces,
                    8);
    ok      = ( (n == 2)                  &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_KEY,
                                 "a",
                                 "{a}"))  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_KEY,
                                 "b",
                                 "{b}")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_scan_adjacent_keys",
                               ok,
                               "adjacent placeholders are two keys");

    return result;
}

/*
d_tests_interp_brace_scanner
  Tests d_interp_brace_scanner's pieces.
  Tests the following:
  - a key's trimmed name and its placeholder as written, in the source text
  - literal runs, whose placeholder text is the run itself
  - the empty text and the unusable requests
  - empty and blank keys, an opener never closed, a lone closer, a key holding
    an opener, adjacent keys
*/
bool
d_tests_interp_brace_scanner(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "brace_scanner");

    bool result = true;
    result &= d_internal_tests_interp_brace_scanner_part1(_suite);
    result &= d_internal_tests_interp_brace_scanner_part2(_suite);

    return result;
}

/*
d_tests_interp_brace_escapes
  Tests the brace scanner's doubled delimiters.
  Tests the following:
  - "{{" and "}}" are one literal delimiter each, pointing at the first of the
    pair, and make no key
  - an escape followed by a placeholder
  - three closers in a row
  - other delimiters escape the same way
*/
bool
d_tests_interp_brace_escapes(
    struct dj_test_suite* _suite
)
{
    struct dj_interp_piece pieces[8] = {0};

    d_test_suite_test(_suite,
                      "brace_escapes");

    bool        result = true;
    const char* text   = "{{a}}";

    struct dj_interp_scanner state = {0};

    size_t n = interp_scan(d_interp_brace_scanner(&state,
                                                  text,
                                                  5),
                           pieces,
                           8);
    bool ok = ( (n == 3)                   &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "{",
                                 "{"))     &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_LITERAL,
                                 "a",
                                 "a"))     &&
                (interp_piece_is(&pieces[2],
                                 D_INTERP_LITERAL,
                                 "}",
                                 "}"))     &&
                (pieces[0].begin == text)  &&
                (pieces[2].begin == text + 3) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_escape_pair",
                               ok,
                               "doubled delimiters are literal, and make no "
                               "key");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "{{{a}",
                                           5),
                    pieces,
                    8);
    ok      = ( (n == 2)                &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "{",
                                 "{"))  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_KEY,
                                 "a",
                                 "{a}")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_escape_then_key",
                               ok,
                               "an escape, then a placeholder");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "}}}",
                                           3),
                    pieces,
                    8);
    ok      = ( (n == 2)                &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "}",
                                 "}"))  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_LITERAL,
                                 "}",
                                 "}")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_escape_three_closers",
                               ok,
                               "a pair, then a lone closer");

    n = interp_scan(d_interp_brace_scanner(&state,
                                           "a}}b",
                                           4),
                    pieces,
                    8);
    ok      = ( (n == 3)                                &&
                (d_internal_tests_interp_keys(pieces,
                                              n) == 0)  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_LITERAL,
                                 "}",
                                 "}")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_escape_mid_run",
                               ok,
                               "a literal run stops at a doubled closer");

    // other delimiters, set on the state once the scanner is made
    struct dj_producer scanner = d_interp_brace_scanner(&state,
                                                        "<<x>> <y>",
                                                        9);
    state.open  = '<';
    state.close = '>';
    n = interp_scan(scanner,
                    pieces,
                    8);
    ok      = ( (n == 5)                &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "<",
                                 "<"))  &&
                (interp_piece_is(&pieces[2],
                                 D_INTERP_LITERAL,
                                 ">",
                                 ">"))  &&
                (interp_piece_is(&pieces[4],
                                 D_INTERP_KEY,
                                 "y",
                                 "<y>")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "brace_escape_other_delimiters",
                               ok,
                               "other delimiters escape and close the same "
                               "way");

    return result;
}

/*
d_tests_interp_sigil_scanner
  Tests d_interp_sigil_scanner's pieces.
  Tests the following:
  - a key runs to the first byte that is not alphanumeric or underscore, and
    carries its sigil in its placeholder text
  - a doubled sigil is one literal sigil, and makes no key
  - a bare sigil, mid-text or last, is literal text
  - another sigil byte; a zero sigil is refused
*/
bool
d_tests_interp_sigil_scanner(
    struct dj_test_suite* _suite
)
{
    struct dj_interp_piece pieces[8] = {0};

    d_test_suite_test(_suite,
                      "sigil_scanner");

    bool result = true;

    struct dj_interp_scanner state = {0};

    size_t n = interp_scan(d_interp_sigil_scanner(&state,
                                                  "$a_1-b",
                                                  6,
                                                  '$'),
                           pieces,
                           8);
    bool ok = ( (n == 2)                   &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_KEY,
                                 "a_1",
                                 "$a_1"))  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_LITERAL,
                                 "-b",
                                 "-b")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sigil_scan_key",
                               ok,
                               "a key ends at a byte that is not a name byte");

    n = interp_scan(d_interp_sigil_scanner(&state,
                                           "$$x",
                                           3,
                                           '$'),
                    pieces,
                    8);
    ok      = ( (n == 2)                &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "$",
                                 "$"))  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_LITERAL,
                                 "x",
                                 "x")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sigil_scan_escape",
                               ok,
                               "a doubled sigil is one literal sigil");

    n = interp_scan(d_interp_sigil_scanner(&state,
                                           "$$$x",
                                           4,
                                           '$'),
                    pieces,
                    8);
    ok      = ( (n == 2)                &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_LITERAL,
                                 "$",
                                 "$"))  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_KEY,
                                 "x",
                                 "$x")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sigil_scan_escape_then_key",
                               ok,
                               "an escape, then a key");

    n = interp_scan(d_interp_sigil_scanner(&state,
                                           "a $ b $",
                                           7,
                                           '$'),
                    pieces,
                    8);
    ok      = ( (n == 3) &&
                (d_internal_tests_interp_keys(pieces,
                                              n) == 0) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sigil_scan_bare",
                               ok,
                               "a bare sigil, mid-text or last, is literal");

    n = interp_scan(d_interp_sigil_scanner(&state,
                                           "%name%",
                                           6,
                                           '%'),
                    pieces,
                    8);
    ok      = ( (n == 2)                    &&
                (interp_piece_is(&pieces[0],
                                 D_INTERP_KEY,
                                 "name",
                                 "%name"))  &&
                (interp_piece_is(&pieces[1],
                                 D_INTERP_LITERAL,
                                 "%",
                                 "%")) );
    result &= D_TEST_CHECK_MSG(_suite,
                               "sigil_scan_other_sigil",
                               ok,
                               "any byte may be the sigil");

    n = interp_scan(d_interp_sigil_scanner(&state,
                                           "$x",
                                           2,
                                           0),
                    pieces,
                    8);
    ok      = n == 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "sigil_scan_zero_sigil",
                               ok,
                               "a zero sigil is refused");

    return result;
}

/*
d_tests_interp_scanner_all
  Section 1: the scanners.
*/
bool
d_tests_interp_scanner_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "scanners");

    bool result = true;

    result &= d_tests_interp_brace_scanner(_suite);
    result &= d_tests_interp_brace_escapes(_suite);
    result &= d_tests_interp_sigil_scanner(_suite);

    return result;
}
