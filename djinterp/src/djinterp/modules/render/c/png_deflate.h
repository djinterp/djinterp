/*******************************************************************************
* djinterp [render]                                                png_deflate.h
*
*   Deflate, for png.c alone: the compression of a PNG file's rows, the same
* bytes in every build. Nothing installs it.
*
* HOW TO USE
* ----------
*   d_png_internal_deflate gives a zlib stream of its input, in memory of its
* own that the caller frees.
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
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/png_deflate.h
* link(s):   https://www.rfc-editor.org/rfc/rfc1951
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COMPRESSING
    -----------
    1.  A stream
         1.  d_png_internal_deflate
*/

#ifndef DJINTERP_C_RENDER_PNG_DEFLATE_H
#define DJINTERP_C_RENDER_PNG_DEFLATE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  COMPRESSING
//==============================================================================

// 1.1    A stream
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Compresses bytes as a zlib stream.
 *
 * @param[in]  _in     the bytes.
 * @param[in]  _count  how many; above 0.
 * @param[out] _size   receives the stream's length.
 * @return the stream, which the caller frees; NULL without memory.
 */
uint8_t*
d_png_internal_deflate(
    const uint8_t* _in,
    size_t         _count,
    size_t*        _size
);


#endif  // DJINTERP_C_RENDER_PNG_DEFLATE_H
