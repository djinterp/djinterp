/*******************************************************************************
* djinterp [utility]                                             layout_spec.hpp
*
* The declarative construction surface - a pure-data description of a document
* lowered to the term by a free function, the idiom the test framework's
* DModuleSpec / DBlockSpec use. A spec is a plain aggregate tree written with
* nested braces; `to_layout` lowers it to a DLayoutDoc. No fluent chaining, no
* interpretation - just data, so a document literal reads like an outline.
*
*   Heterogeneous children, one node. A section's children are a mix of content,
* sub-sections, tables, breaks - so the generic carrier is one DSpecNode variant
* (leaf-or-branch), and a dialect's typed *_spec aggregates convert into it.
* That conversion is what lets a braced child list hold different construct
* specs at once (each converts to DSpecNode), exactly as DBlockSpec's list
* holds homogeneous entries - generalised to a document's heterogeneity. The
* typed specs live in the dialect (they name constructs); only the variant and
* the lowering are generic and live here.
*
*   One term, still. `to_layout` produces the same annotated term the combinator
* and cursor surfaces produce; content leaves stay names resolved later, params
* stay in the bag.
*
*   Note: include paths are relative to /inc/djinterp/cpp/util/document/; adjust
* to your build's -I roots if they differ.
*
* HOW TO USE
* ----------
*   Write a dialect's spec aggregates in braces and lower them with to_layout;
* report_surfaces.hpp's DDocumentSpec is the worked example.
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
* path:      /inc/djinterp/cpp/util/document/layout/layout_spec.hpp
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_DOCUMENT_LAYOUT_SPEC_HPP
#define DJINTERP_UTIL_DOCUMENT_LAYOUT_SPEC_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "./layout.hpp"           // DLayoutDoc, apply_node, make_leaf_node

#if D_ENV_LANG_IS_CPP14_OR_HIGHER


NS_DJINTERP

// DSpecNode
//   struct: the generic data-literal carrier - a leaf (an atom) or a branch
// (an op applied to child spec_nodes), each with a params bag.  A dialect's
// typed *_spec aggregates provide `operator spec_node()` so that a braced child
// list of different construct specs is a vector<DSpecNode> (each element
// converts).  A plain aggregate; build it with the factories or brace-init.
template<typename OpId,
         typename Atom = DLayoutAtom>
struct DSpecNode
{
    bool                       is_leaf;
    OpId                       op;        // branch: the construct
    Atom                       atom;      // leaf: the content reference
    DDocAttributes             bag;       // params (branch) / hints (leaf)
    std::vector<DSpecNode>     children;  // branch: sub-structure

    /**
     * @brief Constructs an empty leaf, the aggregate's default.
     */
    DSpecNode()
        : is_leaf (true),
          op      (),
          atom    (),
          bag     (),
          children()
    {}

    /**
     * @brief Makes an application spec.
     *
     * @param[in] _op        its operator.
     * @param[in] _bag       its parameters.
     * @param[in] _children  its children.
     * @return the spec.
     */
    D_NODISCARD static
    DSpecNode branch(
        const OpId&            _op,
        DDocAttributes         _bag,
        std::vector<DSpecNode> _children
    )
    {
        DSpecNode _n;
        _n.is_leaf  = false;
        _n.op       = _op;
        _n.bag      = _bag;
        _n.children = static_cast<std::vector<DSpecNode>&&>(_children);

        return _n;
    }

    /**
     * @brief Makes a content-leaf spec.
     *
     * @param[in] _atom  its atom.
     * @param[in] _bag   its hints.
     * @return the spec.
     */
    D_NODISCARD static
    DSpecNode leaf(
        const Atom&    _atom,
        DDocAttributes _bag = DDocAttributes()
    )
    {
        DSpecNode _n;
        _n.is_leaf = true;
        _n.atom    = _atom;
        _n.bag     = _bag;

        return _n;
    }
};

/**
 * @brief Lowers a spec tree to the annotated layout term, the same term the
 *        other surfaces make: a leaf through make_leaf_node, a branch through
 *        apply_node over its lowered children.
 *
 * @tparam    OpId   the operator id's type.
 * @tparam    Atom   the leaf atom's type.
 * @param[in] _spec  the spec tree, which is finite.
 * @return the layout.
 */
template<typename OpId,
         typename Atom>
D_NODISCARD
DLayoutDoc<OpId, Atom>
to_layout(
    const DSpecNode<OpId, Atom>& _spec
)
{
    // a content leaf
    if (_spec.is_leaf)
    {
        return make_leaf_node<OpId, Atom>(_spec.bag,
                                          _spec.atom);
    }

    // a branch: lower each child, then apply
    std::vector<DLayoutDoc<OpId, Atom> > _children;
    _children.reserve(_spec.children.size());

    for (std::size_t _i = 0; _i < _spec.children.size(); ++_i)
    {
        _children.push_back(to_layout(_spec.children[_i]));
    }

    return apply_node<OpId, Atom>(_spec.bag,
                                  _spec.op,
                                  static_cast<std::vector<DLayoutDoc<OpId,
                                  Atom> >&&>(_children));
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_LAYOUT_SPEC_HPP
