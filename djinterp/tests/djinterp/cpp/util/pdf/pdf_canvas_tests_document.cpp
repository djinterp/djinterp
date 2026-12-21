/*******************************************************************************
* djinterp [utility]                               pdf_canvas_tests_document.cpp
*
*   The canvas's document renderer in C (pdf_canvas_document_renderer.h)
* against DPdfCanvasDocumentRenderer. Documents made at random from a fixed
* seed - headings with and without a style or a ground, paragraphs, key-value
* lines, rules, space of every sign, page breaks, nested lists, tables with
* headers and without, ragged and striped - with every hint the renderer
* reads (registered and unknown style names, every alignment, sizes good and
* bad, colours in "#RRGGBB" and in no form it knows, grounds, faces by family
* and flag), with a body style set or not and the zebra stripe on or off,
* give one file from both tiers, byte for byte with the creation date masked.
*   Below C++17, the PDF module's floor, the group is skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/pdf/pdf_canvas_tests_document.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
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
#include "../../../../../inc/djinterp/c/util/pdf/pdf_canvas_document_renderer.h"  // the C renderer
#include "../../../../../inc/djinterp/cpp/util/pdf/pdf_canvas_document_renderer.hpp"  // the C++ renderer


// g_document_suite
//   the suite being built, for the checks; set by
// d_tests_pdf_canvas_document_block.
static dj_test_suite* g_document_suite = NULL;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// D_TESTS_PDF_D_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_PDF_D_CHECK(expr)                                              \
    (void)d_test_suite_check(g_document_suite, ((expr) ? true : false), #expr,\
                             __FILE__, __LINE__)

// how many random documents are drawn by both tiers
static const int d_tests_pdf_d_documents = 200;

/*
DTestsPdfDRandom
  xorshift64: the documents' source, the same on every platform.
*/
struct DTestsPdfDRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    int between(
        int _low,
        int _high
    )
    {
        return _low + static_cast<int>(
            next() % static_cast<unsigned long long>(_high - _low + 1));
    }

    // words, single-spaced, sometimes none
    std::string text()
    {
        static const char letters[] =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
            ".,:;!?-()'";
        const int   words = ((next() % 10u) == 0u) ? 0 : between(1, 30);
        std::string t;

        for (int w = 0; w < words; ++w)
        {
            const int length = between(1, 10);

            if (w > 0)
            {
                t.push_back(' ');
            }

            for (int i = 0; i < length; ++i)
            {
                t.push_back(letters[next() % (sizeof(letters) - 1u)]);
            }
        }

        return t;
    }
};

// what each hint draws from; "" leaves a hint out
static const char* const d_tests_pdf_d_styles[] =
{
    "", "", "accent", "verdict.fail", "unknown.name"
};
static const char* const d_tests_pdf_d_aligns[] =
{
    "", "", "left", "center", "right", "justify", "x"
};
static const char* const d_tests_pdf_d_sizes[] =
{
    "", "", "14", "8.5", "0", "-3", "big"
};
static const char* const d_tests_pdf_d_colors[] =
{
    "", "", "#2E7D32", "#c62828", "#12345", "#GG0000", "red"
};
static const char* const d_tests_pdf_d_fonts[] =
{
    "", "", "mono", "serif", "Times", "courier", "sans"
};
static const char* const d_tests_pdf_d_flags[] =
{
    "", "", "true", "off", "1"
};

/*
DTestsPdfDBags
  The same hints in a bag of each tier.
*/
struct DTestsPdfDBags
{
    djinterp::DDocAttributes cpp;
    struct dj_doc_attributes c;

    DTestsPdfDBags()
        : cpp(),
          c()
    {
        d_doc_attributes_init(&c);
    }

    ~DTestsPdfDBags()
    {
        d_doc_attributes_free(&c);
    }

    DTestsPdfDBags(const DTestsPdfDBags&)            = delete;
    DTestsPdfDBags& operator=(const DTestsPdfDBags&) = delete;

    void maybe(
        DTestsPdfDRandom&  _random,
        const char*        _key,
        const char* const* _from,
        std::size_t        _count
    )
    {
        const char* value = _from[_random.next() % _count];

        if (value[0] != '\0')
        {
            cpp.set(_key, value);
            (void)d_doc_attributes_set(&c, _key, value);
        }
    }

    void fill(
        DTestsPdfDRandom& _random,
        bool              _ground
    )
    {
        maybe(_random, "style", d_tests_pdf_d_styles, 5u);
        maybe(_random, "align", d_tests_pdf_d_aligns, 7u);
        maybe(_random, "size", d_tests_pdf_d_sizes, 7u);
        maybe(_random, "color", d_tests_pdf_d_colors, 7u);
        maybe(_random, "font", d_tests_pdf_d_fonts, 7u);
        maybe(_random, "bold", d_tests_pdf_d_flags, 5u);
        maybe(_random, "italic", d_tests_pdf_d_flags, 5u);

        if ( (_ground) &&
             ((_random.next() % 4u) == 0u) )
        {
            maybe(_random, "background", d_tests_pdf_d_colors, 7u);
        }
    }
};

/*
d_tests_pdf_d_mask
  The creation date's digits made zeros, so that two writers compare.
*/
static void
d_tests_pdf_d_mask(
    std::string& _pdf
)
{
    const std::size_t at = _pdf.find("/CreationDate (D:");

    if (at == std::string::npos)
    {
        return;
    }

    for (std::size_t i = at + 17u; (i < at + 31u) && (i < _pdf.size()); ++i)
    {
        _pdf[i] = '0';
    }

    return;
}

/*
d_tests_pdf_d_style
  A style both tiers register: a face, a size, a colour and an alignment.
*/
static void
d_tests_pdf_d_style(
    DTestsPdfDRandom&           _random,
    djinterp::DCanvasStyle&     _cpp,
    struct dj_pdf_canvas_style& _c
)
{
    const int    font  = _random.between(0, 11);
    const double size  = 7.0 + static_cast<double>(_random.between(0, 14));
    const double r     = static_cast<double>(_random.between(0, 255)) / 255.0;
    const int    align = _random.between(0, 3);

    _cpp       = djinterp::DCanvasStyle(
        djinterp::DPdfFont(static_cast<djinterp::DPdfBaseFont>(font), size));
    _cpp.color = djinterp::DPdfColor(r, 0.2, 0.4);
    _cpp.align = static_cast<djinterp::DPdfTextAlign>(align);
    _c         = d_pdf_canvas_style_for(d_pdf_make_font(font, size));
    _c.color   = d_pdf_color_rgb(r, 0.2, 0.4);
    _c.align   = align;

    return;
}

/*
d_tests_pdf_d_draw
  One random document by both tiers: whether the files are one, and whether
every C call worked.
*/
static bool
d_tests_pdf_d_draw(
    DTestsPdfDRandom& _random,
    bool&             _calls_ok,
    std::string&      _cpp_out,
    std::string&      _c_out
)
{
    djinterp::DPdfCanvasDocumentRenderer   cpp;
    struct dj_pdf_canvas_document_renderer pdf;
    struct dj_doc_renderer                 c;
    struct dj_pdf_builtin_options          options =
        d_pdf_builtin_options_init();
    struct dj_string                       bytes = { 0u, NULL, 0u };
    const int                              calls = _random.between(1, 50);
    bool                                   ok    = true;

    options.compression = (int32_t)D_PDF_COMPRESSION_NONE;
    cpp.canvas().document().set_compression(djinterp::DPdfCompression::none);
    ok = ok && (d_pdf_canvas_document_renderer_init(
                    &pdf, &c, d_pdf_make_size(612.0, 792.0), &options) != 0);

    // two named styles, and sometimes a body style and the stripe
    {
        djinterp::DCanvasStyle     cs;
        struct dj_pdf_canvas_style ss;

        d_tests_pdf_d_style(_random, cs, ss);
        cpp.register_style("accent", cs);
        ok = ok && d_pdf_canvas_document_renderer_register_style(&pdf,
                                                                 "accent",
                                                                 &ss);
        d_tests_pdf_d_style(_random, cs, ss);
        cpp.register_style("verdict.fail", cs);
        ok = ok && d_pdf_canvas_document_renderer_register_style(
                       &pdf, "verdict.fail", &ss);

        if ((_random.next() % 3u) == 0u)
        {
            d_tests_pdf_d_style(_random, cs, ss);
            cpp.set_body_style(cs);
            d_pdf_canvas_document_renderer_set_body_style(&pdf, &ss);
        }

        if ((_random.next() % 2u) == 0u)
        {
            cpp.set_zebra(djinterp::DPdfColor(0.9, 0.9, 1.0));
            d_pdf_canvas_document_renderer_set_zebra(
                &pdf, d_pdf_color_rgb(0.9, 0.9, 1.0));
        }
    }

    for (int i = 0; i < calls; ++i)
    {
        DTestsPdfDBags    bags;
        const std::string text = _random.text();
        const int         kind = _random.between(0, 12);

        bags.fill(_random, true);

        switch (kind)
        {
            case 0:
            {
                const std::size_t level =
                    static_cast<std::size_t>(_random.between(0, 4));

                cpp.heading(level, text, bags.cpp);
                ok = ok && d_doc_render_heading(&c, level, text.data(),
                                                text.size(), &bags.c);
                break;
            }

            case 1:
            case 2:
                cpp.paragraph(text, bags.cpp);
                ok = ok && d_doc_render_paragraph(&c, text.data(),
                                                  text.size(), &bags.c);
                break;

            case 3:
            {
                const std::string value = _random.text();

                cpp.key_value(text, value, bags.cpp);
                ok = ok && d_doc_render_key_value(&c, text.data(),
                                                  text.size(), value.data(),
                                                  value.size(), &bags.c);
                break;
            }

            case 4:
                cpp.rule(bags.cpp);
                ok = ok && d_doc_render_rule(&c, &bags.c);
                break;

            case 5:
            {
                const double amount =
                    static_cast<double>(_random.between(-5, 40));

                cpp.vertical_space(amount, bags.cpp);
                ok = ok && d_doc_render_vertical_space(&c, amount, &bags.c);
                break;
            }

            case 6:
                cpp.page_break();
                ok = ok && d_doc_render_page_break(&c);
                break;

            case 7:
            {
                const bool ordered = ((_random.next() % 2u) == 0u);

                cpp.begin_list(ordered, bags.cpp);
                ok = ok && d_doc_render_begin_list(&c, ordered ? 1 : 0,
                                                   &bags.c);
                break;
            }

            case 8:
            case 9:
                cpp.list_item(text, bags.cpp);
                ok = ok && d_doc_render_list_item(&c, text.data(),
                                                  text.size(), &bags.c);
                break;

            case 10:
                cpp.end_list();
                ok = ok && d_doc_render_end_list(&c);
                break;

            default:
            {
                // a whole table: columns, ragged rows, hinted cells
                const int columns = _random.between(0, 5);
                const int rows    = _random.between(0, 30);

                cpp.begin_table(bags.cpp);
                ok = ok && d_doc_render_begin_table(&c, &bags.c);

                for (int k = 0; k < columns; ++k)
                {
                    DTestsPdfDBags    column;
                    const std::string header = _random.text().substr(0, 12);

                    column.fill(_random, true);
                    cpp.table_column(header, column.cpp);
                    ok = ok && d_doc_render_table_column(&c, header.data(),
                                                         header.size(),
                                                         &column.c);
                }

                for (int r = 0; r < rows; ++r)
                {
                    const int cells = ((_random.next() % 5u) == 0u)
                                          ? _random.between(0, 6)
                                          : columns;

                    cpp.begin_row(bags.cpp);
                    ok = ok && d_doc_render_begin_row(&c, &bags.c);

                    for (int k = 0; k < cells; ++k)
                    {
                        DTestsPdfDBags    cell;
                        const std::string value = _random.text().substr(0,
                                                                        16);

                        cell.fill(_random, true);
                        cpp.cell(value, cell.cpp);
                        ok = ok && d_doc_render_cell(&c, value.data(),
                                                     value.size(), &cell.c);
                    }

                    cpp.end_row();
                    ok = ok && d_doc_render_end_row(&c);
                }

                cpp.end_table();
                ok = ok && d_doc_render_end_table(&c);
                break;
            }
        }
    }

    _cpp_out = cpp.to_bytes();
    ok       = ok && d_pdf_canvas_document_renderer_to_bytes(&pdf, &bytes);
    _c_out.assign((bytes.text != NULL) ? bytes.text : "", bytes.size);
    d_string_free_contents(&bytes);
    d_pdf_canvas_document_renderer_free(&pdf);
    d_tests_pdf_d_mask(_cpp_out);
    d_tests_pdf_d_mask(_c_out);
    _calls_ok = ok;

    return (_cpp_out == _c_out);
}

/*
d_tests_pdf_d_documents_group
  Tests the following:
  - random documents give one file from both tiers, and no C call fails
  - most of them run over a page, and some carry a table's grid
*/
static void
d_tests_pdf_d_documents_group(void)
{
    DTestsPdfDRandom random;
    int              same     = 0;
    int              calls_ok = 0;
    int              paged    = 0;
    bool             named    = false;

    random.state = 0xD0C5EEDull;

    for (int d = 0; d < d_tests_pdf_d_documents; ++d)
    {
        std::string cpp;
        std::string c;
        bool        ok = false;

        if (d_tests_pdf_d_draw(random, ok, cpp, c))
        {
            ++same;
        }
        else if (!named)
        {
            std::size_t at = 0;

            while ( (at < cpp.size())  &&
                    (at < c.size())    &&
                    (cpp[at] == c[at]) )
            {
                ++at;
            }

            (void)d_test_suite_note(
                g_document_suite,
                "document %d differs at byte %zu: C++ [%.80s] C [%.80s]", d,
                at, cpp.substr((at > 40u) ? (at - 40u) : 0u, 80u).c_str(),
                c.substr((at > 40u) ? (at - 40u) : 0u, 80u).c_str());
            named = true;
        }

        calls_ok += ok ? 1 : 0;
        paged    += (cpp.find("/Count 1 ") == std::string::npos) ? 1 : 0;
    }

    D_TESTS_PDF_D_CHECK(same == d_tests_pdf_d_documents);
    D_TESTS_PDF_D_CHECK(calls_ok == d_tests_pdf_d_documents);
    D_TESTS_PDF_D_CHECK(paged > d_tests_pdf_d_documents / 2);

    return;
}

#endif  // C++17

/*
d_tests_pdf_canvas_document_block
  The block for the canvas's document renderer, C's against C++'s.
*/
void
d_tests_pdf_canvas_document_block(
    dj_test_suite* _suite
)
{
    g_document_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "pdf_canvas_document_renderer.h and .hpp");
    (void)d_test_suite_test(_suite, "documents");
    (void)d_test_suite_describe(_suite,
                                "random documents give one file from both "
                                "tiers' document renderers");

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    d_tests_pdf_d_documents_group();
#else
    (void)d_test_suite_skip(_suite, "below C++17, the PDF module's floor");
#endif

    g_document_suite = NULL;

    return;
}
