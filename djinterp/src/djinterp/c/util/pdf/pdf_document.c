/*******************************************************************************
* djinterp [utility]                                              pdf_document.c
*
* The backend protocol's validation and the document facade.
*   Defines what pdf_document.h declares. The facade follows the C++
* DPdfDocument: opening is idempotent, adding a page opens the document and ends
* the previous page, metadata opens the document, and saving closes it first.
* Closing calls only end_document, as the C++ does: a page still open is the
* backend's to finish. Unlike the C++, drawing with no page open is refused
* (D_PDF_DOC_BAD_STATE), as the header specifies, and every call records why it
* failed in `last_status`. State changes only on success. save_to is save to a
* stream instead of a path, read only from a table large enough to hold it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/pdf/pdf_document.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.30
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/pdf/pdf_document.h"  // corresponding header
// std
#include <stddef.h>  // size_t, offsetof, NULL
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/c/util/pdf/pdf_primitives.h"  // dj_pdf_size
#include "../../../../../inc/djinterp/c/util/pdf/pdf_backend.h"  // dj_pdf_capabilities
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


// D_INTERNAL_PDF_HAS_SLOT
//   macro: whether a table of `_backend->size` bytes reaches the whole of
// `_slot`. A slot past the end of an older caller's table is absent, not read.
#define D_INTERNAL_PDF_HAS_SLOT(_backend, _slot)                               \
    ( (_backend)->size >= ( offsetof(struct dj_pdf_backend,                    \
                                     _slot) +                                  \
                            sizeof((_backend)->_slot) ) )

/*
d_pdf_backend_is_valid
  A table is valid when it reaches every slot of the original protocol,
through `save`; the optional slots after it are checked one by one when
used. Null slots are not invalid - they are reported as unsupported when
called.
*/
int32_t
d_pdf_backend_is_valid(
    const struct dj_pdf_backend* _backend
)
{
    return ( (_backend != NULL) &&
             (D_INTERNAL_PDF_HAS_SLOT(_backend,
                                      save)) ) ? 1 : 0;
}

/**
 * @brief Records a status, and turns it into the facade's 1 or 0.
 *
 * @param[in,out] _doc     the facade.
 * @param[in]     _status  an enum dj_pdf_document_status value.
 * @return 1 for D_PDF_DOC_OK, else 0.
 */
static
int32_t
d_internal_pdf_result(
    struct dj_pdf_document* _doc,
    int32_t                 _status
)
{
    _doc->last_status = _status;

    return (_status == (int32_t)D_PDF_DOC_OK) ? 1 : 0;
}

/**
 * @brief The status of a slot that was called.
 *
 * @param[in] _ok  what the slot returned.
 * @return D_PDF_DOC_OK for a non-zero _ok, else D_PDF_DOC_BACKEND_FAILED.
 */
static
int32_t
d_internal_pdf_ran(
    int32_t _ok
)
{
    return _ok ? (int32_t)D_PDF_DOC_OK : (int32_t)D_PDF_DOC_BACKEND_FAILED;
}

/*
d_pdf_document_init
  Zeroes the facade, then keeps the table only when d_pdf_backend_is_valid
accepts it.
*/
int32_t
d_pdf_document_init(
    struct dj_pdf_document* _doc,
    struct dj_pdf_backend*  _backend
)
{
    // nowhere to initialise
    if (!_doc)
    {
        return 0;
    }

    memset(_doc,
           0,
           sizeof(*_doc));

    // a table too small to read is no backend
    if (!d_pdf_backend_is_valid(_backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    _doc->backend = _backend;

    return d_internal_pdf_result(_doc,
                                 (int32_t)D_PDF_DOC_OK);
}

/*
d_pdf_document_open
  Already open is success at once. Otherwise the table's begin_document slot
runs, and a page is not yet open.
*/
int32_t
d_pdf_document_open(
    struct dj_pdf_document* _doc
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    // no backend to open
    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    // already open: nothing to do
    if (_doc->is_open)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_OK);
    }

    if (!_doc->backend->begin_document)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    if (!_doc->backend->begin_document(_doc->backend->context))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_BACKEND_FAILED);
    }

    _doc->is_open  = 1;
    _doc->has_page = 0;

    return d_internal_pdf_result(_doc,
                                 (int32_t)D_PDF_DOC_OK);
}

/*
d_pdf_document_close
  Not open is success at once. Otherwise the table's end_document slot runs, and
no page is open after it.
*/
int32_t
d_pdf_document_close(
    struct dj_pdf_document* _doc
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    // not open: nothing to close
    if (!_doc->is_open)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_OK);
    }

    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    if (!_doc->backend->end_document)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    if (!_doc->backend->end_document(_doc->backend->context))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_BACKEND_FAILED);
    }

    _doc->is_open  = 0;
    _doc->has_page = 0;

    return d_internal_pdf_result(_doc,
                                 (int32_t)D_PDF_DOC_OK);
}

/*
d_pdf_document_dispose
  Calls the backend's destroy slot only when the caller set owns_context and
the table reaches the slot; then forgets the backend. It does not close the
document: closing writes output, and disposing is not a request to.
*/
void
d_pdf_document_dispose(
    struct dj_pdf_document* _doc
)
{
    // no document
    if (!_doc)
    {
        return;
    }

    struct dj_pdf_backend* const backend = _doc->backend;

    // destroy the context only if the facade was given it to own
    if ( (d_pdf_backend_is_valid(backend))   &&
         (backend->owns_context != 0)        &&
         (D_INTERNAL_PDF_HAS_SLOT(backend,
                                  destroy))  &&
         (backend->destroy != NULL) )
    {
        backend->destroy(backend->context);
    }

    memset(_doc,
           0,
           sizeof(*_doc));

    return;
}

/*
d_pdf_document_add_page
  Opens the document first. Both page slots are checked before anything changes,
so a table that cannot end a page does not lose the one open; then the open page
is ended and the new one begun.
*/
int32_t
d_pdf_document_add_page(
    struct dj_pdf_document* _doc,
    struct dj_pdf_size      _size
)
{
    // no document, or one that cannot be opened
    if ( (!_doc) ||
         (!d_pdf_document_open(_doc)) )
    {
        return 0;
    }

    struct dj_pdf_backend* const backend = _doc->backend;

    // both page slots are needed before anything is ended
    if ( ( (_doc->has_page) &&
           (!backend->end_page) ) ||
         (!backend->begin_page) )
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    // starting a page ends the previous one
    if (_doc->has_page)
    {
        if (!backend->end_page(backend->context))
        {
            return d_internal_pdf_result(_doc,
                                         (int32_t)D_PDF_DOC_BACKEND_FAILED);
        }

        _doc->has_page = 0;
    }

    if (!backend->begin_page(backend->context,
                             _size))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_BACKEND_FAILED);
    }

    _doc->has_page = 1;

    return d_internal_pdf_result(_doc,
                                 (int32_t)D_PDF_DOC_OK);
}

/**
 * @brief The status a drawing call starts from: no backend, or no page open, or
 *        OK.
 *
 * @param[in] _doc  the facade.
 * @return D_PDF_DOC_NO_BACKEND for a table d_pdf_backend_is_valid refuses,
 *         D_PDF_DOC_BAD_STATE with no page open, else D_PDF_DOC_OK.
 */
static
int32_t
d_internal_pdf_drawable(
    const struct dj_pdf_document* _doc
)
{
    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return (int32_t)D_PDF_DOC_NO_BACKEND;
    }

    return ( (_doc->is_open) &&
             (_doc->has_page) )
             ? (int32_t)D_PDF_DOC_OK
             : (int32_t)D_PDF_DOC_BAD_STATE;
}

/*
d_pdf_document_text
  Checks the document, then that the drawing state allows a call, then that the
table has the slot, each failure recorded with its status; then calls the slot
and records whether it ran.
*/
int32_t
d_pdf_document_text(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_point        _at,
    const char*                _text,
    size_t                     _length,
    const struct dj_pdf_font*  _font,
    const struct dj_pdf_color* _color
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    const int32_t status = d_internal_pdf_drawable(_doc);

    if (status != (int32_t)D_PDF_DOC_OK)
    {
        return d_internal_pdf_result(_doc,
                                     status);
    }

    if (!_doc->backend->draw_text)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->draw_text(
                                                     _doc->backend->context,
                                                     _at,
                                                     _text,
                                                     _length,
                                                     _font,
                                                     _color)));
}

/*
d_pdf_document_line
  Checks the document, then that the drawing state allows a call, then that the
table has the slot, each failure recorded with its status; then calls the slot
and records whether it ran.
*/
int32_t
d_pdf_document_line(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_point        _from,
    struct dj_pdf_point        _to,
    const struct dj_pdf_paint* _paint
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    const int32_t status = d_internal_pdf_drawable(_doc);

    if (status != (int32_t)D_PDF_DOC_OK)
    {
        return d_internal_pdf_result(_doc,
                                     status);
    }

    if (!_doc->backend->draw_line)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->draw_line(
                                                     _doc->backend->context,
                                                     _from,
                                                     _to,
                                                     _paint)));
}

/*
d_pdf_document_rect
  Checks the document, then that the drawing state allows a call, then that the
table has the slot, each failure recorded with its status; then calls the slot
and records whether it ran.
*/
int32_t
d_pdf_document_rect(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_rect         _rect,
    const struct dj_pdf_paint* _paint
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    const int32_t status = d_internal_pdf_drawable(_doc);

    if (status != (int32_t)D_PDF_DOC_OK)
    {
        return d_internal_pdf_result(_doc,
                                     status);
    }

    if (!_doc->backend->draw_rect)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->draw_rect(
                                                     _doc->backend->context,
                                                     _rect,
                                                     _paint)));
}

/*
d_pdf_document_path
  As d_pdf_document_line, but the slot is the appended draw_path, so the
table must reach it before it is read.
*/
int32_t
d_pdf_document_path(
    struct dj_pdf_document*    _doc,
    const struct dj_pdf_path*  _path,
    const struct dj_pdf_paint* _paint
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    const int32_t status = d_internal_pdf_drawable(_doc);

    if (status != (int32_t)D_PDF_DOC_OK)
    {
        return d_internal_pdf_result(_doc,
                                     status);
    }

    // an older table does not reach the slot; a newer one may leave it null
    if ( (!D_INTERNAL_PDF_HAS_SLOT(_doc->backend,
                                   draw_path)) ||
         (!_doc->backend->draw_path) )
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->draw_path(
                                                     _doc->backend->context,
                                                     _path,
                                                     _paint)));
}

/*
d_pdf_document_image
  As d_pdf_document_path, for the appended draw_image slot.
*/
int32_t
d_pdf_document_image(
    struct dj_pdf_document*    _doc,
    const struct dj_pdf_image* _image,
    struct dj_pdf_rect         _dest
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    const int32_t status = d_internal_pdf_drawable(_doc);

    if (status != (int32_t)D_PDF_DOC_OK)
    {
        return d_internal_pdf_result(_doc,
                                     status);
    }

    // an older table does not reach the slot; a newer one may leave it null
    if ( (!D_INTERNAL_PDF_HAS_SLOT(_doc->backend,
                                   draw_image)) ||
         (!_doc->backend->draw_image) )
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->draw_image(
                                                     _doc->backend->context,
                                                     _image,
                                                     _dest)));
}

/**
 * @brief Saves or restores the graphics state through _slot, which is one of
 *        the table's original slots: the drawing state first, then the slot,
 *        which may be null.
 *
 * @param[in,out] _doc   the facade.
 * @param[in]     _slot  save_state or restore_state; NULL when the table has
 *                       neither or is not valid.
 * @return as d_pdf_document_save_state.
 */
static
int32_t
d_internal_pdf_state(
    struct dj_pdf_document* _doc,
    int32_t (*_slot)(void* _context)
)
{
    const int32_t status = d_internal_pdf_drawable(_doc);

    if (status != (int32_t)D_PDF_DOC_OK)
    {
        return d_internal_pdf_result(_doc,
                                     status);
    }

    if (!_slot)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_slot(_doc->backend->context)));
}

/*
d_pdf_document_save_state
  d_internal_pdf_state over the table's save_state slot, NULL when the table is
not valid.
*/
int32_t
d_pdf_document_save_state(
    struct dj_pdf_document* _doc
)
{
    // no document; no table, which d_internal_pdf_state reports
    if (!_doc)
    {
        return 0;
    }

    return d_internal_pdf_state(_doc,
                                (d_pdf_backend_is_valid(_doc->backend))
                                    ? _doc->backend->save_state
                                    : NULL);
}

/*
d_pdf_document_restore_state
  d_internal_pdf_state over the table's restore_state slot, NULL when the table
is not valid.
*/
int32_t
d_pdf_document_restore_state(
    struct dj_pdf_document* _doc
)
{
    // no document; no table, which d_internal_pdf_state reports
    if (!_doc)
    {
        return 0;
    }

    return d_internal_pdf_state(_doc,
                                (d_pdf_backend_is_valid(_doc->backend))
                                    ? _doc->backend->restore_state
                                    : NULL);
}

/*
d_pdf_document_set_metadata
  Opens the document first, as the C++ facade does; then calls the table's
set_metadata slot and records whether it ran.
*/
int32_t
d_pdf_document_set_metadata(
    struct dj_pdf_document* _doc,
    const char*             _key,
    const char*             _value
)
{
    // no document, or one that cannot be opened
    if ( (!_doc) ||
         (!d_pdf_document_open(_doc)) )
    {
        return 0;
    }

    if (!_doc->backend->set_metadata)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->set_metadata(
                                                     _doc->backend->context,
                                                     _key,
                                                     _value)));
}

/**
 * @brief Calls one of the compression slots, which need no open document:
 *        the table checked, then the slot, which an older table may not
 *        reach and a newer one may leave null.
 *
 * @param[in,out] _doc    the facade.
 * @param[in]     _slot   set_compression or set_compression_level; NULL when
 *                        the table does not reach it.
 * @param[in]     _value  the compression or the level.
 * @return 1 on success, else 0 with last_status saying why.
 */
static
int32_t
d_internal_pdf_compression(
    struct dj_pdf_document* _doc,
    int32_t                 (*_slot)(void*, int32_t),
    int32_t                 _value
)
{
    // no slot: an older table, or a null one
    if (!_slot)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_slot(_doc->backend->context,
                                        _value)));
}

/*
d_pdf_document_set_compression
  The appended set_compression slot, where the table reaches it.
*/
int32_t
d_pdf_document_set_compression(
    struct dj_pdf_document* _doc,
    int32_t                 _compression
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    return d_internal_pdf_compression(
               _doc,
               (D_INTERNAL_PDF_HAS_SLOT(_doc->backend,
                                        set_compression))
                   ? _doc->backend->set_compression
                   : NULL,
               _compression);
}

/*
d_pdf_document_set_compression_level
  The appended set_compression_level slot, where the table reaches it.
*/
int32_t
d_pdf_document_set_compression_level(
    struct dj_pdf_document* _doc,
    int32_t                 _level
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    return d_internal_pdf_compression(
               _doc,
               (D_INTERNAL_PDF_HAS_SLOT(_doc->backend,
                                        set_compression_level))
                   ? _doc->backend->set_compression_level
                   : NULL,
               _level);
}

/*
d_pdf_document_capabilities
  The one slot with a fallback written here, standing in for the C++ base
class's: a backend that leaves `capabilities` null reports text only, the
default d_pdf_capabilities_init produces. A missing `_out` is a caller
error, reported as a bad state.
*/
int32_t
d_pdf_document_capabilities(
    struct dj_pdf_document*     _doc,
    struct dj_pdf_capabilities* _out
)
{
    // no document
    if (!_doc)
    {
        return 0;
    }

    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    if (!_out)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_BAD_STATE);
    }

    // the base-class default: text only
    if (!_doc->backend->capabilities)
    {
        *_out = d_pdf_capabilities_init();

        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_OK);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->capabilities(
                                                     _doc->backend->context,
                                                     _out)));
}

/*
d_pdf_document_save
  Closes the document first, so the file is whole; then calls the table's save
slot and records whether it ran.
*/
int32_t
d_pdf_document_save(
    struct dj_pdf_document* _doc,
    const char*             _path
)
{
    // no document, or one that cannot be closed first
    if ( (!_doc) ||
         (!d_pdf_document_close(_doc)) )
    {
        return 0;
    }

    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    if (!_doc->backend->save)
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->save(_doc->backend->context,
                                                      _path)));
}

/*
d_pdf_document_save_to
  As d_pdf_document_save, but the slot is the appended save_to, so the table
must be large enough to reach it before the slot is read: a table from before
the slot existed is unsupported, never read past its end.
*/
int32_t
d_pdf_document_save_to(
    struct dj_pdf_document* _doc,
    struct dj_ostream*      _os
)
{
    // no document, or one that cannot be closed first
    if ( (!_doc) ||
         (!d_pdf_document_close(_doc)) )
    {
        return 0;
    }

    if (!d_pdf_backend_is_valid(_doc->backend))
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_NO_BACKEND);
    }

    // an older table does not reach the slot; a newer one may leave it null
    if ( (!D_INTERNAL_PDF_HAS_SLOT(_doc->backend,
                                   save_to)) ||
         (!_doc->backend->save_to) )
    {
        return d_internal_pdf_result(_doc,
                                     (int32_t)D_PDF_DOC_UNSUPPORTED);
    }

    return d_internal_pdf_result(
               _doc,
               d_internal_pdf_ran(_doc->backend->save_to(_doc->backend->context,
                                                         _os)));
}

/*
d_pdf_document_status_name
  A switch over the statuses; any other value is "unknown".
*/
const char*
d_pdf_document_status_name(
    int32_t _status
)
{
    switch (_status)
    {
        case D_PDF_DOC_OK:             return "ok";
        case D_PDF_DOC_NO_BACKEND:     return "no backend";
        case D_PDF_DOC_UNSUPPORTED:    return "unsupported";
        case D_PDF_DOC_BACKEND_FAILED: return "backend failed";
        case D_PDF_DOC_BAD_STATE:      return "bad state";
        default:                       return "unknown";
    }
}

/*
d_pdf_document_last_status
  The facade's last_status; a NULL facade has no backend.
*/
int32_t
d_pdf_document_last_status(
    const struct dj_pdf_document* _doc
)
{
    return (_doc != NULL) ? _doc->last_status
                          : (int32_t)D_PDF_DOC_NO_BACKEND;
}
