/*******************************************************************************
* djinterp [test.output]                                   test_layout_suite.hpp
*
* The layout subframework's own test module.
*   The layout subframework's own tests, and the new home of the two demos
* that once shipped inside the library's headers.
*
*   Why they moved. report_dialect.hpp carried a demo section, and
* report_surfaces.hpp a demo of equivalence. Both asserted something true and
* worth asserting, but a library header cannot be run by the harness: the code
* was compiled and never run, so a regression in the interpreter would have
* shipped unseen. Here the same code is a module the runner runs, and a
* failure is reported rather than only compiled. report_surfaces.hpp kept its
* first sections: the surfaces themselves are library; only the assertions
* about them were tests.
*
*   What it covers. Four surfaces, one term: the combinator, the cursor, the
* aggregate spec and the block DSL each build the same document, and all four
* render alike; this is the subframework's central claim, and the one that
* breaks quietly when a builder drifts. The four passes: demo_render runs
* number, outline, emit and run end to end, so the numbering, the generated
* table of contents, the sections' depths and a rendered table must all be
* right for its output to match. Depth: a nested section numbers 1.1, which
* the flat layout literals of each level this stack replaced could not say.
*
*   Its floor is C++17: layout.hpp's is C++14, and test_report_runner.hpp's
* buffer needs C++17. Below it the header is empty.
*
* HOW TO USE
* ----------
*   A runner registers the layout subframework's tests on its DReportBuilder:
*
*     register_layout_tests(rb);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_layout_suite.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURES
    --------
    1.  The checks' helpers
    2.  One document, four ways
    3.  surfaces_equivalent
2.  THE WORKED EXAMPLE
    ------------------
3.  THE MODULE
    ----------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_LAYOUT_SUITE_HPP
#define DJINTERP_TEST_OUTPUT_TEST_LAYOUT_SUITE_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the buffer.hpp it reaches
// needs C++17. Every level compiles first; a port down waits until something
// needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../cpp/util/document/report_surfaces.hpp"  // the surfaces
#include "../../../../cpp/util/document/report_dialect.hpp"   // DReportOp
#include "../../../../cpp/util/document/layout/layout_parse.hpp"  // the DSL
#include "../../../../cpp/functional/maybe.hpp"  // maybe, just, nothing
#include "../../../../cpp/util/document/layout/layout.hpp"  // DLayoutDoc, DLayoutAtom
#include "../../../../cpp/util/document/layout/layout_interpret.hpp"  // DRenderAction
#include "../../../../cpp/util/document/templates/document_attributes.hpp"  // DDocAttributes
#include "../../../../cpp/util/document/templates/document_renderer.hpp"  // DPlainDocumentRenderer
#include "../../../parse/cpp/parse.hpp"  // DParseResult
#include "./test_report_runner.hpp"      // DReportBuilder, D_CHECK_EQ
#include "./test_layout.hpp"             // render_report_layout


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  FIXTURES
//==============================================================================
//   moved as they were from report_surfaces.hpp. Each builds the same document
// through another front end; the module below renders all four and compares.

// 1.1    The checks' helpers
//------------------------------------------------------------------------------

/**
 * @brief Says whether `_haystack` holds `_needle`, so a check reads as a
 *        comparison, not a search.
 *
 * @param[in] _haystack  the text.
 * @param[in] _needle    what to find.
 * @return `true` when it is there.
 */
D_NODISCARD inline
bool
contains_helper(
    const std::string& _haystack,
    const std::string& _needle
)
{
    return (_haystack.find(_needle) != std::string::npos);
}

/**
 * @brief Counts `_c` in `_text`, so a check reads as a comparison.
 *
 * @param[in] _text  the text.
 * @param[in] _c     the character.
 * @return how many times it is there.
 */
D_NODISCARD inline
std::size_t
count_helper(
    const std::string& _text,
    char               _c
)
{
    std::size_t n = 0;

    // each character that is `_c`
    for (std::size_t i = 0; i < _text.size(); ++i)
    {
        if (_text[i] == _c)
        {
            ++n;
        }
    }

    return n;
}

// 1.2    One document, four ways
//------------------------------------------------------------------------------

/**
 * @brief Gives the document as the block DSL's source.
 *
 * @warning Allocates.
 *
 * @return the source.
 */
D_NODISCARD inline
std::string
report_dsl_source()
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

/**
 * @brief Builds the document on the functional surface, as
 *        report_dialect.hpp's combinators do.
 *
 * @warning Allocates.
 *
 * @return the term.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
build_via_combinator()
{
    return body({
        cover({ std::pair<std::string, std::string>("subtitle",
                                                    "nightly build"),
                std::pair<std::string, std::string>("author",
                                                    "teer") }),
        clearpage(),
        toc(),
        clearpage(),
        section("Introduction",
                { content("intro.body"),
                  section("Motivation",
                          { content("intro.motivation") }) }),
        section("Results",
                { table("results.table") }) });
}

/**
 * @brief Builds the document on the procedural surface, with the cursor.
 *
 * @warning Allocates.
 *
 * @return the term.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
build_via_cursor()
{
    DReportDocument doc{};

    doc.cover({ std::pair<std::string, std::string>("subtitle",
                                                    "nightly build"),
                std::pair<std::string, std::string>("author",
                                                    "teer") })
        .clearpage()
        .toc()
        .clearpage();

    // the section Introduction, holding Motivation
    doc.open_section("Introduction");
    doc.content("intro.body");
    doc.open_section("Motivation")
        .content("intro.motivation")
        .close_section();
    doc.close_section();

    // the section Results
    doc.open_section("Results")
        .table("results.table")
        .close_section();

    return doc.build();
}

/**
 * @brief Builds the document on the declarative surface, as an aggregate
 *        spec.
 *
 * @warning Allocates.
 *
 * @return the term.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
build_via_spec()
{
    DDocumentSpec doc = {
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

    return to_layout(doc);
}

// 1.3    surfaces_equivalent
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Renders a term to plain text through the report's pipeline,
     *        with "djinterp" as its title.
     *
     * @warning Allocates.
     *
     * @param[in] _doc   the term.
     * @param[in] _sig   the dialect's signature.
     * @param[in] _body  the content's resolver.
     * @return the text.
     */
    D_NODISCARD inline
    std::string
    render_plain_helper(
        const DLayoutDoc<DReportOp>&       _doc,
        const DLayoutSignature<DReportOp>& _sig,
        const DContentResolver&            _body
    )
    {
        DDocAttributes         meta{};
        DPlainDocumentRenderer renderer{};

        meta.set(std::string("title"),
                 std::string("djinterp"));

        render_report_layout(_doc,
                             _sig,
                             _body,
                             meta,
                             renderer);

        return renderer.str();
    }

    /**
     * @brief Gives the content resolver the four surfaces share, so only
     *        their building differs.
     *
     * @warning Allocates.
     *
     * @return the resolver: a paragraph for each of the three keys.
     */
    D_NODISCARD inline
    DContentResolver
    shared_resolver_helper()
    {
        return [](const DLayoutAtom& _ref) -> DMaybe<DRenderAction>
        {
            // the introduction's prose
            if (_ref.key == "intro.body")
            {
                return just(DRenderAction([](DDocumentRenderer& _r)
                    {
                        _r.paragraph(std::string("intro prose"),
                                     DDocAttributes());
                    }));
            }

            // the motivation's prose
            if (_ref.key == "intro.motivation")
            {
                return just(DRenderAction([](DDocumentRenderer& _r)
                    {
                        _r.paragraph(std::string("motivation prose"),
                                     DDocAttributes());
                    }));
            }

            // the results, as a stand-in line
            if (_ref.key == "results.table")
            {
                return just(DRenderAction([](DDocumentRenderer& _r)
                    {
                        _r.paragraph(std::string("<table>"),
                                     DDocAttributes());
                    }));
            }

            return nothing<DRenderAction>();
        };
    }

NS_END  // internal

/**
 * @brief Builds the document four ways, renders each through the same
 *        pipeline, and says whether all four agree: the proof that the
 *        surfaces are front ends over one term.
 *
 * @warning Allocates.
 *
 * @return `true` when they agree, and the DSL's source parsed.
 */
D_NODISCARD inline
bool
surfaces_equivalent()
{
    const DContentResolver            body = internal::shared_resolver_helper();
    const DLayoutSignature<DReportOp> sig  = make_report_signature();
    const std::string                 a    =
        internal::render_plain_helper(build_via_combinator(),
                                      sig,
                                      body);
    const std::string                 b    =
        internal::render_plain_helper(build_via_cursor(),
                                      sig,
                                      body);
    const std::string                 c    =
        internal::render_plain_helper(build_via_spec(),
                                      sig,
                                      body);

    parse::DParseResult<DLayoutDoc<DReportOp> > parsed =
        parse_document(report_dsl_source(),
                       report_grammar());

    // the DSL's source did not parse
    if (!parsed.ok())
    {
        return false;
    }

    const std::string d = internal::render_plain_helper(parsed.value(),
                                                        sig,
                                                        body);

    return ( (a == b)  &&
             (a == c)  &&
             (a == d) );
}


//==============================================================================
// 2.  THE WORKED EXAMPLE
//==============================================================================

NS_INTERNAL

    /**
     * @brief Gives the worked example's content resolver: two paragraphs and
     *        a table, resolved late, by name (a map, a file or a live
     *        computation lives wherever such a closure closes over; here,
     *        inline).
     *
     * @warning Allocates.
     *
     * @return the resolver.
     */
    D_NODISCARD inline
    DContentResolver
    demo_resolver_helper()
    {
        return [](const DLayoutAtom& _ref) -> DMaybe<DRenderAction>
        {
            // the introduction's prose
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

            // the motivation's prose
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

            // the results' table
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
                        _r.cell(std::string("Assertions"),
                                DDocAttributes());
                        _r.cell(std::string("412/412"),
                                DDocAttributes());
                        _r.end_row();
                        _r.end_table();
                    }));
            }

            return nothing<DRenderAction>();
        };
    }

NS_END  // internal

/**
 * @brief Builds a document on the combinator surface, resolves its content by
 *        name, and renders it to plain text: the whole pipeline (build,
 *        number, outline, emit, run) in one example that stands alone.
 *
 * @warning Allocates.
 *
 * @return the text.
 */
D_NODISCARD inline
std::string
demo_render()
{
    // the structure, nested by value on the combinator surface
    const DLayoutDoc<DReportOp>       doc  = build_via_combinator();
    const DLayoutSignature<DReportOp> sig  = make_report_signature();
    const DContentResolver            body = internal::demo_resolver_helper();

    // the metadata answers meta_ref leaves and seeds constructs (the cover's
    // title)
    return internal::render_plain_helper(doc,
                                         sig,
                                         body);
}


//==============================================================================
// 3.  THE MODULE
//==============================================================================

/**
 * @brief Records the layout subframework's checks on `_rb`, beside a
 *        runner's other modules.
 *
 * @warning Allocates.
 *
 * @param[in,out] _rb  the builder.
 *
 *     DReportBuilder rb;
 *     register_layout_tests(rb);
 *     rb.finish();
 */
inline
void
register_layout_tests(
    DReportBuilder& _rb
)
{
    _rb.module("layout");

    // the central claim
    _rb.open_unit("surfaces",
                  "the four declaration front ends build one term");

    D_CHECK_EQ(_rb,
               surfaces_equivalent(),
               true);

    _rb.close_unit();

    // the interpreter's four passes
    _rb.open_unit("interpreter",
                  "number -> outline -> emit -> run, end to end");

    const std::string rendered = demo_render();

    // the generated table of contents, and the depth the flat layouts could
    // not say
    D_CHECK_EQ(_rb,
               contains_helper(rendered,
                               "Contents"),
               true);
    D_CHECK_EQ(_rb,
               contains_helper(rendered,
                               "1  Introduction"),
               true);
    D_CHECK_EQ(_rb,
               contains_helper(rendered,
                               "1.1  Motivation"),
               true);
    D_CHECK_EQ(_rb,
               contains_helper(rendered,
                               "2  Results"),
               true);

    // the cover's metadata and a rendered table reached the output
    D_CHECK_EQ(_rb,
               contains_helper(rendered,
                               "nightly build"),
               true);
    D_CHECK_EQ(_rb,
               contains_helper(rendered,
                               "Assertions"),
               true);

    // a page break between the cover, the contents and the body
    D_CHECK_EQ(_rb,
               count_helper(rendered,
                            '\f'),
               std::size_t(2));

    _rb.close_unit();

    return;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_LAYOUT_SUITE_HPP
