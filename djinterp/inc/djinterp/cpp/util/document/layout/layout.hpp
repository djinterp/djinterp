/*******************************************************************************
* djinterp [utility]                                                  layout.hpp
*
* The platform-agnostic document-structure term, and nothing that names a
* specific construct.
*   A document has content and structure; this module is the structure - how a
* document is organised (title pages, sections, page breaks, tables of contents,
* numbering) with no commitment to text vs PDF vs HTML, and no commitment to
* which constructs exist. The specific constructs derive separately (a dialect
* header registers them); the foundation stays closed to none of them.
*
*   A layout is an annotated expression. The structure of a document is a tree
* of structural operators over content-reference leaves - exactly an expression
* (expression.hpp). Every node also carries a DDocAttributes bag: its parameters
* (a section's title, a cover's author) and, after the interpret passes, its
* computed data (assigned number, cross-reference anchor). Parameters are part
* of the layout spec, so they live in the tree as the node's annotation; content
* is the other half of the document, so it lives outside the tree and is
* resolved by name at render time (see layout_interpret.hpp). The annotated term
* is therefore
*
*    DLayout<OpId, Atom>      = expression<OpId, Atom>                  (bare)
*    DLayoutDoc<OpId, Atom>  = annotated_expression<OpId, Atom, DDocAttributes>
*                            = cofree<expr_layer<OpId, Atom, _>, DDocAttributes>
*
*   and cofree.hpp makes it foldable by the universal cata, so every pass over a
* layout is one `annotated_cata` with a different algebra.
*
*   Generic in the op-id (both key conventions). OpId is a free parameter, as it
* is for expression: a dialect keys its constructs by a value (an enum / an int
* code / a fixed_string, resolved through the value-keyed lookup family or the
* runtime operator_signature) for a dynamic layout, or by a type (resolved
* through the type-keyed lookup family) for a fully compile-time one. The
* foundation imposes neither; it only asks OpId be default-constructible,
* copyable, and equality-comparable - the same shape the expression term asks.
*
*   The atom is the content boundary. A leaf carries a DLayoutAtom: a body_ref
* or meta_ref (a name resolved externally - structure pointing at content it
* does not embed) or a literal (inline text). The term is generic in the atom
* too (as expression is); DLayoutAtom is the batteries-included default.
*
*   Requires C++14+ (the higher-order deduction the expression / recursion layer
* already uses); self-suppresses below it, mirroring template.hpp.
*
*   Note: include paths are relative to /inc/djinterp/cpp/util/document/; adjust
* to your build's -I roots if they differ.
*
* HOW TO USE
* ----------
*   A dialect (report_dialect.hpp) builds the term; this header gives the node
* operations: apply_node and make_leaf_node to build, and bag_of, is_leaf,
* atom_of, op_of and children_of to read.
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
* path:      /inc/djinterp/cpp/util/document/layout/layout.hpp
* link(s):   ch-recursion.tex, ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ATOMS (DLayoutAtom)
    -------------------
2.  TERM ALIASES
    ------------
3.  NODE BUILDERS
    -------------
4.  OBSERVERS
    ---------
5.  FORGET / ANNOTATE
    -----------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_LAYOUT_HPP
#define DJINTERP_UTIL_DOCUMENT_LAYOUT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::shared_ptr, std::make_shared
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"                                        // framework root
#include "../../../../modules/parse/cpp/expression/expression.hpp"      // DExpression, DExprLayer,
                                                                        // expr_leaf/apply, DAnnotatedExpression
#include "../../../../modules/parse/cpp/expression/expression_ops.hpp"  // evaluate (for annotate)
#include "../../../functional/cofree.hpp"                               // annotated_cata + env-pair wiring
#include "../templates/document_attributes.hpp"                         // DDocAttributes


// The layout term leans on the expression / recursion / cofree layer, which is
// C++14+ in practice; below that this module contributes nothing rather than
// failing to compile (the same self-suppression template.hpp uses).
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

NS_DJINTERP


//==============================================================================
// 1.  ATOMS (DLayoutAtom)
//==============================================================================

// DLayoutAtom
//   struct: what a structure leaf carries - the boundary between structure
// (this module) and content (resolved elsewhere).  A body_ref / meta_ref names
// content by KEY, resolved at render time so the tree never embeds it; a
// literal carries inline text directly.  Default-constructible and copyable, as
// the expression term asks of its atom.
//
// Usage:
//   DLayoutAtom::body_ref("intro.body")   // resolved by the content resolver
//   DLayoutAtom::meta_ref("author")       // resolved against the metadata bag
//   DLayoutAtom::literal("-- fin --")     // inline text, verbatim
struct DLayoutAtom
{
    // kind_t
    //   enum: which flavour of leaf this is.  Prefixed to avoid clashing with
    // the same-named factory functions below.
    enum kind_t
    {
        kind_body_ref,   // key names body content, resolved by the resolver
        kind_meta_ref,   // key names a metadata field, resolved by the bag
        kind_literal     // value is inline text
    };

    kind_t      kind;
    std::string key;     // body_ref / meta_ref: the name
    std::string value;   // literal: the text

    /**
     * @brief Constructs an empty literal, the default a boxed expr_layer leaf
     *        needs.
     */
    DLayoutAtom()
        : kind (kind_literal),
          key  (),
          value()
    {}

    /**
     * @brief Makes a leaf naming body content, resolved outside the layout by
     *        its key.
     *
     * @param[in] _key  the key.
     * @return the atom.
     */
    D_NODISCARD
    static
    DLayoutAtom body_ref(
        std::string _key
    )
    {
        DLayoutAtom _a;
        _a.kind = kind_body_ref;
        _a.key  = static_cast<std::string&&>(_key);

        return _a;
    }

    /**
     * @brief Makes a leaf naming a metadata field, resolved against the
     *        metadata bag by its key.
     *
     * @param[in] _key  the key.
     * @return the atom.
     */
    D_NODISCARD
    static
    DLayoutAtom meta_ref(
        std::string _key
    )
    {
        DLayoutAtom _a;
        _a.kind = kind_meta_ref;
        _a.key  = static_cast<std::string&&>(_key);

        return _a;
    }

    /**
     * @brief Makes a leaf carrying inline text, emitted verbatim.
     *
     * @param[in] _value  the text.
     * @return the atom.
     */
    D_NODISCARD
    static
    DLayoutAtom literal(
        std::string _value
    )
    {
        DLayoutAtom _a;
        _a.kind  = kind_literal;
        _a.value = static_cast<std::string&&>(_value);

        return _a;
    }
};


//==============================================================================
// 2.  TERM ALIASES
//==============================================================================

// DLayout
//   alias: the BARE document-structure term over operator ids OpId and atoms
// Atom - a plain expression, with no per-node annotation.  The form
// expression_ops.hpp's algebraic transforms act on (see forget / annotate).
template<typename OpId,
         typename Atom = DLayoutAtom>
using DLayout = DExpression<OpId, Atom>;

// DLayoutDoc
//   alias: the ANNOTATED document-structure term - every node additionally
// carries a DDocAttributes bag (its parameters, then its computed number /
// anchor).  This is the canonical form the builders produce and the interpret
// passes fold; cofree.hpp makes it cata-foldable.
template<typename OpId,
         typename Atom = DLayoutAtom>
using DLayoutDoc = DAnnotatedExpression<OpId, Atom, DDocAttributes>;


//==============================================================================
// 3.  NODE BUILDERS
//==============================================================================
//   Construct annotated nodes directly.  cofree has no expr_leaf / expr_apply
// analogue (its children are shared_ptr-boxed), so these wrap the plumbing: an
// application node from an op, its params bag, and its child subtrees; a leaf
// node from an atom and its bag.  A dialect's fluent / combinator / aggregate
// surfaces all bottom out here.

/**
 * @brief Makes an annotated application: an operator applied to children, which
 *        may be none, with a parameter bag; the children are boxed into the
 *        shared_ptr holes cofree keeps.
 *
 * @tparam    OpId       the operator id's type.
 * @tparam    Atom       the leaf atom's type.
 * @param[in] _bag       the parameter bag.
 * @param[in] _op        the operator.
 * @param[in] _children  the children.
 * @return the node.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
DLayoutDoc<OpId, Atom>
apply_node(
    DDocAttributes                       _bag,
    const OpId&                          _op,
    std::vector<DLayoutDoc<OpId, Atom> > _children
)
{
    using node_type  = DLayoutDoc<OpId, Atom>;
    using layer_type = typename node_type::layer_type;

    std::vector<std::shared_ptr<node_type> > _boxed;
    _boxed.reserve(_children.size());

    // box each child subtree into a shared_ptr hole
    for (std::size_t _i = 0; _i < _children.size(); ++_i)
    {
        _boxed.push_back(
            std::make_shared<node_type>(
                static_cast<node_type&&>(_children[_i])));
    }

    return node_type::make(_bag,
                           layer_type::apply(_op,
                                             _boxed));
}

/**
 * @brief Makes an annotated leaf from an atom and a bag.
 *
 * @tparam    OpId   the operator id's type.
 * @tparam    Atom   the leaf atom's type.
 * @param[in] _bag   the bag.
 * @param[in] _atom  the atom.
 * @return the node.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
DLayoutDoc<OpId, Atom>
make_leaf_node(
    DDocAttributes _bag,
    const Atom&    _atom
)
{
    using node_type  = DLayoutDoc<OpId, Atom>;
    using layer_type = typename node_type::layer_type;

    return node_type::make(_bag,
                           layer_type::leaf(_atom));
}


//==============================================================================
// 4.  OBSERVERS
//==============================================================================
//   Thin readers over an annotated node.  The annotation is the head; the node
// kind, atom, operator, and (boxed) children live in the layer.

/**
 * @brief Gives the bag of parameters and computed data annotating a node.
 *
 * @tparam    OpId   the operator id's type.
 * @tparam    Atom   the leaf atom's type.
 * @param[in] _node  the node.
 * @return the bag.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
const DDocAttributes&
bag_of(
    const DLayoutDoc<OpId, Atom>& _node
)
{
    return _node.head();
}

/**
 * @brief Tells whether a node's root is a content leaf.
 *
 * @tparam    OpId   the operator id's type.
 * @tparam    Atom   the leaf atom's type.
 * @param[in] _node  the node.
 * @return true for a leaf.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
bool
is_leaf(
    const DLayoutDoc<OpId, Atom>& _node
)
{
    return _node.unwrap().is_leaf();
}

/**
 * @brief Gives a leaf's atom.
 *
 * @tparam    OpId   the operator id's type.
 * @tparam    Atom   the leaf atom's type.
 * @param[in] _node  the node, which must be a leaf.
 * @return the atom.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
const Atom&
atom_of(
    const DLayoutDoc<OpId, Atom>& _node
)
{
    return _node.unwrap().atom();
}

/**
 * @brief Gives an application's operator.
 *
 * @tparam    OpId   the operator id's type.
 * @tparam    Atom   the leaf atom's type.
 * @param[in] _node  the node, which must not be a leaf.
 * @return the operator.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
const OpId&
op_of(
    const DLayoutDoc<OpId, Atom>& _node
)
{
    return _node.unwrap().op();
}

/**
 * @brief Gives an application's boxed child subtrees.
 *
 * @tparam    OpId   the operator id's type.
 * @tparam    Atom   the leaf atom's type.
 * @param[in] _node  the node.
 * @return the children.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
const std::vector<std::shared_ptr<DLayoutDoc<OpId, Atom> > >&
children_of(
    const DLayoutDoc<OpId, Atom>& _node
)
{
    return _node.unwrap().children();
}


//==============================================================================
// 5.  FORGET / ANNOTATE
//==============================================================================
//   Bridges to the bare expression term.  The env-pair keeps everything in one
// annotated tree; when an algebraic rewrite from expression_ops.hpp is wanted
// (transform_bottom_up, rewrite_to_fixpoint, ...), drop the annotations,
// rewrite the bare term, and re-annotate.  Both directions are one fold.

/**
 * @brief Drops every annotation, giving the bare layout term, so the
 *        expression_ops transforms apply unchanged.
 *
 * @note An annotated_cata that rebuilds each node with expr_leaf and
 *       expr_apply.
 *
 * @tparam    OpId  the operator id's type.
 * @tparam    Atom  the leaf atom's type.
 * @param[in] _doc  the annotated layout.
 * @return the bare term.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
DLayout<OpId, Atom>
forget(
    const DLayoutDoc<OpId, Atom>& _doc
)
{
    return annotated_cata<DLayout<OpId, Atom> >(
        [](const DDocAttributes&                                      /*_bag*/,
           const DExprLayer<OpId, Atom, DLayout<OpId, Atom> >&       _layer)
            -> DLayout<OpId, Atom>
        {
            // a leaf keeps its atom; an application keeps its op and (folded)
            // children
            if (_layer.is_leaf())
            {
                return expr_leaf<OpId, Atom>(_layer.atom());
            }

            return expr_apply<OpId, Atom>(_layer.op(),
                                          _layer.children());
        },
        _doc);
}

/**
 * @brief Lifts a bare layout term into an annotated one, each node given the
 *        bag a tagger makes from its shape.
 *
 * @note A tagger that returns an empty bag re-enters the annotated world after
 *       a rewrite; a richer one seeds parameters from the structure. A cata
 *       over the bare term building make_leaf_node and apply_node. A bare
 *       term's type does not give its OpId and Atom, so a caller names them,
 *       as annotate<OpId, Atom>(_term, _tag), and they are named to evaluate
 *       in turn.
 *
 * @tparam    OpId    the operator id's type.
 * @tparam    Atom    the leaf atom's type.
 * @tparam    Tagger  a callable from a node's shape to a DDocAttributes.
 * @param[in] _term   the bare term.
 * @param[in] _tag    the tagger.
 * @return the annotated layout.
 */
template<typename OpId,
         typename Atom,
         typename Tagger>
D_NODISCARD
DLayoutDoc<OpId, Atom>
annotate(
    const DLayout<OpId, Atom>& _term,
    Tagger                     _tag
)
{
    return evaluate<DLayoutDoc<OpId, Atom>, OpId, Atom>(
        _term,
        // on_leaf - tag the atom, wrap as a leaf node
        [_tag](const Atom& _atom) -> DLayoutDoc<OpId, Atom>
        {
            return make_leaf_node<OpId, Atom>(_tag(_atom),
                                              _atom);
        },
        // on_apply - tag the op, wrap the (already-annotated) children
        [_tag](const OpId&                                       _op,
               const std::vector<DLayoutDoc<OpId, Atom> >&        _children)
            -> DLayoutDoc<OpId, Atom>
        {
            return apply_node<OpId, Atom>(_tag(_op),
                                          _op,
                                          _children);
        });
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now

#endif  // DJINTERP_UTIL_DOCUMENT_LAYOUT_HPP
