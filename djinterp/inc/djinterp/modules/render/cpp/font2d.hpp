/*******************************************************************************
* djinterp [render]                                                   font2d.hpp
*
* Letters as paths, as a value: c/font2d.h's.
*   A DFont2D is a dj_font2d with nothing added. It is the module's own letters
* unless it is made of a TrueType file, whose bytes stay the caller's and
* outlive it.
*
* HOW TO USE
* ----------
*     DFont2D font;
*     double  wide  = font.width("Hello", 16.0);
*     DPath2D hello = font.text("Hello", 16.0, 20.0, 40.0);
*
*   Of a file's bytes:
*     DFont2D::result serif = DFont2D::truetype(bytes.data(), bytes.size());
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
* path:      /inc/djinterp/modules/render/cpp/font2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FONTS
    -----
    1.  The type
         1.  DFont2D
*/

#ifndef DJINTERP_RENDER_FONT2D_HPP
#define DJINTERP_RENDER_FONT2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/font2d.h"              // dj_font2d
#include "./path2d.hpp"               // DPath2D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view
// std
#include <cstddef>  // std::size_t


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  FONTS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DFont2D
//   struct: a font: the C one, begun as the module's own letters.
struct DFont2D : public ::dj_font2d
{
    // result
    //   type: a font, or what is wrong with its bytes.
    using result = re_std::expected<DFont2D, ::dj_font2d_status>;

    /**
     * @brief Makes the module's own letters.
     *
     * @param[in] _weight  their pen, in ems.
     */
    explicit
    DFont2D(
        double _weight = D_FONT2D_REGULAR
    ) D_NOEXCEPT
    {
        ::d_font2d_init_builtin(this,
                                _weight);
    }

    /**
     * @brief Makes a font of a TrueType file.
     *
     * @param[in] _bytes   the file, which outlives the font.
     * @param[in] _length  its length.
     * @param[in] _index   which font of a collection.
     * @return the font, or why there is none.
     */
    D_NODISCARD
    static result truetype(
        const re_std::uint8_t* _bytes,
        std::size_t            _length,
        unsigned int           _index  = 0u
    )
    {
        DFont2D                  font;
        const ::dj_font2d_status status = ::d_font2d_init_truetype(&font,
                                                                   _bytes,
                                                                   _length,
                                                                   _index);

        if (status != D_FONT2D_OK)
        {
            return re_std::unexpected< ::dj_font2d_status>(status);
        }

        return font;
    }

    /**
     * @brief Whether the font has a letter.
     *
     * @param[in] _letter  the letter.
     * @return `true` if so.
     */
    D_NODISCARD
    bool has(
        char32_t _letter
    ) const D_NOEXCEPT
    {
        return ::d_font2d_has(this,
                              _letter);
    }

    /**
     * @brief How far the next letter is from a letter, in ems.
     *
     * @param[in] _letter  the letter.
     * @return the distance.
     */
    D_NODISCARD
    double advance(
        char32_t _letter
    ) const D_NOEXCEPT
    {
        return ::d_font2d_advance(this,
                                  _letter);
    }

    /**
     * @brief How much nearer, or farther, a pair of letters is set, in ems.
     *
     * @param[in] _left   the first letter.
     * @param[in] _right  the second.
     * @return what is added to the distance.
     */
    D_NODISCARD
    double kern(
        char32_t _left,
        char32_t _right
    ) const D_NOEXCEPT
    {
        return ::d_font2d_kern(this,
                               _left,
                               _right);
    }

    /**
     * @brief How wide a line of text is.
     *
     * @param[in] _text  the text, UTF-8.
     * @param[in] _size  an em, in the unit asked for.
     * @return the width.
     */
    D_NODISCARD
    double width(
        re_std::string_view _text,
        double              _size
    ) const D_NOEXCEPT
    {
        return ::d_font2d_text_width(this,
                                     _text.data(),
                                     _text.size(),
                                     _size);
    }

    /**
     * @brief A line of text as a path.
     *
     * @param[in] _text  the text, UTF-8.
     * @param[in] _size  an em, in the path's unit.
     * @param[in] _x     where it begins.
     * @param[in] _y     its baseline.
     * @return the letters, to be filled by the nonzero rule.
     */
    D_NODISCARD
    DPath2D text(
        re_std::string_view _text,
        double              _size,
        double              _x    = 0.0,
        double              _y    = 0.0
    ) const
    {
        DPath2D letters;

        (void)::d_font2d_add_text(this,
                                  _text.data(),
                                  _text.size(),
                                  _size,
                                  _x,
                                  _y,
                                  &letters);

        return letters;
    }
};

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_FONT2D_HPP
