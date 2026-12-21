/*******************************************************************************
* djinterp [utility]                               pdf_canvas_tests_template.cpp
*
*   PDF templates and their options in C (pdf_template.h, pdf_options.h)
* against pdf_template and pdf_options. Templates made at random from a fixed
* seed - every page preset and pages of no preset, margins set or not, a body
* style or none, styles and metadata set and set again, every compression,
* one it does not know, levels good and bad - over skeletons of headings,
* paragraphs, key-value lines, rules, space, page breaks, lists, repeats and
* tables, with placeholders bound and not, give one file from both tiers,
* byte for byte with the creation date masked: rendered on a canvas the
* template makes, and into a caller's canvas between a preamble and a coda.
* Options made at random give the same font, style and text options from
* both tiers, one file through a template of each, and one document.
*   Below C++17, the PDF module's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/pdf/pdf_canvas_tests_template.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "pdf_canvas_tests.hpp"  // the suite's entry points, DTest's C face
// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::free
#include <cstring>  // std::memset
#include <map>      // std::map
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../inc/djinterp/c/util/compress/compress_common.h"  // d_codec_can_compress
#include "../../../../../inc/djinterp/c/util/pdf/pdf_options.h"  // the C options
#include "../../../../../inc/djinterp/c/util/pdf/pdf_template.h"  // the C template
#include "../../../../../inc/djinterp/cpp/util/pdf/pdf_options.hpp"  // the C++ options
#include "../../../../../inc/djinterp/cpp/util/pdf/pdf_template.hpp"  // the C++ template


// g_template_suite
//   the suite being built, for the checks; set by
// d_tests_pdf_canvas_template_block.
static dj_test_suite* g_template_suite = NULL;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// D_TESTS_PDF_T_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_PDF_T_CHECK(expr)                                              \
    (void)d_test_suite_check(g_template_suite, ((expr) ? true : false), #expr,\
                             __FILE__, __LINE__)

// how many random templates, and option sets, each group draws
static const int d_tests_pdf_t_rounds = 160;

// what a text is made of: placeholders bound and not, and words that wrap
static const char* const d_tests_pdf_t_pieces[] =
{
    "Hello ", "{title}", " {item.name} ", "{missing}", "a&b<c> (d) ",
    "the quick brown fox jumps over the lazy dog, again and again ", "x"
};

// the names of styles, as elements ask for them and templates bind them
static const char* const d_tests_pdf_t_names[] =
{
    "", "", "accent", "h", "note", "verdict.fail"
};

// metadata keys and values, each set and set again
static const char* const d_tests_pdf_t_keys[] =
{
    "Title", "Author", "Subject", "Creator", "Keywords", "X-Run"
};
static const char* const d_tests_pdf_t_values[] =
{
    "", "Report", "a (b) \\c", "T&<b>", "Lane"
};

/*
DTestsPdfTRandom
  xorshift64 with picks: the draws' source, the same on every platform.
*/
struct DTestsPdfTRandom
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

    template<std::size_t N>
    const char* pick(
        const char* const (&_from)[N]
    )
    {
        return _from[next() % N];
    }

    // up to four pieces
    std::string text()
    {
        std::string t;

        for (int i = between(0, 4); i > 0; --i)
        {
            t += pick(d_tests_pdf_t_pieces);
        }

        return t;
    }
};

/*
DTestsPdfTData
  What both tiers render with: values, and a sequence `rows` long enough to
break a page, as a map and a bag of each.
*/
struct DTestsPdfTData
{
    std::map<std::string, std::string>              values;
    std::vector<std::map<std::string, std::string>> rows;
    struct dj_doc_attributes                        c_values;
    std::vector<struct dj_doc_attributes>           c_rows;

    DTestsPdfTData()
        : values(),
          rows(),
          c_values(),
          c_rows()
    {
        values = { { "title", "T&<b>" }, { "item.name", "outer" } };

        for (int i = 0; i < 30; ++i)
        {
            std::map<std::string, std::string> row;

            row["name"] = "row " + std::to_string(i);
            row["v"]    = ((i % 4) == 0) ? "a longer cell that will wrap "
                                           "inside its column"
                                         : std::to_string(i * 7);
            rows.push_back(row);
        }

        d_doc_attributes_init(&c_values);

        for (const auto& kv : values)
        {
            (void)d_doc_attributes_set(&c_values, kv.first.c_str(),
                                       kv.second.c_str());
        }

        for (const auto& row : rows)
        {
            struct dj_doc_attributes bag;

            d_doc_attributes_init(&bag);

            for (const auto& kv : row)
            {
                (void)d_doc_attributes_set(&bag, kv.first.c_str(),
                                           kv.second.c_str());
            }

            c_rows.push_back(bag);
        }
    }

    ~DTestsPdfTData()
    {
        d_doc_attributes_free(&c_values);

        for (struct dj_doc_attributes& bag : c_rows)
        {
            d_doc_attributes_free(&bag);
        }
    }

    DTestsPdfTData(const DTestsPdfTData&)            = delete;
    DTestsPdfTData& operator=(const DTestsPdfTData&) = delete;
};

/*
d_tests_pdf_t_c_at
  The C rows' items: bindings over each row's bag.
*/
static int32_t
d_tests_pdf_t_c_at(
    void*                   _context,
    size_t                  _index,
    struct dj_doc_bindings* _item
)
{
    const std::vector<struct dj_doc_attributes>* bags =
        static_cast<const std::vector<struct dj_doc_attributes>*>(_context);

    *_item = d_doc_bindings_over_bag(&(*bags)[_index]);

    return 1;
}

/*
d_tests_pdf_t_c_sequences
  The C sequences: `rows`, and no other.
*/
static int32_t
d_tests_pdf_t_c_sequences(
    void*                   _context,
    const char*             _name,
    struct dj_doc_sequence* _out
)
{
    DTestsPdfTData* data = static_cast<DTestsPdfTData*>(_context);

    if (std::string(_name) != "rows")
    {
        return 0;
    }

    _out->count   = data->c_rows.size();
    _out->at      = d_tests_pdf_t_c_at;
    _out->context = &data->c_rows;

    return 1;
}

/*
d_tests_pdf_t_contexts
  A context of each tier over the data: its values and its rows.
*/
static void
d_tests_pdf_t_contexts(
    DTestsPdfTData&                 _data,
    djinterp::DTemplateContext&     _cpp,
    struct dj_doc_template_context& _c
)
{
    namespace dj = djinterp;
    DTestsPdfTData* data = &_data;

    std::memset(&_c, 0, sizeof(_c));
    _cpp.values = dj::map_bindings(_data.values);
    _c.values   = d_doc_bindings_over_bag(&_data.c_values);

    _cpp.sequences = [data](const std::string& _name) -> dj::DSequenceEnv
    {
        if (_name != "rows")
        {
            return dj::DSequenceEnv();
        }

        const std::vector<std::map<std::string, std::string>>* items =
            &data->rows;

        return dj::DSequenceEnv(
            [items]() -> std::size_t { return items->size(); },
            [items](std::size_t _i) -> dj::DBindingEnv
            {
                return dj::map_bindings((*items)[_i]);
            });
    };
    _c.sequences         = d_tests_pdf_t_c_sequences;
    _c.sequences_context = data;

    return;
}

/*
d_tests_pdf_t_mask
  The creation date's digits made zeros, so that two writers compare.
*/
static void
d_tests_pdf_t_mask(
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
d_tests_pdf_t_note
  Names the first byte where two files part, once per group.
*/
static void
d_tests_pdf_t_note(
    const char*        _what,
    int                _round,
    const std::string& _cpp,
    const std::string& _c,
    bool&              _named
)
{
    std::size_t at = 0u;

    if (_named)
    {
        return;
    }

    while ( (at < _cpp.size())  &&
            (at < _c.size())    &&
            (_cpp[at] == _c[at]) )
    {
        ++at;
    }

    (void)d_test_suite_note(
        g_template_suite, "%s %d differs at byte %zu: C++ [%.80s] C [%.80s]",
        _what, _round, at,
        _cpp.substr((at > 40u) ? (at - 40u) : 0u, 80u).c_str(),
        _c.substr((at > 40u) ? (at - 40u) : 0u, 80u).c_str());
    _named = true;

    return;
}

/*
d_tests_pdf_t_style
  A style of each tier: a face, a size, a colour, an alignment, a leading,
an indent and the space after.
*/
static void
d_tests_pdf_t_style(
    DTestsPdfTRandom&           _random,
    djinterp::DCanvasStyle&     _cpp,
    struct dj_pdf_canvas_style& _c
)
{
    const int    font    = _random.between(0, 11);
    const double size    = 6.0 + static_cast<double>(_random.between(0, 16));
    const double r       = static_cast<double>(_random.between(0, 255)) /
                           255.0;
    const int    align   = _random.between(0, 3);
    const double leading = 8.0 + static_cast<double>(_random.between(0, 14));
    const double indent  = 9.0 * static_cast<double>(_random.between(0, 3));
    const double after   = static_cast<double>(_random.between(0, 12));

    _cpp             = djinterp::DCanvasStyle(
        djinterp::DPdfFont(static_cast<djinterp::DPdfBaseFont>(font), size));
    _cpp.color       = djinterp::DPdfColor(r, 0.1, 0.3);
    _cpp.align       = static_cast<djinterp::DPdfTextAlign>(align);
    _cpp.leading     = leading;
    _cpp.indent      = indent;
    _cpp.space_after = after;
    _c               = d_pdf_canvas_style_for(d_pdf_make_font(font, size));
    _c.color         = d_pdf_color_rgb(r, 0.1, 0.3);
    _c.align         = align;
    _c.leading       = leading;
    _c.indent        = indent;
    _c.space_after   = after;

    return;
}

/*
d_tests_pdf_t_page
  A page of each tier: a preset, one past them (Letter), or no preset.
*/
static void
d_tests_pdf_t_page(
    DTestsPdfTRandom&       _random,
    djinterp::DPdfPageSize& _cpp,
    struct dj_pdf_size&     _c
)
{
    const int preset = _random.between(0, 7);

    if (preset == 7)
    {
        const double width  = static_cast<double>(_random.between(200, 900));
        const double height = static_cast<double>(_random.between(200, 1200));

        _cpp = djinterp::DPdfPageSize(width, height);
        _c   = d_pdf_make_size(width, height);

        return;
    }

    _cpp = djinterp::page_of_preset(
        static_cast<djinterp::pdf_page_preset>(preset));
    _c   = d_pdf_page_size(preset);

    return;
}

/*
d_tests_pdf_t_compression
  A compression, every one and one neither tier knows; and a level, good and
bad.
*/
static void
d_tests_pdf_t_compression(
    DTestsPdfTRandom& _random,
    int&              _compression,
    int&              _level
)
{
    static const int compressions[] = { 0, 0, 1, 1, 2, 2, 7 };
    static const int levels[]       = { 0, 0, 0, 1, 6, 9, -1, 12 };

    _compression = compressions[_random.next() % 7u];
    _level       = levels[_random.next() % 8u];

    return;
}

/*
DTestsPdfTPair
  A template of each tier, Letter at first.
*/
struct DTestsPdfTPair
{
    djinterp::DPdfTemplate cpp;
    struct dj_pdf_template c;

    DTestsPdfTPair()
        : cpp(),
          c()
    {
        d_pdf_template_init(&c,
                            d_pdf_page_size(D_PDF_PAGE_LETTER));
    }

    ~DTestsPdfTPair()
    {
        d_pdf_template_free(&c);
    }

    DTestsPdfTPair(const DTestsPdfTPair&)            = delete;
    DTestsPdfTPair& operator=(const DTestsPdfTPair&) = delete;
};

/*
d_tests_pdf_t_bind
  The PDF side of both templates, drawn alike: the page, the margins, the
body, the styles, the metadata, the compression; whether every C call
worked.
*/
static bool
d_tests_pdf_t_bind(
    DTestsPdfTRandom& _random,
    DTestsPdfTPair&   _pair
)
{
    djinterp::DPdfPageSize page;
    struct dj_pdf_size     size;
    int                    compression = 0;
    int                    level       = 0;
    bool                   ok          = true;

    d_tests_pdf_t_page(_random, page, size);
    _pair.cpp.page(page);
    d_pdf_template_set_page(&_pair.c, size);

    if ((_random.next() % 2u) == 0u)
    {
        const double l = static_cast<double>(_random.between(0, 90));
        const double r = static_cast<double>(_random.between(0, 90));
        const double t = static_cast<double>(_random.between(0, 90));
        const double b = static_cast<double>(_random.between(0, 90));

        _pair.cpp.margins(l, r, t, b);
        d_pdf_template_set_margins(&_pair.c, l, r, t, b);
    }

    if ((_random.next() % 2u) == 0u)
    {
        djinterp::DCanvasStyle     cs;
        struct dj_pdf_canvas_style ss;

        d_tests_pdf_t_style(_random, cs, ss);
        _pair.cpp.body_style(cs);
        d_pdf_template_body_style(&_pair.c, &ss);
    }

    for (int i = _random.between(0, 6); i > 0; --i)
    {
        const char*                name = _random.pick(d_tests_pdf_t_names);
        djinterp::DCanvasStyle     cs;
        struct dj_pdf_canvas_style ss;

        d_tests_pdf_t_style(_random, cs, ss);
        _pair.cpp.style(name, cs);
        ok = ok && (d_pdf_template_style(&_pair.c, name, &ss) != 0);
    }

    for (int i = _random.between(0, 6); i > 0; --i)
    {
        const char* key   = _random.pick(d_tests_pdf_t_keys);
        const char* value = _random.pick(d_tests_pdf_t_values);

        _pair.cpp.metadata(key, value);
        ok = ok && (d_pdf_template_metadata(&_pair.c, key, value) != 0);
    }

    d_tests_pdf_t_compression(_random, compression, level);
    _pair.cpp.compression(static_cast<djinterp::DPdfCompression>(compression));
    _pair.cpp.compression_level(level);
    d_pdf_template_set_compression(&_pair.c, compression);
    d_pdf_template_set_compression_level(&_pair.c, level);

    return ok;
}

/*
d_tests_pdf_t_elements
  Adds the same random elements to a skeleton of each tier, repeating once
while the depth allows.
*/
static void
d_tests_pdf_t_elements(
    DTestsPdfTRandom&                        _random,
    int                                      _depth,
    std::vector<djinterp::DTemplateElement>& _cpp,
    struct dj_doc_elements*                  _c
)
{
    namespace dj = djinterp;

    for (int i = _random.between(0, (_depth == 0) ? 12 : 3); i > 0; --i)
    {
        const std::string text  = _random.text();
        const std::string more  = _random.text();
        const char*       style = _random.pick(d_tests_pdf_t_names);

        switch (_random.between(0, (_depth == 0) ? 9 : 5))
        {
            case 0:
            {
                const std::size_t level =
                    static_cast<std::size_t>(_random.between(1, 3));

                _cpp.push_back(dj::tmpl_heading(level, text, style));
                (void)d_doc_elements_add_heading(_c, level, text.c_str(),
                                                 style);
                break;
            }

            case 1:
            case 2:
                _cpp.push_back(dj::tmpl_paragraph(text, style));
                (void)d_doc_elements_add_paragraph(_c, text.c_str(), style);
                break;

            case 3:
                _cpp.push_back(dj::tmpl_key_value(text, more, style));
                (void)d_doc_elements_add_key_value(_c, text.c_str(),
                                                   more.c_str(), style);
                break;

            case 4:
                _cpp.push_back(dj::tmpl_rule());
                (void)d_doc_elements_add_rule(_c);
                break;

            case 5:
            {
                const double amount =
                    static_cast<double>(_random.between(0, 24));

                _cpp.push_back(dj::tmpl_space(amount));
                (void)d_doc_elements_add_space(_c, amount);
                break;
            }

            case 6:
                _cpp.push_back(dj::tmpl_page_break());
                (void)d_doc_elements_add_page_break(_c);
                break;

            case 7:
            {
                std::vector<dj::DTemplateElement> items;
                const bool ordered = ((_random.next() % 2u) == 0u);
                struct dj_doc_template_element* e =
                    d_doc_elements_add_list(_c, ordered ? 1 : 0);

                for (int k = _random.between(0, 5); k > 0; --k)
                {
                    const std::string item = _random.text();

                    items.push_back(dj::tmpl_paragraph(item, ""));

                    if (e != NULL)
                    {
                        (void)d_doc_elements_add_paragraph(&e->children,
                                                           item.c_str(), "");
                    }
                }

                _cpp.push_back(dj::tmpl_list(ordered, items));
                break;
            }

            case 8:
            {
                std::vector<dj::DTemplateElement> kids;
                struct dj_doc_template_element* e =
                    d_doc_elements_add_repeat(_c, "rows", "item");

                if (e != NULL)
                {
                    d_tests_pdf_t_elements(_random, _depth + 1, kids,
                                           &e->children);
                }

                _cpp.push_back(dj::tmpl_repeat("rows", kids, "item"));
                break;
            }

            default:
            {
                std::vector<dj::DTemplateElement> columns;
                struct dj_doc_template_element* e =
                    d_doc_elements_add_table(_c, "rows", "item");

                for (int k = _random.between(1, 4); k > 0; --k)
                {
                    const std::string header = _random.text().substr(0, 12);
                    const char*       cell   = ((_random.next() % 2u) == 0u)
                                                   ? "{item.name}"
                                                   : "{item.v}";
                    const int         align  = _random.between(0, 3);

                    columns.push_back(dj::tmpl_column(
                        header, cell, static_cast<dj::DTextAlignment>(align),
                        ""));

                    if (e != NULL)
                    {
                        (void)d_doc_elements_add_column(&e->children,
                                                        header.c_str(), cell,
                                                        align, "");
                    }
                }

                _cpp.push_back(dj::tmpl_table("rows", columns, "item"));
                break;
            }
        }
    }

    return;
}

/*
d_tests_pdf_t_bytes
  A C string's bytes as a std::string, masked; the string is released.
*/
static std::string
d_tests_pdf_t_bytes(
    struct dj_string* _bytes
)
{
    std::string out((_bytes->text != NULL) ? _bytes->text : "",
                    _bytes->size);

    d_string_free_contents(_bytes);
    d_tests_pdf_t_mask(out);

    return out;
}

/*
d_tests_pdf_t_render
  Both templates rendered on canvases they make: whether the files are one;
the C call's result in _calls_ok.
*/
static bool
d_tests_pdf_t_render(
    DTestsPdfTPair& _pair,
    DTestsPdfTData& _data,
    bool&           _calls_ok,
    std::string&    _cpp_out,
    std::string&    _c_out
)
{
    djinterp::DTemplateContext     cpp_ctx;
    struct dj_doc_template_context c_ctx;
    struct dj_string               bytes = { 0u, NULL, 0u };

    d_tests_pdf_t_contexts(_data, cpp_ctx, c_ctx);
    _cpp_out  = _pair.cpp.render_pdf(cpp_ctx);
    _calls_ok = (d_pdf_template_render_pdf(&_pair.c, &c_ctx, &bytes) != 0);
    _c_out    = d_tests_pdf_t_bytes(&bytes);
    d_tests_pdf_t_mask(_cpp_out);

    return (_cpp_out == _c_out);
}

/*
d_tests_pdf_t_templates_group
  Tests the following:
  - random templates give one file from both tiers, and no C call fails
  - some files are compressed and some raw, where the build has zlib
  - some run over a page
*/
static void
d_tests_pdf_t_templates_group(void)
{
    DTestsPdfTRandom random;
    DTestsPdfTData   data;
    int              same     = 0;
    int              calls_ok = 0;
    int              flate    = 0;
    int              raw      = 0;
    int              paged    = 0;
    bool             named    = false;

    random.state = 0x7E3A1A7Eull;

    for (int round = 0; round < d_tests_pdf_t_rounds; ++round)
    {
        DTestsPdfTPair pair;
        std::string    cpp;
        std::string    c;
        bool           ok    = false;
        const bool     bound = d_tests_pdf_t_bind(random, pair);

        d_tests_pdf_t_elements(random, 0, pair.cpp.elements(),
                               d_pdf_template_elements(&pair.c));

        if (d_tests_pdf_t_render(pair, data, ok, cpp, c))
        {
            ++same;
        }
        else
        {
            d_tests_pdf_t_note("template", round, cpp, c, named);
        }

        calls_ok += (ok && bound) ? 1 : 0;
        flate    += (cpp.find("/FlateDecode") != std::string::npos) ? 1 : 0;
        raw      += (cpp.find("/FlateDecode") == std::string::npos) ? 1 : 0;
        paged    += (cpp.find("/Count 1 ") == std::string::npos) ? 1 : 0;
    }

    D_TESTS_PDF_T_CHECK(same == d_tests_pdf_t_rounds);
    D_TESTS_PDF_T_CHECK(calls_ok == d_tests_pdf_t_rounds);
    D_TESTS_PDF_T_CHECK(raw > 0);
    D_TESTS_PDF_T_CHECK( (flate > 0) ||
                         (d_codec_can_compress(D_CODEC_ID_ZLIB) == 0) );
    D_TESTS_PDF_T_CHECK(paged > 0);

    return;
}

/*
d_tests_pdf_t_into_group
  Tests the following:
  - random templates rendered into a caller's canvas of each tier, between
    a heading before and a paragraph after, give one file, and no C call
    fails; the canvas keeps its margins
  - the template's compression reaches the canvas's writer, both ways
*/
static void
d_tests_pdf_t_into_group(void)
{
    DTestsPdfTRandom random;
    DTestsPdfTData   data;
    const int        rounds   = d_tests_pdf_t_rounds / 2;
    int              same     = 0;
    int              calls_ok = 0;
    int              flate    = 0;
    int              raw      = 0;
    bool             named    = false;

    random.state = 0x1A70C4A5ull;

    for (int round = 0; round < rounds; ++round)
    {
        DTestsPdfTPair                 pair;
        djinterp::DTemplateContext     cpp_ctx;
        struct dj_doc_template_context c_ctx;
        djinterp::DPdfCanvas           cpp_canvas;
        struct dj_pdf_canvas           c_canvas;
        struct dj_pdf_builtin_options  options = d_pdf_builtin_options_init();
        struct dj_pdf_canvas_style     body    = d_pdf_canvas_style_init();
        struct dj_string               bytes   = { 0u, NULL, 0u };
        const double margin =
            static_cast<double>(random.between(20, 80));
        std::string                    cpp;
        std::string                    c;
        bool                           ok = d_tests_pdf_t_bind(random, pair);

        d_tests_pdf_t_elements(random, 0, pair.cpp.elements(),
                               d_pdf_template_elements(&pair.c));
        d_tests_pdf_t_contexts(data, cpp_ctx, c_ctx);
        ok = ok && (d_pdf_canvas_init_builtin(
                        &c_canvas, d_pdf_page_size(D_PDF_PAGE_LETTER),
                        &options) != 0);

        cpp_canvas.set_margins(margin, margin, margin, margin);
        d_pdf_canvas_set_margins(&c_canvas, margin, margin, margin, margin);
        cpp_canvas.heading("Before the template", 1);
        ok = ok && (d_pdf_canvas_heading(&c_canvas, "Before the template",
                                         19u, 1) != 0);
        pair.cpp.render_into(cpp_canvas, cpp_ctx);
        ok = ok && (d_pdf_template_render_into(&pair.c, &c_canvas,
                                               &c_ctx) != 0);
        cpp_canvas.paragraph("After the template.");
        ok = ok && (d_pdf_canvas_paragraph(&c_canvas, "After the template.",
                                           19u, &body) != 0);

        cpp = cpp_canvas.to_bytes();
        ok  = ok && (d_pdf_canvas_to_bytes(&c_canvas, &bytes) != 0);
        c   = d_tests_pdf_t_bytes(&bytes);
        d_pdf_canvas_dispose(&c_canvas);
        d_tests_pdf_t_mask(cpp);

        if (cpp == c)
        {
            ++same;
        }
        else
        {
            d_tests_pdf_t_note("canvas", round, cpp, c, named);
        }

        calls_ok += ok ? 1 : 0;
        flate    += (cpp.find("/FlateDecode") != std::string::npos) ? 1 : 0;
        raw      += (cpp.find("/FlateDecode") == std::string::npos) ? 1 : 0;
    }

    D_TESTS_PDF_T_CHECK(same == rounds);
    D_TESTS_PDF_T_CHECK(calls_ok == rounds);
    D_TESTS_PDF_T_CHECK(raw > 0);
    D_TESTS_PDF_T_CHECK( (flate > 0) ||
                         (d_codec_can_compress(D_CODEC_ID_ZLIB) == 0) );

    return;
}

/*
DTestsPdfTOptions
  Options of each tier, drawn alike, with the strings the C's borrow.
*/
struct DTestsPdfTOptions
{
    djinterp::DPdfOptions cpp;
    struct dj_pdf_options c;
    std::string           title;
    std::string           author;
    std::string           subject;
    std::string           creator;
};

/*
d_tests_pdf_t_options
  Draws options of each tier alike: a page preset or one past them, margins
alike or each, a face, a colour preset or one past them, an alignment, a
leading, an indent, metadata some of it empty, a compression and a level.
*/
static void
d_tests_pdf_t_options(
    DTestsPdfTRandom&  _random,
    DTestsPdfTOptions& _o
)
{
    namespace dj = djinterp;
    const int    page    = _random.between(0, 6);
    const int    font    = _random.between(0, 11);
    const double size    = 6.0 + static_cast<double>(_random.between(0, 16));
    const int    color   = _random.between(0, 6);
    const int    align   = _random.between(0, 3);
    const double leading = 8.0 + static_cast<double>(_random.between(0, 14));
    const int    indent  = _random.between(0, 4);
    int          compression = 0;
    int          level       = 0;

    _o.cpp = dj::DPdfOptions();
    d_pdf_options_init(&_o.c);

    _o.cpp.set_page(static_cast<dj::pdf_page_preset>(page));
    d_pdf_options_set_page(&_o.c, page);

    if ((_random.next() % 2u) == 0u)
    {
        const double all = static_cast<double>(_random.between(0, 90));

        _o.cpp.set_margins(all);
        d_pdf_options_set_margins_all(&_o.c, all);
    }
    else
    {
        const double l = static_cast<double>(_random.between(0, 90));
        const double r = static_cast<double>(_random.between(0, 90));
        const double t = static_cast<double>(_random.between(0, 90));
        const double b = static_cast<double>(_random.between(0, 90));

        _o.cpp.set_margins(l, r, t, b);
        d_pdf_options_set_margins(&_o.c, l, r, t, b);
    }

    _o.cpp.set_font(static_cast<dj::DPdfBaseFont>(font), size);
    d_pdf_options_set_font(&_o.c, font, size);
    _o.cpp.set_color(static_cast<dj::pdf_color_preset>(color));
    d_pdf_options_set_color(&_o.c, color);
    _o.cpp.align        = static_cast<dj::DPdfTextAlign>(align);
    _o.c.align          = align;
    _o.cpp.leading      = leading;
    _o.c.leading        = leading;
    _o.cpp.indent_cells = static_cast<std::size_t>(indent);
    _o.c.indent_cells   = static_cast<size_t>(indent);

    _o.title       = _random.pick(d_tests_pdf_t_values);
    _o.author      = _random.pick(d_tests_pdf_t_values);
    _o.subject     = _random.pick(d_tests_pdf_t_values);
    _o.creator     = _random.pick(d_tests_pdf_t_values);
    _o.cpp.title   = _o.title;
    _o.cpp.author  = _o.author;
    _o.cpp.subject = _o.subject;
    _o.cpp.creator = _o.creator;
    _o.c.title     = _o.title.c_str();
    _o.c.author    = _o.author.c_str();
    _o.c.subject   = (_o.subject.empty()) ? NULL : _o.subject.c_str();
    _o.c.creator   = _o.creator.c_str();

    d_tests_pdf_t_compression(_random, compression, level);
    _o.cpp.set_compression(static_cast<dj::DPdfCompression>(compression));
    _o.cpp.set_compression_level(level);
    d_pdf_options_set_compression(&_o.c, compression);
    d_pdf_options_set_compression_level(&_o.c, level);

    return;
}

/*
d_tests_pdf_t_same_color
  Whether two colours are one: the space and every channel.
*/
static bool
d_tests_pdf_t_same_color(
    const djinterp::DPdfColor& _cpp,
    const struct dj_pdf_color& _c
)
{
    return ( (static_cast<int>(_cpp.space) == _c.space)  &&
             (_cpp.r == _c.r)                            &&
             (_cpp.g == _c.g)                            &&
             (_cpp.b == _c.b)                            &&
             (_cpp.c == _c.c)                            &&
             (_cpp.m == _c.m)                            &&
             (_cpp.y == _c.y)                            &&
             (_cpp.k == _c.k) );
}

/*
d_tests_pdf_t_views
  Whether the options give one font, one canvas style and one set of text
options from both tiers.
*/
static bool
d_tests_pdf_t_views(
    const DTestsPdfTOptions& _o
)
{
    const djinterp::DPdfFont         cf = _o.cpp.font();
    const struct dj_pdf_font         sf = d_pdf_options_font(&_o.c);
    const djinterp::DCanvasStyle     cs = _o.cpp.to_canvas_style();
    const struct dj_pdf_canvas_style ss = d_pdf_options_to_canvas_style(&_o.c);
    const djinterp::DPdfTextOptions  ct = _o.cpp.to_text_options();
    const struct dj_pdf_text_options st = d_pdf_options_to_text_options(&_o.c);

    return ( (static_cast<int>(cf.family) == sf.family)            &&
             (cf.size == sf.size)                                  &&
             (static_cast<int>(cs.font.family) == ss.font.family)  &&
             (cs.font.size == ss.font.size)                        &&
             (d_tests_pdf_t_same_color(cs.color, ss.color))        &&
             (static_cast<int>(cs.align) == ss.align)              &&
             (cs.leading == ss.leading)                            &&
             (cs.indent == ss.indent)                              &&
             (cs.space_after == ss.space_after)                    &&
             (static_cast<int>(ct.font.family) == st.font.family)  &&
             (ct.font.size == st.font.size)                        &&
             (d_tests_pdf_t_same_color(ct.color, st.color))        &&
             (static_cast<int>(ct.align) == st.align)              &&
             (ct.leading == st.leading)                            &&
             (st.reserved == 0) );
}

/*
d_tests_pdf_t_document
  The options applied to a document of each tier, a page of their size, and
a line in their text options: whether the files are one; the C calls'
result in _calls_ok.
*/
static bool
d_tests_pdf_t_document(
    const DTestsPdfTOptions& _o,
    bool&                    _calls_ok,
    std::string&             _cpp_out,
    std::string&             _c_out
)
{
    namespace dj = djinterp;
    dj::DPdfDocument                 cpp;
    struct dj_pdf_backend            backend;
    struct dj_pdf_builtin            context;
    struct dj_pdf_builtin_options    writer = d_pdf_builtin_options_init();
    struct dj_pdf_document           doc;
    const struct dj_pdf_text_options text   =
        d_pdf_options_to_text_options(&_o.c);
    char*                            bytes  = NULL;
    std::size_t                      length = 0u;
    bool                             ok     = false;

    _o.cpp.apply_to(cpp);
    cpp.add_page(_o.cpp.page);
    cpp.text(dj::DPdfPoint(72.0, 400.0), "Options", _o.cpp.to_text_options());
    _cpp_out = cpp.to_bytes();
    d_tests_pdf_t_mask(_cpp_out);

    _c_out = "(refused)";
    ok     = ( (d_pdf_builtin_init(&backend, &context, &writer) != 0)  &&
               (d_pdf_document_init(&doc, &backend) != 0)              &&
               (d_pdf_document_open(&doc) != 0) );

    if (ok)
    {
        ok = ok && (d_pdf_options_apply_to_document(&_o.c, &doc) != 0);
        ok = ok && (d_pdf_document_add_page(&doc, _o.c.page) != 0);
        ok = ok && (d_pdf_document_text(&doc, d_pdf_make_point(72.0, 400.0),
                                        "Options", 7u, &text.font,
                                        &text.color) != 0);
        ok = ok && (d_pdf_document_close(&doc) != 0);

        if (d_pdf_builtin_write(&context, &bytes, &length))
        {
            _c_out.assign(bytes, length);
            d_tests_pdf_t_mask(_c_out);
        }
        else
        {
            ok = false;
        }

        std::free(bytes);
        d_pdf_builtin_dispose(&context);
    }

    _calls_ok = ok;

    return (_cpp_out == _c_out);
}

/*
d_tests_pdf_t_options_group
  Tests the following:
  - random options give one font, canvas style and text options from both
    tiers
  - a template made of them, over the same skeleton, gives one file, and no
    C call fails
  - applied to a document of each tier, they give one file
  - a preset past the presets is Letter, and black
*/
static void
d_tests_pdf_t_options_group(void)
{
    DTestsPdfTRandom random;
    DTestsPdfTData   data;
    int              views    = 0;
    int              same     = 0;
    int              calls_ok = 0;
    int              docs     = 0;
    int              docs_ok  = 0;
    bool             named    = false;
    bool             dnamed   = false;

    random.state = 0x0C7105EEull;

    for (int round = 0; round < d_tests_pdf_t_rounds; ++round)
    {
        DTestsPdfTOptions o;
        std::string       cpp;
        std::string       c;
        bool              ok = false;

        d_tests_pdf_t_options(random, o);
        views += d_tests_pdf_t_views(o) ? 1 : 0;

        {
            djinterp::DPdfTemplate tcpp = djinterp::make_template(o.cpp);
            DTestsPdfTPair         pair;
            const bool             made = (d_pdf_make_template(&o.c,
                                                               &pair.c) != 0);

            pair.cpp = tcpp;
            d_tests_pdf_t_elements(random, 0, pair.cpp.elements(),
                                   d_pdf_template_elements(&pair.c));

            if (d_tests_pdf_t_render(pair, data, ok, cpp, c))
            {
                ++same;
            }
            else
            {
                d_tests_pdf_t_note("options' template", round, cpp, c,
                                   named);
            }

            calls_ok += (ok && made) ? 1 : 0;
        }

        if (d_tests_pdf_t_document(o, ok, cpp, c))
        {
            ++docs;
        }
        else
        {
            d_tests_pdf_t_note("options' document", round, cpp, c, dnamed);
        }

        docs_ok += ok ? 1 : 0;
    }

    D_TESTS_PDF_T_CHECK(views == d_tests_pdf_t_rounds);
    D_TESTS_PDF_T_CHECK(same == d_tests_pdf_t_rounds);
    D_TESTS_PDF_T_CHECK(calls_ok == d_tests_pdf_t_rounds);
    D_TESTS_PDF_T_CHECK(docs == d_tests_pdf_t_rounds);
    D_TESTS_PDF_T_CHECK(docs_ok == d_tests_pdf_t_rounds);
    D_TESTS_PDF_T_CHECK(d_pdf_page_size(9).width ==
                        d_pdf_page_size(D_PDF_PAGE_LETTER).width);
    D_TESTS_PDF_T_CHECK(d_pdf_color_of_preset(9).r == 0.0);
    D_TESTS_PDF_T_CHECK(d_pdf_color_of_preset(D_PDF_COLOR_PRESET_GREEN).g ==
                        0.6);

    return;
}

#endif  // C++17

/*
d_tests_pdf_canvas_template_block
  The block for PDF templates and their options, C's against C++'s.
*/
void
d_tests_pdf_canvas_template_block(
    dj_test_suite* _suite
)
{
    g_template_suite = _suite;
    (void)d_test_suite_block(_suite, "pdf_template.h and pdf_options.h");

    (void)d_test_suite_test(_suite, "templates");
    (void)d_test_suite_describe(_suite,
                                "random templates give one file from both "
                                "tiers, on a canvas each makes");
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    d_tests_pdf_t_templates_group();
#else
    (void)d_test_suite_skip(_suite, "below C++17, the PDF module's floor");
#endif

    (void)d_test_suite_test(_suite, "render_into");
    (void)d_test_suite_describe(_suite,
                                "random templates give one file from both "
                                "tiers, inside a caller's canvas");
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    d_tests_pdf_t_into_group();
#else
    (void)d_test_suite_skip(_suite, "below C++17, the PDF module's floor");
#endif

    (void)d_test_suite_test(_suite, "options");
    (void)d_test_suite_describe(_suite,
                                "random options give one style, one template "
                                "and one document from both tiers");
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    d_tests_pdf_t_options_group();
#else
    (void)d_test_suite_skip(_suite, "below C++17, the PDF module's floor");
#endif

    g_template_suite = NULL;

    return;
}
