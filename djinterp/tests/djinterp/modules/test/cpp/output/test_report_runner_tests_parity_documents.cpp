/*******************************************************************************
* djinterp [test.output]           test_report_runner_tests_parity_documents.cpp
*
*   Section XI of the DReportBuilder suite: parity of the documents with C's,
* test_report_content.h, test_report_document.h, test_report_pdf.h,
* test_layout.h, test_packaging.h and the C builder's documents. The C faces
* are the C++'s in C, so the two are held to one output by test: the same
* random reports, drawn from fixed xorshift64 seeds, are made in each tier and
* rendered through each tier's renderers, and the bytes must agree.
*
*     tests_report_runner_parity_content   200 random reports: every key, and
*                                          keys near them, bind alike; each
*                                          bound key's content, plain and in
*                                          Markdown
*     tests_report_runner_parity_design    200 random reports and options,
*                                          through plain, Markdown, HTML and
*                                          XML
*     tests_report_runner_parity_pdf       60 random reports and options, and
*                                          a page a module, through each
*                                          tier's canvas renderer, the
*                                          creation date masked
*     tests_report_runner_parity_layout    the layout module's worked
*                                          example; 200 random reports
*                                          through the layout interpreter, in
*                                          all four
*     tests_report_runner_parity_packing   120 random sets of documents,
*                                          loose, compressed with every codec
*                                          and in every container, to a buffer
*     tests_report_runner_parity_finish    60 random runs through each
*                                          builder, writing a PDF of the run
*                                          or one a module, loose, compressed
*                                          or in a container: one console,
*                                          and the files it names
*
*   The PDF is compared through renderers set to no compression, as this
* suite's target writes its PDFs raw (D_CFG_PDF_COMPRESS=0) and the C library
* is built with the writer's default; the builders' PDFs are held to their
* headers for that reason, their bytes by the composition above.
*   A container's entries carry the time they were written, so a pair made
* across a second's turn is made again once before it counts as a
* difference.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/output/test_report_runner_tests_parity_documents.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.24
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf, std::remove, std::FILE
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "test_report_runner_tests.hpp"  // corresponding header
#include "../../../../../../inc/djinterp/cpp/util/document/templates/markdown_document_renderer.hpp"  // DMarkdownDocumentRenderer
#include "../../../../../../inc/djinterp/cpp/util/document/templates/markup_document_renderer.hpp"  // DMarkupDocumentRenderer
#include "../../../../../../inc/djinterp/modules/test/cpp/output/test_layout.hpp"  // render_test_report
#include "../../../../../../inc/djinterp/modules/test/cpp/output/test_layout_suite.hpp"  // demo_render
#include "../../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_*
#include "../../../../../../inc/djinterp/c/util/document/markdown_document_renderer.h"  // the C Markdown renderer
#include "../../../../../../inc/djinterp/c/util/document/markup_document_renderer.h"  // the C markup renderer
#include "../../../../../../inc/djinterp/modules/test/c/output/test_layout.h"  // d_test_report_render_layout
#include "../../../../../../inc/djinterp/modules/test/c/output/test_layout_suite.h"  // d_test_layout_demo_render
#include "../../../../../../inc/djinterp/modules/test/c/output/test_packaging.h"  // d_test_report_emit_to_buffer
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_content.h"  // the C content
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_document.h"  // d_test_report_render_document
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_pdf.h"  // the C PDF
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_runner.h"  // the C builder


NS_DJINTERP
NS_TESTING

namespace
{

// doc_rng
//   class: xorshift64, from a fixed seed, so a failure reproduces.
class doc_rng
{
public:
    explicit doc_rng(re_std::uint64_t _seed)
        : m_state(_seed)
    {}

    re_std::uint64_t next()
    {
        m_state ^= m_state << 13;
        m_state ^= m_state >> 7;
        m_state ^= m_state << 17;

        return m_state;
    }

    std::size_t below(std::size_t _n)
    {
        return (_n == 0) ? 0 : static_cast<std::size_t>(next() % _n);
    }

    bool chance(std::size_t _percent)
    {
        return below(100) < _percent;
    }

private:
    re_std::uint64_t m_state;
};

// doc_text
//   a short random text, empty now and then, of what a dialect escapes:
// markup's angle brackets, ampersands and quotes, Markdown's bars, stars and
// marks, braces, tabs, and a letter of Latin-1.
std::string doc_text(doc_rng& _rng)
{
    static const char* const k_bits[] = { "a", "Bb", "7", "_", "-", ".",
                                          " ", "<", ">", "&", "'", "\"",
                                          "|", "*", "#", "`", "{x}", "\t",
                                          "\xc3\xa9", "x == 1", "()" };
    const std::size_t n   = _rng.below(6);
    std::string       out;

    for (std::size_t i = 0; i < n; ++i)
    {
        out += k_bits[_rng.below(sizeof(k_bits) / sizeof(k_bits[0]))];
    }

    return out;
}

// doc_pair
//   a report in each tier, made alike.
struct doc_pair
{
    doc_pair()
        : cpp()
    {
        d_test_report_init(&c);
    }

    ~doc_pair()
    {
        d_test_report_free(&c);
    }

    doc_pair(const doc_pair&)            = delete;
    doc_pair& operator=(const doc_pair&) = delete;

    dt::DTestReport       cpp;  // the C++ report
    struct dj_test_report c;    // the C report
};

// doc_fill
//   a random report in each tier: its texts, then modules of units of
// checks, some with values; whether the C report took everything.
bool doc_fill(doc_rng& _rng, doc_pair& _p)
{
    bool ok = true;

    _p.cpp.title       = doc_text(_rng);
    _p.cpp.subtitle    = _rng.chance(40) ? doc_text(_rng) : std::string();
    _p.cpp.author      = _rng.chance(40) ? doc_text(_rng) : std::string();
    _p.cpp.description = _rng.chance(40) ? doc_text(_rng) : std::string();
    _p.cpp.notes       = _rng.chance(30) ? doc_text(_rng) : std::string();
    ok = d_string_assign_buffer(&_p.c.title, _p.cpp.title.data(),
                                _p.cpp.title.size())        &&
         d_string_assign_buffer(&_p.c.subtitle, _p.cpp.subtitle.data(),
                                _p.cpp.subtitle.size())     &&
         d_string_assign_buffer(&_p.c.author, _p.cpp.author.data(),
                                _p.cpp.author.size())       &&
         d_string_assign_buffer(&_p.c.description,
                                _p.cpp.description.data(),
                                _p.cpp.description.size())  &&
         d_string_assign_buffer(&_p.c.notes, _p.cpp.notes.data(),
                                _p.cpp.notes.size());

    const std::size_t modules = _rng.below(4);

    for (std::size_t m = 0; (ok) && (m < modules); ++m)
    {
        const std::string name = doc_text(_rng);
        const std::string desc = _rng.chance(50) ? doc_text(_rng)
                                                 : std::string();
        dt::DReportModule&            cm = _p.cpp.module(name, desc);
        struct dj_test_report_module* sm =
            d_test_report_add_module(&_p.c, name.c_str(), desc.c_str());
        const std::size_t             units = _rng.below(4);

        ok = (sm != NULL);

        for (std::size_t u = 0; (ok) && (u < units); ++u)
        {
            const std::string           uname = doc_text(_rng);
            const std::string           udesc = _rng.chance(40)
                                                    ? doc_text(_rng)
                                                    : std::string();
            dt::DReportUnit&            cu =
                cm.add_unit(dt::DReportUnit(uname, udesc));
            struct dj_test_report_unit* su =
                d_test_report_module_add_unit(sm, uname.c_str(),
                                              udesc.c_str());
            const std::size_t           checks = _rng.below(5);

            ok = (su != NULL);

            for (std::size_t k = 0; (ok) && (k < checks); ++k)
            {
                const int         status = static_cast<int>(_rng.below(5));
                const std::string desc_k = doc_text(_rng);
                const bool        values = _rng.chance(60);
                const std::string ex = values ? doc_text(_rng)
                                              : std::string();
                const std::string ee = values ? doc_text(_rng)
                                              : std::string();
                const std::string ea = values ? doc_text(_rng)
                                              : std::string();

                cu.add_check(desc_k, static_cast<dt::DTestStatus>(status),
                             ex, ee, ea);
                ok = (d_test_report_unit_add_check_detail(
                          su, desc_k.c_str(),
                          static_cast<dj_test_status>(status), ex.c_str(),
                          ee.c_str(), ea.c_str()) != NULL);
            }
        }
    }

    return ok;
}

// doc_kind
//   the renderers each test drives in both tiers.
enum doc_kind
{
    doc_plain,
    doc_markdown,
    doc_html,
    doc_xml,
    doc_kinds
};

const char* const k_doc_kind_names[doc_kinds] = { "plain", "Markdown",
                                                  "HTML", "XML" };

// doc_texts
//   one emission in each tier through a renderer of `_kind`: `_cpp_emit`
// drives the C++ renderer, `_c_emit` the C one; their texts, and whether
// the C side worked.
template<typename CppEmit, typename CEmit>
bool doc_texts(int          _kind,
               CppEmit      _cpp_emit,
               CEmit        _c_emit,
               std::string& _cpp_text,
               std::string& _c_text)
{
    struct dj_doc_renderer c;
    const char*            text   = NULL;
    std::size_t            length = 0;
    bool                   ok     = true;

    switch (_kind)
    {
        case doc_plain:
        {
            ::djinterp::DPlainDocumentRenderer cpp;
            struct dj_doc_plain_renderer       plain;

            ok = (d_doc_plain_renderer_init(&plain, &c) != 0);
            _cpp_emit(cpp);
            ok = _c_emit(&c) && ok;
            _cpp_text = cpp.str();
            text      = d_doc_plain_renderer_text(&plain, &length);
            _c_text.assign(text, length);
            d_doc_plain_renderer_free(&plain);

            break;
        }

        case doc_markdown:
        {
            ::djinterp::DMarkdownDocumentRenderer cpp;
            struct dj_doc_markdown_renderer       md;

            ok = (d_doc_markdown_renderer_init(&md, &c) != 0);
            _cpp_emit(cpp);
            ok = _c_emit(&c) && ok;
            _cpp_text = cpp.str();
            text      = d_doc_markdown_renderer_text(&md, &length);
            _c_text.assign(text, length);
            d_doc_markdown_renderer_free(&md);

            break;
        }

        case doc_html:
        {
            ::djinterp::DMarkupDocumentRenderer<
                ::djinterp::DHtmlEscapePolicy> cpp(
                    ::djinterp::html_markup_profile());
            const struct dj_doc_markup_profile profile =
                d_doc_markup_profile_html();
            struct dj_doc_markup_renderer      mu;

            ok = (d_doc_markup_renderer_init_profile(
                      &mu, &c, D_DOC_MARKUP_ESCAPE_HTML, &profile) != 0);
            _cpp_emit(cpp);
            ok = _c_emit(&c) && ok;
            _cpp_text = cpp.str();
            text      = d_doc_markup_renderer_text(&mu, &length);
            _c_text.assign(text, length);
            d_doc_markup_renderer_free(&mu);

            break;
        }

        default:
        {
            ::djinterp::DMarkupDocumentRenderer<
                ::djinterp::DXmlEscapePolicy> cpp(
                    ::djinterp::xml_markup_profile());
            const struct dj_doc_markup_profile profile =
                d_doc_markup_profile_xml();
            struct dj_doc_markup_renderer      mu;

            ok = (d_doc_markup_renderer_init_profile(
                      &mu, &c, D_DOC_MARKUP_ESCAPE_XML, &profile) != 0);
            _cpp_emit(cpp);
            ok = _c_emit(&c) && ok;
            _cpp_text = cpp.str();
            text      = d_doc_markup_renderer_text(&mu, &length);
            _c_text.assign(text, length);
            d_doc_markup_renderer_free(&mu);

            break;
        }
    }

    return ok;
}

// doc_differ
//   prints where two outputs part; always false.
bool doc_differ(const char*        _what,
                std::size_t        _run,
                const std::string& _c,
                const std::string& _cpp)
{
    std::size_t i = 0;

    while ( (i < _c.size())    &&
            (i < _cpp.size())  &&
            (_c[i] == _cpp[i]) )
    {
        ++i;
    }

    const std::size_t from = (i > 40) ? i - 40 : 0;

    std::printf("        %s, run %zu: the outputs part at byte %zu of %zu "
                "and %zu\n"
                "          C:   [%s]\n"
                "          C++: [%s]\n",
                _what, _run, i, _c.size(), _cpp.size(),
                _c.substr(from, 100).c_str(),
                _cpp.substr(from, 100).c_str());

    return false;
}

// doc_options
//   random document options, the same in each tier.
void doc_options(doc_rng&                                _rng,
                 dt::DReportDocumentOptions&             _cpp,
                 struct dj_test_report_document_options& _c)
{
    d_test_report_document_options_init(&_c);

    _cpp.title_block           = _rng.chance(70);
    _cpp.run_summary           = _rng.chance(70);
    _cpp.suite_bands           = _rng.chance(70);
    _cpp.card_bands            = _rng.chance(70);
    _cpp.module_summaries      = _rng.chance(70);
    _cpp.page_break_per_module = _rng.chance(30);
    _c.title_block             = _cpp.title_block;
    _c.run_summary             = _cpp.run_summary;
    _c.suite_bands             = _cpp.suite_bands;
    _c.card_bands              = _cpp.card_bands;
    _c.module_summaries        = _cpp.module_summaries;
    _c.page_break_per_module   = _cpp.page_break_per_module;

    // now and then a ground left empty, or a type colour
    if (_rng.chance(20))
    {
        _cpp.palette.suite_band = std::string();
        _c.palette.suite_band   = "";
    }

    if (_rng.chance(20))
    {
        _cpp.palette.card_text = std::string();
        _c.palette.card_text   = NULL;
    }

    return;
}

// doc_mask
//   the creation date's digits made zeros, so that two writers compare.
void doc_mask(std::string& _pdf)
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

// doc_head
//   whether the file at `_path` starts with `_head`.
bool doc_head(const std::string& _path, const std::string& _head)
{
    char        buffer[16] = { 0 };
    std::FILE*  file       = d_file_open_stream(_path.c_str(), "rb");
    std::size_t n          = 0;

    if (file == NULL)
    {
        return false;
    }

    n = std::fread(buffer, 1u, _head.size(), file);
    (void)d_file_close_stream(file);

    return (n == _head.size()) && (_head.compare(0, n, buffer, n) == 0);
}

// doc_written
//   the paths a console names as written, in order.
std::vector<std::string> doc_written(const std::string& _console)
{
    static const std::string k_mark = "\nwrote report: ";
    std::vector<std::string> out;
    std::size_t              at     = 0;

    while ( (at = _console.find(k_mark, at)) != std::string::npos )
    {
        const std::size_t from = at + k_mark.size();
        const std::size_t end  = _console.find('\n', from);

        out.push_back(_console.substr(from, end - from));
        at = end;
    }

    return out;
}

// doc_replace
//   `_text` with every `_from` made `_to`.
std::string doc_replace(std::string        _text,
                        const std::string& _from,
                        const std::string& _to)
{
    std::size_t at = 0;

    while ( (at = _text.find(_from, at)) != std::string::npos )
    {
        _text.replace(at, _from.size(), _to);
        at += _to.size();
    }

    return _text;
}

}  // namespace

/*
tests_report_runner_parity_content
  200 random reports: the run's key, every module's and unit's, and keys
just past them or misspelt, bind alike in both tiers; each bound key's
content is the same, plain and in Markdown; and the status words and the
tally read alike. The five statuses both tiers name read alike, and so do
values neither names; the C++ tier's five more, the C face's outcomes, read
as the C face's console prints them, in a skip's style.
*/
bool tests_report_runner_parity_content()
{
    doc_rng rng(0x5EED0031ull);

    // the five both tiers name, and two neither names
    for (int s = 0; s <= 11; ++s)
    {
        const dt::DTestStatus status = static_cast<dt::DTestStatus>(s);

        // the C face's outcomes, which C's dj_test_status does not name
        if ( (s >= static_cast<int>(dt::DTestStatus::xfail)) &&
             (s <= static_cast<int>(dt::DTestStatus::unresolved)) )
        {
            continue;
        }

        D_RR_CHECK(std::string(dt::status_text(status)) ==
                   d_test_report_status_text(static_cast<dj_test_status>(s)));
        D_RR_CHECK(std::string(dt::status_style(status)) ==
                   d_test_report_status_style(
                       static_cast<dj_test_status>(s)));
    }

    // the C++ tier's five more: their words, in a skip's style
    D_RR_CHECK( (std::string(dt::status_text(dt::DTestStatus::xfail)) ==
                 "XFAIL")  &&
                (std::string(dt::status_text(dt::DTestStatus::xpass)) ==
                 "XPASS")  &&
                (std::string(dt::status_text(dt::DTestStatus::flaky)) ==
                 "FLAKY") );
    D_RR_CHECK( (std::string(dt::status_text(
                     dt::DTestStatus::quarantined)) == "QUARANTINED")    &&
                (std::string(dt::status_text(
                     dt::DTestStatus::unresolved)) == "UNRESOLVED") );

    for (int s = static_cast<int>(dt::DTestStatus::xfail);
         s <= static_cast<int>(dt::DTestStatus::unresolved);
         ++s)
    {
        D_RR_CHECK(std::string(dt::status_style(
                       static_cast<dt::DTestStatus>(s))) ==
                   d_test_report_status_style(D_TEST_STATUS_SKIPPED));
    }

    for (std::size_t run = 0; run < 200; ++run)
    {
        doc_pair                 p;
        std::vector<std::string> keys;
        char                     key[D_TEST_REPORT_KEY_CAPACITY];
        char                     tally[D_TEST_REPORT_TALLY_CAPACITY];

        D_RR_CHECK(doc_fill(rng, p));

        const std::size_t passed = rng.below(100000);
        const std::size_t total  = passed + rng.below(100000);

        D_RR_CHECK(dt::tally_text(passed, total) ==
                   d_test_report_tally_text(passed, total, tally));

        // every key, the keys just past them, and misspellings
        keys.push_back(dt::content_key_run_summary());
        keys.push_back("run.summary.");
        keys.push_back("module.0");
        keys.push_back("unit.00.0");

        for (std::size_t m = 0; m <= p.cpp.modules.size(); ++m)
        {
            keys.push_back(dt::content_key_module_summary(m));
            D_RR_CHECK(keys.back() ==
                       d_test_report_key_module_summary(m, key));

            const std::size_t units = (m < p.cpp.modules.size())
                                          ? p.cpp.modules[m].units.size()
                                          : 1u;

            for (std::size_t u = 0; u <= units; ++u)
            {
                keys.push_back(dt::content_key_unit(m, u));
                D_RR_CHECK(keys.back() ==
                           d_test_report_key_unit(m, u, key));
                keys.push_back(keys.back() + "0");
                keys.push_back("unit.0" + std::to_string(m) + "." +
                               std::to_string(u));
            }
        }

        for (std::size_t k = 0; k < keys.size(); ++k)
        {
            const bool binds = dt::report_binds_content(p.cpp, keys[k]);

            D_RR_CHECK(binds ==
                       d_test_report_binds_content(&p.c, keys[k].c_str()));

            if (!binds)
            {
                continue;
            }

            for (int kind = doc_plain; kind <= doc_markdown; ++kind)
            {
                std::string cpp_text;
                std::string c_text;
                bool        found = false;
                const bool  ok    = doc_texts(
                    kind,
                    [&](::djinterp::DDocumentRenderer& _r)
                    {
                        (void)dt::resolve_report_content(p.cpp, keys[k], _r);
                    },
                    [&](const struct dj_doc_renderer* _r)
                    {
                        return d_test_report_resolve_content(
                            &p.c, keys[k].c_str(), _r, &found);
                    },
                    cpp_text,
                    c_text);

                D_RR_CHECK(ok && found);

                if (c_text != cpp_text)
                {
                    return doc_differ(keys[k].c_str(), run, c_text,
                                      cpp_text);
                }
            }
        }
    }

    return true;
}

/*
tests_report_runner_parity_design
  200 random reports and options, each composed by the page design in both
tiers between a document's begin and end, through plain, Markdown, HTML and
XML: one text from each pair.
*/
bool tests_report_runner_parity_design()
{
    doc_rng rng(0x5EED0032ull);

    for (std::size_t run = 0; run < 200; ++run)
    {
        doc_pair                               p;
        dt::DReportDocumentOptions             cpp_opts;
        struct dj_test_report_document_options c_opts;

        D_RR_CHECK(doc_fill(rng, p));
        doc_options(rng, cpp_opts, c_opts);

        for (int kind = 0; kind < doc_kinds; ++kind)
        {
            std::string cpp_text;
            std::string c_text;
            const bool  ok = doc_texts(
                kind,
                [&](::djinterp::DDocumentRenderer& _r)
                {
                    _r.begin_document(::djinterp::DDocAttributes());
                    dt::render_report_document(p.cpp, _r, cpp_opts);
                    _r.end_document();
                },
                [&](const struct dj_doc_renderer* _r)
                {
                    return (d_doc_render_begin_document(_r, NULL) != 0)  &&
                           d_test_report_render_document(&p.c, _r,
                                                         &c_opts)        &&
                           (d_doc_render_end_document(_r) != 0);
                },
                cpp_text,
                c_text);

            D_RR_CHECK(ok);

            if (c_text != cpp_text)
            {
                return doc_differ(k_doc_kind_names[kind], run, c_text,
                                  cpp_text);
            }
        }
    }

    return true;
}

/*
tests_report_runner_parity_pdf
  60 random reports and options, and the same reports with a page a
module, each composed with the report's palette through each tier's canvas
renderer, raw: one file, byte for byte, with the creation date masked.
*/
bool tests_report_runner_parity_pdf()
{
    doc_rng rng(0x5EED0033ull);

    for (std::size_t run = 0; run < 60; ++run)
    {
        doc_pair                               p;
        dt::DReportDocumentOptions             cpp_opts;
        struct dj_test_report_document_options c_opts;

        D_RR_CHECK(doc_fill(rng, p));
        doc_options(rng, cpp_opts, c_opts);

        ::djinterp::DPdfCanvasDocumentRenderer cpp;
        struct dj_pdf_canvas_document_renderer pdf;
        struct dj_doc_renderer                 c;
        struct dj_pdf_builtin_options          options =
            d_pdf_builtin_options_init();
        struct dj_string                       bytes = { 0u, NULL, 0u };
        bool                                   ok    = true;

        options.compression = (int32_t)D_PDF_COMPRESSION_NONE;
        cpp.canvas().document().set_compression(
            ::djinterp::DPdfCompression::none);
        ok = (d_pdf_canvas_document_renderer_init(
                  &pdf, &c, d_pdf_page_size((int32_t)D_PDF_PAGE_LETTER),
                  &options) != 0);

        dt::apply_report_pdf_palette(cpp);
        ok = ok && d_test_report_apply_pdf_palette(&pdf);
        cpp.begin_document(::djinterp::DDocAttributes());
        dt::render_report_document(p.cpp, cpp, cpp_opts);
        cpp.end_document();
        ok = ok && (d_doc_render_begin_document(&c, NULL) != 0);
        ok = ok && d_test_report_render_document(&p.c, &c, &c_opts);
        ok = ok && (d_doc_render_end_document(&c) != 0);
        ok = ok && (d_pdf_canvas_document_renderer_to_bytes(&pdf, &bytes) !=
                    0);

        std::string cpp_pdf = cpp.to_bytes();
        std::string c_pdf((bytes.text != NULL) ? bytes.text : "",
                          bytes.size);

        d_string_free_contents(&bytes);
        d_pdf_canvas_document_renderer_free(&pdf);
        doc_mask(cpp_pdf);
        doc_mask(c_pdf);
        D_RR_CHECK(ok);

        if (c_pdf != cpp_pdf)
        {
            return doc_differ("pdf", run, c_pdf, cpp_pdf);
        }
    }

    return true;
}

/*
tests_report_runner_parity_layout
  The layout module's worked example renders one text in both tiers, whose
surfaces each agree; then 200 random reports through the layout interpreter
in both tiers, plain, in Markdown, HTML and XML: one text from each pair.
*/
bool tests_report_runner_parity_layout()
{
    doc_rng          rng(0x5EED0034ull);
    struct dj_string demo = { 0u, NULL, 0u };

    D_RR_CHECK(dt::surfaces_equivalent());
    D_RR_CHECK(d_test_layout_surfaces_equivalent());
    D_RR_CHECK(d_test_layout_demo_render(&demo));

    const std::string c_demo(demo.text, demo.size);

    d_string_free_contents(&demo);

    if (c_demo != dt::demo_render())
    {
        return doc_differ("demo", 0u, c_demo, dt::demo_render());
    }

    for (std::size_t run = 0; run < 200; ++run)
    {
        doc_pair p;

        D_RR_CHECK(doc_fill(rng, p));

        for (int kind = 0; kind < doc_kinds; ++kind)
        {
            std::string cpp_text;
            std::string c_text;
            const bool  ok =
                doc_texts(kind,
                          [&](::djinterp::DDocumentRenderer& _r)
                          {
                              dt::render_test_report(p.cpp, _r);
                          },
                          [&](const struct dj_doc_renderer* _r)
                          {
                              return d_test_report_render_layout(&p.c, _r);
                          },
                          cpp_text,
                          c_text);

            D_RR_CHECK(ok);

            if (c_text != cpp_text)
            {
                return doc_differ(k_doc_kind_names[kind], run, c_text,
                                  cpp_text);
            }
        }
    }

    return true;
}

namespace
{

// doc_source
//   one random document's format and bytes, for both tiers' producers.
struct doc_source
{
    int         format;  // an enum dj_doc_format
    std::string bytes;   // what its producer gives
};

// doc_produce
//   the C producer over a doc_source.
int32_t doc_produce(void* _context, struct dj_string* _out)
{
    const doc_source* s = static_cast<const doc_source*>(_context);

    return d_string_append_buffer(_out, s->bytes.data(), s->bytes.size())
               ? 1
               : 0;
}

// doc_pack_once
//   one packing of `_sources` in each tier, to a buffer.
void doc_pack_once(const std::vector<doc_source>& _sources,
                   const std::string&             _base,
                   int                            _pack,
                   int                            _codec,
                   int                            _format,
                   bool&                          _cpp_ok,
                   bool&                          _c_ok,
                   std::string&                   _cpp_out,
                   std::string&                   _c_out)
{
    dt::DReportDocuments                               docs;
    std::vector<struct dj_test_report_document_source> c_docs;
    struct dj_string                                   out =
        { 0u, NULL, 0u };
    // DTestArchiveFormat orders gz and tar.gz the other way round
    const int                                          cpp_format =
        (_format == 2) ? 3 : ( (_format == 3) ? 2 : _format );

    for (std::size_t i = 0; i < _sources.size(); ++i)
    {
        const std::string bytes = _sources[i].bytes;
        struct dj_test_report_document_source s;

        docs.push_back(std::make_pair(
            static_cast< ::djinterp::DDocumentFormat>(_sources[i].format),
            dt::DReportDocumentProducer([bytes]() { return bytes; })));
        s.format  = _sources[i].format;
        s.produce = &doc_produce;
        s.context = const_cast<doc_source*>(&_sources[i]);
        c_docs.push_back(s);
    }

    _cpp_out.clear();
    _cpp_ok = dt::emit_report_to_buffer(
        _base, docs, static_cast<dt::DTestOutputPack>(_pack),
        static_cast<dt::DTestCompressor>(_codec),
        static_cast<dt::DTestArchiveFormat>(cpp_format), _cpp_out);
    _c_ok = d_test_report_emit_to_buffer(
        _base.c_str(), c_docs.empty() ? NULL : &c_docs[0], c_docs.size(),
        static_cast<int32_t>(_pack), static_cast<enum dj_codec_id>(_codec),
        static_cast<enum dj_format_id>(_format), &out);
    _c_out.assign((out.text != NULL) ? out.text : "", out.size);
    d_string_free_contents(&out);

    return;
}

}  // namespace

/*
tests_report_runner_parity_packing
  120 random sets of documents, each packed in both tiers to a buffer:
loose, compressed with every codec, in every container (a codec or a
container this build lacks fails alike): the same answer and the same
bytes. A container written across a second's turn is packed again once.
*/
bool tests_report_runner_parity_packing()
{
    static const int k_formats[] = { (int)D_DOC_FORMAT_PDF,
                                     (int)D_DOC_FORMAT_HTML,
                                     (int)D_DOC_FORMAT_TEXT,
                                     (int)D_DOC_FORMAT_MARKDOWN };
    doc_rng rng(0x5EED0035ull);

    for (std::size_t run = 0; run < 120; ++run)
    {
        std::vector<doc_source> sources(rng.below(4));
        const std::string       base   = rng.chance(50) ? "report"
                                                        : "dtest_" +
                                                          doc_text(rng);
        const int               pack   = static_cast<int>(rng.below(3));
        const int               codec  = static_cast<int>(rng.below(9));
        const int               format = static_cast<int>(rng.below(6));
        bool                    cpp_ok = false;
        bool                    c_ok   = false;
        std::string             cpp_out;
        std::string             c_out;

        for (std::size_t i = 0; i < sources.size(); ++i)
        {
            sources[i].format = k_formats[rng.below(4)];
            sources[i].bytes  = doc_text(rng) + doc_text(rng);
        }

        doc_pack_once(sources, base, pack, codec, format, cpp_ok, c_ok,
                      cpp_out, c_out);

        // a second's turn between the two, once
        if ( (pack == 2) &&
             (c_out != cpp_out) )
        {
            doc_pack_once(sources, base, pack, codec, format, cpp_ok, c_ok,
                          cpp_out, c_out);
        }

        D_RR_CHECK(cpp_ok == c_ok);

        if (c_out != cpp_out)
        {
            return doc_differ("packing", run, c_out, cpp_out);
        }
    }

    return true;
}

namespace
{

// doc_builders
//   a builder in each tier, each writing its console to a scratch file of
// its own, with no colour.
struct doc_builders
{
    doc_builders()
        : cpp_cap("dtest_rr_docs_cpp.txt"),
          c_cap("dtest_rr_docs_c.txt"),
          cpp()
    {
        cpp.set_file(cpp_cap.file());
        cpp.options().set<dt::DTestOption::color>(dt::DTestColor::never);
        d_test_report_builder_init(&c);
        d_test_report_builder_set_file(&c, c_cap.file());
        c.options.color = D_TEST_SUITE_COLOR_NEVER;
    }

    ~doc_builders()
    {
        d_test_report_builder_free(&c);
    }

    doc_builders(const doc_builders&)            = delete;
    doc_builders& operator=(const doc_builders&) = delete;

    DRrCapture                    cpp_cap;  // the C++ builder's console
    DRrCapture                    c_cap;    // the C builder's
    dt::DReportBuilder            cpp;      // the C++ builder
    struct dj_test_report_builder c;        // the C builder
};

}  // namespace

/*
tests_report_runner_parity_finish
  60 random runs through a builder in each tier, each finishing with a PDF
of the run or one a module, at a chosen path or by a pattern or by the
defaults, loose, compressed or in a container: one console, once each
tier's prefix is read as the other's, naming the same files, each of
which is there and starts as its kind does.
*/
bool tests_report_runner_parity_finish()
{
    doc_rng rng(0x5EED0036ull);

    for (std::size_t run = 0; run < 60; ++run)
    {
        doc_builders b;

        D_RR_CHECK(b.cpp_cap.valid() && b.c_cap.valid());

        // the run: modules of units, some of checks
        (void)b.cpp.set_title("docs");
        (void)d_test_report_builder_set_title(&b.c, "docs");

        const std::size_t modules = rng.below(4);

        for (std::size_t m = 0; m < modules; ++m)
        {
            const std::string name = "m" + std::to_string(m);

            b.cpp.module(name, std::string());
            (void)d_test_report_builder_module(&b.c, name.c_str(), NULL);

            const std::size_t units = 1u + rng.below(3);

            for (std::size_t u = 0; u < units; ++u)
            {
                const std::string unit = doc_text(rng);
                const bool        ok   = rng.chance(80);

                if (rng.chance(50))
                {
                    b.cpp.unit(unit, ok);
                    d_test_report_builder_unit(&b.c, unit.c_str(), ok);

                    continue;
                }

                b.cpp.open_unit(unit);
                d_test_report_builder_open_unit(&b.c, unit.c_str(), NULL);
                const std::string expression = doc_text(rng);

                b.cpp.check(expression, "1", "1", ok);
                d_test_report_builder_check(&b.c, expression.c_str(), "1",
                                            "1", ok);
                b.cpp.close_unit();
                d_test_report_builder_close_unit(&b.c);
            }
        }

        // the documents: split, naming and packing
        const bool        split   = rng.chance(50);
        const std::size_t naming  = rng.below(3);
        const int         pack    = static_cast<int>(rng.below(3));
        const int         codec   = rng.chance(50) ? (int)D_CODEC_ID_GZIP
                                                   : (int)D_CODEC_ID_STORE;
        const int         format  = rng.chance(50) ? (int)D_FORMAT_ID_ZIP
                                                   : (int)D_FORMAT_ID_TAR;
        struct dj_output_config packed = d_test_report_packaging_init();
        const std::string cpp_file = (pack == 2) ? "dtest_pd_cpp_box"
                                                 : "dtest_pd_cpp_whole.pdf";
        const std::string c_file   = (pack == 2) ? "dtest_pd_c_box"
                                                 : "dtest_pd_c_whole.pdf";

        b.cpp.use_pdf();
        d_test_report_builder_use_pdf(&b.c, NULL);

        if (split)
        {
            b.cpp.set_split(dt::DTestOutputSplit::per_module);
            d_test_report_builder_set_split(&b.c,
                                            D_TEST_SUITE_SPLIT_PER_MODULE);
        }

        // a chosen path, a pattern, or neither
        if (naming == 0)
        {
            b.cpp.set_output_file(cpp_file);
            d_test_report_builder_set_output_file(&b.c, c_file.c_str());
        }
        else if (naming == 1)
        {
            b.cpp.set_file_name_pattern("dtest_pd_cpp_{index}_{module}.{ext}");
            D_RR_CHECK(d_test_report_builder_set_file_name_pattern(
                &b.c, "dtest_pd_c_{index}_{module}.{ext}"));
        }

        b.cpp.options().set<dt::DTestOption::pack>(
            static_cast<dt::DTestOutputPack>(pack));
        b.cpp.options().set<dt::DTestOption::compressor>(
            static_cast<dt::DTestCompressor>(codec));
        b.cpp.options().set<dt::DTestOption::archive_format>(
            static_cast<dt::DTestArchiveFormat>(format));
        packed.pack   = static_cast<int32_t>(pack);
        packed.codec  = static_cast<enum dj_codec_id>(codec);
        packed.format = static_cast<enum dj_format_id>(format);
        d_test_report_builder_set_packaging(&b.c, &packed);

        // what each file starts with: a ZIP's mark, a gzip member's, a
        // PDF's; a tar starts with its first entry's name
        const std::string head =
            (pack == 2) ? ( (format == (int)D_FORMAT_ID_ZIP) ? "PK" : "" )
                        : ( ( (pack == 1) &&
                              (codec != (int)D_CODEC_ID_STORE) )
                                ? "\x1f\x8b"
                                : "%PDF-" );

        // the C++ first: where both tiers name a file alike, the C's
        // overwrites it, and both consoles still name it
        const int                      cpp_code  = b.cpp.finish();
        const std::vector<std::string> cpp_files =
            doc_written(b.cpp_cap.text());

        for (std::size_t i = 0; i < cpp_files.size(); ++i)
        {
            D_RR_CHECK(doc_head(cpp_files[i], head));
        }

        const int         c_code   = d_test_report_builder_finish(&b.c);
        const std::string c_text   = b.c_cap.text();
        const std::string cpp_text = doc_replace(b.cpp_cap.text(),
                                                 "dtest_pd_cpp_",
                                                 "dtest_pd_c_");

        // the files go before a difference is told
        const std::vector<std::string> c_files = doc_written(c_text);
        bool                           heads   = true;

        for (std::size_t i = 0; i < c_files.size(); ++i)
        {
            heads = doc_head(c_files[i], head) && heads;
            (void)std::remove(c_files[i].c_str());
        }

        for (std::size_t i = 0; i < cpp_files.size(); ++i)
        {
            (void)std::remove(cpp_files[i].c_str());
        }

        if (c_text != cpp_text)
        {
            return doc_differ("finish", run, c_text, cpp_text);
        }

        D_RR_CHECK(heads);
        D_RR_CHECK(c_code == cpp_code);
        D_RR_CHECK(c_files.size() == cpp_files.size());
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
