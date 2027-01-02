/*******************************************************************************
* djinterp [utility]                                              pdf_template.c
*
* pdf_template over the canvas's document renderer: a render makes or
* borrows the canvas, configures it as configure_ does (margins on a canvas
* it made, then metadata, the compression and its level, the body and the
* styles, in key order), and renders the template's elements through it.
* Styles and metadata are sorted arrays, as the C++'s maps are sorted.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/pdf/pdf_template.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.28
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/pdf/pdf_template.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memmove, memset, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/pdf/pdf_builtin_writer.h"  // dj_pdf_builtin_options
#include "../../../../../inc/djinterp/c/util/pdf/pdf_canvas_document_renderer.h"  // dj_pdf_canvas_document_renderer
#include "../../../../../inc/djinterp/c/util/pdf/pdf_document.h"  // d_pdf_document_set_compression
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Copies a string that is never NULL after: NULL copies as empty.
 *
 * @param[in]  _text  the string, or NULL.
 * @param[out] _copy  the copy.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_pdf_template_copy(
    const char* _text,
    char**      _copy
)
{
    size_t length = 0u;

    if (_text != NULL)
    {
        length = strlen(_text);
    }

    *_copy = (char*)malloc(length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    if (length > 0u)
    {
        memcpy(*_copy,
               _text,
               length);
    }

    (*_copy)[length] = '\0';

    return 1;
}

/**
 * @brief Makes room for one more entry in a sorted array.
 *
 * @param[in,out] _array     the array's address, a pointer moved by memcpy.
 * @param[in,out] _capacity  its room.
 * @param[in]     _count     its entries.
 * @param[in]     _size      an entry's size.
 *
 * @return 1, or 0 when memory could not be had, in which case the array is
 *         as it was.
 */
static int32_t
d_internal_pdf_template_room(
    void*   _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    void*  items    = NULL;
    void*  grown    = NULL;
    size_t capacity = 0u;

    if (_count < *_capacity)
    {
        return 1;
    }

    memcpy(&items,
           _array,
           sizeof(items));
    capacity = (*_capacity == 0u) ? 4u
                                  : (*_capacity * 2u);
    grown    = realloc(items,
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
 * @brief configure_: margins on a canvas the template made, then the
 *        metadata, the compression and its level through the canvas's
 *        document, the body and the styles, in key order. A backend that
 *        cannot take the compression keeps its own, as the C++'s base
 *        backend does, and a level it refuses changes nothing.
 *
 * @param[in]     _template  the template.
 * @param[in,out] _pdf       the renderer.
 * @param[in]     _owned     whether the template made the canvas.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_pdf_template_configure(
    const struct dj_pdf_template*           _template,
    struct dj_pdf_canvas_document_renderer* _pdf,
    int32_t                                 _owned
)
{
    struct dj_pdf_canvas* canvas = d_pdf_canvas_document_renderer_canvas(_pdf);
    size_t                i      = 0u;

    if ( (_owned) &&
         (_template->have_margins) )
    {
        d_pdf_canvas_set_margins(canvas,
                                 _template->margin_left,
                                 _template->margin_right,
                                 _template->margin_top,
                                 _template->margin_bottom);
    }

    for (i = 0u; i < _template->meta_count; ++i)
    {
        if (!d_pdf_canvas_set_metadata(canvas,
                                       _template->meta[i].key,
                                       _template->meta[i].value))
        {
            return 0;
        }
    }

    if (_template->compression != D_PDF_COMPRESSION_BY_DEFAULT)
    {
        (void)d_pdf_document_set_compression(d_pdf_canvas_document(canvas),
                                             _template->compression);
    }

    if (_template->compression_level != 0)
    {
        (void)d_pdf_document_set_compression_level(
            d_pdf_canvas_document(canvas),
            _template->compression_level);
    }

    if (_template->have_body)
    {
        d_pdf_canvas_document_renderer_set_body_style(_pdf,
                                                      &_template->body);
    }

    for (i = 0u; i < _template->style_count; ++i)
    {
        if (!d_pdf_canvas_document_renderer_register_style(
                _pdf,
                _template->styles[i].name,
                &_template->styles[i].style))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Renders the template on a canvas it makes, configured, leaving the
 *        renderer for the caller to take the output from and free.
 *
 * @param[in]  _template  the template.
 * @param[in]  _context   the bindings, or NULL.
 * @param[out] _pdf       the renderer.
 * @param[out] _renderer  its slot table.
 *
 * @return 1, or 0 when the renderer could not be made, memory could not be
 *         had or the render failed; the renderer is to be freed either way
 *         once made.
 */
static int32_t
d_internal_pdf_template_run(
    const struct dj_pdf_template*           _template,
    const struct dj_doc_template_context*   _context,
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_doc_renderer*                 _renderer
)
{
    struct dj_pdf_builtin_options options = d_pdf_builtin_options_init();

    if (!d_pdf_canvas_document_renderer_init(_pdf,
                                             _renderer,
                                             _template->page,
                                             &options))
    {
        return 0;
    }

    if (!d_internal_pdf_template_configure(_template,
                                           _pdf,
                                           1))
    {
        return 0;
    }

    return d_doc_render_template(&_template->base,
                                 _context,
                                 _renderer);
}


//==============================================================================
// 2.  BUILDING
//==============================================================================

/*
d_pdf_template_init
  pdf_template's defaults.
*/
void
d_pdf_template_init(
    struct dj_pdf_template* _template,
    struct dj_pdf_size      _page
)
{
    if (_template == NULL)
    {
        return;
    }

    memset(_template,
           0,
           sizeof(*_template));
    d_doc_template_init(&_template->base);
    _template->page          = _page;
    _template->margin_left   = 54.0;
    _template->margin_right  = 54.0;
    _template->margin_top    = 54.0;
    _template->margin_bottom = 54.0;
    _template->body          = d_pdf_canvas_style_init();
    _template->compression   = D_PDF_COMPRESSION_BY_DEFAULT;

    return;
}

/*
d_pdf_template_free
  The base, the styles' names, the metadata.
*/
void
d_pdf_template_free(
    struct dj_pdf_template* _template
)
{
    size_t i = 0u;

    if (_template == NULL)
    {
        return;
    }

    d_doc_template_free(&_template->base);

    for (i = 0u; i < _template->style_count; ++i)
    {
        free(_template->styles[i].name);
    }

    for (i = 0u; i < _template->meta_count; ++i)
    {
        free(_template->meta[i].key);
        free(_template->meta[i].value);
    }

    free(_template->styles);
    free(_template->meta);
    memset(_template,
           0,
           sizeof(*_template));

    return;
}

/*
d_pdf_template_elements
  The base's elements.
*/
struct dj_doc_elements*
d_pdf_template_elements(
    struct dj_pdf_template* _template
)
{
    if (_template == NULL)
    {
        return NULL;
    }

    return d_doc_template_elements(&_template->base);
}

/*
d_pdf_template_base
  The embedded template.
*/
struct dj_doc_template*
d_pdf_template_base(
    struct dj_pdf_template* _template
)
{
    if (_template == NULL)
    {
        return NULL;
    }

    return &_template->base;
}

/*
d_pdf_template_set_page
  The page.
*/
void
d_pdf_template_set_page(
    struct dj_pdf_template* _template,
    struct dj_pdf_size      _page
)
{
    if (_template == NULL)
    {
        return;
    }

    _template->page = _page;

    return;
}

/*
d_pdf_template_set_margins
  The margins, marked set.
*/
void
d_pdf_template_set_margins(
    struct dj_pdf_template* _template,
    double                  _left,
    double                  _right,
    double                  _top,
    double                  _bottom
)
{
    if (_template == NULL)
    {
        return;
    }

    _template->margin_left   = _left;
    _template->margin_right  = _right;
    _template->margin_top    = _top;
    _template->margin_bottom = _bottom;
    _template->have_margins  = 1;

    return;
}

/*
d_pdf_template_style
  A name found is replaced in place; a new one goes where the order puts
it.
*/
int32_t
d_pdf_template_style(
    struct dj_pdf_template*           _template,
    const char*                       _name,
    const struct dj_pdf_canvas_style* _style
)
{
    const char* name = (_name != NULL) ? _name : "";
    char*       copy = NULL;
    size_t      at   = 0u;
    int         cmp  = 1;

    if ( (_template == NULL) ||
         (_style == NULL) )
    {
        return 0;
    }

    while (at < _template->style_count)
    {
        cmp = strcmp(_template->styles[at].name,
                     name);

        if (cmp >= 0)
        {
            break;
        }

        ++at;
    }

    if ( (at < _template->style_count) &&
         (cmp == 0) )
    {
        _template->styles[at].style = *_style;

        return 1;
    }

    if ( (!d_internal_pdf_template_room(&_template->styles,
                                        &_template->style_capacity,
                                        _template->style_count,
                                        sizeof(*_template->styles))) ||
         (!d_internal_pdf_template_copy(name,
                                        &copy)) )
    {
        return 0;
    }

    memmove(&_template->styles[at + 1u],
            &_template->styles[at],
            (_template->style_count - at) * sizeof(*_template->styles));
    _template->styles[at].name  = copy;
    _template->styles[at].style = *_style;
    ++_template->style_count;

    return 1;
}

/*
d_pdf_template_body_style
  The body, marked set.
*/
void
d_pdf_template_body_style(
    struct dj_pdf_template*           _template,
    const struct dj_pdf_canvas_style* _style
)
{
    if ( (_template == NULL) ||
         (_style == NULL) )
    {
        return;
    }

    _template->body      = *_style;
    _template->have_body = 1;

    return;
}

/*
d_pdf_template_metadata
  As d_pdf_template_style, by key.
*/
int32_t
d_pdf_template_metadata(
    struct dj_pdf_template* _template,
    const char*             _key,
    const char*             _value
)
{
    const char* key   = (_key != NULL) ? _key : "";
    char*       kcopy = NULL;
    char*       vcopy = NULL;
    size_t      at    = 0u;
    int         cmp   = 1;

    if (_template == NULL)
    {
        return 0;
    }

    while (at < _template->meta_count)
    {
        cmp = strcmp(_template->meta[at].key,
                     key);

        if (cmp >= 0)
        {
            break;
        }

        ++at;
    }

    if (!d_internal_pdf_template_copy(_value,
                                      &vcopy))
    {
        return 0;
    }

    if ( (at < _template->meta_count) &&
         (cmp == 0) )
    {
        free(_template->meta[at].value);
        _template->meta[at].value = vcopy;

        return 1;
    }

    if ( (!d_internal_pdf_template_room(&_template->meta,
                                        &_template->meta_capacity,
                                        _template->meta_count,
                                        sizeof(*_template->meta))) ||
         (!d_internal_pdf_template_copy(key,
                                        &kcopy)) )
    {
        free(vcopy);

        return 0;
    }

    memmove(&_template->meta[at + 1u],
            &_template->meta[at],
            (_template->meta_count - at) * sizeof(*_template->meta));
    _template->meta[at].key   = kcopy;
    _template->meta[at].value = vcopy;
    ++_template->meta_count;

    return 1;
}

/*
d_pdf_template_set_compression
  Kept as given.
*/
void
d_pdf_template_set_compression(
    struct dj_pdf_template* _template,
    int32_t                 _compression
)
{
    if (_template == NULL)
    {
        return;
    }

    _template->compression = _compression;

    return;
}

/*
d_pdf_template_set_compression_level
  Kept as given.
*/
void
d_pdf_template_set_compression_level(
    struct dj_pdf_template* _template,
    int32_t                 _level
)
{
    if (_template == NULL)
    {
        return;
    }

    _template->compression_level = _level;

    return;
}


//==============================================================================
// 3.  RENDERING
//==============================================================================

/*
d_pdf_template_render_pdf
  Rendered, then the bytes taken.
*/
int32_t
d_pdf_template_render_pdf(
    const struct dj_pdf_template*         _template,
    const struct dj_doc_template_context* _context,
    struct dj_string*                     _out
)
{
    struct dj_pdf_canvas_document_renderer pdf;  // filled before it is read
    // filled before it is read: by the init
    struct dj_doc_renderer                 renderer;
    int32_t                                done     = 0;

    if ( (_template == NULL) ||
         (_out == NULL) )
    {
        return 0;
    }

    done = d_internal_pdf_template_run(_template,
                                       _context,
                                       &pdf,
                                       &renderer);

    if (done)
    {
        done = d_pdf_canvas_document_renderer_to_bytes(&pdf,
                                                       _out);
    }

    d_pdf_canvas_document_renderer_free(&pdf);

    return done;
}

/*
d_pdf_template_save_pdf
  Rendered, then saved.
*/
int32_t
d_pdf_template_save_pdf(
    const struct dj_pdf_template*         _template,
    const char*                           _path,
    const struct dj_doc_template_context* _context
)
{
    struct dj_pdf_canvas_document_renderer pdf;  // filled before it is read
    // filled before it is read: by the init
    struct dj_doc_renderer                 renderer;
    int32_t                                done     = 0;

    if ( (_template == NULL) ||
         (_path == NULL) )
    {
        return 0;
    }

    done = d_internal_pdf_template_run(_template,
                                       _context,
                                       &pdf,
                                       &renderer);

    if (done)
    {
        done = d_pdf_canvas_document_renderer_save(&pdf,
                                                   _path);
    }

    d_pdf_canvas_document_renderer_free(&pdf);

    return done;
}

/*
d_pdf_template_render_into
  The caller's canvas keeps its margins; its document takes the template's
compression where its backend can.
*/
int32_t
d_pdf_template_render_into(
    const struct dj_pdf_template*         _template,
    struct dj_pdf_canvas*                 _canvas,
    const struct dj_doc_template_context* _context
)
{
    struct dj_pdf_canvas_document_renderer pdf;  // filled before it is read
    // filled before it is read: by the init
    struct dj_doc_renderer                 renderer;
    int32_t                                done     = 0;

    if ( (_template == NULL) ||
         (_canvas == NULL) )
    {
        return 0;
    }

    done = d_pdf_canvas_document_renderer_init_on(&pdf,
                                                  &renderer,
                                                  _canvas);

    if (done)
    {
        done = d_internal_pdf_template_configure(_template,
                                                 &pdf,
                                                 0);
    }

    if (done)
    {
        done = d_doc_render_template(&_template->base,
                                     _context,
                                     &renderer);
    }

    d_pdf_canvas_document_renderer_free(&pdf);

    return done;
}
