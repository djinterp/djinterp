/*******************************************************************************
* djinterp [render]                                         matrix2d_options.hpp
*
* How a table of what is tied to what is drawn: matrix2d.hpp's options, in a
* header of their own.
*
* HOW TO USE
* ----------
*     DMatrix2DOptions options;
*
*     options.symmetric = true;
*     table.lay(things, ties, look, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/matrix2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/matrix2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a matrix is drawn
         1.  DMatrix2DOptions
*/

#ifndef DJINTERP_RENDER_MATRIX2D_OPTIONS_HPP
#define DJINTERP_RENDER_MATRIX2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/matrix2d_options.h"  // dj_matrix2d_options


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a matrix is drawn
//------------------------------------------------------------------------------
// 1.1.1
// DMatrix2DOptions
//   struct: how a matrix is drawn: the C one, begun with its defaults.
struct DMatrix2DOptions : public ::dj_matrix2d_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DMatrix2DOptions() D_NOEXCEPT
    {
        ::d_matrix2d_options_init(this);
    }
};

static_assert(sizeof(DMatrix2DOptions) == sizeof( ::dj_matrix2d_options),
              "a DMatrix2DOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_MATRIX2D_OPTIONS_HPP
