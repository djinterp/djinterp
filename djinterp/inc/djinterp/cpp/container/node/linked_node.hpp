/*******************************************************************************
* djinterp [container]                                           linked_node.hpp
*
* DLinkedNode: a node with a fixed number of indexed links.
*   Provides a self-referential node type with a fixed number of indexed
* connections and a typed payload. The link type defaults to `self*` and is
* resolved via resolve_self, enabling raw pointer, smart pointer, and
* index-based linking strategies.
*   The primary design goal is composability through private or protected
* inheritance. A derived type inherits DLinkedNode, hides the raw indexed
* interface, and exposes named accessors that alias specific indices:
*     class bst_node : private DLinkedNode<int, 3>
*     {
*         using base = DLinkedNode<int, 3>;
*     public:
*         using base::value_type;
*         using base::link_type;
*         using base::data;
*         link_type& left()         { return base::get_node<0>(); }
*         link_type& right()        { return base::get_node<1>(); }
*         link_type& parent()       { return base::get_node<2>(); }
*         const link_type& left()   const
*         { return base::get_node<0>(); }
*         const link_type& right()  const
*         { return base::get_node<1>(); }
*         const link_type& parent() const
*         { return base::get_node<2>(); }
*     };
*   Because bst_node inherits privately, only the named interface is visible.
* The indexed get_node<I>() calls are implementation details that never leak
* into the derived type's public API.
*   The same mechanism works for any topology:
*     - singly-linked list:  DLinkedNode<T, 1>         (next)
*     - doubly-linked list:  DLinkedNode<T, 2>         (next, prev)
*     - binary tree:         DLinkedNode<T, 2> or <T, 3> (+parent)
*     - N-ary tree:          DLinkedNode<T, N>         (parent + children)
*     - graph adjacency:     DLinkedNode<T, N>         (neighbors)
*   Link type resolution. LinkType defaults to `self*`, which resolves to
* `linked_node*`.
*   Other link forms are supported via resolve_self:
*     - self*                  -> DLinkedNode<...>*
*     - std::unique_ptr<self>  -> std::unique_ptr<DLinkedNode<...>>
*     - std::shared_ptr<self>  -> std::shared_ptr<DLinkedNode<...>>
*     - std::weak_ptr<self>    -> std::weak_ptr<DLinkedNode<...>>
*     - std::size_t            -> std::size_t  (index-based, no self)
*   Interface:
*     - data()             - access the payload
*     - get_node<I>()      - compile-time indexed link access
*     - get_node(i)        - runtime indexed link access
*     - edges()            - reference to the underlying link array
*     - num_links          - compile-time link count
*     - null_link()        - returns the null/sentinel value for the link type
*
* HOW TO USE
* ----------
*   Include it and derive a node type from DLinkedNode<T, N> (privately), naming
* its links with accessors over get_node<I>(); the link type defaults to a raw
* pointer to the node.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/node/linked_node.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINKED NODE
    -----------
    1.  Constructors
    2.  Data access
    3.  Link access
    4.  Link utilities
*/

#ifndef DJINTERP_CONTAINER_NODE_LINKED_NODE_HPP
#define DJINTERP_CONTAINER_NODE_LINKED_NODE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <array>        // std::array
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_integral
#include <utility>      // std::move
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP

NS_INTERNAL

    // DLinkedNodeNullLink
    //   trait: the null link for a link type: a value-initialized link, which
    // is nullptr for a raw pointer and empty for a smart pointer.
    template<typename Link,
             bool     IsIndex = std::is_integral<Link>::value>
    struct DLinkedNodeNullLink
    {
        static D_CONSTEXPR
        Link value()
        {
            return Link();
        }
    };

    // DLinkedNodeNullLink<Link, true>
    //   trait: an integral index's null link is the all-ones value,
    // size_type(-1), since 0 is a valid index.
    template<typename Link>
    struct DLinkedNodeNullLink<Link, true>
    {
        static D_CONSTEXPR
        Link value()
        {
            return static_cast<Link>(-1);
        }
    };

NS_END  // internal


//==============================================================================
// 1.  LINKED NODE
//==============================================================================

// DLinkedNode
//   class: a self-referential node holding a Type payload and NumLinks
// indexed connections stored in a fixed std::array.
template<typename    Type,
         std::size_t NumLinks,
         typename    LinkType = DSelf*>
class DLinkedNode
{
public:
    using self_type  = DLinkedNode;
    using value_type = Type;
    using link_type  = resolve_self_t<LinkType, self_type>;
    using size_type  = std::size_t;
    using edges_type = std::array<link_type, NumLinks>;

    static D_CONSTEXPR size_type num_links = NumLinks;

    // 1.1    Constructors
    //--------------------------------------------------------------------------
    D_CONSTEXPR
    DLinkedNode()
        : m_data{},
          m_edges{}
    {}

    explicit D_CONSTEXPR
    DLinkedNode(
        const value_type& _value
    )
        : m_data(_value),
          m_edges{}
    {}

    explicit D_CONSTEXPR
    DLinkedNode(
        value_type&& _value
    )
        : m_data(std::move(_value)),
          m_edges{}
    {}

    D_CONSTEXPR
    DLinkedNode(
        const value_type& _value,
        const edges_type& _edges
    )
        : m_data(_value),
          m_edges(_edges)
    {}

    D_CONSTEXPR
    DLinkedNode(
        value_type&&      _value,
        const edges_type& _edges
    )
        : m_data(std::move(_value)),
          m_edges(_edges)
    {}

    // 1.2    Data access
    //--------------------------------------------------------------------------
    D_CONSTEXPR_CPP14
    value_type& data()
    {
        return m_data;
    }

    D_CONSTEXPR
    const value_type& data() const
    {
        return m_data;
    }

    // 1.3    Link access
    //--------------------------------------------------------------------------
    template<size_type Index>
    D_CONSTEXPR_CPP14
    link_type& get_node()
    {
        D_STATIC_ASSERT(Index < NumLinks,
                        "Link index out of range.");

        return m_edges[Index];
    }

    template<size_type Index>
    D_CONSTEXPR
    const link_type& get_node() const
    {
        D_STATIC_ASSERT(Index < NumLinks,
                        "Link index out of range.");

        return m_edges[Index];
    }

    D_CONSTEXPR_CPP14
    link_type& get_node(
        size_type _index
    )
    {
        return m_edges[_index];
    }

    D_CONSTEXPR
    const link_type& get_node(
        size_type _index
    ) const
    {
        return m_edges[_index];
    }

    // edges
    //   method: returns mutable reference to the link array. Harmonized name
    // with DDynamicNode and iterators.
    D_CONSTEXPR_CPP14
    edges_type& edges()
    {
        return m_edges;
    }

    D_CONSTEXPR
    const edges_type& edges() const
    {
        return m_edges;
    }

    // 1.4    Link utilities
    //--------------------------------------------------------------------------
    // null_link
    //   function: returns the null/sentinel value for the link type: nullptr
    // for a raw pointer, size_type(-1) for an index - the values
    // is_null_link (node_common.hpp) tests for.
    static D_CONSTEXPR
    link_type null_link()
    {
        return internal::DLinkedNodeNullLink<link_type>::value();
    }

private:
    value_type m_data;
    edges_type m_edges;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_NODE_LINKED_NODE_HPP
