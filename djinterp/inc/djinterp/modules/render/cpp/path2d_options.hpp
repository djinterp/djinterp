/*******************************************************************************
* djinterp [render]                                           path2d_options.hpp
*
* How a path is stroked: path2d.hpp's options, in a header of their own. They
* are the C face's (c/path2d_options.h), with its defaults in place from the
* start; every field, and every value one takes, is described there.
*
* HOW TO USE
* ----------
*     DStroke2D pen(3.0, D_PATH2D_CAP_ROUND, D_PATH2D_JOIN_ROUND);
*   then hand it to path2d.hpp's DPath2D::outline or raster2d.hpp's
* DRaster2D::stroke, or, being the C options, to the C face.
*
* OPTIONS
* -------
*   DStroke2D: dj_path2d_stroke's fields.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/path2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  What a path is stroked with
         1.  DStroke2D
*/

#ifndef DJINTERP_RENDER_PATH2D_OPTIONS_HPP
#define DJINTERP_RENDER_PATH2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/path2d_options.h"      // dj_path2d_stroke
// std
#include <cstddef>  // std::size_t


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    What a path is stroked with
//------------------------------------------------------------------------------
// 1.1.1
// DStroke2D
//   struct: a pen: the C options, with their defaults in place. It adds
// nothing to them, so one is the other.
struct DStroke2D : public ::dj_path2d_stroke
{
    /**
     * @brief Takes the defaults, but for what is given.
     *
     * @param[in] _width  how wide.
     * @param[in] _cap    how a line ends.
     * @param[in] _join   how it turns a corner.
     */
    explicit
    DStroke2D(
        double           _width = 1.0,
        ::dj_path2d_cap  _cap   = D_PATH2D_CAP_BUTT,
        ::dj_path2d_join _join  = D_PATH2D_JOIN_MITER
    )
    {
        ::d_path2d_stroke_init(this);
        width = _width;
        cap   = _cap;
        join  = _join;
    }

    /**
     * @brief Breaks the line into dashes.
     *
     * @param[in] _dashes  the lengths of a dash, a gap, and so on; they outlive
     *                     the pen.
     * @param[in] _count   how many.
     * @param[in] _offset  how far into them a path begins.
     * @return this pen.
     */
    DStroke2D& dash(
        const double* _dashes,
        std::size_t   _count,
        double        _offset = 0.0
    ) D_NOEXCEPT
    {
        dashes      = _dashes;
        dash_count  = _count;
        dash_offset = _offset;

        return *this;
    }
};

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PATH2D_OPTIONS_HPP
