/*******************************************************************************
* djinterp [text]                                      text_writer_tests_write.c
*
* The text_writer suite, block "write": what reaches a sink, whole and in parts.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_writer_tests_write.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./text_writer_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memcmp, memcpy, memset, strcmp
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // INT64_MIN


// D_TESTS_TEXT_WRITER_MOST
//   constant: the most a text below holds.
#define D_TESTS_TEXT_WRITER_MOST 16384u

// dj_internal_text_writer_text
//   struct: a text a sink fills, up to the room it says it has.
struct dj_internal_text_writer_text
{
    char   text[D_TESTS_TEXT_WRITER_MOST + 1u];
    size_t size;
    size_t room;   // what it takes before it is full
    size_t calls;  // how often it was given some
};

/**
 * @brief Takes bytes for a sink.
 *
 * @param[in] _context  the text.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @return how many it took.
 */
static
size_t
d_internal_text_writer_take(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_internal_text_writer_text* text =
        (struct dj_internal_text_writer_text*)_context;
    const size_t                         left = text->room - text->size;
    const size_t                         size = (_size < left) ? _size : left;

    memcpy(text->text + text->size,
           _data,
           size);
    text->size            += size;
    text->text[text->size] = '\0';
    text->calls           += 1u;

    return size;
}

/**
 * @brief Empties a text, and begins writing to it.
 *
 * @param[out] _out   the writer.
 * @param[out] _text  the text.
 * @param[in]  _room  how much it takes.
 */
static
void
d_internal_text_writer_open(
    struct dj_text_writer*               _out,
    struct dj_internal_text_writer_text* _text,
    size_t                               _room
)
{
    struct dj_pack_sink sink;  // filled before it is read

    _text->size    = 0u;
    _text->room    = _room;
    _text->calls   = 0u;
    _text->text[0] = '\0';
    sink.write     = &d_internal_text_writer_take;
    sink.context   = _text;
    d_text_writer_begin(_out,
                        sink);

    return;
}

/*
d_tests_text_writer_room
  - nothing goes to the sink until the room is full, or the writing ends
  - texts of every length about the room's are the same written byte by byte and
    at once
  - a text longer than the room is written whole
  - flushing gives the sink what waits, and writing goes on
*/
bool
d_tests_text_writer_room(void)
{
    static const size_t                        SIZES[7] =
        { 0u, 1u, 2047u, 2048u, 2049u, 4096u, 9001u };
    static struct dj_internal_text_writer_text whole;
    static struct dj_internal_text_writer_text parts;
    static char                                from[D_TESTS_TEXT_WRITER_MOST];
    struct dj_text_writer                      out;  // filled before it is read
    bool                                       same     = true;

    for (size_t at = 0u; at < D_TESTS_TEXT_WRITER_MOST; ++at)
    {
        from[at] = (char)('a' + (char)(at % 23u));
    }

    for (size_t at = 0u; at < 7u; ++at)
    {
        d_internal_text_writer_open(&out,
                                    &whole,
                                    D_TESTS_TEXT_WRITER_MOST);
        d_text_writer_put_bytes(&out,
                                from,
                                SIZES[at]);
        same = ( (d_text_writer_end(&out)) &&
                 (same) );
        d_internal_text_writer_open(&out,
                                    &parts,
                                    D_TESTS_TEXT_WRITER_MOST);

        for (size_t each = 0u; each < SIZES[at]; ++each)
        {
            d_text_writer_put_bytes(&out,
                                    &from[each],
                                    1u);
        }

        same = ( (d_text_writer_end(&out)) &&
                 (same) );
        same = ( (same)                     &&
                 (whole.size == SIZES[at])  &&
                 (parts.size == SIZES[at])  &&
                 (memcmp(whole.text,
                         from,
                         SIZES[at]) == 0)   &&
                 (memcmp(parts.text,
                         from,
                         SIZES[at]) == 0) );
    }

    D_TEST_EXPECT(same);
    d_internal_text_writer_open(&out,
                                &whole,
                                D_TESTS_TEXT_WRITER_MOST);
    d_text_writer_put(&out,
                      "one");
    D_TEST_EXPECT(whole.calls == 0u);
    d_text_writer_flush(&out);
    D_TEST_EXPECT( (whole.calls == 1u) &&
                   (strcmp(whole.text,
                           "one") == 0) );
    d_text_writer_put(&out,
                      " two");
    D_TEST_EXPECT(d_text_writer_end(&out));
    D_TEST_EXPECT(strcmp(whole.text,
                         "one two") == 0);

    return true;
}

/*
d_tests_text_writer_lost
  - the writing ends there: nothing after it is given to the sink
  - the end says so, once for all of it
  - a writer that begins anew has lost nothing
*/
bool
d_tests_text_writer_lost(void)
{
    static struct dj_internal_text_writer_text text;
    static char                                from[5000];
    struct dj_text_writer                      out;  // filled before it is read

    memset(from,
           'x',
           sizeof(from));
    d_internal_text_writer_open(&out,
                                &text,
                                3000u);
    d_text_writer_put_bytes(&out,
                            from,
                            sizeof(from));
    d_text_writer_flush(&out);

    const size_t calls = text.calls;

    d_text_writer_put(&out,
                      "after");
    D_TEST_EXPECT(!d_text_writer_end(&out));
    D_TEST_EXPECT(text.size == 3000u);
    D_TEST_EXPECT(text.calls == calls);
    d_internal_text_writer_open(&out,
                                &text,
                                5u);
    d_text_writer_put(&out,
                      "after");
    D_TEST_EXPECT(d_text_writer_end(&out));
    D_TEST_EXPECT(strcmp(text.text,
                         "after") == 0);

    return true;
}

/*
d_tests_text_writer_numbers
  - whole numbers to the least their type holds
  - a real is as short as reads back exactly
  - a real to a count of decimals has no zeros at its end, and is no less than
    nothing where it is nothing
*/
bool
d_tests_text_writer_numbers(void)
{
    static struct dj_internal_text_writer_text text;
    struct dj_text_writer                      out;  // filled before it is read

    d_internal_text_writer_open(&out,
                                &text,
                                D_TESTS_TEXT_WRITER_MOST);
    d_text_writer_put_integer(&out,
                              0);
    d_text_writer_put(&out,
                      " ");
    d_text_writer_put_integer(&out,
                              -42);
    d_text_writer_put(&out,
                      " ");
    d_text_writer_put_integer(&out,
                              INT64_MIN);
    D_TEST_EXPECT(d_text_writer_end(&out));
    D_TEST_EXPECT(strcmp(text.text,
                         "0 -42 -9223372036854775808") == 0);
    d_internal_text_writer_open(&out,
                                &text,
                                D_TESTS_TEXT_WRITER_MOST);
    d_text_writer_put_real(&out,
                           0.1);
    d_text_writer_put(&out,
                      " ");
    d_text_writer_put_real(&out,
                           1e300);
    d_text_writer_put(&out,
                      " ");
    d_text_writer_put_fixed(&out,
                            12.250001,
                            2);
    d_text_writer_put(&out,
                      " ");
    d_text_writer_put_fixed(&out,
                            3.0,
                            2);
    d_text_writer_put(&out,
                      " ");
    d_text_writer_put_fixed(&out,
                            -0.001,
                            2);
    D_TEST_EXPECT(d_text_writer_end(&out));
    D_TEST_EXPECT(strcmp(text.text,
                         "0.1 1e+300 12.25 3 0") == 0);

    return true;
}
