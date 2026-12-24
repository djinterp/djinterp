/*******************************************************************************
* djinterp [utility]                                    sink_common_tests_span.c
*
* The sink_common suite's spans: every block. A helper makes a span over a
* literal, its length the literal's less the NUL, so that a NUL inside one is
* a byte of the span.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/sink_common_tests_span.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./sink_common_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp
// djinterp
#include "../../../../inc/djinterp/c/util/sink_common.h"         // dj_pack_text
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// D_INTERNAL_SPAN
//   macro: a span over a string literal, its length the literal's size less
// its NUL, so that a NUL written inside it is a byte of the span. A macro
// because sizeof must see the literal itself: a function would get a pointer.
#define D_INTERNAL_SPAN(_literal)                                             \
    d_pack_text_from_span((_literal),                                         \
                          sizeof(_literal) - 1u)

/**
 * @brief Whether a span holds the bytes of a literal.
 *
 * @param[in] _span      the span.
 * @param[in] _expected  the bytes expected.
 * @param[in] _length    how many.
 * @return true when it holds them and no more.
 */
static bool
d_internal_span_is(
    struct dj_pack_text _span,
    const char*         _expected,
    size_t              _length
)
{
    return ( (_span.length == _length)  &&
             ( (_length == 0u) ||
               (memcmp(_span.data,
                       _expected,
                       _length) == 0) ) );
}

/*
d_tests_sink_common_find
  Finding a byte.
  Tests the following:
  - the first of a byte from the start, and from a later place
  - a NUL inside the span is found as any byte is
  - a byte that is not there, and a place at or past the end, find nothing
*/
bool
d_tests_sink_common_find(void)
{
    const struct dj_pack_text text = D_INTERNAL_SPAN("a=b\0c=d");

    D_TEST_EXPECT(d_pack_text_find(text,
                                   '=',
                                   0u) == 1u);
    D_TEST_EXPECT(d_pack_text_find(text,
                                   '=',
                                   2u) == 5u);
    D_TEST_EXPECT(d_pack_text_find(text,
                                   '\0',
                                   0u) == 3u);
    D_TEST_EXPECT(d_pack_text_find(text,
                                   'z',
                                   0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find(text,
                                   'd',
                                   7u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find(text,
                                   'a',
                                   D_PACK_TEXT_NPOS) == D_PACK_TEXT_NPOS);

    return true;
}

/*
d_tests_sink_common_find_text
  Finding a run of bytes.
  Tests the following:
  - the first place a run stands, from the start and from a later place
  - a run at the very end, and one that would run past it
  - an empty run is found where the search begins, and nowhere past the end
*/
bool
d_tests_sink_common_find_text(void)
{
    const struct dj_pack_text text = D_INTERNAL_SPAN("--a --b --");

    D_TEST_EXPECT(d_pack_text_find_text(text,
                                        D_INTERNAL_SPAN("--"),
                                        0u) == 0u);
    D_TEST_EXPECT(d_pack_text_find_text(text,
                                        D_INTERNAL_SPAN("--"),
                                        1u) == 4u);
    D_TEST_EXPECT(d_pack_text_find_text(text,
                                        D_INTERNAL_SPAN("--"),
                                        5u) == 8u);
    D_TEST_EXPECT(d_pack_text_find_text(text,
                                        D_INTERNAL_SPAN("---"),
                                        0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find_text(text,
                                        D_INTERNAL_SPAN(""),
                                        3u) == 3u);
    D_TEST_EXPECT(d_pack_text_find_text(text,
                                        D_INTERNAL_SPAN(""),
                                        10u) == 10u);
    D_TEST_EXPECT(d_pack_text_find_text(text,
                                        D_INTERNAL_SPAN(""),
                                        11u) == D_PACK_TEXT_NPOS);

    return true;
}

/*
d_tests_sink_common_find_any
  Finding one of a set.
  Tests the following:
  - the first byte any of a set holds, from the start and from a later place
  - a NUL in the set finds a NUL in the span
  - an empty set finds nothing
*/
bool
d_tests_sink_common_find_any(void)
{
    const struct dj_pack_text text = D_INTERNAL_SPAN("key = v;\0x");

    D_TEST_EXPECT(d_pack_text_find_any(text,
                                       D_INTERNAL_SPAN("=;"),
                                       0u) == 4u);
    D_TEST_EXPECT(d_pack_text_find_any(text,
                                       D_INTERNAL_SPAN("=;"),
                                       5u) == 7u);
    D_TEST_EXPECT(d_pack_text_find_any(text,
                                       D_INTERNAL_SPAN("#\0"),
                                       0u) == 8u);
    D_TEST_EXPECT(d_pack_text_find_any(text,
                                       D_INTERNAL_SPAN(""),
                                       0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find_any(text,
                                       D_INTERNAL_SPAN("#"),
                                       0u) == D_PACK_TEXT_NPOS);

    return true;
}

/*
d_tests_sink_common_find_not
  Finding a byte other than one, or than any of a set.
  Tests the following:
  - the first byte that is not a given one, and none when all are
  - the first byte none of a set holds, the set holding a space and a tab
  - an empty set passes nothing over
*/
bool
d_tests_sink_common_find_not(void)
{
    const struct dj_pack_text text = D_INTERNAL_SPAN(" \t x");

    D_TEST_EXPECT(d_pack_text_find_not(text,
                                       ' ',
                                       0u) == 1u);
    D_TEST_EXPECT(d_pack_text_find_not(D_INTERNAL_SPAN("---"),
                                       '-',
                                       0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find_not_any(text,
                                           D_INTERNAL_SPAN(" \t"),
                                           0u) == 3u);
    D_TEST_EXPECT(d_pack_text_find_not_any(text,
                                           D_INTERNAL_SPAN(" \tx"),
                                           0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find_not_any(text,
                                           D_INTERNAL_SPAN(""),
                                           2u) == 2u);

    return true;
}

/*
d_tests_sink_common_run
  Counting a run.
  Tests the following:
  - a run from its start, from its middle, and up to the end
  - no run where another byte stands, or at or past the end
*/
bool
d_tests_sink_common_run(void)
{
    const struct dj_pack_text text = D_INTERNAL_SPAN("a\\\\\\\"b\\\\");

    D_TEST_EXPECT(d_pack_text_run(text,
                                  1u,
                                  '\\') == 3u);
    D_TEST_EXPECT(d_pack_text_run(text,
                                  2u,
                                  '\\') == 2u);
    D_TEST_EXPECT(d_pack_text_run(text,
                                  6u,
                                  '\\') == 2u);
    D_TEST_EXPECT(d_pack_text_run(text,
                                  0u,
                                  '\\') == 0u);
    D_TEST_EXPECT(d_pack_text_run(text,
                                  8u,
                                  '\\') == 0u);
    D_TEST_EXPECT(d_pack_text_run(text,
                                  D_PACK_TEXT_NPOS,
                                  '\\') == 0u);

    return true;
}

/*
d_tests_sink_common_head_tail
  Taking the head and the tail.
  Tests the following:
  - the head of a count within the span, and of a count past it or NPOS
  - the tail from a place within the span, at its end and past it
*/
bool
d_tests_sink_common_head_tail(void)
{
    const struct dj_pack_text text = D_INTERNAL_SPAN("name=value");

    D_TEST_EXPECT(d_internal_span_is(d_pack_text_head(text,
                                                      4u),
                                     "name",
                                     4u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_head(text,
                                                      99u),
                                     "name=value",
                                     10u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_head(text,
                                                      D_PACK_TEXT_NPOS),
                                     "name=value",
                                     10u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_tail(text,
                                                      5u),
                                     "value",
                                     5u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_tail(text,
                                                      10u),
                                     "",
                                     0u));
    D_TEST_EXPECT(d_pack_text_tail(text,
                                   10u).data == text.data + 10u);
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_tail(text,
                                                      42u),
                                     "",
                                     0u));

    return true;
}

/*
d_tests_sink_common_trim
  Trimming the C locale's six spaces.
  Tests the following:
  - each of the six is trimmed, from the left, the right and both
  - a byte that is not one of them stops the trim, inside or at an end
  - a span of spaces alone trims to empty
*/
bool
d_tests_sink_common_trim(void)
{
    const struct dj_pack_text text =
        D_INTERNAL_SPAN(" \t\n\v\f\ra b\r\f\v\n\t ");

    D_TEST_EXPECT(d_internal_span_is(d_pack_text_trim_left(text),
                                     "a b\r\f\v\n\t ",
                                     9u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_trim_right(text),
                                     " \t\n\v\f\ra b",
                                     9u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_trim(text),
                                     "a b",
                                     3u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_trim(D_INTERNAL_SPAN("x")),
                                     "x",
                                     1u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_trim(D_INTERNAL_SPAN("\0 ")),
                                     "\0",
                                     1u));
    D_TEST_EXPECT(d_internal_span_is(d_pack_text_trim(D_INTERNAL_SPAN(" \t ")),
                                     "",
                                     0u));

    return true;
}

/*
d_tests_sink_common_null
  Spans with a null pointer.
  Tests the following:
  - a null span, whatever its length says, finds nothing and runs nothing
  - it cuts and trims to a span of no bytes
  - a null needle or set is an empty one: found where the search begins,
    or holding nothing
*/
bool
d_tests_sink_common_null(void)
{
    struct dj_pack_text none = D_PACK_TEXT_NONE;

    none.length = 5u;
    D_TEST_EXPECT(d_pack_text_find(none,
                                   'a',
                                   0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find_text(none,
                                        D_INTERNAL_SPAN("a"),
                                        0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find_any(none,
                                       D_INTERNAL_SPAN("a"),
                                       0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_find_not(none,
                                       'a',
                                       0u) == D_PACK_TEXT_NPOS);
    D_TEST_EXPECT(d_pack_text_run(none,
                                  0u,
                                  'a') == 0u);
    D_TEST_EXPECT(d_pack_text_head(none,
                                   3u).length == 0u);
    D_TEST_EXPECT(d_pack_text_tail(none,
                                   3u).length == 0u);
    D_TEST_EXPECT(d_pack_text_trim(none).length == 0u);
    D_TEST_EXPECT(d_pack_text_find_text(D_INTERNAL_SPAN("ab"),
                                        none,
                                        1u) == 1u);
    D_TEST_EXPECT(d_pack_text_find_any(D_INTERNAL_SPAN("ab"),
                                       none,
                                       0u) == D_PACK_TEXT_NPOS);

    return true;
}
