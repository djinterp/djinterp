/*******************************************************************************
* djinterp [render]                                                surface2d.hpp
*
* Pictures, masks and paints, as values: c/surface2d.h's.
*   A DSurface2D is a dj_surface2d that frees and copies itself, a DMask2D a
* dj_mask2d that does, and a DPaint2D a dj_paint2d made in one expression. None
* has a field of its own, so each is given wherever the C face asks for one.
*   A surface is not render3d's DImage, though either becomes the other: its
* colours are multiplied by their alpha, which is what drawing on it needs, and
* an image's are not, which is what a file and a texture have.
*
* HOW TO USE
* ----------
*     DSurface2D page(640u, 400u);
*
*     page.clear(d_paint2d_white());  // then draw on it: raster2d.hpp
*
*   A gradient's colours are the caller's, and outlive the paint:
*     const dj_paint2d_stop stops[2] = { ... };
*     DPaint2D sky = DPaint2D::linear(top, bottom, stops);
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
* path:      /inc/djinterp/modules/render/cpp/surface2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SURFACES
    --------
    1.  The type
         1.  DSurface2D
2.  MASKS
    -----
    1.  The type
         1.  DMask2D
3.  PAINTS
    ------
    1.  The type
         1.  DPaint2D
*/

#ifndef DJINTERP_RENDER_SURFACE2D_HPP
#define DJINTERP_RENDER_SURFACE2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/raster2d.h"            // d_raster2d_draw_surface
#include "../c/surface2d.h"           // dj_surface2d, dj_mask2d, dj_paint2d
#include "./image.hpp"                // render3d::DImage
// std
#include <algorithm>  // std::copy
#include <cstddef>    // std::size_t
#include <utility>    // std::swap


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  SURFACES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DSurface2D
//   class: a picture that owns its pixels: the C surface, freed when it goes.
class DSurface2D : public ::dj_surface2d
{
public:
    /**
     * @brief Makes a surface of no pixels.
     */
    DSurface2D() D_NOEXCEPT
    {
        (void)::d_surface2d_init(this,
                                 0u,
                                 0u);
    }

    /**
     * @brief Makes a surface, every pixel clear.
     *
     * @param[in] _width   its width in pixels.
     * @param[in] _height  its height. Without memory the surface is empty.
     */
    DSurface2D(
        std::size_t _width,
        std::size_t _height
    )
    {
        (void)::d_surface2d_init(this,
                                 _width,
                                 _height);
    }

    /**
     * @brief Makes a surface of an image.
     *
     * @param[in] _image  the image. Without memory the surface is empty.
     */
    explicit
    DSurface2D(
        const render3d::DImage& _image
    )
    {
        if (::d_surface2d_init(this,
                               _image.m_width,
                               _image.m_height))
        {
            ::d_surface2d_write_straight(this,
                                         _image.m_pixels.data());
        }
    }

    /**
     * @brief Copies a surface.
     *
     * @param[in] _other  the other. Without memory the copy is empty.
     */
    DSurface2D(
        const DSurface2D& _other
    )
    {
        if (::d_surface2d_init(this,
                               _other.width,
                               _other.height))
        {
            ::dj_raster2d raster;  // filled before it is read

            ::d_raster2d_init(&raster,
                              this);
            ::d_raster2d_draw_surface(&raster,
                                      &_other,
                                      nullptr,
                                      1.0);
            ::d_raster2d_release(&raster);
        }
    }

    /**
     * @brief Takes another surface's memory, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DSurface2D(
        DSurface2D&& _other
    ) D_NOEXCEPT
    {
        (void)::d_surface2d_init(this,
                                 0u,
                                 0u);
        swap(_other);
    }

    /**
     * @brief Frees the surface.
     */
    ~DSurface2D()
    {
        ::d_surface2d_release(this);
    }

    /**
     * @brief Takes another surface: a copy of it, or, where it is given up, the
     *        surface itself.
     *
     * @param[in] _other  the other.
     * @return this surface.
     */
    DSurface2D& operator=(
        DSurface2D _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two surfaces.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DSurface2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_surface2d&>(*this),
                  static_cast< ::dj_surface2d&>(_other));

        return;
    }

    /**
     * @brief Whether there are no pixels.
     *
     * @return `true` if so: none were asked for, or there was no memory.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (pixels == nullptr);
    }

    /**
     * @brief Makes every pixel one colour.
     *
     * @param[in] _color  the colour, not multiplied by its alpha.
     */
    void clear(
        ::dj_color_rgba_u8 _color
    ) D_NOEXCEPT
    {
        ::d_surface2d_clear(this,
                            _color);

        return;
    }

    /**
     * @brief One pixel's colour, not multiplied by its alpha.
     *
     * @param[in] _x  the column.
     * @param[in] _y  the row.
     * @return the colour; clear black for a pixel that is not there.
     */
    D_NODISCARD
    ::dj_color_rgba_u8 pixel(
        std::size_t _x,
        std::size_t _y
    ) const D_NOEXCEPT
    {
        return ::d_surface2d_pixel(this,
                                   _x,
                                   _y);
    }

    /**
     * @brief The surface as an image: a texture, or what an image's own
     *        functions take.
     *
     * @return the image.
     */
    D_NODISCARD
    render3d::DImage image() const
    {
        render3d::DImage made = render3d::make_image(width,
                                                     height);

        ::d_surface2d_read_straight(this,
                                    made.m_pixels.data());

        return made;
    }
};


//==============================================================================
// 2.  MASKS
//==============================================================================

// 2.1    The type
//------------------------------------------------------------------------------
// 2.1.1
// DMask2D
//   class: how much of each pixel is covered, over a box of them: the C mask,
// freed when it goes.
class DMask2D : public ::dj_mask2d
{
public:
    /**
     * @brief Makes a mask of no pixels.
     */
    DMask2D() D_NOEXCEPT
    {
        (void)::d_mask2d_init(this,
                              0,
                              0,
                              0u,
                              0u);
    }

    /**
     * @brief Makes a mask that covers nothing.
     *
     * @param[in] _x       its near corner's column.
     * @param[in] _y       its near corner's row.
     * @param[in] _width   its width in pixels.
     * @param[in] _height  its height. Without memory the mask is empty.
     */
    DMask2D(
        long        _x,
        long        _y,
        std::size_t _width,
        std::size_t _height
    )
    {
        (void)::d_mask2d_init(this,
                              _x,
                              _y,
                              _width,
                              _height);
    }

    /**
     * @brief Copies a mask.
     *
     * @param[in] _other  the other. Without memory the copy is empty.
     */
    DMask2D(
        const DMask2D& _other
    )
    {
        if (::d_mask2d_init(this,
                            _other.x,
                            _other.y,
                            _other.width,
                            _other.height))
        {
            std::copy(_other.cover,
                      _other.cover + (_other.width * _other.height),
                      cover);
        }
    }

    /**
     * @brief Takes another mask's memory, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DMask2D(
        DMask2D&& _other
    ) D_NOEXCEPT
    {
        (void)::d_mask2d_init(this,
                              0,
                              0,
                              0u,
                              0u);
        swap(_other);
    }

    /**
     * @brief Frees the mask.
     */
    ~DMask2D()
    {
        ::d_mask2d_release(this);
    }

    /**
     * @brief Takes another mask: a copy of it, or, where it is given up, the
     *        mask itself.
     *
     * @param[in] _other  the other.
     * @return this mask.
     */
    DMask2D& operator=(
        DMask2D _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two masks.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DMask2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_mask2d&>(*this),
                  static_cast< ::dj_mask2d&>(_other));

        return;
    }

    /**
     * @brief Whether there are no pixels.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (cover == nullptr);
    }

    /**
     * @brief Leaves the mask only what another covers too.
     *
     * @param[in] _other  the other.
     * @return this mask.
     */
    DMask2D& meet(
        const ::dj_mask2d& _other
    ) D_NOEXCEPT
    {
        ::d_mask2d_meet(this,
                        &_other);

        return *this;
    }

    /**
     * @brief Blurs the mask.
     *
     * @param[in] _deviation  how far it spreads, in pixels.
     * @return `true`, or `false` without memory, the mask as it was.
     */
    bool blur(
        double _deviation
    )
    {
        return ::d_mask2d_blur(this,
                               _deviation);
    }
};


//==============================================================================
// 3.  PAINTS
//==============================================================================

// 3.1    The type
//------------------------------------------------------------------------------
// 3.1.1
// DPaint2D
//   struct: what a shape is filled with: the C paint, made in one expression.
struct DPaint2D : public ::dj_paint2d
{
    /**
     * @brief Makes a paint of one colour.
     *
     * @param[in] _color  the colour, not multiplied by its alpha.
     */
    DPaint2D(
        ::dj_color_rgba_u8 _color
    ) D_NOEXCEPT
        : ::dj_paint2d(::d_paint2d_solid(_color))
    {}

    /**
     * @brief Takes the C face's paint.
     *
     * @param[in] _paint  the paint.
     */
    DPaint2D(
        const ::dj_paint2d& _paint
    ) D_NOEXCEPT
        : ::dj_paint2d(_paint)
    {}

    /**
     * @brief A gradient along a line.
     *
     * @param[in] _from   where it starts.
     * @param[in] _to     where it ends.
     * @param[in] _stops  its colours, which outlive the paint.
     * @param[in] _count  how many.
     * @return the paint.
     */
    D_NODISCARD
    static DPaint2D linear(
        ::dj_point2d             _from,
        ::dj_point2d             _to,
        const ::dj_paint2d_stop* _stops,
        std::size_t              _count
    ) D_NOEXCEPT
    {
        return DPaint2D(::d_paint2d_linear(_from,
                                           _to,
                                           _stops,
                                           _count));
    }

    /**
     * @brief A gradient along a line, its colours in an array.
     *
     * @tparam Count  how many colours.
     * @param[in] _from   where it starts.
     * @param[in] _to     where it ends.
     * @param[in] _stops  its colours, which outlive the paint.
     * @return the paint.
     */
    template<std::size_t Count>
    D_NODISCARD
    static DPaint2D linear(
        ::dj_point2d _from,
        ::dj_point2d _to,
        const ::dj_paint2d_stop (&_stops)[Count]
    ) D_NOEXCEPT
    {
        return linear(_from,
                      _to,
                      _stops,
                      Count);
    }

    /**
     * @brief A gradient out from a point.
     *
     * @param[in] _middle  the point.
     * @param[in] _radius  how far out it ends.
     * @param[in] _stops   its colours, which outlive the paint.
     * @param[in] _count   how many.
     * @return the paint.
     */
    D_NODISCARD
    static DPaint2D radial(
        ::dj_point2d             _middle,
        double                   _radius,
        const ::dj_paint2d_stop* _stops,
        std::size_t              _count
    ) D_NOEXCEPT
    {
        return DPaint2D(::d_paint2d_radial(_middle,
                                           _radius,
                                           _stops,
                                           _count));
    }

    /**
     * @brief A surface as a paint, blended between its pixels.
     *
     * @param[in] _surface  the surface, which outlives the paint.
     * @param[in] _place    from its pixels to the shape's space.
     * @return the paint.
     */
    D_NODISCARD
    static DPaint2D picture(
        const ::dj_surface2d& _surface,
        const ::dj_affine2d&  _place
    ) D_NOEXCEPT
    {
        return DPaint2D(::d_paint2d_surface(&_surface,
                                            _place));
    }

    /**
     * @brief The paint, moved with a transform.
     *
     * @param[in] _by  the transform.
     * @return the paint, its place after the transform.
     */
    D_NODISCARD
    DPaint2D placed(
        const ::dj_affine2d& _by
    ) const D_NOEXCEPT
    {
        DPaint2D moved(*this);

        moved.place = ::d_affine2d_after(_by,
                                         place);

        return moved;
    }
};

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SURFACE2D_HPP
