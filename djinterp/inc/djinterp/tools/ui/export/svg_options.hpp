/*******************************************************************************
* djinterp [tools]                                               svg_options.hpp
*
* SVG export's options: the settings a whole document shares.
*   to_svg and field_svg (svg.hpp) write a document with a background, a font
* for its labels and a title; svg_text_metrics derives from the font the text
* metrics a layout made elsewhere needs. Those settings live here, in a file of
* their own, as a header's options do when other code fills them in: the tools
* that save a field panel as SVG do.
*
* HOW TO USE
* ----------
*   Make a DSvgOptions, change what differs from its defaults - an opaque white
* background, monospace at 12, no title - and pass it to to_svg or field_svg.
*
* OPTIONS
* -------
*   DSvgOptions: the background (left out at zero alpha), the font family
* (monospace) and size (12), and a title.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of
* djinterp::ui's is, though the module's own floor is C++11: the FLOOR note
* below says why.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/ui/export/svg_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_EXPORT_SVG_OPTIONS_HPP
#define DJINTERP_TOOLS_UI_EXPORT_SVG_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
// djinterp [ui]
#include "../types.hpp"  // DScalar, DRgba


NS_DJINTERP
NS_UI

// DSvgOptions
//   struct: document-wide settings. A background with zero alpha is omitted.
struct DSvgOptions
{
    DRgba       background  = DRgba(1.0f,
                                    1.0f,
                                    1.0f,
                                    1.0f);
    std::string font_family = "monospace";
    DScalar     font_size   = 12.0;
    std::string title;
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_EXPORT_SVG_OPTIONS_HPP
