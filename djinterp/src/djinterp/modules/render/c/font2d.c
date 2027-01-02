/*******************************************************************************
* djinterp [render]                                                     font2d.c
*
*   Fonts (font2d.h): a TrueType file read where it lies, and the module's own
* letters drawn by a pen (font2d_builtin.h).
*   Every number of a file is read through two functions that give 0 past its
* end, and every count is checked against what the file could hold, so that a
* damaged font gives odd letters, or none, and never a read outside it. Its
* outlines are quadratic curves, some of whose ends are only implied: they are
* half way between two points that draw.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/font2d.c
* link(s):   https://learn.microsoft.com/typography/opentype/spec/glyf
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/font2d.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // malloc, free
#include <string.h>   // memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_decode
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // affine
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // paths
#include "./font2d_builtin.h"  // d_font2d_internal_find
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, int32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// NESTING_MOST
//   constant: how deep a glyph may be made of glyphs made of glyphs.
static const int NESTING_MOST = 6;

// PARTS_MOST
//   constant: the most glyphs one letter is made of, those that its glyphs are
// made of among them. No font seen has a letter of more than sixteen.
static const int PARTS_MOST = 64;

// dj_internal_font2d_point
//   struct: a point of a glyph's outline: on it, or drawing it from off it.
struct dj_internal_font2d_point
{
    double x;
    double y;
    bool   on;
};

/**
 * @brief Two bytes of a font.
 *
 * @param[in] _font  the font.
 * @param[in] _at    where.
 * @return the number; 0 past the font's end.
 */
static
uint32_t
d_internal_font2d_u16(
    const struct dj_font2d* _font,
    size_t                  _at
)
{
    if ( (_font->length < 2u) ||
         (_at > (_font->length - 2u)) )
    {
        return 0u;
    }

    return ((uint32_t)_font->bytes[_at] << 8) |
           (uint32_t)_font->bytes[_at + 1u];
}

/**
 * @brief Two bytes of a font, as a number that may be below 0.
 *
 * @param[in] _font  the font.
 * @param[in] _at    where.
 * @return the number; 0 past the font's end.
 */
static
int32_t
d_internal_font2d_i16(
    const struct dj_font2d* _font,
    size_t                  _at
)
{
    const int32_t value = (int32_t)d_internal_font2d_u16(_font,
                                                         _at);

    return (value >= 0x8000) ? (value - 0x10000) : value;
}

/**
 * @brief Four bytes of a font.
 *
 * @param[in] _font  the font.
 * @param[in] _at    where.
 * @return the number; 0 past the font's end.
 */
static
uint32_t
d_internal_font2d_u32(
    const struct dj_font2d* _font,
    size_t                  _at
)
{
    return (d_internal_font2d_u16(_font,
                                  _at) << 16) | d_internal_font2d_u16(_font,
                                                                      _at + 2u);
}

/**
 * @brief Finds one of a font's tables.
 *
 * @param[in] _font    the font.
 * @param[in] _start   where its list of tables begins.
 * @param[in] _name    the table's four letters.
 * @param[in] _length  how much of it there must be.
 * @return where it begins; 0 where there is none, or not that much of it.
 */
static
uint32_t
d_internal_font2d_table(
    const struct dj_font2d* _font,
    uint32_t                _start,
    const char*             _name,
    uint32_t                _length
)
{
    const uint32_t count = d_internal_font2d_u16(_font,
                                                 (size_t)_start + 4u);
    const uint32_t name  =
        ((uint32_t)(unsigned char)_name[0] << 24) |
        ((uint32_t)(unsigned char)_name[1] << 16) |
        ((uint32_t)(unsigned char)_name[2] << 8) |
        (uint32_t)(unsigned char)_name[3];

    for (uint32_t at = 0u; at < count; ++at)
    {
        const size_t entry = (size_t)_start + 12u + (16u * (size_t)at);

        if (d_internal_font2d_u32(_font,
                                  entry) == name)
        {
            const size_t begin = d_internal_font2d_u32(_font,
                                                       entry + 8u);
            const bool   whole = ( (begin <= _font->length) &&
                                   ((_font->length - begin) >= _length) );

            return (whole) ? (uint32_t)begin : 0u;
        }
    }

    return 0u;
}

/**
 * @brief Finds the map from letters to glyphs to read: one of all of Unicode
 *        before one of its first 65536 letters, before any other.
 *
 * @param[in] _font  the font.
 * @param[in] _cmap  where its maps are listed.
 * @return where the map begins; 0 where there is none of a kind read here.
 */
static
uint32_t
d_internal_font2d_map(
    const struct dj_font2d* _font,
    uint32_t                _cmap
)
{
    const uint32_t count = d_internal_font2d_u16(_font,
                                                 (size_t)_cmap + 2u);
    uint32_t       best  = 0u;
    uint32_t       rank  = 0u;

    for (uint32_t at = 0u; at < count; ++at)
    {
        const size_t   entry    = (size_t)_cmap + 4u + (8u * (size_t)at);
        const uint32_t platform = d_internal_font2d_u16(_font,
                                                        entry);
        const uint32_t encoding = d_internal_font2d_u16(_font,
                                                        entry + 2u);
        const uint32_t map      = _cmap + d_internal_font2d_u32(_font,
                                                                entry + 4u);
        const uint32_t format   = d_internal_font2d_u16(_font,
                                                        map);
        const bool     unicode  = ( (platform == 0u) ||
                                    ( (platform == 3u) &&
                                      ( (encoding == 1u) ||
                                        (encoding == 10u) ) ) );
        uint32_t       worth    = ( (format == 6u) ||
                                    (format == 0u) ) ? 1u : 0u;

        if ( (format == 4u) ||
             (format == 12u) )
        {
            worth = (!unicode) ? 2u : (format == 4u) ? 3u : 4u;
        }

        best = (worth > rank) ? map : best;
        rank = (worth > rank) ? worth : rank;
    }

    return best;
}

/**
 * @brief A letter's glyph in a map of segments (format 4).
 *
 * @param[in] _font    the font.
 * @param[in] _letter  the letter, below 65536.
 * @return the glyph; 0, which stands for none, where it has none.
 *
 * The segments lie in order of their last letters. One's glyphs are its
 * letters plus a number, or are listed, found by a distance from where that
 * distance itself is written.
 */
static
uint32_t
d_internal_font2d_segment(
    const struct dj_font2d* _font,
    uint32_t                _letter
)
{
    const size_t   map   = _font->cmap;
    const uint32_t twice = d_internal_font2d_u16(_font,
                                                 map + 6u) & ~1u;
    uint32_t       low   = 0u;
    uint32_t       high  = twice / 2u;

    while (low < high)
    {
        const uint32_t middle = (low + high) / 2u;

        if (d_internal_font2d_u16(_font,
                                  map + 14u + (2u * (size_t)middle)) < _letter)
        {
            low = middle + 1u;
        }
        else
        {
            high = middle;
        }
    }

    const size_t   starts = map + 16u + twice + (2u * (size_t)low);
    const size_t   deltas = starts + twice;
    const size_t   ranges = deltas + twice;
    const uint32_t start  = d_internal_font2d_u16(_font,
                                                  starts);
    const uint32_t range  = d_internal_font2d_u16(_font,
                                                  ranges);

    if ( (low == (twice / 2u)) ||
         (_letter < start) )
    {
        return 0u;
    }

    uint32_t glyph = _letter;

    if (range != 0u)
    {
        glyph = d_internal_font2d_u16(
                    _font,
                    ranges + range + (2u * (size_t)(_letter - start)));

        if (glyph == 0u)
        {
            return 0u;
        }
    }

    return (glyph + d_internal_font2d_u16(_font,
                                          deltas)) & 0xFFFFu;
}

/**
 * @brief A letter's glyph in a map of groups (format 12).
 *
 * @param[in] _font    the font.
 * @param[in] _letter  the letter.
 * @return the glyph; 0 where it has none.
 */
static
uint32_t
d_internal_font2d_group(
    const struct dj_font2d* _font,
    uint32_t                _letter
)
{
    const size_t map  = _font->cmap;
    uint32_t     low  = 0u;
    uint32_t     high = d_internal_font2d_u32(_font,
                                              map + 12u);

    // no more groups than the file has room for
    if ((size_t)high > (_font->length / 12u))
    {
        high = (uint32_t)(_font->length / 12u);
    }

    while (low < high)
    {
        const uint32_t middle = low + ((high - low) / 2u);
        const size_t   group  = map + 16u + (12u * (size_t)middle);
        const uint32_t start  = d_internal_font2d_u32(_font,
                                                      group);
        const uint32_t end    = d_internal_font2d_u32(_font,
                                                      group + 4u);

        if (_letter < start)
        {
            high = middle;
        }
        else if (_letter > end)
        {
            low = middle + 1u;
        }
        else
        {
            return d_internal_font2d_u32(_font,
                                         group + 8u) + (_letter - start);
        }
    }

    return 0u;
}

/**
 * @brief A letter's glyph.
 *
 * @param[in] _font    the font, a file's.
 * @param[in] _letter  the letter.
 * @return the glyph, one the font has; 0 where it has none for it.
 */
static
uint32_t
d_internal_font2d_glyph(
    const struct dj_font2d* _font,
    uint32_t                _letter
)
{
    const size_t map   = _font->cmap;
    uint32_t     glyph = 0u;

    switch (d_internal_font2d_u16(_font,
                                  map))
    {
        case 0u:
            glyph =
                ( (_letter < 256u) &&
                  ((map + 6u + _letter) < _font->length) )
                ? _font->bytes[map + 6u + _letter]
                : 0u;

            break;

        case 4u:
            glyph =
                (_letter < 0x10000u) ? d_internal_font2d_segment(_font,
                                                                 _letter) : 0u;

            break;

        case 6u:
        {
            const uint32_t first = d_internal_font2d_u16(_font,
                                                         map + 6u);
            const uint32_t count = d_internal_font2d_u16(_font,
                                                         map + 8u);
            const bool     there = ( (_letter >= first) &&
                                     ((_letter - first) < count) );

            glyph =
                (there) ? d_internal_font2d_u16(
                              _font,
                              map + 10u + (2u *
                                           (size_t)(_letter - first))) : 0u;

            break;
        }

        case 12u:
            glyph = d_internal_font2d_group(_font,
                                            _letter);

            break;

        default:
            break;
    }

    return (glyph < _font->glyphs) ? glyph : 0u;
}

/**
 * @brief How far the next glyph is from a glyph.
 *
 * @param[in] _font   the font, a file's.
 * @param[in] _glyph  the glyph.
 * @return the distance in ems. Those past the last with a width of its own
 *         have that one's.
 */
static
double
d_internal_font2d_width(
    const struct dj_font2d* _font,
    uint32_t                _glyph
)
{
    const uint32_t at =
        (_glyph < _font->metrics) ? _glyph : (_font->metrics - 1u);

    return (double)d_internal_font2d_u16(_font,
                                         _font->hmtx + (4u * (size_t)at)) /
           (double)_font->units;
}

/**
 * @brief Draws one ring of a glyph's outline.
 *
 * @param[in]     _points  its points.
 * @param[in]     _count   how many.
 * @param[in,out] _path    receives the ring.
 *
 * It begins at a point on the outline: its first, or its last, or half way
 * between the two where neither is.
 */
static
void
d_internal_font2d_ring(
    const struct dj_internal_font2d_point* _points,
    size_t                                 _count,
    struct dj_path2d*                      _path
)
{
    const struct dj_internal_font2d_point* last   = &_points[_count - 1u];
    const bool                             own    = _points[0].on;
    const double                           x      =
        (own)
        ? _points[0].x
        : (last->on)
        ? last->x
        : ((_points[0].x + last->x) / 2.0);
    const double                           y      =
        (own)
        ? _points[0].y
        : (last->on)
        ? last->y
        : ((_points[0].y + last->y) / 2.0);
    const struct dj_internal_font2d_point* handle = NULL;

    d_path2d_move_to(_path,
                     x,
                     y);

    for (size_t at = (own) ? 1u : 0u; at < _count; ++at)
    {
        const struct dj_internal_font2d_point* point = &_points[at];

        if ( (point->on) &&
             (!handle) )
        {
            d_path2d_line_to(_path,
                             point->x,
                             point->y);
        }
        else if (point->on)
        {
            d_path2d_quad_to(_path,
                             handle->x,
                             handle->y,
                             point->x,
                             point->y);
            handle = NULL;
        }
        else
        {
            // two that draw, one after the other: the outline passes half way
            if (handle)
            {
                d_path2d_quad_to(_path,
                                 handle->x,
                                 handle->y,
                                 (handle->x + point->x) / 2.0,
                                 (handle->y + point->y) / 2.0);
            }

            handle = point;
        }
    }

    if (handle)
    {
        d_path2d_quad_to(_path,
                         handle->x,
                         handle->y,
                         x,
                         y);
    }

    d_path2d_close(_path);

    return;
}

/**
 * @brief Reads one way's places of a glyph's points, each as far from the one
 *        before as its bytes say.
 *
 * @param[in]     _font    the font.
 * @param[in]     _at      where the bytes begin.
 * @param[in]     _flags   each point's flags, unpacked.
 * @param[in]     _count   how many points.
 * @param[in]     _short   the flag of a place that takes one byte.
 * @param[in]     _same    the flag that says, of one byte, that it is above 0,
 *                         and of two, that they are not there and nothing
 *                         changes.
 * @param[in,out] _points  receives the places.
 * @param[in]     _down    whether they are y, or x.
 * @return where the bytes end.
 */
static
size_t
d_internal_font2d_places(
    const struct dj_font2d*          _font,
    size_t                           _at,
    const uint8_t*                   _flags,
    size_t                           _count,
    uint8_t                          _short,
    uint8_t                          _same,
    struct dj_internal_font2d_point* _points,
    bool                             _down
)
{
    int32_t place = 0;

    for (size_t point = 0u; point < _count; ++point)
    {
        if ((_flags[point] & _short) != 0u)
        {
            const int32_t by =
                (_at < _font->length) ? (int32_t)_font->bytes[_at] : 0;

            place += ((_flags[point] & _same) != 0u) ? by : -by;
            _at   += 1u;
        }
        else if ((_flags[point] & _same) == 0u)
        {
            place += d_internal_font2d_i16(_font,
                                           _at);
            _at   += 2u;
        }

        if (_down)
        {
            _points[point].y = (double)place;
        }
        else
        {
            _points[point].x = (double)place;
        }
    }

    return _at;
}

/**
 * @brief Draws a glyph that has an outline of its own.
 *
 * @param[in]     _font   the font.
 * @param[in]     _at     where the glyph begins.
 * @param[in]     _rings  how many rings it has; above 0.
 * @param[in]     _by     from the font's units to the path's.
 * @param[in,out] _path   receives it; lost where memory runs out.
 */
static
void
d_internal_font2d_simple(
    const struct dj_font2d*   _font,
    size_t                    _at,
    size_t                    _rings,
    const struct dj_affine2d* _by,
    struct dj_path2d*         _path
)
{
    const size_t ends  = _at + 10u;
    const size_t count = (size_t)d_internal_font2d_u16(
                                     _font,
                                     ends + (2u * (_rings - 1u))) + 1u;
    size_t       at    = ends + (2u * _rings);

    // past the instructions; a point takes no less than a third of a bit
    at += 2u + d_internal_font2d_u16(_font,
                                     at);

    if (at >= _font->length)
    {
        return;
    }

    struct dj_internal_font2d_point* points =
        (struct dj_internal_font2d_point*)malloc(count *
                                                 (sizeof(*points) + 1u));

    if (!points)
    {
        _path->lost = true;

        return;
    }

    uint8_t* flags = (uint8_t*)(points + count);

    // the flags, one of which says how many more are the same
    for (size_t point = 0u; point < count; )
    {
        const uint8_t flag  = (at < _font->length) ? _font->bytes[at] : 0u;
        size_t        times = 1u;

        at += 1u;

        if ((flag & 0x08u) != 0u)
        {
            times += (at < _font->length) ? _font->bytes[at] : 0u;
            at    += 1u;
        }

        for (; ( (times > 0u) &&
                 (point < count) ); --times)
        {
            flags[point++] = flag;
        }
    }

    at = d_internal_font2d_places(_font,
                                  at,
                                  flags,
                                  count,
                                  0x02u,
                                  0x10u,
                                  points,
                                  false);
    (void)d_internal_font2d_places(_font,
                                   at,
                                   flags,
                                   count,
                                   0x04u,
                                   0x20u,
                                   points,
                                   true);

    for (size_t point = 0u; point < count; ++point)
    {
        const struct dj_point2d placed = d_affine2d_apply(_by,
                                                          points[point].x,
                                                          points[point].y);

        points[point].x  = placed.x;
        points[point].y  = placed.y;
        points[point].on = ((flags[point] & 0x01u) != 0u);
    }

    size_t first = 0u;

    for (size_t ring = 0u; ring < _rings; ++ring)
    {
        const size_t end =
            (size_t)d_internal_font2d_u16(_font,
                                          ends + (2u * ring)) + 1u;

        // a ring of one point draws nothing; ends out of order are damage
        if ( (end > (first + 1u)) &&
             (end <= count) )
        {
            d_internal_font2d_ring(points + first,
                                   end - first,
                                   _path);
        }

        first = (end > first) ? end : first;
    }

    free(points);

    return;
}

/**
 * @brief Reads one of the glyphs a glyph is made of.
 *
 * @param[in]     _font   the font.
 * @param[in,out] _at     where it is written; past it afterwards.
 * @param[out]    _glyph  receives the glyph.
 * @param[out]    _own    receives where it goes, in the font's units.
 * @return true where another follows it.
 *
 * One set point against point is left where it is.
 */
static
bool
d_internal_font2d_part(
    const struct dj_font2d* _font,
    size_t*                 _at,
    uint32_t*               _glyph,
    struct dj_affine2d*     _own
)
{
    const uint32_t flags = d_internal_font2d_u16(_font,
                                                 *_at);
    const bool     words = ((flags & 0x0001u) != 0u);
    const bool     moves = ((flags & 0x0002u) != 0u);
    size_t         at    = *_at + 4u;

    *_glyph = d_internal_font2d_u16(_font,
                                    *_at + 2u);
    *_own = d_affine2d_identity();

    if ( (moves) &&
         (words) )
    {
        _own->e = (double)d_internal_font2d_i16(_font,
                                                at);
        _own->f = (double)d_internal_font2d_i16(_font,
                                                at + 2u);
    }
    else if (moves)
    {
        const int32_t both = d_internal_font2d_i16(_font,
                                                   at);
        const int32_t down = both & 0xFF;

        _own->e = (double)((both - down) / 256);
        _own->f = (double)((down >= 0x80) ? (down - 0x100) : down);
    }

    at += (words) ? 4u : 2u;

    // one scale, one each way, or a whole matrix, in 16384ths
    const bool   one     = ((flags & 0x0008u) != 0u);
    const bool   two     = ((flags & 0x0040u) != 0u);
    const bool   four    = ((flags & 0x0080u) != 0u);
    const size_t numbers = (one) ? 1u : (two) ? 2u : (four) ? 4u : 0u;
    double       n[4]    = { 1.0, 1.0, 0.0, 1.0 };

    for (size_t each = 0u; each < numbers; ++each)
    {
        n[each] = (double)d_internal_font2d_i16(_font,
                                                at + (2u * each)) / 16384.0;
    }

    _own->a = n[0];
    _own->b = (four) ? n[1] : 0.0;
    _own->c = (four) ? n[2] : 0.0;
    _own->d = (one) ? n[0] : (four) ? n[3] : n[1];
    *_at    = at + (2u * numbers);

    return ( ((flags & 0x0020u) != 0u) &&
             (*_at < _font->length) );
}

/**
 * @brief Where a glyph's outline is written.
 *
 * @param[in]  _font   the font.
 * @param[in]  _glyph  the glyph.
 * @param[out] _out    receives where it begins.
 * @return true, or false for one with no outline, as a space has none.
 */
static
bool
d_internal_font2d_locate(
    const struct dj_font2d* _font,
    uint32_t                _glyph,
    size_t*                 _out
)
{
    const size_t place =
        (size_t)_font->loca + ((size_t)_glyph * ((_font->wide) ? 4u : 2u));
    size_t       begin = 2u * (size_t)d_internal_font2d_u16(_font,
                                                            place);
    size_t       end   = 2u * (size_t)d_internal_font2d_u16(_font,
                                                            place + 2u);

    if (_font->wide)
    {
        begin = d_internal_font2d_u32(_font,
                                      place);
        end   = d_internal_font2d_u32(_font,
                                      place + 4u);
    }

    *_out = (size_t)_font->glyf + begin;

    return ( (_glyph < _font->glyphs)  &&
             (end > begin)             &&
             (*_out < _font->length) );
}

/**
 * @brief Draws a glyph, and where it is made of others, those.
 *
 * @param[in]     _font   the font.
 * @param[in]     _glyph  the glyph.
 * @param[in]     _by     from the font's units to the path's.
 * @param[in]     _deep   how many glyphs this one is part of.
 * @param[in,out] _left   how many more glyphs the letter may be made of.
 * @param[in,out] _path   receives it.
 *
 * What is left is counted for the letter as a whole: a glyph made of itself,
 * many times over, would never be drawn to its end.
 */
static
void
d_internal_font2d_outline(
    const struct dj_font2d*   _font,
    uint32_t                  _glyph,
    const struct dj_affine2d* _by,
    int                       _deep,
    int*                      _left,
    struct dj_path2d*         _path
)
{
    size_t glyph = 0u;

    if ( (!d_internal_font2d_locate(_font,
                                    _glyph,
                                    &glyph)) ||
         (_deep > NESTING_MOST) )
    {
        return;
    }

    const int32_t rings = d_internal_font2d_i16(_font,
                                                glyph);
    size_t        at    = glyph + 10u;
    bool          more  = (rings < 0);

    if (rings > 0)
    {
        d_internal_font2d_simple(_font,
                                 glyph,
                                 (size_t)rings,
                                 _by,
                                 _path);
    }

    while ( (more) &&
            (*_left > 0) )
    {
        struct dj_affine2d own;  // filled before it is read
        uint32_t           other = 0u;

        *_left -= 1;
        more    = d_internal_font2d_part(_font,
                                         &at,
                                         &other,
                                         &own);
        own     = d_affine2d_after(*_by,
                                   own);
        d_internal_font2d_outline(_font,
                                  other,
                                  &own,
                                  _deep + 1,
                                  _left,
                                  _path);
    }

    return;
}

/**
 * @brief Draws one of the module's own letters.
 *
 * @param[in]     _font    the font.
 * @param[in]     _letter  the letter.
 * @param[in]     _size    an em, in the path's unit.
 * @param[in]     _x       where it begins.
 * @param[in]     _y       its baseline.
 * @param[in,out] _path    receives it.
 */
static
void
d_internal_font2d_own(
    const struct dj_font2d* _font,
    uint32_t                _letter,
    double                  _size,
    double                  _x,
    double                  _y,
    struct dj_path2d*       _path
)
{
    const double             unit = _size / 100.0;
    const struct dj_affine2d by   = { unit, 0.0, 0.0, unit, _x, _y };
    struct dj_font2d_letter  letter;    // filled before it is read
    struct dj_path2d         skeleton;  // filled before it is read
    struct dj_path2d_stroke  pen;       // filled before it is read

    (void)d_font2d_internal_find(_letter,
                                 &letter);
    d_path2d_init(&skeleton);
    (void)d_path2d_read_svg(letter.draws,
                            strlen(letter.draws),
                            &skeleton);

    if (letter.mark)
    {
        struct dj_path2d         mark;  // filled before it is read
        const struct dj_affine2d over = d_affine2d_make_translate(
                                            letter.advance / 2.0,
                                            -letter.lift);

        d_path2d_init(&mark);
        (void)d_path2d_read_svg(letter.mark,
                                strlen(letter.mark),
                                &mark);
        d_path2d_add_path(&skeleton,
                          &mark,
                          &over);
        d_path2d_release(&mark);
    }

    d_path2d_transform(&skeleton,
                       &by);
    d_path2d_stroke_init(&pen);
    pen.width = _font->weight * _size;
    pen.cap   = D_PATH2D_CAP_ROUND;
    pen.join  = D_PATH2D_JOIN_ROUND;

    // a two hundredth part of the pen, at most
    (void)d_path2d_outline(&skeleton,
                           &pen,
                           0.002 * _size,
                           _path);
    d_path2d_release(&skeleton);

    return;
}


//==============================================================================
// 2.  MAKING ONE
//==============================================================================

/*
d_font2d_init_builtin
  The letters' reaches, with half the pen about them.
*/
void
d_font2d_init_builtin(
    struct dj_font2d* _font,
    double            _weight
)
{
    memset(_font,
           0,
           sizeof(*_font));
    _font->bytes = NULL;

    // NaN is held to the thinnest
    _font->weight   =
        (_weight > 0.01) ? ((_weight < 0.2) ? _weight : 0.2) : 0.01;
    _font->ascent   = 0.76 + (_font->weight / 2.0);
    _font->descent  = 0.16 + (_font->weight / 2.0);
    _font->line_gap = 0.25;
    _font->x_height = 0.46 + (_font->weight / 2.0);
    _font->units    = 100u;

    return;
}

/**
 * @brief Finds where one of a file's fonts begins.
 *
 * @param[in]  _font   the file.
 * @param[in]  _index  which font.
 * @param[out] _start  receives where its list of tables begins.
 * @return D_FONT2D_OK, or why there is none to read.
 */
static
enum dj_font2d_status
d_internal_font2d_start(
    const struct dj_font2d* _font,
    uint32_t                _index,
    uint32_t*               _start
)
{
    // a collection, 'ttcf', lists where each of its fonts begins
    const bool     many  = (d_internal_font2d_u32(_font,
                                                  0u) == 0x74746366u);
    const uint32_t count = (many) ? d_internal_font2d_u32(_font,
                                                          8u) : 1u;

    if (_index >= count)
    {
        return D_FONT2D_NOT_A_FONT;
    }

    *_start = (many) ? d_internal_font2d_u32(_font,
                                             12u + (4u * (size_t)_index)) : 0u;

    // 1.0, or Apple's 'true'; 'OTTO' has outlines of another kind
    switch (d_internal_font2d_u32(_font,
                                  *_start))
    {
        case 0x00010000u:
        case 0x74727565u:
            return D_FONT2D_OK;

        case 0x4F54544Fu:
            return D_FONT2D_NO_OUTLINES;

        default:
            return D_FONT2D_NOT_A_FONT;
    }
}

/**
 * @brief Reads what a font may have or not: its small letters' height, and its
 *        kerning.
 *
 * @param[in,out] _font   the font, its units known.
 * @param[in]     _start  where its list of tables begins.
 */
static
void
d_internal_font2d_extras(
    struct dj_font2d* _font,
    uint32_t          _start
)
{
    const uint32_t os2    = d_internal_font2d_table(_font,
                                                    _start,
                                                    "OS/2",
                                                    88u);
    const uint32_t kern   = d_internal_font2d_table(_font,
                                                    _start,
                                                    "kern",
                                                    18u);
    const bool     tall   = ( (os2 != 0u) &&
                              (d_internal_font2d_u16(_font,
                                                     os2) >= 2u) );
    const int32_t  height =
        (tall) ? d_internal_font2d_i16(_font,
                                       (size_t)os2 + 86u) : 0;

    _font->x_height =
        (height > 0) ? ((double)height / (double)_font->units) : 0.5;

    // the first subtable, where it is pairs of letters in a row
    const uint32_t kinds = d_internal_font2d_u16(_font,
                                                 (size_t)kern + 8u);
    const bool     pairs = ( (kern != 0u)                                     &&
                             (d_internal_font2d_u16(_font,
                                                    kern) == 0u)              &&
                             (d_internal_font2d_u16(_font,
                                                    (size_t)kern + 2u) > 0u)  &&
                             ((kinds & 0xFF07u) == 0x0001u) );

    _font->kern = (pairs) ? (kern + 10u) : 0u;

    return;
}

/*
d_font2d_init_truetype
  The tables it cannot do without, and the measures they hold. Until all of
them are found the font is the module's own.
*/
enum dj_font2d_status
d_font2d_init_truetype(
    struct dj_font2d* _font,
    const uint8_t*    _bytes,
    size_t            _length,
    uint32_t          _index
)
{
    struct dj_font2d font;  // filled before it is read
    uint32_t         start = 0u;

    d_font2d_init_builtin(_font,
                          D_FONT2D_REGULAR);
    memset(&font,
           0,
           sizeof(font));
    font.bytes  = _bytes;
    font.length = (_bytes) ? _length : 0u;

    const enum dj_font2d_status status = d_internal_font2d_start(&font,
                                                                 _index,
                                                                 &start);

    if (status != D_FONT2D_OK)
    {
        return status;
    }

    const size_t   head = d_internal_font2d_table(&font,
                                                  start,
                                                  "head",
                                                  54u);
    const size_t   hhea = d_internal_font2d_table(&font,
                                                  start,
                                                  "hhea",
                                                  36u);
    const size_t   maxp = d_internal_font2d_table(&font,
                                                  start,
                                                  "maxp",
                                                  6u);
    const uint32_t cmap = d_internal_font2d_table(&font,
                                                  start,
                                                  "cmap",
                                                  4u);

    font.hmtx = d_internal_font2d_table(&font,
                                        start,
                                        "hmtx",
                                        4u);
    font.loca = d_internal_font2d_table(&font,
                                        start,
                                        "loca",
                                        4u);
    font.glyf = d_internal_font2d_table(&font,
                                        start,
                                        "glyf",
                                        1u);
    font.cmap = (cmap != 0u) ? d_internal_font2d_map(&font,
                                                     cmap) : 0u;

    if ( (head == 0u)       ||
         (hhea == 0u)       ||
         (maxp == 0u)       ||
         (font.hmtx == 0u)  ||
         (font.cmap == 0u) )
    {
        return D_FONT2D_DAMAGED;
    }

    // letters, and nothing that draws them
    if ( (font.glyf == 0u) ||
         (font.loca == 0u) )
    {
        return D_FONT2D_NO_OUTLINES;
    }

    font.units   = d_internal_font2d_u16(&font,
                                         head + 18u);
    font.wide    = (d_internal_font2d_u16(&font,
                                          head + 50u) != 0u);
    font.glyphs  = d_internal_font2d_u16(&font,
                                         maxp + 4u);
    font.metrics = d_internal_font2d_u16(&font,
                                         hhea + 34u);

    if ( (font.units == 0u)   ||
         (font.glyphs == 0u)  ||
         (font.metrics == 0u) )
    {
        return D_FONT2D_DAMAGED;
    }

    font.ascent   =
        (double)d_internal_font2d_i16(&font,
                                      hhea + 4u) / (double)font.units;
    font.descent  =
        -(double)d_internal_font2d_i16(&font,
                                       hhea + 6u) / (double)font.units;
    font.line_gap =
        (double)d_internal_font2d_i16(&font,
                                      hhea + 8u) / (double)font.units;
    d_internal_font2d_extras(&font,
                             start);
    *_font = font;

    return D_FONT2D_OK;
}


//==============================================================================
// 3.  LETTERS
//==============================================================================

/*
d_font2d_has
  An entry of the module's own, or a glyph that is not the one for none.
*/
bool
d_font2d_has(
    const struct dj_font2d* _font,
    uint32_t                _code_point
)
{
    struct dj_font2d_letter letter;  // filled before it is read

    if (_font->bytes)
    {
        return (d_internal_font2d_glyph(_font,
                                        _code_point) != 0u);
    }

    return d_font2d_internal_find(_code_point,
                                  &letter);
}

/*
d_font2d_advance
  The letter's, or the box's.
*/
double
d_font2d_advance(
    const struct dj_font2d* _font,
    uint32_t                _code_point
)
{
    struct dj_font2d_letter letter;  // filled before it is read

    if (_font->bytes)
    {
        return d_internal_font2d_width(_font,
                                       d_internal_font2d_glyph(_font,
                                                               _code_point));
    }

    (void)d_font2d_internal_find(_code_point,
                                 &letter);

    return letter.advance / 100.0;
}

/*
d_font2d_kern
  The pairs lie in order of both glyphs as one number.
*/
double
d_font2d_kern(
    const struct dj_font2d* _font,
    uint32_t                _left,
    uint32_t                _right
)
{
    if ( (!_font->bytes) ||
         (_font->kern == 0u) )
    {
        return 0.0;
    }

    const uint32_t left  = d_internal_font2d_glyph(_font,
                                                   _left);
    const uint32_t pair  = (left << 16) | d_internal_font2d_glyph(_font,
                                                                  _right);
    const size_t   pairs = (size_t)_font->kern + 8u;
    uint32_t       low   = 0u;
    uint32_t       high  = d_internal_font2d_u16(_font,
                                                 _font->kern);

    while (low < high)
    {
        const uint32_t middle = (low + high) / 2u;
        const uint32_t here   = d_internal_font2d_u32(
                                    _font,
                                    pairs + (6u * (size_t)middle));

        if (here == pair)
        {
            return (double)d_internal_font2d_i16(
                               _font,
                               pairs + (6u * (size_t)middle) + 4u) /
                   (double)_font->units;
        }

        low  = (here < pair) ? (middle + 1u) : low;
        high = (here < pair) ? high : middle;
    }

    return 0.0;
}

/*
d_font2d_add_glyph
  A file's y grows up, and the page's down.
*/
void
d_font2d_add_glyph(
    const struct dj_font2d* _font,
    uint32_t                _code_point,
    double                  _size,
    double                  _x,
    double                  _y,
    struct dj_path2d*       _path
)
{
    if (!_font->bytes)
    {
        d_internal_font2d_own(_font,
                              _code_point,
                              _size,
                              _x,
                              _y,
                              _path);

        return;
    }

    const double             unit = _size / (double)_font->units;
    const struct dj_affine2d by   = { unit, 0.0, 0.0, -unit, _x, _y };
    int                      left = PARTS_MOST;

    d_internal_font2d_outline(_font,
                              d_internal_font2d_glyph(_font,
                                                      _code_point),
                              &by,
                              0,
                              &left,
                              _path);

    return;
}


//==============================================================================
// 4.  LINES OF TEXT
//==============================================================================

/**
 * @brief Goes along a line of text, a letter after a letter.
 *
 * @param[in]     _font    the font.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _size    an em, in the path's unit.
 * @param[in]     _x       where it begins.
 * @param[in]     _y       its baseline.
 * @param[in,out] _path    receives the letters; NULL to measure alone.
 * @return the line's width.
 */
static
double
d_internal_font2d_line(
    const struct dj_font2d* _font,
    const char*             _text,
    size_t                  _length,
    double                  _size,
    double                  _x,
    double                  _y,
    struct dj_path2d*       _path
)
{
    double   width  = 0.0;
    uint32_t before = 0u;
    size_t   at     = 0u;

    while (at < _length)
    {
        uint32_t     letter = 0xFFFDu;
        const size_t taken  = d_utf8_decode(_text + at,
                                            _length - at,
                                            &letter);

        // a byte that begins no letter is a letter there is none of
        at    += (taken > 0u) ? taken : 1u;
        width += (before != 0u) ? (d_font2d_kern(_font,
                                                 before,
                                                 letter) * _size) : 0.0;

        if (_path)
        {
            d_font2d_add_glyph(_font,
                               letter,
                               _size,
                               _x + width,
                               _y,
                               _path);
        }

        width += d_font2d_advance(_font,
                                  letter) * _size;
        before = letter;
    }

    return width;
}

/*
d_font2d_text_width
  The line, and nothing drawn.
*/
double
d_font2d_text_width(
    const struct dj_font2d* _font,
    const char*             _text,
    size_t                  _length,
    double                  _size
)
{
    return d_internal_font2d_line(_font,
                                  _text,
                                  _length,
                                  _size,
                                  0.0,
                                  0.0,
                                  NULL);
}

/*
d_font2d_add_text
  The line, drawn.
*/
double
d_font2d_add_text(
    const struct dj_font2d* _font,
    const char*             _text,
    size_t                  _length,
    double                  _size,
    double                  _x,
    double                  _y,
    struct dj_path2d*       _path
)
{
    return d_internal_font2d_line(_font,
                                  _text,
                                  _length,
                                  _size,
                                  _x,
                                  _y,
                                  _path);
}
