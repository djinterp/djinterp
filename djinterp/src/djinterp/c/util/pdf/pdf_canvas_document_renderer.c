/*******************************************************************************
* djinterp [utility]                              pdf_canvas_document_renderer.c
*
* The canvas's document renderer, which follows DPdfCanvasDocumentRenderer
* step for step: the same style resolution, the same blocks, and the same
* held table, laid out whole on the canvas with each cell's format answered
* from its hints.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/pdf/pdf_canvas_document_renderer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/pdf/pdf_canvas_document_renderer.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free, strtod
#include <string.h>  // memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // d_doc_attributes_*
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: STORAGE
//==============================================================================

// D_INTERNAL_PDF_DOC_LIST_INDENT
//   constant: the points a list indents by, a level below the first.
#define D_INTERNAL_PDF_DOC_LIST_INDENT  18.0

/**
 * @brief Records a failure, and fails; it cannot fail.
 *
 * @param[in,out] _pdf  the renderer.
 *
 * @return 0.
 */
static int32_t
d_internal_pdf_doc_fail(
    struct dj_pdf_canvas_document_renderer* _pdf
)
{
    _pdf->failed = 1;

    return 0;
}

/**
 * @brief Turns a canvas call's result into the renderer's.
 *
 * @param[in,out] _pdf  the renderer.
 * @param[in]     _ok   the canvas's 1 or 0.
 *
 * @return 1 or 0, as `_ok`.
 */
static int32_t
d_internal_pdf_doc_drew(
    struct dj_pdf_canvas_document_renderer* _pdf,
    int32_t                                 _ok
)
{
    return _ok ? 1 : d_internal_pdf_doc_fail(_pdf);
}

/**
 * @brief Makes room in an array for one more element, doubling it.
 *
 * @param[in,out] _array     the address of the array's pointer,
 *                           of any type.
 * @param[in,out] _capacity  how many elements it has room for.
 * @param[in]     _count     how many it holds.
 * @param[in]     _size      an element's size.
 *
 * @return 1, or 0 when memory could not be had, and the array is unchanged.
 */
static int32_t
d_internal_pdf_doc_room(
    void*   _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    size_t capacity = 0u;
    void*  array    = NULL;
    void*  grown    = NULL;

    if (_count < *_capacity)
    {
        return 1;
    }

    capacity = (*_capacity == 0u) ? 8u : (*_capacity * 2u);
    memcpy(&array,
           _array,
           sizeof(array));
    grown = realloc(array,
                    capacity * _size);

    if (grown == NULL)
    {
        return 0;
    }

    memcpy(_array,
           &grown,
           sizeof(grown));
    *_capacity = capacity;

    return 1;
}

/**
 * @brief Releases a row's cells, leaving it empty with its room; it cannot
 *        fail.
 *
 * @param[in,out] _row  the row.
 */
static void
d_internal_pdf_doc_row_clear(
    struct dj_pdf_doc_row* _row
)
{
    size_t c = 0u;

    for (c = 0u; c < _row->count; ++c)
    {
        free(_row->cells[c].text);
        d_doc_attributes_free(&_row->cells[c].attrs);
    }

    _row->count = 0u;

    return;
}

/**
 * @brief Adds a cell to a row: a copy of the text and of the hints.
 *
 * @param[in,out] _row     the row.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _attrs   its hints, or NULL.
 *
 * @return 1, or 0 when memory could not be had, and the row is as it was.
 */
static int32_t
d_internal_pdf_doc_row_add(
    struct dj_pdf_doc_row*          _row,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_doc_cell cell;  // filled before it is read

    memset(&cell,
           0,
           sizeof(cell));
    cell.text = (char*)malloc(_length + 1u);

    if (cell.text == NULL)
    {
        return 0;
    }

    if (_length > 0u)
    {
        memcpy(cell.text,
               _text,
               _length);
    }

    cell.text[_length] = '\0';

    if ( (!d_doc_attributes_merge(&cell.attrs,
                                  _attrs)) ||
         (!d_internal_pdf_doc_room(&_row->cells,
                                   &_row->capacity,
                                   _row->count,
                                   sizeof(*_row->cells))) )
    {
        free(cell.text);
        d_doc_attributes_free(&cell.attrs);

        return 0;
    }

    _row->cells[_row->count] = cell;
    ++_row->count;

    return 1;
}

/**
 * @brief Drops the held table, header and rows; it cannot fail.
 *
 * @param[in,out] _pdf  the renderer.
 */
static void
d_internal_pdf_doc_clear_table(
    struct dj_pdf_canvas_document_renderer* _pdf
)
{
    size_t r = 0u;

    for (r = 0u; r < _pdf->grid_count; ++r)
    {
        d_internal_pdf_doc_row_clear(&_pdf->grid[r]);
        free(_pdf->grid[r].cells);
    }

    _pdf->grid_count = 0u;
    d_internal_pdf_doc_row_clear(&_pdf->row);
    _pdf->have_header = 0;

    return;
}


//==============================================================================
// 2.  INTERNAL: HINTS
//==============================================================================

/**
 * @brief Reads a hexadecimal digit; it cannot fail.
 *
 * @param[in] _c  the character.
 *
 * @return its value, or -1 for no digit.
 */
static int
d_internal_pdf_doc_hex(
    char _c
)
{
    if ( (_c >= '0') &&
         (_c <= '9') )
    {
        return (_c - '0');
    }

    if ( (_c >= 'a') &&
         (_c <= 'f') )
    {
        return (_c - 'a' + 10);
    }

    if ( (_c >= 'A') &&
         (_c <= 'F') )
    {
        return (_c - 'A' + 10);
    }

    return -1;
}

/**
 * @brief Reads "#RRGGBB" into a colour, and leaves it as it was for any
 *        other spelling; it cannot fail.
 *
 * @param[in]     _text  the colour, or NULL.
 * @param[in,out] _out   the colour.
 */
static void
d_internal_pdf_doc_hex_color(
    const char*          _text,
    struct dj_pdf_color* _out
)
{
    int digits[6];  // filled before it is read
    int i = 0;

    if ( (_text == NULL)        ||
         (strlen(_text) != 7u)  ||
         (_text[0] != '#') )
    {
        return;
    }

    for (i = 0; i < 6; ++i)
    {
        digits[i] = d_internal_pdf_doc_hex(_text[i + 1]);

        // a malformed digit leaves the colour alone
        if (digits[i] < 0)
        {
            return;
        }
    }

    *_out = d_pdf_color_rgb((double)((digits[0] * 16) + digits[1]) / 255.0,
                            (double)((digits[2] * 16) + digits[3]) / 255.0,
                            (double)((digits[4] * 16) + digits[5]) / 255.0);

    return;
}

/**
 * @brief Finds a registered style by name; it cannot fail.
 *
 * @param[in] _pdf   the renderer.
 * @param[in] _name  the name, or NULL.
 *
 * @return the style, or NULL when none has the name.
 */
static const struct dj_pdf_canvas_style*
d_internal_pdf_doc_find_style(
    const struct dj_pdf_canvas_document_renderer* _pdf,
    const char*                                   _name
)
{
    size_t i = 0u;

    if ( (_name == NULL) ||
         (_name[0] == '\0') )
    {
        return NULL;
    }

    for (i = 0u; i < _pdf->style_count; ++i)
    {
        if (strcmp(_pdf->styles[i].name,
                   _name) == 0)
        {
            return &_pdf->styles[i].style;
        }
    }

    return NULL;
}

/**
 * @brief Gives the face the `font`, `bold` and `italic` hints name, from a
 *        base face; it cannot fail.
 *
 * @param[in] _attrs  the hints.
 * @param[in] _base   the base face.
 *
 * @return the face, an enum dj_pdf_base_font.
 */
static int32_t
d_internal_pdf_doc_family(
    const struct dj_doc_attributes* _attrs,
    int32_t                         _base
)
{
    const char* const font    = d_doc_attributes_value_or(_attrs,
                                                          D_DOC_ATTR_FONT,
                                                          "");
    const int32_t     bold    = d_doc_attributes_flag(_attrs,
                                                      D_DOC_ATTR_BOLD,
                                                      0);
    const int32_t     italic  = d_doc_attributes_flag(_attrs,
                                                      D_DOC_ATTR_ITALIC,
                                                      0);
    const int32_t     variant = (bold ? 1 : 0) + (italic ? 2 : 0);
    int32_t           mono    = (
        (_base >= (int32_t)D_PDF_FONT_COURIER) &&
        (_base <= (int32_t)D_PDF_FONT_COURIER_BOLD_OBLIQUE) );
    int32_t           serif   = (
        (_base >= (int32_t)D_PDF_FONT_TIMES_ROMAN) &&
        (_base <= (int32_t)D_PDF_FONT_TIMES_BOLD_ITALIC) );

    // a font hint names a family; the flags pick the face within it
    if (font[0] != '\0')
    {
        mono  = ( (strcmp(font,
                          "mono") == 0)       ||
                  (strcmp(font,
                          "monospace") == 0)  ||
                  (strcmp(font,
                          "Courier") == 0)    ||
                  (strcmp(font,
                          "courier") == 0) );
        serif = ( (strcmp(font,
                          "serif") == 0)  ||
                  (strcmp(font,
                          "Times") == 0)  ||
                  (strcmp(font,
                          "times") == 0) );
    }

    // each family's faces run regular, bold, slanted, bold and slanted
    if (mono)
    {
        return (int32_t)D_PDF_FONT_COURIER + variant;
    }

    if (serif)
    {
        return (int32_t)D_PDF_FONT_TIMES_ROMAN + variant;
    }

    if (variant > 0)
    {
        return (int32_t)D_PDF_FONT_HELVETICA + variant;
    }

    // no hint at all keeps the base's face
    return (font[0] == '\0') ? _base : (int32_t)D_PDF_FONT_HELVETICA;
}

/**
 * @brief Resolves a block's style: the body style or the registered one its
 *        `style` names, refined by its `align`, `size`, `color` and face.
 *
 * @param[in] _pdf    the renderer.
 * @param[in] _attrs  the hints.
 *
 * @return the style.
 */
static struct dj_pdf_canvas_style
d_internal_pdf_doc_resolve(
    const struct dj_pdf_canvas_document_renderer* _pdf,
    const struct dj_doc_attributes*               _attrs
)
{
    const struct dj_pdf_canvas_style* named =
        d_internal_pdf_doc_find_style(_pdf,
                                      d_doc_attributes_find(_attrs,
                                                            D_DOC_ATTR_STYLE));
    struct dj_pdf_canvas_style style = (named != NULL) ? *named : _pdf->body;
    const char*                size  =
        d_doc_attributes_value_or(_attrs,
                                  D_DOC_ATTR_SIZE,
                                  "");
    double                     points = 0.0;

    style.align = d_doc_attributes_align(_attrs,
                                         style.align);

    if (size[0] != '\0')
    {
        points = strtod(size,
                        NULL);

        if (points > 0.0)
        {
            style.font.size = points;
        }
    }

    d_internal_pdf_doc_hex_color(d_doc_attributes_find(_attrs,
                                                       D_DOC_ATTR_COLOR),
                                 &style.color);
    style.font.family = d_internal_pdf_doc_family(_attrs,
                                                  style.font.family);

    return style;
}

/**
 * @brief Draws one block: a band in its `background`, when it has one, and
 *        a paragraph otherwise, in its resolved style.
 *
 * @param[in,out] _pdf     the renderer.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _attrs   its hints.
 *
 * @return 1, or 0 when the canvas could not.
 */
static int32_t
d_internal_pdf_doc_flow(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const char*                             _text,
    size_t                                  _length,
    const struct dj_doc_attributes*         _attrs
)
{
    const struct dj_pdf_canvas_style style = d_internal_pdf_doc_resolve(_pdf,
                                                                        _attrs);
    const char*                      ground =
        d_doc_attributes_value_or(_attrs,
                                  D_DOC_ATTR_BACKGROUND,
                                  "");
    struct dj_pdf_color              fill   = d_pdf_color_rgb(1.0,
                                                              1.0,
                                                              1.0);

    if (ground[0] == '\0')
    {
        return d_internal_pdf_doc_drew(_pdf,
                                       d_pdf_canvas_paragraph(_pdf->canvas,
                                                              _text,
                                                              _length,
                                                              &style));
    }

    d_internal_pdf_doc_hex_color(ground,
                                 &fill);

    return d_internal_pdf_doc_drew(_pdf,
                                   d_pdf_canvas_band(_pdf->canvas,
                                                     _text,
                                                     _length,
                                                     &fill,
                                                     &style,
                                                     D_PDF_CANVAS_BOX_PADDING));
}

/**
 * @brief The canvas's cell format function: the stripe first, on every
 *        other data row, then the cell's registered style, `background`,
 *        `color` and `align` over it; a header cell is never striped.
 *
 * @param[in] _context  the renderer.
 * @param[in] _row      the row, the header being 0 when there is one.
 * @param[in] _column   the column.
 *
 * @return the format.
 */
static struct dj_pdf_cell_format
d_internal_pdf_doc_cell_format(
    void*  _context,
    size_t _row,
    size_t _column
)
{
    const struct dj_pdf_canvas_document_renderer* pdf =
        (const struct dj_pdf_canvas_document_renderer*)_context;
    const int32_t header = ( (pdf->have_header) &&
                             (_row == 0u) ) ? 1 : 0;
    struct dj_pdf_cell_format         format = d_pdf_cell_format_init();
    const struct dj_doc_attributes*   bag    = NULL;
    const struct dj_pdf_canvas_style* named  = NULL;
    struct dj_pdf_color               color;  // filled before it is read
    const char*                       hint   = NULL;

    if ( (pdf->zebra)  &&
         (!header)     &&
         ((_row % 2u) == 0u) )
    {
        format.has_fill = 1;
        format.fill     = pdf->zebra_fill;
    }

    // a row or column the bags do not reach keeps just the stripe
    if ( (_row >= pdf->grid_count) ||
         (_column >= pdf->grid[_row].count) )
    {
        return format;
    }

    bag   = &pdf->grid[_row].cells[_column].attrs;
    named = d_internal_pdf_doc_find_style(pdf,
                                          d_doc_attributes_find(
                                              bag,
                                              D_DOC_ATTR_STYLE));

    if (named != NULL)
    {
        format.has_text_color = 1;
        format.text_color     = named->color;
        format.has_font       = 1;
        format.font           = named->font;
        format.has_align      = 1;
        format.align          = named->align;
    }

    // an explicit background beats the stripe
    hint = d_doc_attributes_value_or(bag,
                                     D_DOC_ATTR_BACKGROUND,
                                     "");

    if (hint[0] != '\0')
    {
        color = format.has_fill ? format.fill
                                : d_pdf_color_rgb(1.0,
                                                  1.0,
                                                  1.0);
        d_internal_pdf_doc_hex_color(hint,
                                     &color);
        format.has_fill = 1;
        format.fill     = color;
    }

    hint = d_doc_attributes_value_or(bag,
                                     D_DOC_ATTR_COLOR,
                                     "");

    if (hint[0] != '\0')
    {
        color = format.has_text_color ? format.text_color
                                      : d_pdf_color_rgb(0.0,
                                                        0.0,
                                                        0.0);
        d_internal_pdf_doc_hex_color(hint,
                                     &color);
        format.has_text_color = 1;
        format.text_color     = color;
    }

    // an alignment hint always wins over a style's default
    if (d_doc_attributes_has(bag,
                             D_DOC_ATTR_ALIGN))
    {
        format.has_align = 1;
        format.align     = d_doc_attributes_align(bag,
                                                  format.align);
    }

    return format;
}


//==============================================================================
// 3.  INTERNAL: SLOTS
//==============================================================================

/**
 * @brief The write_line and paragraph slot: one block.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when the canvas could not.
 */
static int32_t
d_internal_pdf_doc_paragraph(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    return d_internal_pdf_doc_flow(
        (struct dj_pdf_canvas_document_renderer*)_context,
        _text,
        _length,
        _attrs);
}

/**
 * @brief The heading slot: the canvas's heading for its level, or a block
 *        when it carries a `style` or a `background`.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _level    the depth.
 * @param[in]     _text     the title.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when the canvas could not.
 */
static int32_t
d_internal_pdf_doc_heading(
    void*                           _context,
    size_t                          _level,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;

    if ( (d_doc_attributes_has(_attrs,
                               D_DOC_ATTR_STYLE)) ||
         (d_doc_attributes_has(_attrs,
                               D_DOC_ATTR_BACKGROUND)) )
    {
        return d_internal_pdf_doc_flow(pdf,
                                       _text,
                                       _length,
                                       _attrs);
    }

    return d_internal_pdf_doc_drew(pdf,
                                   d_pdf_canvas_heading(pdf->canvas,
                                                        _text,
                                                        _length,
                                                        (int)_level));
}

/**
 * @brief The key_value slot: the block "key: value".
 *
 * @param[in,out] _context       the renderer.
 * @param[in]     _key           the label.
 * @param[in]     _key_length    its length.
 * @param[in]     _value         the value.
 * @param[in]     _value_length  its length.
 * @param[in]     _attrs         its hints.
 *
 * @return 1, or 0 when memory could not be had or the canvas could not.
 */
static int32_t
d_internal_pdf_doc_key_value(
    void*                           _context,
    const char*                     _key,
    size_t                          _key_length,
    const char*                     _value,
    size_t                          _value_length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;
    const size_t length = _key_length + 2u + _value_length;
    char*        line   = (char*)malloc(length + 1u);
    int32_t      ok     = 0;

    if (line == NULL)
    {
        return d_internal_pdf_doc_fail(pdf);
    }

    if (_key_length > 0u)
    {
        memcpy(line,
               _key,
               _key_length);
    }

    line[_key_length]      = ':';
    line[_key_length + 1u] = ' ';

    if (_value_length > 0u)
    {
        memcpy(line + _key_length + 2u,
               _value,
               _value_length);
    }

    line[length] = '\0';
    ok           = d_internal_pdf_doc_flow(pdf,
                                           line,
                                           length,
                                           _attrs);
    free(line);

    return ok;
}

/**
 * @brief The rule slot: a 1-point rule in the resolved style's colour.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when the canvas could not.
 */
static int32_t
d_internal_pdf_doc_rule(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;
    const struct dj_pdf_canvas_style style = d_internal_pdf_doc_resolve(pdf,
                                                                        _attrs);

    return d_internal_pdf_doc_drew(pdf,
                                   d_pdf_canvas_rule(pdf->canvas,
                                                     1.0,
                                                     &style.color));
}

/**
 * @brief The vertical_space slot: the space, or 6 points for none.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _amount   the space.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when the canvas could not.
 */
static int32_t
d_internal_pdf_doc_space(
    void*                           _context,
    double                          _amount,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;

    (void)_attrs;

    return d_internal_pdf_doc_drew(pdf,
                                   d_pdf_canvas_vspace(pdf->canvas,
                                                       (_amount > 0.0)
                                                           ? _amount
                                                           : 6.0));
}

/**
 * @brief The page_break slot.
 *
 * @param[in,out] _context  the renderer.
 *
 * @return 1, or 0 when the canvas could not.
 */
static int32_t
d_internal_pdf_doc_page_break(
    void* _context
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;

    return d_internal_pdf_doc_drew(pdf,
                                   d_pdf_canvas_page_break(pdf->canvas));
}

/**
 * @brief The begin_list slot: a level of nesting, numbered from none.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _ordered  non-zero to number its items.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_pdf_doc_begin_list(
    void*                           _context,
    int32_t                         _ordered,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;
    size_t capacity = pdf->depth_capacity;

    (void)_attrs;

    // the two stacks grow together, to one capacity
    if ( (!d_internal_pdf_doc_room(&pdf->ordered,
                                   &capacity,
                                   pdf->depth,
                                   sizeof(*pdf->ordered))) ||
         (!d_internal_pdf_doc_room(&pdf->counters,
                                   &pdf->depth_capacity,
                                   pdf->depth,
                                   sizeof(*pdf->counters))) )
    {
        return d_internal_pdf_doc_fail(pdf);
    }

    pdf->ordered[pdf->depth]  = (_ordered != 0) ? 1 : 0;
    pdf->counters[pdf->depth] = 0u;
    ++pdf->depth;

    return 1;
}

/**
 * @brief The list_item slot: a paragraph, "N. " or "- " before it, indented
 *        18 points a level below the first.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _text     the item.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had or the canvas could not.
 */
static int32_t
d_internal_pdf_doc_list_item(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;
    struct dj_pdf_canvas_style style = d_internal_pdf_doc_resolve(pdf,
                                                                  _attrs);
    char    marker[32];  // filled before it is read: by snprintf
    int     written = 0;
    size_t  length  = 0u;
    char*   line    = NULL;
    int32_t ok      = 0;

    style.indent += (pdf->depth > 0u)
                        ? ((double)(pdf->depth - 1u) *
                           D_INTERNAL_PDF_DOC_LIST_INDENT)
                        : 0.0;

    if ( (pdf->depth > 0u) &&
         (pdf->ordered[pdf->depth - 1u]) )
    {
        ++pdf->counters[pdf->depth - 1u];
        written = snprintf(marker,
                           sizeof(marker),
                           "%lu. ",
                           (unsigned long)pdf->counters[pdf->depth - 1u]);
    }
    else
    {
        written = snprintf(marker,
                           sizeof(marker),
                           "- ");
    }

    length = (size_t)written + _length;
    line   = (char*)malloc(length + 1u);

    if (line == NULL)
    {
        return d_internal_pdf_doc_fail(pdf);
    }

    memcpy(line,
           marker,
           (size_t)written);

    if (_length > 0u)
    {
        memcpy(line + written,
               _text,
               _length);
    }

    line[length] = '\0';
    ok           = d_internal_pdf_doc_drew(pdf,
                                           d_pdf_canvas_paragraph(pdf->canvas,
                                                                  line,
                                                                  length,
                                                                  &style));
    free(line);

    return ok;
}

/**
 * @brief The end_list slot: closes the innermost list, if one is open.
 *
 * @param[in,out] _context  the renderer.
 *
 * @return 1.
 */
static int32_t
d_internal_pdf_doc_end_list(
    void* _context
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;

    if (pdf->depth > 0u)
    {
        --pdf->depth;
    }

    return 1;
}

/**
 * @brief The begin_table slot: drops any table held.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1.
 */
static int32_t
d_internal_pdf_doc_begin_table(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    (void)_attrs;
    d_internal_pdf_doc_clear_table(
        (struct dj_pdf_canvas_document_renderer*)_context);

    return 1;
}

/**
 * @brief Adds an empty row to the held table.
 *
 * @param[in,out] _pdf  the renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_pdf_doc_grid_add(
    struct dj_pdf_canvas_document_renderer* _pdf
)
{
    if (!d_internal_pdf_doc_room(&_pdf->grid,
                                 &_pdf->grid_capacity,
                                 _pdf->grid_count,
                                 sizeof(*_pdf->grid)))
    {
        return 0;
    }

    memset(&_pdf->grid[_pdf->grid_count],
           0,
           sizeof(*_pdf->grid));
    ++_pdf->grid_count;

    return 1;
}

/**
 * @brief The table_column slot: the header joins the table's first row,
 *        made with the first column.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _header   the header.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    the column's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_pdf_doc_table_column(
    void*                           _context,
    const char*                     _header,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;

    if (!pdf->have_header)
    {
        if (!d_internal_pdf_doc_grid_add(pdf))
        {
            return d_internal_pdf_doc_fail(pdf);
        }

        pdf->have_header = 1;
    }

    return d_internal_pdf_doc_row_add(&pdf->grid[0],
                                      _header,
                                      _length,
                                      _attrs) ? 1
                                              : d_internal_pdf_doc_fail(pdf);
}

/**
 * @brief The begin_row slot: empties the row being filled.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1.
 */
static int32_t
d_internal_pdf_doc_begin_row(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    (void)_attrs;
    d_internal_pdf_doc_row_clear(
        &((struct dj_pdf_canvas_document_renderer*)_context)->row);

    return 1;
}

/**
 * @brief The cell slot: the cell, with its hints, on the row being filled.
 *
 * @param[in,out] _context  the renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_pdf_doc_cell(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;

    return d_internal_pdf_doc_row_add(&pdf->row,
                                      _text,
                                      _length,
                                      _attrs) ? 1
                                              : d_internal_pdf_doc_fail(pdf);
}

/**
 * @brief The end_row slot: the row joins the table, and a new one starts.
 *
 * @param[in,out] _context  the renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_pdf_doc_end_row(
    void* _context
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;

    if (!d_internal_pdf_doc_grid_add(pdf))
    {
        return d_internal_pdf_doc_fail(pdf);
    }

    pdf->grid[pdf->grid_count - 1u] = pdf->row;
    memset(&pdf->row,
           0,
           sizeof(pdf->row));

    return 1;
}

/**
 * @brief The end_table slot: the held table, laid out on the canvas whole,
 *        with its header filled and repeated when it has one; then dropped.
 *
 * @param[in,out] _context  the renderer.
 *
 * @return 1, or 0 when memory could not be had or the canvas could not.
 */
static int32_t
d_internal_pdf_doc_end_table(
    void* _context
)
{
    struct dj_pdf_canvas_document_renderer* pdf =
        (struct dj_pdf_canvas_document_renderer*)_context;
    struct dj_pdf_table_options options = d_pdf_table_options_init();
    struct dj_pdf_table_row*    rows    = NULL;
    const char**                texts   = NULL;
    size_t                      total   = 0u;
    size_t                      at      = 0u;
    size_t                      r       = 0u;
    size_t                      c       = 0u;
    int32_t                     ok      = 1;

    // an empty table draws nothing
    if (pdf->grid_count == 0u)
    {
        d_internal_pdf_doc_clear_table(pdf);

        return 1;
    }

    for (r = 0u; r < pdf->grid_count; ++r)
    {
        total += pdf->grid[r].count;
    }

    rows  = (struct dj_pdf_table_row*)malloc(pdf->grid_count *
                                             sizeof(*rows));
    texts = (const char**)malloc(((total > 0u) ? total : 1u) *
                                 sizeof(*texts));

    if ( (rows == NULL) ||
         (texts == NULL) )
    {
        ok = d_internal_pdf_doc_fail(pdf);
    }

    // each row's cells, as one run of pointers into the held text
    for (r = 0u; r < pdf->grid_count; ++r)
    {
        if (!ok)
        {
            break;
        }

        rows[r].cells = texts + at;
        rows[r].count = pdf->grid[r].count;

        for (c = 0u; c < pdf->grid[r].count; ++c)
        {
            texts[at] = pdf->grid[r].cells[c].text;
            ++at;
        }
    }

    if (ok)
    {
        options.has_header    = pdf->have_header;
        options.fill_header   = pdf->have_header;
        options.cells         = d_internal_pdf_doc_cell_format;
        options.cells_context = pdf;
        ok = d_internal_pdf_doc_drew(pdf,
                                     d_pdf_canvas_table(pdf->canvas,
                                                        rows,
                                                        pdf->grid_count,
                                                        &options));
    }

    free(rows);
    free((void*)texts);
    d_internal_pdf_doc_clear_table(pdf);

    return ok;
}


//==============================================================================
// 4.  LIFECYCLE
//==============================================================================

/**
 * @brief Fills a renderer's table, and the renderer's own defaults.
 *
 * @param[in,out] _pdf       the renderer, cleared.
 * @param[out]    _renderer  the table.
 */
static void
d_internal_pdf_doc_table(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_doc_renderer*                 _renderer
)
{
    memset(_renderer,
           0,
           sizeof(*_renderer));

    _pdf->body       = d_pdf_canvas_style_init();
    _pdf->zebra_fill = d_pdf_color_rgb(246.0 / 255.0,
                                       246.0 / 255.0,
                                       248.0 / 255.0);

    _renderer->size           = sizeof(*_renderer);
    _renderer->context        = _pdf;
    _renderer->write_line     = d_internal_pdf_doc_paragraph;
    _renderer->heading        = d_internal_pdf_doc_heading;
    _renderer->paragraph      = d_internal_pdf_doc_paragraph;
    _renderer->key_value      = d_internal_pdf_doc_key_value;
    _renderer->rule           = d_internal_pdf_doc_rule;
    _renderer->vertical_space = d_internal_pdf_doc_space;
    _renderer->page_break     = d_internal_pdf_doc_page_break;
    _renderer->begin_list     = d_internal_pdf_doc_begin_list;
    _renderer->list_item      = d_internal_pdf_doc_list_item;
    _renderer->end_list       = d_internal_pdf_doc_end_list;
    _renderer->begin_table    = d_internal_pdf_doc_begin_table;
    _renderer->table_column   = d_internal_pdf_doc_table_column;
    _renderer->begin_row      = d_internal_pdf_doc_begin_row;
    _renderer->cell           = d_internal_pdf_doc_cell;
    _renderer->end_row        = d_internal_pdf_doc_end_row;
    _renderer->end_table      = d_internal_pdf_doc_end_table;

    return;
}

/*
d_pdf_canvas_document_renderer_init
  The owning DPdfCanvasDocumentRenderer constructor.
*/
int32_t
d_pdf_canvas_document_renderer_init(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_doc_renderer*                 _renderer,
    struct dj_pdf_size                      _page,
    const struct dj_pdf_builtin_options*    _options
)
{
    if ( (_pdf == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    memset(_pdf,
           0,
           sizeof(*_pdf));

    if (!d_pdf_canvas_init_builtin(&_pdf->own_canvas,
                                   _page,
                                   _options))
    {
        return 0;
    }

    _pdf->canvas = &_pdf->own_canvas;
    _pdf->owns   = 1;
    d_internal_pdf_doc_table(_pdf,
                             _renderer);

    return 1;
}

/*
d_pdf_canvas_document_renderer_init_on
  The borrowing DPdfCanvasDocumentRenderer constructor.
*/
int32_t
d_pdf_canvas_document_renderer_init_on(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_doc_renderer*                 _renderer,
    struct dj_pdf_canvas*                   _canvas
)
{
    if ( (_pdf == NULL)       ||
         (_renderer == NULL)  ||
         (_canvas == NULL) )
    {
        return 0;
    }

    memset(_pdf,
           0,
           sizeof(*_pdf));
    _pdf->canvas = _canvas;
    d_internal_pdf_doc_table(_pdf,
                             _renderer);

    return 1;
}

/*
d_pdf_canvas_document_renderer_free
  The table held, the styles, the stacks, then the canvas it owns.
*/
void
d_pdf_canvas_document_renderer_free(
    struct dj_pdf_canvas_document_renderer* _pdf
)
{
    size_t i = 0u;

    if (_pdf == NULL)
    {
        return;
    }

    d_internal_pdf_doc_clear_table(_pdf);
    free(_pdf->grid);
    free(_pdf->row.cells);

    for (i = 0u; i < _pdf->style_count; ++i)
    {
        free(_pdf->styles[i].name);
    }

    free(_pdf->styles);
    free(_pdf->ordered);
    free(_pdf->counters);

    if (_pdf->owns)
    {
        d_pdf_canvas_dispose(&_pdf->own_canvas);
    }

    memset(_pdf,
           0,
           sizeof(*_pdf));

    return;
}

/*
d_pdf_canvas_document_renderer_canvas
  DPdfCanvasDocumentRenderer::canvas.
*/
struct dj_pdf_canvas*
d_pdf_canvas_document_renderer_canvas(
    struct dj_pdf_canvas_document_renderer* _pdf
)
{
    return _pdf->canvas;
}

/*
d_pdf_canvas_document_renderer_failed
  Whether a call has failed.
*/
int32_t
d_pdf_canvas_document_renderer_failed(
    const struct dj_pdf_canvas_document_renderer* _pdf
)
{
    return _pdf->failed;
}


//==============================================================================
// 5.  STYLES AND STRIPES
//==============================================================================

/*
d_pdf_canvas_document_renderer_register_style
  DPdfCanvasDocumentRenderer::register_style: a name already registered takes
the new style.
*/
int32_t
d_pdf_canvas_document_renderer_register_style(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const char*                             _name,
    const struct dj_pdf_canvas_style*       _style
)
{
    size_t i      = 0u;
    size_t length = 0u;
    char*  name   = NULL;

    if ( (_pdf == NULL)   ||
         (_name == NULL)  ||
         (_style == NULL) )
    {
        return 0;
    }

    for (i = 0u; i < _pdf->style_count; ++i)
    {
        if (strcmp(_pdf->styles[i].name,
                   _name) == 0)
        {
            _pdf->styles[i].style = *_style;

            return 1;
        }
    }

    length = strlen(_name);
    name   = (char*)malloc(length + 1u);

    if ( (name == NULL) ||
         (!d_internal_pdf_doc_room(&_pdf->styles,
                                   &_pdf->style_capacity,
                                   _pdf->style_count,
                                   sizeof(*_pdf->styles))) )
    {
        free(name);

        return 0;
    }

    memcpy(name,
           _name,
           length + 1u);
    _pdf->styles[_pdf->style_count].name  = name;
    _pdf->styles[_pdf->style_count].style = *_style;
    ++_pdf->style_count;

    return 1;
}

/*
d_pdf_canvas_document_renderer_set_body_style
  DPdfCanvasDocumentRenderer::set_body_style.
*/
void
d_pdf_canvas_document_renderer_set_body_style(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const struct dj_pdf_canvas_style*       _style
)
{
    _pdf->body = *_style;

    return;
}

/*
d_pdf_canvas_document_renderer_set_zebra
  DPdfCanvasDocumentRenderer::set_zebra.
*/
void
d_pdf_canvas_document_renderer_set_zebra(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_pdf_color                     _fill
)
{
    _pdf->zebra      = 1;
    _pdf->zebra_fill = _fill;

    return;
}

/*
d_pdf_canvas_document_renderer_clear_zebra
  DPdfCanvasDocumentRenderer::clear_zebra.
*/
void
d_pdf_canvas_document_renderer_clear_zebra(
    struct dj_pdf_canvas_document_renderer* _pdf
)
{
    _pdf->zebra = 0;

    return;
}


//==============================================================================
// 6.  OUTPUT
//==============================================================================

/*
d_pdf_canvas_document_renderer_to_bytes
  DPdfCanvasDocumentRenderer::to_bytes.
*/
int32_t
d_pdf_canvas_document_renderer_to_bytes(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_string*                       _out
)
{
    return d_pdf_canvas_to_bytes(_pdf->canvas,
                                 _out);
}

/*
d_pdf_canvas_document_renderer_save
  DPdfCanvasDocumentRenderer::save.
*/
int32_t
d_pdf_canvas_document_renderer_save(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const char*                             _path
)
{
    return d_pdf_canvas_save(_pdf->canvas,
                             _path);
}

/*
d_pdf_canvas_document_renderer_save_to
  DPdfCanvasDocumentRenderer::save_to.
*/
int32_t
d_pdf_canvas_document_renderer_save_to(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_ostream*                      _os
)
{
    return d_pdf_canvas_save_to(_pdf->canvas,
                                _os);
}
