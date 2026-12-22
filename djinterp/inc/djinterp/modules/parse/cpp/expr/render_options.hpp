/*******************************************************************************
* djinterp [parse.expr]                                       render_options.hpp
*
* Expression core v2's C++ face: the renderer's options.
*   DRenderOptions is dj_parse_expr_render_options (render_options.h),
* zeroed: leaves as their spans' text where a text is given, holes as "?",
* the author's groups not kept. A DRenderOptions is passed as the C options.
*
* HOW TO USE
* ----------
*   Make a DRenderOptions, set what differs, and pass it to a render
* (render.hpp, which includes this header):
*         DRenderOptions options;
*         options.flags = D_PARSE_EXPR_RENDER_COMPACT;
*
* OPTIONS
* -------
*   DRenderOptions: the C render options' atom writer, source text, a hole's
* spelling and flags.
*
* CONFIGURATION
* -------------
*   Compiles at C++98 and later, over the C core's options
* (render_options.h), so the C core's knobs apply (cfg_parse.h). Built only
* with D_CFG_PARSE_EXPR_RENDER on.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/expr/render_options.hpp
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  DRenderOptions
*/

#ifndef DJINTERP_PARSE_EXPR_RENDER_OPTIONS_HPP
#define DJINTERP_PARSE_EXPR_RENDER_OPTIONS_HPP 1

// djinterp
#include "./term.hpp"                     // NS_EXPR
#include "../../c/expr/render_options.h"  // dj_parse_expr_render_options
// std
#include <cstring>  // std::memset

#if (D_INTERNAL_PARSE_EXPR_RENDER == 1)


NS_DJINTERP
NS_PARSE
NS_EXPR


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    DRenderOptions
//------------------------------------------------------------------------------
// DRenderOptions
//   class: the render's options (render_options.h 1.2.2), zeroed: leaves as
// their spans' text where `DText` is given, holes as "?", the author's groups
// not kept.
class DRenderOptions : public ::dj_parse_expr_render_options
{
public:
    DRenderOptions()
    {
        std::memset(static_cast< ::dj_parse_expr_render_options* >(this), 0,
                    sizeof(::dj_parse_expr_render_options));
    }
};

// a DRenderOptions is the C options, and is passed as them
D_STATIC_ASSERT(sizeof(DRenderOptions) ==
                    sizeof(::dj_parse_expr_render_options),
                "DRenderOptions must add nothing to the C options");

NS_END  // expr
NS_END  // parse
NS_END  // djinterp

#endif  // D_INTERNAL_PARSE_EXPR_RENDER


#endif  // DJINTERP_PARSE_EXPR_RENDER_OPTIONS_HPP
