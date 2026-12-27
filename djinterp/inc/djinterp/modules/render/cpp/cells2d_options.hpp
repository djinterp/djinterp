/*******************************************************************************
* djinterp [render]                                          cells2d_options.hpp
*
* How a scene is drawn in a terminal's cells, and how those are written:
* cells2d.hpp's options, in a header of their own.
*
* HOW TO USE
* ----------
*     DCells2DOptions options = DCells2DOptions::of_terminal();
*
*     options.columns = 100u;
*     DCells2D cells(scene, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/cells2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/cells2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a scene is drawn in them
         1.  DCells2DOptions
*/

#ifndef DJINTERP_RENDER_CELLS2D_OPTIONS_HPP
#define DJINTERP_RENDER_CELLS2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/cells2d_options.h"  // dj_cells2d_options


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a scene is drawn in them
//------------------------------------------------------------------------------
// 1.1.1
// DCells2DOptions
//   struct: how a scene is drawn in them: the C one, begun with its defaults.
struct DCells2DOptions : public ::dj_cells2d_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DCells2DOptions() D_NOEXCEPT
    {
        ::d_cells2d_options_init(this);
    }

    /**
     * @brief The defaults, with what the environment says of the terminal.
     *
     * @return them.
     */
    D_NODISCARD
    static DCells2DOptions of_terminal() D_NOEXCEPT
    {
        DCells2DOptions made;

        ::d_cells2d_options_of_terminal(&made);

        return made;
    }
};

static_assert(sizeof(DCells2DOptions) == sizeof( ::dj_cells2d_options),
              "a DCells2DOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_CELLS2D_OPTIONS_HPP
