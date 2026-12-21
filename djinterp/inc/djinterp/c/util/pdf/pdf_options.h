/*******************************************************************************
* djinterp [utility]                                               pdf_options.h
*
* One description of how a PDF should look: the page and its margins, the
* body text's face, size, colour, alignment and leading, the document's
* metadata, and how its streams are compressed; applied to a template or a
* document.
*   This is the C++ pdf_options (cpp/util/pdf/pdf_options.hpp) in C, and a
* suite holds the two to one template, and one file, for the same options.
* Its fields are plain values, so a parser or a config file can fill them;
* its strings are borrowed, NULL or "" meaning none.
*   APPLIED TO A TEMPLATE, it sets the page, the margins, the body's style,
* the metadata it has (Title, Author, Subject, Creator) and the compression
* it chose. APPLIED TO A DOCUMENT, it sets the metadata and the compression,
* through the facade's d_pdf_document_set_compression and _level.
*   The presets are the C++'s: pages as d_pdf_page_size's (Letter, Legal,
* Tabloid, A3, A4, A5) and six colours.
*
* HOW TO USE
* ----------
*   Start a struct dj_pdf_options with d_pdf_options_init, change what you
* care about directly or with the d_pdf_options_set_ functions, and apply it
* with d_pdf_options_apply_to_template, or make a template of it with
* d_pdf_make_template.
*
* OPTIONS
* -------
*   Every field, at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS and D_CFG_PDF_COMPRESS_LEVEL (cfg_pdf.h), through the
* writer, when the options leave the compression to them.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRESETS
    -------
    1.  dj_pdf_color_preset
    2.  d_pdf_color_of_preset
2.  THE OPTIONS
    -----------
    1.  dj_pdf_text_options
    2.  dj_pdf_options
    3.  d_pdf_options_init
    4.  d_pdf_options_set_page
    5.  d_pdf_options_set_margins_all
    6.  d_pdf_options_set_margins
    7.  d_pdf_options_set_font
    8.  d_pdf_options_set_color
    9.  d_pdf_options_set_compression
    10. d_pdf_options_set_compression_level
3.  WHAT THEY GIVE
    --------------
    1.  d_pdf_options_font
    2.  d_pdf_options_to_canvas_style
    3.  d_pdf_options_to_text_options
4.  APPLYING
    --------
    1.  d_pdf_options_apply_to_template
    2.  d_pdf_options_apply_to_document
    3.  d_pdf_make_template
*/

#ifndef DJINTERP_C_UTIL_PDF_OPTIONS_H
#define DJINTERP_C_UTIL_PDF_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "./pdf_builtin_writer.h"  // D_PDF_COMPRESSION_BY_DEFAULT
#include "./pdf_canvas.h"          // dj_pdf_canvas_style
#include "./pdf_document.h"        // dj_pdf_document
#include "./pdf_primitives.h"      // dj_pdf_size, dj_pdf_font, dj_pdf_color
#include "./pdf_template.h"        // dj_pdf_template
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PRESETS
//==============================================================================

// 1.1    dj_pdf_color_preset
//------------------------------------------------------------------------------
// dj_pdf_color_preset
//   enum: pdf_color_preset: six device colours, as pdf_color's.
enum dj_pdf_color_preset
{
    D_PDF_COLOR_PRESET_BLACK = 0,
    D_PDF_COLOR_PRESET_WHITE = 1,
    D_PDF_COLOR_PRESET_RED   = 2,
    D_PDF_COLOR_PRESET_GREEN = 3,
    D_PDF_COLOR_PRESET_BLUE  = 4,
    D_PDF_COLOR_PRESET_GRAY  = 5,
    D_PDF_COLOR_PRESET_COUNT = 6
};

// 1.2    d_pdf_color_of_preset
//------------------------------------------------------------------------------
/**
 * @brief color_of_preset: a preset's colour: black (0, 0, 0), white
 *        (1, 1, 1), red (0.8, 0, 0), green (0, 0.6, 0), blue (0, 0, 0.8),
 *        gray (0.5, 0.5, 0.5); black for a value out of range; it cannot
 *        fail.
 *
 * @param[in] _preset  an enum dj_pdf_color_preset.
 *
 * @return the colour.
 */
struct dj_pdf_color
d_pdf_color_of_preset(
    int32_t _preset
);


//==============================================================================
// 2.  THE OPTIONS
//==============================================================================

// 2.1    dj_pdf_text_options
//------------------------------------------------------------------------------
// dj_pdf_text_options
//   struct: DPdfTextOptions: a text's face and size, colour, alignment (an
// enum dj_text_align) and leading in points; the C text call takes the
// first two.
struct dj_pdf_text_options
{
    struct dj_pdf_font  font;
    struct dj_pdf_color color;
    int32_t             align;
    int32_t             reserved;  // pad; must be 0
    double              leading;
};

// 2.2    dj_pdf_options
//------------------------------------------------------------------------------
// dj_pdf_options
//   struct: pdf_options: the page; the margins in points; the body's face
// (an enum dj_pdf_base_font) and size; its colour; its alignment (an enum
// dj_text_align); its leading; a left indent in character cells, which
// nothing here reads, as in the C++; the metadata, borrowed, NULL or ""
// for none; and the compression (an enum dj_pdf_compression) and its level,
// 0 for the knob's.
struct dj_pdf_options
{
    struct dj_pdf_size  page;
    double              margin_left;
    double              margin_right;
    double              margin_top;
    double              margin_bottom;
    int32_t             font_family;
    int32_t             align;
    double              font_size;
    struct dj_pdf_color text_color;
    double              leading;
    size_t              indent_cells;
    const char*         title;
    const char*         author;
    const char*         subject;
    const char*         creator;
    int32_t             compression;
    int32_t             compression_level;
};

// 2.3    d_pdf_options_init
//------------------------------------------------------------------------------
/**
 * @brief pdf_options: Letter, margins of 54 points, Courier at 11 points,
 *        black, at the left, a leading of 14, no indent, no metadata, the
 *        build's compression; it cannot fail.
 *
 * @param[out] _options  the options.
 */
void
d_pdf_options_init(
    struct dj_pdf_options* _options
);

// 2.4    d_pdf_options_set_page
//------------------------------------------------------------------------------
/**
 * @brief set_page: the page of a preset, as d_pdf_page_size gives it; it
 *        cannot fail.
 *
 * @param[in,out] _options  the options, or NULL.
 * @param[in]     _preset   a D_PDF_PAGE_ preset.
 */
void
d_pdf_options_set_page(
    struct dj_pdf_options* _options,
    int32_t                _preset
);

// 2.5    d_pdf_options_set_margins_all
//------------------------------------------------------------------------------
/**
 * @brief set_margins: one margin for all four sides; it cannot fail.
 *
 * @param[in,out] _options  the options, or NULL.
 * @param[in]     _all      points.
 */
void
d_pdf_options_set_margins_all(
    struct dj_pdf_options* _options,
    double                 _all
);

// 2.6    d_pdf_options_set_margins
//------------------------------------------------------------------------------
/**
 * @brief set_margins: each side's margin; it cannot fail.
 *
 * @param[in,out] _options  the options, or NULL.
 * @param[in]     _left     points.
 * @param[in]     _right    points.
 * @param[in]     _top      points.
 * @param[in]     _bottom   points.
 */
void
d_pdf_options_set_margins(
    struct dj_pdf_options* _options,
    double                 _left,
    double                 _right,
    double                 _top,
    double                 _bottom
);

// 2.7    d_pdf_options_set_font
//------------------------------------------------------------------------------
/**
 * @brief set_font: the body's face and size; it cannot fail.
 *
 * @param[in,out] _options  the options, or NULL.
 * @param[in]     _family   an enum dj_pdf_base_font.
 * @param[in]     _size     points.
 */
void
d_pdf_options_set_font(
    struct dj_pdf_options* _options,
    int32_t                _family,
    double                 _size
);

// 2.8    d_pdf_options_set_color
//------------------------------------------------------------------------------
/**
 * @brief set_color: the body's colour, of a preset; it cannot fail.
 *
 * @param[in,out] _options  the options, or NULL.
 * @param[in]     _preset   an enum dj_pdf_color_preset.
 */
void
d_pdf_options_set_color(
    struct dj_pdf_options* _options,
    int32_t                _preset
);

// 2.9    d_pdf_options_set_compression
//------------------------------------------------------------------------------
/**
 * @brief set_compression: how the streams are written; it cannot fail.
 *
 * @param[in,out] _options      the options, or NULL.
 * @param[in]     _compression  an enum dj_pdf_compression.
 */
void
d_pdf_options_set_compression(
    struct dj_pdf_options* _options,
    int32_t                _compression
);

// 2.10   d_pdf_options_set_compression_level
//------------------------------------------------------------------------------
/**
 * @brief set_compression_level: Flate's level, 1 to 9, or 0 for the
 *        knob's; it cannot fail.
 *
 * @param[in,out] _options  the options, or NULL.
 * @param[in]     _level    the level.
 */
void
d_pdf_options_set_compression_level(
    struct dj_pdf_options* _options,
    int32_t                _level
);


//==============================================================================
// 3.  WHAT THEY GIVE
//==============================================================================

// 3.1    d_pdf_options_font
//------------------------------------------------------------------------------
/**
 * @brief font: the body's face and size; it cannot fail.
 *
 * @param[in] _options  the options.
 *
 * @return the font.
 */
struct dj_pdf_font
d_pdf_options_font(
    const struct dj_pdf_options* _options
);

// 3.2    d_pdf_options_to_canvas_style
//------------------------------------------------------------------------------
/**
 * @brief to_canvas_style: the body's style: the face's, as
 *        d_pdf_canvas_style_for gives it, with the options' colour,
 *        alignment and leading; it cannot fail.
 *
 * @param[in] _options  the options.
 *
 * @return the style.
 */
struct dj_pdf_canvas_style
d_pdf_options_to_canvas_style(
    const struct dj_pdf_options* _options
);

// 3.3    d_pdf_options_to_text_options
//------------------------------------------------------------------------------
/**
 * @brief to_text_options: the body's face, colour, alignment and leading,
 *        for drawing text at points; it cannot fail.
 *
 * @param[in] _options  the options.
 *
 * @return the text options.
 */
struct dj_pdf_text_options
d_pdf_options_to_text_options(
    const struct dj_pdf_options* _options
);


//==============================================================================
// 4.  APPLYING
//==============================================================================

// 4.1    d_pdf_options_apply_to_template
//------------------------------------------------------------------------------
/**
 * @brief apply_to: sets a template's page, margins and body style, the
 *        metadata the options have, and the compression and level they
 *        chose.
 *
 * @param[in]     _options   the options.
 * @param[in,out] _template  the template.
 *
 * @return 1, or 0 when a pointer is null or memory could not be had.
 */
int32_t
d_pdf_options_apply_to_template(
    const struct dj_pdf_options* _options,
    struct dj_pdf_template*      _template
);

// 4.2    d_pdf_options_apply_to_document
//------------------------------------------------------------------------------
/**
 * @brief apply_to: sets the metadata the options have on a document, which
 *        opens it, then the compression and the level they chose; a backend
 *        that cannot take those keeps its own, and a level it refuses
 *        changes nothing, as in the C++.
 *
 * @param[in]     _options   the options.
 * @param[in,out] _document  the document.
 *
 * @return 1, or 0 when a pointer is null or the document refused a key.
 */
int32_t
d_pdf_options_apply_to_document(
    const struct dj_pdf_options* _options,
    struct dj_pdf_document*      _document
);

// 4.3    d_pdf_make_template
//------------------------------------------------------------------------------
/**
 * @brief make_template: a template, empty, with the options applied.
 *
 * @param[in]  _options   the options.
 * @param[out] _template  the template, to free with d_pdf_template_free.
 *
 * @return as d_pdf_options_apply_to_template; on failure the template is
 *         still to be freed.
 */
int32_t
d_pdf_make_template(
    const struct dj_pdf_options* _options,
    struct dj_pdf_template*      _template
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_OPTIONS_H
