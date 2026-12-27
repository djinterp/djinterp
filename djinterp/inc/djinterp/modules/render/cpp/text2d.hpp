/*******************************************************************************
* djinterp [render]                                                   text2d.hpp
*
* How wide a line of text is taken to be, of strings: c/text2d.h's.
*
* HOW TO USE
* ----------
*     double      wide  = text2d_width("Set Position", 13.0, 600);
*     std::string label = text2d_fit(name, 13.0, 90.0);   // "Set Pos..."
*     auto        lines = text2d_break(name, 12.0);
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
* path:      /inc/djinterp/modules/render/cpp/text2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WIDTHS
    ------
    1.  Of a text
         1.  text2d_width
         2.  text2d_fit
         3.  text2d_break
*/

#ifndef DJINTERP_RENDER_TEXT2D_HPP
#define DJINTERP_RENDER_TEXT2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/text2d.h"              // d_text2d_width
// re_std
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  WIDTHS
//==============================================================================

// 1.1    Of a text
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief How wide a line of text is.
 *
 * @param[in] _text    the text, UTF-8.
 * @param[in] _em      an em.
 * @param[in] _weight  the weight, 100 to 900.
 * @return its width, in the unit of _em.
 */
D_NODISCARD inline
double
text2d_width(
    re_std::string_view _text,
    double              _em,
    int                 _weight = 400
) D_NOEXCEPT
{
    return ::d_text2d_width(_text.data(),
                            _text.size(),
                            _em,
                            _weight);
}

// 1.1.2
/**
 * @brief A line of text, or as much of it as a width holds with an ellipsis.
 *
 * @param[in] _text    the text, UTF-8.
 * @param[in] _em      an em.
 * @param[in] _width   the width there is.
 * @param[in] _weight  the weight, 100 to 900.
 * @return the text.
 */
D_NODISCARD inline
std::string
text2d_fit(
    re_std::string_view _text,
    double              _em,
    double              _width,
    int                 _weight = 400
)
{
    bool              cut  = false;
    const std::size_t kept = ::d_text2d_fit(_text.data(),
                                            _text.size(),
                                            _em,
                                            _width,
                                            _weight,
                                            &cut);
    std::string       fits(_text.data(),
                           kept);

    if (cut)
    {
        fits += D_TEXT2D_ELLIPSIS;
    }

    return fits;
}

// 1.1.3
/**
 * @brief A line of text in two, broken at the space that makes the longer line
 *        the shortest.
 *
 * @param[in] _text    the text, UTF-8, which outlives them.
 * @param[in] _em      an em.
 * @param[in] _weight  the weight, 100 to 900.
 * @return the lines, both of _text; the second is empty where it is better
 *         whole.
 */
D_NODISCARD inline
std::pair<re_std::string_view, re_std::string_view>
text2d_break(
    re_std::string_view _text,
    double              _em,
    int                 _weight = 400
) D_NOEXCEPT
{
    double            wide = 0.0;
    const std::size_t at   = ::d_text2d_break(_text.data(),
                                              _text.size(),
                                              _em,
                                              _weight,
                                              &wide);
    const bool        two  = (at < _text.size());

    return std::pair<re_std::string_view, re_std::string_view>(
                    _text.substr(0u,
                                 at),
                    two ? _text.substr(at + 1u) : re_std::string_view());
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_TEXT2D_HPP
