/*******************************************************************************
* djinterp [render]                                                    light.hpp
*
* The light of a studio: lamps with a size, the room around them, and what a
* surface makes of both.
*   A lamp is a disc far away, not a point, so that light fades softly where a
* surface turns from it. A room is all light that is no lamp - walls, a floor, a
* sky - as nine spherical harmonics, which hold what a matte surface sees of any
* surroundings to about one percent (Ramamoorthi and Hanrahan, An Efficient
* Representation for Irradiance Environment Maps, 2001). A rig is a key lamp, a
* fill lamp, a rim lamp and a room: a portrait studio's.
*   Brightness is the light a white matte surface gives back, in linear colour:
* a lamp's colour is what such a surface shows that faces it. A surface is a
* matte colour under a mirror layer: surface_light gives what arrives at it, and
* surface_shade the colour it shows, with the layer's gloss.
*   Shadows are not worked out here. What a point sees of each lamp and of the
* room is handed in as a DSeen, which bake.hpp works out ahead, and of the key
* lamp as a share, which a shadow map (shadow.hpp) gives.
*   light_glsl.hpp has the same functions for a program that draws on a GPU.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Make the lamps, a room - from its
* nine terms, or with room_from out of any function of a direction - and a rig
* of them with make_light_rig. surface_light and surface_shade then answer for a
* normal. balanced sets the exposure and the white of a whole rig at once.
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
* path:      /inc/djinterp/modules/render/cpp/light.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LAMPS
    -----
    1.  The type
         1.  DLamp
    2.  Matte surfaces
         1.  disc_reach
         2.  lamp_reach
    3.  Mirrors
         1.  lamp_shine
    4.  Directions
         1.  unit_fast
         2.  level_side
         3.  lamp_directions
2.  ROOMS
    -----
    1.  The type
         1.  DRoom
    2.  Light
         1.  room_light
         2.  room_glow
    3.  Making one
         1.  room_from
3.  RIGS
    ----
    1.  The types
         1.  DLightRig
         2.  DSeen
    2.  Making one
         1.  make_light_rig
4.  SURFACES
    --------
    1.  Matte light
         1.  surface_light
    2.  Gloss
         1.  DGloss
         2.  surface_gloss
         3.  surface_shine
         4.  surface_shade
    3.  Exposure
         1.  balanced
*/

#ifndef DJINTERP_RENDER_LIGHT_HPP
#define DJINTERP_RENDER_LIGHT_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <array>    // std::array
#include <cmath>    // std::acos, std::cos, std::exp2, std::sin, std::sqrt,
                    // std::tan
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector, dot_fast, norm


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  LAMPS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DLamp
//   struct: a lamp far away, seen as a disc: the direction to its middle, the
// linear colour a white matte surface shows that faces it, the angle between
// its middle and its edge, and that angle's sine.
template<typename Type = double>
struct DLamp
{
    using value_type = Type;
    using vec3_type  = math::linalg::vector<Type, 3>;

    /**
     * @brief A lamp that is out: black, straight above.
     */
    DLamp() noexcept
        : m_toward(static_cast<Type>(0),
                   static_cast<Type>(1),
                   static_cast<Type>(0)),
          m_color(),
          m_size(static_cast<Type>(0.1)),
          m_spread(static_cast<Type>(0.09983341664682815))
    {}

    /**
     * @brief A lamp in a direction.
     *
     * @param[in] _toward  the direction to its middle, of any length but 0.
     * @param[in] _color   the linear colour a white surface shows facing it.
     * @param[in] _size    the angle between its middle and its edge, in
     *                     radians: above 0, below a quarter turn.
     */
    DLamp(
        const vec3_type& _toward,
        const vec3_type& _color,
        Type             _size
    ) noexcept
        : m_toward(_toward / norm(_toward)),
          m_color(_color),
          m_size(_size),
          m_spread(std::sin(_size))
    {}

    vec3_type m_toward;
    vec3_type m_color;
    Type      m_size;
    Type      m_spread;
};

// 1.2    Matte surfaces
//------------------------------------------------------------------------------
// 1.2.1
// disc_reach
/**
 * @brief Lambert's law for a disc of light that may be partly behind the
 *        surface's horizon.
 *
 * @param[in] _cosine  the cosine of the angle between the normal and the
 *                     disc's middle.
 * @param[in] _spread  the sine of the angle between its middle and its edge.
 * @return the share of the disc's light that reaches the surface: the cosine
 *         where all of the disc is above the horizon, 0 where none is, and a
 *         parabola that joins both smoothly between.
 */
template<typename Type>
D_NODISCARD
Type
disc_reach(
    Type _cosine,
    Type _spread
) noexcept
{
    // all of it above the horizon
    if (_cosine > _spread)
    {
        return _cosine;
    }

    // all of it below
    if (_cosine < -_spread)
    {
        return static_cast<Type>(0);
    }

    const Type above = _cosine + _spread;

    return (above * above) / (static_cast<Type>(4) * _spread);
}

// 1.2.2
// lamp_reach
/**
 * @brief The share of a lamp's light that reaches a surface.
 *
 * @param[in] _lamp    the lamp.
 * @param[in] _normal  the surface's normal, of unit length.
 * @return disc_reach's answer for the two.
 */
template<typename Type>
D_NODISCARD
Type
lamp_reach(
    const DLamp<Type>&                   _lamp,
    const math::linalg::vector<Type, 3>& _normal
) noexcept
{
    return disc_reach(dot_fast(_lamp.m_toward,
                               _normal),
                      _lamp.m_spread);
}

// 1.3    Mirrors
//------------------------------------------------------------------------------
// 1.3.1
// lamp_shine
/**
 * @brief The reflection of a lamp in a mirror that may be rough.
 *
 * @param[in] _lamp    the lamp.
 * @param[in] _mirror  the direction a smooth mirror would look in, of unit
 *                     length.
 * @param[in] _blur    how far roughness spreads the image, 0 for a smooth
 *                     mirror: the share of it closer than twice an angle whose
 *                     tangent is t is t over the root of _blur squared and t
 *                     squared. surface_gloss gives a roughness's.
 * @return what the mirror shows, in linear colour: the brightness of the disc
 *         times the share of the blurred image that the disc covers.
 *
 * The share is that of a strip through the disc along the way to it, times that
 * of the disc's own width across that way.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
lamp_shine(
    const DLamp<Type>&                   _lamp,
    const math::linalg::vector<Type, 3>& _mirror,
    Type                                 _blur
) noexcept
{
    using vec3_type = math::linalg::vector<Type, 3>;

    const Type half   = static_cast<Type>(0.5);
    const Type most   = static_cast<Type>(1.5);
    const Type square = _blur * _blur;
    Type       cosine = dot_fast(_lamp.m_toward,
                                 _mirror);

    // rounding can leave the cosine's range by a hair
    cosine = (cosine > static_cast<Type>(1)) ? static_cast<Type>(1) : cosine;
    cosine = (cosine < static_cast<Type>(-1)) ? static_cast<Type>(-1) : cosine;

    const Type angle  = std::acos(cosine);
    const Type past   = (_lamp.m_size + angle) * half;
    const Type inner  = std::tan((_lamp.m_size - angle) * half);
    const Type outer  = std::tan((past < most) ? past : most);
    const Type across = std::tan(_lamp.m_size * half);
    const Type before = inner / std::sqrt(square + inner * inner);
    const Type behind = outer / std::sqrt(square + outer * outer);
    const Type strip  = (before + behind) * half;

    // all of the image beside the disc
    if (!(strip > static_cast<Type>(0)))
    {
        return vec3_type();
    }

    const Type wide   = across / std::sqrt(square + across * across);
    const Type area   = _lamp.m_spread * _lamp.m_spread;

    return _lamp.m_color * (strip * wide / area);
}

// 1.4    Directions
//------------------------------------------------------------------------------
// 1.4.1
// unit_fast
/**
 * @brief A vector made one unit long, its length worked out as written.
 *
 * @param[in] _vector  the vector.
 * @return the unit vector; the zero vector stays as it is. For a pixel's work:
 *         normalize rounds its length once and is right for vectors of any
 *         size.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
unit_fast(
    const math::linalg::vector<Type, 3>& _vector
) noexcept
{
    const Type length = std::sqrt(dot_fast(_vector,
                                           _vector));

    return (length > static_cast<Type>(0)) ? (_vector / length) : _vector;
}

// 1.4.2
// level_side
/**
 * @brief A direction across another that lies in the ground plane.
 *
 * @param[in] _toward  the direction to cross, of unit length.
 * @return a unit direction with no height, to the right of someone who looks
 *         back along _toward; +x where that looks straight up or down. With it,
 *         its cross product after _toward points up the picture.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
level_side(
    const math::linalg::vector<Type, 3>& _toward
) noexcept
{
    const Type none = static_cast<Type>(0);
    const Type x    = _toward[0];
    const Type z    = _toward[2];
    const Type flat = std::sqrt(x * x + z * z);

    // straight up or down: any will do
    if (!(flat > static_cast<Type>(1e-9)))
    {
        return math::linalg::vector<Type, 3>(static_cast<Type>(1),
                                             none,
                                             none);
    }

    return math::linalg::vector<Type, 3>(z / flat,
                                         none,
                                         -x / flat);
}

// 1.4.3
// lamp_directions
/**
 * @brief Directions spread evenly over a lamp's disc, to cast rays or shadow
 *        maps along.
 *
 * @param[in] _lamp   the lamp.
 * @param[in] _count  how many.
 * @return the directions, of unit length, the same for each call: a sunflower's
 *         spiral from the middle out.
 */
template<typename Type>
D_NODISCARD
std::vector<math::linalg::vector<Type, 3> >
lamp_directions(
    const DLamp<Type>& _lamp,
    std::size_t        _count
)
{
    using vec3_type = math::linalg::vector<Type, 3>;

    const Type             one  = static_cast<Type>(1);
    const Type             half = static_cast<Type>(0.5);
    const vec3_type&       to   = _lamp.m_toward;
    const vec3_type        side = level_side(to);
    const vec3_type        up   = cross_fast(to,
                                             side);
    std::vector<vec3_type> result;

    result.reserve(_count);

    for (std::size_t i = 0; i < _count; ++i)
    {
        const Type step   = static_cast<Type>(i);
        const Type share  = (step + half) / static_cast<Type>(_count);
        const Type radius = _lamp.m_spread * std::sqrt(share);
        // the golden angle
        const Type turn = step * static_cast<Type>(2.399963);
        const Type a    = std::cos(turn) * radius;
        const Type b    = std::sin(turn) * radius;
        const Type c    = std::sqrt(one - radius * radius);

        result.push_back(to * c + side * a + up * b);
    }

    return result;
}


//==============================================================================
// 2.  ROOMS
//==============================================================================

// 2.1    The type
//------------------------------------------------------------------------------
// 2.1.1
// DRoom
//   struct: the light that is no lamp, as nine spherical harmonics, each a
// linear colour, in the order 1; y, z, x; xy, yz, 3zz - 1, xz, xx - yy. A term
// is the integral of the light times the harmonic over pi, so that room_light
// comes out as the light a white matte surface gives back.
template<typename Type = double>
struct DRoom
{
    using value_type = Type;
    using vec3_type  = math::linalg::vector<Type, 3>;

    std::array<vec3_type, 9> m_terms;
};

// 2.2    Light
//------------------------------------------------------------------------------
// 2.2.1
// room_light
/**
 * @brief The light of a room that reaches a surface.
 *
 * @param[in] _room    the room.
 * @param[in] _normal  the surface's normal, of unit length.
 * @return the linear colour a white matte surface shows; never negative.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
room_light(
    const DRoom<Type>&                   _room,
    const math::linalg::vector<Type, 3>& _normal
) noexcept
{
    const Type  x = _normal[0];
    const Type  y = _normal[1];
    const Type  z = _normal[2];
    const auto& c = _room.m_terms;
    math::linalg::vector<Type, 3> result;

    // Ramamoorthi and Hanrahan's constants: c4, 2 c2, 2 c1, c3, c5 and c1
    const Type k[6] =
    {
        static_cast<Type>(0.886227),
        static_cast<Type>(1.023328),
        static_cast<Type>(0.858086),
        static_cast<Type>(0.743125),
        static_cast<Type>(0.247708),
        static_cast<Type>(0.429043)
    };

    for (std::size_t i = 0; i < 3; ++i)
    {
        const Type light =
            k[0] * c[0][i] +
            k[1] * (c[1][i] * y + c[2][i] * z + c[3][i] * x) +
            k[2] * (c[4][i] * x * y + c[5][i] * y * z + c[7][i] * x * z) +
            c[6][i] * (k[3] * z * z - k[4]) +
            k[5] * c[8][i] * (x * x - y * y);

        result[i] = (light > static_cast<Type>(0)) ? light
                                                   : static_cast<Type>(0);
    }

    return result;
}

// 2.2.2
// room_glow
/**
 * @brief The light of a room that comes from a direction: what a mirror that
 *        looks that way shows.
 *
 * @param[in] _room       the room.
 * @param[in] _direction  the direction, of unit length.
 * @return the linear colour seen there, as smooth as nine terms are; never
 *         negative.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
room_glow(
    const DRoom<Type>&                   _room,
    const math::linalg::vector<Type, 3>& _direction
) noexcept
{
    const Type  x = _direction[0];
    const Type  y = _direction[1];
    const Type  z = _direction[2];
    const auto& c = _room.m_terms;
    math::linalg::vector<Type, 3> result;

    // the harmonics' own constants, times pi
    const Type k[5] =
    {
        static_cast<Type>(0.886227),
        static_cast<Type>(1.534992),
        static_cast<Type>(3.432343),
        static_cast<Type>(0.990831),
        static_cast<Type>(1.716172)
    };
    const Type upright = static_cast<Type>(3) * z * z - static_cast<Type>(1);

    for (std::size_t i = 0; i < 3; ++i)
    {
        const Type light =
            k[0] * c[0][i] +
            k[1] * (c[1][i] * y + c[2][i] * z + c[3][i] * x) +
            k[2] * (c[4][i] * x * y + c[5][i] * y * z + c[7][i] * x * z) +
            k[3] * c[6][i] * upright +
            k[4] * c[8][i] * (x * x - y * y);

        result[i] = (light > static_cast<Type>(0)) ? light
                                                   : static_cast<Type>(0);
    }

    return result;
}

// 2.3    Making one
//------------------------------------------------------------------------------
// 2.3.1
// room_from
/**
 * @brief A room out of any surroundings: the nine terms that come nearest to
 *        them.
 *
 * @param[in] _glow   a function of a direction, a vector of unit length, that
 *                    gives the linear colour seen there as a vector.
 * @param[in] _count  how many directions it is asked for, spread evenly over
 *                    the sphere.
 * @return the room.
 */
template<typename Type = double,
         typename Glow>
D_NODISCARD
DRoom<Type>
room_from(
    Glow        _glow,
    std::size_t _count = 1024
)
{
    using vec3_type = math::linalg::vector<Type, 3>;

    const Type  one   = static_cast<Type>(1);
    const Type  size  = static_cast<Type>(_count);
    const Type  share = static_cast<Type>(4) / size;
    // the harmonics' constants
    const Type  k[5]  =
    {
        static_cast<Type>(0.282095),
        static_cast<Type>(0.488603),
        static_cast<Type>(1.092548),
        static_cast<Type>(0.315392),
        static_cast<Type>(0.546274)
    };
    DRoom<Type> result;

    for (std::size_t i = 0; i < _count; ++i)
    {
        const Type      step = static_cast<Type>(i);
        const Type      y    = one - (step * static_cast<Type>(2) + one) / size;
        const Type      r    = std::sqrt(one - y * y);
        const Type      turn = step * static_cast<Type>(2.399963);
        const Type      x    = std::cos(turn) * r;
        const Type      z    = std::sin(turn) * r;
        const vec3_type seen = _glow(vec3_type(x,
                                               y,
                                               z)) * share;
        const Type      harmonics[9] =
        {
            k[0],
            k[1] * y,
            k[1] * z,
            k[1] * x,
            k[2] * x * y,
            k[2] * y * z,
            k[3] * (static_cast<Type>(3) * z * z - one),
            k[2] * x * z,
            k[4] * (x * x - y * y)
        };

        for (std::size_t j = 0; j < 9; ++j)
        {
            result.m_terms[j] = result.m_terms[j] + seen * harmonics[j];
        }
    }

    return result;
}


//==============================================================================
// 3.  RIGS
//==============================================================================

// 3.1    The types
//------------------------------------------------------------------------------
// 3.1.1
// DLightRig
//   struct: a studio's light: a key lamp, which casts the shadows that are
// seen, a fill lamp, a rim lamp and the room. m_points are directions over the
// key lamp's disc, one a shadow map, and m_gain what makes light from all of
// them together as bright as from the lamp itself.
template<typename Type = double>
struct DLightRig
{
    using value_type = Type;
    using vec3_type  = math::linalg::vector<Type, 3>;

    DLamp<Type>            m_key;
    DLamp<Type>            m_fill;
    DLamp<Type>            m_rim;
    DRoom<Type>            m_room;
    std::vector<vec3_type> m_points;
    Type                   m_gain = static_cast<Type>(1);
};

// 3.1.2
// DSeen
//   struct: what a point of a surface sees of the light around it, each from 0,
// nothing, to 1, all: m_all scales everything, as a crease's dirt does, and the
// others the fill lamp, the rim lamp and the room.
template<typename Type = double>
struct DSeen
{
    Type m_all  = static_cast<Type>(1);
    Type m_fill = static_cast<Type>(1);
    Type m_rim  = static_cast<Type>(1);
    Type m_room = static_cast<Type>(1);
};

// 3.2    Making one
//------------------------------------------------------------------------------
// 3.2.1
// make_light_rig
/**
 * @brief A rig of three lamps and a room.
 *
 * @param[in] _key    the lamp whose shadows are seen.
 * @param[in] _fill   the lamp that lights the other side.
 * @param[in] _rim    the lamp from behind.
 * @param[in] _room   everything else.
 * @param[in] _count  how many shadow maps the key lamp casts: more make its
 *                    shadows' edges softer.
 * @return the rig, its points and its gain worked out.
 */
template<typename Type>
D_NODISCARD
DLightRig<Type>
make_light_rig(
    const DLamp<Type>& _key,
    const DLamp<Type>& _fill,
    const DLamp<Type>& _rim,
    const DRoom<Type>& _room,
    std::size_t        _count = 8
)
{
    DLightRig<Type>               result;
    math::linalg::vector<Type, 3> sum;

    result.m_key    = _key;
    result.m_fill   = _fill;
    result.m_rim    = _rim;
    result.m_room   = _room;
    result.m_points = lamp_directions(_key,
                                      _count);

    // directions that part add up to a little less than their count
    for (const auto& each : result.m_points)
    {
        sum = sum + each;
    }

    const Type length = norm(sum);

    // no points at all: nothing to make up for
    if (length > static_cast<Type>(0))
    {
        result.m_gain = static_cast<Type>(_count) / length;
    }

    return result;
}


//==============================================================================
// 4.  SURFACES
//==============================================================================

// 4.1    Matte light
//------------------------------------------------------------------------------
// 4.1.1
// surface_light
/**
 * @brief All the light of a rig that reaches a surface.
 *
 * @param[in] _rig     the rig.
 * @param[in] _normal  the surface's normal, of unit length.
 * @param[in] _seen    what the point sees of the fill lamp, the rim lamp and
 *                     the room.
 * @param[in] _open    the share of the key lamp that shows past the shadows.
 * @return the linear colour a white matte surface shows there.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
surface_light(
    const DLightRig<Type>&               _rig,
    const math::linalg::vector<Type, 3>& _normal,
    const DSeen<Type>&                   _seen,
    Type                                 _open = static_cast<Type>(1)
) noexcept
{
    const Type key  = lamp_reach(_rig.m_key,
                                 _normal) * _open;
    const Type fill = lamp_reach(_rig.m_fill,
                                 _normal) * _seen.m_fill;
    const Type rim  = lamp_reach(_rig.m_rim,
                                 _normal) * _seen.m_rim;
    const auto room = room_light(_rig.m_room,
                                 _normal);
    math::linalg::vector<Type, 3> result;

    for (std::size_t i = 0; i < 3; ++i)
    {
        result[i] = _seen.m_all * (key * _rig.m_key.m_color[i] +
                                   fill * _rig.m_fill.m_color[i] +
                                   rim * _rig.m_rim.m_color[i] +
                                   room[i] * _seen.m_room);
    }

    return result;
}

// 4.2    Gloss
//------------------------------------------------------------------------------
// 4.2.1
// DGloss
//   struct: what a surface's mirror layer does, seen from one direction: the
// share of the light it leaves to the matte colour under it, the share of its
// mirror image it gives back in each channel, and how far roughness blurs that
// image, as lamp_shine takes it.
template<typename Type = double>
struct DGloss
{
    Type                          m_matte = static_cast<Type>(1);
    math::linalg::vector<Type, 3> m_shine;
    Type                          m_blur  = static_cast<Type>(1);
};

// 4.2.2
// surface_gloss
/**
 * @brief The mirror layer of a surface, seen from a direction.
 *
 * @param[in] _roughness  how rough it is, from 0, a mirror, to 1.
 * @param[in] _specular   how much of the light it gives back face on: 0.04 is
 *                        plastic's, 0 no layer at all.
 * @param[in] _metal      how much of a metal it is, from 0 to 1.
 * @param[in] _color      the surface's linear colour, which a metal's mirror
 *                        image takes.
 * @param[in] _facing     the cosine of the angle between the normal and the way
 *                        to the viewer.
 * @return the layer.
 *
 * The mean reflectance is Karis's fit for mobile games (Physically Based
 * Shading on Mobile, 2014).
 */
template<typename Type>
D_NODISCARD
DGloss<Type>
surface_gloss(
    Type                                 _roughness,
    Type                                 _specular,
    Type                                 _metal,
    const math::linalg::vector<Type, 3>& _color,
    Type                                 _facing
) noexcept
{
    const Type one    = static_cast<Type>(1);
    const Type facing = (_facing < static_cast<Type>(0)) ? -_facing : _facing;
    // the fit
    const Type smooth = one - _roughness;
    const Type steep  = static_cast<Type>(1.04);
    const Type base   = static_cast<Type>(0.0425) -
                        _roughness * static_cast<Type>(0.0275);
    const Type top    = steep - _roughness * static_cast<Type>(0.572);
    const Type offset = _roughness * static_cast<Type>(0.022) -
                        static_cast<Type>(0.04);
    const Type glance = std::exp2(static_cast<Type>(-9.28) * facing);
    const Type square = smooth * smooth;
    const Type least  = (square < glance) ? square : glance;
    const Type edge   = least * smooth + base;
    const Type scale  = top - edge * steep;
    const Type bias   = edge * steep + offset;
    // without a mirror layer the edges do not shine either
    const Type rising = static_cast<Type>(25) * _specular *
                        (one + static_cast<Type>(50) * _specular);
    const Type edges  = (rising < one) ? rising : one;
    const Type ends   = edges + (one - edges) * _metal;
    const Type alpha  = _roughness * _roughness;
    DGloss<Type> result;

    result.m_matte = (one - _specular * scale - edges * bias) * (one - _metal);
    result.m_blur  = alpha / (one + static_cast<Type>(0.65) * alpha);

    for (std::size_t i = 0; i < 3; ++i)
    {
        const Type face_on = _specular + (_color[i] - _specular) * _metal;

        result.m_shine[i] = face_on * scale + ends * bias;
    }

    return result;
}

// 4.2.3
// surface_shine
/**
 * @brief What a mirror layer shows of a rig.
 *
 * @param[in] _rig     the rig.
 * @param[in] _mirror  the direction a smooth mirror would look in, of unit
 *                     length.
 * @param[in] _blur    how far roughness blurs the image (DGloss's).
 * @param[in] _seen    what the point sees of the fill lamp, the rim lamp and
 *                     the room.
 * @param[in] _open    the share of the key lamp that shows past the shadows.
 * @return the image, in linear colour, before the layer's own share.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
surface_shine(
    const DLightRig<Type>&               _rig,
    const math::linalg::vector<Type, 3>& _mirror,
    Type                                 _blur,
    const DSeen<Type>&                   _seen,
    Type                                 _open = static_cast<Type>(1)
) noexcept
{
    const auto key  = lamp_shine(_rig.m_key,
                                 _mirror,
                                 _blur);
    const auto fill = lamp_shine(_rig.m_fill,
                                 _mirror,
                                 _blur);
    const auto rim  = lamp_shine(_rig.m_rim,
                                 _mirror,
                                 _blur);
    const auto room = room_glow(_rig.m_room,
                                _mirror);

    return key * _open +
           fill * _seen.m_fill +
           rim * _seen.m_rim +
           room * _seen.m_room;
}

// 4.2.4
// surface_shade
/**
 * @brief The colour a surface shows under a rig.
 *
 * @param[in] _rig     the rig.
 * @param[in] _normal  the surface's normal, of unit length.
 * @param[in] _viewer  the direction to the viewer, of unit length.
 * @param[in] _color   the surface's linear colour.
 * @param[in] _gloss   its mirror layer, from surface_gloss.
 * @param[in] _seen    what the point sees of the fill lamp, the rim lamp and
 *                     the room.
 * @param[in] _open    the share of the key lamp that shows past the shadows.
 * @return the linear colour.
 */
template<typename Type>
D_NODISCARD
math::linalg::vector<Type, 3>
surface_shade(
    const DLightRig<Type>&               _rig,
    const math::linalg::vector<Type, 3>& _normal,
    const math::linalg::vector<Type, 3>& _viewer,
    const math::linalg::vector<Type, 3>& _color,
    const DGloss<Type>&                  _gloss,
    const DSeen<Type>&                   _seen,
    Type                                 _open = static_cast<Type>(1)
) noexcept
{
    const Type twice  = dot_fast(_normal,
                                 _viewer) * static_cast<Type>(2);
    const auto mirror = _normal * twice - _viewer;
    const auto matte  = surface_light(_rig,
                                      _normal,
                                      _seen,
                                      _open);
    const auto shine  = surface_shine(_rig,
                                      mirror,
                                      _gloss.m_blur,
                                      _seen,
                                      _open);
    math::linalg::vector<Type, 3> result;

    for (std::size_t i = 0; i < 3; ++i)
    {
        result[i] = matte[i] * _color[i] * _gloss.m_matte +
                    shine[i] * _gloss.m_shine[i] * _seen.m_all;
    }

    return result;
}

// 4.3    Exposure
//------------------------------------------------------------------------------
// 4.3.1
// balanced
/**
 * @brief A rig with its exposure and its white set: every channel of every lamp
 *        and of the room scaled alike.
 *
 * @param[in] _rig     the rig.
 * @param[in] _toward  the way a white matte surface faces, of unit length.
 * @param[in] _level   what it is to show, in linear light, in each channel.
 * @return the scaled rig; a channel in which the surface shows nothing stays
 *         as it was.
 */
template<typename Type>
D_NODISCARD
DLightRig<Type>
balanced(
    const DLightRig<Type>&               _rig,
    const math::linalg::vector<Type, 3>& _toward,
    Type                                 _level
)
{
    const auto      now    = surface_light(_rig,
                                           _toward,
                                           DSeen<Type>());
    DLightRig<Type> result = _rig;

    for (std::size_t i = 0; i < 3; ++i)
    {
        // nothing to scale
        if (!(now[i] > static_cast<Type>(0)))
        {
            continue;
        }

        const Type scale = _level / now[i];

        result.m_key.m_color[i]  *= scale;
        result.m_fill.m_color[i] *= scale;
        result.m_rim.m_color[i]  *= scale;

        for (auto& term : result.m_room.m_terms)
        {
            term[i] *= scale;
        }
    }

    return result;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_LIGHT_HPP
