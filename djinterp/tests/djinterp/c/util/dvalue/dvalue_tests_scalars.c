/*******************************************************************************
* djinterp [utility]                                      dvalue_tests_scalars.c
*
* The dvalue suite's scalars: nothing, truth values, integers, reals, text and
* its UTF-8 rule, bytes, and hosts' objects.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dvalue/dvalue_tests_scalars.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dvalue_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"              // dj_value
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MIN


/**
 * @brief A host's hook, giving an object's text.
 *
 * @param[in]  _object      the object, a C string.
 * @param[in]  _user        unused.
 * @param[out] _out_length  receives the text's length.
 * @return the text; NULL for a NULL object.
 *
 * The object is a C string; a NULL object has no text.
 */
static
const char*
d_tests_dvalue_host_text(
    void*   _object,
    void*   _user,
    size_t* _out_length
)
{
    (void)_user;

    if (!_object)
    {
        return NULL;
    }

    *_out_length = strlen((const char*)_object);

    return (const char*)_object;
}

/**
 * @brief Whether `_length` bytes of `_text` are refused, a value holding "kept"
 *        left as it was.
 *
 * @param[in] _text    the bytes.
 * @param[in] _length  how many.
 * @return true when they are.
 */
static
bool
d_tests_dvalue_refuses(
    const char* _text,
    size_t      _length
)
{
    size_t      length = 0u;
    const char* kept   = NULL;
    bool        ok     = false;

    struct dj_value value;  // filled before it is read
    d_value_init(&value);
    ok = d_value_set_text(&value,
                          "kept",
                          4u);

    if (ok)
    {
        ok   = !d_value_set_text(&value,
                                 _text,
                                 _length);
        kept = d_value_text(&value,
                            &length);
        ok   = ( (ok)            &&
                 (kept != NULL)  &&
                 (length == 4u)  &&
                 (memcmp(kept,
                         "kept",
                         4u) == 0) );
    }

    d_value_clear(&value);

    return ok;
}

/*
d_tests_dvalue_nothing
  Nothing, as a value starts and as every tag clears to.
  Tests the following:
  - d_value_init makes nothing; d_value_tag of NULL is nothing
  - each tag set, then cleared, is nothing again
  - init, clear and the setters take NULL without effect
*/
bool
d_tests_dvalue_nothing(void)
{
    struct dj_value_extern host = { NULL, NULL, NULL };

    struct dj_value value;  // filled before it is read
    d_value_init(&value);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_NONE);
    D_TEST_EXPECT(d_value_tag(NULL) == D_VALUE_NONE);

    d_value_set_boolean(&value,
                        true);
    d_value_clear(&value);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_NONE);

    D_TEST_REQUIRE(d_value_set_text(&value,
                                    "a",
                                    1u));
    d_value_clear(&value);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_NONE);

    D_TEST_REQUIRE(d_value_set_list(&value));
    D_TEST_REQUIRE(d_value_list_push(&value) != NULL);
    d_value_clear(&value);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_NONE);

    D_TEST_REQUIRE(d_value_set_table(&value));
    D_TEST_REQUIRE(d_value_table_insert(&value,
                                        "k",
                                        1u) != NULL);
    d_value_clear(&value);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_NONE);

    d_value_set_extern(&value,
                       &host);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_EXTERN);
    d_value_clear(&value);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_NONE);

    d_value_init(NULL);
    d_value_clear(NULL);
    d_value_set_integer(NULL,
                        1);
    D_TEST_EXPECT(!d_value_set_text(NULL,
                                    "a",
                                    1u));
    D_TEST_EXPECT(!d_value_set_list(NULL));

    return true;
}

/*
d_tests_dvalue_numbers
  Truth values, integers and reals, each read by its own reader.
  Tests the following:
  - each reads back what was set, at its extremes
  - a reader of another tag gives false and leaves its output as it was
  - an integer is not read as a real, nor a real as an integer
  - a reader takes a NULL output, to ask only the tag
*/
bool
d_tests_dvalue_numbers(void)
{
    bool    truth = false;
    int64_t whole = 0;
    double  real  = 0.0;

    struct dj_value value;  // filled before it is read
    d_value_init(&value);

    d_value_set_boolean(&value,
                        true);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_BOOLEAN);
    D_TEST_EXPECT( (d_value_get_boolean(&value,
                                        &truth)) &&
                   (truth) );
    D_TEST_EXPECT(!d_value_get_integer(&value,
                                       &whole));

    d_value_set_integer(&value,
                        INT64_MIN);
    D_TEST_EXPECT( (d_value_get_integer(&value,
                                        &whole)) &&
                   (whole == INT64_MIN) );
    d_value_set_integer(&value,
                        INT64_MAX);
    D_TEST_EXPECT( (d_value_get_integer(&value,
                                        &whole)) &&
                   (whole == INT64_MAX) );

    real = 9.5;
    D_TEST_EXPECT(!d_value_get_real(&value,
                                    &real));
    D_TEST_EXPECT(real == 9.5);
    D_TEST_EXPECT(d_value_get_integer(&value,
                                      NULL));

    d_value_set_real(&value,
                     2.5);
    D_TEST_EXPECT( (d_value_get_real(&value,
                                     &real)) &&
                   (real == 2.5) );
    whole = 7;
    D_TEST_EXPECT(!d_value_get_integer(&value,
                                       &whole));
    D_TEST_EXPECT(whole == 7);
    D_TEST_EXPECT(!d_value_get_boolean(&value,
                                       &truth));
    D_TEST_EXPECT(d_value_text(&value,
                               NULL) == NULL);

    d_value_clear(&value);

    return true;
}

/*
d_tests_dvalue_text
  Text, copied in.
  Tests the following:
  - ASCII, two-, three- and four-byte characters, and NUL, all kept
  - the text is NUL-terminated after its length
  - empty text is text, its pointer not NULL
  - text set from the value's own text
  - a value that is not text gives NULL and a length of 0
*/
bool
d_tests_dvalue_text(void)
{
    static const char mixed[] = "a\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80\0z";
    size_t            length  = 99u;
    const char*       text    = NULL;

    struct dj_value value;  // filled before it is read
    d_value_init(&value);

    D_TEST_REQUIRE(d_value_set_text(&value,
                                    mixed,
                                    sizeof(mixed) - 1u));
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_TEXT);
    text = d_value_text(&value,
                        &length);
    D_TEST_EXPECT( (text != NULL)                  &&
                   (length == sizeof(mixed) - 1u)  &&
                   (memcmp(text,
                           mixed,
                           length) == 0)           &&
                   (text[length] == '\0') );

    D_TEST_REQUIRE(d_value_set_text(&value,
                                    "",
                                    0u));
    text = d_value_text(&value,
                        &length);
    D_TEST_EXPECT( (text != NULL)  &&
                   (length == 0u)  &&
                   (text[0] == '\0') );
    D_TEST_REQUIRE(d_value_set_text(&value,
                                    NULL,
                                    0u));
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_TEXT);

    // its own text, the middle of it
    D_TEST_REQUIRE(d_value_set_text(&value,
                                    "abcdef",
                                    6u));
    text = d_value_text(&value,
                        NULL);
    D_TEST_REQUIRE(d_value_set_text(&value,
                                    text + 2,
                                    3u));
    text = d_value_text(&value,
                        &length);
    D_TEST_EXPECT( (length == 3u) &&
                   (memcmp(text,
                           "cde",
                           4u) == 0) );

    d_value_set_integer(&value,
                        1);
    length = 99u;
    D_TEST_EXPECT(d_value_text(&value,
                               &length) == NULL);
    D_TEST_EXPECT(length == 0u);

    d_value_clear(&value);

    return true;
}

/*
d_tests_dvalue_text_refused
  What is not UTF-8, one of each.
  Tests the following:
  - a continuation byte alone, and a lead byte that is never used
  - overlong forms of two, three and four bytes
  - a surrogate, and a character past U+10FFFF
  - a character cut short by the text's end
  - NULL text with a length
  - each time, the value as it was
*/
bool
d_tests_dvalue_text_refused(void)
{
    D_TEST_EXPECT(d_tests_dvalue_refuses("\x80",
                                         1u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("a\xbf" "b",
                                         3u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xff",
                                         1u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xf5\x80\x80\x80",
                                         4u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xc0\x80",
                                         2u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xc1\xbf",
                                         2u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xe0\x80\x80",
                                         3u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xf0\x80\x80\x80",
                                         4u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xed\xa0\x80",
                                         3u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xf4\x90\x80\x80",
                                         4u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xe2\x82",
                                         2u));
    D_TEST_EXPECT(d_tests_dvalue_refuses("\xe2\x28\xa1",
                                         3u));
    D_TEST_EXPECT(d_tests_dvalue_refuses(NULL,
                                         1u));

    // the edges taken: U+007F, U+0080, U+D7FF, U+E000, U+10FFFF
    D_TEST_EXPECT(!d_tests_dvalue_refuses("\x7f",
                                          1u));
    D_TEST_EXPECT(!d_tests_dvalue_refuses("\xc2\x80",
                                          2u));
    D_TEST_EXPECT(!d_tests_dvalue_refuses("\xed\x9f\xbf",
                                          3u));
    D_TEST_EXPECT(!d_tests_dvalue_refuses("\xee\x80\x80",
                                          3u));
    D_TEST_EXPECT(!d_tests_dvalue_refuses("\xf4\x8f\xbf\xbf",
                                          4u));

    return true;
}

/*
d_tests_dvalue_bytes
  Bytes, copied in, unchecked.
  Tests the following:
  - bytes that are not UTF-8 are kept as they are
  - an empty bytes value gives a pointer, never NULL
  - bytes are not text, and text is not bytes
*/
bool
d_tests_dvalue_bytes(void)
{
    static const uint8_t raw[]  = { 0xffu, 0x00u, 0xc0u, 0x80u };
    size_t               length = 99u;
    const uint8_t*       bytes  = NULL;

    struct dj_value value;  // filled before it is read
    d_value_init(&value);

    D_TEST_REQUIRE(d_value_set_bytes(&value,
                                     raw,
                                     sizeof(raw)));
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_BYTES);
    bytes = d_value_bytes(&value,
                          &length);
    D_TEST_EXPECT( (bytes != NULL)          &&
                   (length == sizeof(raw))  &&
                   (memcmp(bytes,
                           raw,
                           length) == 0) );
    D_TEST_EXPECT(d_value_text(&value,
                               NULL) == NULL);

    D_TEST_REQUIRE(d_value_set_bytes(&value,
                                     NULL,
                                     0u));
    bytes = d_value_bytes(&value,
                          &length);
    D_TEST_EXPECT( (bytes != NULL) &&
                   (length == 0u) );
    D_TEST_EXPECT(!d_value_set_bytes(&value,
                                     NULL,
                                     2u));
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_BYTES);

    D_TEST_REQUIRE(d_value_set_text(&value,
                                    "t",
                                    1u));
    D_TEST_EXPECT(d_value_bytes(&value,
                                &length) == NULL);
    D_TEST_EXPECT(length == 0u);

    d_value_clear(&value);

    return true;
}

/*
d_tests_dvalue_extern
  A host's object, held without being owned.
  Tests the following:
  - its text comes through its hook, with its length
  - an object without a hook, or whose hook gives none, has no text, length 0
  - no host given makes nothing
*/
bool
d_tests_dvalue_extern(void)
{
    char                   name[] = "node";
    struct dj_value_extern host   = { name, NULL, d_tests_dvalue_host_text };
    struct dj_value_extern bare   = { name, NULL, NULL };
    struct dj_value_extern empty  = { NULL, NULL, d_tests_dvalue_host_text };
    size_t                 length = 0u;
    const char*            text   = NULL;

    struct dj_value value;  // filled before it is read
    d_value_init(&value);

    d_value_set_extern(&value,
                       &host);
    text = d_value_text(&value,
                        &length);
    D_TEST_EXPECT( (text == name) &&
                   (length == 4u) );

    d_value_set_extern(&value,
                       &bare);
    length = 99u;
    D_TEST_EXPECT(d_value_text(&value,
                               &length) == NULL);
    D_TEST_EXPECT(length == 0u);

    d_value_set_extern(&value,
                       &empty);
    length = 99u;
    D_TEST_EXPECT(d_value_text(&value,
                               &length) == NULL);
    D_TEST_EXPECT(length == 0u);

    d_value_set_extern(&value,
                       NULL);
    D_TEST_EXPECT(d_value_tag(&value) == D_VALUE_NONE);

    // the object is the host's: clearing leaves it
    d_value_set_extern(&value,
                       &host);
    d_value_clear(&value);
    D_TEST_EXPECT(strlen(name) == 4u);

    return true;
}
