/*******************************************************************************
* djinterp [utility]                                         report_surfaces.hpp
*
* The report dialect wearing all four construction surfaces at once, over the
* single layout term.
*   The combinator surface lives in report_dialect.hpp; this header adds the
* other three and shows every one lowering to the same document:
*
*     - functional / combinator  body(...), section(...)
*                                (report_dialect.hpp)
*     - procedural / cursor      DReportDocument,
*                                open_section().content()
*     - declarative / aggregate  DDocumentSpec{ ... } + to_layout
*                                (the DModuleSpec idiom)
*     - textual / parsed         parse_document(dsl,
*                                report_grammar())
*
*   The interpreter is indifferent to which built the term; the check that all
* four agree lives in test/output/test_layout_suite.hpp.
*
*   Note: include paths are relative to /inc/djinterp/cpp/util/document/; adjust
* to your build's -I roots if they differ.
*
* HOW TO USE
* ----------
*   Build with whichever surface suits, and render the term as
* report_dialect.hpp does:
*
*     DReportDocument d;
*
*     d.open_section("Introduction").content("intro.body")
*      .close_section();
*     DLayoutDoc<DReportOp> a = d.build();
*     auto b = parse_document(source, report_grammar());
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
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/report_surfaces.hpp
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CURSOR SURFACE
    --------------
2.  AGGREGATE SURFACE
    -----------------
3.  TEXTUAL SURFACE
    ---------------
4.  EQUIVALENCE
    -----------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_REPORT_SURFACES_HPP
#define DJINTERP_UTIL_DOCUMENT_REPORT_SURFACES_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <string>            // std::string
#include <utility>           // std::pair
#include <vector>            // std::vector
// djinterp
#include "../../djinterp.hpp"         // framework root
#include "./report_dialect.hpp"       // DReportOp, builders,
                                      // make_report_signature, render_document
#include "./layout/layout_build.hpp"  // DLayoutCursor
#include "./layout/layout_spec.hpp"   // DSpecNode, to_layout
#include "./layout/layout_parse.hpp"  // DLayoutGrammar, parse_document

#if D_ENV_LANG_IS_CPP14_OR_HIGHER


NS_DJINTERP


//==============================================================================
// 1.  CURSOR SURFACE
//==============================================================================

// DReportDocument
//   class: the procedural surface for the report dialect - named methods over
// the generic DLayoutCursor.  Open the document (the body root), add constructs
// imperatively, and build.  Sections nest via open_section / close_section;
// everything else is a single call.  build() yields the same term the other
// surfaces do.
//
// Usage:
//   DReportDocument _doc;
//   _doc.cover({ {"author", "teer"} }).clearpage().toc();
//   _doc.open_section("Intro").content("intro.body").close_section();
//   DLayoutDoc<DReportOp> _term = _doc.build();
class DReportDocument
    : public DLayoutCursor<DReportOp>
{
public:
    /**
     * @brief Constructs a report with its body root open.
     */
    DReportDocument()
        : DLayoutCursor<DReportOp>(DReportOp::body)
    {}

    /**
     * @brief Adds a title page.
     *
     * @param[in] _fields  its fields: subtitle, author, date, title.
     * @return this report, for chaining.
     */
    DReportDocument& cover(
        std::initializer_list<std::pair<std::string, std::string> > _fields
    )
    {
        DDocAttributes _bag;

        for (const std::pair<std::string, std::string>& _field : _fields)
        {
            _bag.set(_field.first,
                     _field.second);
        }

        open(DReportOp::cover,
             _bag);
        close();

        return (*this);
    }

    /**
     * @brief Adds a page break.
     *
     * @return this report, for chaining.
     */
    DReportDocument& clearpage()
    {
        open(DReportOp::clearpage);
        close();

        return (*this);
    }

    /**
     * @brief Adds a table of contents.
     *
     * @return this report, for chaining.
     */
    DReportDocument& toc()
    {
        open(DReportOp::toc);
        close();

        return (*this);
    }

    /**
     * @brief Opens a section; what is added until close_section nests inside
     *        it.
     *
     * @param[in] _title  its title.
     * @return this report, for chaining.
     */
    DReportDocument& open_section(
        std::string _title
    )
    {
        DDocAttributes _bag;
        _bag.set(std::string("title"),
                 static_cast<std::string&&>(_title));

        open(DReportOp::section,
             _bag);

        return (*this);
    }

    /**
     * @brief Closes the innermost open section.
     *
     * @return this report, for chaining.
     */
    DReportDocument& close_section()
    {
        close();

        return (*this);
    }

    /**
     * @brief Adds a body-content leaf, resolved by name at render time.
     *
     * @param[in] _name  its name.
     * @return this report, for chaining.
     */
    DReportDocument& content(
        std::string _name
    )
    {
        leaf(DLayoutAtom::body_ref(static_cast<std::string&&>(_name)));

        return (*this);
    }

    /**
     * @brief Adds a table-content leaf, resolved by name at render time.
     *
     * @param[in] _name  its name.
     * @return this report, for chaining.
     */
    DReportDocument& table(
        std::string _name
    )
    {
        leaf(DLayoutAtom::body_ref(static_cast<std::string&&>(_name)));

        return (*this);
    }
};


//==============================================================================
// 2.  AGGREGATE SURFACE
//==============================================================================
//   The data-literal surface - typed aggregates, written with nested braces,
// each converting to the generic DSpecNode so a braced child list may hold
// different construct specs at once.  This is the DModuleSpec idiom applied to
// documents.  `to_layout` (layout_spec.hpp) lowers the result.

// DContentSpec
//   a body-content leaf named `name`.
struct DContentSpec
{
    std::string name;

    /**
     * @brief Converts the spec to the generic node, a body-content leaf, so a
     *        braced child list may mix specs.
     *
     * @return the node.
     */
    operator DSpecNode<DReportOp>() const
    {
        return DSpecNode<DReportOp>::leaf(DLayoutAtom::body_ref(name));
    }
};

// DTableSpec
//   a table-content leaf named `name`.
struct DTableSpec
{
    std::string name;

    /**
     * @brief Converts the spec to the generic node, a table-content leaf.
     *
     * @return the node.
     */
    operator DSpecNode<DReportOp>() const
    {
        return DSpecNode<DReportOp>::leaf(DLayoutAtom::body_ref(name));
    }
};

// DBreakSpec
//   a page break.
struct DBreakSpec
{
    /**
     * @brief Converts the spec to the generic node, a page break.
     *
     * @return the node.
     */
    operator DSpecNode<DReportOp>() const
    {
        return DSpecNode<DReportOp>::branch(DReportOp::clearpage,
                                            DDocAttributes(),
                                            {});
    }
};

// DTocSpec
//   a table of contents.
struct DTocSpec
{
    /**
     * @brief Converts the spec to the generic node, a table of contents.
     *
     * @return the node.
     */
    operator DSpecNode<DReportOp>() const
    {
        return DSpecNode<DReportOp>::branch(DReportOp::toc,
                                            DDocAttributes(),
                                            {});
    }
};

// DCoverSpec
//   a title page carrying `fields`.
struct DCoverSpec
{
    std::vector<std::pair<std::string, std::string> > fields;

    /**
     * @brief Converts the spec to the generic node, a title page with its
     *        fields in its bag.
     *
     * @return the node.
     */
    operator DSpecNode<DReportOp>() const
    {
        DDocAttributes _bag;

        for (std::size_t _i = 0; _i < fields.size(); ++_i)
        {
            _bag.set(fields[_i].first,
                     fields[_i].second);
        }

        return DSpecNode<DReportOp>::branch(DReportOp::cover,
                                            _bag,
                                            {});
    }
};

// DSectionSpec
//   a section titled `title` containing `children` (any mix of specs).
struct DSectionSpec
{
    std::string                      title;
    std::vector<DSpecNode<DReportOp> > children;

    /**
     * @brief Converts the spec to the generic node, a section with its title
     *        and its children.
     *
     * @return the node.
     */
    operator DSpecNode<DReportOp>() const
    {
        DDocAttributes _bag;
        _bag.set(std::string("title"),
                 title);

        return DSpecNode<DReportOp>::branch(DReportOp::section,
                                            _bag,
                                            children);
    }
};

// DDocumentSpec
//   the whole document - a body over `children`.  Lower with to_layout.
struct DDocumentSpec
{
    std::vector<DSpecNode<DReportOp> > children;

    /**
     * @brief Converts the spec to the generic node, a body over its children.
     *
     * @return the node.
     */
    operator DSpecNode<DReportOp>() const
    {
        return DSpecNode<DReportOp>::branch(DReportOp::body,
                                            DDocAttributes(),
                                            children);
    }
};

/**
 * @brief Lowers a document spec to the term, through its generic node.
 *
 * @param[in] _document  the spec.
 * @return the term.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
to_layout(
    const DDocumentSpec& _document
)
{
    return to_layout(static_cast<DSpecNode<DReportOp> >(_document));
}


//==============================================================================
// 3.  TEXTUAL SURFACE
//==============================================================================

/**
 * @brief Gives the report DSL's parse configuration: the block keywords and
 *        their ops, the content-leaf keywords, the body root and the positional
 *        argument's key, all parse_document needs; the parser itself names
 *        nothing.
 *
 * @return the grammar.
 */
D_NODISCARD inline
DLayoutGrammar<DReportOp>
report_grammar()
{
    DLayoutGrammar<DReportOp> _grammar;

    _grammar.root_op = DReportOp::body;
    _grammar.arg_key = "title";

    _grammar.block_ops = {
        std::pair<std::string, DReportOp>("cover",
                                          DReportOp::cover),
        std::pair<std::string, DReportOp>("clearpage",
                                          DReportOp::clearpage),
        std::pair<std::string, DReportOp>("toc",
                                          DReportOp::toc),
        std::pair<std::string, DReportOp>("section",
                                          DReportOp::section)
    };

    _grammar.leaf_words = {
        std::pair<std::string, DLayoutAtom::kind_t>("content",
                                                    DLayoutAtom::kind_body_ref),
        std::pair<std::string, DLayoutAtom::kind_t>("table",
                                                    DLayoutAtom::kind_body_ref)
    };

    return _grammar;
}


//==============================================================================
// 4.  EQUIVALENCE
//==============================================================================
// moved.
//   The four fixtures that build the same document each way, and the check
// that they agree, used to live here.  They are TESTS, not library code - a
// header that ships its own assertions cannot be exercised by the harness and
// grows a second, unrun copy of the truth.  They now live in
// /inc/djinterp/modules/test/cpp/output/test_layout_suite.hpp, where the DTest
// runner actually runs them and a failure is reported rather than merely
// compiled.
//
//   Sections 1-3 above are library: they are the surfaces themselves.

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_REPORT_SURFACES_HPP
