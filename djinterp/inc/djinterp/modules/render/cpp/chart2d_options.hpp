/*******************************************************************************
* djinterp [render]                                          chart2d_options.hpp
*
* What is chosen of any chart: chart2d.hpp's options, in a header of their own.
*
* HOW TO USE
* ----------
*     DChart2DOptions options;
*
*     options.from = 0.0;
*     DChart2D chart(look, box, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/chart2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/chart2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  What is chosen of any chart
         1.  DChart2DOptions
*/

#ifndef DJINTERP_RENDER_CHART2D_OPTIONS_HPP
#define DJINTERP_RENDER_CHART2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/chart2d_options.h"  // dj_chart2d_options


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    What is chosen of any chart
//------------------------------------------------------------------------------
// 1.1.1
// DChart2DOptions
//   struct: what is chosen of any chart: the C one, begun with its defaults.
struct DChart2DOptions : public ::dj_chart2d_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DChart2DOptions() D_NOEXCEPT
    {
        ::d_chart2d_options_init(this);
    }
};

static_assert(sizeof(DChart2DOptions) == sizeof( ::dj_chart2d_options),
              "a DChart2DOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_CHART2D_OPTIONS_HPP
