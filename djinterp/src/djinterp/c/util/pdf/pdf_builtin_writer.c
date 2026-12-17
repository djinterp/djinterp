/*******************************************************************************
* djinterp [utility]                                        pdf_builtin_writer.c
*
* The built-in PDF backend: the drawing calls record a document, and the writer
* assembles it, object by object, as the C++ DBuiltinPdfBackend does.
*   Each emitter here is named for the C++ function it follows, and writes its
* bytes in the same order through the same primitives (pdf_builtin_backend.h),
* so that the two writers give one file.
*
*
* path:      /src/djinterp/c/util/pdf/pdf_builtin_writer.c
* link(s):   ch-pdf.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.14
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/pdf/pdf_builtin_writer.h"  // corresponding header
// std
#include <stdio.h>   // FILE, fwrite, snprintf
#include <stdlib.h>  // malloc, calloc, realloc, free
#include <string.h>  // memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"               // d_ckd_add,
                                                                 // d_ckd_mul
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream, _close_stream
#include "../../../../../inc/djinterp/c/util/compress/compress.h"  // dj_compress_options
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // dj_ostream
#include "../../../../../inc/djinterp/c/util/pdf/pdf_backend.h"  // dj_pdf_capabilities
#include "../../../../../inc/djinterp/c/util/pdf/pdf_builtin_backend.h"  // dj_pdf_color
#include "../../../../../inc/djinterp/c/util/pdf/pdf_primitives.h"  // dj_pdf_point
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"  // dj_compress_options
#include "../../../../../inc/djinterp/c/util/pdf/pdf_document.h"  // dj_pdf_backend
#include "../../../../../inc/djinterp/config/c/util/pdf/cfg_pdf.h"  // D_INTERNAL_PDF_COMPRESS
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint8_t


/*
TABLE OF CONTENTS
=================
1.  THE RECORDS
    -----------
2.  THE OUTPUT BUFFER
    -----------------
3.  RECORDING: THE DRAWING SLOTS
    ----------------------------
4.  CONTENT STREAMS
    ---------------
5.  FLATE AND PNG'S PREDICTORS
    --------------------------
6.  IMAGES
    ------
7.  DOCUMENT ASSEMBLY
    -----------------
8.  THE TABLE, OPTIONS AND LIFECYCLE
    --------------------------------
*/


//==============================================================================
// 1.  THE RECORDS
//==============================================================================

// dj_internal_pdf_op_kind
//   enum: what a recorded operation draws, the C++ op_kind.
enum dj_internal_pdf_op_kind
{
    D_INTERNAL_PDF_OP_TEXT    = 0,
    D_INTERNAL_PDF_OP_LINE    = 1,
    D_INTERNAL_PDF_OP_RECT    = 2,
    D_INTERNAL_PDF_OP_PATH    = 3,
    D_INTERNAL_PDF_OP_SAVE    = 4,
    D_INTERNAL_PDF_OP_RESTORE = 5,
    D_INTERNAL_PDF_OP_IMAGE   = 6
};

// dj_internal_pdf_op
//   struct: one recorded operation, a flat record as the C++ DDrawOp is.
// The text and the segments are the record's own.
struct dj_internal_pdf_op
{
    int32_t                     kind;           // dj_internal_pdf_op_kind
    int32_t                     font;           // text: dj_pdf_base_font
    double                      font_size;      // text
    struct dj_pdf_point         a;              // text's place; line's start
    struct dj_pdf_point         b;              // line's end
    struct dj_pdf_rect          rect;           // rectangle; image's place
    struct dj_pdf_color         color;          // text
    struct dj_pdf_paint         paint;          // line, rectangle, path
    char*                       text;           // owned
    size_t                      text_length;
    struct dj_pdf_path_segment* segments;       // owned
    size_t                      segment_count;
    size_t                      image;          // index into the images
};

// dj_pdf_builtin_page
//   struct: a page's size and its operations, in order.
struct dj_pdf_builtin_page
{
    struct dj_pdf_size         size;
    struct dj_internal_pdf_op* ops;
    size_t                     op_count;
    size_t                     op_capacity;
};

// dj_pdf_builtin_meta
//   struct: one information key and its value, both owned.
struct dj_pdf_builtin_meta
{
    char* key;
    char* value;
};

// dj_pdf_builtin_image
//   struct: an image as drawn: its samples copied.
struct dj_pdf_builtin_image
{
    size_t   width;
    size_t   height;
    int32_t  format;
    uint8_t* samples;                           // owned
    size_t   length;
};

/**
 * @brief Room for one more element of _size bytes in *_array, which holds
 *        _count of _capacity: doubling, from 4.
 *
 * @param[in,out] _array     the array; moved when it grows.
 * @param[in,out] _capacity  its capacity, in elements; raised when it grows.
 * @param[in]     _count     how many it holds.
 * @param[in]     _size      an element's size in bytes.
 * @return 1 when there is room for one more, else 0.
 *
 * 0, the array unchanged, when the room cannot be allocated or its size not
 * counted.
 */
static
int32_t
d_internal_pdf_reserve(
    void**  _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    if (_count < *_capacity)
    {
        return 1;
    }

    size_t next = (*_capacity == 0u) ? 4u : *_capacity;

    if ( (*_capacity != 0u) &&
         (d_ckd_mul(&next,
                    next,
                    (size_t)2u)) )
    {
        return 0;
    }

    size_t bytes;  // filled before it is read
    if (d_ckd_mul(&bytes,
                  next,
                  _size))
    {
        return 0;
    }

    void* grown = realloc(*_array,
                          bytes);

    if (!grown)
    {
        return 0;
    }

    *_array    = grown;
    *_capacity = next;

    return 1;
}

/**
 * @brief A copy of _length bytes of _bytes, terminated, or NULL without memory.
 *
 * @param[in] _bytes   the bytes; NULL with no length copies as "".
 * @param[in] _length  its length in bytes.
 * @return the copy, which the caller frees; NULL without memory.
 *
 * NULL bytes with no length copy as "".
 */
static
char*
d_internal_pdf_copy(
    const char* _bytes,
    size_t      _length
)
{
    if (_length == (size_t)-1)
    {
        return NULL;
    }

    char* copy = (char*)malloc(_length + 1u);

    if (!copy)
    {
        return NULL;
    }

    if (_length > 0u)
    {
        memcpy(copy,
               _bytes,
               _length);
    }

    copy[_length] = '\0';

    return copy;
}

/**
 * @brief Frees every record the context holds and empties it; its options stay.
 *
 * @param[in] _context  the writer.
 */
static
void
d_internal_pdf_free_records(
    struct dj_pdf_builtin* _context
)
{
    for (size_t p = 0u; p < _context->page_count; ++p)
    {
        struct dj_pdf_builtin_page* page = &_context->pages[p];

        for (size_t i = 0u; i < page->op_count; ++i)
        {
            free(page->ops[i].text);
            free(page->ops[i].segments);
        }

        free(page->ops);
    }

    for (size_t i = 0u; i < _context->meta_count; ++i)
    {
        free(_context->meta[i].key);
        free(_context->meta[i].value);
    }

    for (size_t i = 0u; i < _context->image_count; ++i)
    {
        free(_context->images[i].samples);
    }

    free(_context->pages);
    free(_context->meta);
    free(_context->images);

    _context->pages          = NULL;
    _context->page_count     = 0u;
    _context->page_capacity  = 0u;
    _context->meta           = NULL;
    _context->meta_count     = 0u;
    _context->meta_capacity  = 0u;
    _context->images         = NULL;
    _context->image_count    = 0u;
    _context->image_capacity = 0u;

    return;
}


//==============================================================================
// 2.  THE OUTPUT BUFFER
//==============================================================================

// dj_internal_pdf_out
//   struct: bytes being written, growing as they come. A write that cannot
// grow the buffer marks it failed, and every later write does nothing.
struct dj_internal_pdf_out
{
    char*   data;
    size_t  length;
    size_t  capacity;
    int32_t failed;
};

/**
 * @brief Room for _more bytes and a terminator past the written ones.
 *
 * @param[in,out] _out   the output buffer.
 * @param[in]     _more  how many more bytes.
 * @return 1 when there is room, else 0.
 *
 * 0, marking the buffer failed, when it cannot be had.
 */
static
int32_t
d_internal_pdf_room(
    struct dj_internal_pdf_out* _out,
    size_t                      _more
)
{
    if (_out->failed)
    {
        return 0;
    }

    size_t need;  // filled before it is read
    if ( (d_ckd_add(&need,
                    _out->length,
                    _more)) ||
         (d_ckd_add(&need,
                    need,
                    (size_t)1u)) )
    {
        _out->failed = 1;

        return 0;
    }

    if (need <= _out->capacity)
    {
        return 1;
    }

    size_t next = (_out->capacity < 256u) ? 256u : _out->capacity;

    while (next < need)
    {
        if (d_ckd_mul(&next,
                      next,
                      (size_t)2u))
        {
            next = need;
        }
    }

    char* grown = (char*)realloc(_out->data,
                                 next);

    if (!grown)
    {
        _out->failed = 1;

        return 0;
    }

    _out->data     = grown;
    _out->capacity = next;

    return 1;
}

/**
 * @brief Appends _length bytes.
 *
 * @param[in,out] _out     the output buffer.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _length  its length in bytes.
 */
static
void
d_internal_pdf_put(
    struct dj_internal_pdf_out* _out,
    const void*                 _bytes,
    size_t                      _length
)
{
    if ( (_length == 0u) ||
         (!d_internal_pdf_room(_out,
                               _length)) )
    {
        return;
    }

    memcpy(_out->data + _out->length,
           _bytes,
           _length);
    _out->length += _length;

    return;
}

/**
 * @brief Appends a terminated string.
 *
 * @param[in,out] _out   the output buffer.
 * @param[in]     _text  the string, NUL-terminated.
 */
static
void
d_internal_pdf_puts(
    struct dj_internal_pdf_out* _out,
    const char*                 _text
)
{
    d_internal_pdf_put(_out,
                       _text,
                       strlen(_text));

    return;
}

/**
 * @brief Appends a number as pdf_num writes it: "%g" in the C locale.
 *
 * @param[in,out] _out    the output buffer.
 * @param[in]     _value  the number.
 */
static
void
d_internal_pdf_putnum(
    struct dj_internal_pdf_out* _out,
    double                      _value
)
{
    char   text[D_PDF_NUM_MAX + 1];  // filled before it is read
    size_t length = d_pdf_num(_value,
                              text,
                              sizeof(text));

    d_internal_pdf_put(_out,
                       text,
                       (length < sizeof(text)) ? length
                                               : (sizeof(text) - 1u));

    return;
}

/**
 * @brief Appends a size_t through a format that takes one, such as "%zu".
 *
 * @param[in,out] _out     the output buffer.
 * @param[in]     _format  a printf format that takes the one value.
 * @param[in]     _value   the value.
 */
static
void
d_internal_pdf_putsize(
    struct dj_internal_pdf_out* _out,
    const char*                 _format,
    size_t                      _value
)
{
    char text[64];  // filled before it is read
    int  length = snprintf(text,
                           sizeof(text),
                           _format,
                           _value);

    if ( (length > 0) &&
         ((size_t)length < sizeof(text)) )
    {
        d_internal_pdf_put(_out,
                           text,
                           (size_t)length);
    }

    return;
}

/**
 * @brief Appends an object number through a format that takes an int, such as
 *        "%d 0 R".
 *
 * @param[in,out] _out     the output buffer.
 * @param[in]     _format  a printf format that takes the one value.
 * @param[in]     _value   the object number.
 */
static
void
d_internal_pdf_putint(
    struct dj_internal_pdf_out* _out,
    const char*                 _format,
    int                         _value
)
{
    char text[64];  // filled before it is read
    int  length = snprintf(text,
                           sizeof(text),
                           _format,
                           _value);

    if ( (length > 0) &&
         ((size_t)length < sizeof(text)) )
    {
        d_internal_pdf_put(_out,
                           text,
                           (size_t)length);
    }

    return;
}

/**
 * @brief Appends the operators selecting _color for fill or stroke:
 *        pdf_set_color.
 *
 * @param[in,out] _out    the output buffer.
 * @param[in]     _color  the colour.
 * @param[in]     _fill   non-zero for the fill colour, 0 for the stroke.
 */
static
void
d_internal_pdf_putcolor(
    struct dj_internal_pdf_out* _out,
    const struct dj_pdf_color*  _color,
    int32_t                     _fill
)
{
    const size_t need = d_pdf_set_color(_color,
                                        _fill,
                                        NULL,
                                        0u);

    if (!d_internal_pdf_room(_out,
                             need))
    {
        return;
    }

    (void)d_pdf_set_color(_color,
                          _fill,
                          _out->data + _out->length,
                          need + 1u);
    _out->length += need;

    return;
}

/**
 * @brief Appends text escaped for a literal string: pdf_escape_text.
 *
 * @param[in,out] _out     the output buffer.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length in bytes.
 */
static
void
d_internal_pdf_putescaped(
    struct dj_internal_pdf_out* _out,
    const char*                 _text,
    size_t                      _length
)
{
    const size_t need = d_pdf_escape_text(_text,
                                          _length,
                                          NULL,
                                          0u);

    if (!d_internal_pdf_room(_out,
                             need))
    {
        return;
    }

    (void)d_pdf_escape_text(_text,
                            _length,
                            _out->data + _out->length,
                            need + 1u);
    _out->length += need;

    return;
}

/**
 * @brief Records object _number's offset and writes its "N 0 obj" marker:
 *        pdf_begin_object.
 *
 * @param[in,out] _out           the output buffer.
 * @param[out]    _offsets       the objects' byte offsets, indexed by number.
 * @param[in]     _offset_count  how many _offsets holds.
 * @param[in]     _number        the object's number.
 */
static
void
d_internal_pdf_begin_object(
    struct dj_internal_pdf_out* _out,
    size_t*                     _offsets,
    size_t                      _offset_count,
    int                         _number
)
{
    // a marker is at most an int's digits and " 0 obj\n"
    if (!d_internal_pdf_room(_out,
                             32u))
    {
        return;
    }

    size_t length = d_pdf_begin_object(_out->data,
                                       _out->capacity,
                                       _out->length,
                                       _offsets,
                                       _offset_count,
                                       (int32_t)_number);
    _out->length += length;

    return;
}


//==============================================================================
// 3.  RECORDING: THE DRAWING SLOTS
//==============================================================================

/**
 * @brief Appends _op to the last page.
 *
 * @param[in] _context  the writer.
 * @param[in] _op       the operation; what it owns passes to the page.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 *
 * 0, with what _op owns freed, when there is no page or no room.
 */
static
int32_t
d_internal_pdf_record(
    struct dj_pdf_builtin*           _context,
    const struct dj_internal_pdf_op* _op
)
{
    struct dj_pdf_builtin_page* page =
        (_context->page_count > 0u)
            ? &_context->pages[_context->page_count - 1u]
            : NULL;

    if ( (!page) ||
         (!d_internal_pdf_reserve((void**)&page->ops,
                                  &page->op_capacity,
                                  page->op_count,
                                  sizeof(struct dj_internal_pdf_op))) )
    {
        free(_op->text);
        free(_op->segments);

        return 0;
    }

    page->ops[page->op_count] = *_op;
    page->op_count++;

    return 1;
}

/**
 * @brief An operation of _kind with nothing else set: Courier at 10, black, the
 *        default paint, as the C++ DDrawOp's constructor leaves one.
 *
 * @param[in] _kind  the operation's kind.
 * @return the operation.
 */
static
struct dj_internal_pdf_op
d_internal_pdf_op_init(
    int32_t _kind
)
{
    struct dj_internal_pdf_op op;  // filled before it is read

    memset(&op,
           0,
           sizeof(op));
    op.kind      = _kind;
    op.font      = (int32_t)D_PDF_FONT_COURIER;
    op.font_size = 10.0;
    op.color     = d_pdf_color_rgb(0.0,
                                   0.0,
                                   0.0);
    op.paint     = d_pdf_paint_init();

    return op;
}

/**
 * @brief The begin_document slot: starts a document afresh.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @return 1.
 *
 * Frees what an earlier document recorded, and marks the writer open with no
 * page.
 */
static
int32_t
d_internal_pdf_begin_document(
    void* _context
)
{
    struct dj_pdf_builtin* context = (struct dj_pdf_builtin*)_context;

    d_internal_pdf_free_records(context);
    context->open      = 1;
    context->page_open = 0;

    return 1;
}

/**
 * @brief The end_page slot: closes the open page.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @return 1.
 */
static
int32_t
d_internal_pdf_end_page(
    void* _context
)
{
    ((struct dj_pdf_builtin*)_context)->page_open = 0;

    return 1;
}

/**
 * @brief The end_document slot: closes a page still open, and the document.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @return 1.
 *
 * Nothing is written here: the file is built when it is saved.
 */
static
int32_t
d_internal_pdf_end_document(
    void* _context
)
{
    struct dj_pdf_builtin* context = (struct dj_pdf_builtin*)_context;

    // close a still-open page, as the C++ writer does
    context->page_open = 0;
    context->open      = 0;

    return 1;
}

/**
 * @brief The begin_page slot: starts a page, closing one still open.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _size     the page's size, in points.
 * @return 1 on success; 0 without memory.
 */
static
int32_t
d_internal_pdf_begin_page(
    void*              _context,
    struct dj_pdf_size _size
)
{
    struct dj_pdf_builtin* context = (struct dj_pdf_builtin*)_context;

    if (!d_internal_pdf_reserve((void**)&context->pages,
                                &context->page_capacity,
                                context->page_count,
                                sizeof(struct dj_pdf_builtin_page)))
    {
        return 0;
    }

    // a page still open closes as this one opens
    struct dj_pdf_builtin_page* page = &context->pages[context->page_count];
    page->size                       = _size;
    page->ops                        = NULL;
    page->op_count                   = 0u;
    page->op_capacity                = 0u;

    context->page_count++;
    context->page_open = 1;

    return 1;
}

/**
 * @brief The draw_text slot: records a text run.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _at       where the baseline starts.
 * @param[in]     _text     the text; copied.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _font     the font; NULL for Courier at 10.
 * @param[in]     _color    the colour; NULL for black.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 */
static
int32_t
d_internal_pdf_draw_text(
    void*                      _context,
    struct dj_pdf_point        _at,
    const char*                _text,
    size_t                     _length,
    const struct dj_pdf_font*  _font,
    const struct dj_pdf_color* _color
)
{
    struct dj_internal_pdf_op op = d_internal_pdf_op_init(
                                      (int32_t)D_INTERNAL_PDF_OP_TEXT);

    if ( (!_text) &&
         (_length > 0u) )
    {
        return 0;
    }

    op.a = _at;

    if (_font)
    {
        op.font      = _font->family;
        op.font_size = _font->size;
    }

    if (_color)
    {
        op.color = *_color;
    }

    op.text        = d_internal_pdf_copy(_text,
                                         _length);
    op.text_length = _length;

    return (op.text)
        ? d_internal_pdf_record((struct dj_pdf_builtin*)_context,
                                &op)
        : 0;
}

/**
 * @brief The draw_line slot: records a line.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _from     one end.
 * @param[in]     _to       the other.
 * @param[in]     _paint    the paint; NULL for d_pdf_paint_init's.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 */
static
int32_t
d_internal_pdf_draw_line(
    void*                      _context,
    struct dj_pdf_point        _from,
    struct dj_pdf_point        _to,
    const struct dj_pdf_paint* _paint
)
{
    struct dj_internal_pdf_op op = d_internal_pdf_op_init(
                                      (int32_t)D_INTERNAL_PDF_OP_LINE);

    op.a = _from;
    op.b = _to;

    if (_paint)
    {
        op.paint = *_paint;
    }

    return d_internal_pdf_record((struct dj_pdf_builtin*)_context,
                                 &op);
}

/**
 * @brief The draw_rect slot: records a rectangle.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _rect     the rectangle.
 * @param[in]     _paint    the paint; NULL for d_pdf_paint_init's.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 */
static
int32_t
d_internal_pdf_draw_rect(
    void*                      _context,
    struct dj_pdf_rect         _rect,
    const struct dj_pdf_paint* _paint
)
{
    struct dj_internal_pdf_op op = d_internal_pdf_op_init(
                                      (int32_t)D_INTERNAL_PDF_OP_RECT);

    op.rect = _rect;

    if (_paint)
    {
        op.paint = *_paint;
    }

    return d_internal_pdf_record((struct dj_pdf_builtin*)_context,
                                 &op);
}

/**
 * @brief The draw_path slot: records a path, its segments copied.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _path     the path.
 * @param[in]     _paint    the paint; NULL for d_pdf_paint_init's.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 */
static
int32_t
d_internal_pdf_draw_path(
    void*                      _context,
    const struct dj_pdf_path*  _path,
    const struct dj_pdf_paint* _paint
)
{
    struct dj_internal_pdf_op op = d_internal_pdf_op_init(
                                      (int32_t)D_INTERNAL_PDF_OP_PATH);
    size_t                    bytes;  // filled before it is read

    if ( (!_path)                 ||
         ( (!_path->segments) &&
           (_path->count > 0u) )  ||
         (d_ckd_mul(&bytes,
                    _path->count,
                    sizeof(struct dj_pdf_path_segment))) )
    {
        return 0;
    }

    if (_paint)
    {
        op.paint = *_paint;
    }

    // the segments are the record's own; an empty path owns none
    if (bytes > 0u)
    {
        op.segments = (struct dj_pdf_path_segment*)malloc(bytes);

        if (!op.segments)
        {
            return 0;
        }

        memcpy(op.segments,
               _path->segments,
               bytes);
    }

    op.segment_count = _path->count;

    return d_internal_pdf_record((struct dj_pdf_builtin*)_context,
                                 &op);
}

/**
 * @brief The save_state slot: records a q.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 */
static
int32_t
d_internal_pdf_save_state(
    void* _context
)
{
    struct dj_internal_pdf_op op = d_internal_pdf_op_init(
                                      (int32_t)D_INTERNAL_PDF_OP_SAVE);

    return d_internal_pdf_record((struct dj_pdf_builtin*)_context,
                                 &op);
}

/**
 * @brief The restore_state slot: records a Q.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 */
static
int32_t
d_internal_pdf_restore_state(
    void* _context
)
{
    struct dj_internal_pdf_op op = d_internal_pdf_op_init(
                                      (int32_t)D_INTERNAL_PDF_OP_RESTORE);

    return d_internal_pdf_record((struct dj_pdf_builtin*)_context,
                                 &op);
}

/**
 * @brief Copies the image's samples into the image table, then records an
 *        operation that names it by index, as the C++ writer does: an image
 *        drawn twice is two image objects.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _image    the image.
 * @param[in]     _dest     where it goes, in points.
 * @return 1 on success; 0, with nothing recorded, when there is no page or no
 *         memory.
 */
static
int32_t
d_internal_pdf_draw_image(
    void*                      _context,
    const struct dj_pdf_image* _image,
    struct dj_pdf_rect         _dest
)
{
    const int32_t             kind    = (int32_t)D_INTERNAL_PDF_OP_IMAGE;
    struct dj_pdf_builtin*    context = (struct dj_pdf_builtin*)_context;
    struct dj_internal_pdf_op op      = d_internal_pdf_op_init(kind);
    size_t                    bytes   = 0u;

    // no page, an image that is not one, or no room for its record
    if ( (context->page_count == 0u)           ||
         (!d_pdf_image_is_valid(_image))       ||
         (!d_pdf_image_expected_size(_image,
                                     &bytes))  ||
         (!d_internal_pdf_reserve((void**)&context->images,
                                  &context->image_capacity,
                                  context->image_count,
                                  sizeof(struct dj_pdf_builtin_image))) )
    {
        return 0;
    }

    struct dj_pdf_builtin_image* image = &context->images[context->image_count];
    image->samples                     = (uint8_t*)malloc(bytes);

    if (!image->samples)
    {
        return 0;
    }

    memcpy(image->samples,
           _image->samples,
           bytes);
    image->width  = _image->width;
    image->height = _image->height;
    image->format = _image->format;
    image->length = bytes;

    op.image = context->image_count;
    op.rect  = _dest;

    if (!d_internal_pdf_record(context,
                               &op))
    {
        free(image->samples);

        return 0;
    }

    context->image_count++;

    return 1;
}

// dj_internal_pdf_info_keys
//   table: the information keys the writer writes, each one's friendly name
// and its PDF name, either of which a caller may give: info_key_name.
static const char* const dj_internal_pdf_info_keys[5][2] =
{
    { "title",    "Title"    }, { "author",   "Author"   },
    { "subject",  "Subject"  }, { "keywords", "Keywords" },
    { "creator",  "Creator"  }
};

/**
 * @brief A key's PDF name, by either of its names, or NULL for a key the writer
 *        does not write.
 *
 * @param[in] _key  the key, by its PDF name or the C++ one.
 * @return the PDF name, or NULL.
 */
static
const char*
d_internal_pdf_info_name(
    const char* _key
)
{
    for (size_t k = 0u; k < 5u; ++k)
    {
        if ( (strcmp(_key,
                     dj_internal_pdf_info_keys[k][0]) == 0) ||
             (strcmp(_key,
                     dj_internal_pdf_info_keys[k][1]) == 0) )
        {
            return dj_internal_pdf_info_keys[k][1];
        }
    }

    return NULL;
}

/**
 * @brief Sets a key's value, replacing a value the key had in its place, or
 *        adding the key after the others: the C++ set_metadata.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _key      the key.
 * @param[in]     _value    its value; NULL is empty.
 * @return 1 on success; 0 for a NULL key, or without memory.
 *
 * A key the writer writes is kept by its PDF name, whichever name it was given,
 * so either replaces the other; any other key is kept as given, and left out of
 * the file.
 */
static
int32_t
d_internal_pdf_set_metadata(
    void*       _context,
    const char* _key,
    const char* _value
)
{
    struct dj_pdf_builtin* context = (struct dj_pdf_builtin*)_context;
    const char*            text    = (_value) ? _value : "";

    if (!_key)
    {
        return 0;
    }

    const char* key   =
        (d_internal_pdf_info_name(_key)) ? d_internal_pdf_info_name(_key)
                                         : _key;
    char*       value = d_internal_pdf_copy(text,
                                            strlen(text));

    if (!value)
    {
        return 0;
    }

    for (size_t i = 0u; i < context->meta_count; ++i)
    {
        if (strcmp(context->meta[i].key,
                   key) == 0)
        {
            free(context->meta[i].value);
            context->meta[i].value = value;

            return 1;
        }
    }

    if (!d_internal_pdf_reserve((void**)&context->meta,
                                &context->meta_capacity,
                                context->meta_count,
                                sizeof(struct dj_pdf_builtin_meta)))
    {
        free(value);

        return 0;
    }

    context->meta[context->meta_count].key   = d_internal_pdf_copy(key,
                                                                   strlen(key));
    context->meta[context->meta_count].value = value;

    if (!context->meta[context->meta_count].key)
    {
        free(value);

        return 0;
    }

    context->meta_count++;

    return 1;
}


//==============================================================================
// 4.  CONTENT STREAMS
//==============================================================================

// dj_internal_pdf_fonts
//   struct: the distinct faces the document's text uses, Courier first:
// collect_fonts. A face's resource is /F and its place, from 1.
struct dj_internal_pdf_fonts
{
    const char* names[D_PDF_FONT_COUNT + 1];
    size_t      count;
};

/**
 * @brief The 1-based resource index of a face's name in the collected fonts; 1
 *        for a name not there.
 *
 * @param[in] _fonts  the fonts collected for the document.
 * @param[in] _name   the face's PostScript name.
 * @return the index, from 1.
 */
static
size_t
d_internal_pdf_font_index(
    const struct dj_internal_pdf_fonts* _fonts,
    const char*                         _name
)
{
    for (size_t i = 0u; i < _fonts->count; ++i)
    {
        if (strcmp(_fonts->names[i],
                   _name) == 0)
        {
            return (i + 1u);
        }
    }

    return 1u;
}

/**
 * @brief Courier, then each face the document's text uses, in the order it is
 *        first used.
 *
 * @param[in]  _context  the writer.
 * @param[out] _fonts    receives the faces.
 */
static
void
d_internal_pdf_collect_fonts(
    const struct dj_pdf_builtin*  _context,
    struct dj_internal_pdf_fonts* _fonts
)
{
    _fonts->names[0] = d_pdf_base_font_name((int32_t)D_PDF_FONT_COURIER);
    _fonts->count    = 1u;

    for (size_t p = 0u; p < _context->page_count; ++p)
    {
        const struct dj_pdf_builtin_page* page = &_context->pages[p];

        for (size_t i = 0u; i < page->op_count; ++i)
        {
            if (page->ops[i].kind != (int32_t)D_INTERNAL_PDF_OP_TEXT)
            {
                continue;
            }

            const char* name = d_pdf_base_font_name(page->ops[i].font);

            // a face is named once, and there are only fourteen
            if ( (d_internal_pdf_font_index(_fonts,
                                            name) == 1u)  &&
                 (strcmp(_fonts->names[0],
                         name) != 0)                      &&
                 (_fonts->count <= (size_t)D_PDF_FONT_COUNT) )
            {
                _fonts->names[_fonts->count] = name;
                _fonts->count++;
            }
        }
    }

    return;
}

/**
 * @brief A text run: BT, its font and size, its colour, its place as a text
 *        matrix, the escaped string, ET: emit_text_op.
 *
 * @param[in,out] _s      the content stream being written.
 * @param[in]     _op     the operation.
 * @param[in]     _fonts  the fonts collected for the document.
 */
static
void
d_internal_pdf_emit_text(
    struct dj_internal_pdf_out*         _s,
    const struct dj_internal_pdf_op*    _op,
    const struct dj_internal_pdf_fonts* _fonts
)
{
    const size_t index = d_internal_pdf_font_index(
                             _fonts,
                             d_pdf_base_font_name(_op->font));

    d_internal_pdf_puts(_s,
                        "BT\n/F");
    d_internal_pdf_putnum(_s,
                          (double)index);
    d_internal_pdf_puts(_s,
                        " ");
    d_internal_pdf_putnum(_s,
                          _op->font_size);
    d_internal_pdf_puts(_s,
                        " Tf\n");
    d_internal_pdf_putcolor(_s,
                            &_op->color,
                            1);
    d_internal_pdf_puts(_s,
                        "1 0 0 1 ");
    d_internal_pdf_putnum(_s,
                          _op->a.x);
    d_internal_pdf_puts(_s,
                        " ");
    d_internal_pdf_putnum(_s,
                          _op->a.y);
    d_internal_pdf_puts(_s,
                        " Tm\n(");
    d_internal_pdf_putescaped(_s,
                              _op->text,
                              _op->text_length);
    d_internal_pdf_puts(_s,
                        ") Tj\nET\n");

    return;
}

/**
 * @brief The fill colour, then the line width and stroke colour, as the paint
 *        asks for them: emit_paint_setup.
 *
 * @param[in,out] _s      the content stream being written.
 * @param[in]     _paint  the paint; NULL for d_pdf_paint_init's.
 */
static
void
d_internal_pdf_emit_paint_setup(
    struct dj_internal_pdf_out* _s,
    const struct dj_pdf_paint*  _paint
)
{
    if (_paint->do_fill)
    {
        d_internal_pdf_putcolor(_s,
                                &_paint->fill,
                                1);
    }

    if (_paint->do_stroke)
    {
        d_internal_pdf_putnum(_s,
                              _paint->line_width);
        d_internal_pdf_puts(_s,
                            " w\n");
        d_internal_pdf_putcolor(_s,
                                &_paint->stroke,
                                0);
    }

    return;
}

/**
 * @brief The path-painting operator a paint implies: B, f, S or n, after a
 *        space: paint_suffix.
 *
 * @param[in] _paint  the paint; NULL for d_pdf_paint_init's.
 * @return the operator, with its leading space.
 */
static
const char*
d_internal_pdf_paint_suffix(
    const struct dj_pdf_paint* _paint
)
{
    if ( (_paint->do_fill) &&
         (_paint->do_stroke) )
    {
        return " B\n";
    }

    if (_paint->do_fill)
    {
        return " f\n";
    }

    return (_paint->do_stroke) ? " S\n" : " n\n";
}

/**
 * @brief Two numbers and an operator: "x y op\n".
 *
 * @param[in,out] _s         the content stream being written.
 * @param[in]     _p         the point.
 * @param[in]     _operator  the operator, as "m".
 */
static
void
d_internal_pdf_emit_point(
    struct dj_internal_pdf_out* _s,
    struct dj_pdf_point         _p,
    const char*                 _operator
)
{
    d_internal_pdf_putnum(_s,
                          _p.x);
    d_internal_pdf_puts(_s,
                        " ");
    d_internal_pdf_putnum(_s,
                          _p.y);
    d_internal_pdf_puts(_s,
                        _operator);

    return;
}

/**
 * @brief The construction operators of a path's segments, m, l, c and h, then
 *        the paint's: emit_path_geometry with its setup and suffix.
 *
 * @param[in,out] _s   the content stream being written.
 * @param[in]     _op  the operation.
 */
static
void
d_internal_pdf_emit_path(
    struct dj_internal_pdf_out*      _s,
    const struct dj_internal_pdf_op* _op
)
{
    d_internal_pdf_emit_paint_setup(_s,
                                    &_op->paint);

    for (size_t i = 0u; i < _op->segment_count; ++i)
    {
        const struct dj_pdf_path_segment* seg = &_op->segments[i];

        if (seg->verb == (int32_t)D_PDF_PATH_MOVE_TO)
        {
            d_internal_pdf_emit_point(_s,
                                      seg->p0,
                                      " m\n");
        }
        else if (seg->verb == (int32_t)D_PDF_PATH_LINE_TO)
        {
            d_internal_pdf_emit_point(_s,
                                      seg->p0,
                                      " l\n");
        }
        else if (seg->verb == (int32_t)D_PDF_PATH_CURVE_TO)
        {
            d_internal_pdf_emit_point(_s,
                                      seg->p0,
                                      " ");
            d_internal_pdf_emit_point(_s,
                                      seg->p1,
                                      " ");
            d_internal_pdf_emit_point(_s,
                                      seg->p2,
                                      " c\n");
        }
        else
        {
            // close, as any verb the C++ enum does not name falls to
            d_internal_pdf_puts(_s,
                                "h\n");
        }
    }

    d_internal_pdf_puts(_s,
                        d_internal_pdf_paint_suffix(&_op->paint));

    return;
}

/**
 * @brief One operation's operators: emit_op, with emit_line_op, emit_rect_op
 *        and emit_image_op in place.
 *
 * @param[in,out] _s      the content stream being written.
 * @param[in]     _op     the operation.
 * @param[in]     _fonts  the fonts collected for the document.
 */
static
void
d_internal_pdf_emit_op(
    struct dj_internal_pdf_out*         _s,
    const struct dj_internal_pdf_op*    _op,
    const struct dj_internal_pdf_fonts* _fonts
)
{
    switch (_op->kind)
    {
        case D_INTERNAL_PDF_OP_TEXT:
            d_internal_pdf_emit_text(_s,
                                     _op,
                                     _fonts);
            break;

        case D_INTERNAL_PDF_OP_LINE:
            d_internal_pdf_putnum(_s,
                                  _op->paint.line_width);
            d_internal_pdf_puts(_s,
                                " w\n");
            d_internal_pdf_putcolor(_s,
                                    &_op->paint.stroke,
                                    0);
            d_internal_pdf_emit_point(_s,
                                      _op->a,
                                      " m ");
            d_internal_pdf_emit_point(_s,
                                      _op->b,
                                      " l S\n");
            break;

        case D_INTERNAL_PDF_OP_SAVE:
            d_internal_pdf_puts(_s,
                                "q\n");
            break;

        case D_INTERNAL_PDF_OP_RESTORE:
            d_internal_pdf_puts(_s,
                                "Q\n");
            break;

        case D_INTERNAL_PDF_OP_PATH:
            d_internal_pdf_emit_path(_s,
                                     _op);
            break;

        case D_INTERNAL_PDF_OP_IMAGE:
            // the unit square mapped to the place, isolated by q and Q
            d_internal_pdf_puts(_s,
                                "q\n");
            d_internal_pdf_putnum(_s,
                                  _op->rect.width);
            d_internal_pdf_puts(_s,
                                " 0 0 ");
            d_internal_pdf_putnum(_s,
                                  _op->rect.height);
            d_internal_pdf_puts(_s,
                                " ");
            d_internal_pdf_putnum(_s,
                                  _op->rect.x);
            d_internal_pdf_puts(_s,
                                " ");
            d_internal_pdf_putnum(_s,
                                  _op->rect.y);
            d_internal_pdf_puts(_s,
                                " cm\n/Im");
            d_internal_pdf_putnum(_s,
                                  (double)_op->image);
            d_internal_pdf_puts(_s,
                                " Do\nQ\n");
            break;

        default:
            // a rectangle, as the C++ writer's default case is
            d_internal_pdf_emit_paint_setup(_s,
                                            &_op->paint);
            d_internal_pdf_putnum(_s,
                                  _op->rect.x);
            d_internal_pdf_puts(_s,
                                " ");
            d_internal_pdf_putnum(_s,
                                  _op->rect.y);
            d_internal_pdf_puts(_s,
                                " ");
            d_internal_pdf_putnum(_s,
                                  _op->rect.width);
            d_internal_pdf_puts(_s,
                                " ");
            d_internal_pdf_putnum(_s,
                                  _op->rect.height);
            d_internal_pdf_puts(_s,
                                " re");
            d_internal_pdf_puts(_s,
                                d_internal_pdf_paint_suffix(&_op->paint));
            break;
    }

    return;
}


//==============================================================================
// 5.  FLATE AND PNG'S PREDICTORS
//==============================================================================

/**
 * @brief _length bytes of _in in zlib's framing, which FlateDecode reads, at
 *        _level, into _packed: pdf_deflate.
 *
 * @param[in]  _in      the bytes.
 * @param[in]  _length  its length in bytes.
 * @param[in]  _level   the zlib level, 1 to 9.
 * @param[out] _packed  receives the compressed bytes.
 * @return 1 on success, else 0.
 *
 * 0, with _packed empty, when the build has no zlib or the kernel fails; the
 * caller then writes the stream raw.
 */
static
int32_t
d_internal_pdf_deflate(
    const char*                 _in,
    size_t                      _length,
    int32_t                     _level,
    struct dj_internal_pdf_out* _packed
)
{
    const struct dj_compress_options options = d_compress_at_level(_level);
    size_t                           bound   = 0u;
    size_t                           size    = 0u;

    _packed->length = 0u;

    // the kernel reads from a buffer, and an empty stream has none of its own
    if ( (d_compress_bound(D_CODEC_ID_ZLIB,
                           _length,
                           &options,
                           &bound) != D_PACK_STATUS_OK)  ||
         (bound == 0u)                                   ||
         (!d_internal_pdf_room(_packed,
                               bound)) )
    {
        return 0;
    }

    if (d_compress(D_CODEC_ID_ZLIB,
                   (_in) ? (const void*)_in : (const void*)"",
                   _length,
                   &options,
                   _packed->data,
                   bound,
                   &size) != D_PACK_STATUS_OK)
    {
        return 0;
    }

    _packed->length = size;

    return 1;
}

/**
 * @brief PNG's Paeth predictor: of the left, upper and upper-left bytes, the
 *        one nearest their sum less the upper-left.
 *
 * @param[in] _a  the byte to the left.
 * @param[in] _b  the byte above.
 * @param[in] _c  the byte above and to the left.
 * @return the predictor.
 */
static
unsigned
d_internal_pdf_paeth(
    unsigned _a,
    unsigned _b,
    unsigned _c
)
{
    const int p  = (int)(_a + _b) - (int)_c;
    const int pa = (p > (int)_a) ? (p - (int)_a) : ((int)_a - p);
    const int pb = (p > (int)_b) ? (p - (int)_b) : ((int)_b - p);
    const int pc = (p > (int)_c) ? (p - (int)_c) : ((int)_c - p);

    if ( (pa <= pb) &&
         (pa <= pc) )
    {
        return _a;
    }

    return (pb <= pc) ? _b : _c;
}

/**
 * @brief One row through one of PNG's five filters (0 None, 1 Sub, 2 Up, 3
 *        Average, 4 Paeth), _bpp bytes a pixel, into _out; the sum of the
 *        filtered bytes' magnitudes as signed bytes, the measure a PNG writer
 *        chooses a filter by.
 *
 * @param[in]  _filter  the filter, 0 to 4.
 * @param[in]  _row     the row.
 * @param[in]  _above   the row above; zeros for the first.
 * @param[in]  _length  the row's length in bytes.
 * @param[in]  _bpp     the bytes a pixel.
 * @param[out] _out     receives the filtered row.
 * @return the sum of the filtered bytes' magnitudes.
 */
static
unsigned long
d_internal_pdf_filter_row(
    unsigned       _filter,
    const uint8_t* _row,
    const uint8_t* _above,
    size_t         _length,
    size_t         _bpp,
    uint8_t*       _out
)
{
    unsigned long sum = 0u;

    for (size_t i = 0u; i < _length; ++i)
    {
        const unsigned a         = (i >= _bpp) ? _row[i - _bpp] : 0u;
        const unsigned b         = _above[i];
        const unsigned c         = (i >= _bpp) ? _above[i - _bpp] : 0u;
        unsigned       predicted = 0u;

        switch (_filter)
        {
            case 1u: predicted = a;                               break;
            case 2u: predicted = b;                               break;
            case 3u: predicted = (a + b) / 2u;                    break;
            case 4u: predicted = d_internal_pdf_paeth(a,
                                                      b,
                                                      c);   break;
            default: predicted = 0u;                              break;
        }

        uint8_t value = (uint8_t)(((unsigned)_row[i] - predicted) & 0xffu);
        _out[i]       = value;
        sum          += (value < 128u) ? value : (256u - value);
    }

    return sum;
}

/**
 * @brief _height rows of _width pixels, _colors bytes each, as PNG predicts
 *        them for FlateDecode's /Predictor 15, into _out: each row led by the
 *        filter that gives it the least sum, then the row through it.
 *
 * @param[in]  _samples  the samples.
 * @param[in]  _width    the pixels a row.
 * @param[in]  _height   the rows.
 * @param[in]  _colors   the bytes a pixel.
 * @param[out] _out      receives the predicted rows.
 * @return 1 on success; 0 without memory.
 *
 * pdf_png_predict, the ties going to the lower filter as they do there.
 */
static
int32_t
d_internal_pdf_predict(
    const uint8_t*              _samples,
    size_t                      _width,
    size_t                      _height,
    size_t                      _colors,
    struct dj_internal_pdf_out* _out
)
{
    const size_t stride = _width * _colors;
    uint8_t*     above  = (uint8_t*)calloc(stride,
                                           1u);
    uint8_t*     trial  = (uint8_t*)calloc(stride + 1u,
                                           1u);
    uint8_t*     best   = (uint8_t*)calloc(stride + 1u,
                                           1u);

    _out->length = 0u;

    size_t y = 0u;
    for (y = 0u;
         ( (above)  &&
           (trial)  &&
           (best)   &&
           (y < _height) );
         ++y)
    {
        const uint8_t* row   = _samples + (y * stride);
        unsigned long  least = 0u;

        for (unsigned filter = 0u; filter < 5u; ++filter)
        {
            const unsigned long sum = d_internal_pdf_filter_row(filter,
                                                                row,
                                                                above,
                                                                stride,
                                                                _colors,
                                                                trial + 1);

            if ( (filter == 0u) ||
                 (sum < least) )
            {
                uint8_t* swap = best;

                least    = sum;
                trial[0] = (uint8_t)filter;
                best     = trial;
                trial    = swap;
            }
        }

        d_internal_pdf_put(_out,
                           best,
                           stride + 1u);
        memcpy(above,
               row,
               stride);
    }

    // every row, or nothing: a buffer that was not had fails the image
    y = ( (above)  &&
          (trial)  &&
          (best)   &&
          (!_out->failed) ) ? 1u : 0u;

    free(above);
    free(trial);
    free(best);

    return (int32_t)y;
}


//==============================================================================
// 6.  IMAGES
//==============================================================================

/**
 * @brief An image's samples as its stream holds them, into _data, and the bytes
 *        a pixel and colour space to match: image_samples.
 *
 * @param[in]  _image   the image.
 * @param[out] _data    receives the samples.
 * @param[out] _colors  receives the bytes a pixel.
 * @param[out] _space   receives the colour space's name.
 *
 * Gray and RGB go as they are; RGBA is composited over white into RGB, as the
 * built-in writer emits no soft mask.
 */
static
void
d_internal_pdf_image_samples(
    const struct dj_pdf_builtin_image* _image,
    struct dj_internal_pdf_out*        _data,
    size_t*                            _colors,
    const char**                       _space
)
{
    const size_t pixels = _image->width * _image->height;

    *_colors = 3u;
    *_space  = "/DeviceRGB";

    if (_image->format == (int32_t)D_PDF_IMAGE_GRAY)
    {
        *_colors = 1u;
        *_space  = "/DeviceGray";
        d_internal_pdf_put(_data,
                           _image->samples,
                           pixels);

        return;
    }

    if (_image->format == (int32_t)D_PDF_IMAGE_RGB)
    {
        d_internal_pdf_put(_data,
                           _image->samples,
                           pixels * 3u);

        return;
    }

    for (size_t i = 0u; i < pixels; ++i)
    {
        const uint8_t* px     = &_image->samples[i * 4u];
        const unsigned a      = px[3];
        uint8_t        rgb[3] = { 0 };

        // out = src * a + white * (1 - a), all in 0..255
        for (size_t k = 0u; k < 3u; ++k)
        {
            rgb[k] = (uint8_t)((((unsigned)px[k] * a) +
                                (255u * (255u - a))) / 255u & 0xffu);
        }

        d_internal_pdf_put(_data,
                           rgb,
                           3u);
    }

    return;
}

/**
 * @brief One image XObject: emit_image_object.
 *
 * @param[in,out] _out           the output buffer.
 * @param[out]    _offsets       the objects' byte offsets, indexed by number.
 * @param[in]     _offset_count  how many _offsets holds.
 * @param[in]     _number        the object's number.
 * @param[in]     _image         the image.
 * @param[in]     _flate         non-zero to compress the stream.
 * @param[in]     _level         the zlib level, 1 to 9.
 *
 * With _flate its samples go through PNG's predictors and then Flate, and the
 * dictionary says how to undo both; without it, or where either fails, the
 * samples are written raw.
 */
static
void
d_internal_pdf_emit_image(
    struct dj_internal_pdf_out*        _out,
    size_t*                            _offsets,
    size_t                             _offset_count,
    int                                _number,
    const struct dj_pdf_builtin_image* _image,
    int32_t                            _flate,
    int32_t                            _level
)
{
    struct dj_internal_pdf_out data      = { NULL, 0u, 0u, 0 };
    struct dj_internal_pdf_out predicted = { NULL, 0u, 0u, 0 };
    struct dj_internal_pdf_out packed    = { NULL, 0u, 0u, 0 };
    size_t                     colors    = 3u;
    const char*                space     = "/DeviceRGB";

    d_internal_pdf_image_samples(_image,
                                 &data,
                                 &colors,
                                 &space);
    _out->failed |= data.failed;

    _flate = ( (_flate)                              &&
               (!data.failed)                        &&
               (d_internal_pdf_predict((const uint8_t*)data.data,
                                       _image->width,
                                       _image->height,
                                       colors,
                                       &predicted))  &&
               (d_internal_pdf_deflate(predicted.data,
                                       predicted.length,
                                       _level,
                                       &packed)) );

    d_internal_pdf_begin_object(_out,
                                _offsets,
                                _offset_count,
                                _number);
    d_internal_pdf_puts(_out,
                        "<< /Type /XObject /Subtype /Image");
    d_internal_pdf_putsize(_out,
                           " /Width %zu",
                           _image->width);
    d_internal_pdf_putsize(_out,
                           " /Height %zu",
                           _image->height);
    d_internal_pdf_puts(_out,
                        " /ColorSpace ");
    d_internal_pdf_puts(_out,
                        space);
    d_internal_pdf_puts(_out,
                        " /BitsPerComponent 8");

    if (_flate)
    {
        d_internal_pdf_puts(
            _out,
            " /Filter /FlateDecode /DecodeParms <<" " /Predictor 15");
        d_internal_pdf_putsize(_out,
                               " /Colors %zu",
                               colors);
        d_internal_pdf_putsize(_out,
                               " /BitsPerComponent 8 /Columns %zu",
                               _image->width);
        d_internal_pdf_puts(_out,
                            " >>");
    }

    d_internal_pdf_putsize(_out,
                           " /Length %zu",
                           (_flate) ? packed.length : data.length);
    d_internal_pdf_puts(_out,
                        " >>\nstream\n");
    d_internal_pdf_put(_out,
                       (_flate) ? packed.data : data.data,
                       (_flate) ? packed.length : data.length);
    d_internal_pdf_puts(_out,
                        "\nendstream\nendobj\n");

    free(data.data);
    free(predicted.data);
    free(packed.data);

    return;
}


//==============================================================================
// 7.  DOCUMENT ASSEMBLY
//==============================================================================

// dj_internal_pdf_layout
//   struct: a document's object numbering and the resource dictionaries
// every page shares: DLayout. 1 Catalog, 2 Pages, 3 Info, then the fonts,
// then the images, then a page and its content for each page.
struct dj_internal_pdf_layout
{
    struct dj_internal_pdf_fonts fonts;
    size_t                       image_count;
    size_t                       page_count;
    int32_t                      synth_page;
    int                          first_font;
    int                          first_image;
    int                          first_page;
    size_t                       total;
    struct dj_internal_pdf_out   res_fonts;
    struct dj_internal_pdf_out   res_xobjects;
};

/**
 * @brief Numbers the objects and writes the shared Font and XObject
 *        dictionaries' entries: plan_layout.
 *
 * @param[in]  _context  the writer.
 * @param[out] _layout   receives the numbering.
 * @return 1 on success; 0 when an object number would not fit an int.
 *
 * A document with no pages gets one blank letter page. 0 when an object number
 * would not fit an int.
 */
static
int32_t
d_internal_pdf_plan(
    const struct dj_pdf_builtin*   _context,
    struct dj_internal_pdf_layout* _layout
)
{
    memset(_layout,
           0,
           sizeof(*_layout));
    d_internal_pdf_collect_fonts(_context,
                                 &_layout->fonts);

    _layout->image_count = _context->image_count;
    _layout->synth_page  = (_context->page_count == 0u) ? 1 : 0;
    _layout->page_count  = (_layout->synth_page) ? 1u : _context->page_count;

    // every object number must be an int, as the C++ writer's are
    if ( (_layout->image_count > (size_t)0x3fffffff) ||
         (_layout->page_count > (size_t)0x1fffffff) )
    {
        return 0;
    }

    _layout->first_font  = 4;
    _layout->first_image = 4 + (int)_layout->fonts.count;
    _layout->first_page  = _layout->first_image + (int)_layout->image_count;
    _layout->total       = 3u + _layout->fonts.count + _layout->image_count +
                           (2u * _layout->page_count);

    for (size_t i = 0u; i < _layout->fonts.count; ++i)
    {
        d_internal_pdf_putsize(&_layout->res_fonts,
                               "/F%zu",
                               i + 1u);
        d_internal_pdf_putint(&_layout->res_fonts,
                              " %d 0 R ",
                              _layout->first_font + (int)i);
    }

    for (size_t i = 0u; i < _layout->image_count; ++i)
    {
        d_internal_pdf_putsize(&_layout->res_xobjects,
                               "/Im%zu",
                               i);
        d_internal_pdf_putint(&_layout->res_xobjects,
                              " %d 0 R ",
                              _layout->first_image + (int)i);
    }

    return ( (!_layout->res_fonts.failed) &&
             (!_layout->res_xobjects.failed) ) ? 1 : 0;
}

/**
 * @brief Objects 1, the catalog, 2, the page tree with a kid for each page, and
 *        3, the information dictionary: emit_catalog_and_tree and emit_info.
 *
 * @param[in]     _context  the writer.
 * @param[in,out] _out      the output buffer.
 * @param[out]    _offsets  the objects' byte offsets, indexed by number.
 * @param[in]     _layout   the objects' numbering.
 *
 * Each recognized key goes in with its PDF name, after the producer; an unknown
 * key is left out; the creation date comes last.
 */
static
void
d_internal_pdf_emit_head(
    const struct dj_pdf_builtin*         _context,
    struct dj_internal_pdf_out*          _out,
    size_t*                              _offsets,
    const struct dj_internal_pdf_layout* _layout
)
{
    d_internal_pdf_begin_object(_out,
                                _offsets,
                                _layout->total + 1u,
                                1);
    d_internal_pdf_puts(_out,
                        "<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
    d_internal_pdf_begin_object(_out,
                                _offsets,
                                _layout->total + 1u,
                                2);
    d_internal_pdf_puts(_out,
                        "<< /Type /Pages /Kids [");

    for (size_t i = 0u; i < _layout->page_count; ++i)
    {
        d_internal_pdf_putint(_out,
                              "%d 0 R ",
                              _layout->first_page + (int)(2u * i));
    }

    d_internal_pdf_putsize(_out,
                           "] /Count %zu >>\nendobj\n",
                           _layout->page_count);
    d_internal_pdf_begin_object(_out,
                                _offsets,
                                _layout->total + 1u,
                                3);
    d_internal_pdf_puts(_out,
                        "<< /Producer (djinterp pdf)");

    // the keys are kept by their PDF names; any other is left out
    for (size_t i = 0u; i < _context->meta_count; ++i)
    {
        const char* name = d_internal_pdf_info_name(_context->meta[i].key);

        if (name)
        {
            d_internal_pdf_puts(_out,
                                " /");
            d_internal_pdf_puts(_out,
                                name);
            d_internal_pdf_puts(_out,
                                " (");
            d_internal_pdf_putescaped(_out,
                                      _context->meta[i].value,
                                      strlen(_context->meta[i].value));
            d_internal_pdf_puts(_out,
                                ")");
        }
    }

    char date[D_PDF_DATE_MAX + 1];  // filled before it is read
    (void)d_pdf_creation_date(date,
                              sizeof(date));
    d_internal_pdf_puts(_out,
                        " /CreationDate (");
    d_internal_pdf_puts(_out,
                        date);
    d_internal_pdf_puts(_out,
                        ") >>\nendobj\n");

    // a Type1 font object for each face: emit_fonts
    for (size_t i = 0u; i < _layout->fonts.count; ++i)
    {
        d_internal_pdf_begin_object(_out,
                                    _offsets,
                                    _layout->total + 1u,
                                    _layout->first_font + (int)i);
        d_internal_pdf_puts(_out,
                            "<< /Type /Font /Subtype /Type1 " "/BaseFont /");
        d_internal_pdf_puts(_out,
                            _layout->fonts.names[i]);
        d_internal_pdf_puts(_out,
                            " /Encoding /WinAnsiEncoding >>\n" "endobj\n");
    }

    return;
}

/**
 * @brief A page's content stream object: emit_content_object.
 *
 * @param[in,out] _out           the output buffer.
 * @param[out]    _offsets       the objects' byte offsets, indexed by number.
 * @param[in]     _offset_count  how many _offsets holds.
 * @param[in]     _number        the object's number.
 * @param[in]     _content       the page's content stream.
 * @param[in]     _flate         non-zero to compress the stream.
 * @param[in]     _level         the zlib level, 1 to 9.
 *
 * With _flate it is compressed, and ends with an end-of-line before endstream,
 * as compressed bytes need; raw, it is written as it always was.
 */
static
void
d_internal_pdf_emit_content(
    struct dj_internal_pdf_out*       _out,
    size_t*                           _offsets,
    size_t                            _offset_count,
    int                               _number,
    const struct dj_internal_pdf_out* _content,
    int32_t                           _flate,
    int32_t                           _level
)
{
    struct dj_internal_pdf_out packed = { NULL, 0u, 0u, 0 };

    _flate = ( (_flate) &&
               (d_internal_pdf_deflate(_content->data,
                                       _content->length,
                                       _level,
                                       &packed)) );

    d_internal_pdf_begin_object(_out,
                                _offsets,
                                _offset_count,
                                _number);
    d_internal_pdf_putsize(_out,
                           "<< /Length %zu",
                           (_flate) ? packed.length : _content->length);
    d_internal_pdf_puts(_out,
                        (_flate) ? " /Filter /FlateDecode >>\n" : " >>\n");
    d_internal_pdf_puts(_out,
                        "stream\n");
    d_internal_pdf_put(_out,
                       (_flate) ? packed.data : _content->data,
                       (_flate) ? packed.length : _content->length);
    d_internal_pdf_puts(
        _out,
        (_flate) ? "\nendstream\nendobj\n" : "endstream\nendobj\n");

    free(packed.data);

    return;
}

/**
 * @brief Page _p's dictionary, sharing the layout's resources, and its content
 *        stream object after it: emit_page.
 *
 * @param[in]     _context  the writer.
 * @param[in,out] _out      the output buffer.
 * @param[out]    _offsets  the objects' byte offsets, indexed by number.
 * @param[in]     _layout   the objects' numbering.
 * @param[in]     _p        the page's index.
 */
static
void
d_internal_pdf_emit_page(
    const struct dj_pdf_builtin*         _context,
    struct dj_internal_pdf_out*          _out,
    size_t*                              _offsets,
    const struct dj_internal_pdf_layout* _layout,
    size_t                               _p
)
{
    const int                  page_obj = _layout->first_page + (int)(2u * _p);
    struct dj_internal_pdf_out content  = { NULL, 0u, 0u, 0 };
    struct dj_pdf_size         size     = { 612.0, 792.0 };

    if (!_layout->synth_page)
    {
        const struct dj_pdf_builtin_page* page = &_context->pages[_p];

        size = page->size;

        for (size_t i = 0u; i < page->op_count; ++i)
        {
            d_internal_pdf_emit_op(&content,
                                   &page->ops[i],
                                   &_layout->fonts);
        }
    }

    _out->failed |= content.failed;
    d_internal_pdf_begin_object(_out,
                                _offsets,
                                _layout->total + 1u,
                                page_obj);
    d_internal_pdf_puts(_out,
                        "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 ");
    d_internal_pdf_putnum(_out,
                          size.width);
    d_internal_pdf_puts(_out,
                        " ");
    d_internal_pdf_putnum(_out,
                          size.height);
    d_internal_pdf_puts(_out,
                        "] /Resources << /Font << ");
    d_internal_pdf_put(_out,
                       _layout->res_fonts.data,
                       _layout->res_fonts.length);
    d_internal_pdf_puts(_out,
                        ">>");

    if (_layout->res_xobjects.length > 0u)
    {
        d_internal_pdf_puts(_out,
                            " /XObject << ");
        d_internal_pdf_put(_out,
                           _layout->res_xobjects.data,
                           _layout->res_xobjects.length);
        d_internal_pdf_puts(_out,
                            ">>");
    }

    d_internal_pdf_putint(_out,
                          " >> /Contents %d 0 R >>\nendobj\n",
                          page_obj + 1);
    d_internal_pdf_emit_content(_out,
                                _offsets,
                                _layout->total + 1u,
                                page_obj + 1,
                                &content,
                                d_pdf_builtin_compressing(_context),
                                d_pdf_builtin_level(_context));

    free(content.data);

    return;
}

/**
 * @brief The cross-reference table from the recorded offsets, the trailer, and
 *        startxref: emit_xref_and_trailer.
 *
 * @param[in,out] _out      the output buffer.
 * @param[in]     _offsets  the objects' byte offsets, indexed by number.
 * @param[in]     _total    how many objects there are, the free one included.
 */
static
void
d_internal_pdf_emit_xref(
    struct dj_internal_pdf_out* _out,
    const size_t*               _offsets,
    size_t                      _total
)
{
    const size_t xref = _out->length;

    d_internal_pdf_putsize(_out,
                           "xref\n0 %zu\n",
                           _total + 1u);
    d_internal_pdf_puts(_out,
                        "0000000000 65535 f \n");

    for (size_t n = 1u; n <= _total; ++n)
    {
        d_internal_pdf_putsize(_out,
                               "%010zu 00000 n \n",
                               _offsets[n]);
    }

    d_internal_pdf_putsize(
        _out,
        "trailer\n<< /Size %zu /Root 1 0 R " "/Info 3 0 R >>\n",
        _total + 1u);
    d_internal_pdf_putsize(_out,
                           "startxref\n%zu\n%%%%EOF\n",
                           xref);

    return;
}

/**
 * @brief The whole file into _out: the header and its binary marker, the
 *        catalog and page tree, the information dictionary, the fonts, the
 *        images, each page with its content, then the cross-reference table:
 *        build_document.
 *
 * @param[in]  _context  the writer.
 * @param[out] _out      receives the file.
 * @return 1 on success; 0 without memory.
 *
 * 0 when memory ran out.
 */
static
int32_t
d_internal_pdf_build(
    const struct dj_pdf_builtin* _context,
    struct dj_internal_pdf_out*  _out
)
{
    size_t*       offsets = NULL;
    const int32_t flate   = d_pdf_builtin_compressing(_context);
    const int32_t level   = d_pdf_builtin_level(_context);

    struct dj_internal_pdf_layout layout;  // filled before it is read
    if (d_internal_pdf_plan(_context,
                            &layout))
    {
        offsets = (size_t*)calloc(layout.total + 1u,
                                  sizeof(size_t));
    }

    if (offsets)
    {
        d_internal_pdf_puts(_out,
                            "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n");
        d_internal_pdf_emit_head(_context,
                                 _out,
                                 offsets,
                                 &layout);

        for (size_t i = 0u; i < layout.image_count; ++i)
        {
            d_internal_pdf_emit_image(_out,
                                      offsets,
                                      layout.total + 1u,
                                      layout.first_image + (int)i,
                                      &_context->images[i],
                                      flate,
                                      level);
        }

        for (size_t i = 0u; i < layout.page_count; ++i)
        {
            d_internal_pdf_emit_page(_context,
                                     _out,
                                     offsets,
                                     &layout,
                                     i);
        }

        d_internal_pdf_emit_xref(_out,
                                 offsets,
                                 layout.total);
    }

    free(offsets);
    free(layout.res_fonts.data);
    free(layout.res_xobjects.data);

    return ( (offsets) &&
             (!_out->failed) ) ? 1 : 0;
}


//==============================================================================
// 8.  THE TABLE, OPTIONS AND LIFECYCLE
//==============================================================================

/**
 * @brief The capabilities slot: what the built-in writer can do.
 *
 * @param[in]  _context  the writer, as the table passes it.
 * @param[out] _out      receives the capabilities.
 * @return 1, or 0 for a NULL _out.
 *
 * d_pdf_capabilities_init, then text, vector graphics, metadata and images;
 * compression as d_pdf_builtin_compressing says.
 */
static
int32_t
d_internal_pdf_capabilities(
    void*                       _context,
    struct dj_pdf_capabilities* _out
)
{
    if (!_out)
    {
        return 0;
    }

    *_out                 = d_pdf_capabilities_init();
    _out->text            = 1;
    _out->vector_graphics = 1;
    _out->metadata        = 1;
    _out->images          = 1;
    _out->compression     = d_pdf_builtin_compressing(
                                (const struct dj_pdf_builtin*)_context);

    return 1;
}

/**
 * @brief The file to a path, through c/filesys's stream: 1 only when every byte
 *        was written and the file closed.
 *
 * @param[in] _context  the writer, as the table passes it.
 * @param[in] _path     the file's path.
 * @return 1 on success, else 0.
 */
static
int32_t
d_internal_pdf_save(
    void*       _context,
    const char* _path
)
{
    char*  bytes  = NULL;
    size_t length = 0u;

    if ( (!_path) ||
         (!d_pdf_builtin_write((const struct dj_pdf_builtin*)_context,
                               &bytes,
                               &length)) )
    {
        return 0;
    }

    FILE*   file = d_file_open_stream(_path,
                                      "wb");
    int32_t ok   = (file) ? 1 : 0;

    if (file)
    {
        ok = (fwrite(bytes,
                     1u,
                     length,
                     file) == length) ? 1 : 0;

        // a stream that fails to close has not written what it held
        if (d_file_close_stream(file) != 0)
        {
            ok = 0;
        }
    }

    free(bytes);

    return ok;
}

/**
 * @brief The table's set_compression slot: how the next document's streams
 *        are written. A value it does not know writes them raw, as the C++'s
 *        DBuiltinPdfBackend does; the level stays.
 *
 * @param[in,out] _context      the writer, as the table passes it.
 * @param[in]     _compression  an enum dj_pdf_compression.
 * @return 1.
 */
static
int32_t
d_internal_pdf_set_compression(
    void*   _context,
    int32_t _compression
)
{
    struct dj_pdf_builtin* const writer = (struct dj_pdf_builtin*)_context;
    int32_t                      known  = _compression;

    // one it does not know: raw
    if ( (_compression < 0) ||
         (_compression >= (int32_t)D_PDF_COMPRESSION_COUNT) )
    {
        known = (int32_t)D_PDF_COMPRESSION_NONE;
    }

    return d_pdf_builtin_set_compression(writer,
                                         known,
                                         writer->options.level);
}

/**
 * @brief The table's set_compression_level slot: Flate's level, 1 to 9, or
 *        0 for the build's knob; the compression stays.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 * @param[in]     _level    the level.
 * @return 1, or 0, changing nothing, for any other level.
 */
static
int32_t
d_internal_pdf_set_compression_level(
    void*   _context,
    int32_t _level
)
{
    struct dj_pdf_builtin* const writer = (struct dj_pdf_builtin*)_context;

    return d_pdf_builtin_set_compression(writer,
                                         writer->options.compression,
                                         _level);
}

/**
 * @brief The file to a stream: 1 only when the stream took every byte.
 *
 * @param[in]     _context  the writer, as the table passes it.
 * @param[in,out] _os       the stream.
 * @return 1 on success, else 0.
 */
static
int32_t
d_internal_pdf_save_to(
    void*              _context,
    struct dj_ostream* _os
)
{
    char*  bytes  = NULL;
    size_t length = 0u;

    if ( (!_os) ||
         (!d_pdf_builtin_write((const struct dj_pdf_builtin*)_context,
                               &bytes,
                               &length)) )
    {
        return 0;
    }

    int32_t ok = d_ostream_write(_os,
                                 bytes,
                                 length);

    free(bytes);

    return (ok) ? 1 : 0;
}

/**
 * @brief The destroy slot: d_pdf_builtin_dispose.
 *
 * @param[in,out] _context  the writer, as the table passes it.
 */
static
void
d_internal_pdf_destroy(
    void* _context
)
{
    d_pdf_builtin_dispose((struct dj_pdf_builtin*)_context);

    return;
}

/*
d_pdf_builtin_options_init
  The compression the build chooses, and level 0, which is the build's level.
*/
struct dj_pdf_builtin_options
d_pdf_builtin_options_init(void)
{
    struct dj_pdf_builtin_options options =
        {
            .compression = (int32_t)D_PDF_COMPRESSION_BY_DEFAULT,
            .level       = 0
        };

    return options;
}

/*
d_pdf_builtin_options_valid
  A range check of each field; NULL options are the defaults, which are valid.
*/
int32_t
d_pdf_builtin_options_valid(
    const struct dj_pdf_builtin_options* _options
)
{
    return ( (!_options) ||
             ( (_options->compression >= 0)                                &&
               (_options->compression < (int32_t)D_PDF_COMPRESSION_COUNT)  &&
               (_options->level >= 0)                                      &&
               (_options->level <= 9) ) ) ? 1 : 0;
}

/*
d_pdf_builtin_init
  Checks the arguments and the options, zeroes the writer and gives it the
options, then fills the table: its size, the writer as its context, which the
facade does not own, and every slot.
*/
int32_t
d_pdf_builtin_init(
    struct dj_pdf_backend*               _backend,
    struct dj_pdf_builtin*               _context,
    const struct dj_pdf_builtin_options* _options
)
{
    if ( (!_backend)  ||
         (!_context)  ||
         (!d_pdf_builtin_options_valid(_options)) )
    {
        return 0;
    }

    memset(_context,
           0,
           sizeof(*_context));
    _context->options = (_options) ? *_options
                                   : d_pdf_builtin_options_init();

    memset(_backend,
           0,
           sizeof(*_backend));
    _backend->size           = sizeof(struct dj_pdf_backend);
    _backend->context        = _context;
    _backend->owns_context   = 0;
    _backend->begin_document = d_internal_pdf_begin_document;
    _backend->end_document   = d_internal_pdf_end_document;
    _backend->begin_page     = d_internal_pdf_begin_page;
    _backend->end_page       = d_internal_pdf_end_page;
    _backend->draw_text      = d_internal_pdf_draw_text;
    _backend->draw_line      = d_internal_pdf_draw_line;
    _backend->draw_rect      = d_internal_pdf_draw_rect;
    _backend->set_metadata   = d_internal_pdf_set_metadata;
    _backend->capabilities   = d_internal_pdf_capabilities;
    _backend->save           = d_internal_pdf_save;
    _backend->save_state     = d_internal_pdf_save_state;
    _backend->restore_state  = d_internal_pdf_restore_state;
    _backend->destroy        = d_internal_pdf_destroy;
    _backend->save_to        = d_internal_pdf_save_to;
    _backend->draw_path      = d_internal_pdf_draw_path;
    _backend->draw_image     = d_internal_pdf_draw_image;

    _backend->set_compression       = d_internal_pdf_set_compression;
    _backend->set_compression_level = d_internal_pdf_set_compression_level;

    return 1;
}

/*
d_pdf_builtin_dispose
  Frees every record and marks the writer closed; its options stay.
*/
void
d_pdf_builtin_dispose(
    struct dj_pdf_builtin* _context
)
{
    if (!_context)
    {
        return;
    }

    d_internal_pdf_free_records(_context);
    _context->open      = 0;
    _context->page_open = 0;

    return;
}

/*
d_pdf_builtin_set_compression
  Checks the pair as options, then keeps it; a refused pair changes nothing.
*/
int32_t
d_pdf_builtin_set_compression(
    struct dj_pdf_builtin* _context,
    int32_t                _compression,
    int32_t                _level
)
{
    struct dj_pdf_builtin_options options = { .compression = _compression,
                                              .level       = _level };

    if ( (!_context) ||
         (!d_pdf_builtin_options_valid(&options)) )
    {
        return 0;
    }

    _context->options = options;

    return 1;
}

/*
d_pdf_builtin_compressing
  Compression is wanted when the options ask for Flate, or leave it to the build
and the build compresses; it happens only where the zlib codec is present.
*/
int32_t
d_pdf_builtin_compressing(
    const struct dj_pdf_builtin* _context
)
{
    const int32_t wanted = ( (_context) &&
                             ( (_context->options.compression ==
                                (int32_t)D_PDF_COMPRESSION_FLATE) ||
                               ( (_context->options.compression ==
                                  (int32_t)D_PDF_COMPRESSION_BY_DEFAULT) &&
                                 (D_INTERNAL_PDF_COMPRESS != 0) ) ) );

    return ( (wanted) &&
             (d_codec_can_compress(D_CODEC_ID_ZLIB) != 0) ) ? 1 : 0;
}

/*
d_pdf_builtin_level
  The options' level when it is set, else the build's.
*/
int32_t
d_pdf_builtin_level(
    const struct dj_pdf_builtin* _context
)
{
    return ( (_context) &&
             (_context->options.level > 0) )
             ? _context->options.level
             : (int32_t)D_INTERNAL_PDF_COMPRESS_LEVEL;
}

/*
d_pdf_builtin_write
  Builds the file into a buffer that grows, then terminates it and hands it to
the caller; on failure the buffer is freed and *_out is NULL.
*/
int32_t
d_pdf_builtin_write(
    const struct dj_pdf_builtin* _context,
    char**                       _out,
    size_t*                      _length
)
{
    struct dj_internal_pdf_out out = { NULL, 0u, 0u, 0 };

    if (_out)
    {
        *_out = NULL;
    }

    if ( (!_context)  ||
         (!_out)      ||
         (!_length) )
    {
        return 0;
    }

    if ( (!d_internal_pdf_build(_context,
                                &out)) ||
         (!d_internal_pdf_room(&out,
                               0u)) )
    {
        free(out.data);

        return 0;
    }

    out.data[out.length] = '\0';
    *_out                = out.data;
    *_length             = out.length;

    return 1;
}
