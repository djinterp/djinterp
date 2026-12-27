/*******************************************************************************
* djinterp [render]                                                    image.hpp
*
* A picture in memory, and the curve between its bytes and linear light.
*   DImage is what draw makes and what a surface's texture is: eight bits a
* channel, four channels a pixel, rows from the top. Its colour is sRGB, as a
* screen takes it and a PNG file holds it; light is reckoned in linear colour,
* so a byte is decoded before it is used and a result encoded after. Both ways
* go through a table, filled once from the color module's own transfer
* functions.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. make_image gives an empty picture;
* texel reads one as a texture, linear and repeating; encode_byte writes a
* linear channel. tinted multiplies a whole picture by a colour, as a surface's
* colour does its texture.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/image.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PICTURES
    --------
    1.  The type
         1.  DImage
         2.  make_image
    2.  Size
         1.  shrunk
2.  COLOUR
    ------
    1.  Tables
         1.  decode_table
         2.  encode_steps
         3.  encode_table
    2.  Channels and texels
         1.  encode_byte
         2.  texel
    3.  By the curve itself
         1.  encode_channel
         2.  tinted
*/

#ifndef DJINTERP_RENDER_IMAGE_HPP
#define DJINTERP_RENDER_IMAGE_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <array>    // std::array
#include <cmath>    // std::floor
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../../c/util/color/color_rgb.h"         // the sRGB curve
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  PICTURES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DImage
//   struct: a picture of m_width by m_height pixels, rows from the top, four
// bytes each: sRGB red, green and blue, and an alpha the colour is not
// multiplied by.
struct DImage
{
    std::size_t                  m_width  = 0;
    std::size_t                  m_height = 0;
    std::vector<re_std::uint8_t> m_pixels;
};

// 1.1.2
// make_image
/**
 * @brief An empty picture: every pixel black and see-through.
 *
 * @param[in] _width   its width in pixels.
 * @param[in] _height  its height.
 * @return the picture.
 */
D_NODISCARD inline
DImage
make_image(
    std::size_t _width,
    std::size_t _height
)
{
    DImage result;

    result.m_width  = _width;
    result.m_height = _height;
    result.m_pixels.assign(_width * _height * 4u,
                           static_cast<re_std::uint8_t>(0));

    return result;
}

// 1.2    Size
//------------------------------------------------------------------------------
// 1.2.1
// shrunk
/**
 * @brief A picture made smaller by a whole factor: smooth edges for one that
 *        was drawn larger than it is shown.
 *
 * @param[in] _image  the picture.
 * @param[in] _times  how many of its pixels, across and down, become one; 0
 *                    counts as 1.
 * @return the smaller picture: each pixel the mean of those it stands for, in
 *         which see-through ones add no colour. Rows and columns past the last
 *         whole pixel are left out.
 */
D_NODISCARD inline
DImage
shrunk(
    const DImage& _image,
    std::size_t   _times
)
{
    const std::size_t times  = (_times == 0u) ? 1u : _times;
    DImage            result = make_image(_image.m_width / times,
                                          _image.m_height / times);

    for (std::size_t i = 0; i < result.m_width * result.m_height; ++i)
    {
        const std::size_t left   = (i % result.m_width) * times;
        const std::size_t top    = (i / result.m_width) * times;
        std::size_t       sum[4] = { 0u, 0u, 0u, 0u };

        // the pixels it stands for, each as strong as it is opaque
        for (std::size_t j = 0; j < times * times; ++j)
        {
            const std::size_t x     = left + j % times;
            const std::size_t y     = top + j / times;
            const std::size_t at    = (y * _image.m_width + x) * 4u;
            const std::size_t alpha = _image.m_pixels[at + 3u];

            sum[0] += _image.m_pixels[at] * alpha;
            sum[1] += _image.m_pixels[at + 1u] * alpha;
            sum[2] += _image.m_pixels[at + 2u] * alpha;
            sum[3] += alpha;
        }

        // nothing there at all
        if (sum[3] == 0u)
        {
            continue;
        }

        const std::size_t count = times * times;

        for (std::size_t j = 0; j < 3; ++j)
        {
            result.m_pixels[i * 4u + j] = static_cast<re_std::uint8_t>(
                (sum[j] + sum[3] / 2u) / sum[3]);
        }

        result.m_pixels[i * 4u + 3u] = static_cast<re_std::uint8_t>(
            (sum[3] + count / 2u) / count);
    }

    return result;
}


//==============================================================================
// 2.  COLOUR
//==============================================================================

// 2.1    Tables
//------------------------------------------------------------------------------
// 2.1.1
// decode_table
/**
 * @brief The linear light of each of the 256 sRGB bytes.
 *
 * @return the table, filled at the first call.
 */
D_NODISCARD inline
const std::array<float, 256>&
decode_table()
{
    static const std::array<float, 256> TABLE = []()
    {
        std::array<float, 256> table{};

        for (std::size_t i = 0; i < table.size(); ++i)
        {
            const float channel = static_cast<float>(i) / 255.0f;

            table[i] = d_color_srgb_to_linear_component(channel);
        }

        return table;
    }();

    return TABLE;
}

// 2.1.2
// encode_steps
//   constant: how many equal steps of linear light encode_table tells apart
// between black and white: enough that no byte is skipped.
D_CONSTEXPR_INLINE_VAR std::size_t encode_steps = 4095;

// 2.1.3
// encode_table
/**
 * @brief The sRGB byte of each step of linear light.
 *
 * @return the table, filled at the first call.
 */
D_NODISCARD inline
const std::array<re_std::uint8_t, encode_steps + 1>&
encode_table()
{
    static const std::array<re_std::uint8_t, encode_steps + 1> TABLE = []()
    {
        std::array<re_std::uint8_t, encode_steps + 1> table{};

        for (std::size_t i = 0; i < table.size(); ++i)
        {
            const float light   = static_cast<float>(i) /
                                  static_cast<float>(encode_steps);
            const float channel = d_color_linear_to_srgb_component(light);

            table[i] = static_cast<re_std::uint8_t>(channel * 255.0f + 0.5f);
        }

        return table;
    }();

    return TABLE;
}

// 2.2    Channels and texels
//------------------------------------------------------------------------------
// 2.2.1
// encode_byte
/**
 * @brief The sRGB byte of a linear channel.
 *
 * @param[in] _light  the channel; what lies outside 0 to 1 takes the nearer
 *                    end, and what is no number black.
 * @return the byte.
 */
template<typename Type>
D_NODISCARD
re_std::uint8_t
encode_byte(
    Type _light
)
{
    // black, or no number
    if (!(_light > static_cast<Type>(0)))
    {
        return static_cast<re_std::uint8_t>(0);
    }

    // white, or brighter
    if (_light >= static_cast<Type>(1))
    {
        return static_cast<re_std::uint8_t>(255);
    }

    const Type step = _light * static_cast<Type>(encode_steps);

    return encode_table()[static_cast<std::size_t>(step +
                                                   static_cast<Type>(0.5))];
}

// 2.2.2
// texel
/**
 * @brief The colour of a texture at a point: the nearest pixel's.
 *
 * @param[in] _image  the texture; it repeats past its edges.
 * @param[in] _u      the point's way across it, 0 at the left edge, 1 at the
 *                    right.
 * @param[in] _v      its way down, 0 at the top edge, as glTF has it.
 * @return the linear colour; white for an empty picture.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
texel(
    const DImage& _image,
    Type          _u,
    Type          _v
)
{
    math::linalg::vector<Type, 3> result(static_cast<Type>(1),
                                         static_cast<Type>(1),
                                         static_cast<Type>(1));

    // nothing to read
    if (_image.m_pixels.empty())
    {
        return result;
    }

    const Type wide   = static_cast<Type>(_image.m_width);
    const Type high   = static_cast<Type>(_image.m_height);
    const Type across = (_u - std::floor(_u)) * wide;
    const Type down   = (_v - std::floor(_v)) * high;
    // a hair under a whole can round up to one: the texture begins again
    const std::size_t x =
        (across < wide) ? static_cast<std::size_t>(across) : 0u;
    const std::size_t y =
        (down < high) ? static_cast<std::size_t>(down) : 0u;
    const std::size_t at    = (y * _image.m_width + x) * 4u;
    const auto&       light = decode_table();

    for (std::size_t i = 0; i < 3; ++i)
    {
        result[i] = static_cast<Type>(light[_image.m_pixels[at + i]]);
    }

    return result;
}

// 2.3    By the curve itself
//------------------------------------------------------------------------------
// 2.3.1
// encode_channel
/**
 * @brief The sRGB value of a linear channel, not cut into steps.
 *
 * @param[in] _light  the channel; what lies outside 0 to 1 takes the nearer
 *                    end, and what is no number black.
 * @return the value, from 0 to 1.
 */
template<typename Type>
D_NODISCARD
float
encode_channel(
    Type _light
)
{
    const Type none  = static_cast<Type>(0);
    const Type full  = static_cast<Type>(1);
    const Type light = (_light > none) ? ((_light < full) ? _light : full)
                                       : none;

    return d_color_linear_to_srgb_component(static_cast<float>(light));
}

// 2.3.2
// tinted
/**
 * @brief A picture multiplied by a colour.
 *
 * @param[in] _image  the picture.
 * @param[in] _color  the linear colour; a product past 1 counts as 1.
 * @return the picture in its new colours, its alpha as it was.
 */
template<typename Type>
D_NODISCARD
DImage
tinted(
    const DImage&                        _image,
    const math::linalg::vector<Type, 3>& _color
)
{
    DImage result = _image;

    for (std::size_t i = 0; i < 3; ++i)
    {
        std::array<re_std::uint8_t, 256> curve{};

        // what each byte becomes
        for (std::size_t j = 0; j < curve.size(); ++j)
        {
            const Type light = static_cast<Type>(decode_table()[j]) * _color[i];

            curve[j] = static_cast<re_std::uint8_t>(
                encode_channel(light) * 255.0f + 0.5f);
        }

        for (std::size_t j = i; j < result.m_pixels.size(); j += 4u)
        {
            result.m_pixels[j] = curve[result.m_pixels[j]];
        }
    }

    return result;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_IMAGE_HPP
