/*******************************************************************************
* djinterp [render]                                                    cells2d.c
*
*   A block of cells, and the codes a terminal is told them by (cells2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/cells2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/cells2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, floor, fmax, fmin
#include <stdlib.h>  // abs, calloc, free
// djinterp
#include "../../../../../inc/djinterp/c/text/text_writer.h"  // dj_text_writer
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_encode
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_contrast
#include "./cells2d_glyphs.h"  // d_cells2d_internal_text_next


//==============================================================================
// 1.  CELLS
//==============================================================================

/*
d_cells2d_init
  Zeroed.
*/
void
d_cells2d_init(
    struct dj_cells2d* _cells
)
{
    static const struct dj_cells2d NONE;

    *_cells                = NONE;
    _cells->camera.scale_x = 1.0;
    _cells->camera.scale_y = 1.0;
    d_cells2d_options_init(&_cells->how);

    return;
}

/*
d_cells2d_open
  The memory there is, where it is enough: a terminal is drawn on again and
again.
*/
bool
d_cells2d_open(
    struct dj_cells2d*      _cells,
    uint32_t                _columns,
    uint32_t                _rows,
    struct dj_color_rgba_u8 _paper
)
{
    const size_t           count = (size_t)_columns * _rows;
    struct dj_cells2d_cell blank;  // filled before it is read

    if (count > _cells->room)
    {
        struct dj_cells2d_cell* items = (struct dj_cells2d_cell*)calloc(
            count,
            sizeof(struct dj_cells2d_cell));

        if (!items)
        {
            return false;
        }

        free(_cells->items);
        _cells->items = items;
        _cells->room  = count;
    }

    _cells->columns = _columns;
    _cells->rows    = _rows;
    _cells->paper   = _paper;
    _cells->paper.a = 255u;
    blank.code      = 0u;
    blank.ink       = _cells->paper;
    blank.paper     = _cells->paper;
    blank.flags     = 0u;

    for (size_t at = 0u; at < count; ++at)
    {
        _cells->items[at] = blank;
    }

    return true;
}

/*
d_cells2d_release
  One block.
*/
void
d_cells2d_release(
    struct dj_cells2d* _cells
)
{
    free(_cells->items);
    d_cells2d_init(_cells);

    return;
}

/*
d_cells2d_put_text
  A character at a time, what is outside the cells left out.
*/
long
d_cells2d_put_text(
    struct dj_cells2d*      _cells,
    long                    _column,
    long                    _row,
    const char*             _text,
    size_t                  _size,
    struct dj_color_rgba_u8 _ink,
    uint32_t                _flags
)
{
    long column = _column;

    for (size_t at = 0u; ( (at < _size) &&
                           (column < (long)_cells->columns) ); )
    {
        uint32_t code = 0u;

        at += d_cells2d_internal_text_next(_text + at,
                                           _size - at,
                                           &code);

        const long wide =
            (code != 0u) ? (long)d_cells2d_internal_code_width(code) : 0;

        if ( (wide > 0)                   &&
             (_row >= 0)                  &&
             (_row < (long)_cells->rows)  &&
             (column >= 0)                &&
             ((column + wide) <= (long)_cells->columns) )
        {
            struct dj_cells2d_cell* cell = d_cells2d_at(_cells,
                                                        (uint32_t)column,
                                                        (uint32_t)_row);
            const uint32_t          kept =
                cell->flags & (uint32_t)D_CELLS2D_PAINTED;

            cell->code  = code;
            cell->ink   = _ink;
            cell->flags = kept | (_flags & (uint32_t)D_CELLS2D_BOLD);

            if (wide > 1)
            {
                cell->flags  |= (uint32_t)D_CELLS2D_WIDE;
                cell[1].code  = 0u;
                cell[1].ink   = _ink;
                cell[1].flags =
                    (cell[1].flags & (uint32_t)D_CELLS2D_PAINTED) |
                    (uint32_t)D_CELLS2D_AFTER;
            }
        }

        column += wide;
    }

    return column;
}

/*
d_cells2d_outline
  Heavy, and a cell out from it on every side, where nothing of it is hidden.
*/
void
d_cells2d_outline(
    struct dj_cells2d*      _cells,
    struct dj_rect2d        _box,
    struct dj_color_rgba_u8 _color,
    bool                    _ascii
)
{
    const struct dj_point2d a       = d_camera2d_to_window(&_cells->camera,
                                                           _box.x0,
                                                           _box.y0);
    const struct dj_point2d b       = d_camera2d_to_window(&_cells->camera,
                                                           _box.x1,
                                                           _box.y1);
    const long              x0      = d_cells2d_internal_cell(a.x + 0.5) - 1;
    const long              y0      = d_cells2d_internal_cell(a.y + 0.5) - 1;
    const long              x1      = d_cells2d_internal_cell(
                                          fmax((double)x0 + 2.0,
                                               floor(b.x + 0.5)));
    const long              y1      = d_cells2d_internal_cell(
                                          fmax((double)y0 + 2.0,
                                               floor(b.y + 0.5)));
    const long              columns = (long)_cells->columns;
    const long              rows    = (long)_cells->rows;

    for (long row = (y0 > 0) ? y0 : 0; ( (row <= y1) &&
                                         (row < rows) ); ++row)
    {
        for (long column = (x0 > 0) ? x0 : 0; ( (column <= x1) &&
                                                (column < columns) ); ++column)
        {
            const bool across = ( (row == y0) ||
                                  (row == y1) );
            const bool down   = ( (column == x0) ||
                                  (column == x1) );

            if ( (!across) &&
                 (!down) )
            {
                continue;
            }

            struct dj_cells2d_cell* cell   = d_cells2d_at(_cells,
                                                          (uint32_t)column,
                                                          (uint32_t)row);
            const uint32_t          corner =
                (row == y0)
                ? ((column == x0) ? 0x250Fu : 0x2513u)
                : ((column == x0) ? 0x2517u : 0x251Bu);

            cell->code   =
                ( (across) &&
                  (down) )
                ? ((_ascii) ? (uint32_t)'#' : corner)
                : (across)
                ? ((_ascii) ? (uint32_t)'=' : 0x2501u)
                : ((_ascii) ? (uint32_t)'#' : 0x2503u);
            cell->ink    = _color;
            cell->flags &= (uint32_t)D_CELLS2D_PAINTED;
        }
    }

    return;
}


//==============================================================================
// 2.  OUT TO A TERMINAL
//==============================================================================

/*
d_cells2d_color_256
  The cube of six by six by six, and the greys.
*/
uint8_t
d_cells2d_color_256(
    struct dj_color_rgba_u8 _color
)
{
    static const int LEVELS[6] = { 0, 95, 135, 175, 215, 255 };
    const int        parts[3]  = { _color.r, _color.g, _color.b };
    int              place[3]  = { 0, 0, 0 };

    for (int each = 0; each < 3; ++each)
    {
        for (int level = 1; level < 6; ++level)
        {
            place[each] =
                (abs(LEVELS[level] - parts[each]) <
                 abs(LEVELS[place[each]] - parts[each]))
                ? level
                : place[each];
        }
    }

    const int mean  = (parts[0] + parts[1] + parts[2]) / 3;
    const int grey  = (mean < 8) ? 0 : (mean > 238) ? 23 : ((mean - 3) / 10);
    const int level = 8 + (grey * 10);
    int       cube  = 0;
    int       plain = 0;

    for (int each = 0; each < 3; ++each)
    {
        cube  +=
            (LEVELS[place[each]] - parts[each]) *
            (LEVELS[place[each]] - parts[each]);
        plain += (level - parts[each]) * (level - parts[each]);
    }

    return (uint8_t)((plain < cube)
                     ? (232 + grey)
                     : (16 + (36 * place[0]) + (6 * place[1]) + place[2]));
}

/*
d_cells2d_color_16
  By what the eye takes for near; what a terminal makes of them is its own
business.
*/
uint8_t
d_cells2d_color_16(
    struct dj_color_rgba_u8 _color
)
{
    static const uint32_t COLORS[16] =
        { 0x000000u, 0xCD0000u, 0x00CD00u, 0xCDCD00u, 0x0000EEu, 0xCD00CDu,
          0x00CDCDu, 0xE5E5E5u, 0x7F7F7Fu, 0xFF0000u, 0x00FF00u, 0xFFFF00u,
          0x5C5CFFu, 0xFF00FFu, 0x00FFFFu, 0xFFFFFFu };
    uint8_t               best       = 0u;
    double                least      = HUGE_VAL;

    for (uint8_t at = 0u; at < 16u; ++at)
    {
        const double far = d_color_rgba_u8_distance(
                               _color,
                               d_color_rgba_u8_from_rgb_hex(COLORS[at]));

        best  = (far < least) ? at : best;
        least = fmin(least,
                     far);
    }

    return best;
}

/*
d_cells2d_plain
  By how much the paper stands out from the grid's own; a block, which is paper
in part, by its ink.
*/
uint32_t
d_cells2d_plain(
    const struct dj_cells2d*      _cells,
    const struct dj_cells2d_cell* _cell,
    bool                          _ascii
)
{
    static const uint32_t SHADES[4] = { 0x2591u, 0x2592u, 0x2593u, 0x2588u };
    static const char     PLAIN[4]  = { '.', ':', '%', '#' };

    // a character of the cell's own, or one the paper would not show behind
    if ( (_cell->code != 0u) &&
         ( (_cell->code < 0x2580u) ||
           (_cell->code > 0x259Fu) ) )
    {
        return _cell->code;
    }

    const bool   block = (_cell->code != 0u);
    const double own   = d_color_rgba_u8_contrast(_cell->paper,
                                                  _cells->paper);
    const double ink   =
        (block) ? d_color_rgba_u8_contrast(_cell->ink,
                                           _cells->paper) : 1.0;

    if ( (block) &&
         (own < 1.25) )
    {
        return (ink >= 1.25) ? _cell->code : (uint32_t)' ';
    }

    if (own < 1.25)
    {
        return (uint32_t)' ';
    }

    const uint32_t shade =
        (own >= 3.0) ? 3u : (own >= 2.2) ? 2u : (own >= 1.6) ? 1u : 0u;

    return (_ascii) ? (uint32_t)PLAIN[shade] : SHADES[shade];
}

// dj_internal_cells2d_out
//   struct: a terminal being written to: what it was last told.
struct dj_internal_cells2d_out
{
    struct dj_text_writer            text;
    const struct dj_cells2d*         cells;
    const struct dj_cells2d_options* options;
    struct dj_color_rgba_u8          ink;
    struct dj_color_rgba_u8          paper;
    uint32_t                         flags;
    bool                             told;  // anything at all, in this row
};

/**
 * @brief Writes a number between the semicolons of a code.
 *
 * @param[in,out] _out     the terminal.
 * @param[in]     _number  the number.
 */
static
void
d_internal_cells2d_out_number(
    struct dj_internal_cells2d_out* _out,
    uint32_t                        _number
)
{
    d_text_writer_put_bytes(&_out->text,
                            ";",
                            1u);
    d_text_writer_put_integer(&_out->text,
                              (int64_t)_number);

    return;
}

/**
 * @brief Writes the part of a code that is a colour.
 *
 * @param[in,out] _out    the terminal.
 * @param[in]     _color  the colour.
 * @param[in]     _paper  whether it is what is behind.
 */
static
void
d_internal_cells2d_out_color(
    struct dj_internal_cells2d_out* _out,
    struct dj_color_rgba_u8         _color,
    bool                            _paper
)
{
    const uint32_t base = (_paper) ? 48u : 38u;

    if (_out->options->colors == D_CELLS2D_FULL)
    {
        d_internal_cells2d_out_number(_out,
                                      base);
        d_internal_cells2d_out_number(_out,
                                      2u);
        d_internal_cells2d_out_number(_out,
                                      _color.r);
        d_internal_cells2d_out_number(_out,
                                      _color.g);
        d_internal_cells2d_out_number(_out,
                                      _color.b);
    }
    else if (_out->options->colors == D_CELLS2D_256)
    {
        d_internal_cells2d_out_number(_out,
                                      base);
        d_internal_cells2d_out_number(_out,
                                      5u);
        d_internal_cells2d_out_number(_out,
                                      d_cells2d_color_256(_color));
    }
    else if (_out->options->colors == D_CELLS2D_16)
    {
        const uint32_t which = d_cells2d_color_16(_color);

        d_internal_cells2d_out_number(
            _out,
            ((which >= 8u)
             ? (82u + which)
             : (30u + which)) + ((_paper)
             ? 10u
             : 0u));
    }

    return;
}

/**
 * @brief Whether the paper of a cell is one the terminal is told.
 *
 * @param[in] _out   the terminal.
 * @param[in] _cell  the cell.
 * @return true if so.
 */
static
bool
d_internal_cells2d_out_papered(
    const struct dj_internal_cells2d_out* _out,
    const struct dj_cells2d_cell*         _cell
)
{
    return ( (_out->options->colors != D_CELLS2D_MONO) &&
             ( (_out->options->background) ||
               (!d_color_rgba_u8_equal(_cell->paper,
                                       _out->cells->paper)) ) );
}

/**
 * @brief Tells the terminal what a cell looks like, where it does not know.
 *
 * @param[in,out] _out   the terminal.
 * @param[in]     _cell  the cell.
 */
static
void
d_internal_cells2d_out_look(
    struct dj_internal_cells2d_out* _out,
    const struct dj_cells2d_cell*   _cell
)
{
    const uint32_t bold    = _cell->flags & (uint32_t)D_CELLS2D_BOLD;
    const bool     papered = d_internal_cells2d_out_papered(_out,
                                                            _cell);
    const uint32_t flags   =
        bold | ((papered) ? (uint32_t)D_CELLS2D_PAINTED : 0u);
    const bool     written = (_cell->code != 0u);
    const bool     same    = ( (_out->told)                               &&
                               (_out->flags == flags)                     &&
                               ( (!papered) ||
                                 (d_color_rgba_u8_equal(_out->paper,
                                                        _cell->paper)) )  &&
                               ( (!written) ||
                                 (d_color_rgba_u8_equal(_out->ink,
                                                        _cell->ink)) ) );

    if (same)
    {
        return;
    }

    d_text_writer_put_bytes(&_out->text,
                            "\x1b[0",
                            3u);

    if (bold != 0u)
    {
        d_internal_cells2d_out_number(_out,
                                      1u);
    }

    if (_out->options->colors != D_CELLS2D_MONO)
    {
        d_internal_cells2d_out_color(_out,
                                     _cell->ink,
                                     false);
    }

    if (papered)
    {
        d_internal_cells2d_out_color(_out,
                                     _cell->paper,
                                     true);
    }

    d_text_writer_put_bytes(&_out->text,
                            "m",
                            1u);
    _out->told  = true;
    _out->flags = flags;
    _out->ink   = _cell->ink;
    _out->paper = _cell->paper;

    return;
}

/*
d_cells2d_write
  In the codes every terminal has; a colour is said where it changes.
*/
bool
d_cells2d_write(
    const struct dj_cells2d*         _cells,
    const struct dj_cells2d_options* _options,
    struct dj_pack_sink              _sink
)
{
    struct dj_internal_cells2d_out out;  // filled before it is read

    d_text_writer_begin(&out.text,
                        _sink);
    out.cells   = _cells;
    out.options = (_options) ? _options : &_cells->how;

    const bool plain = (out.options->colors == D_CELLS2D_MONO);

    for (uint32_t row = 0u; row < _cells->rows; ++row)
    {
        out.told = false;

        for (uint32_t column = 0u; column < _cells->columns; ++column)
        {
            const struct dj_cells2d_cell* cell                    =
                d_cells2d_at(_cells,
                             column,
                             row);
            const uint32_t                code                    =
                (plain) ? d_cells2d_plain(_cells,
                                          cell,
                                          out.options->ascii) : cell->code;
            char                          bytes[D_UTF8_MAX_BYTES] = { ' ' };

            if ((cell->flags & (uint32_t)D_CELLS2D_AFTER) != 0u)
            {
                continue;
            }

            if ( (!plain)                                          ||
                 ((cell->flags & (uint32_t)D_CELLS2D_BOLD) != 0u)  ||
                 (out.told) )
            {
                d_internal_cells2d_out_look(&out,
                                            cell);
            }

            d_text_writer_put_bytes(&out.text,
                                    bytes,
                                    (code != 0u) ? d_utf8_encode(code,
                                                                 bytes) : 1u);
        }

        d_text_writer_put_bytes(&out.text,
                                (out.told) ? "\x1b[0m\n" : "\n",
                                (out.told) ? 5u : 1u);
    }

    return d_text_writer_end(&out.text);
}
