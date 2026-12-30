/*******************************************************************************
* djinterp [text]                                      text_writer_tests_spell.c
*
* The text_writer suite, block "spell": texts made safe for where they stand.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_writer_tests_spell.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./text_writer_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memcpy, strcmp


// D_TESTS_TEXT_WRITER_MOST
//   constant: the most a text below holds.
#define D_TESTS_TEXT_WRITER_MOST 4096u

// dj_internal_text_writer_spelled
//   struct: a text a sink fills.
struct dj_internal_text_writer_spelled
{
    char   text[D_TESTS_TEXT_WRITER_MOST + 1u];
    size_t size;
};

/**
 * @brief Takes bytes for a sink.
 *
 * @param[in] _context  the text.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @return how many it took: all, or none where they do not fit.
 */
static
size_t
d_internal_text_writer_spelled_take(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_internal_text_writer_spelled* text =
        (struct dj_internal_text_writer_spelled*)_context;

    if (_size > (D_TESTS_TEXT_WRITER_MOST - text->size))
    {
        return 0u;
    }

    memcpy(text->text + text->size,
           _data,
           _size);
    text->size            += _size;
    text->text[text->size] = '\0';

    return _size;
}

// dj_internal_text_writer_put_fn
//   type: one of the writers of a text made safe.
typedef void (*dj_internal_text_writer_put_fn)(struct dj_text_writer* _out,
                                               const char*            _text,
                                               size_t                 _size);

/**
 * @brief Whether a writer spells a text as another.
 *
 * @param[in] _put     the writer.
 * @param[in] _text    the text.
 * @param[in] _size    how many bytes.
 * @param[in] _wanted  how it is to be spelled.
 * @return true if so.
 */
static
bool
d_internal_text_writer_spells(
    dj_internal_text_writer_put_fn _put,
    const char*                    _text,
    size_t                         _size,
    const char*                    _wanted
)
{
    static struct dj_internal_text_writer_spelled text;
    // filled before it is read
    struct dj_pack_sink                           sink;
    // filled before it is read
    struct dj_text_writer                         out;

    text.size    = 0u;
    text.text[0] = '\0';
    sink.write   = &d_internal_text_writer_spelled_take;
    sink.context = &text;
    d_text_writer_begin(&out,
                        sink);
    _put(&out,
         _text,
         _size);

    return ( (d_text_writer_end(&out)) &&
             (strcmp(text.text,
                     _wanted) == 0) );
}

/*
d_tests_text_writer_xml
  - the four characters that mean something there are named, wherever they are
  - what is not one of them is as it was, in UTF-8 as well
  - a text ends at its length, and not at its first zero byte
  - what XML cannot hold is U+FFFD: a control character but for a tab and the
    ends of a line, a byte that is no letter, the start of one cut off, and the
    two last numbers of the first plane
  - a tab and the ends of a line go by their numbers, without which they would
    be read back as spaces in an attribute, and a carriage return as a newline
*/
bool
d_tests_text_writer_xml(void)
{
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "a < b & \"c\"",
                                                11u,
                                                "a &lt; b &amp; "
                                                "&quot;c&quot;"));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "<<>>",
                                                4u,
                                                "&lt;&lt;&gt;&gt;"));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "it's \xC3\xA9\xE2\x82\xAC",
                                                10u,
                                                "it's \xC3\xA9\xE2\x82\xAC"));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "plain",
                                                3u,
                                                "pla"));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "",
                                                0u,
                                                ""));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "a\x01\tb\r\n\x1F",
                                                7u,
                                                "a\xEF\xBF\xBD&#9;b"
                                                "&#13;&#10;\xEF\xBF\xBD"));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "Caf\xE9 & \xE2\x82",
                                                9u,
                                                "Caf\xEF\xBF\xBD &amp; "
                                                "\xEF\xBF\xBD"));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_xml,
                                                "\xEF\xBF\xBE\xEF\xBF\xBF",
                                                6u,
                                                "\xEF\xBF\xBD\xEF\xBF\xBD"));

    return true;
}

/*
d_tests_text_writer_json
  - quotes, and what they and a backslash are spelled as
  - control characters by their short names or by their numbers
  - a closing tag cannot be written in one, so a page's script goes on after it
  - the two line ends that JSON allows and an old script does not
  - a part of a string has no quotes of its own
*/
bool
d_tests_text_writer_json(void)
{
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_json,
                                                "a\"b\\c",
                                                5u,
                                                "\"a\\\"b\\\\c\""));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_json,
                                                "a\nb\tc",
                                                5u,
                                                "\"a\\nb\\tc\""));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_json,
                                                "\x01",
                                                1u,
                                                "\"\\u0001\""));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_json,
                                                "</script>",
                                                9u,
                                                "\"\\u003c/script\\u003e\""));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_json,
                                                "a\xE2\x80\xA8" "b",
                                                5u,
                                                "\"a\\u2028b\""));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_json,
                                                "\xE2\x82\xAC",
                                                3u,
                                                "\"\xE2\x82\xAC\""));
    D_TEST_EXPECT(d_internal_text_writer_spells(&d_text_writer_put_json_part,
                                                "a\"",
                                                2u,
                                                "a\\\""));

    return true;
}
