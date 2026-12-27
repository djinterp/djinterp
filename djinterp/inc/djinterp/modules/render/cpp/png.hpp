/*******************************************************************************
* djinterp [render]                                                      png.hpp
*
* A picture as the bytes of a PNG file, in memory: c/png.h's writer, into a
* vector.
*
* HOW TO USE
* ----------
*     std::vector<re_std::uint8_t> file = png(page);
*
*   To write to a file as it is made, rather than to memory, hand the C face's
* d_png_write a sink of the file.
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
* path:      /inc/djinterp/modules/render/cpp/png.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WRITING
    -------
    1.  A file
         1.  png
*/

#ifndef DJINTERP_RENDER_PNG_HPP
#define DJINTERP_RENDER_PNG_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/sink_common.h"  // dj_pack_sink
#include "../../../cpp/djinterp.hpp"      // framework root
#include "../c/png.h"                     // d_png_write
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t
// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector


NS_DJINTERP
namespace render2d
{
NS_INTERNAL

    /**
     * @brief Puts what a sink is given at the end of a vector.
     *
     * @param[in] _context  the vector.
     * @param[in] _data     the bytes.
     * @param[in] _size     how many.
     * @return _size: a vector takes everything.
     */
    inline
    std::size_t
    png_take(
        void*       _context,
        const void* _data,
        std::size_t _size
    )
    {
        std::vector<re_std::uint8_t>& out  =
            *static_cast<std::vector<re_std::uint8_t>*>(_context);
        const re_std::uint8_t*        data =
            static_cast<const re_std::uint8_t*>(_data);

        out.insert(out.end(),
                   data,
                   data + _size);

        return _size;
    }

NS_END  // internal


//==============================================================================
// 1.  WRITING
//==============================================================================

// 1.1    A file
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Writes a surface as a PNG file.
 *
 * @param[in] _surface  the surface.
 * @param[in] _scale    how many of its pixels there are to one of the page's.
 * @return the file's bytes; none for an empty surface.
 */
D_NODISCARD inline
std::vector<re_std::uint8_t>
png(
    const ::dj_surface2d& _surface,
    double                _scale   = 1.0
)
{
    std::vector<re_std::uint8_t> file;
    ::dj_pack_sink               sink;  // filled before it is read

    sink.write   = &internal::png_take;
    sink.context = &file;

    if (!::d_png_write(&_surface,
                       _scale,
                       sink))
    {
        file.clear();
    }

    return file;
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PNG_HPP
