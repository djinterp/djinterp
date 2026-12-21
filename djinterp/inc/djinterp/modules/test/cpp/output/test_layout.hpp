/*******************************************************************************
* djinterp [test.output]                                         test_layout.hpp
*
* A finished report as a layout term, rendered by the interpreter.
*   The structural half of the report's layout-driven render: it folds a
* finished DTestReport into a layout term and hands the term to the
* interpreter. It is what retired the two traversals written by hand.
*
*   What it replaced. test_render.hpp had report_layout (seven literal slots)
* and render_report, a walk for each string format, with escaping_sink and
* four literal layout_*() tables; test_render_pdf.hpp had pdf_layout (the same
* seven slots as lists of styled ops) and a second walk, the same in structure
* and differing only in what it emitted (its own banner called the two "a
* candidate to factor into one visitor-driven walk"). Both are now one fold to
* a term, and the interpreter's one fold over it.
*
*   DTest defines no new constructs, and that is the point. A test report is a
* cover, a table of contents, and nested numbered sections holding content;
* report_dialect.hpp names exactly that set already (body, cover, clearpage,
* toc, section, with content as a body_ref leaf). So this header registers
* nothing and lowers nothing: it builds a DReportOp term with the dialect's own
* combinators and hands it to the dialect's own signature. Were DTest to need
* a construct the dialect lacks, the fix would be a lowering in a dialect
* header, not a special case here.
*
*   The mapping:
*
*     DTestReport   -> body{ cover, clearpage, toc, clearpage, sections... }
*     DReportModule -> section(module name) { content(summary), units }
*     DReportUnit   -> section(unit name)   { content(assertion table) }
*     DReportCheck  -> a row of that table  (test_report_content.hpp)
*
* The numbering and the table of contents come from the interpreter's passes:
* modules number 1, 2, 3 and their units 1.1, 1.2, which the old flat
* report_layout could not say at all, having one literal for each level and no
* notion of depth.
*
*   Content is resolved late, by name. The term carries keys, not text; the
* resolver binds them against the report as it renders
* (test_report_content.hpp). The report is borrowed by reference into that
* closure, so it must outlive the render: the lifetime rule test_output's
* deferred producers already had, which the entry points below keep by
* building and rendering within one call.
*
*   Its floor is layout.hpp's, C++14 (the interpreter's higher-order
* deduction); below it the header is empty.
*
* HOW TO USE
* ----------
*     render_test_report(report, renderer);
*
*   render_report_layout takes a layout term and a signature of the caller's
* own.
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
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_layout.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TERM
    --------
2.  THE METADATA
    ------------
3.  THE RESOLVER
    ------------
4.  RENDERING
    ---------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_LAYOUT_HPP
#define DJINTERP_TEST_OUTPUT_TEST_LAYOUT_HPP 1

// the floor, for now: below C++14 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the layout.hpp it reaches
// needs C++14. Every level compiles first; a port down waits until something
// needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../cpp/util/document/report_dialect.hpp"  // DReportOp
#include "../../../../cpp/util/document/layout/layout_interpret.hpp"  // render
#include "../../../../cpp/functional/maybe.hpp"  // maybe, just, nothing
#include "../../../../cpp/util/document/layout/layout.hpp"  // DLayoutDoc, DLayoutAtom
#include "../../../../cpp/util/document/templates/document_attributes.hpp"  // DDocAttributes
#include "../../../../cpp/util/document/templates/document_renderer.hpp"  // DDocumentRenderer
#include "./test_report_content.hpp"     // resolve_report_content, the keys
#include "./test_report.hpp"             // DTestReport


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE TERM
//==============================================================================

/**
 * @brief Folds the report's model into the document's term: structure only;
 *        every piece of text that is content rather than structure leaves as
 *        a named body_ref, resolved later.
 *
 * @warning Allocates.
 *
 * @param[in] _report  the report.
 * @return the term, an ordinary DLayoutDoc: the interpreter cannot tell it
 *         was built here rather than by the cursor, the aggregate spec or the
 *         block-form parser.
 */
D_NODISCARD inline
::djinterp::DLayoutDoc< ::djinterp::DReportOp>
report_to_layout(
    const DTestReport& _report
)
{
    using ::djinterp::DLayoutDoc;
    using ::djinterp::DReportOp;

    std::vector<DLayoutDoc<DReportOp> > top{};

    // the cover, then a table of contents, each on a page of its own
    top.push_back(::djinterp::cover({
        std::pair<std::string, std::string>("subtitle",
                                            _report.subtitle),
        std::pair<std::string, std::string>("author",
                                            _report.author) }));
    top.push_back(::djinterp::clearpage());
    top.push_back(::djinterp::toc());
    top.push_back(::djinterp::clearpage());

    // the run's figures, as a numbered section of their own
    top.push_back(::djinterp::section(
        std::string("Summary"),
        { ::djinterp::content(content_key_run_summary()) }));

    // a section for each module, holding a section for each unit
    for (std::size_t m = 0; m < _report.modules.size(); ++m)
    {
        const DReportModule&                module = _report.modules[m];
        std::vector<DLayoutDoc<DReportOp> > module_children{};

        // the module's own figures lead its section
        module_children.push_back(
            ::djinterp::content(content_key_module_summary(m)));

        // each unit: its table of assertions is its whole body; its
        // descriptor rides inside the table's emission, not beside it
        for (std::size_t u = 0; u < module.units.size(); ++u)
        {
            std::vector<DLayoutDoc<DReportOp> > unit_children{};

            unit_children.push_back(
                ::djinterp::content(content_key_unit(m,
                                                     u)));

            module_children.push_back(
                ::djinterp::section(module.units[u].name,
                                    unit_children));
        }

        top.push_back(::djinterp::section(module.name,
                                          module_children));
    }

    return ::djinterp::body(top);
}


//==============================================================================
// 2.  THE METADATA
//==============================================================================

/**
 * @brief Gives the flat bag meta_ref leaves resolve against, and that the
 *        cover reads its title, subtitle and author from.
 *
 * @warning Allocates.
 *
 * @param[in] _report  the report.
 * @return the bag; a field of the report with nothing in it is not bound, so
 *         a cover renders what is there rather than a row of empty labels.
 */
D_NODISCARD inline
::djinterp::DDocAttributes
report_metadata_bag(
    const DTestReport& _report
)
{
    ::djinterp::DDocAttributes bag{};

    // the title, when there is one
    if (!_report.title.empty())
    {
        bag.set(std::string("title"),
                _report.title);
    }

    // the subtitle, when there is one
    if (!_report.subtitle.empty())
    {
        bag.set(std::string("subtitle"),
                _report.subtitle);
    }

    // the author, when there is one
    if (!_report.author.empty())
    {
        bag.set(std::string("author"),
                _report.author);
    }

    return bag;
}


//==============================================================================
// 3.  THE RESOLVER
//==============================================================================

/**
 * @brief Gives the content's side of the boundary: a body_ref's key to how it
 *        emits, bound against `_report`.
 *
 * @warning Allocates.
 *
 * @param[in] _report  the report, borrowed by pointer into the resolver.
 * @return the resolver.
 *
 * `_report` must outlive every use of the resolver. The entry points below
 * build and render within one call, so it holds for them; a caller that keeps
 * the resolver takes the duty on.
 */
D_NODISCARD inline
::djinterp::DContentResolver
make_report_resolver(
    const DTestReport& _report
)
{
    const DTestReport* borrowed = &_report;

    return ::djinterp::DContentResolver(
        [borrowed](const ::djinterp::DLayoutAtom& _ref)
            -> ::djinterp::DMaybe< ::djinterp::DRenderAction>
        {
            const std::string key = _ref.key;

            // a key this report does not bind is a graceful hole, by the
            // interpreter's contract, decided by the predicate, so nothing is
            // rendered twice
            if (!report_binds_content(*borrowed,
                                      key))
            {
                return ::djinterp::nothing< ::djinterp::DRenderAction>();
            }

            return ::djinterp::just(::djinterp::DRenderAction(
                [borrowed, key](::djinterp::DDocumentRenderer& _r)
                {
                    (void)resolve_report_content(*borrowed,
                                                 key,
                                                 _r);
                }));
        });
}


//==============================================================================
// 4.  RENDERING
//==============================================================================

/**
 * @brief layout_interpret.hpp's render_document for a DReportOp term: number
 *        it, gather its outline, emit it, and run the emission against
 *        `_renderer` between begin_document and end_document.
 *
 * @warning Allocates.
 *
 * @param[in]     _doc        the term.
 * @param[in]     _signature  the dialect's signature.
 * @param[in]     _body       the content's resolver.
 * @param[in]     _metadata   the bag meta_ref leaves resolve against.
 * @param[in,out] _renderer   the renderer.
 *
 * The template arguments are named, as an annotated term's atom type is never
 * deduced: DLayoutDoc is an alias whose atom sits in a nested name specifier.
 */
inline
void
render_report_layout(
    const ::djinterp::DLayoutDoc< ::djinterp::DReportOp>&       _doc,
    const ::djinterp::DLayoutSignature< ::djinterp::DReportOp>& _signature,
    const ::djinterp::DContentResolver&                         _body,
    const ::djinterp::DDocAttributes&                           _metadata,
    ::djinterp::DDocumentRenderer&                              _renderer
)
{
    ::djinterp::render_document< ::djinterp::DReportOp,
                                 ::djinterp::DLayoutAtom>(_doc,
                                                          _signature,
                                                          _body,
                                                          _metadata,
                                                          _renderer);

    return;
}

/**
 * @brief The whole pipeline for one report: fold it to a term, bind its
 *        content, and drive `_renderer` through the interpreter (number,
 *        outline, emit, run). One walk, any dialect.
 *
 * @warning Allocates.
 *
 * @param[in]     _report    the report.
 * @param[in,out] _renderer  the renderer.
 */
inline
void
render_test_report(
    const DTestReport&             _report,
    ::djinterp::DDocumentRenderer& _renderer
)
{
    render_report_layout(report_to_layout(_report),
                         ::djinterp::make_report_signature(),
                         make_report_resolver(_report),
                         report_metadata_bag(_report),
                         _renderer);

    return;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_LAYOUT_HPP
