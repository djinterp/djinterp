/*******************************************************************************
* djinterp [render]                                              scene2d_svg.hpp
*
* A scene as an SVG document, in C++: c/scene2d_svg.h's.
*
* HOW TO USE
* ----------
*     std::string text = svg(scene);
*
*   With names of one's own:
*     DScene2DSvgOptions options;
*
*     options.named_by(names);  // names(number) gives a const char*
*     options.themable = true;
*     svg(make_sink(stream), scene, options);
*
* OPTIONS
* -------
*   DScene2DSvgOptions, in scene2d_svg_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/scene2d_svg.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WRITING
    -------
    1.  A scene
         1.  svg
*/

#ifndef DJINTERP_RENDER_SCENE2D_SVG_HPP
#define DJINTERP_RENDER_SCENE2D_SVG_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/sink_common.h"  // dj_pack_sink
#include "../../../cpp/djinterp.hpp"      // framework root
#include "../../../cpp/util/output/output_stream_std.hpp"  // make_sink
#include "../c/scene2d_svg.h"              // d_scene2d_write_svg
#include "./scene2d_svg_options.hpp"       // DScene2DSvgOptions
// std
#include <string>  // std::string


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  WRITING
//==============================================================================

// 1.1    A scene
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Writes a scene as an SVG document.
 *
 * @param[in] _scene    the scene, finished.
 * @param[in] _options  how.
 * @return the document; none without memory.
 */
D_NODISCARD inline
std::string
svg(
    const ::dj_scene2d&       _scene,
    const DScene2DSvgOptions& _options = DScene2DSvgOptions()
)
{
    std::string text;

    if (!::d_scene2d_write_svg(&_scene,
                               &_options,
                               make_sink(text)))
    {
        text.clear();
    }

    return text;
}

/**
 * @brief Writes a scene as an SVG document to a sink.
 *
 * @param[in] _sink     where the text goes: make_sink makes one of a string or
 *                      a stream.
 * @param[in] _scene    the scene, finished.
 * @param[in] _options  how.
 * @return `true` if the sink took all of it.
 */
inline
bool
svg(
    const ::dj_pack_sink&     _sink,
    const ::dj_scene2d&       _scene,
    const DScene2DSvgOptions& _options = DScene2DSvgOptions()
)
{
    return ::d_scene2d_write_svg(&_scene,
                                 &_options,
                                 _sink);
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SCENE2D_SVG_HPP
