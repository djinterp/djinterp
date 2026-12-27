/*******************************************************************************
* djinterp [utility]                                          color_tests_text.c
*
* The color suite, block "text": colors written as text, and read back.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/color/color_tests_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./color_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strcmp, strlen
// tested
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"   // d_color_rgba_u8_equal
#include "../../../../../inc/djinterp/c/util/color/color_text.h"  // d_color_rgba_u8_read_text
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint8_t


/*
d_tests_color_text_written
  - small letters, two for each part, and no alpha where there is nothing to say
  - the longest is as long as its room
*/
bool
d_tests_color_text_written(void)
{
    char text[D_COLOR_TEXT_MAX];  // filled before it is read

    D_TEST_EXPECT(d_color_rgba_u8_write_text(
                      d_color_rgba_u8_from_rgb_hex(0x4FB30Au),
                      text) == 7u);
    D_TEST_EXPECT(strcmp(text,
                         "#4fb30a") == 0);
    D_TEST_EXPECT(d_color_rgba_u8_write_text(d_color_rgba_u8_make(1u,
                                                                  2u,
                                                                  0xF3u,
                                                                  4u),
                                             text) == (D_COLOR_TEXT_MAX - 1u));
    D_TEST_EXPECT(strcmp(text,
                         "#0102f304") == 0);

    return true;
}

/*
d_tests_color_text_read
  - every value of a part comes back, alone and with an alpha
  - letters may be large
  - what is too short, too long, without its mark or with another letter is
    refused, and nothing is changed
*/
bool
d_tests_color_text_read(void)
{
    static const char* const      NONE[7] =
        { "", "#", "4fb30a", "#4fb30", "#4fb30a1", "#4fb30a112", "#4fb30g" };
    const struct dj_color_rgba_u8 was     = d_color_rgba_u8_make(9u,
                                                                 8u,
                                                                 7u,
                                                                 6u);
    struct dj_color_rgba_u8       color   = was;
    // filled before it is read
    char                          text[D_COLOR_TEXT_MAX];
    bool                          same    = true;

    for (uint32_t at = 0u; at < 256u; ++at)
    {
        const struct dj_color_rgba_u8 every = d_color_rgba_u8_make(
                                                  (uint8_t)at,
                                                  (uint8_t)(255u - at),
                                                  (uint8_t)(at ^ 0x55u),
                                                  (uint8_t)at);
        const size_t                  size  = d_color_rgba_u8_write_text(every,
                                                                         text);

        same = ( (same)                               &&
                 (d_color_rgba_u8_read_text(text,
                                            size,
                                            &color))  &&
                 (d_color_rgba_u8_equal(color,
                                        every)) );
    }

    D_TEST_EXPECT(same);
    D_TEST_EXPECT(d_color_rgba_u8_read_text("#ABCDEF",
                                            7u,
                                            &color));
    D_TEST_EXPECT( (color.r == 0xABu)  &&
                   (color.g == 0xCDu)  &&
                   (color.b == 0xEFu)  &&
                   (color.a == 255u) );
    color = was;

    for (uint32_t at = 0u; at < 7u; ++at)
    {
        const char* const none = NONE[at];

        D_TEST_EXPECT(!d_color_rgba_u8_read_text(none,
                                                 strlen(none),
                                                 &color));
    }

    D_TEST_EXPECT(!d_color_rgba_u8_read_text(NULL,
                                             0u,
                                             &color));
    D_TEST_EXPECT(d_color_rgba_u8_equal(color,
                                        was));

    return true;
}
