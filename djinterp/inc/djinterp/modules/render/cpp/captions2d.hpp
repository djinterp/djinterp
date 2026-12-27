/*******************************************************************************
* djinterp [render]                                               captions2d.hpp
*
* The words about a picture, of strings: c/captions2d.h's.
*
* HOW TO USE
* ----------
*     double top = captions2d_title(scene, look, { 0.0, 0.0 }, 600.0, "Sales",
*                                   "by region, 2026");
*
*     top += captions2d_keys(scene, look, { 0.0, top }, 600.0,
*                            { { "North", look.series(0u) },
*                              { "South", look.series(1u) } });
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/captions2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CAPTIONS
    --------
    1.  Keys
         1.  DKey2D
         2.  DKey2DColors
    2.  Drawing them
         1.  captions2d_title
         2.  captions2d_keys
         3.  captions2d_range
         4.  captions2d_name
*/

#ifndef DJINTERP_RENDER_CAPTIONS2D_HPP
#define DJINTERP_RENDER_CAPTIONS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../c/captions2d.h"                  // d_captions2d_title
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <array>   // std::array
#include <string>  // std::string
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  CAPTIONS
//==============================================================================

// 1.1    Keys
//------------------------------------------------------------------------------
// 1.1.1
// DKey2D
//   struct: a colour of the picture and what it stands for: the C one.
struct DKey2D : public ::dj_key2d
{
    /**
     * @brief Makes a key.
     *
     * @param[in] _label  what it stands for, which outlives it.
     * @param[in] _paint  the colour.
     * @param[in] _mark   what the picture draws of it: a box, a line or a dot.
     */
    DKey2D(
        const char*               _label,
        const ::dj_scene2d_paint& _paint,
        ::dj_key2d_mark           _mark  = D_KEY2D_BOX
    ) D_NOEXCEPT
    {
        label = _label;
        paint = _paint;
        mark  = _mark;
    }
};

static_assert(sizeof(DKey2D) == sizeof( ::dj_key2d),
              "a DKey2D is the C struct and adds nothing to it");

// 1.1.2
// DKey2DColors
//   type: the colours the key of a range is drawn with, evenly spread.
typedef std::array< ::dj_color_rgba_u8, D_CAPTIONS2D_RANGE> DKey2DColors;

// 1.2    Drawing them
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Draws a title, and what is said under it.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _look   the look.
 * @param[in]     _at     their near corner.
 * @param[in]     _width  how wide they may be.
 * @param[in]     _title  the title; "" for none.
 * @param[in]     _about  what is said under it; "" for nothing.
 * @return how high they are, with the room after them; 0 for neither.
 */
inline
double
captions2d_title(
    ::dj_scene2d&       _scene,
    const ::dj_look2d&  _look,
    const ::dj_point2d& _at,
    double              _width,
    const std::string&  _title,
    const std::string&  _about = std::string()
)
{
    return ::d_captions2d_title(&_scene,
                                &_look,
                                _at.x,
                                _at.y,
                                _width,
                                _title.c_str(),
                                _about.c_str());
}

// 1.2.2
/**
 * @brief Draws keys in rows, as many to a row as it has room for.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _look   the look.
 * @param[in]     _at     their near corner.
 * @param[in]     _width  how wide a row may be.
 * @param[in]     _keys   the keys.
 * @return how high they are, with the room after them; 0 for none.
 */
inline
double
captions2d_keys(
    ::dj_scene2d&              _scene,
    const ::dj_look2d&         _look,
    const ::dj_point2d&        _at,
    double                     _width,
    const std::vector<DKey2D>& _keys
)
{
    return ::d_captions2d_keys(&_scene,
                               &_look,
                               _at.x,
                               _at.y,
                               _width,
                               _keys.data(),
                               static_cast<re_std::uint32_t>(_keys.size()));
}

// 1.2.3
/**
 * @brief Draws the key of a range: its colours from the least to the most, and
 *        what those are.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _look    the look.
 * @param[in]     _at      its near corner.
 * @param[in]     _colors  the colours, evenly spread.
 * @param[in]     _least   what the least is, written.
 * @param[in]     _most    what the most is.
 * @return how high it is.
 */
inline
double
captions2d_range(
    ::dj_scene2d&       _scene,
    const ::dj_look2d&  _look,
    const ::dj_point2d& _at,
    const DKey2DColors& _colors,
    const std::string&  _least,
    const std::string&  _most
)
{
    return ::d_captions2d_range(&_scene,
                                &_look,
                                _at.x,
                                _at.y,
                                _colors.data(),
                                _least.c_str(),
                                _most.c_str());
}

// 1.2.4
/**
 * @brief Writes a name over a point, on a little paper, where there is room for
 *        it.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _look    the look.
 * @param[in,out] _labels  where there are words already.
 * @param[in]     _at      the point.
 * @param[in]     _text    the name.
 * @return `true` if there was room, which is now taken.
 */
inline
bool
captions2d_name(
    ::dj_scene2d&       _scene,
    const ::dj_look2d&  _look,
    ::dj_labels2d&      _labels,
    const ::dj_point2d& _at,
    const std::string&  _text
)
{
    return ::d_captions2d_name(&_scene,
                               &_look,
                               &_labels,
                               _at,
                               _text.c_str());
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_CAPTIONS2D_HPP
