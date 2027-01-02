/*******************************************************************************
* djinterp [utility]                                     color_rgba_u8_tests.cpp
*
* The tests of an 8-bit color's suite, one after another.
*
*
* requires:  C++14 <--> C++26
* path:      /tests/djinterp/cpp/util/color/color_rgba_u8_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./color_rgba_u8_tests.hpp"  // corresponding header

// djinterp
#include "../../../../../inc/djinterp/cpp/util/color/color_rgba_u8.hpp"  // tested
// std
#include <type_traits>  // std::is_trivially_copyable


using ::djinterp::DRgbaU8;

NS_DJINTERP
NS_TESTING

/*
tests_color_rgba_u8_type
  Tests the following:
  - it is as large as the C struct, and is copied as that is
  - it is made of one, and is one where one is asked for
  - it is made at compile time, by its parts and by its number
*/
bool
tests_color_rgba_u8_type()
{
    constexpr DRgbaU8       color = DRgbaU8::hex(0x4FB30Au);
    const dj_color_rgba_u8& pod   = color;

    constexpr bool opaque = (DRgbaU8(1u,
                                     2u,
                                     3u) == DRgbaU8(1u,
                                                    2u,
                                                    3u,
                                                    255u));

    D_STATIC_ASSERT(opaque,
                    "a color is opaque unless it is said not to be");
    D_TEST_EXPECT(sizeof(DRgbaU8) == sizeof(dj_color_rgba_u8));
    D_TEST_EXPECT(std::is_trivially_copyable<DRgbaU8>::value);
    D_TEST_EXPECT( (pod.r == 0x4Fu)  &&
                   (pod.g == 0xB3u)  &&
                   (pod.b == 0x0Au)  &&
                   (pod.a == 255u) );
    D_TEST_EXPECT( (DRgbaU8(pod) == color) &&
                   (DRgbaU8(1u,
                            2u,
                            3u,
                            4u) != DRgbaU8(1u,
                                           2u,
                                           3u)) );
    D_TEST_EXPECT(DRgbaU8() == DRgbaU8(0u,
                                       0u,
                                       0u));

    return true;
}

/*
tests_color_rgba_u8_asked
  Tests the following:
  - mixed, lighter, thinner, and by how it looks
  - how it stands out, how far off another is, and which reads on it
  - as light it has what sRGB's curve says: a fifth for the grey half way
    along the numbers; and half of the light is written 188
  - to linear light and back is itself, for every value a part has
*/
bool
tests_color_rgba_u8_asked()
{
    const DRgbaU8 a    = DRgbaU8::hex(0x1F7A6Bu);
    const DRgbaU8 b    = DRgbaU8::hex(0xC03020u);
    bool          same = true;

    D_TEST_EXPECT(::d_color_rgba_u8_equal(a.mix(b,
                                                0.3),
                                          ::d_color_rgba_u8_mix(a,
                                                                b,
                                                                0.3)));
    D_TEST_EXPECT(::d_color_rgba_u8_equal(a.lighten(12.0),
                                          ::d_color_rgba_u8_lighten(a,
                                                                    12.0)));
    D_TEST_EXPECT(a.with_alpha(0.25).a == 64u);
    D_TEST_EXPECT(::d_color_rgba_u8_equal(DRgbaU8::lch(68.0,
                                                       34.0,
                                                       20.0),
                                          ::d_color_rgba_u8_from_lch(68.0,
                                                                     34.0,
                                                                     20.0,
                                                                     1.0)));
    D_TEST_EXPECT( (a.contrast(b) == ::d_color_rgba_u8_contrast(a,
                                                                b)) &&
                   (a.distance(b) == ::d_color_rgba_u8_distance(a,
                                                                b)) );
    D_TEST_EXPECT(a.readable(DRgbaU8::hex(0xFFFFFFu),
                             DRgbaU8()) == DRgbaU8::hex(0xFFFFFFu));
    D_TEST_EXPECT( (DRgbaU8::hex(0x808080u).linear().r > 0.21585f)  &&
                   (DRgbaU8::hex(0x808080u).linear().r < 0.21587f)  &&
                   (DRgbaU8::hex(0x808080u).linear().a == 1.0f) );
    D_TEST_EXPECT(DRgbaU8::from_linear(DRgba(0.5f,
                                             0.5f,
                                             0.5f,
                                             1.0f)) ==
                  DRgbaU8::hex(0xBCBCBCu));

    for (unsigned at = 0u; at < 256u; ++at)
    {
        const DRgbaU8 each(static_cast<unsigned char>(at),
                           static_cast<unsigned char>(255u - at),
                           100u,
                           255u);

        same = ( (same) &&
                 (DRgbaU8::from_linear(each.linear()) == each) );
    }

    D_TEST_EXPECT(same);

    return true;
}

/*
tests_color_rgba_u8_text
  Tests the following:
  - text of six digits, or eight where it is not opaque
  - a text that is no color leaves what was there
*/
bool
tests_color_rgba_u8_text()
{
    DRgbaU8 color(9u,
                  8u,
                  7u);

    D_TEST_EXPECT(DRgbaU8::hex(0x4FB30Au).text() == "#4fb30a");
    D_TEST_EXPECT(DRgbaU8(1u,
                          2u,
                          3u,
                          4u).text() == "#01020304");
    D_TEST_EXPECT(!DRgbaU8::from_text("#12345",
                                      color));
    D_TEST_EXPECT(color == DRgbaU8(9u,
                                   8u,
                                   7u));
    D_TEST_EXPECT( (DRgbaU8::from_text("#ABCDEF80",
                                       color)) &&
                   (color == DRgbaU8(0xABu,
                                     0xCDu,
                                     0xEFu,
                                     0x80u)) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
