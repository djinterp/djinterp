/*******************************************************************************
* djinterp [utility]                                          pdf_canvas_tests.c
*
*   The C PDF canvas (pdf_canvas.h), in DTest's C face. Its defaults; its
* setting up and releasing, borrowed and owned; the statuses it gives for a
* bad argument and for a document that refuses a call; the cursor's
* arithmetic for rules, space, boxes, bands, headings and page breaks;
* pagination, which never draws below the bottom margin; tables, whose header
* repeats on each page and which, with no columns, still take their rows'
* height; and its output, a blank page for a canvas that drew nothing. A
* backend that records each call shows what was drawn and where.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/pdf/pdf_canvas_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "pdf_canvas_tests.h"  // the suite's entry point, DTest's C face
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcmp, memcpy, memset, strlen, strstr
// djinterp
#include "../../../../../inc/djinterp/c/dstring.h"  // d_string_free_contents
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_init_string
#include "../../../../../inc/djinterp/c/util/pdf/pdf_canvas.h"  // the canvas
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


// D_TESTS_CANVAS_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_CANVAS_CHECK(expr)                                             \
    (void)d_test_suite_check(d_tests_canvas_suite, ((expr) ? 1 : 0), #expr,   \
                             __FILE__, __LINE__)

// d_tests_canvas_suite
//   the suite being built, for the checks; set by d_tests_pdf_canvas_all.
static struct dj_test_suite* d_tests_canvas_suite;

/*
d_internal_tests_canvas_about
  Whether two places are the same, but for the bits to spare that 32-bit x86
works them out with and doesn't keep.
*/
static bool
d_internal_tests_canvas_about(
    double _first,
    double _second
)
{
    const double apart = _first - _second;

    return ( (apart < 1e-9) &&
             (apart > -1e-9) );
}

// d_tests_canvas_rec
//   struct: what the recording backend saw: how many of each call, where the
// last text, line and rectangle went, the lowest text, how many texts were a
// given string, and whether text is refused.
struct d_tests_canvas_rec
{
    int32_t             pages;
    int32_t             texts;
    int32_t             lines;
    int32_t             rects;
    int32_t             metas;
    int32_t             fail_text;
    int32_t             watched_seen;
    struct dj_pdf_point last_text;
    struct dj_pdf_point line_from;
    struct dj_pdf_point line_to;
    struct dj_pdf_rect  last_rect;
    double              lowest_text;
    const char*         watched;
};

/**
 * @brief The recording backend's begin_document, end_document and end_page
 *        slot: always works.
 *
 * @param[in] _context  the record, unused.
 *
 * @return 1.
 */
static int32_t
d_tests_canvas_begin_document(
    void* _context
)
{
    (void)_context;

    return 1;
}

/**
 * @brief The recording backend's begin_page slot: counts a page.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _size     the page's size, unused.
 *
 * @return 1.
 */
static int32_t
d_tests_canvas_begin_page(
    void*              _context,
    struct dj_pdf_size _size
)
{
    struct d_tests_canvas_rec* rec = (struct d_tests_canvas_rec*)_context;

    (void)_size;
    ++rec->pages;

    return 1;
}

/**
 * @brief The recording backend's draw_text slot: counts a text and keeps
 *        where it went, or refuses it when the record says to.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _at       where the text starts.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _font     its face, unused.
 * @param[in]     _color    its colour, unused.
 *
 * @return 1, or 0 when the record's fail_text is set.
 */
static int32_t
d_tests_canvas_draw_text(
    void*                      _context,
    struct dj_pdf_point        _at,
    const char*                _text,
    size_t                     _length,
    const struct dj_pdf_font*  _font,
    const struct dj_pdf_color* _color
)
{
    struct d_tests_canvas_rec* rec = (struct d_tests_canvas_rec*)_context;

    (void)_font;
    (void)_color;

    if (rec->fail_text)
    {
        return 0;
    }

    if ( (rec->texts == 0) ||
         (_at.y < rec->lowest_text) )
    {
        rec->lowest_text = _at.y;
    }

    if ( (rec->watched != NULL)             &&
         (strlen(rec->watched) == _length)  &&
         (memcmp(rec->watched,
                 _text,
                 _length) == 0) )
    {
        ++rec->watched_seen;
    }

    ++rec->texts;
    rec->last_text = _at;

    return 1;
}

/**
 * @brief The recording backend's draw_line slot: counts a line and keeps its
 *        ends.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _from     the line's start.
 * @param[in]     _to       the line's end.
 * @param[in]     _paint    its paint, unused.
 *
 * @return 1.
 */
static int32_t
d_tests_canvas_draw_line(
    void*                      _context,
    struct dj_pdf_point        _from,
    struct dj_pdf_point        _to,
    const struct dj_pdf_paint* _paint
)
{
    struct d_tests_canvas_rec* rec = (struct d_tests_canvas_rec*)_context;

    (void)_paint;
    ++rec->lines;
    rec->line_from = _from;
    rec->line_to   = _to;

    return 1;
}

/**
 * @brief The recording backend's draw_rect slot: counts a rectangle and
 *        keeps it.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _rect     the rectangle.
 * @param[in]     _paint    its paint, unused.
 *
 * @return 1.
 */
static int32_t
d_tests_canvas_draw_rect(
    void*                      _context,
    struct dj_pdf_rect         _rect,
    const struct dj_pdf_paint* _paint
)
{
    struct d_tests_canvas_rec* rec = (struct d_tests_canvas_rec*)_context;

    (void)_paint;
    ++rec->rects;
    rec->last_rect = _rect;

    return 1;
}

/**
 * @brief The recording backend's set_metadata slot: counts an entry.
 *
 * @param[in,out] _context  the record.
 * @param[in]     _key      the entry's key, unused.
 * @param[in]     _value    its value, unused.
 *
 * @return 1.
 */
static int32_t
d_tests_canvas_set_metadata(
    void*       _context,
    const char* _key,
    const char* _value
)
{
    struct d_tests_canvas_rec* rec = (struct d_tests_canvas_rec*)_context;

    (void)_key;
    (void)_value;
    ++rec->metas;

    return 1;
}

/**
 * @brief The recording backend's capabilities slot: claims nothing.
 *
 * @param[in]  _context  the record, unused.
 * @param[out] _out      the capabilities, left as they are.
 *
 * @return 1.
 */
static int32_t
d_tests_canvas_capabilities(
    void*                       _context,
    struct dj_pdf_capabilities* _out
)
{
    (void)_context;
    (void)_out;

    return 1;
}

/**
 * @brief The recording backend's save slot: writes nothing, and works.
 *
 * @param[in] _context  the record, unused.
 * @param[in] _path     the path, unused.
 *
 * @return 1.
 */
static int32_t
d_tests_canvas_save(
    void*       _context,
    const char* _path
)
{
    (void)_context;
    (void)_path;

    return 1;
}

/**
 * @brief Fills the recording backend's table over a record, both cleared
 *        first.
 *
 * @param[out] _backend  the table.
 * @param[out] _rec      the record.
 */
static void
d_tests_canvas_table(
    struct dj_pdf_backend*     _backend,
    struct d_tests_canvas_rec* _rec
)
{
    memset(_backend,
           0,
           sizeof(*_backend));
    memset(_rec,
           0,
           sizeof(*_rec));

    _backend->size           = sizeof(*_backend);
    _backend->context        = _rec;
    _backend->begin_document = d_tests_canvas_begin_document;
    _backend->end_document   = d_tests_canvas_begin_document;
    _backend->begin_page     = d_tests_canvas_begin_page;
    _backend->end_page       = d_tests_canvas_begin_document;
    _backend->draw_text      = d_tests_canvas_draw_text;
    _backend->draw_line      = d_tests_canvas_draw_line;
    _backend->draw_rect      = d_tests_canvas_draw_rect;
    _backend->set_metadata   = d_tests_canvas_set_metadata;
    _backend->capabilities   = d_tests_canvas_capabilities;
    _backend->save           = d_tests_canvas_save;

    return;
}

/**
 * @brief Gives a US letter page's size.
 *
 * @return 612 by 792 points.
 */
static struct dj_pdf_size
d_tests_canvas_letter(void)
{
    return d_pdf_make_size(612.0, 792.0);
}

/**
 * @brief Opens a group's test in the suite, with its description.
 *
 * @param[in] _name         the test's name.
 * @param[in] _description  what it checks.
 */
static void
d_tests_canvas_open(
    const char* _name,
    const char* _description
)
{
    (void)d_test_suite_test(d_tests_canvas_suite,
                            _name);
    (void)d_test_suite_describe(d_tests_canvas_suite,
                                _description);

    return;
}

/*
d_tests_canvas_defaults_group
  Tests the following:
  - the body style is Helvetica 11 on 14, black, at the left, 6 after
  - a face's style is 1.3 times its size apart and half its size after
  - a cleared cell format changes nothing, over Helvetica 10
  - the usual table: 4 of padding, 18-point rows, a header filled, and a
    half-point grid, equal columns
*/
static void
d_tests_canvas_defaults_group(void)
{
    const struct dj_pdf_canvas_style  body   = d_pdf_canvas_style_init();
    const struct dj_pdf_canvas_style  big    = d_pdf_canvas_style_for(
        d_pdf_make_font((int32_t)D_PDF_FONT_TIMES_BOLD, 20.0));
    const struct dj_pdf_cell_format   cell   = d_pdf_cell_format_init();
    const struct dj_pdf_table_options table  = d_pdf_table_options_init();

    D_TESTS_CANVAS_CHECK(body.font.family == (int32_t)D_PDF_FONT_HELVETICA);
    D_TESTS_CANVAS_CHECK(body.font.size == 11.0);
    D_TESTS_CANVAS_CHECK(body.leading == 14.0);
    D_TESTS_CANVAS_CHECK(body.space_after == 6.0);
    D_TESTS_CANVAS_CHECK(body.indent == 0.0);
    D_TESTS_CANVAS_CHECK(body.align == (int32_t)D_TEXT_ALIGN_LEFT);
    D_TESTS_CANVAS_CHECK(body.color.r == 0.0);
    D_TESTS_CANVAS_CHECK(big.leading == 20.0 * 1.3);
    D_TESTS_CANVAS_CHECK(big.space_after == 10.0);
    D_TESTS_CANVAS_CHECK(big.font.family == (int32_t)D_PDF_FONT_TIMES_BOLD);
    D_TESTS_CANVAS_CHECK(!cell.has_fill);
    D_TESTS_CANVAS_CHECK(!cell.has_text_color);
    D_TESTS_CANVAS_CHECK(!cell.has_align);
    D_TESTS_CANVAS_CHECK(!cell.has_font);
    D_TESTS_CANVAS_CHECK(cell.font.size == 10.0);
    D_TESTS_CANVAS_CHECK(table.column_count == 0u);
    D_TESTS_CANVAS_CHECK(table.padding == 4.0);
    D_TESTS_CANVAS_CHECK(table.row_height == 18.0);
    D_TESTS_CANVAS_CHECK(table.has_header == 1);
    D_TESTS_CANVAS_CHECK(table.fill_header == 1);
    D_TESTS_CANVAS_CHECK(table.grid_width == 0.5);
    D_TESTS_CANVAS_CHECK(table.header_style.font.family ==
                         (int32_t)D_PDF_FONT_HELVETICA_BOLD);
    D_TESTS_CANVAS_CHECK(table.cells == NULL);
    D_TESTS_CANVAS_CHECK(d_text_align_is_valid(3) == 1);
    D_TESTS_CANVAS_CHECK(d_text_align_is_valid(4) == 0);
    D_TESTS_CANVAS_CHECK(strcmp(d_text_align_name(1), "center") == 0);
    D_TESTS_CANVAS_CHECK(strcmp(d_text_align_name(-1), "unknown") == 0);

    return;
}

/*
d_tests_canvas_lifecycle_group
  Tests the following:
  - a null canvas or document is refused
  - a new canvas has 54-point margins and draws nothing until asked
  - the built-in writer is refused options that are not valid
  - releasing a borrowing canvas leaves its document usable; releasing
    nothing, or twice, is harmless
*/
static void
d_tests_canvas_lifecycle_group(void)
{
    struct dj_pdf_backend         backend;  // filled by d_tests_canvas_table
    struct d_tests_canvas_rec     rec;      // filled by d_tests_canvas_table
    struct dj_pdf_document        doc;      // filled by d_pdf_document_init
    struct dj_pdf_canvas          canvas;   // filled by d_pdf_canvas_init
    struct dj_pdf_builtin_options bad = d_pdf_builtin_options_init();

    d_tests_canvas_table(&backend, &rec);
    D_TESTS_CANVAS_CHECK(d_pdf_document_init(&doc, &backend) == 1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_init(NULL, &doc,
                                           d_tests_canvas_letter()) == 0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_init(&canvas, NULL,
                                           d_tests_canvas_letter()) == 0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_init(&canvas, &doc,
                                           d_tests_canvas_letter()) == 1);
    D_TESTS_CANVAS_CHECK(canvas.margin_left == 54.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_content_width(&canvas) == 504.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_content_top(&canvas) == 738.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_content_bottom(&canvas) == 54.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_cursor_y(&canvas) == 0.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_document(&canvas) == &doc);
    D_TESTS_CANVAS_CHECK(rec.pages == 0);

    d_pdf_canvas_set_margins(&canvas, 10.0, 20.0, 30.0, 40.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_content_width(&canvas) == 582.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_content_top(&canvas) == 762.0);
    d_pdf_canvas_set_page_size(&canvas, d_pdf_make_size(300.0, 400.0));
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_content_width(&canvas) == 270.0);

    d_pdf_canvas_dispose(&canvas);
    D_TESTS_CANVAS_CHECK(d_pdf_document_add_page(&doc,
                                                 d_tests_canvas_letter()) ==
                         1);
    D_TESTS_CANVAS_CHECK(rec.pages == 1);
    d_pdf_canvas_dispose(&canvas);
    d_pdf_canvas_dispose(NULL);

    bad.compression = 99;
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_init_builtin(&canvas,
                                                   d_tests_canvas_letter(),
                                                   &bad) == 0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_init_builtin(NULL,
                                                   d_tests_canvas_letter(),
                                                   NULL) == 0);

    return;
}

/*
d_tests_canvas_status_group
  Tests the following:
  - null text with a length, a null style, a list with a null item, null
    table options, widths counted but not given, and a null string for the
    bytes are each BAD_ARGUMENT, and draw nothing
  - a document that refuses text is DOCUMENT_FAILED, and the document says
    the backend failed
  - a call that works after one that failed leaves OK
*/
static void
d_tests_canvas_status_group(void)
{
    struct dj_pdf_backend             backend;  // filled by the table
    struct d_tests_canvas_rec         rec;      // filled by the table
    struct dj_pdf_document            doc;      // filled by its init
    struct dj_pdf_canvas              canvas;   // filled by its init
    const struct dj_pdf_canvas_style  style   = d_pdf_canvas_style_init();
    struct dj_pdf_table_options       options = d_pdf_table_options_init();
    const char* const                 items[2] = { "one", NULL };

    d_tests_canvas_table(&backend, &rec);
    (void)d_pdf_document_init(&doc, &backend);
    (void)d_pdf_canvas_init(&canvas, &doc, d_tests_canvas_letter());

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_paragraph(&canvas, NULL, 5u, &style) ==
                         0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_last_status(&canvas) ==
                         (int32_t)D_PDF_CANVAS_BAD_ARGUMENT);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_paragraph(&canvas, "a", 1u, NULL) == 0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_bullet_list(&canvas, items, 2u, &style,
                                                  NULL) == 0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_last_status(&canvas) ==
                         (int32_t)D_PDF_CANVAS_BAD_ARGUMENT);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_table(&canvas, NULL, 0u, NULL) == 0);
    options.column_count = 3u;
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_table(&canvas, NULL, 0u, &options) ==
                         0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_to_bytes(&canvas, NULL) == 0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_set_metadata(&canvas, NULL, "x") == 0);
    D_TESTS_CANVAS_CHECK(rec.pages == 0);
    D_TESTS_CANVAS_CHECK(rec.texts == 0);

    // the empty text, with no pointer, is one empty line
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_paragraph(&canvas, NULL, 0u, &style) ==
                         1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_last_status(&canvas) ==
                         (int32_t)D_PDF_CANVAS_OK);
    D_TESTS_CANVAS_CHECK(rec.pages == 1);
    D_TESTS_CANVAS_CHECK(rec.texts == 1);

    rec.fail_text = 1;
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_line_of(&canvas, "refused", 7u,
                                              &style) == 0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_last_status(&canvas) ==
                         (int32_t)D_PDF_CANVAS_DOCUMENT_FAILED);
    D_TESTS_CANVAS_CHECK(d_pdf_document_last_status(&doc) ==
                         (int32_t)D_PDF_DOC_BACKEND_FAILED);

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_rule(&canvas, 1.0, NULL) == 1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_last_status(&canvas) ==
                         (int32_t)D_PDF_CANVAS_OK);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_set_metadata(&canvas, "Title", "t") ==
                         1);
    D_TESTS_CANVAS_CHECK(rec.metas == 1);

    d_pdf_canvas_dispose(&canvas);

    return;
}

/*
d_tests_canvas_cursor_group
  Tests the following:
  - a rule starts the first page, is drawn 4 points below the top across
    the margins, and moves the cursor 8
  - space moves it by the space; a text box does not move it
  - a band moves it by its lines' leading, its padding twice, and the space
    after
  - a heading at the top of a page has no space before it, and one below
    content has 0.3 of its size
  - a page break starts a page and puts the cursor at the top
*/
static void
d_tests_canvas_cursor_group(void)
{
    struct dj_pdf_backend            backend;  // filled by the table
    struct d_tests_canvas_rec        rec;      // filled by the table
    struct dj_pdf_document           doc;      // filled by its init
    struct dj_pdf_canvas             canvas;   // filled by its init
    const struct dj_pdf_canvas_style style = d_pdf_canvas_style_init();
    const struct dj_pdf_color        fill  = d_pdf_color_gray(0.9);
    double                           y     = 0.0;

    d_tests_canvas_table(&backend, &rec);
    (void)d_pdf_document_init(&doc, &backend);
    (void)d_pdf_canvas_init(&canvas, &doc, d_tests_canvas_letter());

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_rule(&canvas, 0.5, NULL) == 1);
    D_TESTS_CANVAS_CHECK(rec.pages == 1);
    D_TESTS_CANVAS_CHECK(rec.lines == 1);
    D_TESTS_CANVAS_CHECK(rec.line_from.x == 54.0);
    D_TESTS_CANVAS_CHECK(rec.line_to.x == 558.0);
    D_TESTS_CANVAS_CHECK(rec.line_from.y == 734.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_cursor_y(&canvas) == 730.0);

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_vspace(&canvas, 100.0) == 1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_cursor_y(&canvas) == 630.0);

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_text_box(&canvas,
                                               d_pdf_make_rect(300.0, 100.0,
                                                               200.0, 50.0),
                                               "boxed", 5u, &style,
                                               D_PDF_CANVAS_BOX_PADDING, 1,
                                               NULL) == 1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_cursor_y(&canvas) == 630.0);
    D_TESTS_CANVAS_CHECK(rec.rects == 1);
    D_TESTS_CANVAS_CHECK(rec.last_text.x == 306.0);
    D_TESTS_CANVAS_CHECK(rec.last_text.y == 150.0 - 6.0 - 11.0);

    // one line of text: 14 of leading, 6 of padding twice, 6 after
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_band(&canvas, "band", 4u, &fill, &style,
                                           6.0) == 1);
    D_TESTS_CANVAS_CHECK(rec.last_rect.y == 630.0 - 26.0);
    D_TESTS_CANVAS_CHECK(rec.last_rect.width == 504.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_cursor_y(&canvas) == 630.0 - 26.0 - 6.0);

    y = d_pdf_canvas_cursor_y(&canvas);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_heading(&canvas, "Below", 5u, 2) == 1);
    D_TESTS_CANVAS_CHECK(d_internal_tests_canvas_about(
                             rec.last_text.y,
                             y - (16.0 * 0.3) - 16.0));
    D_TESTS_CANVAS_CHECK(d_internal_tests_canvas_about(
                             d_pdf_canvas_cursor_y(&canvas),
                             y - (16.0 * 0.3) - 20.0 - 6.4));

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_page_break(&canvas) == 1);
    D_TESTS_CANVAS_CHECK(rec.pages == 2);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_cursor_y(&canvas) == 738.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_heading(&canvas, "Top", 3u, 1) == 1);
    D_TESTS_CANVAS_CHECK(rec.last_text.y == 738.0 - 20.0);

    d_pdf_canvas_dispose(&canvas);

    return;
}

/*
d_tests_canvas_pages_group
  Tests the following:
  - a paragraph far longer than a page runs over pages, and no line of it
    is drawn below the bottom margin
  - a single line too long for the width is cut, and is one text
*/
static void
d_tests_canvas_pages_group(void)
{
    struct dj_pdf_backend            backend;  // filled by the table
    struct d_tests_canvas_rec        rec;      // filled by the table
    struct dj_pdf_document           doc;      // filled by its init
    struct dj_pdf_canvas             canvas;   // filled by its init
    const struct dj_pdf_canvas_style style = d_pdf_canvas_style_init();
    char                             text[3000];
    size_t                           i = 0u;

    // six hundred two-letter words, which wrap to about 54 lines a page
    for (i = 0u; i < 600u; ++i)
    {
        memcpy(text + (i * 3u), "ab ", 3u);
    }

    d_tests_canvas_table(&backend, &rec);
    (void)d_pdf_document_init(&doc, &backend);
    (void)d_pdf_canvas_init(&canvas, &doc, d_pdf_make_size(200.0, 400.0));
    d_pdf_canvas_set_margins(&canvas, 20.0, 20.0, 20.0, 20.0);

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_paragraph(&canvas, text, 1800u,
                                                &style) == 1);
    D_TESTS_CANVAS_CHECK(rec.pages > 2);
    D_TESTS_CANVAS_CHECK(rec.lowest_text >= 20.0);

    rec.texts = 0;
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_line_of(&canvas, text, 1800u, &style) ==
                         1);
    D_TESTS_CANVAS_CHECK(rec.texts == 1);

    d_pdf_canvas_dispose(&canvas);

    return;
}

/*
d_tests_canvas_tables_group
  Tests the following:
  - a table of a header and 60 rows runs over pages, and its header is drawn
    again on each
  - a table with no columns draws its header's fill, with no width, and
    takes each row's height
*/
static void
d_tests_canvas_tables_group(void)
{
    struct dj_pdf_backend       backend;  // filled by the table
    struct d_tests_canvas_rec   rec;      // filled by the table
    struct dj_pdf_document      doc;      // filled by its init
    struct dj_pdf_canvas        canvas;   // filled by its init
    struct dj_pdf_table_options options = d_pdf_table_options_init();
    const char* const           header[2] = { "H1", "H2" };
    const char* const           body[2]   = { "a", "b" };
    struct dj_pdf_table_row     rows[61];
    size_t                      i     = 0u;
    int32_t                     pages = 0;
    double                      y     = 0.0;

    rows[0].cells = header;
    rows[0].count = 2u;

    for (i = 1u; i < 61u; ++i)
    {
        rows[i].cells = body;
        rows[i].count = 2u;
    }

    d_tests_canvas_table(&backend, &rec);
    (void)d_pdf_document_init(&doc, &backend);
    (void)d_pdf_canvas_init(&canvas, &doc, d_tests_canvas_letter());
    rec.watched = "H1";

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_table(&canvas, rows, 61u, &options) ==
                         1);
    pages = rec.pages;
    D_TESTS_CANVAS_CHECK(pages == 2);
    D_TESTS_CANVAS_CHECK(rec.watched_seen == pages);
    D_TESTS_CANVAS_CHECK(rec.lowest_text >= 54.0);

    // no columns: rows of no cells, and no widths
    for (i = 0u; i < 5u; ++i)
    {
        rows[i].cells = NULL;
        rows[i].count = 0u;
    }

    rec.rects = 0;
    y         = d_pdf_canvas_cursor_y(&canvas);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_table(&canvas, rows, 5u, &options) ==
                         1);
    D_TESTS_CANVAS_CHECK(rec.rects == 1);
    D_TESTS_CANVAS_CHECK(rec.last_rect.width == 0.0);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_cursor_y(&canvas) == y - (5.0 * 18.0));

    d_pdf_canvas_dispose(&canvas);

    return;
}

/*
d_tests_canvas_output_group
  Tests the following:
  - a canvas over the built-in writer that drew nothing gives a PDF of one
    blank page, appended to the string it is given
  - one that drew gives its text in the file
*/
static void
d_tests_canvas_output_group(void)
{
    struct dj_pdf_canvas             canvas;  // filled by its init
    struct dj_pdf_builtin_options    options = d_pdf_builtin_options_init();
    struct dj_string                 bytes   = { 0u, NULL, 0u };
    const struct dj_pdf_canvas_style style   = d_pdf_canvas_style_init();

    options.compression = (int32_t)D_PDF_COMPRESSION_NONE;

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_init_builtin(&canvas,
                                                   d_tests_canvas_letter(),
                                                   &options) == 1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_to_bytes(&canvas, &bytes) == 1);
    D_TESTS_CANVAS_CHECK(bytes.size > 8u);
    D_TESTS_CANVAS_CHECK( (bytes.text != NULL) &&
                          (memcmp(bytes.text, "%PDF-1.4", 8u) == 0) );
    D_TESTS_CANVAS_CHECK( (bytes.text != NULL) &&
                          (strstr(bytes.text, "/Count 1") != NULL) );
    d_string_free_contents(&bytes);
    d_pdf_canvas_dispose(&canvas);

    D_TESTS_CANVAS_CHECK(d_pdf_canvas_init_builtin(&canvas,
                                                   d_tests_canvas_letter(),
                                                   &options) == 1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_paragraph(&canvas, "Hello, canvas.",
                                                14u, &style) == 1);
    D_TESTS_CANVAS_CHECK(d_pdf_canvas_to_bytes(&canvas, &bytes) == 1);
    D_TESTS_CANVAS_CHECK( (bytes.text != NULL) &&
                          (strstr(bytes.text, "(Hello, canvas.) Tj") !=
                           NULL) );
    d_string_free_contents(&bytes);
    d_pdf_canvas_dispose(&canvas);

    return;
}

/*
d_tests_pdf_canvas_all
  Opens the module and its block, then runs every group, each as a test.
*/
void
d_tests_pdf_canvas_all(
    struct dj_test_suite* _suite
)
{
    d_tests_canvas_suite = _suite;

    (void)d_test_suite_module(_suite,
                              "pdf_canvas");
    (void)d_test_suite_describe(_suite,
                                "the C canvas's arguments, statuses, cursor "
                                "and pages, through a recording backend");
    (void)d_test_suite_block(_suite,
                             "pdf_canvas.h");

    d_tests_canvas_open("defaults",
                        "the styles', cell formats' and tables' defaults are "
                        "the C++'s");
    d_tests_canvas_defaults_group();
    d_tests_canvas_open("lifecycle",
                        "a canvas borrows or owns its document, and lets go");
    d_tests_canvas_lifecycle_group();
    d_tests_canvas_open("statuses",
                        "a bad argument and a refused call each say so, and "
                        "draw nothing");
    d_tests_canvas_status_group();
    d_tests_canvas_open("cursor",
                        "rules, space, boxes, bands, headings and breaks move "
                        "the cursor as the C++'s do");
    d_tests_canvas_cursor_group();
    d_tests_canvas_open("pages",
                        "long text runs over pages and never below the "
                        "margin");
    d_tests_canvas_pages_group();
    d_tests_canvas_open("tables",
                        "a table's header repeats on each page; one with no "
                        "columns still takes its rows' height");
    d_tests_canvas_tables_group();
    d_tests_canvas_open("output",
                        "the built-in writer's bytes come back through a "
                        "string");
    d_tests_canvas_output_group();

    d_tests_canvas_suite = NULL;

    return;
}
