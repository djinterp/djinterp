/*******************************************************************************
* djinterp [utility]                                          report_dialect.hpp
*
* A worked dialect over the layout foundation - the template the rest follow.
*   It shows the whole "constructs derive separately, nothing hardcoded in the
* foundation" pattern end to end: a construct is an operator id, a signature
* entry (its structural flags + spelling), a builder, and a lowering to the
* renderer's semantic verbs. layout.hpp / layout_interpret.hpp name none of
* these; this header defines them and registers them into a DLayoutSignature.
*
*   Five constructs:
*    body       - the document container (no lowering: emit its children)
*    cover      - a title page (lowers by driving the existing DTitlePage
*                  content model - an existing construct becomes a lowering)
*    clearpage  - a page break (lowers to the renderer's page_break verb)
*    toc        - a table of contents (lowers by rendering the computed outline)
*    section    - a numbered, outlined heading + its children
*   plus two content leaves (content / table - body_ref names the resolver
* answers). The op-id here is an enum (a value key); a fixed_string or a
* type-tag dialect is the same shape with a different OpId.
*
*   The four surfaces all bottom out in these builders. This header shows the
* combinator surface (body(...), section(...), ...); a fluent cursor builder, an
* aggregate *_spec + to_layout, and the block-form parser are additive over the
* same builders and are not shown here.
*
*   Note: include paths are relative to /inc/djinterp/cpp/util/document/; adjust
* to your build's -I roots if they differ.
*
* HOW TO USE
* ----------
*   Build a report with the combinators and render it:
*
*     DLayoutDoc<DReportOp> doc = body({
*         toc(),
*         section("Introduction", { content("intro.body") }),
*         section("Results",      { table("results.table") }) });
*
*     render_document(doc, make_report_signature(), resolve,
*                     DDocAttributes(), renderer);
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
* path:      /inc/djinterp/cpp/util/document/report_dialect.hpp
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OP IDS
    ------
2.  LOWERINGS
    ---------
3.  BUILDERS
    --------
4.  SIGNATURE
    ---------
5.  DEMO
    ----
*/

#ifndef DJINTERP_UTIL_DOCUMENT_REPORT_DIALECT_HPP
#define DJINTERP_UTIL_DOCUMENT_REPORT_DIALECT_HPP 1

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
#include "../../djinterp.hpp"                 // framework root
#include "./layout/layout_interpret.hpp"      // DLayoutDoc, builders,
                                              // signature, render pipeline
#include "./templates/document_renderer.hpp"  // DDocumentRenderer,
                                              // DPlainDocumentRenderer
#include "./templates/title_page.hpp"  // DTitlePage (cover lowers by driving it)

#if D_ENV_LANG_IS_CPP14_OR_HIGHER


NS_DJINTERP


//==============================================================================
// 1.  OP IDS
//==============================================================================

// DReportOp
//   enum: the constructs of this dialect, keyed by value.  A value key resolves
// through the runtime signature (operator_signature::describe) and the value-
// keyed lookup family; a fixed_string or type-tag key would serve a
// self-describing or compile-time dialect instead.  Default-constructible and
// equality-comparable, as the term asks of an op-id.
enum class DReportOp
{
    body,        // the document container
    cover,       // a title page
    clearpage,   // a page break
    toc,         // a table of contents
    section      // a numbered heading + children
    // (content / table are LEAVES - DLayoutAtom::body_ref - not ops)
};


//==============================================================================
// 2.  LOWERINGS
//==============================================================================
//   Each construct lowers to the renderer's EXISTING semantic verbs; the
// renderer realises them per dialect.  The construct set stays open - none of
// this touches the renderer interface.

/**
 * @brief Lowers a section: its heading, its assigned number then its title, and
 *        then its children, in order.
 *
 * @note It reads the number, level and anchor the numbering pass wrote into the
 *       bag, and carries the anchor as a locator hint, for a renderer that
 *       anchors headings.
 *
 * @param[in]     _bag       the section's bag.
 * @param[in]     _children  its children.
 * @param[in,out] _renderer  the renderer.
 */
inline
void
section_lower(
    const DDocAttributes&             _bag,
    const std::vector<DRenderAction>& _children,
    DDocumentRenderer&                _renderer,
    const DRenderCtx&                 /*_ctx*/
)
{
    const std::string _title  = attr_or(_bag,
                                        std::string("title"));
    const std::string _number = attr_or(_bag,
                                        std::string("number"));
    const std::string _anchor = attr_or(_bag,
                                        std::string("anchor"));
    const std::size_t _level  =
        internal::parse_level(attr_or(_bag,
                                      std::string("level")));

    DDocAttributes _heading_attrs;
    _heading_attrs.set(doc_attr_style,
                       std::string("section.heading"));

    // an anchor lets a linking dialect target this heading; text ignores it
    if (!_anchor.empty())
    {
        _heading_attrs.set(doc_attr_locator,
                           _anchor);
    }

    _renderer.heading(_level,
                      _number.empty() ? _title : (_number + "  " + _title),
                      _heading_attrs);

    // the children come after the heading, in order
    for (std::size_t _i = 0; _i < _children.size(); ++_i)
    {
        _children[_i](_renderer);
    }

    return;
}

/**
 * @brief Lowers a page break to the renderer's own verb; a continuous dialect
 *        ignores it.
 *
 * @param[in,out] _renderer  the renderer.
 */
inline
void
clearpage_lower(
    const DDocAttributes&             /*_bag*/,
    const std::vector<DRenderAction>& /*_children*/,
    DDocumentRenderer&                _renderer,
    const DRenderCtx&                 /*_ctx*/
)
{
    _renderer.page_break();

    return;
}

/**
 * @brief Lowers a table of contents: a "Contents" heading, then a line for each
 *        outline row, indented by depth, its anchor carried as a locator hint.
 *
 * @note The rows were worked out from the numbered tree before emission:
 *       DRenderCtx::outline_rows.
 *
 * @param[in,out] _renderer  the renderer.
 * @param[in]     _ctx       the render context.
 */
inline
void
toc_lower(
    const DDocAttributes&             /*_bag*/,
    const std::vector<DRenderAction>& /*_children*/,
    DDocumentRenderer&                _renderer,
    const DRenderCtx&                 _ctx
)
{
    DDocAttributes _title_attrs;
    _title_attrs.set(doc_attr_style,
                     std::string("toc.title"));
    _renderer.heading(std::size_t(1),
                      std::string("Contents"),
                      _title_attrs);

    for (std::size_t _i = 0; _i < _ctx.outline_rows.size(); ++_i)
    {
        const DOutlineEntry& _entry = _ctx.outline_rows[_i];

        DDocAttributes _row_attrs;

        // the cross-reference target for a linking dialect
        if (!_entry.anchor.empty())
        {
            _row_attrs.set(doc_attr_locator,
                           _entry.anchor);
        }

        // indent by nesting depth (two spaces per level below the first)
        const std::size_t _pad =
            (_entry.level > 0) ? ((_entry.level - 1) * 2) : 0;
        const std::string _indent(_pad,
                                  ' ');

        const std::string _line =
            _entry.number.empty()
                ? (_indent + _entry.title)
                : (_indent + _entry.number + "  " + _entry.title);

        _renderer.paragraph(_line,
                            _row_attrs);
    }

    return;
}

/**
 * @brief Lowers a title page through the existing DTitlePage: title, subtitle,
 *        author and date from the cover's own bag, else from the document's
 *        metadata.
 *
 * @note DTitlePage's own page break is turned off: pagination is the layout's,
 *       a clearpage construct, not an embedded construct's.
 *
 * @param[in]     _bag       the cover's bag.
 * @param[in,out] _renderer  the renderer.
 * @param[in]     _ctx       the render context.
 */
inline
void
cover_lower(
    const DDocAttributes&             _bag,
    const std::vector<DRenderAction>& /*_children*/,
    DDocumentRenderer&                _renderer,
    const DRenderCtx&                 _ctx
)
{
    DTitlePage _page;

    const std::string _title = attr_or(_bag,
                                       std::string("title"),
                                       attr_or(_ctx.metadata,
                                               std::string("title")));
    const std::string _subtitle = attr_or(_bag,
                                          std::string("subtitle"),
                                          attr_or(_ctx.metadata,
                                                  std::string("subtitle")));
    const std::string _author = attr_or(_bag,
                                        std::string("author"),
                                        attr_or(_ctx.metadata,
                                                std::string("author")));
    const std::string _date = attr_or(_bag,
                                      std::string("date"),
                                      attr_or(_ctx.metadata,
                                              std::string("date")));

    if (!_title.empty())
    {
        _page.set_title(_title);
    }

    if (!_subtitle.empty())
    {
        _page.set_subtitle(_subtitle);
    }

    if (!_author.empty())
    {
        _page.set_author(_author);
    }

    if (!_date.empty())
    {
        _page.set_date(_date);
    }

    // the LAYOUT owns page breaks, not the embedded cover
    _page.set_page_break(false);

    _page.render(_renderer);

    return;
}


//==============================================================================
// 3.  BUILDERS
//==============================================================================
//   The combinator surface: pure, nests by value, one call per construct.  Each
// produces an annotated node through apply_node / make_leaf_node (layout.hpp).

/**
 * @brief Makes the document container, the root a document is assembled under.
 *
 * @param[in] _children  its children.
 * @return the node.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
body(
    std::vector<DLayoutDoc<DReportOp> > _children
)
{
    return apply_node<DReportOp, DLayoutAtom>(
               DDocAttributes(),
               DReportOp::body,
               static_cast<std::vector<DLayoutDoc<DReportOp> >&&>(_children));
}

/**
 * @brief Makes a title page, its fields kept in the node's bag for cover_lower.
 *
 * @param[in] _fields  the fields: subtitle, author, date, title.
 * @return the node.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
cover(
    std::initializer_list<std::pair<std::string, std::string> > _fields
)
{
    DDocAttributes _bag;

    for (const std::pair<std::string, std::string>& _field : _fields)
    {
        _bag.set(_field.first,
                 _field.second);
    }

    return apply_node<DReportOp, DLayoutAtom>(
               _bag,
               DReportOp::cover,
               std::vector<DLayoutDoc<DReportOp> >());
}

/**
 * @brief Makes a page break: the content after it goes onto a new page.
 *
 * @return the node.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
clearpage()
{
    return apply_node<DReportOp, DLayoutAtom>(
               DDocAttributes(),
               DReportOp::clearpage,
               std::vector<DLayoutDoc<DReportOp> >());
}

/**
 * @brief Makes a table of contents, rendered from the outline worked out at
 *        render time.
 *
 * @return the node.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
toc()
{
    return apply_node<DReportOp, DLayoutAtom>(
               DDocAttributes(),
               DReportOp::toc,
               std::vector<DLayoutDoc<DReportOp> >());
}

/**
 * @brief Makes a numbered, outlined section.
 *
 * @param[in] _title     its title.
 * @param[in] _children  its children.
 * @return the node.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
section(
    std::string                         _title,
    std::vector<DLayoutDoc<DReportOp> > _children
)
{
    DDocAttributes _bag;
    _bag.set(std::string("title"),
             static_cast<std::string&&>(_title));

    return apply_node<DReportOp, DLayoutAtom>(
               _bag,
               DReportOp::section,
               static_cast<std::vector<DLayoutDoc<DReportOp> >&&>(_children));
}

/**
 * @brief Makes a body-content leaf, which the resolver answers by name at
 *        render time.
 *
 * @param[in] _name  its name.
 * @return the node.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
content(
    std::string _name
)
{
    return make_leaf_node<DReportOp, DLayoutAtom>(
               DDocAttributes(),
               DLayoutAtom::body_ref(static_cast<std::string&&>(_name)));
}

/**
 * @brief Makes a table-content leaf, resolved by name like content; the
 *        resolver decides it renders a table.
 *
 * @param[in] _name  its name.
 * @return the node.
 */
D_NODISCARD inline
DLayoutDoc<DReportOp>
table(
    std::string _name
)
{
    return make_leaf_node<DReportOp, DLayoutAtom>(
               DDocAttributes(),
               DLayoutAtom::body_ref(static_cast<std::string&&>(_name)));
}


//==============================================================================
// 4.  SIGNATURE
//==============================================================================

/**
 * @brief Describes the dialect's constructs: each op paired with its
 *        DLayoutDescriptor, whose structural flags, starts_new_page, in_outline
 *        and numbered, drive the numbering and outline passes, whose spelling
 *        names it, and whose lowering drives emission.
 *
 * @note body's lowering is null: by default it emits its children.
 *
 * @return the signature.
 */
D_NODISCARD inline
DLayoutSignature<DReportOp>
make_report_signature()
{
    DLayoutSignature<DReportOp> _sig;

    // each definition: op; arity, page, toc and num; spelling; lowering
    _sig.define(DReportOp::body,
                DLayoutDescriptor(0,
                                  false,
                                  false,
                                  false,
                                  "body",
                                  D_NULLPTR));
    _sig.define(DReportOp::cover,
                DLayoutDescriptor(0,
                                  false,
                                  false,
                                  false,
                                  "cover",
                                  &cover_lower));
    _sig.define(DReportOp::clearpage,
                DLayoutDescriptor(0,
                                  true,
                                  false,
                                  false,
                                  "clearpage",
                                  &clearpage_lower));
    _sig.define(DReportOp::toc,
                DLayoutDescriptor(0,
                                  false,
                                  false,
                                  false,
                                  "toc",
                                  &toc_lower));
    _sig.define(DReportOp::section,
                DLayoutDescriptor(0,
                                  false,
                                  true,
                                  true,
                                  "section",
                                  &section_lower));

    return _sig;
}


//==============================================================================
// 5.  DEMO
//==============================================================================
// moved.
//   demo_render() - assemble a document with the combinators above and render
// it to plain text - moved to
// /inc/djinterp/modules/test/cpp/output/test_layout_suite.hpp.
// It is a worked example AND an end-to-end check of the four interpreter
// passes; as a test it is run, as a header function it was only compiled.

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_REPORT_DIALECT_HPP
