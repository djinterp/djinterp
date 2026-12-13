/*******************************************************************************
* djinterp [utility]                                              pdf_document.h
*
* The backend protocol and the document facade.
*   A backend is whatever writes bytes; the facade is the agnostic drawing API
* callers use, tracking page state so that starting a page closes the previous
* one.
*
*   The protocol is a table of function pointers plus a context, which is the
* decision three earlier modules deferred to this one. C++ spells it as an
* abstract class with nine pure virtuals; C spells it as `dj_pdf_backend`. The
* answers to the questions that made it a decision rather than a translation:
*     Who owns the context: the caller, always. The facade never frees it and
*   never copies it. A backend that allocates cleans up in its own `destroy`
*   slot, which the facade calls only if the caller asked it to by setting
*   `owns_context`. Ownership is therefore stated at the call site that knows
*   the answer, rather than inferred by a facade that does not.
*     What a null slot means: unsupported, not a crash. Every dispatch checks
*   before calling and reports failure through the return, so a minimal backend
*   supplies four slots and leaves five null rather than writing five stubs that
*   do nothing. This mirrors the C++ side's split between pure virtuals and the
*   ones with base-class fallbacks; the difference is that C cannot inherit a
*   fallback, so the check moves to the caller and is written once here.
*     Whether the table is versioned: yes, by a leading `size` field. A caller
*   compiled against an older header passes a smaller table, and the facade
*   tests `size` before reading any slot beyond the original set. The
*   alternative is that adding a tenth operation silently reads past the end of
*   every existing caller's struct. `size` is checked, never trusted to match
*   sizeof. `save_to`, the first slot added since, is the proof: it sits after
*   `destroy`, and an older table simply does not reach it. `draw_path` and
*   `draw_image` followed it, so that a C document draws what a C++ one does:
*   paths, graphics state, and images; then `set_compression` and
*   `set_compression_level`, so that a C document is told how to write its
*   streams as a C++ one is.
*
*   The built-in backend is pdf_builtin_writer.h. It fills every slot and writes
* the C++ DBuiltinPdfBackend's file, byte for byte; any other backend is a table
* of the caller's.
*
*   A document goes to a file, or to any stream. `save` writes a path; `save_to`
* writes the same bytes to a struct dj_ostream (c/util/ostream), and so to a
* string, the console, a caller's array, several of those at once, or any sink.
* The stream keeps a failed write, so a backend's 0 has a reason the caller can
* read from the stream.
*
*   The facade is a value, not a handle. `dj_pdf_document` is a struct the
* caller owns and may put on the stack; there is no create/destroy pair, because
* the facade holds no memory of its own - only a borrowed backend and four bits
* of page state.
*
*   No umbrella header. The C++ module has `pdf.hpp`, which contains one include
* and nothing else. A C `pdf.h` mirroring it would be a pure forwarder, and
* those are being removed from this tree rather than added to it. A caller
* includes the submodule it needs.
*
* HOW TO USE
* ----------
*   Fill a backend table - pdf_builtin_writer.h's d_pdf_builtin_init, or one of
* the caller's - and make a facade over it with d_pdf_document_init. Add a page
* with d_pdf_document_add_page, which opens the document; draw with
* d_pdf_document_text, d_pdf_document_line, d_pdf_document_rect,
* d_pdf_document_path and d_pdf_document_image; fill the information dictionary
* with d_pdf_document_set_metadata; say how its streams are written with
* d_pdf_document_set_compression and d_pdf_document_set_compression_level;
* then d_pdf_document_save or d_pdf_document_save_to, and
* d_pdf_document_dispose. A call that returns 0 leaves its reason in
* d_pdf_document_last_status.
*
* OPTIONS
* -------
*   The table's owns_context: whether disposing of the facade destroys the
* backend's context.
*
* CONFIGURATION
* -------------
*   None of its own; the built-in backend's are pdf_builtin_writer.h's.
*
*
* path:      /inc/djinterp/c/util/pdf/pdf_document.h
* link(s):   ch-pdf.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.09
*                                                            revised: 2026.12.12
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROTOCOL VALIDATION
    -------------------
2.  FACADE LIFECYCLE
    ----------------
3.  PAGES
    -----
4.  DRAWING
    -------
5.  METADATA, CAPABILITIES, OUTPUT
    ------------------------------
6.  STATUS
    ------
7.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_UTIL_PDF_DOCUMENT_H
#define DJINTERP_C_UTIL_PDF_DOCUMENT_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../djinterp.h"    // framework root
#include "./pdf_primitives.h"  // dj_pdf_point, dj_pdf_size, dj_pdf_font, ...
#include "./pdf_backend.h"     // dj_pdf_capabilities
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
//   `size` must be set to sizeof(struct dj_pdf_backend) by the caller. It is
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
    int32_t (*draw_text)(void*                      _context,
                         struct dj_pdf_point        _at,
                         const char*                _text,
                         size_t                     _length,
                         const struct dj_pdf_font*  _font,
                         const struct dj_pdf_color* _color);

    // vector graphics
    int32_t (*draw_line)(void*                      _context,
                         struct dj_pdf_point        _from,
                         struct dj_pdf_point        _to,
                         const struct dj_pdf_paint* _paint);
    int32_t (*draw_rect)(void*                      _context,
                         struct dj_pdf_rect         _rect,
                         const struct dj_pdf_paint* _paint);

    // metadata
    int32_t (*set_metadata)(void*       _context,
                            const char* _key,
                            const char* _value);

    // capabilities and output
    int32_t (*capabilities)(void*                       _context,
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
                          struct dj_pdf_rect         _dest);

    // optional, appended 2026.12.11: how the streams are written from here
    // on, an enum dj_pdf_compression; and Flate's level, 1 to 9, or 0 for
    // the build's knob. Each returns 0, changing nothing, for a value the
    // backend does not take.
    int32_t (*set_compression)(void* _context, int32_t _compression);
    int32_t (*set_compression_level)(void* _context, int32_t _level);
};

// dj_pdf_document
//   type: the document facade. A value the caller owns; no create/destroy.
struct dj_pdf_document
{
    struct dj_pdf_backend* backend;  // borrowed
    int32_t                is_open;
    int32_t                has_page;
    int32_t                last_status;   // enum dj_pdf_document_status
    int32_t                reserved;      // pad; must be 0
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


//==============================================================================
// 1.  PROTOCOL VALIDATION
//==============================================================================

/**
 * @brief Whether a backend table can be dispatched through.
 *
 * @note A null slot does not make a table invalid: it is reported as
 *       unsupported when called.
 *
 * @param[in] _backend  the table; NULL is not valid.
 * @return 1 when the table reaches every slot of the original protocol, through
 *         save, else 0.
 */
int32_t
d_pdf_backend_is_valid(
    const struct dj_pdf_backend* _backend
);


//==============================================================================
// 2.  FACADE LIFECYCLE
//==============================================================================

/**
 * @brief Makes a facade over a backend.
 *
 * @param[out]    _doc      the facade to make; zeroed first.
 * @param[in,out] _backend  the table, borrowed for the facade's life.
 * @return 1 on success; 0 for a NULL _doc, or with last_status
 *         D_PDF_DOC_NO_BACKEND for a table d_pdf_backend_is_valid refuses.
 */
int32_t
d_pdf_document_init(
    struct dj_pdf_document* _doc,
    struct dj_pdf_backend*  _backend
);

/**
 * @brief Opens the document, through the table's begin_document slot.
 *
 * @param[in,out] _doc  the facade.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0. 1 at once when it is already open.
 */
int32_t
d_pdf_document_open(
    struct dj_pdf_document* _doc
);

/**
 * @brief Closes the document, through the table's end_document slot.
 *
 * @param[in,out] _doc  the facade.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0. 1 at once when it is not open.
 */
int32_t
d_pdf_document_close(
    struct dj_pdf_document* _doc
);

/**
 * @brief Lets go of the backend: destroys its context when the facade owns it.
 *
 * @note Does not close the document: closing writes output, and disposing does
 *       not ask for any.
 *
 * @param[in,out] _doc  the facade.
 */
void
d_pdf_document_dispose(
    struct dj_pdf_document* _doc
);


//==============================================================================
// 3.  PAGES
//==============================================================================

/**
 * @brief Starts a page, ending the one before; opens the document first when it
 *        is not open.
 *
 * @param[in,out] _doc   the facade.
 * @param[in]     _size  the page's size, in points.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0.
 */
int32_t
d_pdf_document_add_page(
    struct dj_pdf_document* _doc,
    struct dj_pdf_size      _size
);


//==============================================================================
// 4.  DRAWING
//==============================================================================

/**
 * @brief Draws text, through the table's draw_text slot.
 *
 * @param[in,out] _doc     the facade.
 * @param[in]     _at      where the baseline starts, in points.
 * @param[in]     _text    the text, in the face's encoding.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _font    the font; NULL for the backend's default.
 * @param[in]     _color   the colour; NULL for the backend's default.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0, D_PDF_DOC_BAD_STATE with no page open.
 */
int32_t
d_pdf_document_text(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_point        _at,
    const char*                _text,
    size_t                     _length,
    const struct dj_pdf_font*  _font,
    const struct dj_pdf_color* _color
);

/**
 * @brief Draws a line, through the table's draw_line slot.
 *
 * @param[in,out] _doc    the facade.
 * @param[in]     _from   one end, in points.
 * @param[in]     _to     the other.
 * @param[in]     _paint  the paint; NULL for d_pdf_paint_init's.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0, D_PDF_DOC_BAD_STATE with no page open.
 */
int32_t
d_pdf_document_line(
    struct dj_pdf_document*    _doc,
    struct dj_pdf_point        _from,
    struct dj_pdf_point        _to,
    const struct dj_pdf_paint* _paint
);

/**
 * @brief Draws a rectangle, through the table's draw_rect slot.
 *
 * @param[in,out] _doc    the facade.
 * @param[in]     _rect   the rectangle, in points.
 * @param[in]     _paint  the paint; NULL for d_pdf_paint_init's.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0, D_PDF_DOC_BAD_STATE with no page open.
 */
int32_t
d_pdf_document_rect(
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
int32_t
d_pdf_document_path(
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
int32_t
d_pdf_document_image(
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
int32_t
d_pdf_document_save_state(
    struct dj_pdf_document* _doc
);

/**
 * @brief Restores the graphics state last saved (Q), through the table's
 *        restore_state slot.
 *
 * @param[in,out] _doc  the facade.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0, D_PDF_DOC_BAD_STATE with no page open.
 */
int32_t
d_pdf_document_restore_state(
    struct dj_pdf_document* _doc
);


//==============================================================================
// 5.  METADATA, CAPABILITIES, OUTPUT
//==============================================================================

/**
 * @brief Sets one entry of the document's information dictionary; opens the
 *        document first when it is not open.
 *
 * @param[in,out] _doc    the facade.
 * @param[in]     _key    the entry's name, as "Title".
 * @param[in]     _value  its value.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0.
 */
int32_t
d_pdf_document_set_metadata(
    struct dj_pdf_document* _doc,
    const char*             _key,
    const char*             _value
);

/**
 * @brief Says how the document's streams are written: as the build's knob
 *        says (D_PDF_COMPRESSION_BY_DEFAULT), FlateDecode, or raw; it needs
 *        no open document, and the backend reads it when it writes.
 *
 * @param[in,out] _doc          the facade.
 * @param[in]     _compression  an enum dj_pdf_compression.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a table without the slot (an older
 *         table, or a null slot), D_PDF_DOC_BACKEND_FAILED when the slot
 *         refused it.
 */
int32_t
d_pdf_document_set_compression(
    struct dj_pdf_document* _doc,
    int32_t                 _compression
);

/**
 * @brief Sets Flate's level for the document's streams: 1 (fastest) to 9
 *        (smallest), or 0 for the build's knob (D_CFG_PDF_COMPRESS_LEVEL); it
 *        needs no open document.
 *
 * @param[in,out] _doc    the facade.
 * @param[in]     _level  the level.
 * @return 1 when the backend took it; 0 with last_status saying why, as
 *         d_pdf_document_set_compression's, D_PDF_DOC_BACKEND_FAILED for a
 *         level it does not take.
 */
int32_t
d_pdf_document_set_compression_level(
    struct dj_pdf_document* _doc,
    int32_t                 _level
);

/**
 * @brief What the backend can do.
 *
 * @note A backend that leaves the slot null reports text only, as
 *       d_pdf_capabilities_init.
 *
 * @param[in,out] _doc  the facade.
 * @param[out]    _out  receives the capabilities.
 * @return 1 on success; 0 with last_status D_PDF_DOC_BAD_STATE for a NULL _out,
 *         or as the other calls fail.
 */
int32_t
d_pdf_document_capabilities(
    struct dj_pdf_document*     _doc,
    struct dj_pdf_capabilities* _out
);

/**
 * @brief Closes the document and saves it to a file, through the table's save
 *        slot.
 *
 * @param[in,out] _doc   the facade.
 * @param[in]     _path  the file's path.
 * @return 1 on success; 0 with last_status saying why: D_PDF_DOC_NO_BACKEND,
 *         D_PDF_DOC_UNSUPPORTED for a null slot, D_PDF_DOC_BACKEND_FAILED when
 *         the slot returned 0.
 */
int32_t
d_pdf_document_save(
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
int32_t
d_pdf_document_save_to(
    struct dj_pdf_document* _doc,
    struct dj_ostream*      _os
);


//==============================================================================
// 6.  STATUS
//==============================================================================

/**
 * @brief A facade status's name.
 *
 * @param[in] _status  an enum dj_pdf_document_status value.
 * @return the name, as "no backend"; "unknown" for any other value.
 */
const char*
d_pdf_document_status_name(
    int32_t _status
);

/**
 * @brief Why the facade's last call failed, or that it did not.
 *
 * @param[in] _doc  the facade; NULL is allowed.
 * @return an enum dj_pdf_document_status value; D_PDF_DOC_NO_BACKEND for a NULL
 *         _doc.
 */
int32_t
d_pdf_document_last_status(
    const struct dj_pdf_document* _doc
);


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================

D_STATIC_ASSERT(D_PDF_DOC_OK == 0,
                "success must be the zero status - a zeroed status field "
                "means nothing has gone wrong yet");

D_STATIC_ASSERT(offsetof(struct dj_pdf_backend,
                         size) == 0,
                "size must be the FIRST member - it is the version field, and "
                "reading it must not depend on the rest of the layout");

D_EXTERN_C_END

#endif  // DJINTERP_C_UTIL_PDF_DOCUMENT_H
