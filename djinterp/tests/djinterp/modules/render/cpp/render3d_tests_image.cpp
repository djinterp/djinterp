/*******************************************************************************
* djinterp [render]                                     render3d_tests_image.cpp
*
* Unit tests for render3d's pictures: bytes and light, making a picture smaller,
* and textures.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_image.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "render3d_tests.hpp"  // corresponding header


namespace djinterp
{
namespace testing
{

/*
tests_image_codes
  a byte turned to light and back is the same byte
  Tests the following:
  - each of the 256 bytes comes back
  - no light and less is 0; full light and more is 255; no number is 0
  - the tables rise
*/
bool
tests_image_codes()
{
    const auto& light = r3::decode_table();
    bool        same  = true;
    bool        rises = true;

    for (std::size_t i = 0; i < light.size(); ++i)
    {
        same = ( (same) &&
                 (r3::encode_byte(static_cast<double>(light[i])) == i) );

        // the first has none before it
        if (i > 0u)
        {
            rises = ( (rises) &&
                      (light[i] > light[i - 1u]) );
        }
    }

    // each byte comes back
    D_TEST_EXPECT(same);

    // a larger byte is more light
    D_TEST_EXPECT(rises);

    // no light is 0
    D_TEST_EXPECT(r3::encode_byte(-1.0) == 0u);
    D_TEST_EXPECT(r3::encode_byte(0.0) == 0u);

    // full light and more is 255
    D_TEST_EXPECT(r3::encode_byte(1.0) == 255u);
    D_TEST_EXPECT(r3::encode_byte(7.5) == 255u);

    // no number is 0
    D_TEST_EXPECT(r3::encode_byte(std::nan("")) == 0u);

    return true;
}

/*
tests_image_shrunk
  a picture made smaller has the average of each block
  Tests the following:
  - a block of one colour keeps it
  - what is see-through counts by its opacity, and lends no colour
  - rows and columns that fill no block are left out
*/
bool
tests_image_shrunk()
{
    r3::DImage picture = r3::make_image(5,
                                        4);

    // the first block: red, and three pixels of green that do not show
    picture.m_pixels[0] = 200u;
    picture.m_pixels[3] = 255u;
    picture.m_pixels[5] = 90u;

    // the second: grey throughout
    for (std::size_t i = 0; i < 4; ++i)
    {
        const std::size_t at = ((i / 2u) * 5u + 2u + i % 2u) * 4u;

        picture.m_pixels[at]      = 60u;
        picture.m_pixels[at + 1u] = 60u;
        picture.m_pixels[at + 2u] = 60u;
        picture.m_pixels[at + 3u] = 255u;
    }

    const r3::DImage small = r3::shrunk(picture,
                                        2);

    // half the size, the odd column left out
    D_TEST_EXPECT(small.m_width == 2u);
    D_TEST_EXPECT(small.m_height == 2u);

    // the two pixels it speaks of
    if (small.m_pixels.size() < 8u)
    {
        return false;
    }

    // what does not show lends no colour
    D_TEST_EXPECT(small.m_pixels[0] == 200u);
    D_TEST_EXPECT(small.m_pixels[1] == 0u);

    // a quarter covered is a quarter opaque
    D_TEST_EXPECT(small.m_pixels[3] == 64u);

    // one colour stays that colour
    D_TEST_EXPECT(small.m_pixels[4] == 60u);
    D_TEST_EXPECT(small.m_pixels[7] == 255u);

    return true;
}

/*
tests_image_texel
  a texture's colour at a place
  Tests the following:
  - u goes across and v down, from the first row
  - it repeats, below 0 too
  - a picture without pixels is white
*/
bool
tests_image_texel()
{
    r3::DImage map  = r3::make_image(2,
                                     2);

    // one channel lit in each pixel: red, green, blue, and none
    map.m_pixels[0]  = 255u;
    map.m_pixels[5]  = 255u;
    map.m_pixels[10] = 255u;

    const vec3 red(1.0,
                   0.0,
                   0.0);
    const vec3 green(0.0,
                     1.0,
                     0.0);
    const vec3 blue(0.0,
                    0.0,
                    1.0);

    // the first pixel is at the top left
    D_TEST_EXPECT(near_vec(r3::texel(map,
                                     0.25,
                                     0.25),
                           red));

    // u goes across
    D_TEST_EXPECT(near_vec(r3::texel(map,
                                     0.75,
                                     0.25),
                           green));

    // v goes down
    D_TEST_EXPECT(near_vec(r3::texel(map,
                                     0.25,
                                     0.75),
                           blue));

    // it repeats
    D_TEST_EXPECT(near_vec(r3::texel(map,
                                     5.25,
                                     -2.75),
                           red));

    // without pixels it is white
    D_TEST_EXPECT(near_vec(r3::texel(r3::DImage(),
                                     0.5,
                                     0.5),
                           vec3(1.0,
                                1.0,
                                1.0)));

    return true;
}

/*
tests_image_tinted
  a picture multiplied by a colour
  Tests the following:
  - white leaves every byte as it was
  - each channel is multiplied as light, and the alpha is not
  - a product past full light is full light
*/
bool
tests_image_tinted()
{
    r3::DImage picture = r3::make_image(16,
                                        16);

    // each byte once in each channel
    for (std::size_t i = 0; i < picture.m_pixels.size(); ++i)
    {
        picture.m_pixels[i] = static_cast<re_std::uint8_t>(i / 4u);
    }

    const r3::DImage same = r3::tinted(picture,
                                       vec3(1.0,
                                            1.0,
                                            1.0));
    const r3::DImage dyed = r3::tinted(picture,
                                       vec3(0.5,
                                            0.0,
                                            3.0));

    // white changes nothing
    D_TEST_EXPECT(same.m_pixels == picture.m_pixels);

    // half the light of white is 188, not 128
    D_TEST_EXPECT(dyed.m_pixels[255u * 4u] == 188u);

    // no light at all
    D_TEST_EXPECT(dyed.m_pixels[255u * 4u + 1u] == 0u);

    // three times the light of 188 is more than there is
    D_TEST_EXPECT(dyed.m_pixels[188u * 4u + 2u] == 255u);

    // the alpha stays
    D_TEST_EXPECT(dyed.m_pixels[77u * 4u + 3u] == 77u);

    return true;
}

}  // namespace testing
}  // namespace djinterp
