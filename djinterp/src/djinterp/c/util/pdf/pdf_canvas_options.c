/*******************************************************************************
* djinterp [utility]                                        pdf_canvas_options.c
*
* The PDF canvas's styles and table options: DCanvasStyle's and
* DTableOptions' defaults, with DCellFormat's, in C.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/pdf/pdf_canvas_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/pdf/pdf_canvas_options.h"  // corresponding header
// std
#include <stddef.h>  // NULL
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/c/text/text_align.h"  // D_TEXT_ALIGN_LEFT
#include "../../../../../inc/djinterp/c/util/pdf/pdf_primitives.h"  // d_pdf_make_font, d_pdf_color_rgb
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  STYLES AND OPTIONS
//==============================================================================

/*
d_pdf_canvas_style_init
  DPdfCanvas's canvas_style().
*/
struct dj_pdf_canvas_style
d_pdf_canvas_style_init(void)
{
    struct dj_pdf_canvas_style style;  // filled below

    memset(&style,
           0,
           sizeof(style));

    style.font        = d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA,
                                        11.0);
    style.color       = d_pdf_color_rgb(0.0,
                                        0.0,
                                        0.0);
    style.align       = (int32_t)D_TEXT_ALIGN_LEFT;
    style.leading     = 14.0;
    style.indent      = 0.0;
    style.space_after = 6.0;

    return style;
}

/*
d_pdf_canvas_style_for
  DPdfCanvas's canvas_style(font).
*/
struct dj_pdf_canvas_style
d_pdf_canvas_style_for(
    struct dj_pdf_font _font
)
{
    struct dj_pdf_canvas_style style = d_pdf_canvas_style_init();

    style.font        = _font;
    style.leading     = _font.size * 1.3;
    style.space_after = _font.size * 0.5;

    return style;
}

/*
d_pdf_cell_format_init
  DCellFormat().
*/
struct dj_pdf_cell_format
d_pdf_cell_format_init(void)
{
    struct dj_pdf_cell_format format;  // filled below

    memset(&format,
           0,
           sizeof(format));

    format.fill       = d_pdf_color_rgb(1.0,
                                        1.0,
                                        1.0);
    format.text_color = d_pdf_color_rgb(0.0,
                                        0.0,
                                        0.0);
    format.align      = (int32_t)D_TEXT_ALIGN_LEFT;
    format.font       = d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA,
                                        10.0);

    return format;
}

/*
d_pdf_table_options_init
  DTableOptions().
*/
struct dj_pdf_table_options
d_pdf_table_options_init(void)
{
    struct dj_pdf_table_options options;  // filled below

    memset(&options,
           0,
           sizeof(options));

    options.column_widths = NULL;
    options.column_count  = 0u;
    options.padding       = 4.0;
    options.row_height    = 18.0;
    options.body_style    =
        d_pdf_canvas_style_for(d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA,
                                               10.0));
    options.header_style  = d_pdf_canvas_style_for(
        d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA_BOLD,
                        10.0));
    options.grid_color    = d_pdf_color_rgb(0.5,
                                            0.5,
                                            0.5);
    options.grid_width    = 0.5;
    options.has_header    = 1;
    options.fill_header   = 1;
    options.header_fill   = d_pdf_color_rgb(235.0 / 255.0,
                                             235.0 / 255.0,
                                             235.0 / 255.0);
    options.cells         = NULL;
    options.cells_context = NULL;

    return options;
}
