/*******************************************************************************
* djinterp [render]                                                        png.c
*
*   PNG files (png.h): the chunks, and the rows' filters.
*   Each row is written as its difference from what is left of it, above it, or
* a mean or a guess of the two, whichever leaves the smallest numbers, added
* up as if they could be below 0: PNG's own rule of thumb for colours that
* change slowly.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/png.c
* link(s):   https://www.w3.org/TR/png-3/#9Filters
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/png.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, free
#include <string.h>   // memcpy
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // pixels
#include "./png_deflate.h"  // d_png_internal_deflate
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// FILTERS
//   constant: how many ways a row may be written.
#define FILTERS 5u

/**
 * @brief Goes on with a CRC-32 over some bytes.
 *
 * @param[in] _crc    the sum so far.
 * @param[in] _bytes  the bytes.
 * @param[in] _count  how many.
 * @return the sum, half a byte at a time.
 */
static
uint32_t
d_internal_png_crc(
    uint32_t       _crc,
    const uint8_t* _bytes,
    size_t         _count
)
{
    static const uint32_t TABLE[16] =
        { 0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu,
          0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
          0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
          0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu };
    uint32_t crc = ~_crc;

    for (size_t at = 0u; at < _count; ++at)
    {
        crc ^= _bytes[at];
        crc  = (crc >> 4) ^ TABLE[crc & 15u];
        crc  = (crc >> 4) ^ TABLE[crc & 15u];
    }

    return ~crc;
}

/**
 * @brief Writes a number as four bytes, the highest first.
 *
 * @param[out] _out    receives them.
 * @param[in]  _value  the number.
 */
static
void
d_internal_png_number(
    uint8_t* _out,
    uint32_t _value
)
{
    _out[0] = (uint8_t)(_value >> 24);
    _out[1] = (uint8_t)((_value >> 16) & 0xFFu);
    _out[2] = (uint8_t)((_value >> 8) & 0xFFu);
    _out[3] = (uint8_t)(_value & 0xFFu);

    return;
}

/**
 * @brief Writes a chunk.
 *
 * @param[in] _sink   where.
 * @param[in] _name   its four letters.
 * @param[in] _bytes  what it holds; may be NULL where _count is 0.
 * @param[in] _count  how many bytes.
 * @return true, or false where the sink took less.
 */
static
bool
d_internal_png_chunk(
    struct dj_pack_sink _sink,
    const char*         _name,
    const uint8_t*      _bytes,
    size_t              _count
)
{
    uint8_t head[8];  // filled before it is read
    uint8_t tail[4];  // filled before it is read

    d_internal_png_number(head,
                          (uint32_t)_count);
    memcpy(head + 4,
           _name,
           4u);
    d_internal_png_number(tail,
                          d_internal_png_crc(d_internal_png_crc(0u,
                                                                head + 4,
                                                                4u),
                                             _bytes,
                                             _count));

    return ( (d_sink_emit(_sink,
                          head,
                          sizeof(head)))  &&
             ( (_count == 0u) ||
               (d_sink_emit(_sink,
                            _bytes,
                            _count)) )    &&
             (d_sink_emit(_sink,
                          tail,
                          sizeof(tail))) );
}

/**
 * @brief Of what is left of a byte, above it, and above that, the nearest to
 *        the first two less the third.
 *
 * @param[in] _a  what is to the left.
 * @param[in] _b  what is above.
 * @param[in] _c  what is above and to the left.
 * @return Paeth's guess.
 */
static
uint8_t
d_internal_png_guess(
    uint8_t _a,
    uint8_t _b,
    uint8_t _c
)
{
    const int guess = ((int)_a + (int)_b) - (int)_c;
    const int a     = (guess > (int)_a) ? (guess - (int)_a) : ((int)_a - guess);
    const int b     = (guess > (int)_b) ? (guess - (int)_b) : ((int)_b - guess);
    const int c     = (guess > (int)_c) ? (guess - (int)_c) : ((int)_c - guess);

    if ( (a <= b) &&
         (a <= c) )
    {
        return _a;
    }

    return (b <= c) ? _b : _c;
}

/**
 * @brief Writes a row one way.
 *
 * @param[in]  _way     the way: PNG's number for the filter.
 * @param[in]  _row     the row.
 * @param[in]  _above   the row above it, or zeros.
 * @param[in]  _length  how many bytes.
 * @param[in]  _pixel   how many bytes a pixel takes.
 * @param[out] _out     receives the filter's number and the row.
 * @return the bytes added up, each as far from 0 as it is round the other way.
 *
 * What is left of the first pixel is 0, so it goes first, by itself.
 */
static
size_t
d_internal_png_filter(
    uint8_t        _way,
    const uint8_t* _row,
    const uint8_t* _above,
    size_t         _length,
    size_t         _pixel,
    uint8_t*       _out
)
{
    uint8_t* out = _out + 1;
    size_t   sum = 0u;

    _out[0] = _way;

    for (size_t at = 0u; at < _pixel; ++at)
    {
        const uint8_t above = _above[at];
        const uint8_t from[FILTERS] =
            { 0u, 0u, above, (uint8_t)(above / 2u), above };

        out[at] = (uint8_t)(_row[at] - from[_way]);
    }

    // a loop a way, each simple enough to be done many bytes at once
    switch (_way)
    {
        case 0u:
            memcpy(out + _pixel,
                   _row + _pixel,
                   _length - _pixel);

            break;

        case 1u:
            for (size_t at = _pixel; at < _length; ++at)
            {
                out[at] = (uint8_t)(_row[at] - _row[at - _pixel]);
            }

            break;

        case 2u:
            for (size_t at = _pixel; at < _length; ++at)
            {
                out[at] = (uint8_t)(_row[at] - _above[at]);
            }

            break;

        case 3u:
            for (size_t at = _pixel; at < _length; ++at)
            {
                out[at] =
                    (uint8_t)(_row[at] -
                              (((unsigned)_row[at - _pixel] +
                                (unsigned)_above[at]) / 2u));
            }

            break;

        default:
            for (size_t at = _pixel; at < _length; ++at)
            {
                out[at] = (uint8_t)(_row[at] - d_internal_png_guess(
                                                   _row[at - _pixel],
                                                   _above[at],
                                                   _above[at - _pixel]));
            }

            break;
    }

    for (size_t at = 0u; at < _length; ++at)
    {
        sum += (out[at] < 128u) ? out[at] : (256u - out[at]);
    }

    return sum;
}

/**
 * @brief Writes a row the way that leaves it smallest.
 *
 * @param[in]     _row     the row.
 * @param[in]     _above   the row above it, or zeros.
 * @param[in]     _length  how many bytes.
 * @param[in]     _pixel   how many bytes a pixel takes.
 * @param[in,out] _spare   room for the row and one more byte.
 * @param[out]    _out     receives the filter's number and the row.
 */
static
void
d_internal_png_best(
    const uint8_t* _row,
    const uint8_t* _above,
    size_t         _length,
    size_t         _pixel,
    uint8_t*       _spare,
    uint8_t*       _out
)
{
    size_t least = d_internal_png_filter(0u,
                                         _row,
                                         _above,
                                         _length,
                                         _pixel,
                                         _out);

    for (uint8_t way = 1u; ( (least > 0u) &&
                             (way < FILTERS) ); ++way)
    {
        const size_t sum = d_internal_png_filter(way,
                                                 _row,
                                                 _above,
                                                 _length,
                                                 _pixel,
                                                 _spare);

        if (sum < least)
        {
            least = sum;
            memcpy(_out,
                   _spare,
                   _length + 1u);
        }
    }

    return;
}

/**
 * @brief A surface's rows, filtered.
 *
 * @param[in]  _surface  the surface.
 * @param[out] _pixel    receives how many bytes a pixel takes: 3 where every
 *                       one is opaque, 4 where not.
 * @param[out] _size     receives how many bytes in all.
 * @return the bytes, which the caller frees; NULL without memory.
 */
static
uint8_t*
d_internal_png_rows(
    const struct dj_surface2d* _surface,
    size_t*                    _pixel,
    size_t*                    _size
)
{
    const size_t pixels = _surface->width * _surface->height;
    size_t       whole;   // filled before it is read
    size_t       length;  // filled before it is read
    size_t       bytes;   // filled before it is read

    // a row and its filter, every row; a row of zeros to stand above the
    // first, and one to try filters in
    if ( (d_ckd_mul(&whole,
                    pixels,
                    4u))                ||
         (d_ckd_add(&length,
                    4u * _surface->width,
                    1u))                ||
         (d_ckd_mul(&bytes,
                    length,
                    _surface->height))  ||
         (d_ckd_add(&bytes,
                    bytes,
                    2u * length)) )
    {
        return NULL;
    }

    uint8_t* straight = (uint8_t*)calloc(whole,
                                         1u);
    uint8_t* rows     = (uint8_t*)calloc(bytes,
                                         1u);
    bool     opaque   = true;

    if ( (!straight) ||
         (!rows) )
    {
        free(straight);
        free(rows);

        return NULL;
    }

    d_surface2d_read_straight(_surface,
                              straight);

    for (size_t at = 0u; ( (opaque) &&
                           (at < pixels) ); ++at)
    {
        opaque = (straight[(4u * at) + 3u] == 255u);
    }

    *_pixel = (opaque) ? 3u : 4u;

    // the alphas taken out, in place
    for (size_t at = 0u; ( (opaque) &&
                           (at < pixels) ); ++at)
    {
        straight[3u * at]        = straight[4u * at];
        straight[(3u * at) + 1u] = straight[(4u * at) + 1u];
        straight[(3u * at) + 2u] = straight[(4u * at) + 2u];
    }

    const size_t   row   = *_pixel * _surface->width;
    const uint8_t* zeros = rows + (bytes - length);
    uint8_t*       spare = rows + (bytes - (2u * length));

    for (size_t y = 0u; y < _surface->height; ++y)
    {
        const uint8_t* above = (y > 0u) ? (straight + ((y - 1u) * row)) : zeros;

        d_internal_png_best(straight + (y * row),
                            above,
                            row,
                            *_pixel,
                            spare,
                            rows + (y * (row + 1u)));
    }

    free(straight);
    *_size = (row + 1u) * _surface->height;

    return rows;
}


//==============================================================================
// 2.  WRITING
//==============================================================================

/*
d_png_write
  The signature and its chunks: what the picture is, that it is sRGB, how fine
it is, its rows, and the end.
*/
bool
d_png_write(
    const struct dj_surface2d* _surface,
    double                     _scale,
    struct dj_pack_sink        _sink
)
{
    static const uint8_t SIGNATURE[8] =
        { 0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au };
    static const uint8_t SRGB[1]     = { 0u };
    uint8_t              header[13]  = { 0u };
    uint8_t              fineness[9] = { 0u };
    size_t               pixel       = 4u;
    size_t               size        = 0u;
    size_t               packed_size = 0u;

    // a side is kept in 31 bits
    if ( (!_surface->pixels)              ||
         (_surface->width == 0u)          ||
         (_surface->height == 0u)         ||
         (_surface->width > 0x7FFFFFFFu)  ||
         (_surface->height > 0x7FFFFFFFu) )
    {
        return false;
    }

    uint8_t* rows   = d_internal_png_rows(_surface,
                                          &pixel,
                                          &size);
    uint8_t* packed = (rows) ? d_png_internal_deflate(rows,
                                                      size,
                                                      &packed_size) : NULL;

    free(rows);

    if ( (!packed) ||
         (packed_size > 0x7FFFFFFFu) )
    {
        free(packed);

        return false;
    }

    d_internal_png_number(header,
                          (uint32_t)_surface->width);
    d_internal_png_number(header + 4,
                          (uint32_t)_surface->height);
    header[8] = 8u;
    header[9] = (pixel == 3u) ? 2u : 6u;

    // pixels a metre, each way: 96 an inch, of 0.0254 metres
    const double   metre =
        (_scale > 0.0) ? ((_scale * 96.0) / 0.0254) : (96.0 / 0.0254);
    const uint32_t fine  =
        (metre < 2147483647.0) ? (uint32_t)(metre + 0.5) : 2147483647u;

    d_internal_png_number(fineness,
                          fine);
    d_internal_png_number(fineness + 4,
                          fine);
    fineness[8] = 1u;

    const bool written = ( (d_sink_emit(_sink,
                                        SIGNATURE,
                                        sizeof(SIGNATURE)))          &&
                           (d_internal_png_chunk(_sink,
                                                 "IHDR",
                                                 header,
                                                 sizeof(header)))    &&
                           (d_internal_png_chunk(_sink,
                                                 "sRGB",
                                                 SRGB,
                                                 sizeof(SRGB)))      &&
                           (d_internal_png_chunk(_sink,
                                                 "pHYs",
                                                 fineness,
                                                 sizeof(fineness)))  &&
                           (d_internal_png_chunk(_sink,
                                                 "IDAT",
                                                 packed,
                                                 packed_size))       &&
                           (d_internal_png_chunk(_sink,
                                                 "IEND",
                                                 NULL,
                                                 0u)) );

    free(packed);

    return written;
}
