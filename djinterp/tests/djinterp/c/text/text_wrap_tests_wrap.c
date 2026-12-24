/*******************************************************************************
* djinterp [text]                                         text_wrap_tests_wrap.c
*
* The text_wrap suite: its one block, each text written into a buffer sink
* and held against a literal.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_wrap_tests_wrap.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./text_wrap_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/text/text_wrap.h"           // d_text_wrap_words
#include "../../../../inc/djinterp/c/util/sink_common.h"         // sinks
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


/**
 * @brief Whether a buffer sink holds given text and no more.
 *
 * @param[in] _buffer    the record.
 * @param[in] _out       its storage.
 * @param[in] _expected  the text expected.
 * @return true when it does.
 */
static bool
d_internal_holds(
    const struct dj_pack_buffer_sink* _buffer,
    const char*                       _out,
    const char*                       _expected
)
{
    return ( (!_buffer->overflow)                     &&
             (_buffer->written == strlen(_expected))  &&
             (memcmp(_out,
                     _expected,
                     _buffer->written) == 0) );
}

/*
d_tests_text_wrap_words
  Reading words.
  Tests the following:
  - each of the C locale's six spaces separates words, runs of them too
  - no word is left after the last, and none in a line of spaces
*/
bool
d_tests_text_wrap_words(void)
{
    const struct dj_pack_text line = d_pack_text_from_cstr(" ab\t\v c\r\nd ");
    size_t                    at   = 0u;

    D_TEST_EXPECT(d_pack_text_equal(d_text_next_word(line,
                                                     &at),
                                    d_pack_text_from_cstr("ab")));
    D_TEST_EXPECT(d_pack_text_equal(d_text_next_word(line,
                                                     &at),
                                    d_pack_text_from_cstr("c")));
    D_TEST_EXPECT(d_pack_text_equal(d_text_next_word(line,
                                                     &at),
                                    d_pack_text_from_cstr("d")));
    D_TEST_EXPECT(d_text_next_word(line,
                                   &at).length == 0u);
    at = 0u;
    D_TEST_EXPECT(d_text_next_word(d_pack_text_from_cstr(" \f "),
                                   &at).length == 0u);

    return true;
}

/*
d_tests_text_wrap_wrap
  Wrapping to a width.
  Tests the following:
  - words rejoined by single spaces while they fit
  - a line feed and the indent before a word that would not fit, the width
    counted again after the indent
  - a word longer than the width alone on its line
*/
bool
d_tests_text_wrap_wrap(void)
{
    char                       out[128];  // filled before it is read
    struct dj_pack_buffer_sink buffer;  // filled before it is read

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_text_wrap_words(d_pack_sink_from_buffer(&buffer),
                                    d_pack_text_from_cstr("aa  bb\tcc dd"),
                                    8u,
                                    2u));
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   out,
                                   "aa bb cc\n  dd"));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_text_wrap_words(d_pack_sink_from_buffer(&buffer),
                                    d_pack_text_from_cstr("a enormously b"),
                                    4u,
                                    0u));
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   out,
                                   "a\nenormously\nb"));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_text_wrap_words(d_pack_sink_from_buffer(&buffer),
                                    d_pack_text_from_cstr("   "),
                                    4u,
                                    3u));
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   out,
                                   ""));

    return true;
}

/*
d_tests_text_wrap_indent
  Indenting a text.
  Tests the following:
  - each line holding a byte gets the indent; an empty line does not
  - a last line without a line feed is indented too; an indent past the
    run of spaces it is written from is whole
*/
bool
d_tests_text_wrap_indent(void)
{
    char                       out[128];  // filled before it is read
    struct dj_pack_buffer_sink buffer;  // filled before it is read

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_text_indent(d_pack_sink_from_buffer(&buffer),
                                d_pack_text_from_cstr("a\n\nb"),
                                2u));
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   out,
                                   "  a\n\n  b"));

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));
    D_TEST_EXPECT(d_text_indent(d_pack_sink_from_buffer(&buffer),
                                d_pack_text_from_cstr("x\n"),
                                20u));
    D_TEST_EXPECT(d_internal_holds(&buffer,
                                   out,
                                   "                    x\n"));

    return true;
}
