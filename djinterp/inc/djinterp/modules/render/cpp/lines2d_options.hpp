/*******************************************************************************
* djinterp [render]                                          lines2d_options.hpp
*
* How lines are drawn: lines2d.hpp's options, in a header of their own.
*
* HOW TO USE
* ----------
*     DLines2DOptions options;
*
*     options.course = D_PATH2D_COURSE_SMOOTH;
*     lines.lay(chart, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/lines2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/lines2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How lines are drawn
         1.  DLines2DOptions
*/

#ifndef DJINTERP_RENDER_LINES2D_OPTIONS_HPP
#define DJINTERP_RENDER_LINES2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/lines2d_options.h"  // dj_lines2d_options


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How lines are drawn
//------------------------------------------------------------------------------
// 1.1.1
// DLines2DOptions
//   struct: how lines are drawn: the C one, begun with its defaults.
struct DLines2DOptions : public ::dj_lines2d_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DLines2DOptions() D_NOEXCEPT
    {
        ::d_lines2d_options_init(this);
    }
};

static_assert(sizeof(DLines2DOptions) == sizeof( ::dj_lines2d_options),
              "a DLines2DOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_LINES2D_OPTIONS_HPP
