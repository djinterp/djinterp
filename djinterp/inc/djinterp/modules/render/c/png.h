/*******************************************************************************
* djinterp [render]                                                        png.h
*
* A surface as a PNG file.
*   The file is written through a sink (c/util/sink_common.h), so that it goes
* to a buffer, a stream or a file alike. It holds the surface's colours whole,
* eight bits a channel, says that they are sRGB, and leaves the alpha out where
* every pixel is opaque.
*   The rows are filtered and compressed by the module itself, so that one
* picture is the same bytes in every build, whether or not the build has zlib:
* a program can keep a picture and compare it.
*
* HOW TO USE
* ----------
*     struct dj_pack_buffer_sink room;
*
*     d_pack_buffer_sink_init(&room, bytes, sizeof(bytes));
*     if (d_png_write(&page, 1.0, d_pack_sink_from_buffer(&room)))
*     {
*         ...  // room.written bytes of a PNG file
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/png.h
* link(s):   https://www.w3.org/TR/png-3/
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WRITING
    -------
    1.  A file
         1.  d_png_write
*/

#ifndef DJINTERP_C_RENDER_PNG_H
#define DJINTERP_C_RENDER_PNG_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"          // framework root
#include "../../../c/util/sink_common.h"  // dj_pack_sink
#include "./surface2d.h"                  // dj_surface2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WRITING
//==============================================================================

// 1.1    A file
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Writes a surface as a PNG file.
 *
 * @param[in] _surface  the surface; not empty.
 * @param[in] _scale    how many of its pixels there are to one of the page's,
 *                      96 of which are an inch: 1 for a picture shown at its
 *                      own size, 2 for one drawn twice as fine.
 * @param[in] _sink     where the bytes go.
 * @return true, or false for an empty surface, without memory, or where the
 *         sink took less than it was given.
 */
bool
d_png_write(
    const struct dj_surface2d* _surface,
    double                     _scale,
    struct dj_pack_sink        _sink
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PNG_H
