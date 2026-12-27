/*******************************************************************************
* djinterp [render]                                                 raster2d.hpp
*
* Drawing on a surface, as a value: c/raster2d.h's.
*   A DRaster2D is a dj_raster2d that frees itself. It draws on a surface that
* outlives it, and what each of its functions means is described there.
*
* HOW TO USE
* ----------
*     DSurface2D page(640u, 400u);
*     DRaster2D  raster(page);
*
*     page.clear(d_paint2d_white());
*     raster.fill(DPath2D().circle(320.0, 200.0, 90.0),
*                 d_paint2d_color(40u, 90u, 200u, 255u));
*     raster.text(DFont2D(), "Hello", 24.0, 40.0, 60.0,
*                 d_paint2d_color(0u, 0u, 0u, 255u));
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
* path:      /inc/djinterp/modules/render/cpp/raster2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RASTERS
    -------
    1.  The type
         1.  DRaster2D
*/

#ifndef DJINTERP_RENDER_RASTER2D_HPP
#define DJINTERP_RENDER_RASTER2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/raster2d.h"            // dj_raster2d
#include "./font2d.hpp"               // DFont2D
#include "./path2d.hpp"               // DPath2D
#include "./surface2d.hpp"            // DSurface2D, DMask2D, DPaint2D
// re_std
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view
// std
#include <cstddef>  // std::size_t


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  RASTERS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DRaster2D
//   class: a surface being drawn on: the C raster, its memory freed when it
// goes. It is not copied: two on one surface are two rasters.
class DRaster2D : public ::dj_raster2d
{
public:
    /**
     * @brief Readies a surface to be drawn on.
     *
     * @param[in] _surface  the surface, which outlives the raster.
     */
    explicit
    DRaster2D(
        ::dj_surface2d& _surface
    ) D_NOEXCEPT
    {
        ::d_raster2d_init(this,
                          &_surface);
    }

    DRaster2D(const DRaster2D&)            = delete;
    DRaster2D& operator=(const DRaster2D&) = delete;

    /**
     * @brief Frees the raster. The surface keeps what was drawn.
     */
    ~DRaster2D()
    {
        ::d_raster2d_release(this);
    }

    /**
     * @brief Whether everything asked for was drawn.
     *
     * @return `true` if so; `false` where memory ran out for a shape.
     */
    D_NODISCARD
    bool whole() const D_NOEXCEPT
    {
        return ::d_raster2d_is_whole(this);
    }

    /**
     * @brief Lets what is drawn from here on go anywhere on the surface.
     *
     * @return this raster.
     */
    DRaster2D& unclip() D_NOEXCEPT
    {
        ::d_raster2d_clip(this,
                          nullptr,
                          nullptr);

        return *this;
    }

    /**
     * @brief Holds what is drawn from here on to a box.
     *
     * @param[in] _box   the box, in pixels.
     * @param[in] _mask  a mask to hold it to as well, which outlives its use.
     * @return this raster.
     */
    DRaster2D& clip(
        const ::dj_rect2d& _box,
        const ::dj_mask2d* _mask = nullptr
    ) D_NOEXCEPT
    {
        ::d_raster2d_clip(this,
                          &_box,
                          _mask);

        return *this;
    }

    /**
     * @brief Fills a path.
     *
     * @param[in] _path     the path.
     * @param[in] _paint    what to fill it with.
     * @param[in] _by       from its space to the pixels.
     * @param[in] _rule     what a path that crosses itself encloses.
     * @param[in] _opacity  how much of the paint goes on, 0 to 1.
     * @return this raster.
     */
    DRaster2D& fill(
        const ::dj_path2d&   _path,
        const DPaint2D&      _paint,
        const ::dj_affine2d& _by      = DAffine2D(),
        ::dj_path2d_rule     _rule    = D_PATH2D_NONZERO,
        double               _opacity = 1.0
    )
    {
        ::d_raster2d_fill(this,
                          &_path,
                          &_by,
                          _rule,
                          &_paint,
                          _opacity);

        return *this;
    }

    /**
     * @brief Strokes a path.
     *
     * @param[in] _path     the path.
     * @param[in] _pen      the pen.
     * @param[in] _paint    what to stroke it with.
     * @param[in] _by       from its space to the pixels; the pen is transformed
     *                      too.
     * @param[in] _opacity  how much of the paint goes on, 0 to 1.
     * @return this raster.
     */
    DRaster2D& stroke(
        const ::dj_path2d&        _path,
        const ::dj_path2d_stroke& _pen,
        const DPaint2D&           _paint,
        const ::dj_affine2d&      _by      = DAffine2D(),
        double                    _opacity = 1.0
    )
    {
        ::d_raster2d_stroke(this,
                            &_path,
                            &_by,
                            &_pen,
                            &_paint,
                            _opacity);

        return *this;
    }

    /**
     * @brief Draws a line of text.
     *
     * @param[in] _font     the font.
     * @param[in] _text     the text, UTF-8.
     * @param[in] _size     an em.
     * @param[in] _x        where it begins.
     * @param[in] _y        its baseline.
     * @param[in] _paint    what to fill it with.
     * @param[in] _by       from its space to the pixels.
     * @param[in] _opacity  how much of the paint goes on, 0 to 1.
     * @return this raster.
     */
    DRaster2D& text(
        const DFont2D&       _font,
        re_std::string_view  _text,
        double               _size,
        double               _x,
        double               _y,
        const DPaint2D&      _paint,
        const ::dj_affine2d& _by      = DAffine2D(),
        double               _opacity = 1.0
    )
    {
        const DPath2D letters = _font.text(_text,
                                           _size,
                                           _x,
                                           _y);

        // letters there was no memory for are as a shape there was none for
        lost = ( (lost) ||
                 (!letters.whole()) );

        return fill(letters,
                    _paint,
                    _by,
                    D_PATH2D_NONZERO,
                    _opacity);
    }

    /**
     * @brief Makes the mask of what a path covers.
     *
     * @param[in] _path    the path.
     * @param[in] _margin  how many pixels more the mask has on each side.
     * @param[in] _by      from its space to the pixels.
     * @param[in] _rule    what a path that crosses itself encloses.
     * @return the mask; empty where it covers nothing, or without memory.
     */
    D_NODISCARD
    DMask2D cover(
        const ::dj_path2d&   _path,
        std::size_t          _margin = 0u,
        const ::dj_affine2d& _by     = DAffine2D(),
        ::dj_path2d_rule     _rule   = D_PATH2D_NONZERO
    )
    {
        DMask2D made;

        (void)::d_raster2d_cover(this,
                                 &_path,
                                 &_by,
                                 _rule,
                                 _margin,
                                 &made);

        return made;
    }

    /**
     * @brief Paints through a mask.
     *
     * @param[in] _mask     the mask.
     * @param[in] _paint    what to paint.
     * @param[in] _dx       how many pixels to the right it goes.
     * @param[in] _dy       how many down.
     * @param[in] _opacity  how much of the paint goes on, 0 to 1.
     * @return this raster.
     */
    DRaster2D& paint(
        const ::dj_mask2d& _mask,
        const DPaint2D&    _paint,
        long               _dx      = 0,
        long               _dy      = 0,
        double             _opacity = 1.0
    )
    {
        ::d_raster2d_paint_mask(this,
                                &_mask,
                                _dx,
                                _dy,
                                &_paint,
                                _opacity);

        return *this;
    }

    /**
     * @brief Draws another surface.
     *
     * @param[in] _other    the other surface; not the raster's own.
     * @param[in] _place    from its pixels to this surface's.
     * @param[in] _opacity  how much of the paint goes on, 0 to 1.
     * @return this raster.
     */
    DRaster2D& draw(
        const ::dj_surface2d& _other,
        const ::dj_affine2d&  _place   = DAffine2D(),
        double                _opacity = 1.0
    )
    {
        ::d_raster2d_draw_surface(this,
                                  &_other,
                                  &_place,
                                  _opacity);

        return *this;
    }
};

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_RASTER2D_HPP
