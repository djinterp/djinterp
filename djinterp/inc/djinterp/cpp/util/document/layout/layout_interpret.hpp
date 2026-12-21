/*******************************************************************************
* djinterp [utility]                                        layout_interpret.hpp
*
* The interpreter for a document-structure term: how a DLayoutDoc (layout.hpp)
* becomes a rendered document, driving a DDocumentRenderer.
*   Two levels of "render behavior" meet here, and they stay separate. A
* construct's structural lowering - "a section contributes a heading then its
* children in order; a clearpage forces a page boundary; a toc lists the
* outline" - is dialect-independent and is interpreted by a fold that consults
* the signature, exactly as expression_render.hpp interprets an operator's
* layout by consulting the operator_signature. Dialect realisation - an 18pt
* heading in PDF, an <h2> in HTML, an underline in text - is the
* DDocumentRenderer's job, and is left entirely to it. The construct set is
* open, so it is never frozen into the renderer interface; each construct lowers
* to the renderer's existing semantic verbs, and the renderer decides how to
* draw them.
*
*   The pipeline (render_document).
*     build  -> DLayoutDoc                       (any of the dialect surfaces)
*     number -> re-annotate each section          (renumber; top-down, threaded)
*     outline-> collect (number, title, anchor)   (a fold; feeds the toc)
*     emit   -> a deferred DRenderAction           (annotated_cata to a thunk)
*     run    -> drive the DDocumentRenderer
*
*   Why emit folds to a thunk. cata is bottom-up (children fold before their
* parent), but a parent must open before its children and close after. So the
* emit fold produces, at each node, a DRenderAction = a deferred emitter; a
* parent composes begin >> children >> end and nothing writes until the root
* action is run. Emission stays one fold, and ordering is correct.
*
*   Numbering is top-down. Assigning 1, 1.1, 1.2, 2 ... is a pre-order traversal
* threading a counter, so - honestly - it is not a cata: it is a threaded
* re-annotation (renumber) that rebuilds the annotated tree with each section's
* `number` / `level` / `anchor` written into its bag. The outline and emit
* passes then read those. cofree gives the annotated carrier; the traversal is a
* small recursion over it.
*
*   Note: include paths are relative to /inc/djinterp/cpp/util/document/; adjust
* to your build's -I roots if they differ.
*
* HOW TO USE
* ----------
*   Render a term with its dialect's signature, a resolver for its content, its
* metadata and a renderer:
*
*     DPlainDocumentRenderer out;
*
*     render_document(doc, make_report_signature(), resolve,
*                     DDocAttributes(), out);
*
*   renumber, outline and emit are the passes, callable alone.
*
* OPTIONS
* -------
*   The renderer, which chooses the dialect; the resolver and the metadata, at
* each render.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/layout/layout_interpret.hpp
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OUTLINE ENTRY
    -------------
2.  RENDER SURFACE
    --------------
3.  DESCRIPTOR & SIGNATURE
    ----------------------
4.  EMIT
    ----
5.  OUTLINE
    -------
6.  RENUMBER
    --------
7.  RENDER_DOCUMENT
    ---------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_LAYOUT_INTERPRET_HPP
#define DJINTERP_UTIL_DOCUMENT_LAYOUT_INTERPRET_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <memory>      // std::shared_ptr, std::make_shared
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../../djinterp.hpp"                 // framework root
#include "./layout.hpp"                          // DLayoutDoc, DLayoutAtom,
                                                 // builders, observers
#include "../templates/document_attributes.hpp"  // DDocAttributes, attr_or,
                                                 // doc_attr_*
#include "../templates/document_renderer.hpp"    // DDocumentRenderer
#include "../../../../modules/parse/cpp/expression/expression.hpp"  // DExprLayer, DOperatorSignature
#include "../../../functional/maybe.hpp"         // maybe, just, nothing
#include "../../../functional/semigroup.hpp"     // mappend
#include "../../../functional/monoid.hpp"        // mconcat

#if D_ENV_LANG_IS_CPP14_OR_HIGHER


NS_DJINTERP


//==============================================================================
// 1.  OUTLINE ENTRY
//==============================================================================

// DOutlineEntry
//   struct: one row of the collected document outline - what a table of
// contents lists.  Filled by the outline fold from each in-outline node's bag
// after numbering has run.
struct DOutlineEntry
{
    std::string number;   // "1.2.1", or empty when numbering is off
    std::string title;    // the section title
    std::string anchor;   // cross-reference target (matches doc_attr_locator)
    std::size_t level;    // nesting depth, 1 = outermost

    /**
     * @brief Constructs an empty level-1 outline row.
     */
    DOutlineEntry()
        : number(),
          title (),
          anchor(),
          level (1)
    {}
};


//==============================================================================
// 2.  RENDER SURFACE
//==============================================================================

// DRenderAction
//   type: the deferred emission of one subtree.  Running it drives a
// DDocumentRenderer; the emit fold builds these and composes them so a parent
// wraps its children in order.
using DRenderAction = std::function<void(DDocumentRenderer&)>;

// DContentResolver
//   type: the content side of the boundary - a body_ref leaf's name to how it
// emits, or nothing when the name is unbound.  Late binding by name: the layout
// carries only the name, the caller supplies the content (a map, a file, a live
// computation closed over here).  A missing binding is a graceful hole, not a
// crash.
using DContentResolver =
    std::function<DMaybe<DRenderAction>(const DLayoutAtom& /*_ref*/)>;

// DRenderCtx
//   struct: what the emit pass threads to every lowering - the body resolver,
// the flat metadata bag meta_ref leaves resolve against, the computed outline a
// toc lowering renders, and the base heading level.  Held by reference during a
// run, so it must outlive the DRenderAction the pass returns (render_document
// guarantees this).
struct DRenderCtx
{
    DContentResolver           body;         // body_ref -> a DRenderAction
    DDocAttributes             metadata;     // meta_ref -> string
    std::vector<DOutlineEntry> outline_rows; // computed outline, for the toc
    std::size_t                base_level;   // heading level of a top section

    /**
     * @brief Constructs an empty render context: no resolver, no metadata, no
     *        outline rows, base level 1.
     */
    DRenderCtx()
        : body        (),
          metadata    (),
          outline_rows(),
          base_level  (1)
    {}
};


//==============================================================================
// 3.  DESCRIPTOR & SIGNATURE
//==============================================================================

// layout_lowering
//   type: how a construct lowers to semantic renderer verbs.  Given this node's
// parameter bag, its already-lowered child actions, the renderer, and the
// context, it emits - deciding when to run the children (a section emits its
// heading, THEN the children; a clearpage has none).  A plain function pointer,
// so DLayoutDescriptor stays a literal-ish value.
typedef void (*layout_lowering)(const DDocAttributes&            /*_bag*/,
                                const std::vector<DRenderAction>& /*_children*/,
                                DDocumentRenderer&                /*_renderer*/,
                                const DRenderCtx&                 /*_ctx*/);

// DLayoutDescriptor
//   struct: the per-construct metadata the signature maps each op to - the
// document analogue of operator_descriptor.  Structural flags drive the number
// and outline passes; the lowering drives emission; spelling names the
// construct for the (future) textual grammar.  A null lowering means "just emit
// the children" (the default container behaviour, e.g. the document body).
struct DLayoutDescriptor
{
    unsigned        min_arity;        // fewest children the construct expects
    bool            starts_new_page;  // advisory: does it force a new page?
    bool            in_outline;       // does it contribute a toc entry?
    bool            numbered;         // does the numbering pass number it?
    const char*     spelling;         // the construct keyword (for the grammar)
    layout_lowering lower;            // its lowering to renderer verbs, or null

    /**
     * @brief Constructs a descriptor for a plain construct: no minimum arity,
     *        no flags, no spelling, no lowering.
     */
    DLayoutDescriptor()
        : min_arity      (0),
          starts_new_page(false),
          in_outline     (false),
          numbered       (false),
          spelling       (""),
          lower          (D_NULLPTR)
    {}

    /**
     * @brief Constructs a descriptor with every field given.
     *
     * @param[in] _min_arity        the fewest children the construct takes.
     * @param[in] _starts_new_page  true if it starts a new page.
     * @param[in] _in_outline       true if it appears in the outline.
     * @param[in] _numbered         true if the numbering pass numbers it.
     * @param[in] _spelling         its name.
     * @param[in] _lower            its lowering; null to emit its children.
     */
    DLayoutDescriptor(
        unsigned        _min_arity,
        bool            _starts_new_page,
        bool            _in_outline,
        bool            _numbered,
        const char*     _spelling,
        layout_lowering _lower
    )
        : min_arity      (_min_arity),
          starts_new_page(_starts_new_page),
          in_outline     (_in_outline),
          numbered       (_numbered),
          spelling       (_spelling),
          lower          (_lower)
    {}
};

// DLayoutSignature
//   alias: the described construct set of one document dialect - reuse
// operator_signature with DLayoutDescriptor as its value.  `.define(op, d)`
// registers a construct; `.describe(op)` recovers it (a first-match walk, the
// runtime face of the lookup family).  Nothing is built in; a dialect IS the
// set it defines.
template<typename OpId>
using DLayoutSignature = DOperatorSignature<OpId, DLayoutDescriptor>;


//==============================================================================
// 4.  EMIT
//==============================================================================

NS_INTERNAL

    /**
     * @brief Reads a node's level back out of its bag: the string's leading
     *        unsigned decimal.
     *
     * @param[in] _s  the string.
     * @return the number, or 1 where none leads.
     */
    D_NODISCARD inline
    std::size_t
    parse_level(
        const std::string& _s
    )
    {
        std::size_t _v = 0;
        std::size_t _i = 0;

        while ( (_i < _s.size())  &&
                (_s[_i] >= '0')   &&
                (_s[_i] <= '9') )
        {
            _v = (_v * std::size_t(10)) +
                 static_cast<std::size_t>(_s[_i] - '0');
            ++_i;
        }

        return (_v == 0) ? std::size_t(1) : _v;
    }

    /**
     * @brief Emits one content leaf: a body_ref through the context's resolver,
     *        a meta_ref from the metadata bag, a literal verbatim.
     *
     * @note A name the resolver does not bind renders a visible "[unresolved:
     *       name]" rather than nothing.
     *
     * @param[in]     _atom      the leaf's atom.
     * @param[in]     _bag       the leaf's bag.
     * @param[in]     _ctx       the render context.
     * @param[in,out] _renderer  the renderer.
     */
    inline
    void
    emit_leaf(
        const DLayoutAtom&    _atom,
        const DDocAttributes& _bag,
        const DRenderCtx&     _ctx,
        DDocumentRenderer&    _renderer
    )
    {
        // body content named by the leaf, resolved late
        if (_atom.kind == DLayoutAtom::kind_body_ref)
        {
            DMaybe<DRenderAction> _act =
                _ctx.body
                    ? _ctx.body(_atom)
                    : nothing<DRenderAction>();

            if (_act.has_value())
            {
                _act.value()(_renderer);
            }
            else
            {
                _renderer.paragraph(
                              std::string("[unresolved: ") + _atom.key + "]",
                              _bag);
            }

            return;
        }

        // a metadata field
        if (_atom.kind == DLayoutAtom::kind_meta_ref)
        {
            _renderer.paragraph(attr_or(_ctx.metadata,
                                        _atom.key),
                                _bag);

            return;
        }

        // inline literal text
        _renderer.paragraph(_atom.value,
                            _bag);

        return;
    }

NS_END  // internal

/**
 * @brief Folds an annotated layout to one deferred action: a leaf becomes an
 *        action that emits its content, resolved by name at run time; an
 *        application runs its construct's lowering over the actions its
 *        children lowered to.
 *
 * @note A construct with no lowering, or an op the signature does not know,
 *       emits its children in order.
 *
 * @note A dialect aware of structure would hook in where marked: offer the
 *       construct's name to the renderer first, through a begin_structure verb
 *       say, and skip the default lowering if it takes it. That is left out, so
 *       this pass needs no change to DDocumentRenderer.
 *
 * @tparam    OpId        the operator id's type.
 * @tparam    Atom        the leaf atom's type.
 * @param[in] _doc        the layout.
 * @param[in] _signature  the dialect's constructs.
 * @param[in] _ctx        the render context, which must outlive the action.
 * @return the action.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
DRenderAction
emit(
    const DLayoutDoc<OpId, Atom>& _doc,
    const DLayoutSignature<OpId>& _signature,
    const DRenderCtx&             _ctx
)
{
    return annotated_cata<DRenderAction>(
        [&_signature, &_ctx]
        (const DDocAttributes&                              _bag,
         const DExprLayer<OpId, Atom, DRenderAction>&      _layer)
            -> DRenderAction
        {
            // a content leaf: resolve and emit at run time
            if (_layer.is_leaf())
            {
                const Atom           _atom = _layer.atom();
                const DDocAttributes _b    = _bag;

                return [_atom, _b, &_ctx](DDocumentRenderer& _renderer)
                {
                    internal::emit_leaf(_atom,
                                        _b,
                                        _ctx,
                                        _renderer);
                };
            }

            // an application: its construct's lowering over the lowered
            // children
            const DLayoutDescriptor*   _descriptor =
                _signature.describe(_layer.op());
            std::vector<DRenderAction> _children = _layer.children();
            const DDocAttributes       _b        = _bag;

            return
                [_descriptor, _children, _b, &_ctx](
                    DDocumentRenderer& _renderer)
                {
                    // (extension point: if
                    // _renderer.begin_structure(...) claims it, run the
                    // children, then _renderer.end_structure(...), and return
                    // - see the header note.)

                    // a described construct lowers itself; otherwise emit the
                    // children in order (the default container behaviour)
                    if ( (_descriptor       != D_NULLPTR) &&
                         (_descriptor->lower != D_NULLPTR) )
                    {
                        _descriptor->lower(_b,
                                           _children,
                                           _renderer,
                                           _ctx);
                    }
                    else
                    {
                        for (std::size_t _i = 0; _i < _children.size(); ++_i)
                        {
                            _children[_i](_renderer);
                        }
                    }
                };
        },
        _doc);
}


//==============================================================================
// 5.  OUTLINE
//==============================================================================

/**
 * @brief Collects an outline row for every node in the outline, in pre-order:
 *        the rows a table of contents renders.
 *
 * @note A bottom-up fold: a node's own row, where its descriptor says
 *       in_outline, comes before its children's, the lists joined through the
 *       vector monoid, mconcat, as expression_ops.hpp does. Run it after
 *       renumber, so the bags carry number, level and anchor.
 *
 * @tparam    OpId        the operator id's type.
 * @tparam    Atom        the leaf atom's type.
 * @param[in] _doc        the layout.
 * @param[in] _signature  the dialect's constructs.
 * @return the rows.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
std::vector<DOutlineEntry>
outline(
    const DLayoutDoc<OpId, Atom>& _doc,
    const DLayoutSignature<OpId>& _signature
)
{
    return annotated_cata<std::vector<DOutlineEntry> >(
        [&_signature]
        (const DDocAttributes&                                       _bag,
         const DExprLayer<OpId, Atom, std::vector<DOutlineEntry> >&  _layer)
            -> std::vector<DOutlineEntry>
        {
            // a leaf contributes nothing to the outline
            if (_layer.is_leaf())
            {
                return std::vector<DOutlineEntry>();
            }

            std::vector<DOutlineEntry> _head;

            const DLayoutDescriptor* _descriptor =
                _signature.describe(_layer.op());

            // an in-outline node contributes its own row from its bag
            if ( (_descriptor != D_NULLPTR) &&
                 (_descriptor->in_outline) )
            {
                DOutlineEntry _entry;
                _entry.number = attr_or(_bag,
                                        std::string("number"));
                _entry.title  = attr_or(_bag,
                                        std::string("title"));
                _entry.anchor = attr_or(_bag,
                                        std::string("anchor"));
                _entry.level  = internal::parse_level(
                    attr_or(_bag,
                            std::string("level")));

                _head.push_back(_entry);
            }

            // this node's row, then its children's rows (pre-order)
            return mappend(_head,
                           mconcat(_layer.children()));
        },
        _doc);
}


//==============================================================================
// 6.  RENUMBER
//==============================================================================

NS_INTERNAL

    /**
     * @brief Spells an unsigned value in decimal, trivially and portably.
     *
     * @param[in] _n  the value.
     * @return the digits.
     */
    D_NODISCARD inline
    std::string
    to_dec(
        std::size_t _n
    )
    {
        if (_n == 0)
        {
            return std::string("0");
        }

        std::string _s;

        while (_n > 0)
        {
            _s.insert(_s.begin(),
                      static_cast<char>('0' + static_cast<int>(_n % 10)));
            _n /= 10;
        }

        return _s;
    }

    /**
     * @brief Numbers one group of siblings under a prefix, rebuilding the boxed
     *        subtrees from the bottom.
     *
     * @note Each numbered construct takes the next ordinal, writes number,
     *       level and anchor into a copy of its bag, and numbers its own
     *       children under the longer prefix; an application not numbered
     *       passes through, keeping the prefix so the sequence holds; a leaf is
     *       left alone.
     *
     * @tparam    OpId        the operator id's type.
     * @tparam    Atom        the leaf atom's type.
     * @param[in] _kids       the siblings.
     * @param[in] _prefix     the numbers of the enclosing sections; empty at
     *                        the top.
     * @param[in] _depth      the nesting depth.
     * @param[in] _signature  the dialect's constructs.
     * @return the rebuilt siblings.
     */
    template<typename OpId,
             typename Atom>
    D_NODISCARD
    std::vector<std::shared_ptr<DLayoutDoc<OpId, Atom> > >
    renumber_children(
        const std::vector<std::shared_ptr<DLayoutDoc<OpId, Atom> > >& _kids,
        const std::string&                                            _prefix,
        std::size_t                                                   _depth,
        const DLayoutSignature<OpId>&                                 _signature
    )
    {
        using node_type  = DLayoutDoc<OpId, Atom>;
        using layer_type = typename node_type::layer_type;

        std::vector<std::shared_ptr<node_type> > _out;
        _out.reserve(_kids.size());

        std::size_t _counter = 0;

        for (std::size_t _i = 0; _i < _kids.size(); ++_i)
        {
            const std::shared_ptr<node_type>& _child  = _kids[_i];
            const DDocAttributes&             _cbag   = _child->head();
            const layer_type&                 _clayer = _child->unwrap();

            // leaves carry no structure to number
            if (_clayer.is_leaf())
            {
                _out.push_back(_child);
                continue;
            }

            const DLayoutDescriptor* _descriptor =
                _signature.describe(_clayer.op());

            const bool _is_numbered = ( (_descriptor != D_NULLPTR) &&
                                        (_descriptor->numbered) );

            // a numbered section: assign its ordinal, decorate, recurse deeper
            if (_is_numbered)
            {
                ++_counter;

                const std::string _number =
                    _prefix.empty()
                        ? to_dec(_counter)
                        : (_prefix + "." + to_dec(_counter));

                DDocAttributes _nbag = _cbag;
                _nbag.set(std::string("number"),
                          _number);
                _nbag.set(std::string("level"),
                          to_dec(_depth));
                _nbag.set(std::string("anchor"),
                          std::string("sec-") + _number);

                std::vector<std::shared_ptr<node_type> > _grand =
                    renumber_children<OpId, Atom>(_clayer.children(),
                                                  _number,
                                                  _depth + 1,
                                                  _signature);

                _out.push_back(
                    std::make_shared<node_type>(
                        node_type::make(_nbag,
                                        layer_type::apply(_clayer.op(),
                                                          _grand))));

                continue;
            }

            // a non-numbered container: keep the prefix, do not increment
            std::vector<std::shared_ptr<node_type> > _grand =
                renumber_children<OpId, Atom>(_clayer.children(),
                                              _prefix,
                                              _depth,
                                              _signature);

            _out.push_back(
                std::make_shared<node_type>(
                    node_type::make(_cbag,
                                    layer_type::apply(_clayer.op(),
                                                      _grand))));
        }

        return _out;
    }

NS_END  // internal

/**
 * @brief Numbers the numbered constructs hierarchically, 1, 1.1, 1.2, 2 and on,
 *        writing number, level and anchor into each one's bag.
 *
 * @note A top-down traversal threading a counter, not a cata, as numbering is
 *       pre-order and stateful. The root is treated as a group of one, so a
 *       root section is numbered too.
 *
 * @tparam    OpId        the operator id's type.
 * @tparam    Atom        the leaf atom's type.
 * @param[in] _doc        the layout.
 * @param[in] _signature  the dialect's constructs.
 * @return the re-annotated layout.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
DLayoutDoc<OpId, Atom>
renumber(
    const DLayoutDoc<OpId, Atom>& _doc,
    const DLayoutSignature<OpId>& _signature
)
{
    using node_type = DLayoutDoc<OpId, Atom>;

    std::vector<std::shared_ptr<node_type> > _single;
    _single.push_back(std::make_shared<node_type>(_doc));

    std::vector<std::shared_ptr<node_type> > _out =
        internal::renumber_children<OpId, Atom>(_single,
                                                std::string(),
                                                std::size_t(1),
                                                _signature);

    return (*_out[0]);
}


//==============================================================================
// 7.  RENDER_DOCUMENT
//==============================================================================

/**
 * @brief Runs the whole pipeline for one document: numbers the term, collects
 *        its outline into the context, emits the deferred action, and runs it
 *        against a renderer between begin_document and end_document.
 *
 * @note Nothing is emitted until the assembled action runs, so the context
 *       outlives it by construction.
 *
 * @tparam        OpId        the operator id's type.
 * @tparam        Atom        the leaf atom's type.
 * @param[in]     _doc        the layout.
 * @param[in]     _signature  the dialect's constructs.
 * @param[in]     _body       what resolves body-content names.
 * @param[in]     _metadata   what answers meta_ref leaves and seeds constructs,
 *                            such as a cover's title.
 * @param[in,out] _renderer   the renderer.
 */
template<typename OpId,
         typename Atom>
void
render_document(
    const DLayoutDoc<OpId, Atom>& _doc,
    const DLayoutSignature<OpId>& _signature,
    DContentResolver              _body,
    DDocAttributes                _metadata,
    DDocumentRenderer&            _renderer
)
{
    // 1. number the sections (re-annotate)
    DLayoutDoc<OpId, Atom> _numbered = renumber(_doc,
                                                _signature);

    // 2. assemble the context, with the outline computed from the numbered tree
    DRenderCtx _ctx;
    _ctx.body         = static_cast<DContentResolver&&>(_body);
    _ctx.metadata     = static_cast<DDocAttributes&&>(_metadata);
    _ctx.outline_rows = outline(_numbered,
                                _signature);

    // 3. emit to a deferred action and 4. run it
    DRenderAction _action = emit(_numbered,
                                 _signature,
                                 _ctx);

    _renderer.begin_document(DDocAttributes());
    _action(_renderer);
    _renderer.end_document();

    return;
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_LAYOUT_INTERPRET_HPP
