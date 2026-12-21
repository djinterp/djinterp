/*******************************************************************************
* djinterp [utility]                                          document_dialect.c
*
* The dialects: make_document_dialect's choice of renderer, and what each
* call does with whichever the dialect holds.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_dialect.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_dialect.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memset
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


/*
d_doc_dialect_init
  make_document_dialect: Markdown's, XML's and HTML's renderers, none for
PDF, TeX and wiki, and the plain renderer for text and for a value outside
the catalogue.
*/
int32_t
d_doc_dialect_init(
    struct dj_doc_dialect* _dialect,
    int32_t                _format
)
{
    if (_dialect == NULL)
    {
        return 0;
    }

    memset(_dialect,
           0,
           sizeof(*_dialect));
    _dialect->format = d_doc_format_is_valid(_format)
                           ? _format
                           : (int32_t)D_DOC_FORMAT_TEXT;

    switch (_dialect->format)
    {
        case D_DOC_FORMAT_MARKDOWN:
            _dialect->valid =
                d_doc_markdown_renderer_init(&_dialect->as.markdown,
                                             &_dialect->renderer);
            break;

        case D_DOC_FORMAT_XML:
            _dialect->valid =
                d_doc_markup_renderer_init(&_dialect->as.markup,
                                           &_dialect->renderer,
                                           (int32_t)D_DOC_MARKUP_ESCAPE_XML);
            break;

        case D_DOC_FORMAT_HTML:
            _dialect->valid =
                d_doc_markup_renderer_init(&_dialect->as.markup,
                                           &_dialect->renderer,
                                           (int32_t)D_DOC_MARKUP_ESCAPE_HTML);
            break;

        case D_DOC_FORMAT_TEXT:
            _dialect->valid = d_doc_plain_renderer_init(&_dialect->as.plain,
                                                        &_dialect->renderer);
            break;

        default:
            // as the C++'s dialect not served, which is text's
            _dialect->valid  = 0;
            _dialect->format = (int32_t)D_DOC_FORMAT_TEXT;
            break;
    }

    return _dialect->valid;
}

/*
d_doc_dialect_free
  The renderer the format names; then nothing is held.
*/
void
d_doc_dialect_free(
    struct dj_doc_dialect* _dialect
)
{
    if ( (_dialect == NULL) ||
         (!_dialect->valid) )
    {
        return;
    }

    switch (_dialect->format)
    {
        case D_DOC_FORMAT_MARKDOWN:
            d_doc_markdown_renderer_free(&_dialect->as.markdown);
            break;

        case D_DOC_FORMAT_XML:
        case D_DOC_FORMAT_HTML:
            d_doc_markup_renderer_free(&_dialect->as.markup);
            break;

        default:
            d_doc_plain_renderer_free(&_dialect->as.plain);
            break;
    }

    _dialect->valid = 0;

    return;
}

/*
d_doc_dialect_valid
  DDocumentDialect::valid.
*/
int32_t
d_doc_dialect_valid(
    const struct dj_doc_dialect* _dialect
)
{
    return _dialect->valid;
}

/*
d_doc_dialect_format
  DDocumentDialect::format.
*/
int32_t
d_doc_dialect_format(
    const struct dj_doc_dialect* _dialect
)
{
    return _dialect->format;
}

/*
d_doc_dialect_renderer
  DDocumentDialect::renderer, NULL where the C++'s has a precondition.
*/
const struct dj_doc_renderer*
d_doc_dialect_renderer(
    const struct dj_doc_dialect* _dialect
)
{
    return _dialect->valid ? &_dialect->renderer : NULL;
}

/*
d_doc_dialect_text
  DDocumentDialect::str, "" where the C++'s has a precondition.
*/
const char*
d_doc_dialect_text(
    const struct dj_doc_dialect* _dialect,
    size_t*                      _length
)
{
    if (!_dialect->valid)
    {
        if (_length != NULL)
        {
            *_length = 0u;
        }

        return "";
    }

    switch (_dialect->format)
    {
        case D_DOC_FORMAT_MARKDOWN:
            return d_doc_markdown_renderer_text(&_dialect->as.markdown,
                                                _length);

        case D_DOC_FORMAT_XML:
        case D_DOC_FORMAT_HTML:
            return d_doc_markup_renderer_text(&_dialect->as.markup,
                                              _length);

        default:
            return d_doc_plain_renderer_text(&_dialect->as.plain,
                                             _length);
    }
}

/*
d_doc_dialect_failed
  The renderer's record.
*/
int32_t
d_doc_dialect_failed(
    const struct dj_doc_dialect* _dialect
)
{
    if (!_dialect->valid)
    {
        return 0;
    }

    switch (_dialect->format)
    {
        case D_DOC_FORMAT_MARKDOWN:
            return d_doc_markdown_renderer_failed(&_dialect->as.markdown);

        case D_DOC_FORMAT_XML:
        case D_DOC_FORMAT_HTML:
            return d_doc_markup_renderer_failed(&_dialect->as.markup);

        default:
            return d_doc_plain_renderer_failed(&_dialect->as.plain);
    }
}

/*
d_doc_dialect_clear
  DDocumentDialect::clear, nothing for a dialect not valid.
*/
void
d_doc_dialect_clear(
    struct dj_doc_dialect* _dialect
)
{
    if (!_dialect->valid)
    {
        return;
    }

    switch (_dialect->format)
    {
        case D_DOC_FORMAT_MARKDOWN:
            d_doc_markdown_renderer_clear(&_dialect->as.markdown);
            break;

        case D_DOC_FORMAT_XML:
        case D_DOC_FORMAT_HTML:
            d_doc_markup_renderer_clear(&_dialect->as.markup);
            break;

        default:
            d_doc_plain_renderer_clear(&_dialect->as.plain);
            break;
    }

    return;
}

/*
d_doc_render_to_string
  render_to_string: the frame around the template in a dialect of its own.
*/
int32_t
d_doc_render_to_string(
    int32_t                         _format,
    dj_doc_render_fn                _render,
    const void*                     _template,
    const struct dj_doc_attributes* _frame,
    struct dj_string*               _out
)
{
    struct dj_doc_dialect dialect;  // filled by d_doc_dialect_init
    const char*           text   = NULL;
    size_t                length = 0u;
    int32_t               ok     = 1;

    if ( (_render == NULL) ||
         (_out == NULL) )
    {
        return 0;
    }

    // a format not served renders to nothing, not to a wrong dialect
    if (!d_doc_dialect_init(&dialect,
                            _format))
    {
        return 1;
    }

    ok = d_doc_render_begin_document(&dialect.renderer,
                                     _frame);

    if (ok)
    {
        ok = _render(_template,
                     &dialect.renderer);
    }

    if (ok)
    {
        ok = d_doc_render_end_document(&dialect.renderer);
    }

    if (ok)
    {
        text = d_doc_dialect_text(&dialect,
                                  &length);
        ok   = ( (length == 0u) ||
                 (d_string_append_buffer(_out,
                                         text,
                                         length)) ) ? 1 : 0;
    }

    d_doc_dialect_free(&dialect);

    return ok;
}
