/*******************************************************************************
* djinterp [container]                                        nary_tree_node.hpp
*
* DNaryTreeNode: the five-link LCRS node of the n-ary tree.
*   LCRS-based n-ary tree node carrying parent, first_child, last_child,
* next_sibling, and prev_sibling links. The five-pointer layout enables O(1)
* append, prepend, detach, insert_after, and insert_before - the full set of
* operations advertised by the framework's `o1_*_nary_tree` concepts.
*   Built on `DLinkedNode<Type, 5, DNaryTreeNode<Type>*>`: the fixed-slot link
* array, constructors, and `data()` / `null_link()` utilities are reused from
* DLinkedNode, while this header layers named link accessors and structural
* queries on top.
*   The link type is fixed to `DNaryTreeNode<Type>*` rather than the DLinkedNode
* default of `self*`. Doing so causes resolve_self_t to leave the type alone, so
* `link_type` resolves to the actual derived class and callers never need a
* downcast to navigate. The trade-off is that this node form is locked to
* raw-pointer linking; arena-backed (index-handle) and smart-pointer variants
* will live in their own headers when needed, mirroring the same layout.
*   Template parameters:
*     Type - user-facing payload type.
*   Slot assignments (stable across the framework):
*     0 - parent
*     1 - first_child
*     2 - last_child
*     3 - next_sibling
*     4 - prev_sibling
*   Public interface:
*     - data()                      payload access (from DLinkedNode)
*     - parent(), first_child(),    typed link reads, const-correct
*       last_child(), next_sibling(),
*       prev_sibling()
*     - is_leaf(), is_root()        structural queries
*     - child_count()               O(child_count) sibling walk
*     - null_link()                 sentinel value (from DLinkedNode)
*   Private interface (friended to DNaryTree):
*     - parent_slot(), first_child_slot(),
*       last_child_slot(), next_sibling_slot(),
*       prev_sibling_slot()         mutable slot references for the
*                                   tree's link helpers
*
* HOW TO USE
* ----------
*   Include it and link DNaryTreeNode<T> objects through parent, first_child,
* last_child, next_sibling and prev_sibling; DNaryTree owns the slots that
* change them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++14 it is empty.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/nary/nary_tree_node.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  N-ARY TREE NODE
    ---------------
    1.  re-exported aliases
    2.  constructors / destructor / assignment
    3.  payload access
    4.  typed link accessors - read-only, const-correct
    5.  structural queries
    6.  utilities
    7.  mutable slot references
*/

#ifndef DJINTERP_CONTAINER_TREE_NARY_TREE_NODE_HPP
#define DJINTERP_CONTAINER_TREE_NARY_TREE_NODE_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../djinterp.hpp"       // framework root
#include "../../node/linked_node.hpp"  // DLinkedNode


NS_DJINTERP

    // forward declarations
    // forward declaration so the base specialisation can name the
    // derived class as its link type
    template<typename Type>
    class DNaryTreeNode;

    // forward declarations
    // forward declaration of DNaryTree to friend it for slot access; the
    // template parameters mirror nary_tree.hpp's signature - THREE POSITIONAL
    // POLICIES AND A TRAILING OPTION PACK. The pack is what carries the
    // framework's per-axis options (container_options.hpp) into the container,
    // and it must appear here or the friendship below will not match the class
    // it names and every link helper loses slot access.
    template<typename    ValueType,
             typename    Allocator,
             typename    LockPolicy,
             typename    OwnershipPolicy,
             typename... Options>
    class DNaryTree;

    NS_INTERNAL

        // DNaryLinkIndex
        //   enum: stable slot indices for the LCRS topology.
        // Names match the public link accessors and are used throughout
        // DNaryTree's link helpers.
        enum DNaryLinkIndex : std::size_t
        {
            nary_link_parent       = 0,
            nary_link_first_child  = 1,
            nary_link_last_child   = 2,
            nary_link_next_sibling = 3,
            nary_link_prev_sibling = 4,

            nary_link_count        = 5
        };

    NS_END  // internal

    //==========================================================================
    // 1.  N-ARY TREE NODE
    //==========================================================================

    // DNaryTreeNode
    //   class: LCRS n-ary tree node built on DLinkedNode<T, 5>. Storage and
    // constructors are reused from the base; this wrapper adds typed,
    // const-correct link accessors and the structural queries the trait system
    // probes for.
    template<typename Type>
    class DNaryTreeNode
        : private DLinkedNode<Type,
                              internal::nary_link_count,
                              DNaryTreeNode<Type>*>
    {
    private:
        using base = DLinkedNode<Type,
                                 internal::nary_link_count,
                                 DNaryTreeNode<Type>*>;

        // tree is friended so its link helpers can write the mutable slot
        // references without leaking those into the public API. The trailing
        // pack matches DNaryTree's option parameters; without it this names a
        // DIFFERENT template and befriends nothing.
        template<typename, typename, typename, typename, typename...>
        friend class DNaryTree;

    public:
        // 1.1    re-exported aliases
        //----------------------------------------------------------------------
        using typename base::value_type;
        using typename base::edges_type;
        using typename base::size_type;

        using node_type        = DNaryTreeNode;
        using link_type        = DNaryTreeNode*;
        using const_link_type  = const DNaryTreeNode*;

        // 1.2    constructors / destructor / assignment
        //----------------------------------------------------------------------
        // forward all of DLinkedNode's constructors (default, value-copy,
        // value-move, value+edges)
        using base::base;

        // copy and move are deleted at the node level - the tree
        // owns node lifetime and link integrity, so a silent copy
        // would tear the topology apart
        DNaryTreeNode(
            const DNaryTreeNode&
        ) = delete;

        DNaryTreeNode(
            DNaryTreeNode&&
        ) = delete;

        DNaryTreeNode& operator=(
            const DNaryTreeNode&
        ) = delete;

        DNaryTreeNode& operator=(
            DNaryTreeNode&&
        ) = delete;

        ~DNaryTreeNode() = default;

        // 1.3    payload access
        //----------------------------------------------------------------------
        using base::data;

        // 1.4    typed link accessors - read-only, const-correct
        //----------------------------------------------------------------------
        // parent
        //   returns the parent link, or null if this node is a root.
        D_CONSTEXPR
        link_type parent() noexcept
        {
            return base::template get_node<internal::nary_link_parent>();
        }

        D_CONSTEXPR
        const_link_type parent() const noexcept
        {
            return base::template get_node<internal::nary_link_parent>();
        }

        // first_child
        //   returns the leftmost child link, or null if this node is a leaf.
        D_CONSTEXPR
        link_type first_child() noexcept
        {
            return base::template get_node<
                internal::nary_link_first_child>();
        }

        D_CONSTEXPR
        const_link_type first_child() const noexcept
        {
            return base::template get_node<
                internal::nary_link_first_child>();
        }

        // last_child
        //   returns the rightmost child link. Maintained eagerly by
        // DNaryTree's link helpers so that O(1) append is available.
        D_CONSTEXPR
        link_type last_child() noexcept
        {
            return base::template get_node<
                internal::nary_link_last_child>();
        }

        D_CONSTEXPR
        const_link_type last_child() const noexcept
        {
            return base::template get_node<
                internal::nary_link_last_child>();
        }

        // next_sibling
        //   returns the immediate right sibling, or null at the tail of the
        // sibling chain.
        D_CONSTEXPR
        link_type next_sibling() noexcept
        {
            return base::template get_node<
                internal::nary_link_next_sibling>();
        }

        D_CONSTEXPR
        const_link_type next_sibling() const noexcept
        {
            return base::template get_node<
                internal::nary_link_next_sibling>();
        }

        // prev_sibling
        //   returns the immediate left sibling, or null at the head of the
        // sibling chain.
        D_CONSTEXPR
        link_type prev_sibling() noexcept
        {
            return base::template get_node<
                internal::nary_link_prev_sibling>();
        }

        D_CONSTEXPR
        const_link_type prev_sibling() const noexcept
        {
            return base::template get_node<
                internal::nary_link_prev_sibling>();
        }

        // 1.5    structural queries
        //----------------------------------------------------------------------
        // is_leaf
        //   returns true when no children are linked.
        D_CONSTEXPR
        bool is_leaf() const noexcept
        {
            return (first_child() == nullptr);
        }

        // is_root
        //   returns true when no parent is linked.
        D_CONSTEXPR
        bool is_root() const noexcept
        {
            return (parent() == nullptr);
        }

        // child_count
        //   counts direct children by walking the sibling chain from
        // first_child. O(child_count); for amortised O(1) counts a derived
        // class can cache the value externally.
        D_CONSTEXPR
        size_type child_count() const noexcept
        {
            size_type        n;
            const_link_type  c;

            n = 0;
            c = first_child();

            while (c != nullptr)
            {
                ++n;
                c = c->next_sibling();
            }

            return n;
        }

        // 1.6    utilities
        //----------------------------------------------------------------------
        using base::null_link;

    private:
        // 1.7    mutable slot references
        //----------------------------------------------------------------------
        // only DNaryTree, a friend, uses these, to splice nodes in and out of
        // the topology
        D_CONSTEXPR
        link_type& m_parent_slot() noexcept
        {
            return base::template get_node<
                internal::nary_link_parent>();
        }

        D_CONSTEXPR
        link_type& m_first_child_slot() noexcept
        {
            return base::template get_node<
                internal::nary_link_first_child>();
        }

        D_CONSTEXPR
        link_type& m_last_child_slot() noexcept
        {
            return base::template get_node<
                internal::nary_link_last_child>();
        }

        D_CONSTEXPR
        link_type& m_next_sibling_slot() noexcept
        {
            return base::template get_node<
                internal::nary_link_next_sibling>();
        }

        D_CONSTEXPR
        link_type& m_prev_sibling_slot() noexcept
        {
            return base::template get_node<
                internal::nary_link_prev_sibling>();
        }
    };

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_NARY_TREE_NODE_HPP
