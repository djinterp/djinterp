/*******************************************************************************
* djinterp [utility]                                            layout_build.hpp
*
* The procedural construction surface - a stateful cursor that assembles a
* DLayoutDoc through imperative open / close / leaf calls, the counterpart to
* the functional combinator surface. The framework strives for a functional and
* a procedural idiom throughout; this is the procedural half for documents, and
* it mirrors the cursor style DDocumentWriter already uses.
*
*   A tree from a stack. The cursor holds a stack of open frames; the bottom is
* the root container. `open` pushes a frame, `close` pops it and attaches the
* finished subtree to its parent, `leaf` / `child` append to the current frame.
* `build` closes any still-open frames and returns the root - so a forgotten
* close is completed rather than lost. Every method returns *this, so calls
* chain. The result is the same annotated term the other surfaces produce; the
* interpreter never learns which surface built it.
*
*   Generic in the op-id and atom, as the term is. A dialect wraps these with
* named methods (open_section(title) over open(section_op, {title})); the
* generic cursor imposes no construct.
*
*   Note: include paths are relative to /inc/djinterp/cpp/util/document/; adjust
* to your build's -I roots if they differ.
*
* HOW TO USE
* ----------
*   A dialect wraps the cursor with named methods; report_surfaces.hpp's
* DReportDocument is one:
*
*     DReportDocument d;
*
*     d.open_section("Introduction")
*         .content("intro.body")
*      .close_section();
*     DLayoutDoc<DReportOp> doc = d.build();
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
* path:      /inc/djinterp/cpp/util/document/layout/layout_build.hpp
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_DOCUMENT_LAYOUT_BUILD_HPP
#define DJINTERP_UTIL_DOCUMENT_LAYOUT_BUILD_HPP 1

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

// DLayoutCursor
//   class: a stateful builder for a DLayoutDoc.  Open a construct, add its
// content and sub-constructs, close it; build the finished document.  A stack
// of frames turns the imperative call sequence into the annotated tree; the
// bottom frame is the root container, and each close folds a frame into its
// parent's children.
//
// Usage (generic; a dialect adds named wrappers over open/leaf/close):
//   DLayoutCursor<DReportOp> _doc(DReportOp::body);
//   _doc.open(DReportOp::section, section_bag("Intro"))
//         .leaf(DLayoutAtom::body_ref("intro.body"))
//       .close();
//   DLayoutDoc<DReportOp> _term = _doc.build();
template<typename OpId,
         typename Atom = DLayoutAtom>
class DLayoutCursor
{
public:
    using node_type = DLayoutDoc<OpId, Atom>;

    /**
     * @brief Constructs a cursor with the root container open, the bottom
     *        frame, to which everything added goes until build.
     *
     * @param[in] _root_op   the root's operator.
     * @param[in] _root_bag  the root's bag.
     */
    explicit
    DLayoutCursor(
        const OpId&    _root_op,
        DDocAttributes _root_bag = DDocAttributes()
    )
        : m_stack()
    {
        m_stack.push_back(frame{ _root_op, _root_bag, {} });
    }

    /**
     * @brief Opens a construct; content added until the matching close nests
     *        inside it.
     *
     * @param[in] _op   its operator.
     * @param[in] _bag  its bag.
     * @return this cursor, for chaining.
     */
    DLayoutCursor& open(
        const OpId&    _op,
        DDocAttributes _bag = DDocAttributes()
    )
    {
        m_stack.push_back(frame{ _op, _bag, {} });

        return (*this);
    }

    /**
     * @brief Finishes the current construct and attaches it to its parent's
     *        children; with only the root open, does nothing, as build handles
     *        the root.
     *
     * @return this cursor, for chaining.
     */
    DLayoutCursor& close()
    {
        if (m_stack.size() <= 1)
        {
            return (*this);
        }

        frame _finished = static_cast<frame&&>(m_stack.back());
        m_stack.pop_back();

        m_stack.back().children.push_back(
            apply_node<OpId, Atom>(
                _finished.bag,
                _finished.op,
                static_cast<std::vector<node_type>&&>(_finished.children)));

        return (*this);
    }

    /**
     * @brief Appends a content leaf to the current construct.
     *
     * @param[in] _atom  the leaf's atom.
     * @param[in] _bag   its hints.
     * @return this cursor, for chaining.
     */
    DLayoutCursor& leaf(
        const Atom&    _atom,
        DDocAttributes _bag = DDocAttributes()
    )
    {
        m_stack.back().children.push_back(make_leaf_node<OpId,
                                          Atom>(_bag, _atom));

        return (*this);
    }

    /**
     * @brief Appends a subtree already built, from another surface say, to the
     *        current construct: the surfaces compose.
     *
     * @param[in] _node  the subtree.
     * @return this cursor, for chaining.
     */
    DLayoutCursor& child(
        node_type _node
    )
    {
        m_stack.back().children.push_back(
            static_cast<node_type&&>(_node));

        return (*this);
    }

    /**
     * @brief Closes any construct still open, a forgotten close completed
     *        rather than dropped, and gives the root document.
     *
     * @return the document.
     */
    D_NODISCARD
    node_type build()
    {
        while (m_stack.size() > 1)
        {
            close();
        }

        frame _root = static_cast<frame&&>(m_stack.back());

        return apply_node<OpId, Atom>(
                   _root.bag,
                   _root.op,
                   static_cast<std::vector<node_type>&&>(_root.children));
    }

    /**
     * @brief Counts the constructs open, the root included, to assert balance
     *        in a builder loop.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t depth() const
    {
        return m_stack.size();
    }

private:
    // frame
    //   struct: one open construct - its op, its params bag, and the children
    // accrued so far.
    struct frame
    {
        OpId                   op;
        DDocAttributes         bag;
        std::vector<node_type> children;
    };

    std::vector<frame> m_stack;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_LAYOUT_BUILD_HPP
