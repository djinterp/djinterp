/*******************************************************************************
* djinterp [render]                                             scene2d_draw.hpp
*
* A scene as pixels, in C++: c/scene2d_draw.h's.
*
* HOW TO USE
* ----------
*     DSurface2D                pixels = to_surface(scene);
*     std::vector<std::uint8_t> file   = png(scene);
*
*     DScene2DDrawOptions options;
*
*     options.scale = 2.0;
*     draw(scene, window, camera.transform(), options);
*
* OPTIONS
* -------
*   DScene2DDrawOptions, in scene2d_draw_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/scene2d_draw.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DRAWING
    -------
    1.  A scene
         1.  draw
         2.  draw_item
         3.  extent
         4.  to_surface
         5.  png
*/

#ifndef DJINTERP_RENDER_SCENE2D_DRAW_HPP
#define DJINTERP_RENDER_SCENE2D_DRAW_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"   // framework root
#include "../c/scene2d_draw.h"         // d_scene2d_draw
#include "./png.hpp"                   // internal::png_take
#include "./scene2d_draw_options.hpp"  // DScene2DDrawOptions
#include "./surface2d.hpp"             // DSurface2D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t
// std
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  DRAWING
//==============================================================================

// 1.1    A scene
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Draws a scene over a surface, one to one, the near corner of what it
 *        shows at the surface's.
 *
 * @param[in]     _scene    the scene, finished.
 * @param[in,out] _out      the surface.
 * @param[in]     _options  how.
 * @return `true`, or `false` for a scene that is not finished, or where memory
 *         ran out for something, which was left out.
 */
inline
bool
draw(
    const ::dj_scene2d&        _scene,
    ::dj_surface2d&            _out,
    const DScene2DDrawOptions& _options = DScene2DDrawOptions()
)
{
    return ::d_scene2d_draw(&_scene,
                            nullptr,
                            &_options,
                            &_out);
}

/**
 * @brief Draws a scene over a surface through a transform, as a camera gives
 *        one.
 *
 * @param[in]     _scene    the scene, finished.
 * @param[in,out] _out      the surface.
 * @param[in]     _by       from the scene's space to the surface's pixels.
 * @param[in]     _options  how.
 * @return as the other.
 */
inline
bool
draw(
    const ::dj_scene2d&        _scene,
    ::dj_surface2d&            _out,
    const ::dj_affine2d&       _by,
    const DScene2DDrawOptions& _options = DScene2DDrawOptions()
)
{
    return ::d_scene2d_draw(&_scene,
                            &_by,
                            &_options,
                            &_out);
}

// 1.1.2
/**
 * @brief Draws one item over a surface, with all that is in it, and nothing
 *        else.
 *
 * @param[in]     _scene    the scene, finished.
 * @param[in]     _item     the item.
 * @param[in,out] _out      the surface.
 * @param[in]     _by       from the space the item is in to the surface's
 *                          pixels.
 * @param[in]     _options  how.
 * @return `true`, or `false` for a scene that is not finished, or where memory
 *         ran out.
 */
inline
bool
draw_item(
    const ::dj_scene2d&        _scene,
    const ::dj_scene2d_item&   _item,
    ::dj_surface2d&            _out,
    const ::dj_affine2d&       _by      = ::d_affine2d_identity(),
    const DScene2DDrawOptions& _options = DScene2DDrawOptions()
)
{
    return ::d_scene2d_draw_item(&_scene,
                                 &_item,
                                 _by,
                                 &_options,
                                 &_out);
}

// 1.1.3
/**
 * @brief Which pixels an item may be painted on: its line, its shadow and all
 *        that is in it counted.
 *
 * @param[in] _scene    the scene, finished.
 * @param[in] _item     the item.
 * @param[in] _by       from the space the item is in to pixels.
 * @param[in] _options  how.
 * @return the box; one that holds nothing where nothing is painted.
 */
D_NODISCARD inline
::dj_rect2d
extent(
    const ::dj_scene2d&        _scene,
    const ::dj_scene2d_item&   _item,
    const ::dj_affine2d&       _by      = ::d_affine2d_identity(),
    const DScene2DDrawOptions& _options = DScene2DDrawOptions()
)
{
    return ::d_scene2d_extent(&_scene,
                              &_item,
                              _by,
                              &_options);
}

// 1.1.4
/**
 * @brief Draws a scene on a surface as large as what it shows.
 *
 * @param[in] _scene    the scene, finished.
 * @param[in] _options  how.
 * @return the surface; an empty one for a scene that shows nothing or is not
 *         finished, or without memory.
 */
D_NODISCARD inline
DSurface2D
to_surface(
    const ::dj_scene2d&        _scene,
    const DScene2DDrawOptions& _options = DScene2DDrawOptions()
)
{
    DSurface2D pixels;

    (void)::d_scene2d_to_surface(&_scene,
                                 &_options,
                                 &pixels);

    return pixels;
}

// 1.1.5
/**
 * @brief Writes a scene as a PNG file.
 *
 * @param[in] _scene    the scene, finished.
 * @param[in] _options  how.
 * @return the file's bytes; none where to_surface has no pixels.
 */
D_NODISCARD inline
std::vector<re_std::uint8_t>
png(
    const ::dj_scene2d&        _scene,
    const DScene2DDrawOptions& _options = DScene2DDrawOptions()
)
{
    std::vector<re_std::uint8_t> file;
    ::dj_pack_sink               sink;  // filled before it is read

    sink.write   = &internal::png_take;
    sink.context = &file;

    if (!::d_scene2d_write_png(&_scene,
                               &_options,
                               sink))
    {
        file.clear();
    }

    return file;
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SCENE2D_DRAW_HPP
