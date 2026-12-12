/*******************************************************************************
* djinterp [utility]                                               pdf_options.c
*
* pdf_options' defaults, setters and conversions, and its applications to a
* template and a document, in the C++'s order.
*
*
* path:      /src/djinterp/c/util/pdf/pdf_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.11
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/pdf/pdf_options.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/text/text_align.h"  // D_TEXT_ALIGN_LEFT
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Tells whether a borrowed string holds text.
 *
 * @param[in] _text  the string, or NULL.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_pdf_options_has(
    const char* _text
)
{
    if (_text == NULL)
    {
        return 0;
    }

    return (_text[0] != '\0') ? 1 : 0;
}

/**
 * @brief Sets the four metadata keys the options have, through a setter,
 *        in the C++'s order: Title, Author, Subject, Creator.
 *
 * @param[in] _options  the options.
 * @param[in] _set      the setter: the target, a key and a value.
 * @param[in] _target   the target.
 *
 * @return 1, or 0 when the setter failed.
 */
static int32_t
d_internal_pdf_options_meta(
    const struct dj_pdf_options* _options,
    int32_t                      (*_set)(void*,
                                         const char*,
                                         const char*),
    void*                        _target
)
{
    const char* const keys[4]   = { "Title", "Author", "Subject", "Creator" };
    const char*       values[4] = { NULL, NULL, NULL, NULL };
    size_t            i         = 0u;

    values[0] = _options->title;
    values[1] = _options->author;
    values[2] = _options->subject;
    values[3] = _options->creator;

    for (i = 0u; i < 4u; ++i)
    {
        if (!d_internal_pdf_options_has(values[i]))
        {
            continue;
        }

        if (!_set(_target,
                  keys[i],
                  values[i]))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Adapts d_pdf_template_metadata to the metadata setter.
 *
 * @param[in,out] _target  the template.
 * @param[in]     _key     the key.
 * @param[in]     _value   the value.
 *
 * @return as d_pdf_template_metadata.
 */
static int32_t
d_internal_pdf_options_template_meta(
    void*       _target,
    const char* _key,
    const char* _value
)
{
    return d_pdf_template_metadata((struct dj_pdf_template*)_target,
                                   _key,
                                   _value);
}

/**
 * @brief Adapts d_pdf_document_set_metadata to the metadata setter.
 *
 * @param[in,out] _target  the document.
 * @param[in]     _key     the key.
 * @param[in]     _value   the value.
 *
 * @return as d_pdf_document_set_metadata.
 */
static int32_t
d_internal_pdf_options_document_meta(
    void*       _target,
    const char* _key,
    const char* _value
)
{
    return d_pdf_document_set_metadata((struct dj_pdf_document*)_target,
                                       _key,
                                       _value);
}


//==============================================================================
// 2.  PRESETS
//==============================================================================

/*
d_pdf_color_of_preset
  pdf_color's six.
*/
struct dj_pdf_color
d_pdf_color_of_preset(
    int32_t _preset
)
{
    switch (_preset)
    {
        case D_PDF_COLOR_PRESET_WHITE:
            return d_pdf_color_rgb(1.0,
                                   1.0,
                                   1.0);

        case D_PDF_COLOR_PRESET_RED:
            return d_pdf_color_rgb(0.8,
                                   0.0,
                                   0.0);

        case D_PDF_COLOR_PRESET_GREEN:
            return d_pdf_color_rgb(0.0,
                                   0.6,
                                   0.0);

        case D_PDF_COLOR_PRESET_BLUE:
            return d_pdf_color_rgb(0.0,
                                   0.0,
                                   0.8);

        case D_PDF_COLOR_PRESET_GRAY:
            return d_pdf_color_rgb(0.5,
                                   0.5,
                                   0.5);

        default:
            return d_pdf_color_rgb(0.0,
                                   0.0,
                                   0.0);
    }
}


//==============================================================================
// 3.  THE OPTIONS
//==============================================================================

/*
d_pdf_options_init
  pdf_options' defaults.
*/
void
d_pdf_options_init(
    struct dj_pdf_options* _options
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->page              = d_pdf_page_size(D_PDF_PAGE_LETTER);
    _options->margin_left       = 54.0;
    _options->margin_right      = 54.0;
    _options->margin_top        = 54.0;
    _options->margin_bottom     = 54.0;
    _options->font_family       = D_PDF_FONT_COURIER;
    _options->align             = D_TEXT_ALIGN_LEFT;
    _options->font_size         = 11.0;
    _options->text_color        = d_pdf_color_of_preset(
                                      D_PDF_COLOR_PRESET_BLACK);
    _options->leading           = 14.0;
    _options->indent_cells      = 0u;
    _options->title             = NULL;
    _options->author            = NULL;
    _options->subject           = NULL;
    _options->creator           = NULL;
    _options->compression       = D_PDF_COMPRESSION_BY_DEFAULT;
    _options->compression_level = 0;

    return;
}

/*
d_pdf_options_set_page
  page_of_preset.
*/
void
d_pdf_options_set_page(
    struct dj_pdf_options* _options,
    int32_t                _preset
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->page = d_pdf_page_size(_preset);

    return;
}

/*
d_pdf_options_set_margins_all
  The four sides alike.
*/
void
d_pdf_options_set_margins_all(
    struct dj_pdf_options* _options,
    double                 _all
)
{
    d_pdf_options_set_margins(_options,
                              _all,
                              _all,
                              _all,
                              _all);

    return;
}

/*
d_pdf_options_set_margins
  Each side.
*/
void
d_pdf_options_set_margins(
    struct dj_pdf_options* _options,
    double                 _left,
    double                 _right,
    double                 _top,
    double                 _bottom
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->margin_left   = _left;
    _options->margin_right  = _right;
    _options->margin_top    = _top;
    _options->margin_bottom = _bottom;

    return;
}

/*
d_pdf_options_set_font
  The face and the size.
*/
void
d_pdf_options_set_font(
    struct dj_pdf_options* _options,
    int32_t                _family,
    double                 _size
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->font_family = _family;
    _options->font_size   = _size;

    return;
}

/*
d_pdf_options_set_color
  color_of_preset.
*/
void
d_pdf_options_set_color(
    struct dj_pdf_options* _options,
    int32_t                _preset
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->text_color = d_pdf_color_of_preset(_preset);

    return;
}

/*
d_pdf_options_set_compression
  Kept as given.
*/
void
d_pdf_options_set_compression(
    struct dj_pdf_options* _options,
    int32_t                _compression
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->compression = _compression;

    return;
}

/*
d_pdf_options_set_compression_level
  Kept as given.
*/
void
d_pdf_options_set_compression_level(
    struct dj_pdf_options* _options,
    int32_t                _level
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->compression_level = _level;

    return;
}


//==============================================================================
// 4.  WHAT THEY GIVE
//==============================================================================

/*
d_pdf_options_font
  pdf_font(family, size).
*/
struct dj_pdf_font
d_pdf_options_font(
    const struct dj_pdf_options* _options
)
{
    struct dj_pdf_font font = d_pdf_font_init();

    font.family = _options->font_family;
    font.size   = _options->font_size;

    return font;
}

/*
d_pdf_options_to_canvas_style
  canvas_style(font) with colour, alignment and leading set.
*/
struct dj_pdf_canvas_style
d_pdf_options_to_canvas_style(
    const struct dj_pdf_options* _options
)
{
    struct dj_pdf_canvas_style style =
        d_pdf_canvas_style_for(d_pdf_options_font(_options));

    style.color   = _options->text_color;
    style.align   = _options->align;
    style.leading = _options->leading;

    return style;
}

/*
d_pdf_options_to_text_options
  Every field set from the options.
*/
struct dj_pdf_text_options
d_pdf_options_to_text_options(
    const struct dj_pdf_options* _options
)
{
    struct dj_pdf_text_options text;  // filled below, every field

    text.font     = d_pdf_options_font(_options);
    text.color    = _options->text_color;
    text.align    = _options->align;
    text.reserved = 0;
    text.leading  = _options->leading;

    return text;
}


//==============================================================================
// 5.  APPLYING
//==============================================================================

/*
d_pdf_options_apply_to_template
  The page, the margins, the body, the metadata, the compression.
*/
int32_t
d_pdf_options_apply_to_template(
    const struct dj_pdf_options* _options,
    struct dj_pdf_template*      _template
)
{
    struct dj_pdf_canvas_style body = d_pdf_canvas_style_init();

    if ( (_options == NULL) ||
         (_template == NULL) )
    {
        return 0;
    }

    body = d_pdf_options_to_canvas_style(_options);
    d_pdf_template_set_page(_template,
                            _options->page);
    d_pdf_template_set_margins(_template,
                               _options->margin_left,
                               _options->margin_right,
                               _options->margin_top,
                               _options->margin_bottom);
    d_pdf_template_body_style(_template,
                              &body);

    if (!d_internal_pdf_options_meta(_options,
                                     d_internal_pdf_options_template_meta,
                                     _template))
    {
        return 0;
    }

    if (_options->compression != D_PDF_COMPRESSION_BY_DEFAULT)
    {
        d_pdf_template_set_compression(_template,
                                       _options->compression);
    }

    if (_options->compression_level != 0)
    {
        d_pdf_template_set_compression_level(_template,
                                             _options->compression_level);
    }

    return 1;
}

/*
d_pdf_options_apply_to_document
  The metadata, then the compression and its level where chosen; a backend
that cannot take them keeps its own, and a level it refuses changes nothing,
as in the C++.
*/
int32_t
d_pdf_options_apply_to_document(
    const struct dj_pdf_options* _options,
    struct dj_pdf_document*      _document
)
{
    if ( (_options == NULL) ||
         (_document == NULL) )
    {
        return 0;
    }

    if (!d_internal_pdf_options_meta(_options,
                                     d_internal_pdf_options_document_meta,
                                     _document))
    {
        return 0;
    }

    if (_options->compression != D_PDF_COMPRESSION_BY_DEFAULT)
    {
        (void)d_pdf_document_set_compression(_document,
                                             _options->compression);
    }

    if (_options->compression_level != 0)
    {
        (void)d_pdf_document_set_compression_level(
            _document,
            _options->compression_level);
    }

    return 1;
}

/*
d_pdf_make_template
  A template on Letter, then the options applied.
*/
int32_t
d_pdf_make_template(
    const struct dj_pdf_options* _options,
    struct dj_pdf_template*      _template
)
{
    if (_template == NULL)
    {
        return 0;
    }

    d_pdf_template_init(_template,
                        d_pdf_page_size(D_PDF_PAGE_LETTER));

    return d_pdf_options_apply_to_template(_options,
                                           _template);
}
