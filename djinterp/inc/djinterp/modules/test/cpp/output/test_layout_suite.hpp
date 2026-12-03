/*******************************************************************************
* djinterp [cpp][test]                                     test_layout_suite.hpp
*
*   The layout subframework's own test module - and the new home of the two
* demos that used to ship inside the library headers.
*
* WHY THEY MOVED
* --------------
*   report_dialect.hpp carried a demo section and report_surfaces.hpp an
* Equivalence demo.  Both asserted something true and worth asserting, but a
* library header cannot be exercised by the harness: the code was compiled and
* never run, so a regression in the interpreter would have shipped silently.
* Here the same code is a module the runner executes, and a failure is reported
* rather than merely compiled.  Sections I-III of report_surfaces.hpp stayed put
* - the surfaces themselves are library; only the assertions about them were
* tests.
*
*   What it covers.
*     1. Four surfaces, one term.  The combinator, cursor, aggregate-spec and
*        block-DSL front ends each build the same document; all four render
*        identically.  This is the subframework's central claim, and it is the
*        one that silently breaks when a builder drifts.
*     2. The four passes.  demo_render exercises number -> outline -> emit ->
*        run end to end: the numbering, the generated table of contents, the
*        section depths and a rendered table all have to be right for its output
*        to match.
*     3. Depth.  A nested section numbers 1.1, which is precisely what the flat
*        per-level layout literals this stack replaced could not express.
*
* PORTABILITY
* -----------
*   C++17: layout.hpp's floor is C++14, and test_report_runner.hpp's buffer
* needs C++17.  Empty below it.
*
* HOW TO USE
* ----------
*   A runner registers the layout subframework's tests on its report_builder:
*
*     register_layout_tests(rb);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/output/test_layout_suite.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.24
*                                                            revised: 2026.10.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURES                    (build the same document four ways)
    ---------------------------------------------------------------
2.  demo_render                 (assemble + render, the worked example)
    -------------------------------------------------------------------
3.  register_layout_tests       (the module the runner executes)
    ------------------------------------------------------------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_LAYOUT_SUITE_HPP
#define DJINTERP_TEST_OUTPUT_TEST_LAYOUT_SUITE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but core/container/buffer/buffer.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // unused here
// djinterp
#include "../../../../cpp/djinterp.hpp"                 // framework root
#include "../../../../cpp/util/document/report_surfaces.hpp" // the three surfaces
#include "../../../../cpp/util/document/report_dialect.hpp" // DReportOp +
                                                        // combinators
#include "../../../../cpp/util/document/layout/layout_parse.hpp" // the block-DSL surface
#include "./test_report_runner.hpp"                     // report_builder,
                                                        // D_CHECK_EQ
#include "./test_layout.hpp"                            // render_report_layout


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  FIXTURES
//==============================================================================
//   Moved verbatim from report_surfaces.hpp's section IV.  Each builds the SAME
// document through a different front end; the module below renders all four and
// compares.


// contains_helper / count_helper
//   helpers: substring presence and character frequency, so a check reads as a
// comparison rather than as a search expression.
D_NODISCARD inline bool contains_helper(
    const std::string& _haystack,
    const std::string& _needle
)
{
    return (_haystack.find(_needle) != std::string::npos);
}

D_NODISCARD inline std::size_t count_helper(
    const std::string& _text,
    char               _c
)
{
    std::size_t _n = 0;

    for (std::size_t _i = 0; _i < _text.size(); ++_i)
    {
        if (_text[_i] == _c)
        {
            ++_n;
        }
    }

    return _n;
}


// report_dsl_source
//   the same document as a block-DSL string.
D_NODISCARD inline std::string report_dsl_source()
{
    return std::string(
        "cover subtitle=\"nightly build\" author=\"teer\"\n"
        "clearpage\n"
        "toc\n"
        "clearpage\n"
        "section \"Introduction\" {\n"
        "    content \"intro.body\"\n"
        "    section \"Motivation\" { content \"intro.motivation\" }\n"
        "}\n"
        "section \"Results\" { table \"results.table\" }\n");
}

// build_via_combinator
//   the functional surface (mirrors report_dialect.hpp).
D_NODISCARD inline DLayoutDoc<DReportOp> build_via_combinator()
{
    return body({
        cover(
            { std::pair<std::string, std::string>("subtitle", "nightly build"),
                std::pair<std::string, std::string>("author",   "teer") }),
        clearpage(),
        toc(),
        clearpage(),
        section("Introduction", {
            content("intro.body"),
            section("Motivation", {
                content("intro.motivation") }) }),
        section("Results", {
            table("results.table") }) });
}

// build_via_cursor
//   the procedural surface.
D_NODISCARD inline DLayoutDoc<DReportOp> build_via_cursor()
{
    DReportDocument _doc;

    _doc.cover(
        { std::pair<std::string, std::string>("subtitle", "nightly build"),
                 std::pair<std::string, std::string>("author",   "teer") })
        .clearpage()
        .toc()
        .clearpage();

    _doc.open_section("Introduction");
        _doc.content("intro.body");
        _doc.open_section("Motivation")
                .content("intro.motivation")
            .close_section();
    _doc.close_section();

    _doc.open_section("Results")
            .table("results.table")
        .close_section();

    return _doc.build();
}

// build_via_spec
//   the declarative surface.
D_NODISCARD inline DLayoutDoc<DReportOp> build_via_spec()
{
    DDocumentSpec _doc = {
        {
            DCoverSpec{ { std::pair<std::string, std::string>("subtitle",
                                                              "nightly build"),
                          std::pair<std::string, std::string>("author",
                                                              "teer") } },
            DBreakSpec{},
            DTocSpec{},
            DBreakSpec{},
            DSectionSpec{ "Introduction", {
                DContentSpec{ "intro.body" },
                DSectionSpec{ "Motivation", {
                    DContentSpec{ "intro.motivation" } } } } },
            DSectionSpec{ "Results", {
                DTableSpec{ "results.table" } } },
        }
    };

    return to_layout(_doc);
}

// surfaces_equivalent
//   function: build the document four ways, render each through the same
// pipeline, and report whether all four agree.  The proof that the surfaces are
// front-ends over one term.
D_NODISCARD inline bool surfaces_equivalent()
{
    // a shared content resolver + metadata, so only the CONSTRUCTION differs
    DContentResolver _body =
        [](const DLayoutAtom& _ref) -> maybe<DRenderAction>
        {
            if (_ref.key == "intro.body")
            {
                return just(DRenderAction([](DDocumentRenderer& _r)
                    { _r.paragraph(std::string("intro prose"),
                                   DDocAttributes()); }));
            }
            if (_ref.key == "intro.motivation")
            {
                return just(DRenderAction([](DDocumentRenderer& _r)
                    { _r.paragraph(std::string("motivation prose"),
                                   DDocAttributes()); }));
            }
            if (_ref.key == "results.table")
            {
                return just(DRenderAction([](DDocumentRenderer& _r)
                    { _r.paragraph(std::string("<table>"), DDocAttributes());
                    }));
            }
            return nothing<DRenderAction>();
        };

    DLayoutSignature<DReportOp> _sig = make_report_signature();

    // render helper
    struct local
    {
        static std::string
        run(const DLayoutDoc<DReportOp>&  _doc,
            const DLayoutSignature<DReportOp>& _sig,
            DContentResolver              _body)
        {
            DDocAttributes _meta;
            _meta.set(std::string("title"), std::string("djinterp"));

            DPlainDocumentRenderer _renderer;
            render_report_layout(_doc, _sig, _body, _meta, _renderer);

            return _renderer.str();
        }
    };

    const std::string _a = local::run(build_via_combinator(), _sig, _body);
    const std::string _b = local::run(build_via_cursor(),     _sig, _body);
    const std::string _c = local::run(build_via_spec(),       _sig, _body);

    parse::parse_result<DLayoutDoc<DReportOp> > _parsed =
        parse_document(report_dsl_source(), report_grammar());

    if (!_parsed.ok())
    {
        return false;
    }

    const std::string _d = local::run(_parsed.value(), _sig, _body);

    return ( (_a == _b) &&
             (_a == _c) &&
             (_a == _d) );
}




//==============================================================================
// 2.  demo_render
//==============================================================================

// demo_render
//   function: assemble a document with the combinator surface, resolve its
// content by name, and render it to plain text.  A self-contained illustration
// of the whole pipeline (build -> number -> outline -> emit -> run).
D_NODISCARD inline std::string demo_render()
{
    // structure (combinator surface) - nests by value
    DLayoutDoc<DReportOp> _doc = body({
        cover(
            { std::pair<std::string, std::string>("subtitle", "nightly build"),
                std::pair<std::string, std::string>("author",   "teer") }),
        clearpage(),
        toc(),
        clearpage(),
        section("Introduction", {
            content("intro.body"),
            section("Motivation", {
                content("intro.motivation") }) }),
        section("Results", {
            table("results.table") }) });

    DLayoutSignature<DReportOp> _sig = make_report_signature();

    // content - resolved late, by name (a map / file / live computation lives
    // wherever this closure closes over; here, inline)
    DContentResolver _body =
        [](const DLayoutAtom& _ref) -> maybe<DRenderAction>
        {
            if (_ref.key == "intro.body")
            {
                return just(DRenderAction(
                    [](DDocumentRenderer& _r)
                    {
                        _r.paragraph(
                            std::string("djinterp expresses document "
                                        "structure as data."),
                            DDocAttributes());
                    }));
            }

            if (_ref.key == "intro.motivation")
            {
                return just(DRenderAction(
                    [](DDocumentRenderer& _r)
                    {
                        _r.paragraph(
                            std::string("One term, many surfaces, many "
                                        "render targets."),
                            DDocAttributes());
                    }));
            }

            if (_ref.key == "results.table")
            {
                return just(DRenderAction(
                    [](DDocumentRenderer& _r)
                    {
                        _r.begin_table(DDocAttributes());
                        _r.table_column(std::string("Metric"),
                                        DDocAttributes());
                        _r.table_column(std::string("Value"),
                                        DDocAttributes());
                        _r.begin_row(DDocAttributes());
                        _r.cell(std::string("Assertions"), DDocAttributes());
                        _r.cell(std::string("412/412"),    DDocAttributes());
                        _r.end_row();
                        _r.end_table();
                    }));
            }

            return nothing<DRenderAction>();
        };

    // metadata - answers meta_ref leaves and seeds constructs (the cover title)
    DDocAttributes _meta;
    _meta.set(std::string("title"), std::string("djinterp"));

    DPlainDocumentRenderer _renderer;
    render_report_layout(_doc, _sig, _body, _meta, _renderer);

    return _renderer.str();
}




//==============================================================================
// 3.  register_layout_tests
//==============================================================================

// register_layout_tests
//   function: record the layout subframework's checks against _rb.  Call it
// from a runner alongside the other modules.
//
//   report_builder rb;
//   register_layout_tests(rb);
//   rb.finish();
inline
void register_layout_tests(
    report_builder& _rb
)
{
    _rb.module("layout");

    // - the central claim ---------------------------------------------------

    _rb.open_unit("surfaces",
                  "the four declaration front ends build one term");

    D_CHECK_EQ(_rb, surfaces_equivalent(), true);

    _rb.close_unit();

    // - the interpreter's four passes ---------------------------------------

    _rb.open_unit("interpreter",
                  "number -> outline -> emit -> run, end to end");

    const std::string _rendered = demo_render();

    // the generated table of contents, and the depth the flat layouts could
    // not express
    D_CHECK_EQ(_rb, contains_helper(_rendered, "Contents"),        true);
    D_CHECK_EQ(_rb, contains_helper(_rendered, "1  Introduction"), true);
    D_CHECK_EQ(_rb, contains_helper(_rendered, "1.1  Motivation"), true);
    D_CHECK_EQ(_rb, contains_helper(_rendered, "2  Results"),      true);

    // the cover's metadata and a rendered table reached the output
    D_CHECK_EQ(_rb, contains_helper(_rendered, "nightly build"),   true);
    D_CHECK_EQ(_rb, contains_helper(_rendered, "Assertions"),      true);

    // a page break separates cover, contents and body
    D_CHECK_EQ(_rb, count_helper(_rendered, '\f'), std::size_t(2));

    _rb.close_unit();


    return;
}


NS_END  // test
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEST_OUTPUT_TEST_LAYOUT_SUITE_HPP
