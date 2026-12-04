/*******************************************************************************
* djinterp [c][utility]                                           pdf_document.h
*
* The backend protocol and the document facade.
*   A backend is whatever writes bytes; the facade is the agnostic drawing API
* callers use, tracking page state so that starting a page closes the previous
* one.
*
*   THE PROTOCOL IS A TABLE OF FUNCTION POINTERS PLUS A CONTEXT, which is the
* decision three earlier modules deferred to this one. C++ spells it as an
* abstract class with nine pure virtuals; C spells it as `dj_pdf_backend`. The
* answers to the questions that made it a decision rather than a translation:
*
*     WHO OWNS THE CONTEXT - the caller, always. The facade never frees it and
*   never copies it. A backend that allocates cleans up in its own `destroy`
*   slot, which the facade calls only if the caller asked it to by setting
*   `owns_context`. Ownership is therefore stated at the call site that knows
*   the answer, rather than inferred by a facade that does not.
*
*     WHAT A NULL SLOT MEANS - unsupported, not a crash. Every dispatch checks
*   before calling and reports failure through the return, so a minimal backend
*   supplies four slots and leaves five null rather than writing five stubs
*   that do nothing. This mirrors the C++ side's split between pure virtuals
*   and the ones with base-class fallbacks; the difference is that C cannot
*   inherit a fallback, so the check moves to the caller and is written once
*   here.
*
*     WHETHER THE TABLE IS VERSIONED - yes, by a leading `size` field. A
*   caller compiled against an older header passes a smaller table, and the
*   facade tests `size` before reading any slot beyond the original set. The
*   alternative is that adding a tenth operation silently reads past the end
*   of every existing caller's struct. `size` is checked, never trusted to
*   match sizeof. `save_to`, the first slot added since, is the proof: it sits
*   after `destroy`, and an older table simply does not reach it. `draw_path`
*   and `draw_image` followed it, so that a C document draws what a C++ one
*   does: paths, graphics state, and images.
*
*   THE BUILT-IN BACKEND IS pdf_builtin_writer.h. It fills every slot and
* writes the C++ DBuiltinPdfBackend's file, byte for byte; any other backend
* is a table of the caller's.
*
*   A DOCUMENT GOES TO A FILE, OR TO ANY STREAM. `save` writes a path;
* `save_to` writes the same bytes to a struct dj_ostream (c/util/ostream), and
* so to a string, the console, a caller's array, several of those at once, or
* any sink. The stream keeps a failed write, so a backend's 0 has a reason the
* caller can read from the stream.
*
*   THE FACADE IS A VALUE, NOT A HANDLE. `dj_pdf_document` is a struct the
* caller owns and may put on the stack; there is no create/destroy pair,
* because the facade holds no memory of its own - only a borrowed backend and
* four bits of page state.
*
*   NO UMBRELLA HEADER. The C++ module has `pdf.hpp`, which contains one
* include and nothing else. A C `pdf.h` mirroring it would be a pure
* forwarder, and those are being removed from this tree rather than added to
* it. A caller includes the submodule it needs.
*
*
* path:      /inc/djinterp/c/util/pdf/pdf_document.h
* link(s):   ch-pdf.tex
* author(s): TBA                                             created: 2026.08.09
*                                                            revised: 2026.12.02
*******************************************************************************/

#ifndef DJINTERP_C_UTIL_PDF_PDF_DOCUMENT_H
#define DJINTERP_C_UTIL_PDF_PDF_DOCUMENT_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../djinterp.h"      // framework root
#include "./pdf_primitives.h"    // dj_pdf_point, dj_pdf_size, dj_pdf_font, ...
#include "./pdf_backend.h"       // dj_pdf_capabilities
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

// struct dj_ostream
//   forward declaration: save_to writes to a stream (c/util/ostream), which a
// table only points at, so a backend that never saves to one includes nothing
// of the stream.
struct dj_ostream;

// dj_pdf_backend
//   type: the backend protocol. Every slot takes the context as its first
// argument and returns int32_t - 1 on success, 0 on failure - including the
// slots whose C++ counterparts return void, because a C caller has no
// exception to catch and a write that failed must be reportable.
//
//   `size` MUST be set to sizeof(struct dj_pdf_backend) by the caller. It is
// the version field; the facade refuses a table whose size is smaller than the
// slots it needs to read.
struct dj_pdf_backend
{
    size_t  size;                   // sizeof(struct dj_pdf_backend); required
    void*   context;                // borrowed by the facade, never freed
    int32_t owns_context;           // non-zero: facade may call destroy
    int32_t reserved;               // pad; must be 0

    // document lifecycle
    int32_t (*begin_document)(void* _context);
    int32_t (*end_document)(void* _context);

    // page lifecycle
    int32_t (*begin_page)(void* _context, struct dj_pdf_size _size);
    int32_t (*end_page)(void* _context);

    // text
    int32_t (*draw_text)(void*                     _context,
                         struct dj_pdf_point        _at,
                         const char*               _text,
                         size_t                    _length,
                         const struct dj_pdf_font*  _font,
                         const struct dj_pdf_color* _color);

    // vector graphics
    int32_t (*draw_line)(void*                     _context,
                         struct dj_pdf_point        _from,
                         struct dj_pdf_point        _to,
                         const struct dj_pdf_paint* _paint);
    int32_t (*draw_rect)(void*                     _context,
                         struct dj_pdf_rect         _rect,
                         const struct dj_pdf_paint* _paint);

    // metadata
    int32_t (*set_metadata)(void* _context, const char* _key,
                            const char* _value);

    // capabilities and output
    int32_t (*capabilities)(void* _context,
                            struct dj_pdf_capabilities* _out);
    int32_t (*save)(void* _context, const char* _path);

    // optional: graphics state nesting. NULL means unsupported, and the facade
    // reports that rather than pretending the state was saved.
    int32_t (*save_state)(void* _context);
    int32_t (*restore_state)(void* _context);

    // optional: called by the facade only when owns_context is non-zero
    void    (*destroy)(void* _context);

    // optional, appended 2026.11.05: writes the document to a stream, and
    // returns 1 only when the stream took every byte (the stream keeps why)
    int32_t (*save_to)(void* _context, struct dj_ostream* _os);

    // optional, appended 2026.12.02: a path, painted; an image, scaled into
    // a rectangle. Each borrows what it is given for the call only: a
    // backend that keeps the segments or the samples copies them.
    int32_t (*draw_path)(void*                      _context,
                         const struct dj_pdf_path*  _path,
                         const struct dj_pdf_paint* _paint);
    int32_t (*draw_image)(void*                      _context,
                          const struct dj_pdf_image* _image,
                          struct dj_pdf_rect          _dest);
};

// dj_pdf_document
//   type: the document facade. A value the caller owns; no create/destroy.
struct dj_pdf_document
{
    struct dj_pdf_backend* backend;  // borrowed
    int32_t               is_open;
    int32_t               has_page;
    int32_t               last_status;   // enum dj_pdf_document_status
    int32_t               reserved;      // pad; must be 0
};

// D_PDF_DOCUMENT_STATUS
//   type: why a facade call failed. Distinguishing "no backend" from "the
// backend refused" matters: one is a caller error and one is an output error,
// and a single 0 return conflates them.
enum dj_pdf_document_status
{
    D_PDF_DOC_OK              = 0,
    D_PDF_DOC_NO_BACKEND      = 1,  // null table, or size too small
    D_PDF_DOC_UNSUPPORTED     = 2,  // the slot is null
    D_PDF_DOC_BACKEND_FAILED  = 3,  // the slot ran and returned 0
    D_PDF_DOC_BAD_STATE       = 4,  // e.g. drawing with no page open

    D_PDF_DOC_STATUS_COUNT    = 5
};

// I.   protocol validation
int32_t d_pdf_backend_is_valid(
    const struct dj_pdf_backend* _backend
);

// II.  facade lifecycle
int32_t d_pdf_document_init(
    struct dj_pdf_document* _doc,
    struct dj_pdf_backend*  _backend
);
int32_t d_pdf_document_open(
    struct dj_pdf_document* _doc
);
int32_t d_pdf_document_close(
    struct dj_pdf_document* _doc
);
void d_pdf_document_dispose(
    struct dj_pdf_document* _doc
);

// III. pages
int32_t d_pdf_document_add_page(
    struct dj_pdf_document* _doc,
    struct dj_pdf_size      _size
);

// IV.  drawing
int32_t d_pdf_document_text(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_point        _at,
    const char*                _text,
    size_t                     _length,
    const struct dj_pdf_font*  _font,
    const struct dj_pdf_color* _color
);
int32_t d_pdf_document_line(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_point        _from,
    struct dj_pdf_point        _to,
    const struct dj_pdf_paint* _paint
);
int32_t d_pdf_document_rect(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_rect         _rect,
    const struct dj_pdf_paint* _paint
);

/**
 * @brief Draws a path with a paint, through the appended draw_path slot.
 * @param[in,out] _doc    the facade, with a page open.
 * @param[in]     _path   the path; borrowed for the call.
 * @param[in]     _paint  the paint; NULL for d_pdf_paint_init's.
 * @return 1 on success; 0 with last_status D_PDF_DOC_UNSUPPORTED for a table
 *         without the slot, or as the other drawing calls fail.
 */
int32_t d_pdf_document_path(
    struct dj_pdf_document*    _doc,
    const struct dj_pdf_path*  _path,
    const struct dj_pdf_paint* _paint
);

/**
 * @brief Draws an image scaled into a rectangle, through the appended
 *        draw_image slot.
 * @param[in,out] _doc    the facade, with a page open.
 * @param[in]     _image  the image; borrowed for the call.
 * @param[in]     _dest   where it goes, in points.
 * @return 1 on success; 0 with last_status D_PDF_DOC_UNSUPPORTED for a table
 *         without the slot, or as the other drawing calls fail.
 */
int32_t d_pdf_document_image(
    struct dj_pdf_document*    _doc,
    const struct dj_pdf_image* _image,
    struct dj_pdf_rect         _dest
);

/**
 * @brief Saves the graphics state (q), or restores the last saved (Q),
 *        through the table's save_state and restore_state slots.
 * @param[in,out] _doc  the facade, with a page open.
 * @return 1 on success; 0 with last_status D_PDF_DOC_UNSUPPORTED where the
 *         slot is null, or as the other drawing calls fail.
 */
int32_t d_pdf_document_save_state(
    struct dj_pdf_document* _doc
);
int32_t d_pdf_document_restore_state(
    struct dj_pdf_document* _doc
);

// V.   metadata, capabilities, output
int32_t d_pdf_document_set_metadata(
    struct dj_pdf_document* _doc,
    const char*             _key,
    const char*             _value
);
int32_t d_pdf_document_capabilities(
    struct dj_pdf_document*     _doc,
    struct dj_pdf_capabilities* _out
);
int32_t d_pdf_document_save(
    struct dj_pdf_document* _doc,
    const char*             _path
);
/**
 * @brief Closes the document, then writes it to a stream through the
 *        backend's save_to slot.
 *
 * @param[in,out] _doc  the facade.
 * @param[in,out] _os   the stream; it keeps the reason a write failed.
 * @return 1 on success; 0 with last_status D_PDF_DOC_UNSUPPORTED for a table
 *         without the slot (an older table, or a null slot), or
 *         D_PDF_DOC_BACKEND_FAILED when the backend or the stream failed.
 */
int32_t d_pdf_document_save_to(
    struct dj_pdf_document* _doc,
    struct dj_ostream*      _os
);

// VI.  status
const char* d_pdf_document_status_name(
    int32_t _status
);
int32_t d_pdf_document_last_status(
    const struct dj_pdf_document* _doc
);

// VII. layout assertions
D_STATIC_ASSERT(D_PDF_DOC_OK == 0,
                "success must be the zero status - a zeroed status field "
                "means nothing has gone wrong yet");
D_STATIC_ASSERT(offsetof(struct dj_pdf_backend, size) == 0,
                "size must be the FIRST member - it is the version field, and "
                "reading it must not depend on the rest of the layout");

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_PDF_DOCUMENT_H
