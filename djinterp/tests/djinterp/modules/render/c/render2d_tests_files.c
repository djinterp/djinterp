/*******************************************************************************
* djinterp [render]                                       render2d_tests_files.c
*
* The 2D renderer's suite, block "files": PNG files, read back by a reader made
* here, which shares nothing with the writer.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render2d_tests_files.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./render2d_tests.h"  // corresponding header

// std
#include <stdlib.h>  // abs, free, malloc
#include <string.h>  // memcmp, memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink


// dj_internal_render2d_bits
//   struct: a deflated stream being read, a bit at a time.
struct dj_internal_render2d_bits
{
    const uint8_t* in;
    size_t         count;
    size_t         at;    // the next bit
    bool           past;  // more was asked for than there is
};

// dj_internal_render2d_code
//   struct: a prefix code: how many symbols have each length, and the symbols
// in the order of their codes.
struct dj_internal_render2d_code
{
    uint16_t counts[16];
    uint16_t symbols[288];
};

/**
 * @brief The next bits of a stream, the lowest first.
 *
 * @param[in,out] _bits   the stream.
 * @param[in]     _count  how many bits.
 * @return the number they make; zeros past the end.
 */
static
uint32_t
d_internal_render2d_take(
    struct dj_internal_render2d_bits* _bits,
    unsigned                          _count
)
{
    uint32_t value = 0u;

    for (unsigned each = 0u; each < _count; ++each)
    {
        if ((_bits->at / 8u) >= _bits->count)
        {
            _bits->past = true;

            return value;
        }

        value     |=
            (uint32_t)((_bits->in[_bits->at / 8u] >> (_bits->at % 8u)) & 1u) <<
            each;
        _bits->at += 1u;
    }

    return value;
}

/**
 * @brief Makes a code of its symbols' lengths.
 *
 * @param[out] _code     receives the code.
 * @param[in]  _lengths  the lengths.
 * @param[in]  _count    how many.
 */
static
void
d_internal_render2d_code_of(
    struct dj_internal_render2d_code* _code,
    const uint8_t*                    _lengths,
    size_t                            _count
)
{
    uint16_t next[16] = { 0u };

    memset(_code,
           0,
           sizeof(*_code));

    for (size_t at = 0u; at < _count; ++at)
    {
        _code->counts[_lengths[at]] =
            (uint16_t)(_code->counts[_lengths[at]] + 1u);
    }

    _code->counts[0] = 0u;

    for (size_t length = 1u; length < 16u; ++length)
    {
        next[length] =
            (uint16_t)(next[length - 1u] + _code->counts[length - 1u]);
    }

    for (size_t at = 0u; at < _count; ++at)
    {
        if (_lengths[at] > 0u)
        {
            _code->symbols[next[_lengths[at]]++] = (uint16_t)at;
        }
    }

    return;
}

/**
 * @brief The next symbol of a stream by a code.
 *
 * @param[in,out] _bits  the stream; past its end where no code fits.
 * @param[in]     _code  the code.
 * @return the symbol.
 */
static
uint32_t
d_internal_render2d_symbol(
    struct dj_internal_render2d_bits*       _bits,
    const struct dj_internal_render2d_code* _code
)
{
    uint32_t code  = 0u;
    uint32_t first = 0u;
    uint32_t index = 0u;

    for (size_t length = 1u; length < 16u; ++length)
    {
        code |= d_internal_render2d_take(_bits,
                                         1u);

        if ((code - first) < _code->counts[length])
        {
            return _code->symbols[index + (code - first)];
        }

        index += _code->counts[length];
        first  = (first + _code->counts[length]) << 1;
        code <<= 1;
    }

    _bits->past = true;

    return 256u;
}

/**
 * @brief Reads the two codes a block brings with it.
 *
 * @param[in,out] _bits      the stream.
 * @param[out]    _literal   receives the code of bytes and runs.
 * @param[out]    _distance  receives the code of distances.
 */
static
void
d_internal_render2d_preface(
    struct dj_internal_render2d_bits* _bits,
    struct dj_internal_render2d_code* _literal,
    struct dj_internal_render2d_code* _distance
)
{
    static const uint8_t             ORDER[19] =
        { 16u, 17u, 18u, 0u, 8u, 7u, 9u, 6u, 10u, 5u, 11u, 4u, 12u, 3u, 13u, 2u,
          14u, 1u, 15u };
    const uint32_t                   literals     =
        257u + d_internal_render2d_take(_bits,
                                        5u);
    const uint32_t                   distances    =
        1u + d_internal_render2d_take(_bits,
                                      5u);
    const uint32_t                   written      =
        4u + d_internal_render2d_take(_bits,
                                      4u);
    struct dj_internal_render2d_code shape;  // filled before it is read
    uint8_t                          lengths[320] = { 0u };
    uint32_t                         at           = 0u;

    for (uint32_t each = 0u; each < written; ++each)
    {
        lengths[ORDER[each]] = (uint8_t)d_internal_render2d_take(_bits,
                                                                 3u);
    }

    d_internal_render2d_code_of(&shape,
                                lengths,
                                19u);
    memset(lengths,
           0,
           sizeof(lengths));

    while ( (at < (literals + distances)) &&
            (!_bits->past) )
    {
        const uint32_t symbol = d_internal_render2d_symbol(_bits,
                                                           &shape);
        const uint8_t  before = (at > 0u) ? lengths[at - 1u] : (uint8_t)0u;
        uint32_t       times  = 1u;
        uint8_t        length = (uint8_t)symbol;

        if (symbol >= 16u)
        {
            length = (symbol == 16u) ? before : (uint8_t)0u;
            times  =
                (symbol == 16u) ? (3u + d_internal_render2d_take(_bits,
                                                                 2u)) : (symbol == 17u)
                ? (3u + d_internal_render2d_take(
                                                                                                    _bits,
                                                                                                    3u)) : (11u + d_internal_render2d_take(
                                                                                                                      _bits,
                                                                                                                      7u));
        }

        for (; ( (times > 0u) &&
                 (at < 320u) ); --times)
        {
            lengths[at++] = length;
        }
    }

    d_internal_render2d_code_of(_literal,
                                lengths,
                                literals);
    d_internal_render2d_code_of(_distance,
                                lengths + literals,
                                distances);

    return;
}

/**
 * @brief Reads a deflated stream of blocks that bring their own codes: the
 *        only kind the writer has.
 *
 * @param[in]  _in     the stream.
 * @param[in]  _count  its length.
 * @param[out] _out    receives what it holds.
 * @param[in]  _room   how much that is to be.
 * @return true if it held just that much, and ended.
 */
static
bool
d_internal_render2d_inflate(
    const uint8_t* _in,
    size_t         _count,
    uint8_t*       _out,
    size_t         _room
)
{
    static const uint16_t            RUNS[29] =
        { 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 13u, 15u, 17u, 19u, 23u, 27u,
          31u, 35u, 43u, 51u, 59u, 67u, 83u, 99u, 115u, 131u, 163u, 195u, 227u,
          258u };
    struct dj_internal_render2d_bits bits     = { NULL, 0u, 0u, false };
    struct dj_internal_render2d_code literal;   // filled before it is read
    struct dj_internal_render2d_code distance;  // filled before it is read
    size_t                           done     = 0u;
    bool                             last     = false;

    bits.in    = _in;
    bits.count = _count;

    while ( (!last) &&
            (!bits.past) )
    {
        last = (d_internal_render2d_take(&bits,
                                         1u) == 1u);

        if (d_internal_render2d_take(&bits,
                                     2u) != 2u)
        {
            return false;
        }

        d_internal_render2d_preface(&bits,
                                    &literal,
                                    &distance);

        for (uint32_t symbol = d_internal_render2d_symbol(&bits,
                                                          &literal); ( (symbol != 256u) &&
                                                                       (!bits.past) ); symbol = d_internal_render2d_symbol(
                                                                                                    &bits,
                                                                                                    &literal))
        {
            uint32_t run  = 1u;
            uint32_t back = 0u;

            if (symbol > 256u)
            {
                const uint32_t kind = symbol - 257u;

                run =
                    RUNS[kind] + ( ((kind < 8u) || (kind == 28u))
                                   ? 0u
                                   : d_internal_render2d_take(
                                                                             &bits,
                                                                             (kind - 4u) / 4u) );

                const uint32_t step = d_internal_render2d_symbol(&bits,
                                                                 &distance);

                back =
                    (step < 4u)
                    ? (step + 1u)
                    : (((2u + (step % 2u)) << ((step / 2u) - 1u)) + 1u +
                       d_internal_render2d_take(
                                                                                                       &bits,
                                                                                                       (step / 2u) - 1u));
            }

            if ( (back > done) ||
                 (run > (_room - done)) )
            {
                return false;
            }

            for (; run > 0u; --run)
            {
                _out[done] = (back > 0u) ? _out[done - back] : (uint8_t)symbol;
                done      += 1u;
            }
        }
    }

    return ( (!bits.past) &&
             (done == _room) );
}

/**
 * @brief A CRC-32, a bit at a time.
 *
 * @param[in] _bytes  the bytes.
 * @param[in] _count  how many.
 * @return the sum.
 */
static
uint32_t
d_internal_render2d_crc(
    const uint8_t* _bytes,
    size_t         _count
)
{
    uint32_t crc = 0xFFFFFFFFu;

    for (size_t at = 0u; at < (8u * _count); ++at)
    {
        const uint32_t bit = (uint32_t)(_bytes[at / 8u] >> (at % 8u)) & 1u;

        crc =
            (((crc ^ bit) & 1u) != 0u)
            ? ((crc >> 1) ^ 0xEDB88320u)
            : (crc >> 1);
    }

    return ~crc;
}

/**
 * @brief A number of four bytes, the highest first.
 *
 * @param[in] _bytes  the bytes.
 * @return the number.
 */
static
uint32_t
d_internal_render2d_number(
    const uint8_t* _bytes
)
{
    return ((uint32_t)_bytes[0] << 24) | ((uint32_t)_bytes[1] << 16) |
           ((uint32_t)_bytes[2] << 8) | (uint32_t)_bytes[3];
}

/**
 * @brief Undoes a picture's filters, a row at a time.
 *
 * @param[in,out] _rows    the rows, each after its filter's number.
 * @param[in]     _row     a row's length without it.
 * @param[in]     _height  how many rows.
 * @param[in]     _pixel   bytes a pixel.
 * @return true, or false for a filter there is none of.
 */
static
bool
d_internal_render2d_unfilter(
    uint8_t* _rows,
    size_t   _row,
    size_t   _height,
    size_t   _pixel
)
{
    for (size_t y = 0u; y < _height; ++y)
    {
        uint8_t* row = _rows + (y * (_row + 1u)) + 1u;

        for (size_t at = 0u; at < _row; ++at)
        {
            const int left    = (at >= _pixel) ? (int)row[at - _pixel] : 0;
            const int above   =
                (y > 0u) ? (int)row[(long)at - (long)(_row + 1u)] : 0;
            const int corner  =
                ( (y > 0u) &&
                  (at >= _pixel) )
                ? (int)row[(long)(at - _pixel) - (long)(_row + 1u)]
                : 0;
            const int guess   = (left + above) - corner;
            const int off[3] =
                { abs(guess - left), abs(guess - above), abs(guess - corner) };
            const int paeth   =
                ( (off[0] <= off[1]) &&
                  (off[0] <= off[2]) )
                ? left
                : (off[1] <= off[2])
                ? above
                : corner;
            const int from[5] = { 0, left, above, (left + above) / 2, paeth };

            if (row[-1] > 4u)
            {
                return false;
            }

            row[at] = (uint8_t)(row[at] + from[row[-1]]);
        }
    }

    return true;
}

/**
 * @brief Whether a PNG file is a surface's picture: its chunks in order and
 *        their sums right, and every pixel as the surface has it.
 *
 * @param[in] _file     the file.
 * @param[in] _length   its length.
 * @param[in] _surface  the surface.
 * @return true if so.
 */
static
bool
d_internal_render2d_is_picture(
    const uint8_t*             _file,
    size_t                     _length,
    const struct dj_surface2d* _surface
)
{
    static const uint8_t MARK[8] =
        { 0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au };
    const uint8_t*       data        = NULL;
    size_t               data_length = 0u;
    size_t               pixel       = 0u;
    size_t               at          = 8u;
    bool                 ended       = false;

    if ( (_length < 8u) ||
         (memcmp(_file,
                 MARK,
                 8u) != 0) )
    {
        return false;
    }

    while ( (!ended) &&
            ((_length - at) >= 12u) )
    {
        const size_t   count = d_internal_render2d_number(_file + at);
        const uint8_t* name  = _file + at + 4u;

        if ( (count > (_length - at - 12u)) ||
             (d_internal_render2d_crc(name,
                                      count + 4u) !=
              d_internal_render2d_number(name + 4u + count)) )
        {
            return false;
        }

        if (memcmp(name,
                   "IHDR",
                   4u) == 0)
        {
            pixel = (name[13] == 6u) ? 4u : (name[13] == 2u) ? 3u : 0u;

            if ( (d_internal_render2d_number(name + 4u) != _surface->width)   ||
                 (d_internal_render2d_number(name + 8u) != _surface->height)  ||
                 (name[12] != 8u)                                             ||
                 (pixel == 0u) )
            {
                return false;
            }
        }
        else if (memcmp(name,
                        "IDAT",
                        4u) == 0)
        {
            // one, as the writer has it
            data        = name + 4u;
            data_length = count;
        }

        ended = (memcmp(name,
                        "IEND",
                        4u) == 0);
        at   += 12u + count;
    }

    if ( (!ended)            ||
         (at != _length)     ||
         (data_length < 6u)  ||
         (pixel == 0u) )
    {
        return false;
    }

    const size_t row   = pixel * _surface->width;
    const size_t whole = (row + 1u) * _surface->height;
    uint8_t*     rows  = (uint8_t*)malloc(whole);
    uint32_t     a     = 1u;
    uint32_t     b     = 0u;
    bool         same  = ( (rows != NULL) &&
                           (d_internal_render2d_inflate(data + 2,
                                                        data_length - 6u,
                                                        rows,
                                                        whole)) );

    for (size_t each = 0u; ( (same) &&
                             (each < whole) ); ++each)
    {
        a = (a + rows[each]) % 65521u;
        b = (b + a) % 65521u;
    }

    same =
        ( (same)             &&
          (d_internal_render2d_number(data + data_length - 4u) ==
           ((b << 16) | a))  &&
          (d_internal_render2d_unfilter(rows,
                                        row,
                                        _surface->height,
                                        pixel)) );

    for (size_t each = 0u; ( (same) &&
                             (each <
                              (_surface->width * _surface->height)) ); ++each)
    {
        const size_t                  x     = each % _surface->width;
        const size_t                  y     = each / _surface->width;
        const struct dj_color_rgba_u8 color = d_surface2d_pixel(_surface,
                                                                x,
                                                                y);
        const uint8_t*                read  =
            rows + (y * (row + 1u)) + 1u + (x * pixel);

        same = ( (read[0] == color.r)  &&
                 (read[1] == color.g)  &&
                 (read[2] == color.b)  &&
                 ( (pixel == 4u) ? (read[3] == color.a) : (color.a == 255u) ) );
    }

    free(rows);

    return same;
}

/**
 * @brief Writes a surface as a file and reads it back.
 *
 * @param[in] _surface  the surface.
 * @return true if it is the same picture.
 */
static
bool
d_internal_render2d_survives(
    const struct dj_surface2d* _surface
)
{
    const size_t               room =
        1024u + (6u * _surface->width * _surface->height) +
        (8u * _surface->height);
    uint8_t*                   file = (uint8_t*)malloc(room);
    struct dj_pack_buffer_sink buffer;  // filled before it is read

    if (!file)
    {
        return false;
    }

    d_pack_buffer_sink_init(&buffer,
                            file,
                            room);

    const bool wrote = d_png_write(_surface,
                                   1.0,
                                   d_pack_sink_from_buffer(&buffer));
    const bool same  = ( (wrote)             &&
                         (!buffer.overflow)  &&
                         (d_internal_render2d_is_picture(file,
                                                         buffer.written,
                                                         _surface)) );

    free(file);

    return same;
}

/*
d_tests_render2d_files_read_back
  A picture read back.
  Tests the following:
  - a page with a gradient, a disc and letters, opaque and then not, is the
    same picture read back, its chunks' sums and its data's right
  - the opaque one is written without its alpha
  - what is written twice is written alike
*/
bool
d_tests_render2d_files_read_back(void)
{
    const struct dj_paint2d_stop stops[2] =
        { { 0.0, { 30u, 60u, 200u, 255u } },
          { 1.0, { 250u, 240u, 90u, 255u } } };
    const struct dj_point2d      from       = { 0.0, 0.0 };
    const struct dj_point2d      to         = { 300.0, 200.0 };
    const struct dj_paint2d      sky        = d_paint2d_linear(from,
                                                               to,
                                                               stops,
                                                               2u);
    const struct dj_paint2d      ink        = d_paint2d_solid(d_paint2d_color(
                                                                  20u,
                                                                  20u,
                                                                  30u,
                                                                  200u));
    struct dj_surface2d          page;      // filled before it is read
    struct dj_raster2d           raster;    // filled before it is read
    struct dj_path2d             path;      // filled before it is read
    struct dj_font2d             font;      // filled before it is read
    uint8_t*                     files[2];  // filled before it is read
    size_t                       lengths[2] = { 0u, 0u };

    D_TEST_REQUIRE(d_surface2d_init(&page,
                                    300u,
                                    200u));
    d_raster2d_init(&raster,
                    &page);
    d_path2d_init(&path);
    d_font2d_init_builtin(&font,
                          D_FONT2D_REGULAR);
    d_path2d_add_ellipse(&path,
                         150.0,
                         100.0,
                         80.0,
                         60.0);
    (void)d_font2d_add_text(&font,
                            "Read back",
                            9u,
                            30.0,
                            10.0,
                            40.0,
                            &path);
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &ink,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_survives(&page));
    d_surface2d_clear(&page,
                      d_paint2d_white());
    d_path2d_add_rect(&path,
                      d_rect2d_make(0.0,
                                    0.0,
                                    300.0,
                                    200.0));
    d_raster2d_fill(&raster,
                    &path,
                    NULL,
                    D_PATH2D_NONZERO,
                    &sky,
                    1.0);
    D_TEST_EXPECT(d_internal_render2d_survives(&page));

    for (size_t each = 0u; each < 2u; ++each)
    {
        struct dj_pack_buffer_sink buffer;  // filled before it is read

        files[each] = (uint8_t*)malloc(400000u);
        D_TEST_REQUIRE(files[each] != NULL);
        d_pack_buffer_sink_init(&buffer,
                                files[each],
                                400000u);
        D_TEST_EXPECT(d_png_write(&page,
                                  2.0,
                                  d_pack_sink_from_buffer(&buffer)));
        lengths[each] = buffer.written;
    }

    D_TEST_EXPECT(files[0][25] == 2u);
    D_TEST_EXPECT(lengths[0] == lengths[1]);
    D_TEST_EXPECT(memcmp(files[0],
                         files[1],
                         lengths[0]) == 0);
    free(files[0]);
    free(files[1]);
    d_path2d_release(&path);
    d_raster2d_release(&raster);
    d_surface2d_release(&page);

    return true;
}

/*
d_tests_render2d_files_sizes
  Sizes and kinds.
  Tests the following:
  - pictures of one pixel, one row, one column and a few, of noise, of one
    colour and of steps that repeat, are the same read back
  - one large enough for its data to take several blocks, and one of so many
    symbols alike that their code is as long as a code may be
*/
bool
d_tests_render2d_files_sizes(void)
{
    static const size_t SIZES[7][2] =
        { { 1u, 1u }, { 257u, 1u }, { 1u, 300u }, { 3u, 3u }, { 64u, 64u },
          { 300u, 200u }, { 1u, 2u } };
    uint64_t            state       = 0x9E3779B97F4A7C15ull;

    for (size_t round = 0u; round < 35u; ++round)
    {
        const size_t        width  = SIZES[round % 7u][0];
        const size_t        height = SIZES[round % 7u][1];
        const size_t        kind   = round / 7u;
        struct dj_surface2d page;  // filled before it is read

        D_TEST_REQUIRE(d_surface2d_init(&page,
                                        width,
                                        height));

        for (size_t at = 0u; at < (width * height); ++at)
        {
            uint8_t*       pixel = page.pixels + (4u * at);
            const uint32_t noise = d_tests_render2d_next(&state,
                                                         0xFFFFFFFFu);
            uint8_t        each  = (uint8_t)(at % 7u);  // steps that repeat

            pixel[3] = 255u;

            if (kind == 0u)
            {
                each = 77u;  // one colour
            }
            else if (kind == 1u)
            {
                each = (uint8_t)noise;
            }
            else if (kind == 2u)
            {
                // each half as often as the one before
                for (each = 0u; ( (each < 30u) &&
                                  (((noise >> each) & 1u) != 0u) ); ++each)
                {
                    continue;
                }
            }
            else if (kind == 3u)
            {
                pixel[3] = (uint8_t)(noise >> 24);  // noise, and not opaque
                each     = (uint8_t)((pixel[3] * (noise & 0xFFu)) / 255u);
            }

            pixel[0] = each;
            pixel[1] = (uint8_t)(each / 2u);
            pixel[2] = (uint8_t)(each / 3u);
        }

        D_TEST_EXPECT(d_internal_render2d_survives(&page));
        d_surface2d_release(&page);
    }

    return true;
}

/*
d_tests_render2d_files_refused
  What is refused.
  Tests the following:
  - a surface of no pixels is no picture
  - a sink with too little room says so, at every length less than the file's
*/
bool
d_tests_render2d_files_refused(void)
{
    struct dj_surface2d        page;       // filled before it is read
    struct dj_pack_buffer_sink buffer;     // filled before it is read
    uint8_t                    file[512];  // filled before it is read

    D_TEST_REQUIRE(d_surface2d_init(&page,
                                    0u,
                                    9u));
    d_pack_buffer_sink_init(&buffer,
                            file,
                            sizeof(file));
    D_TEST_EXPECT(!d_png_write(&page,
                               1.0,
                               d_pack_sink_from_buffer(&buffer)));
    d_surface2d_release(&page);
    D_TEST_REQUIRE(d_surface2d_init(&page,
                                    5u,
                                    5u));
    d_pack_buffer_sink_init(&buffer,
                            file,
                            sizeof(file));
    D_TEST_EXPECT(d_png_write(&page,
                              1.0,
                              d_pack_sink_from_buffer(&buffer)));

    const size_t length = buffer.written;

    for (size_t room = 0u; room < length; ++room)
    {
        d_pack_buffer_sink_init(&buffer,
                                file,
                                room);
        D_TEST_EXPECT((!d_png_write(&page,
                                    1.0,
                                    d_pack_sink_from_buffer(&buffer))) ||
                      (buffer.overflow));
    }

    d_surface2d_release(&page);

    return true;
}
