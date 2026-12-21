/*******************************************************************************
* djinterp [utility]                                 pdf_canvas_tests_parity.cpp
*
*   The two canvases, C's (c/util/pdf/pdf_canvas.h) and C++'s (DPdfCanvas),
* draw one file. Each document is made at random from a fixed seed - pages of
* any size and margins, paragraphs, headings, single lines, lists, text boxes,
* bands, rules, space, page breaks and tables with and without cell formats,
* in every face, colour space and alignment, with text that has double
* spaces, newlines, words too long for any line and bytes above 0x7F - and is
* drawn by both canvases in step. The cursors are compared after every call,
* so the first call on which they part is named; then the files, raw and
* compressed, byte for byte with the creation date masked. A fixed scene,
* shaped like a report, is checked the same way, and the two tiers'
* alignment values are checked to be one enum's.
*   Below C++17, the PDF module's floor, the groups are skipped; where the
* build has no zlib, the compressed comparisons are, and say why.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/pdf/pdf_canvas_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "pdf_canvas_tests.hpp"  // the suite's entry points, DTest's C face
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/dstring.h"  // d_string_free_contents
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"  // d_codec_can_compress
#include "../../../../../inc/djinterp/c/util/pdf/pdf_canvas.h"  // the C canvas
#include "../../../../../inc/djinterp/cpp/util/pdf/pdf_canvas.hpp"  // the C++ canvas


// g_canvas_suite
//   the suite being built, for the checks; set by
// d_tests_pdf_canvas_parity_block.
static dj_test_suite* g_canvas_suite = NULL;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// D_TESTS_PDF_C_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_PDF_C_CHECK(expr)                                              \
    (void)d_test_suite_check(g_canvas_suite, ((expr) ? true : false), #expr,  \
                             __FILE__, __LINE__)

// how many random documents are drawn, by each tier, each way
static const int d_tests_pdf_canvas_documents = 300;

// the two tiers' alignments are one enum's
static_assert(static_cast<int>(djinterp::DTextAlignment::left) ==
                  D_TEXT_ALIGN_LEFT,
              "left is one value in both tiers");
static_assert(static_cast<int>(djinterp::DTextAlignment::center) ==
                  D_TEXT_ALIGN_CENTER,
              "center is one value in both tiers");
static_assert(static_cast<int>(djinterp::DTextAlignment::right) ==
                  D_TEXT_ALIGN_RIGHT,
              "right is one value in both tiers");
static_assert(static_cast<int>(djinterp::DTextAlignment::justify) ==
                  D_TEXT_ALIGN_JUSTIFY,
              "justify is one value in both tiers");

/*
DTestsCanvasColor
  A colour in one of the three spaces, with four channels the space reads as
many of as it has.
*/
struct DTestsCanvasColor
{
    int    space;
    double a;
    double b;
    double c;
    double d;
};

/*
DTestsCanvasStyle
  A style, as plain values both tiers are made from.
*/
struct DTestsCanvasStyle
{
    int               font;
    double            size;
    DTestsCanvasColor color;
    int               align;
    double            leading;
    double            indent;
    double            space_after;
};

/*
DTestsCanvasTable
  A table's rows and options, as plain values.
*/
struct DTestsCanvasTable
{
    std::vector<std::vector<std::string>> rows;
    std::vector<double>                   widths;
    double                                padding;
    double                                row_height;
    DTestsCanvasStyle                     body;
    DTestsCanvasStyle                     header;
    DTestsCanvasColor                     grid;
    double                                grid_width;
    bool                                  has_header;
    bool                                  fill_header;
    DTestsCanvasColor                     header_fill;
    bool                                  has_cells;
    unsigned long long                    cells_seed;
};

/*
DTestsCanvasOp
  One call, made the same way of each tier: what kind, and everything any
kind reads.
*/
struct DTestsCanvasOp
{
    int                      kind;
    std::string              text;
    std::vector<std::string> items;
    DTestsCanvasStyle        style;
    int                      level;
    double                   x;
    double                   y;
    double                   w;
    double                   h;
    double                   padding;
    double                   width;
    bool                     border;
    bool                     default_color;
    DTestsCanvasColor        color;
    std::string              bullet;
    bool                     default_bullet;
    DTestsCanvasTable        table;
    std::string              key;
    std::string              value;
};

/*
DTestsCanvasRandom
  xorshift64: the documents' source, the same on every platform.
*/
struct DTestsCanvasRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    // a whole number in [_low, _high]
    int between(
        int _low,
        int _high
    )
    {
        return _low + static_cast<int>(
            next() % static_cast<unsigned long long>(_high - _low + 1));
    }

    // a distance on a page: mostly ordinary, sometimes zero, negative,
    // fractional or far too large
    double distance(
        double _usual
    )
    {
        switch (next() % 10u)
        {
            case 0:  return 0.0;
            case 1:  return -static_cast<double>(next() % 40u) / 3.0;
            case 2:  return _usual * 20.0;
            case 3:  return static_cast<double>(next() % 100000u) / 997.0;
            default: return _usual * (0.25 + static_cast<double>(
                                                 next() % 1000u) / 500.0);
        }
    }

    DTestsCanvasColor color()
    {
        DTestsCanvasColor k;

        k.space = static_cast<int>(next() % 3u);
        k.a     = static_cast<double>(next() % 1001u) / 1000.0;
        k.b     = static_cast<double>(next() % 1001u) / 1000.0;
        k.c     = static_cast<double>(next() % 1001u) / 1000.0;
        k.d     = static_cast<double>(next() % 1001u) / 1000.0;

        return k;
    }

    DTestsCanvasStyle style()
    {
        DTestsCanvasStyle s;

        s.font        = between(0, 13);
        s.size        = ((next() % 12u) == 0u)
                            ? distance(11.0)
                            : (6.0 + static_cast<double>(next() % 180u) / 10.0);
        s.color       = color();
        s.align       = between(0, 3);
        s.leading     = distance(14.0);
        s.indent      = ((next() % 4u) == 0u) ? distance(30.0) : 0.0;
        s.space_after = distance(6.0);

        return s;
    }

    // a word: letters mostly, sometimes bytes above 0x7F or punctuation,
    // and sometimes far too long for any line
    std::string word()
    {
        static const char letters[] =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
            ".,;:!?-()'\"";
        const int   length = ((next() % 25u) == 0u) ? between(40, 120)
                                                    : between(1, 11);
        std::string w;

        for (int i = 0; i < length; ++i)
        {
            if ((next() % 30u) == 0u)
            {
                w.push_back(static_cast<char>(between(0x80, 0xFF)));
            }
            else
            {
                w.push_back(letters[next() % (sizeof(letters) - 1u)]);
            }
        }

        return w;
    }

    // text: words with single spaces mostly, and double spaces, newlines,
    // a leading or trailing space, or nothing at all, sometimes
    std::string text()
    {
        const int   words = ((next() % 15u) == 0u) ? 0 : between(1, 40);
        std::string t;

        if ((next() % 10u) == 0u)
        {
            t.push_back(' ');
        }

        for (int i = 0; i < words; ++i)
        {
            if (i > 0)
            {
                switch (next() % 14u)
                {
                    case 0:  t += "  ";  break;
                    case 1:  t += "\n";  break;
                    case 2:  t += " \n"; break;
                    default: t += " ";   break;
                }
            }

            t += word();
        }

        if ((next() % 10u) == 0u)
        {
            t.push_back(((next() % 2u) == 0u) ? ' ' : '\n');
        }

        return t;
    }

    DTestsCanvasTable table()
    {
        DTestsCanvasTable t;
        const int         rows    = between(0, 30);
        const int         columns = between(0, 6);

        for (int r = 0; r < rows; ++r)
        {
            std::vector<std::string> row;
            const int                cells = ((next() % 6u) == 0u)
                                                 ? between(0, columns)
                                                 : columns;

            for (int c = 0; c < cells; ++c)
            {
                row.push_back(((next() % 8u) == 0u) ? text() : word());
            }

            t.rows.push_back(row);
        }

        if ((next() % 2u) == 0u)
        {
            const int given = between(1, 6);

            for (int c = 0; c < given; ++c)
            {
                t.widths.push_back(distance(80.0));
            }
        }

        t.padding     = distance(4.0);
        t.row_height  = ((next() % 10u) == 0u) ? distance(18.0)
                                               : (10.0 + between(0, 20));
        t.body        = style();
        t.header      = style();
        t.grid        = color();
        t.grid_width  = distance(0.5);
        t.has_header  = ((next() % 3u) != 0u);
        t.fill_header = ((next() % 3u) != 0u);
        t.header_fill = color();
        t.has_cells   = ((next() % 2u) == 0u);
        t.cells_seed  = next();

        return t;
    }
};

/*
d_tests_pdf_canvas_mask
  The creation date's digits made zeros, so that two writers compare.
*/
static void
d_tests_pdf_canvas_mask(
    std::string& _pdf
)
{
    const std::size_t at = _pdf.find("/CreationDate (D:");

    if (at == std::string::npos)
    {
        return;
    }

    for (std::size_t i = at + 17u; i < at + 31u; ++i)
    {
        if (i >= _pdf.size())
        {
            break;
        }

        _pdf[i] = '0';
    }

    return;
}

/*
d_tests_pdf_canvas_cpp_color
  A test colour as the C++ canvas takes it.
*/
static djinterp::DPdfColor
d_tests_pdf_canvas_cpp_color(
    const DTestsCanvasColor& _k
)
{
    djinterp::DPdfColor out(_k.a, _k.b, _k.c);

    if (_k.space == 1)
    {
        out.space = djinterp::DPdfColorSpace::cmyk;
        out.c     = _k.a;
        out.m     = _k.b;
        out.y     = _k.c;
        out.k     = _k.d;
    }
    else if (_k.space == 2)
    {
        out = djinterp::DPdfColor::device_gray(_k.a);
    }

    return out;
}

/*
d_tests_pdf_canvas_c_color
  A test colour as the C canvas takes it.
*/
static struct dj_pdf_color
d_tests_pdf_canvas_c_color(
    const DTestsCanvasColor& _k
)
{
    if (_k.space == 1)
    {
        return d_pdf_color_cmyk(_k.a, _k.b, _k.c, _k.d);
    }

    return (_k.space == 2) ? d_pdf_color_gray(_k.a)
                           : d_pdf_color_rgb(_k.a, _k.b, _k.c);
}

/*
d_tests_pdf_canvas_cpp_style
  A test style as the C++ canvas takes it.
*/
static djinterp::DCanvasStyle
d_tests_pdf_canvas_cpp_style(
    const DTestsCanvasStyle& _s
)
{
    djinterp::DCanvasStyle out;

    out.font        = djinterp::DPdfFont(
                          static_cast<djinterp::DPdfBaseFont>(_s.font),
                          _s.size);
    out.color       = d_tests_pdf_canvas_cpp_color(_s.color);
    out.align       = static_cast<djinterp::DPdfTextAlign>(_s.align);
    out.leading     = _s.leading;
    out.indent      = _s.indent;
    out.space_after = _s.space_after;

    return out;
}

/*
d_tests_pdf_canvas_c_style
  A test style as the C canvas takes it.
*/
static struct dj_pdf_canvas_style
d_tests_pdf_canvas_c_style(
    const DTestsCanvasStyle& _s
)
{
    struct dj_pdf_canvas_style out = d_pdf_canvas_style_init();

    out.font        = d_pdf_make_font(_s.font, _s.size);
    out.color       = d_tests_pdf_canvas_c_color(_s.color);
    out.align       = _s.align;
    out.leading     = _s.leading;
    out.indent      = _s.indent;
    out.space_after = _s.space_after;

    return out;
}

/*
DTestsCanvasCell
  A cell's format, as plain values both tiers are made from: decided by the
table's seed and the cell's place alone.
*/
struct DTestsCanvasCell
{
    bool              has_fill;
    bool              has_text_color;
    bool              has_align;
    bool              has_font;
    DTestsCanvasColor fill;
    DTestsCanvasColor text_color;
    int               align;
    int               font;
    double            size;
};

/*
d_tests_pdf_canvas_cell
  The format of the cell at a row and column of the table with a seed.
*/
static DTestsCanvasCell
d_tests_pdf_canvas_cell(
    unsigned long long _seed,
    std::size_t        _row,
    std::size_t        _column
)
{
    DTestsCanvasRandom random;
    DTestsCanvasCell   cell;

    random.state = (_seed ^ (static_cast<unsigned long long>(_row) *
                             0x9E3779B97F4A7C15ull) ^
                    (static_cast<unsigned long long>(_column) *
                     0xC2B2AE3D27D4EB4Full)) | 1ull;
    (void)random.next();

    cell.has_fill       = ((random.next() % 2u) == 0u);
    cell.has_text_color = ((random.next() % 3u) == 0u);
    cell.has_align      = ((random.next() % 2u) == 0u);
    cell.has_font       = ((random.next() % 4u) == 0u);
    cell.fill           = random.color();
    cell.text_color     = random.color();
    cell.align          = random.between(0, 3);
    cell.font           = random.between(0, 13);
    cell.size           =
        5.0 + (static_cast<double>(random.next() % 120u) / 10.0);

    return cell;
}

/*
d_tests_pdf_canvas_c_cells
  The C canvas's cell format function: the context is the table's seed.
*/
static struct dj_pdf_cell_format
d_tests_pdf_canvas_c_cells(
    void*       _context,
    std::size_t _row,
    std::size_t _column
)
{
    const DTestsCanvasCell cell = d_tests_pdf_canvas_cell(
        *static_cast<const unsigned long long*>(_context), _row, _column);
    struct dj_pdf_cell_format out = d_pdf_cell_format_init();

    out.has_fill       = cell.has_fill ? 1 : 0;
    out.has_text_color = cell.has_text_color ? 1 : 0;
    out.has_align      = cell.has_align ? 1 : 0;
    out.has_font       = cell.has_font ? 1 : 0;
    out.fill           = d_tests_pdf_canvas_c_color(cell.fill);
    out.text_color     = d_tests_pdf_canvas_c_color(cell.text_color);
    out.align          = cell.align;
    out.font           = d_pdf_make_font(cell.font, cell.size);

    return out;
}

/*
d_tests_pdf_canvas_op
  One random call: of the thirteen kinds, flowed text most often.
*/
static DTestsCanvasOp
d_tests_pdf_canvas_op(
    DTestsCanvasRandom& _random
)
{
    DTestsCanvasOp op;
    const int      pick = _random.between(0, 29);

    // the ordinary content comes most often: paragraphs, headings, lines,
    // lists, then the rest
    op.kind = (pick < 8)  ? 0 :
              (pick < 11) ? 1 :
              (pick < 14) ? 2 :
              (pick < 16) ? 3 :
              (pick < 18) ? 4 :
              (pick < 19) ? 5 :
              (pick < 20) ? 6 :
              (pick < 21) ? 7 :
              (pick < 23) ? 8 :
              (pick < 26) ? 9 :
              (pick < 27) ? 10 :
              (pick < 28) ? 11 : 12;

    op.text           = _random.text();
    op.style          = _random.style();
    op.level          = _random.between(-1, 5);
    op.x              = _random.distance(100.0);
    op.y              = _random.distance(300.0);
    op.w              = _random.distance(200.0);
    op.h              = _random.distance(120.0);
    op.padding        = _random.distance(6.0);
    op.width          = _random.distance(0.75);
    op.border         = ((_random.next() % 3u) != 0u);
    op.default_color  = ((_random.next() % 3u) == 0u);
    op.color          = _random.color();
    op.default_bullet = ((_random.next() % 2u) == 0u);
    op.bullet         = ((_random.next() % 2u) == 0u) ? std::string("-")
                                                      : std::string("\xB7 ");

    if (op.kind == 3)
    {
        const int count = _random.between(0, 8);

        for (int i = 0; i < count; ++i)
        {
            op.items.push_back(_random.text());
        }
    }

    if (op.kind == 9)
    {
        op.table = _random.table();
    }

    op.key   = ((_random.next() % 2u) == 0u) ? "Title" : "Author";
    op.value = _random.word();

    return op;
}

/*
DTestsCanvasPair
  The two canvases, side by side.
*/
struct DTestsCanvasPair
{
    djinterp::DPdfCanvas cpp;
    struct dj_pdf_canvas c;

    explicit DTestsCanvasPair(
        double _width,
        double _height,
        bool   _compress
    )
        : cpp(djinterp::DPdfPageSize(_width, _height)),
          c()
    {
        struct dj_pdf_builtin_options options = d_pdf_builtin_options_init();

        options.compression = _compress
                                  ? (int32_t)D_PDF_COMPRESSION_FLATE
                                  : (int32_t)D_PDF_COMPRESSION_NONE;
        cpp.document().set_compression(
            _compress ? djinterp::DPdfCompression::flate
                      : djinterp::DPdfCompression::none);
        (void)d_pdf_canvas_init_builtin(&c,
                                        d_pdf_make_size(_width, _height),
                                        &options);
    }

    ~DTestsCanvasPair()
    {
        d_pdf_canvas_dispose(&c);
    }

    DTestsCanvasPair(const DTestsCanvasPair&)            = delete;
    DTestsCanvasPair& operator=(const DTestsCanvasPair&) = delete;
};

/*
d_tests_pdf_canvas_apply
  One call made of both canvases: whether the C call said it worked.
*/
static bool
d_tests_pdf_canvas_apply(
    DTestsCanvasPair&     _pair,
    const DTestsCanvasOp& _op
)
{
    using namespace djinterp;
    const DCanvasStyle               cpp_style =
        d_tests_pdf_canvas_cpp_style(_op.style);
    const struct dj_pdf_canvas_style c_style =
        d_tests_pdf_canvas_c_style(_op.style);
    const DPdfColor                  cpp_color =
        _op.default_color ? DPdfColor::gray()
                          : d_tests_pdf_canvas_cpp_color(_op.color);
    const struct dj_pdf_color        c_color =
        d_tests_pdf_canvas_c_color(_op.color);
    int32_t                          ok = 1;

    switch (_op.kind)
    {
        case 0:
            _pair.cpp.paragraph(_op.text, cpp_style);
            ok = d_pdf_canvas_paragraph(&_pair.c, _op.text.data(),
                                        _op.text.size(), &c_style);
            break;

        case 1:
            _pair.cpp.heading(_op.text, _op.level);
            ok = d_pdf_canvas_heading(&_pair.c, _op.text.data(),
                                      _op.text.size(), _op.level);
            break;

        case 2:
            _pair.cpp.line_of(_op.text, cpp_style);
            ok = d_pdf_canvas_line_of(&_pair.c, _op.text.data(),
                                      _op.text.size(), &c_style);
            break;

        case 3:
        {
            std::vector<const char*> items;

            for (const std::string& item : _op.items)
            {
                items.push_back(item.c_str());
            }

            if (_op.default_bullet)
            {
                _pair.cpp.bullet_list(_op.items, cpp_style);
            }
            else
            {
                _pair.cpp.bullet_list(_op.items, cpp_style, _op.bullet);
            }

            ok = d_pdf_canvas_bullet_list(
                &_pair.c, items.data(), items.size(), &c_style,
                _op.default_bullet ? NULL : _op.bullet.c_str());
            break;
        }

        case 4:
            _pair.cpp.text_box(DPdfRect(_op.x, _op.y, _op.w, _op.h), _op.text,
                               cpp_style, _op.padding, _op.border, cpp_color);
            ok = d_pdf_canvas_text_box(
                &_pair.c, d_pdf_make_rect(_op.x, _op.y, _op.w, _op.h),
                _op.text.data(), _op.text.size(), &c_style, _op.padding,
                _op.border ? 1 : 0, _op.default_color ? NULL : &c_color);
            break;

        case 5:
            _pair.cpp.rule(_op.width, cpp_color);
            ok = d_pdf_canvas_rule(&_pair.c, _op.width,
                                   _op.default_color ? NULL : &c_color);
            break;

        case 6:
            _pair.cpp.vspace(_op.h);
            ok = d_pdf_canvas_vspace(&_pair.c, _op.h);
            break;

        case 7:
            _pair.cpp.page_break();
            ok = d_pdf_canvas_page_break(&_pair.c);
            break;

        case 8:
            _pair.cpp.band(_op.text, d_tests_pdf_canvas_cpp_color(_op.color),
                           cpp_style, _op.padding);
            ok = d_pdf_canvas_band(&_pair.c, _op.text.data(), _op.text.size(),
                                   &c_color, &c_style, _op.padding);
            break;

        case 9:
        {
            const DTestsCanvasTable&             t = _op.table;
            DTableOptions                        cpp_options;
            struct dj_pdf_table_options          c_options =
                d_pdf_table_options_init();
            std::vector<std::vector<const char*>> cells;
            std::vector<struct dj_pdf_table_row> rows;
            const unsigned long long             seed = t.cells_seed;

            cpp_options.column_widths = t.widths;
            cpp_options.padding       = t.padding;
            cpp_options.row_height    = t.row_height;
            cpp_options.body_style    = d_tests_pdf_canvas_cpp_style(t.body);
            cpp_options.header_style  = d_tests_pdf_canvas_cpp_style(t.header);
            cpp_options.grid_color    = d_tests_pdf_canvas_cpp_color(t.grid);
            cpp_options.grid_width    = t.grid_width;
            cpp_options.has_header    = t.has_header;
            cpp_options.fill_header   = t.fill_header;
            cpp_options.header_fill   =
                d_tests_pdf_canvas_cpp_color(t.header_fill);

            if (t.has_cells)
            {
                cpp_options.cells = [seed](std::size_t _row,
                                           std::size_t _column)
                {
                    const DTestsCanvasCell cell =
                        d_tests_pdf_canvas_cell(seed, _row, _column);
                    DCellFormat            out;

                    out.has_fill       = cell.has_fill;
                    out.has_text_color = cell.has_text_color;
                    out.has_align      = cell.has_align;
                    out.has_font       = cell.has_font;
                    out.fill           =
                        d_tests_pdf_canvas_cpp_color(cell.fill);
                    out.text_color     =
                        d_tests_pdf_canvas_cpp_color(cell.text_color);
                    out.align          =
                        static_cast<DPdfTextAlign>(cell.align);
                    out.font           = DPdfFont(
                        static_cast<DPdfBaseFont>(cell.font), cell.size);

                    return out;
                };
            }

            c_options.column_widths = t.widths.empty() ? NULL
                                                       : t.widths.data();
            c_options.column_count  = t.widths.size();
            c_options.padding       = t.padding;
            c_options.row_height    = t.row_height;
            c_options.body_style    = d_tests_pdf_canvas_c_style(t.body);
            c_options.header_style  = d_tests_pdf_canvas_c_style(t.header);
            c_options.grid_color    = d_tests_pdf_canvas_c_color(t.grid);
            c_options.grid_width    = t.grid_width;
            c_options.has_header    = t.has_header ? 1 : 0;
            c_options.fill_header   = t.fill_header ? 1 : 0;
            c_options.header_fill   = d_tests_pdf_canvas_c_color(t.header_fill);
            c_options.cells         = t.has_cells ? d_tests_pdf_canvas_c_cells
                                                  : NULL;
            c_options.cells_context = const_cast<unsigned long long*>(&seed);

            for (const std::vector<std::string>& row : t.rows)
            {
                std::vector<const char*> c_row;

                for (const std::string& cell : row)
                {
                    c_row.push_back(cell.c_str());
                }

                cells.push_back(c_row);
            }

            for (const std::vector<const char*>& row : cells)
            {
                struct dj_pdf_table_row c_row;

                c_row.cells = row.empty() ? NULL : row.data();
                c_row.count = row.size();
                rows.push_back(c_row);
            }

            _pair.cpp.table(t.rows, cpp_options);
            ok = d_pdf_canvas_table(&_pair.c, rows.empty() ? NULL : rows.data(),
                                    rows.size(), &c_options);
            break;
        }

        case 10:
            _pair.cpp.set_margins(_op.x * 0.5, _op.w * 0.25, _op.y * 0.25,
                                  _op.h * 0.5);
            d_pdf_canvas_set_margins(&_pair.c, _op.x * 0.5, _op.w * 0.25,
                                     _op.y * 0.25, _op.h * 0.5);
            break;

        case 11:
            _pair.cpp.set_page_size(DPdfPageSize(_op.w * 3.0, _op.h * 6.0));
            d_pdf_canvas_set_page_size(&_pair.c,
                                       d_pdf_make_size(_op.w * 3.0,
                                                       _op.h * 6.0));
            break;

        default:
            _pair.cpp.metadata(_op.key, _op.value);
            ok = d_pdf_canvas_set_metadata(&_pair.c, _op.key.c_str(),
                                           _op.value.c_str());
            break;
    }

    return (ok != 0);
}

/*
DTestsCanvasRun
  What drawing one document by both tiers came to.
*/
struct DTestsCanvasRun
{
    std::string cpp;
    std::string c;
    int         calls;
    int         failed;
    int         parted;
};

/*
d_tests_pdf_canvas_draw
  Draws the calls by both tiers in step on pages of a size: the masked files,
how many calls the C refused, and the first call after which the cursors
differ (-1 for none).
*/
static DTestsCanvasRun
d_tests_pdf_canvas_draw(
    const std::vector<DTestsCanvasOp>& _ops,
    double                             _width,
    double                             _height,
    bool                               _compress
)
{
    DTestsCanvasPair pair(_width, _height, _compress);
    DTestsCanvasRun  run;
    struct dj_string bytes = { 0u, NULL, 0u };

    run.calls  = 0;
    run.failed = 0;
    run.parted = -1;

    for (const DTestsCanvasOp& op : _ops)
    {
        if (!d_tests_pdf_canvas_apply(pair, op))
        {
            ++run.failed;
        }

        if ( (run.parted < 0) &&
             (pair.cpp.cursor_y() != d_pdf_canvas_cursor_y(&pair.c)) )
        {
            run.parted = run.calls;
        }

        ++run.calls;
    }

    run.cpp = pair.cpp.to_bytes();

    if (d_pdf_canvas_to_bytes(&pair.c, &bytes))
    {
        run.c.assign(bytes.text, bytes.size);
    }
    else
    {
        run.c = "(refused)";
    }

    d_string_free_contents(&bytes);
    d_tests_pdf_canvas_mask(run.cpp);
    d_tests_pdf_canvas_mask(run.c);

    return run;
}

/*
d_tests_pdf_canvas_first_difference
  Where two strings first differ, or their shorter length.
*/
static std::size_t
d_tests_pdf_canvas_first_difference(
    const std::string& _a,
    const std::string& _b
)
{
    std::size_t i = 0;

    while ( (i < _a.size())  &&
            (i < _b.size())  &&
            (_a[i] == _b[i]) )
    {
        ++i;
    }

    return i;
}

/*
d_tests_pdf_canvas_report
  Names a document that differs: its index, where the cursors parted, and
the bytes around the first difference, through the suite's note.
*/
static void
d_tests_pdf_canvas_report(
    int                    _document,
    const DTestsCanvasRun& _run
)
{
    const std::size_t at   = d_tests_pdf_canvas_first_difference(_run.cpp,
                                                                 _run.c);
    const std::size_t from = (at > 40u) ? (at - 40u) : 0u;

    // the bytes go in as arguments, never as the format: a file holds '%'
    (void)d_test_suite_note(g_canvas_suite,
                            "document %d: cursors parted after call %d; "
                            "files differ at byte %zu: C++ [%.80s] C [%.80s]",
                            _document, _run.parted, at,
                            _run.cpp.substr(from, 80u).c_str(),
                            _run.c.substr(from, 80u).c_str());

    return;
}

/*
d_tests_pdf_canvas_scene
  A report's shape: a title, an introduction justified, a band, a list, a
striped table that runs over a page, a box, a rule and a closing line.
*/
static std::vector<DTestsCanvasOp>
d_tests_pdf_canvas_scene(void)
{
    std::vector<DTestsCanvasOp> ops;
    DTestsCanvasRandom          random;
    DTestsCanvasOp              op;

    random.state = 0x5EED5CE4Eull;
    op           = d_tests_pdf_canvas_op(random);

    // the title
    op.kind  = 1;
    op.text  = "Quarterly Test Report";
    op.level = 1;
    ops.push_back(op);

    // the introduction, justified
    op.kind              = 0;
    op.text              = "Every suite in the tree ran on each platform this "
                           "quarter. The figures below give each one's "
                           "checks, how many passed, and how long it took; "
                           "the failures are listed after them, each with "
                           "the check that failed and where.";
    op.style.font        = 8;
    op.style.size        = 11.0;
    op.style.align       = 3;
    op.style.leading     = 14.0;
    op.style.indent      = 0.0;
    op.style.space_after = 6.0;
    op.style.color       = { 0, 0.0, 0.0, 0.0, 0.0 };
    ops.push_back(op);

    // a band
    op.kind    = 8;
    op.text    = "Summary";
    op.padding = 6.0;
    op.color   = { 0, 0.85, 0.9, 1.0, 0.0 };
    op.style.align = 1;
    ops.push_back(op);

    // a list
    op.kind           = 3;
    op.default_bullet = true;
    op.style.align    = 0;
    op.items          = { "1,204 suites, 48,977 checks",
                          "48,961 passed; 16 failed, in 3 suites",
                          "the slowest suite took 41.6 seconds" };
    ops.push_back(op);

    // a striped table long enough to run onto a second page
    op.kind                    = 9;
    op.table                   = DTestsCanvasTable();
    op.table.rows.push_back({ "suite", "checks", "passed", "time" });

    for (int i = 0; i < 60; ++i)
    {
        op.table.rows.push_back({ "suite_" + std::to_string(i),
                                  std::to_string(100 + i * 7),
                                  std::to_string(100 + i * 7 - (i % 9 == 0)),
                                  std::to_string(i % 13) + ".5 s" });
    }

    op.table.widths      = { 220.0, 80.0, 80.0, 80.0 };
    op.table.padding     = 4.0;
    op.table.row_height  = 18.0;
    op.table.body        = op.style;
    op.table.body.font   = 4;
    op.table.body.size   = 10.0;
    op.table.header      = op.table.body;
    op.table.header.font = 5;
    op.table.grid        = { 0, 0.5, 0.5, 0.5, 0.0 };
    op.table.grid_width  = 0.5;
    op.table.has_header  = true;
    op.table.fill_header = true;
    op.table.header_fill = { 0, 0.92, 0.92, 0.92, 0.0 };
    op.table.has_cells   = true;
    op.table.cells_seed  = 42u;
    ops.push_back(op);

    // a box, a rule and a closing line
    op.kind          = 4;
    op.text          = "Three suites failed: c_dcoord_tests (8 checks), "
                       "pdf_canvas_tests (5) and test_sync_tests (3).";
    op.x             = 300.0;
    op.y             = 100.0;
    op.w             = 250.0;
    op.h             = 80.0;
    op.padding       = 6.0;
    op.border        = true;
    op.default_color = true;
    ops.push_back(op);

    op.kind  = 5;
    op.width = 0.75;
    ops.push_back(op);

    op.kind       = 2;
    op.text       = "Generated by djinterp's test runner.";
    op.style.font = 6;
    op.style.size = 8.0;
    ops.push_back(op);

    return ops;
}

/*
d_tests_pdf_canvas_scene_group
  Tests the following:
  - the scene, raw, is one file from both tiers, of two pages or more, and
    the cursors never part
  - compressed, it is one file again, where the build has zlib
*/
static void
d_tests_pdf_canvas_scene_group(void)
{
    const std::vector<DTestsCanvasOp> ops = d_tests_pdf_canvas_scene();
    const DTestsCanvasRun             raw =
        d_tests_pdf_canvas_draw(ops, 612.0, 792.0, false);

    D_TESTS_PDF_C_CHECK(raw.failed == 0);
    D_TESTS_PDF_C_CHECK(raw.parted == -1);
    D_TESTS_PDF_C_CHECK(raw.cpp.find("/Count 2") != std::string::npos);
    D_TESTS_PDF_C_CHECK(raw.c == raw.cpp);

    if (raw.c != raw.cpp)
    {
        d_tests_pdf_canvas_report(-1, raw);
    }

    if (d_codec_can_compress(D_CODEC_ID_ZLIB))
    {
        const DTestsCanvasRun z =
            d_tests_pdf_canvas_draw(ops, 612.0, 792.0, true);

        D_TESTS_PDF_C_CHECK(z.cpp.find("/FlateDecode") != std::string::npos);
        D_TESTS_PDF_C_CHECK(z.c == z.cpp);
    }
    else
    {
        (void)d_test_suite_note(g_canvas_suite,
                                "no zlib in this build: the compressed "
                                "comparison is skipped");
    }

    return;
}

/*
d_tests_pdf_canvas_random_group
  Tests the following:
  - each random document, raw, is one file from both tiers, and the cursors
    never part; the first that differs is named, with where
  - every fifth, compressed, is one file too, where the build has zlib
  - the C refuses no call: none of the random calls is one it should refuse
*/
static void
d_tests_pdf_canvas_random_group(void)
{
    DTestsCanvasRandom random;
    int                same    = 0;
    int                sizable = 0;
    int                failed  = 0;
    int                z_same  = 0;
    int                z_all   = 0;
    bool               named   = false;
    const bool         can_zip = d_codec_can_compress(D_CODEC_ID_ZLIB);

    random.state = 0xC0FFEE5EEDull;

    for (int d = 0; d < d_tests_pdf_canvas_documents; ++d)
    {
        std::vector<DTestsCanvasOp> ops;
        const int                   count  = random.between(1, 40);
        const double                width  = 200.0 + random.between(0, 800);
        const double                height = 200.0 + random.between(0, 1000);

        for (int i = 0; i < count; ++i)
        {
            ops.push_back(d_tests_pdf_canvas_op(random));
        }

        const DTestsCanvasRun raw =
            d_tests_pdf_canvas_draw(ops, width, height, false);

        failed += raw.failed;

        if ( (raw.c == raw.cpp) &&
             (raw.parted == -1) )
        {
            ++same;
        }
        else if (!named)
        {
            d_tests_pdf_canvas_report(d, raw);
            named = true;
        }

        sizable += (raw.cpp.size() > 1000u) ? 1 : 0;

        if ( (can_zip) &&
             ((d % 5) == 0) )
        {
            const DTestsCanvasRun z =
                d_tests_pdf_canvas_draw(ops, width, height, true);

            ++z_all;
            z_same += (z.c == z.cpp) ? 1 : 0;
        }
    }

    D_TESTS_PDF_C_CHECK(same == d_tests_pdf_canvas_documents);
    D_TESTS_PDF_C_CHECK(failed == 0);
    D_TESTS_PDF_C_CHECK(sizable > d_tests_pdf_canvas_documents / 2);
    D_TESTS_PDF_C_CHECK(z_same == z_all);

    return;
}

#endif  // C++17

/*
d_tests_pdf_canvas_parity_run
  Opens a test, then runs its group, or skips it below C++17.
*/
static void
d_tests_pdf_canvas_parity_run(
    dj_test_suite* _suite,
    const char*    _name,
    const char*    _description,
    void         (*_group)(void)
)
{
    (void)d_test_suite_test(_suite, _name);
    (void)d_test_suite_describe(_suite, _description);

    if (!_group)
    {
        (void)d_test_suite_skip(_suite, "below C++17, the PDF module's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_PDF_C_GROUP
//   macro: a group, or NULL below C++17.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_TESTS_PDF_C_GROUP(group) (group)
#else
    #define D_TESTS_PDF_C_GROUP(group) NULL
#endif

/*
d_tests_pdf_canvas_parity_block
  The block for the two canvases, C's and C++'s, side by side.
*/
void
d_tests_pdf_canvas_parity_block(
    dj_test_suite* _suite
)
{
    g_canvas_suite = _suite;
    (void)d_test_suite_block(_suite, "pdf_canvas.h and pdf_canvas.hpp");

    d_tests_pdf_canvas_parity_run(_suite, "scene",
        "a report's shape is one file from both tiers, raw and compressed",
        D_TESTS_PDF_C_GROUP(d_tests_pdf_canvas_scene_group));
    d_tests_pdf_canvas_parity_run(_suite, "random",
        "random documents, every call of both canvases, are one file from "
        "both tiers, and their cursors never part",
        D_TESTS_PDF_C_GROUP(d_tests_pdf_canvas_random_group));

    g_canvas_suite = NULL;

    return;
}
