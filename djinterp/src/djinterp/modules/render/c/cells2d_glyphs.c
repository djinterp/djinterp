/*******************************************************************************
* djinterp [render]                                             cells2d_glyphs.c
*
*   Characters by the parts of a cell they fill (cells2d_glyphs.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/cells2d_glyphs.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./cells2d_glyphs.h"  // corresponding header

// std
#include <math.h>  // floor, fmax, fmin
// djinterp
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_decode_ex


//==============================================================================
// 1.  SHAPES
//==============================================================================

// QUARTERS, ACROSS, DOWNWARD
//   constants: the four quarters, from the near one across and then down; the
// parts of a heavy line across it, and down it.
static const uint64_t QUARTERS[4] =
{
    UINT64_C(0x000000000F0F0F0F), UINT64_C(0x00000000F0F0F0F0),
    UINT64_C(0x0F0F0F0F00000000), UINT64_C(0xF0F0F0F000000000)
};
static const uint64_t ACROSS = UINT64_C(0x000000FFFF000000);
static const uint64_t DOWNWARD = UINT64_C(0x1818181818181818);

// QUARTER_CODES
//   constant: the characters of some quarters of a cell, by which, the near one
// the first bit.
static const uint32_t QUARTER_CODES[16] =
{
    0x0020u, 0x2598u, 0x259Du, 0x2580u, 0x2596u, 0x258Cu, 0x259Eu, 0x259Bu,
    0x2597u, 0x259Au, 0x2590u, 0x259Cu, 0x2584u, 0x2599u, 0x259Fu, 0x2588u
};

// LINES
//   constant: the characters of lines that go from the middle of a cell to some
// of its sides, by which: the near one, the far one, up, down.
static const uint32_t LINES[16] =
{
    0x0020u, 0x2500u, 0x2500u, 0x2500u, 0x2502u, 0x2518u, 0x2514u, 0x2534u,
    0x2502u, 0x2510u, 0x250Cu, 0x252Cu, 0x2502u, 0x2524u, 0x251Cu, 0x253Cu
};

/*
d_cells2d_internal_parts_count
  In pairs, in fours, in eights.
*/
uint32_t
d_cells2d_internal_parts_count(
    uint64_t _parts
)
{
    uint64_t each = _parts - ((_parts >> 1) & UINT64_C(0x5555555555555555));

    // in pairs, in fours, in eights, and all of them together
    each =
        (each & UINT64_C(0x3333333333333333)) +
        ((each >> 2) & UINT64_C(0x3333333333333333));
    each = (each + (each >> 4)) & UINT64_C(0x0F0F0F0F0F0F0F0F);

    return (uint32_t)((each * UINT64_C(0x0101010101010101)) >> 56);
}

/**
 * @brief Keeps the better of two characters for a shape: the one that is wrong
 *        about fewer parts.
 *
 * @param[in,out] _best    the best so far.
 * @param[in,out] _wrong   how many parts it is wrong about.
 * @param[in]     _shape   the parts the shape covers.
 * @param[in]     _code    the character.
 * @param[in]     _parts   what it covers.
 * @param[in]     _turned  whether it is drawn in the colour behind.
 */
static
void
d_internal_cells2d_glyph_try(
    struct dj_cells2d_glyph* _best,
    uint32_t*                _wrong,
    uint64_t                 _shape,
    uint32_t                 _code,
    uint64_t                 _parts,
    bool                     _turned
)
{
    const uint32_t wrong = d_cells2d_internal_parts_count(_shape ^ _parts);

    if (wrong < *_wrong)
    {
        _best->code   = _code;
        _best->parts  = _parts;
        _best->turned = _turned;
        *_wrong       = wrong;
    }

    return;
}

/*
d_cells2d_internal_glyph_like
  Every block there is, each with how much of the shape it is wrong about.
*/
struct dj_cells2d_glyph
d_cells2d_internal_glyph_like(
    uint64_t _shape,
    bool     _ascii
)
{
    struct dj_cells2d_glyph best    = { 0x2588u, 0u, false };
    uint32_t                wrong   =
        D_CELLS2D_INTERNAL_PART * D_CELLS2D_INTERNAL_PART;
    uint64_t                rows    = 0u;
    uint64_t                columns = 0u;

    best.parts = D_CELLS2D_INTERNAL_ALL;
    wrong     -= d_cells2d_internal_parts_count(_shape);
    d_internal_cells2d_glyph_try(&best,
                                 &wrong,
                                 _shape,
                                 0u,
                                 0u,
                                 false);

    for (uint32_t many = 1u; ( (!_ascii) &&
                               (many < D_CELLS2D_INTERNAL_PART) ); ++many)
    {
        // so many rows from the bottom, and so many columns from the near side
        rows    |=
            UINT64_C(0xFF) <<
            (D_CELLS2D_INTERNAL_PART * (D_CELLS2D_INTERNAL_PART - many));
        columns |= UINT64_C(0x0101010101010101) << (many - 1u);
        d_internal_cells2d_glyph_try(&best,
                                     &wrong,
                                     _shape,
                                     0x2580u + many,
                                     rows,
                                     false);
        d_internal_cells2d_glyph_try(&best,
                                     &wrong,
                                     _shape,
                                     0x2590u - many,
                                     columns,
                                     false);
        d_internal_cells2d_glyph_try(&best,
                                     &wrong,
                                     _shape,
                                     0x2580u + many,
                                     ~rows,
                                     true);
        d_internal_cells2d_glyph_try(&best,
                                     &wrong,
                                     _shape,
                                     0x2590u - many,
                                     ~columns,
                                     true);
    }

    for (uint32_t some = 1u; ( (!_ascii) &&
                               (some < 15u) ); ++some)
    {
        uint64_t parts = 0u;

        for (uint32_t at = 0u; at < 4u; ++at)
        {
            parts |= (((some >> at) & 1u) != 0u) ? QUARTERS[at] : 0u;
        }

        d_internal_cells2d_glyph_try(&best,
                                     &wrong,
                                     _shape,
                                     QUARTER_CODES[some],
                                     parts,
                                     false);
    }

    d_internal_cells2d_glyph_try(&best,
                                 &wrong,
                                 _shape,
                                 (_ascii) ? (uint32_t)'=' : 0x2501u,
                                 ACROSS,
                                 false);
    d_internal_cells2d_glyph_try(&best,
                                 &wrong,
                                 _shape,
                                 (_ascii) ? (uint32_t)'|' : 0x2503u,
                                 DOWNWARD,
                                 false);

    return best;
}

/*
d_cells2d_internal_line_sides
  By its place in the table of them.
*/
uint32_t
d_cells2d_internal_line_sides(
    uint32_t _code
)
{
    switch (_code)
    {
        case 0x2504u:
        case (uint32_t)'-':
            return 3u;

        case 0x2506u:
        case (uint32_t)'|':
            return 12u;

        case (uint32_t)'+':
            return 15u;

        default:
            break;
    }

    for (uint32_t sides = 3u; sides < 16u; ++sides)
    {
        if (LINES[sides] == _code)
        {
            return (_code == 0x2502u) ? 12u : sides;
        }
    }

    return 0u;
}

/*
d_cells2d_internal_line_of
  The same table.
*/
uint32_t
d_cells2d_internal_line_of(
    uint32_t _sides
)
{
    return LINES[_sides & 15u];
}


//==============================================================================
// 2.  TEXT
//==============================================================================

/*
d_cells2d_internal_code_width
  By the ranges Unicode has them in.
*/
uint32_t
d_cells2d_internal_code_width(
    uint32_t _code
)
{
    static const uint32_t WIDE[][2] =
    {
        { 0x1100u, 0x115Fu }, { 0x2E80u, 0x303Eu }, { 0x3041u, 0x33FFu },
        { 0x3400u, 0x4DBFu }, { 0x4E00u, 0x9FFFu }, { 0xA000u, 0xA4CFu },
        { 0xAC00u, 0xD7A3u }, { 0xF900u, 0xFAFFu }, { 0xFE30u, 0xFE6Fu },
        { 0xFF00u, 0xFF60u }, { 0xFFE0u, 0xFFE6u }, { 0x1F300u, 0x1F64Fu },
        { 0x1F900u, 0x1F9FFu }, { 0x20000u, 0x3FFFDu }
    };
    static const uint32_t NONE[][2] =
    {
        { 0x0300u, 0x036Fu }, { 0x0483u, 0x0489u }, { 0x0591u, 0x05BDu },
        { 0x0610u, 0x061Au }, { 0x064Bu, 0x065Fu }, { 0x0E31u, 0x0E31u },
        { 0x0E34u, 0x0E3Au }, { 0x0E47u, 0x0E4Eu }, { 0x200Bu, 0x200Fu },
        { 0x20D0u, 0x20FFu }, { 0xFE00u, 0xFE0Fu }, { 0xFEFFu, 0xFEFFu }
    };

    for (size_t at = 0u; at < (sizeof(NONE) / sizeof(NONE[0])); ++at)
    {
        if ( (_code >= NONE[at][0]) &&
             (_code <= NONE[at][1]) )
        {
            return 0u;
        }
    }

    for (size_t at = 0u; at < (sizeof(WIDE) / sizeof(WIDE[0])); ++at)
    {
        if ( (_code >= WIDE[at][0]) &&
             (_code <= WIDE[at][1]) )
        {
            return 2u;
        }
    }

    return (_code < 0x20u) ? 0u : 1u;
}

/*
d_cells2d_internal_text_next
  Bytes that are no character are one that says so.
*/
size_t
d_cells2d_internal_text_next(
    const char* _text,
    size_t      _size,
    uint32_t*   _code
)
{
    size_t used = 0u;

    while (used < _size)
    {
        const size_t read = d_utf8_decode_ex(_text + used,
                                             _size - used,
                                             D_UTF_REPLACE,
                                             _code);

        used += (read > 0u) ? read : 1u;

        if (d_cells2d_internal_code_width(*_code) > 0u)
        {
            return used;
        }
    }

    *_code = 0u;

    return used;
}

/*
d_cells2d_internal_text_cells
  A character at a time.
*/
long
d_cells2d_internal_text_cells(
    const char* _text,
    size_t      _size
)
{
    long     cells = 0;
    uint32_t code  = 0u;

    for (size_t at = 0u; at < _size; )
    {
        at    += d_cells2d_internal_text_next(_text + at,
                                              _size - at,
                                              &code);
        cells += (code != 0u) ? (long)d_cells2d_internal_code_width(code) : 0;
    }

    return cells;
}

/*
d_cells2d_internal_cell
  Held before it is a long.
*/
long
d_cells2d_internal_cell(
    double _place
)
{
    return (long)floor(fmax(-D_CELLS2D_INTERNAL_FARTHEST,
                            fmin(D_CELLS2D_INTERNAL_FARTHEST,
                                 _place)));
}
