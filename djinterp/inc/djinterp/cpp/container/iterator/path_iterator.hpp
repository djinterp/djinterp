/*******************************************************************************
* djinterp [container]                                         path_iterator.hpp
*
* DPathIterator: the walk from a node up to its anchor.
*   The path iterator: a traversal of the descent relation upward - the unique
* chain of components from a node back to its root. It is the exact converse of
* tree_iterator.hpp, which walks the same relation downward, and between them
* the two exhaust it.
*     DTreeIterator          the descent |> : root -> ... -> node (downward)
*     DPathIterator          the ascent  |>^-1: node -> ... -> root  (upward)
*   The spec (Structure, Addressability). Because the components of a container
* form a finite tree, the path to a component exists and is unique:
*       path(n)  =  ( c |> n_1 |> n_2 |> ... |> n_N ),      n_N = n
* so paths and components are in bijection, and a path may be identified with
* the component it ends at. Its length N is the level of n, written lambda(n),
* and it is also the length of n's address - the word of labels along the path,
*       addr(n)  =  < gamma(n_1), gamma(n_2), ..., gamma(n_N) >.
*   The anchor contributes no label. Addressing starts from the root; the root
* is not a step taken. So addr(c) is the empty word, |addr(n)| == lambda(n), and
* an iterator over path(n) yields lambda(n) + 1 nodes but only lambda(n) labels.
* Conflating the two is the single commonest error in a path implementation, and
* it is what container_path_address exists to get right.
*   The ascent is local; the descent along a path is not. Each step upward is
* one parent link, so this iterator needs no storage and runs in O(1) space.
* Downward is not symmetric: from an ancestor there is no way to know which of
* its children leads to the target without consulting the target. The root-first
* reading of a path is therefore not a cheap reversal - it is either the ascent
* materialised (container_path_ancestor_chain) or the address resolved
* (resolve(addr(n))), and the second is what resolution has always been. This is
* the same asymmetry that makes level order the one non-local tree traversal.
*   Anchoring. A path iterator is bounded by an anchor, which it yields last.
* Anchoring at the container's root gives the absolute path; anchoring at any
* other ancestor gives the path relative to that ancestor, and the level it
* reports is relative to it too - which is the spec's reading exactly: an
* address is relative to a designated root. A node that is not in the anchor's
* subtree has no path to it, and the iterator is empty.
*   Navigation is by policy. The same accessor policy that container_path.hpp
* and tree_iterator.hpp take; only parent(), is_null(), null_index(), and
* component() are used here. The policy is held by value and must be cheap to
* copy.
*   Category. Forward. A step back down would need to know the target, which an
* iterator that has already left it does not; see the asymmetry above.
*   Portability. C++11 baseline. Observation and comparison are constexpr
* throughout; construction and traversal are constexpr from C++14.
*
* HOW TO USE
* ----------
*   Include it and walk from a node to the root (or to an anchor) with
* make_path_view, given an accessor policy, the container and the node; each
* step reports the node and its level.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++20 it is empty.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/djinterp/cpp/container/iterator/path_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.12
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ASCENT PRIMITIVES
    -----------------
2.  PATH ITERATOR
    -------------
    1.  Construction
    2.  Access (observing)
    3.  Traversal
    4.  Comparison
3.  PATH VIEW AND FACTORIES
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_PATH_ITERATOR_HPP
#define DJINTERP_CONTAINER_ITERATOR_PATH_ITERATOR_HPP 1

// FLOOR, FOR NOW: below C++20 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// std
#include <cstddef>   // std::size_t, std::ptrdiff_t
#include <iterator>  // std::forward_iterator_tag
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  ASCENT PRIMITIVES
//==============================================================================

// path_reaches
//   function: true if _anchor lies on the parent chain of _node - that is, if
// _node is _anchor or a descendant of it, and so HAS a path to _anchor.
//
//   This is the ANCESTOR relation, and by the spec it is the PREFIX ORDER
// transported along addr: _anchor is an ancestor of _node exactly when
// addr(_anchor) is a prefix of addr(_node). Walking the chain is the cheap way
// to decide it; comparing addresses is the same question asked twice.
template<typename Policy,
         typename Container,
         typename Index>
D_CONSTEXPR_CPP14
bool
path_reaches(
    const Policy&    _policy,
    const Container& _container,
    Index            _node,
    Index            _anchor
)
{
    Index node = _node;

    // climb the parent chain looking for the anchor
    while (!_policy.is_null(node))
    {
        if (node == _anchor)
        {
            return true;
        }

        node = _policy.parent(_container, node);
    }

    return false;
}

// path_level
//   function: the LEVEL (lambda) of _node measured from _anchor, which is at
// level 0 - the number of descents from the anchor down to the node, and
// hence the length of the node's address. O(lambda).
//
//   Returns 0 when _node does not reach _anchor; use path_reaches to tell that
// case apart from the node BEING the anchor. This is NOT the depth of the
// spec, which is a node's HEIGHT, measured downward to its deepest leaf: level
// counts upward, height counts downward, and they agree only at the anchor.
template<typename Policy,
         typename Container,
         typename Index>
D_CONSTEXPR_CPP14
std::size_t
path_level(
    const Policy&    _policy,
    const Container& _container,
    Index            _node,
    Index            _anchor
)
{
    std::size_t level;
    Index       node;

    level = 0;
    node  = _node;

    // count descents from the anchor by climbing to it
    while (!_policy.is_null(node))
    {
        if (node == _anchor)
        {
            return level;
        }

        ++level;

        node = _policy.parent(_container, node);
    }

    return 0;
}


//==============================================================================
// 2.  PATH ITERATOR
//==============================================================================

// path_iterator_end_tag
//   struct: disambiguates the past-the-end constructor of DPathIterator.
struct path_iterator_end_tag
{};

// DPathIterator
//   class: a forward iterator over path(n) - the unique chain of components
// from a node up to its anchor - yielded LEAF-FIRST, the node itself first and
// the anchor last.
//
//   The anchor IS yielded: path(n) is the chain (c |> ... |> n), and c is one
// of its components. What the anchor does not contribute is a LABEL; see
// container_path_address, which walks this iterator and skips exactly one node.
// An iterator over the path of a node at level N therefore yields N + 1 nodes.
//
//   Dereference yields the node's INDEX, by const reference to the iterator's
// own state, so the reference is valid for the lifetime of the iterator and no
// longer - the same contract the other iterators of this family keep.
//
//   The LEVEL is exact and O(1) to read.  It is established once, at
// construction, by a single climb to the anchor (O(lambda) - the same cost the
// traversal itself will pay), and thereafter decremented, reaching 0 at the
// anchor.  A node that does not reach the anchor has no path to it, and the
// iterator is constructed already at its end.
template<typename Policy,
         typename Container>
class DPathIterator
{
public:
    using policy_type       = Policy;
    using container_type    = Container;
    using index_type        = typename Policy::index_type;
    using component_type    = typename Policy::component_type;

    using value_type        = index_type;
    using reference         = const index_type&;
    using pointer           = const index_type*;
    using difference_type   = std::ptrdiff_t;
    using iterator_category = std::forward_iterator_tag;

    // 2.1    Construction
    //--------------------------------------------------------------------------
    // DPathIterator (default)
    //   a singular iterator addressing nothing. It compares equal only to
    // another singular iterator, never to a real traversal's end.
    DPathIterator()
        : m_policy(),
          m_container(nullptr),
          m_node(),
          m_anchor(),
          m_level(0)
    {}

    // DPathIterator (begin)
    //   an iterator at _node, the first component of path(_node). If _node does
    // not reach _anchor it has no path to it, and the iterator is already at
    // its end.
    D_CONSTEXPR_CPP14
    DPathIterator(
        Policy            _policy,
        const Container& _container,
        index_type        _node,
        index_type        _anchor
    )
        : m_policy(_policy),
          m_container(&_container),
          m_node(_node),
          m_anchor(_anchor),
          m_level(0)
    {
        m_settle_begin();
    }

    // DPathIterator (end)
    //   the past-the-end iterator of any path anchored at _anchor.
    D_CONSTEXPR_CPP14
    DPathIterator(
        Policy            _policy,
        const Container& _container,
        index_type        _anchor,
        path_iterator_end_tag
    )
        : m_policy(_policy),
          m_container(&_container),
          m_node(_policy.null_index()),
          m_anchor(_anchor),
          m_level(0)
    {}

    // 2.2    Access (observing)
    //--------------------------------------------------------------------------
    // operator*
    //   the index of the component at the current position.
    D_CONSTEXPR
    reference operator*() const
    {
        return m_node;
    }

    // operator->
    //   a pointer to the index of the component at the current position.
    D_CONSTEXPR
    pointer operator->() const
    {
        return &m_node;
    }

    // node
    //   the index of the component at the current position, by value.
    D_CONSTEXPR
    index_type node() const
    {
        return m_node;
    }

    // anchor
    //   the node the path is anchored at, which the walk yields last.
    D_CONSTEXPR
    index_type anchor() const
    {
        return m_anchor;
    }

    // level
    //   the level (lambda) of the current component, measured from the anchor,
    // which is at level 0. Maintained incrementally; O(1).
    D_CONSTEXPR
    std::size_t level() const
    {
        return m_level;
    }

    // is_anchor
    //   true if the walk is resting on the anchor - the last component of the
    // path, and the one that contributes NO label to an address.
    D_CONSTEXPR
    bool is_anchor() const
    {
        return (m_node == m_anchor);
    }

    // component
    //   the component (the label, in the sense of Addressability) of the node
    // at the current position.
    //
    //   Reading this AT THE ANCHOR is almost always a mistake: the anchor is
    // where addressing starts, not a step taken, so its label is not part of
    // any address rooted there. Guard with is_anchor().
    component_type component() const
    {
        return m_policy.component(*m_container, m_node);
    }

    // 2.3    Traversal
    //--------------------------------------------------------------------------
    // operator++ (pre)
    //   ascends one link, to the parent. Stepping off the anchor ends the walk.
    D_CONSTEXPR_CPP14
    DPathIterator& operator++()
    {
        m_advance();

        return *this;
    }

    // operator++ (post)
    D_CONSTEXPR_CPP14
    DPathIterator operator++(
        int
    )
    {
        DPathIterator tmp(*this);

        m_advance();

        return tmp;
    }

    // 2.4    Comparison
    //--------------------------------------------------------------------------
    // operator==
    //   two iterators are equal when they rest on the same node of the same
    // container. Comparing the container as well is what keeps a singular
    // iterator (which holds none) from ever comparing equal to a real end.
    D_CONSTEXPR
    bool operator==(
        const DPathIterator& _other
    ) const
    {
        return ( (m_container == _other.m_container) &&
                 (m_node      == _other.m_node) );
    }

    // operator!=
    D_CONSTEXPR
    bool operator!=(
        const DPathIterator& _other
    ) const
    {
        return !(*this == _other);
    }

private:
    // mark_end
    //   places the iterator past the last component of the path.
    D_CONSTEXPR_CPP14
    void m_mark_end()
    {
        m_node  = m_policy.null_index();
        m_level = 0;

        return;
    }

    // settle_begin
    //   establishes the level by one climb to the anchor. A node that never
    // meets the anchor has no path to it, and the walk is empty.
    D_CONSTEXPR_CPP14
    void m_settle_begin()
    {
        std::size_t level;
        index_type  node;

        level = 0;
        node  = m_node;

        // climb to the anchor, counting descents
        while (!m_policy.is_null(node))
        {
            if (node == m_anchor)
            {
                m_level = level;

                return;
            }

            ++level;

            node = m_policy.parent(*m_container, node);
        }

        // the anchor is not on this node's parent chain: there is no path
        m_mark_end();

        return;
    }

    // advance
    //   ascends to the parent. The anchor is the last component yielded, so
    // stepping off it ends the walk - the walk must never climb past its own
    // anchor, whose own ancestors lie outside the path.
    D_CONSTEXPR_CPP14
    void m_advance()
    {
        // an iterator already at its end does not advance
        if (m_policy.is_null(m_node))
        {
            return;
        }

        // the anchor is the last component of the path
        if (m_node == m_anchor)
        {
            m_mark_end();

            return;
        }

        m_node = m_policy.parent(*m_container, m_node);

        // a parent chain that misses the anchor is malformed; end the walk
        if (m_policy.is_null(m_node))
        {
            m_mark_end();

            return;
        }

        --m_level;

        return;
    }

    Policy            m_policy;
    const Container* m_container;
    index_type        m_node;
    index_type        m_anchor;
    std::size_t       m_level;
};


//==============================================================================
// 3.  PATH VIEW AND FACTORIES
//==============================================================================

// DPathView
//   class: a range over path(_node) - the chain of components from _node up
// to _anchor, leaf-first - so a path may drive a range-for. Holds a policy, a
// container pointer, the node, and the anchor; it owns nothing, and it
// allocates nothing. This is what replaces materialising an ancestor chain
// into a vector merely to walk it once.
template<typename Policy,
         typename Container>
class DPathView
{
public:
    using iterator   = DPathIterator<Policy, Container>;
    using index_type = typename Policy::index_type;

    // DPathView
    //   constructs a view of path(_node), anchored at _anchor.
    DPathView(
        Policy            _policy,
        const Container& _container,
        index_type        _node,
        index_type        _anchor
    )
        : m_policy(_policy),
          m_container(&_container),
          m_node(_node),
          m_anchor(_anchor)
    {}

    // begin
    //   an iterator at _node, the first component of the path.
    D_CONSTEXPR_CPP14
    iterator begin() const
    {
        return iterator(m_policy, *m_container, m_node, m_anchor);
    }

    // end
    //   the past-the-end iterator.
    D_CONSTEXPR_CPP14
    iterator end() const
    {
        return iterator(m_policy,
                        *m_container,
                        m_anchor,
                        path_iterator_end_tag());
    }

    // empty
    //   true if _node has no path to _anchor - that is, if it does not reach
    // it. A node that DOES reach the anchor always yields at least itself.
    bool empty() const
    {
        return !path_reaches(m_policy, *m_container, m_node, m_anchor);
    }

    // level
    //   the level (lambda) of _node, and so the length of its ADDRESS. The
    // path itself yields one more component than this - the anchor, which
    // contributes no label.
    std::size_t level() const
    {
        return path_level(m_policy, *m_container, m_node, m_anchor);
    }

    // size
    //   the number of COMPONENTS on the path, which is level() + 1: a path of
    // length N names N + 1 components, the anchor included. Named apart from
    // level() precisely because the two differ by exactly one, and that one is
    // the anchor.
    std::size_t size() const
    {
        if (empty())
        {
            return 0;
        }

        return (level() + 1);
    }

private:
    Policy            m_policy;
    const Container* m_container;
    index_type        m_node;
    index_type        m_anchor;
};

// make_path_view
//   factory: a range over path(_node) anchored at _anchor - the components
// from _node up to and including _anchor, leaf-first.
//
// Usage:
//   for (auto n : make_path_view(policy, arena, node, root))
//   {
//       ...
//   }
template<typename Policy,
         typename Container,
         typename Index>
DPathView<Policy, Container>
make_path_view(
    Policy           _policy,
    const Container& _container,
    Index            _node,
    Index            _anchor
)
{
    return DPathView<Policy, Container>(
        _policy,
        _container,
        _node,
        _anchor);
}

// make_path_iterator
//   factory: an iterator at _node, the first component of path(_node).
template<typename Policy,
         typename Container,
         typename Index>
D_CONSTEXPR_CPP14
DPathIterator<Policy, Container>
make_path_iterator(
    Policy           _policy,
    const Container& _container,
    Index            _node,
    Index            _anchor
)
{
    return DPathIterator<Policy, Container>(
        _policy,
        _container,
        _node,
        _anchor);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ITERATOR_PATH_ITERATOR_HPP
