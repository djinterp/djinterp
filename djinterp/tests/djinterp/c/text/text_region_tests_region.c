/*******************************************************************************
* djinterp [text]                                     text_region_tests_region.c
*
* The text_region suite: every block. A helper checks a region written
* against what is expected, byte for byte with its length, freeing it
* either way.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_region_tests_region.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.20
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./text_region_tests.h"  // corresponding header
// std
#include <stdlib.h>  // free
#include <string.h>  // memcmp, memset, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/text/text_region.h"  // d_text_region_write
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT


/**
 * @brief Writes a region over a text and says whether it is as expected.
 *
 * @param[in] _name      the region's name.
 * @param[in] _text      the text.
 * @param[in] _expected  the region expected.
 * @return true when it is.
 *
 * Both are read by strlen; the length and the terminator are checked with the
 * bytes.
 */
static
bool
d_tests_text_region_gives(
    const char* _name,
    const char* _text,
    const char* _expected
)
{
    size_t      length = 99u;
    char* const out    = d_text_region_write(_name,
                                             strlen(_name),
                                             _text,
                                             strlen(_text),
                                             &length);
    const bool  same   = ( (out != NULL)                  &&
                           (length == strlen(_expected))  &&
                           (memcmp(out,
                                   _expected,
                                   length) == 0)          &&
                           (out[length] == '\0') );

    free(out);

    return same;
}

/**
 * @brief Whether d_text_region_name_ok gives `_ok` for `_name`, read by strlen.
 *
 * @param[in] _name  the name.
 * @param[in] _ok    the answer expected.
 * @return true when it does.
 */
static
bool
d_tests_text_region_name_is(
    const char* _name,
    bool        _ok
)
{
    return d_text_region_name_ok(_name,
                                 strlen(_name)) == _ok;
}

/*
d_tests_text_region_names
  Names the rule takes.
  Tests the following:
  - one byte, a word, and words of `-`, `_`, `.` and `:` between letters
  - bytes past ASCII, which are compared as bytes
  - a name read by its length, though more follows
*/
bool
d_tests_text_region_names(void)
{
    D_TEST_EXPECT(d_tests_text_region_name_is("a",
                                              true));
    D_TEST_EXPECT(d_tests_text_region_name_is("api",
                                              true));
    D_TEST_EXPECT(d_tests_text_region_name_is("gen-2",
                                              true));
    D_TEST_EXPECT(d_tests_text_region_name_is("a-b-c",
                                              true));
    D_TEST_EXPECT(d_tests_text_region_name_is("x.y_z:w",
                                              true));
    D_TEST_EXPECT(d_tests_text_region_name_is("-a",
                                              true));
    D_TEST_EXPECT(d_tests_text_region_name_is("caf\xc3\xa9",
                                              true));
    D_TEST_EXPECT(d_text_region_name_ok("api docs",
                                        3u));

    return true;
}

/*
d_tests_text_region_refusals
  Names the rule refuses, one for each thing it refuses.
  Tests the following:
  - no name, and an empty one
  - a space, a tab, a CR, an LF and `>`, each inside a word
  - a NUL within the length
  - `--` inside a word, and `-` last
*/
bool
d_tests_text_region_refusals(void)
{
    D_TEST_EXPECT(!d_text_region_name_ok(NULL,
                                         3u));
    D_TEST_EXPECT(!d_text_region_name_ok("api",
                                         0u));
    D_TEST_EXPECT(d_tests_text_region_name_is("",
                                              false));
    D_TEST_EXPECT(d_tests_text_region_name_is("a b",
                                              false));
    D_TEST_EXPECT(d_tests_text_region_name_is("a\tb",
                                              false));
    D_TEST_EXPECT(d_tests_text_region_name_is("a\rb",
                                              false));
    D_TEST_EXPECT(d_tests_text_region_name_is("a\nb",
                                              false));
    D_TEST_EXPECT(d_tests_text_region_name_is("a>b",
                                              false));
    D_TEST_EXPECT(!d_text_region_name_ok("a\0b",
                                         3u));
    D_TEST_EXPECT(d_tests_text_region_name_is("a--b",
                                              false));
    D_TEST_EXPECT(d_tests_text_region_name_is("a-",
                                              false));

    return true;
}

/*
d_tests_text_region_markers
  The two markers.
  Tests the following:
  - the begin marker is "<!-- dawk:begin NAME -->\n", byte for byte
  - the end marker is "<!-- dawk:end NAME -->\n", byte for byte
  - each gives its length, without the terminator
*/
bool
d_tests_text_region_markers(void)
{
    char out[64] = {0};

    memset(out,
           'x',
           sizeof(out));
    D_TEST_EXPECT(d_text_region_begin("gen",
                                      3u,
                                      out,
                                      sizeof(out)) ==
                  strlen("<!-- dawk:begin gen -->\n"));
    D_TEST_EXPECT(strcmp(out,
                         "<!-- dawk:begin gen -->\n") == 0);

    memset(out,
           'x',
           sizeof(out));
    D_TEST_EXPECT(d_text_region_end("gen",
                                    3u,
                                    out,
                                    sizeof(out)) ==
                  strlen("<!-- dawk:end gen -->\n"));
    D_TEST_EXPECT(strcmp(out,
                         "<!-- dawk:end gen -->\n") == 0);

    return true;
}

/*
d_tests_text_region_marker_room
  Markers and the room given for them.
  Tests the following:
  - with no buffer and no room, a marker is measured
  - with room for the marker but not its terminator, nothing is written
  - with room for both, exactly, it is written
  - a bad name gives 0, and nothing is written
*/
bool
d_tests_text_region_marker_room(void)
{
    const size_t n = strlen("<!-- dawk:begin gen -->\n");
    char         out[64] = {0};

    D_TEST_EXPECT(d_text_region_begin("gen",
                                      3u,
                                      NULL,
                                      0u) == n);
    D_TEST_EXPECT(d_text_region_end("gen",
                                    3u,
                                    NULL,
                                    0u) ==
                  strlen("<!-- dawk:end gen -->\n"));

    memset(out,
           'x',
           sizeof(out));
    D_TEST_EXPECT(d_text_region_begin("gen",
                                      3u,
                                      out,
                                      n) == n);
    D_TEST_EXPECT(out[0] == 'x');
    D_TEST_EXPECT(d_text_region_begin("gen",
                                      3u,
                                      out,
                                      n + 1u) == n);
    D_TEST_EXPECT( (memcmp(out,
                           "<!-- dawk:begin gen -->\n",
                           n) == 0) &&
                   (out[n] == '\0') );

    memset(out,
           'x',
           sizeof(out));
    D_TEST_EXPECT(d_text_region_begin("a-",
                                      2u,
                                      out,
                                      sizeof(out)) == 0u);
    D_TEST_EXPECT(d_text_region_end("a b",
                                    3u,
                                    out,
                                    sizeof(out)) == 0u);
    D_TEST_EXPECT(out[0] == 'x');

    return true;
}

/*
d_tests_text_region_write
  Whole regions.
  Tests the following:
  - text without a final line ending gets one before the end marker
  - text with one, LF or CR LF, gets none
  - no text puts the end marker straight after the begin marker
  - the name is read by its length
*/
bool
d_tests_text_region_write(void)
{
    size_t length = 99u;

    D_TEST_EXPECT(d_tests_text_region_gives("gen",
                                            "a\nb",
                                            "<!-- dawk:begin gen -->\n" "a\nb\n"
                                            "<!-- dawk:end gen -->\n"));
    D_TEST_EXPECT(d_tests_text_region_gives("gen",
                                            "a\nb\n",
                                            "<!-- dawk:begin gen -->\n" "a\nb\n"
                                            "<!-- dawk:end gen -->\n"));
    D_TEST_EXPECT(d_tests_text_region_gives("gen",
                                            "a\r\n",
                                            "<!-- dawk:begin gen -->\n" "a\r\n"
                                            "<!-- dawk:end gen -->\n"));
    D_TEST_EXPECT(d_tests_text_region_gives("gen",
                                            "",
                                            "<!-- dawk:begin gen -->\n"
                                            "<!-- dawk:end gen -->\n"));

    char* out = d_text_region_write("api docs",
                                    3u,
                                    NULL,
                                    0u,
                                    &length);
    D_TEST_EXPECT( (out != NULL)                             &&
                   (strcmp(out,
                           "<!-- dawk:begin api -->\n"
                           "<!-- dawk:end api -->\n") == 0)  &&
                   (length == strlen(out)) );
    free(out);

    return true;
}

/*
d_tests_text_region_write_refused
  Regions refused.
  Tests the following:
  - a bad name gives NULL, its length 0
  - NULL text with a length gives NULL
  - the length may be NULL
*/
bool
d_tests_text_region_write_refused(void)
{
    size_t length = 99u;

    D_TEST_EXPECT(d_text_region_write("two words",
                                      9u,
                                      "x",
                                      1u,
                                      &length) == NULL);
    D_TEST_EXPECT(length == 0u);
    length = 99u;
    D_TEST_EXPECT(d_text_region_write("gen",
                                      3u,
                                      NULL,
                                      1u,
                                      &length) == NULL);
    D_TEST_EXPECT(length == 0u);
    D_TEST_EXPECT(d_text_region_write("gen-",
                                      4u,
                                      "x",
                                      1u,
                                      NULL) == NULL);

    return true;
}
